/**
 * @file   GameLauncher.cpp
 * @brief  游戏启动器类实现
 * @author BlockBox Team
 * @date   2026-05-09
 */

#include "GameLauncher.h"

#include "harmony/HarmonyGameProcess.h"
#include "harmony/HarmonyGameSurface.h"
#include "harmony/HarmonyRuntimePaths.h"

#if defined(Q_OS_ANDROID)
// 安卓走进程内 JVM（不能 exec 下载下来的 java）
#include "harmony/HarmonyJvmHost.h"
#include "utils/MobileGraphicsSettings.h"
#include "utils/android/AndroidGraphicsLayer.h"
#include <QJniEnvironment>
#include <QJniObject>
#include <QCoreApplication>
#include <QStandardPaths>
#include <QSysInfo>
#include <QThread>
#include <android/native_window_jni.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif

#include <QApplication>
#include <QDebug>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QFutureWatcher>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkAccessManager>
#include <QProcessEnvironment>
#include <QRegularExpression>
#include <QWindow>
#include <QtConcurrent>
#include <utility>

#ifdef Q_OS_WIN
#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>
#endif

#include "utils/ErrorAnalyzer.h"
#include "utils/SettingsManager.h"
#include "utils/MemoryAllocator.h"
#include "utils/RuntimeDependencyManager.h"
#include "utils/SystemTools.h"
#include "utils/fabric/FabricInstaller.h"

#ifdef Q_OS_WIN
namespace {

/**
 * @brief 枚举本机顶层窗口，找游戏（独立 java 进程）开出来的那个
 *
 * 游戏是 QProcess 起的独立进程，它的窗口不在本进程的 QApplication::allWindows()
 * 里，只能走系统级枚举：先认本进程 PID，认不到再退一步按标题匹配
 * （部分整合包会改写窗口标题，PID 也对不上时靠标题兜底）。
 */
struct GameWindowProbe
{
    DWORD pid = 0;
    bool found = false;
};

BOOL CALLBACK gameWindowProbeProc(HWND hwnd, LPARAM lParam)
{
    auto *probe = reinterpret_cast<GameWindowProbe *>(lParam);
    if (!IsWindowVisible(hwnd) || IsIconic(hwnd))
    {
        return TRUE;
    }
    if (GetWindow(hwnd, GW_OWNER) != nullptr)
    {
        return TRUE;
    }
    RECT rect{};
    if (!GetWindowRect(hwnd, &rect))
    {
        return TRUE;
    }
    if (rect.right - rect.left < 320 || rect.bottom - rect.top < 240)
    {
        return TRUE;
    }

    DWORD windowPid = 0;
    GetWindowThreadProcessId(hwnd, &windowPid);
    if (probe->pid != 0 && windowPid == probe->pid)
    {
        probe->found = true;
        return FALSE;
    }

    wchar_t title[512] = {0};
    GetWindowTextW(hwnd, title, 512);
    if (QString::fromWCharArray(title).contains(QStringLiteral("Minecraft"), Qt::CaseInsensitive))
    {
        probe->found = true;
        return FALSE;
    }
    return TRUE;
}

bool hasGameWindow(DWORD gamePid)
{
    GameWindowProbe probe;
    probe.pid = gamePid;
    EnumWindows(gameWindowProbeProc, reinterpret_cast<LPARAM>(&probe));
    return probe.found;
}

} // namespace
#endif

GameLauncher* GameLauncher::m_instance = nullptr;
QMutex GameLauncher::m_instanceMutex;
QList<QPointer<GameLauncher>> GameLauncher::s_sessions;

const int GameLauncher::MAX_COMPLETION_CONCURRENT;

GameLauncher* GameLauncher::instance()
{
    if (!m_instance) {
        QMutexLocker locker(&m_instanceMutex);
        if (!m_instance) {
            m_instance = new GameLauncher();
        }
    }
    return m_instance;
}

GameLauncher* GameLauncher::createSession()
{
    // 并行启动会话：所有启动状态都在对象自身上，直接新造即可。
    // 上层（MainWindow）负责持有并连接其信号。
    return new GameLauncher();
}

static QString normalizeInstancePath(const QString& path)
{
    const QFileInfo fi(path);
    return fi.absoluteFilePath();
}

GameLauncher* GameLauncher::sessionForInstance(const QString& instancePath)
{
    const QString want = normalizeInstancePath(instancePath);
    if (want.isEmpty())
        return nullptr;
    for (const QPointer<GameLauncher>& session : std::as_const(s_sessions)) {
        if (!session)
            continue;
        if (session->m_status != Launching && session->m_status != Running)
            continue;
        if (normalizeInstancePath(session->m_currentConfig.instancePath) == want)
            return session;
    }
    return nullptr;
}

QList<GameLauncher*> GameLauncher::busySessions()
{
    QList<GameLauncher*> result;
    for (const QPointer<GameLauncher>& session : std::as_const(s_sessions)) {
        if (!session)
            continue;
        if (session->m_status == Launching || session->m_status == Running)
            result.append(session);
    }
    return result;
}

bool GameLauncher::anySessionBusy()
{
    return !busySessions().isEmpty();
}

GameLauncher::GameLauncher(QObject *parent)
    : QObject(parent),
      m_gameProcess(nullptr),
      m_status(Idle),
      m_errorAnalyzer(ErrorAnalyzer::instance()),
      m_processOutput(""),
      m_networkManager(new QNetworkAccessManager(this)),
      m_windowCheckTimer(nullptr),
      m_dynamicMaxConcurrent(MAX_COMPLETION_CONCURRENT),
      m_consecutiveErrors(0),
      m_downloadBytesSinceLastMeasure(0),
      m_currentDownloadSpeedBps(0.0),
      m_averageDownloadSpeedBps(0.0),
      m_speedMeasureCount(0),
      m_completionActivePriority(0)
{
    m_downloadSpeedTimer.start();
    m_lastProgressEmit.start();

    // 登记到多实例会话注册表（QPointer 自动感知对象销毁）
    s_sessions.append(QPointer<GameLauncher>(this));
}

GameLauncher::~GameLauncher()
{
    s_sessions.removeAll(QPointer<GameLauncher>(this));
    stopGame();
    // m_gameProcess 以 this 为 parent 创建（new QProcess(this)），由 Qt 父子机制自动释放，
    // 手动 delete 会与父对象销毁时的释放造成双重释放，故不在此删除。
}

GameLauncher::LaunchStatus GameLauncher::status() const
{
    return m_status;
}

QString GameLauncher::errorMessage() const
{
    return m_errorMessage;
}

bool GameLauncher::launchGame(const LaunchConfig& config, bool skipFileCompletion)
{
    if (m_status == Running || m_status == Launching) {
        m_errorMessage = "游戏已经在运行或正在启动中";
        return false;
    }

    m_currentConfig = config;
    // 每次新启动重置窗口出现标记
    m_gameStartedSuccessfully = false;
    // 每次新启动重置用户取消标记
    m_userCancelled = false;
    // 每次新启动重置 Java 缺失自救标记，并推进自救代数（失效旧的扫描超时定时器）
    m_javaRescueAttempted = false;
    m_rescueGeneration++;

    // 自动内存分配: 如果启用了自动分配，根据系统内存覆盖配置中的内存值
    if (SettingsManager::instance()->isAutoMemoryEnabled())
    {
        MemoryAllocationMode mode = SettingsManager::instance()->getMemoryAllocationMode();
        MemoryAllocation alloc = MemoryAllocator::instance()->calculateRecommendedAllocation(mode);

        // 多实例并行启动：推荐值按同时启动的会话数均分，避免每个游戏都拿满
        // 推荐内存导致系统内存超卖、双双崩到交换区。此处本会话尚未进入
        // Launching，busySessions() 不含自身，+1 把自己也算进去
        const int concurrentGames = GameLauncher::busySessions().size() + 1;

        m_currentConfig.minMemory = qMax(512, alloc.minMemoryMb / concurrentGames);
        m_currentConfig.maxMemory = qMax(m_currentConfig.minMemory,
                                         alloc.maxMemoryMb / concurrentGames);
        if (concurrentGames > 1) {
            emit launchDetailAdded(
                QString("检测到另有 %1 个游戏正在启动/运行，自动内存按 %2 个游戏均分")
                    .arg(concurrentGames - 1).arg(concurrentGames));
        }
        emit launchDetailAdded(
            QString("自动内存分配 [%1]: %2MB ~ %3MB (系统总内存: %4GB)")
                .arg(MemoryAllocator::modeDisplayName(mode))
                .arg(m_currentConfig.minMemory)
                .arg(m_currentConfig.maxMemory)
                .arg(alloc.totalSystemMemoryMb / 1024));
    }

    m_status = Launching;
    emit launchStatusChanged(m_status);
    emit launchProgressChanged(0, "准备启动游戏...");
    emit launchDetailAdded("开始启动游戏流程");

    // 启动前先优化内存：游戏进程还没起来，这时把整机闲置内存收一遍最划算
    // （PCL 的启动流程里也插了同样的「内存优化」一步）
    //
    // 整机扫一遍要几百毫秒，放在界面线程会让人以为卡死，所以交给后台线程跑，
    // 收完再把结果写进启动日志；后面的解压、写配置照常进行，互不耽误。
    if (SettingsManager::instance()->isOptimizeMemoryBeforeLaunchEnabled())
    {
        SystemTools::clearLauncherImageCaches();

        auto *watcher = new QFutureWatcher<MemoryOptimizeReport>(this);
        connect(watcher, &QFutureWatcher<MemoryOptimizeReport>::finished, this, [this, watcher]() {
            const MemoryOptimizeReport report = watcher->result();
            watcher->deleteLater();
            if (!report.supported)
            {
                emit launchDetailAdded("启动前内存优化：当前系统不支持，已跳过");
                return;
            }
            QString message = QString("启动前已优化内存，释放 %1 MB")
                                  .arg(report.headlineFreedBytes() / (1024 * 1024));
            if (report.processesTrimmed > 0)
            {
                message += QString("（顺手收了 %1 个后台程序的闲置内存）")
                               .arg(report.processesTrimmed);
            }
            if (report.systemCachePurged)
                message += "，系统缓存已清理";
            emit launchDetailAdded(message);
        });
        watcher->setFuture(QtConcurrent::run([]() {
            return SystemTools::optimizeMemoryDetailed(true, true);
        }));
    }

    // ── 缓存: 预计算路径，避免启动流程中重复 I/O ──
    // 参考 HMCL/ProjBobcat: 一次读取 version JSON，后续步骤复用
    {
        const QString& ip = config.instancePath;
        m_cachedGameDir = QDir(QFileInfo(ip).dir().absolutePath() + "/..").absolutePath();
        m_cachedBasePath = QFileInfo(ip).dir().absolutePath() + "/..";
    }

    // ── Fabric 版本 JSON 自愈 ──
    // 修复旧版安装器生成的缺少必需库（intermediary/ASM/mixin）的 Fabric 版本，
    // 需在下方合并缓存前执行（可能重写版本 JSON 并补齐库文件）
    FabricInstaller::repairIncompleteVersionJson(config.instancePath,
                                                 [this](const QString &msg) { emit launchDetailAdded(msg); });

    {
        const QString& ip = config.instancePath;
        QJsonObject rawJson = readVersionJson(ip);
        m_cachedMergedJson = mergeInheritsFromJson(ip, rawJson);
    }

    // Pre-check
    emit launchProgressChanged(5, "执行预检查...");
    if (!preCheck(config)) {
        m_status = Failed;
        emit launchStatusChanged(m_status);
        // 预检失败是配置问题（账户/路径/Java），不是游戏崩溃：
        // 不能发 gameCrashed，否则上层会当成"启动期崩溃"去补文件并重试，
        // 对配置错误毫无意义（还会连发多条错误通知）。
        return false;
    }
    emit launchProgressChanged(15, "预检查完成");

    // Handle Java path
    emit launchProgressChanged(20, "获取Java...");
#if defined(HARMONY_OS)
    // 鸿蒙不能 exec 应用私有目录里的 java，桌面端那套扫描在这里什么都找不到。
    // 启动前先把「运行依赖里已装好的 JDK」登记进 Java 列表，自动选择才看得到它。
    RuntimeDependencyManager::instance()->syncJavaRuntimes();
#endif
    QString javaPath = config.javaPath;
    qDebug() << "[GameLauncher]" << "收到 Java 路径：" << javaPath;

    if (javaPath == "auto") {
        emit launchDetailAdded("正在自动检测Java...");

        // ── 从版本 JSON 中读取实际版本号（而非靠路径正则猜测）──
        QString gameVersion = resolveVersionId(config.instancePath);

        // 版本 JSON 的 javaVersion.majorVersion 是官方声明的最低 Java 要求，
        // 新版本号规则（26.x）与快照都以此为准，缺失时回退到按版本号推算
        const int jsonJavaMajor =
            m_cachedMergedJson.value(QStringLiteral("javaVersion")).toObject()
                             .value(QStringLiteral("majorVersion")).toInt();

        // Find best Java version for the game version
        JavaInfo bestJavaInfo = findBestJavaVersion(gameVersion, jsonJavaMajor);

        // findBestJavaVersion 在没有满足约束的版本时会用"最高版本兜底"，
        // 这里再按需求区间严格复核：兜底出的 Java 不兼容同样算"没有合适的 Java"
        const JavaRequirement requirement = javaRequirementFor(gameVersion, jsonJavaMajor);
        const auto compatibleWithRequirement = [&requirement](const JavaInfo& info) {
            if (!info.valid) return false;
            const int major = javaMajorOf(info.version);
            return major >= requirement.minJava && major <= requirement.maxJava;
        };

        if (compatibleWithRequirement(bestJavaInfo)) {
            javaPath = bestJavaInfo.path;
            emit launchProgressChanged(25, QString("自动选择了Java: %1 (%2)").arg(bestJavaInfo.version).arg(bestJavaInfo.path));
            emit launchDetailAdded(QString("检测到Java版本: %1").arg(bestJavaInfo.version));
            emit launchDetailAdded(QString("Java路径: %1").arg(bestJavaInfo.path));
        } else {
            if (bestJavaInfo.valid) {
                emit launchDetailAdded(QString("检测到的 Java %1 与游戏版本 %2 的 Java 要求 (%3) 不兼容")
                    .arg(bestJavaInfo.version, gameVersion, requirement.rangeDesc()));
            }
            // Fallback to basic Java detection
            emit launchDetailAdded("未找到合适的Java版本，尝试基本检测...");
            JavaInfo basicJavaInfo = detectJava();
            if (compatibleWithRequirement(basicJavaInfo)) {
                javaPath = basicJavaInfo.path;
                emit launchProgressChanged(25, QString("使用基本检测到的Java: %1 (%2)").arg(basicJavaInfo.version).arg(basicJavaInfo.path));
                emit launchDetailAdded(QString("检测到Java版本: %1").arg(basicJavaInfo.version));
                emit launchDetailAdded(QString("Java路径: %1").arg(basicJavaInfo.path));
            } else if (RuntimeDependencyManager::isSupportedPlatform()) {
                // 手机端：有可下载的运行环境就引导一键安装；官方还没发布包时如实说明
                RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
                // 清单还没拉下来（依赖列表为空）时不能断言「尚未发布」，按「去装一个」引导
                const bool blocked = !deps->dependencies().isEmpty() && !deps->hasInstallableJava();
                m_errorMessage = blocked
                    ? QStringLiteral("手机端暂时还不能启动 Java 版：官方运行环境包尚未发布。下载实例、模组这些照常用，发布后会在这里提示安装。")
                    : QStringLiteral("未检测到 Java 运行环境，请到「设置 → 关于 → 运行依赖」一键安装后重试");
                m_status = Failed;
                emit launchStatusChanged(m_status);
                emit launchDetailAdded("错误: 未检测到Java");
                return false;
            } else {
                // 桌面端：先启动 Java 查找（全盘扫描），仍没有合适的 Java 就自动安装后继续启动
                beginJavaRescue(gameVersion, jsonJavaMajor);
                return true;
            }
        }
    } else {
        qDebug() << "[GameLauncher]" << "使用指定的 Java:" << javaPath;
        emit launchDetailAdded(QString("使用指定的Java路径: %1").arg(javaPath));
    }

    // Validate Java path
    emit launchDetailAdded("验证Java路径...");
    JavaInfo javaInfo;
    qWarning() << "[JavaPick] 启动用的 Java:" << javaPath;
    if (!validateJavaPath(javaPath, javaInfo)) {
#if defined(Q_OS_ANDROID)
        // 失败时把目录级校验的结论也打出来，便于定位是缺文件还是路径不对
        {
            const QString root = QFileInfo(QFileInfo(javaPath).absolutePath() + "/..").absoluteFilePath();
            qWarning() << "[JavaPick] 校验失败: 目录=" << root
                       << " JdkTree=" << QString::fromStdString(
                              bb::harmony::JvmHost::ValidateJdkTree(root.toStdString()));
        }
#endif
        if (RuntimeDependencyManager::isSupportedPlatform()) {
            RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
            // 同处：清单没拉下来时按「去装一个」引导，只有明确没有可下载包才说尚未发布
            const bool blocked = !deps->dependencies().isEmpty() && !deps->hasInstallableJava();
            m_errorMessage = blocked
                ? QStringLiteral("手机端暂时还不能启动 Java 版：官方运行环境包尚未发布。下载实例、模组这些照常用，发布后会在这里提示安装。")
                : QStringLiteral("Java 运行环境不可用，请到「设置 → 关于 → 运行依赖」重新安装后再试");
            m_status = Failed;
            emit launchStatusChanged(m_status);
            emit gameCrashed(m_errorMessage);
            emit launchDetailAdded("错误: Java路径无效");
            return false;
        }
        // 桌面端：指定的 Java 失效（被卸载/移动）同样视为 Java 缺失，
        // 转入自救流程（先查找、必要时自动安装）后继续启动
        emit launchDetailAdded(QString("错误: Java路径无效: %1").arg(javaPath));
        const QString gameVersion = resolveVersionId(config.instancePath);
        const int jsonJavaMajor =
            m_cachedMergedJson.value(QStringLiteral("javaVersion")).toObject()
                             .value(QStringLiteral("majorVersion")).toInt();
        beginJavaRescue(gameVersion, jsonJavaMajor);
        return true;
    }
    emit launchDetailAdded(QString("Java版本验证成功: %1").arg(javaInfo.version));

    // 32 位 JVM 的堆上限约 1.2~1.5GB，自动内存分配很容易超限，
    // JVM 会在初始化阶段直接退出（表现为游戏秒退、exit code 1），这里提前说清楚
    if (javaBitness(javaPath) == 32 && m_currentConfig.maxMemory > 1200)
    {
        const QString tip = QString("警告: 当前使用的是 32 位 Java，最大内存只能分配到约 1.2GB，"
                                    "而本次分配了 %1MB，游戏可能启动失败。请在设置里改用 64 位 Java。")
                                .arg(m_currentConfig.maxMemory);
        qWarning() << "[GameLauncher]" << tip;
        emit launchDetailAdded(tip);
    }

    emit launchProgressChanged(30, "Java验证完成");

    // ── 根据策略决定是否执行文件完整性检查与补全 ──
    if (skipFileCompletion) {
        // 首次启动: 跳过文件完整性检查与补全，直接进入后续启动步骤
        emit launchDetailAdded("首次启动: 跳过文件完整性检查与补全");
        emit launchProgressChanged(50, "跳过文件补全");
        proceedWithLaunch(config, javaPath);
        return true;
    }

    // 启动失败重试: 异步执行文件完整性检查并补全缺失文件，完成后再继续启动
    emit launchDetailAdded("启动失败重试: 将检查并补全缺失文件后重新启动");
    connect(this, &GameLauncher::fileCompletionFinished, this,
            [this, config, javaPath](bool success) -> void {
        // 断开连接，防止多次触发
        disconnect(this, &GameLauncher::fileCompletionFinished, this, nullptr);

        if (!success) {
            m_errorMessage = "下载缺失文件失败";
            m_status = Failed;
            emit launchStatusChanged(m_status);
            emit gameCrashed(m_errorMessage);
            return;
        }
        emit launchProgressChanged(50, "文件补全完成");
        proceedWithLaunch(config, javaPath);
    });

    // Start async file completion
    emit launchProgressChanged(35, "补全文件...");
    downloadMissingFiles(config.instancePath);
    return true;
}

void GameLauncher::proceedWithLaunch(const LaunchConfig& config, const QString& javaPath)
{
    // Extract natives (内部复用 m_cachedMergedJson)
    emit launchProgressChanged(50, "解压Natives文件...");
    if (!extractNatives(config.instancePath)) {
        m_errorMessage = "解压Natives文件失败";
        m_status = Failed;
        emit launchStatusChanged(m_status);
        emit gameCrashed(m_errorMessage);
        return;
    }
    emit launchProgressChanged(60, "Natives处理完成");

    // Execute custom commands
    emit launchProgressChanged(65, "执行自定义命令...");
    if (!executeCustomCommands()) {
        m_errorMessage = "执行自定义命令失败";
        m_status = Failed;
        emit launchStatusChanged(m_status);
        emit gameCrashed(m_errorMessage);
        return;
    }
    emit launchProgressChanged(70, "自定义命令执行完成");

    emit launchProgressChanged(75, "执行预启动处理...");
    if (!preLaunchProcessing(config)) {
        m_errorMessage = "预启动处理失败";
        m_status = Failed;
        emit launchStatusChanged(m_status);
        emit gameCrashed(m_errorMessage);
        return;
    }
    emit launchProgressChanged(80, "预启动处理完成");

    emit launchDetailAdded("构建启动命令...");
    QStringList args = buildLaunchCommand(config);
    emit launchProgressChanged(85, "构建启动命令...");
    emit launchDetailAdded(QString("内存分配: %1MB - %2MB").arg(config.minMemory).arg(config.maxMemory));

    // Output the actual launch command
    emit launchDetailAdded("启动命令:");
    QString command = javaPath + " " + args.join(" ");
    emit launchDetailAdded(command);

    // Clear previous process output
    m_processOutput.clear();

    // Prepare process
    if (!m_gameProcess) {
        m_gameProcess = new QProcess(this);
        connect(m_gameProcess, &QProcess::started, this, &GameLauncher::onProcessStarted);
        connect(m_gameProcess, static_cast<void(QProcess::*)(int, QProcess::ExitStatus)>(&QProcess::finished),
                this, &GameLauncher::onProcessFinished);
        connect(m_gameProcess, &QProcess::errorOccurred, this, &GameLauncher::onProcessError);
        connect(m_gameProcess, &QProcess::readyReadStandardOutput, this, &GameLauncher::onProcessOutput);
        connect(m_gameProcess, &QProcess::readyReadStandardError, this, &GameLauncher::onProcessOutput);
    }

    // Set working directory to .minecraft (Minecraft 需要工作目录为 .minecraft 根目录)
    m_gameProcess->setWorkingDirectory(m_cachedGameDir);
    emit launchDetailAdded(QString("工作目录: %1").arg(m_cachedGameDir));

    // ── 设置环境变量（HMCL/PCL2 兼容，复用外层 gameDir）──
    {
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        QString versionName = resolveJarName(config.instancePath, m_cachedMergedJson);

#ifndef Q_OS_ANDROID
        env.insert("APPDATA",       QDir::toNativeSeparators(QFileInfo(m_cachedGameDir).absolutePath()));
#endif
        env.insert("INST_NAME",     versionName);
        env.insert("INST_ID",       resolveVersionId(config.instancePath));
        env.insert("INST_DIR",      QDir::toNativeSeparators(config.instancePath));
        env.insert("INST_MC_DIR",   QDir::toNativeSeparators(m_cachedGameDir));
        env.insert("INST_JAVA",     QDir::toNativeSeparators(javaPath));

        m_gameProcess->setProcessEnvironment(env);
    }

    // Start process
    emit launchProgressChanged(85, "启动游戏进程...");
    emit launchDetailAdded("启动游戏进程...");
#if defined(HARMONY_OS)
    // 鸿蒙不能 exec 二进制：改走进程内 JVM，状态机与 QProcess 那条路保持一致
    if (!m_harmonyGame) {
        m_harmonyGame = new HarmonyGameProcess(this);
        connect(m_harmonyGame, &HarmonyGameProcess::started, this, &GameLauncher::onProcessStarted);
        connect(m_harmonyGame, &HarmonyGameProcess::launchDetail, this, [this](const QString& detail) {
            emit launchDetailAdded(detail);
        });
        connect(m_harmonyGame, &HarmonyGameProcess::failed, this, [this](const QString& detail) {
            if (m_harmonySurface) {
                m_harmonySurface->setInputEnabled(false);
            }
            if (m_userCancelled) {
                m_status = Stopped;
                emit launchStatusChanged(m_status);
                return;
            }
            m_errorMessage = QStringLiteral("游戏启动失败: %1").arg(detail);
            m_status = Failed;
            emit launchStatusChanged(m_status);
            emit gameCrashed(m_errorMessage);
        });
        connect(m_harmonyGame, &HarmonyGameProcess::finished, this, [this](int exitCode, const QString& detail) {
            if (m_harmonySurface) {
                m_harmonySurface->setInputEnabled(false);
            }
            if (m_userCancelled) {
                m_status = Stopped;
                emit launchStatusChanged(m_status);
                return;
            }
            if (!detail.isEmpty()) {
                emit launchDetailAdded(detail);
            }
            m_status = Stopped;
            emit gameStopped(exitCode);
            emit launchStatusChanged(m_status);
        });
        // 进程内 JVM 的输出不经过 QProcess 管道：从游戏日志文件增量读出来，
        // 既显示在启动日志页，也用于判断「游戏到底有没有开始跑」
        connect(m_harmonyGame, &HarmonyGameProcess::outputLine, this, [this](const QString& line) {
            static const QRegularExpression gameTimestampRE("^\\[\\d{1,2}:\\d{2}:\\d{2}\\]\\s*");
            QString trimmed = line.trimmed();
            trimmed.remove(gameTimestampRE);
            m_processOutput += line;
            m_processOutput += QLatin1Char('\n');
            emit launchDetailAdded(trimmed);
        });
    }
    {
        // 把当前窗口的 surface 与输入交给游戏原生层（libglfw），游戏就画在启动器这块窗口上
        if (!m_harmonySurface) {
            m_harmonySurface = new HarmonyGameSurface();
            const std::string appLibDir = bb::harmony::AppLibDirectory();
            const std::string glfwPath = bb::harmony::FindLibrary(appLibDir, "libglfw");
            const QString glfwPathQt = QString::fromStdString(glfwPath);

            QWindow* hostWindow = nullptr;
            const QWindowList windows = QApplication::topLevelWindows();
            for (QWindow* candidate : windows) {
                if (candidate && candidate->isVisible()) {
                    hostWindow = candidate;
                    break;
                }
            }

            QString surfaceError;
            if (!hostWindow) {
                emit launchDetailAdded("没有可见窗口，跳过游戏窗口注入");
            } else {
                m_harmonySurface->setParent(hostWindow);
                if (!m_harmonySurface->attach(glfwPathQt, &surfaceError)) {
                    emit launchDetailAdded(QStringLiteral("游戏窗口注入失败: %1").arg(surfaceError));
                } else if (!m_harmonySurface->bindWindow(hostWindow, &surfaceError)) {
                    emit launchDetailAdded(QStringLiteral("游戏窗口绑定失败: %1").arg(surfaceError));
                } else {
                    emit launchDetailAdded(
                        QStringLiteral("游戏窗口已交给原生层（libglfw=%1）")
                            .arg(glfwPathQt.isEmpty() ? QStringLiteral("libglfw.so") : glfwPathQt));
                }
            }
        }
        if (m_harmonySurface) {
            m_harmonySurface->setInputEnabled(true);
        }

        QString harmonyError;
        if (!m_harmonyGame->start(javaPath, args, m_cachedGameDir, &harmonyError)) {
            m_errorMessage = harmonyError;
            m_status = Failed;
            emit launchStatusChanged(m_status);
            emit gameCrashed(m_errorMessage);
            return;
        }
    }
#elif defined(Q_OS_ANDROID)
    // 安卓不允许 exec 应用数据目录里的二进制（Android 10+ 的 W^X 限制），
    // 所以「起一个 java 进程」这条路走不通：游戏主类直接在本进程的 JVM 里跑。
    // 输出走 stdout，会进 logcat 与启动器日志；崩溃详情带回界面。
    // 画面靠「图形层」（窗口层 libglfw.so + GL 翻译层 + LWJGL 原生库），
    // 由 utils/android/AndroidGraphicsLayer 解析、加载并把路径交给 LWJGL。
    {
        const QStringList launchArgs = args;
        const QString gameDir = m_cachedGameDir;
        const QString javaExe = javaPath;
        const int maxHeap = config.maxMemory;
        // 图形层要按游戏版本挑渲染层（1.17 起必须 OpenGL 3.2）
        const QString mcVersion = resolveVersionId(config.instancePath);

        QThread* gameThread = QThread::create([this, launchArgs, gameDir, javaExe, maxHeap, mcVersion]() {
            bb::harmony::JvmLaunchSpec spec;

            // java 可执行文件在 <jdk>/bin/java：jdkRoot 是它的上两级
            spec.jdkRoot = QFileInfo(QFileInfo(javaExe).absolutePath() + "/..")
                               .absoluteFilePath().toStdString();

            QString classPath;
            std::string mainClass;
            bool mainSeen = false;

            // 现代 MC 的启动行里，很多选项是「选项 + 值」两个参数（--add-opens / -p 等）。
            // 必须成对吃掉，否则值会被当成主类（实测就是 java.base/jdk.internal.misc=ALL-UNNAMED
            // 被当成了主类，JVM 创建也跟着失败）。
            const auto takesValue = [](const QString& arg) {
                static const QStringList kTwoPartOptions = {
                    QStringLiteral("-cp"), QStringLiteral("-classpath"),
                    QStringLiteral("--class-path"), QStringLiteral("-p"),
                    QStringLiteral("--module-path"), QStringLiteral("--upgrade-module-path"),
                    QStringLiteral("--add-modules"), QStringLiteral("--add-opens"),
                    QStringLiteral("--add-exports"), QStringLiteral("--add-reads"),
                    QStringLiteral("--patch-module"), QStringLiteral("--enable-native-access"),
                };
                return kTwoPartOptions.contains(arg);
            };

            for (int i = 0; i < launchArgs.size(); ++i) {
                const QString arg = launchArgs.at(i);
                if (!mainSeen) {
                    if ((arg == "-cp" || arg == "-classpath" || arg == "--class-path")
                        && i + 1 < launchArgs.size()) {
                        classPath = launchArgs.at(++i);
                        continue;
                    }
                    if (takesValue(arg) && i + 1 < launchArgs.size()) {
                        const QString value = launchArgs.at(++i);
                        if (arg == "-p" || arg == "--module-path"
                            || arg == "--upgrade-module-path") {
                            // 模块路径是「启动器级」参数，JNI 建虚拟机时不认；
                            // 类路径里已经带齐，忽略它并用 ignoreUnrecognized 兜底
                            qWarning() << "[AndroidLaunch] 忽略模块路径参数:" << value;
                        } else {
                            // HotSpot 接受 "--add-opens=值" 这种等号写法
                            spec.vmOptions.push_back(arg.toStdString() + "=" + value.toStdString());
                        }
                        continue;
                    }
                    if (arg.startsWith(QLatin1Char('-'))) {
                        spec.vmOptions.push_back(arg.toStdString());
                        continue;
                    }
                    mainClass = arg.toStdString();
                    mainSeen = true;
                    continue;
                }
                spec.appArgs.push_back(arg.toStdString());
            }
            // 类路径里的相对项要按游戏目录补全：进程内 JVM 的工作目录不是 .minecraft，
            // 相对项会让系统类加载器找不到任何 jar（表现就是「找不到主类」）
            {
                QStringList entries = classPath.split(QLatin1Char(':'), Qt::SkipEmptyParts);
                QStringList kept;
                kept.reserve(entries.size());
                for (QString& entry : entries) {
                    // 桌面平台的 LWJGL 原生库（windows/macos/linux）要剔除：
                    // 它们会让 LWJGL 报 "Platform/architecture mismatch"，甚至直接放弃初始化
                    // （真机日志里就是 org.lwjgl.vulkan 只看到 macos/x64、macos/arm64）。
                    const QString lower = entry.toLower();
                    if (lower.contains(QLatin1String("-natives-windows"))
                        || lower.contains(QLatin1String("-natives-macos"))
                        || lower.contains(QLatin1String("-natives-linux"))) {
                        continue;
                    }
                    if (!QDir::isAbsolutePath(entry)) {
                        entry = QDir(gameDir).absoluteFilePath(entry);
                    }
                    kept.append(entry);
                }
                entries = kept;

                // 用图形层包里的 LWJGL 3.4.1（jar + 同版本安卓原生库）替换实例里的桌面版：
                // 桌面版 LWJGL 会去找 windows/macos 原生库，和图形层包里的安卓原生库版本也对不上
                // （真机日志：Incompatible Java and native library versions detected）。
                {
                    // 图形层包里自带 LWJGL jar。拼 classpath 之前必须先铺到 natives/lwjgl，
                    // 否则刚装完图形层包的第一次启动还会拿到桌面版 LWJGL，游戏会起不来。
                    {
                        const QString jarDir =
                            QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                            + QStringLiteral("/BlockBox/natives/")
                            + QSysInfo::currentCpuArchitecture()
                            + QStringLiteral("/lwjgl");
                        const AndroidGraphicsLayer::Layer layer =
                            AndroidGraphicsLayer::resolve(mcVersion);
                        if (layer.isUsable()) {
                            QDir().mkpath(jarDir);
                            QDirIterator jars(layer.dir, { QStringLiteral("*.jar") },
                                              QDir::Files, QDirIterator::Subdirectories);
                            while (jars.hasNext()) {
                                const QString src = jars.next();
                                const QString target = jarDir + QLatin1Char('/')
                                                       + QFileInfo(src).fileName();
                                if (QFileInfo::exists(target)
                                    && QFileInfo(target).size() == QFileInfo(src).size()) {
                                    continue;
                                }
                                QFile::remove(target);
                                QFile::copy(src, target);
                            }
                        }
                    }
                    const QDir lwjglDir(QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                                        + QStringLiteral("/BlockBox/natives/")
                                        + QSysInfo::currentCpuArchitecture()
                                        + QStringLiteral("/lwjgl"));
                    const QFileInfoList jars = lwjglDir.entryInfoList({ QStringLiteral("*.jar") }, QDir::Files);
                    if (!jars.isEmpty()) {
                        QStringList replaced;
                        for (const QString& entry : entries) {
                            if (entry.contains(QLatin1String("/org/lwjgl/"))) {
                                continue;
                            }
                            replaced.append(entry);
                        }
                        for (const QFileInfo& jar : jars) {
                            replaced.append(jar.absoluteFilePath());
                        }
                        entries = replaced;
                        qWarning() << "[AndroidLaunch] 已用安卓版 LWJGL 3.4.1 替换桌面版，jar 数:"
                                   << jars.size();
                    }
                }

                classPath = entries.join(QLatin1Char(':'));
                qWarning() << "[AndroidLaunch] classpath 前两项:"
                           << (entries.isEmpty() ? QStringLiteral("(空)") : entries.first())
                           << (entries.size() > 1 ? entries.at(1) : QString());
            }

            spec.classPath = classPath.toStdString();

            // 诊断：把 classpath 落一份到游戏目录，方便核对到底传了哪些 jar
            {
                QFile cpDump(gameDir + QStringLiteral("/classpath_debug.txt"));
                if (cpDump.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                    QTextStream out(&cpDump);
                    out << classPath << QLatin1Char('\n');
                }
            }
            spec.mainClass = mainClass;

            // 堆上限：安卓上按整机内存收一收。实例配置里常写着 4G/8G（电脑思维），
            // 手机上直接交给 JVM 会以 ENOMEM(-5) 失败；这里取「请求值」和「内存的一半、
            // 最多 2560MB」的较小者，并把启动行里原有的 -Xmx/-Xms 一并改写掉。
            int heapMb = maxHeap > 0 ? maxHeap : 1024;
            {
                QFile meminfo(QStringLiteral("/proc/meminfo"));
                if (meminfo.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    const QString text = QString::fromLatin1(meminfo.readAll());
                    static const QRegularExpression totalRe(
                        QStringLiteral("MemTotal:\\s*(\\d+)\\s*kB"));
                    static const QRegularExpression availRe(
                        QStringLiteral("MemAvailable:\\s*(\\d+)\\s*kB"));
                    int totalMb = 0;
                    int availableMb = 0;
                    const auto totalMatch = totalRe.match(text);
                    if (totalMatch.hasMatch()) {
                        totalMb = static_cast<int>(totalMatch.captured(1).toLong() / 1024);
                    }
                    const auto availMatch = availRe.match(text);
                    if (availMatch.hasMatch()) {
                        availableMb = static_cast<int>(availMatch.captured(1).toLong() / 1024);
                    }
                    if (totalMb > 0) {
                        // 安卓上给游戏开大堆会把整个进程弄没（实测 768MB 起 5 秒内静默消失，
                        // 512MB 能稳定存活）。这里封顶 512MB，地板 384MB。
                        const int base = availableMb > 0 ? availableMb : totalMb;
                        const int cap = qBound(384, base / 2, 512);
                        heapMb = qMin(heapMb, cap);
                    }
                }
            }
            spec.maxHeapMb = heapMb;

            // 命令里自带的 -Xmx/-Xms 直接改成上面算好的值（否则 JVM 取第一个，白算）
            for (std::string& option : spec.vmOptions) {
                if (option.rfind("-Xmx", 0) == 0) {
                    option = "-Xmx" + std::to_string(heapMb) + "m";
                } else if (option.rfind("-Xms", 0) == 0) {
                    // 安卓上开局就预留几百 MB 会直接失败，先给小的，按需再涨
                    option = "-Xms" + std::to_string(qMin(heapMb, 128)) + "m";
                }
            }

            // 过滤掉「桌面专用」的 VM 选项：这些在安卓版 OpenJDK 上会让虚拟机
            // 直接 abort（真机表现为进程静默消失、连 tombstone 都没有）。
            // 参考 Pojav / FCL / Zalith 的做法：只保留 -Xmx/-Xms/-D 与少量通用 -XX。
            {
                std::vector<std::string> kept;
                kept.reserve(spec.vmOptions.size() + 2);
                static const char* kDropPrefixes[] = {
                    "-XX",  // 安卓版 OpenJDK 上 GC/JIT 的调优项很容易把 VM 弄挂（实测
                            // -XX:+UseG1GC 在 512MB 堆下会让进程静默消失），一律不带
                    "--enable-native-access",  // 启动器级选项，JNI 建 VM 时不认
                    "-javaagent:", "-agentlib:",
                };
                for (const std::string& option : spec.vmOptions) {
                    bool drop = false;
                    for (const char* prefix : kDropPrefixes) {
                        if (option.rfind(prefix, 0) == 0) {
                            drop = true;
                            break;
                        }
                    }
                    if (!drop) {
                        kept.push_back(option);
                    }
                }
                spec.vmOptions.swap(kept);
                // -Xrs：让 JVM 不接管信号，避免和 ART / Qt 的信号处理打架
                spec.vmOptions.push_back("-Xrs");
            }

            // 二分定位用：数据目录下放 jvm_options_mode.txt，按行写
            //   min → 只保留 -Xmx（最小集，用来确认「VM 本身能起来」）
            //   d   → 只保留 -D 开头的系统属性
            //   xd  → 保留 -D 与 -X（不含 -XX）
            //   其它/空 → 全量（正常行为）
            {
                QString mode;
                QFile modeFile(gameDir + QStringLiteral("/jvm_options_mode.txt"));
                if (modeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    mode = QString::fromUtf8(modeFile.readAll()).trimmed();
                }
                if (!mode.isEmpty()) {
                    std::vector<std::string> kept;
                    for (const std::string& option : spec.vmOptions) {
                        const bool isD = option.rfind("-D", 0) == 0;
                        const bool isX = option.rfind("-X", 0) == 0;
                        const bool isXX = option.rfind("-XX", 0) == 0;
                        bool keep = true;
                        if (mode == QLatin1String("min")) {
                            keep = option.rfind("-Xmx", 0) == 0;
                        } else if (mode.startsWith(QLatin1String("heap"))) {
                            // heap256 / heap384 …：只留一个指定大小的 -Xmx，
                            // 用来二分「安卓上多大的堆会把 VM 弄挂」
                            keep = option.rfind("-Xmx", 0) == 0;
                            if (keep) {
                                const int mb = mode.mid(4).toInt();
                                kept.push_back("-Xmx" + std::to_string(mb > 0 ? mb : 128) + "m");
                                continue;
                            }
                        } else if (mode == QLatin1String("tiny")) {
                            // 极端最小集：只留一个 128MB 的 -Xmx，用来验证
                            // 「是不是大堆在安卓上直接把 VM 弄挂」
                            keep = option.rfind("-Xmx", 0) == 0;
                            if (keep) {
                                kept.push_back("-Xmx128m");
                                continue;
                            }
                        } else if (mode == QLatin1String("d")) {
                            keep = isD;
                        } else if (mode == QLatin1String("xd")) {
                            keep = isD || (isX && !isXX);
                        }
                        if (keep) {
                            kept.push_back(option);
                        }
                    }
                    spec.vmOptions.swap(kept);
                    qWarning() << "[AndroidLaunch] VM 选项模式:" << mode
                               << " 最终条数:" << spec.vmOptions.size();
                }
            }
            bool hasHeap = false;
            for (const std::string& option : spec.vmOptions) {
                if (option.rfind("-Xmx", 0) == 0) {
                    hasHeap = true;
                }
            }
            if (!hasHeap) {
                spec.vmOptions.push_back("-Xmx" + std::to_string(heapMb) + "m");
            }
            spec.ignoreUnrecognizedOptions = true;
            qWarning() << "[AndroidLaunch] 主类=" << QString::fromStdString(spec.mainClass)
                       << " classpath 长度=" << classPath.size()
                       << " 游戏参数=" << spec.appArgs.size()
                       << " VM 参数=" << spec.vmOptions.size()
                       << " 堆=" << heapMb << "MB";
            for (const std::string& option : spec.vmOptions) {
                qWarning() << "[AndroidLaunch] VM 选项:" << QString::fromStdString(option);
            }

            // JVM 自己的报错只会写 stderr（安卓上默认看不到）：临时把 1/2 号 fd 指到文件里，
            // 起不来时能直接读到 HotSpot 的原话（"Unrecognized VM option" / OOM 等）
            const QString jvmLogPath = gameDir + QStringLiteral("/jvm_stderr.log");
            {
                const QByteArray pathBytes = jvmLogPath.toUtf8();
                const int fd = ::open(pathBytes.constData(), O_WRONLY | O_CREAT | O_TRUNC, 0644);
                {
                    chmod(pathBytes.constData(), 0644);   // 让用户在文件管理器里能直接打开
                }
                if (fd >= 0) {
                    ::dup2(fd, 1);
                    ::dup2(fd, 2);
                    ::close(fd);
                }
            }

            // 原生库落点：内部目录下的 natives/<abi>
            // （外部存储的 .so 会被 linker 的 namespace 拒绝，必须放内部目录）
            const QString abi = QSysInfo::currentCpuArchitecture();
            const QString nativesDir =
                QStandardPaths::writableLocation(QStandardPaths::AppDataLocation)
                + QStringLiteral("/BlockBox/natives/") + abi;
            QDir().mkpath(nativesDir);

            // 首次启动时把用户/调试放进 <数据目录>/natives/<abi> 的库搬进来
            const QString dropDir =
                QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation)
                + QStringLiteral("/Android/data/%1/files/BlockBox/natives/")
                      .arg(QStringLiteral("com.blockbox.launcher"))
                + abi;
            if (QDir(dropDir).exists() && QDir(nativesDir).entryList(QDir::Files).isEmpty()) {
                QDirIterator it(dropDir, QDir::Files, QDirIterator::Subdirectories);
                while (it.hasNext()) {
                    const QString src = it.next();
                    const QString rel = QDir(dropDir).relativeFilePath(src);
                    const QString target = nativesDir + QLatin1Char('/') + rel;
                    QDir().mkpath(QFileInfo(target).absolutePath());
                    QFile::copy(src, target);
                    QFile::setPermissions(target, QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                                      | QFileDevice::ReadGroup);
                }
            }

            // 原生库搜索路径：内部目录 + 应用自己的 lib 目录
            // （APK 里的 lib/<abi> 在 linker 白名单内，LWJGL/SDL 可以直接从那里加载）
            QStringList nativeSearch;
            nativeSearch << nativesDir;
            // LWJGL 的原生库和 jar 放在 natives/<abi>/lwjgl/ 子目录里，也要在搜索路径内
            nativeSearch << (nativesDir + QStringLiteral("/lwjgl"));
            {
                const QString appLibDir = QCoreApplication::applicationDirPath();
                if (!appLibDir.isEmpty() && !nativeSearch.contains(appLibDir)) {
                    nativeSearch << appLibDir;
                }
            }
            spec.nativesDir = nativeSearch.join(QLatin1Char(':')).toStdString();

            // 启动环境快照：把原生库目录、类路径、VM 参数落到 crash-reports，
            // 真机上出事时用户发这一个文件就能定位，不用来回猜。
            {
                const QString envDir = gameDir + QStringLiteral("/crash-reports");
                QDir().mkpath(envDir);
                QFile env(envDir + QStringLiteral("/launch-env.txt"));
                if (env.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                    QTextStream out(&env);
                    out << "game_dir=" << gameDir << "\n";
                    out << "natives=" << nativesDir << "\n";
                    out << "\n[natives]\n";
                    const QDir nd(nativesDir);
                    for (const QFileInfo& f : nd.entryInfoList(QDir::Files)) {
                        out << f.fileName() << "  " << f.size() << "\n";
                    }
                    if (QDir(nativesDir + QStringLiteral("/lwjgl")).exists()) {
                        out << "\n[natives/lwjgl]\n";
                        const QDir ndl(nativesDir + QStringLiteral("/lwjgl"));
                        for (const QFileInfo& f : ndl.entryInfoList(QDir::Files)) {
                            out << f.fileName() << "  " << f.size() << "\n";
                        }
                    }
                    out << "\n[classpath]\n";
                    for (const QString& entry : classPath.split(QLatin1Char(':'), Qt::SkipEmptyParts)) {
                        out << entry << "\n";
                    }
                    out << "\n[vm_options]\n";
                    for (const std::string& option : spec.vmOptions) {
                        out << QString::fromStdString(option) << "\n";
                    }
                }
            }

            // ── 图形层（窗口层 / GL 翻译层 / LWJGL 原生库与 jar）──
            // 不再随 APK 内置，而是从应用私有目录里的「图形层包」来（按需下载）。
            // 启动前把包里的库与 jar 铺到内部 natives 目录：后面的预加载、
            // LWJGL 的 librarypath 和 classpath 替换都按这个目录找。
            {
                const AndroidGraphicsLayer::Layer layer =
                    AndroidGraphicsLayer::resolve(mcVersion);
                if (!layer.isUsable()) {
                    qWarning() << "[AndroidLaunch] 图形层还没装好:" << layer.detail;
                } else if (layer.source == AndroidGraphicsLayer::Source::Bundled) {
                    // 图形层来自 APK 的 lib 目录：这些库用 System.loadLibrary 就能拿到，
                    // 不需要（也不能）从应用数据目录铺开——否则 LWJGL 会按绝对路径去
                    // dlopen 应用数据目录，被匿名命名空间拒绝。
                    // 顺手把 natives 里的旧 .so 清掉，逼 LWJGL 回退到 loadLibrary。
                    int removed = 0;
                    for (const QString& dir : { nativesDir, nativesDir + QStringLiteral("/lwjgl") }) {
                        for (const QString& stale : QDir(dir).entryList(
                                 { QStringLiteral("lib*.so") }, QDir::Files)) {
                            if (QFile::remove(QDir(dir).filePath(stale))) {
                                ++removed;
                            }
                        }
                    }
                    qWarning() << "[AndroidLaunch] 图形层用 APK lib 内置版本，清理 natives 旧库:" << removed;
                    // 但 libbbsdl.so 必须留在 natives 里：游戏那边的 CallbackBridge 补丁按
                    // natives/<abi>/libbbsdl.so 这个路径加载它来调 SDL_SetMainReady。
                    {
                        const QString src = QCoreApplication::applicationDirPath()
                        + QStringLiteral("/libbbsdl.so");
                        const QString dst = nativesDir + QStringLiteral("/libbbsdl.so");
                        if (QFileInfo::exists(src) && !QFileInfo::exists(dst)) {
                            QFile::copy(src, dst);
                        }
                    }
                } else {
                    // 清掉可能残留的旧版 LWJGL 原生库（早期版本放在主目录里，
                    // 新版放在 lwjgl/ 子目录，两套混着会让 LWJGL 加载到不匹配的那份）
                    for (const QString& stale : QDir(nativesDir).entryList(
                             { QStringLiteral("liblwjgl*.so") }, QDir::Files)) {
                        QFile::remove(nativesDir + QLatin1Char('/') + stale);
                    }

                    const QString lwjglDir = nativesDir + QStringLiteral("/lwjgl");
                    QDir().mkpath(lwjglDir);
                    const QStringList libDirs = {layer.dir, layer.dir + QStringLiteral("/lib")};
                    int copiedLibs = 0;
                    for (const QString& srcDir : libDirs) {
                        const QDir dir(srcDir);
                        if (!dir.exists())
                            continue;
                        for (const QFileInfo& file : dir.entryInfoList(
                                 { QStringLiteral("*.so") }, QDir::Files)) {
                            const QString name = file.fileName();
                            // LWJGL 自己的原生库与它的依赖放 lwjgl/，其余运行库放根下；
                            // 预加载清单和 LWJGL 的搜索路径都是按这个位置找的
                            const bool lwjglSide = name.startsWith(QStringLiteral("liblwjgl"))
                                                   || name == QStringLiteral("libfreetype.so")
                                                   || name == QStringLiteral("libshaderc.so");
                            const QString target = (lwjglSide ? lwjglDir : nativesDir)
                                                   + QLatin1Char('/') + name;
                            if (QFileInfo::exists(target)
                                && QFileInfo(target).size() == file.size()) {
                                continue;
                            }
                            QFile::remove(target);
                            if (QFile::copy(file.absoluteFilePath(), target))
                                ++copiedLibs;
                        }
                    }

                    // LWJGL 的 jar：classpath 替换只认 nativesDir/lwjgl 里的 jar，
                    // 所以从图形层包里一起铺过来
                    int copiedJars = 0;
                    QDirIterator jars(layer.dir, { QStringLiteral("*.jar") },
                                      QDir::Files, QDirIterator::Subdirectories);
                    while (jars.hasNext()) {
                        const QString src = jars.next();
                        const QString target = lwjglDir + QLatin1Char('/')
                                               + QFileInfo(src).fileName();
                        if (QFileInfo::exists(target)
                            && QFileInfo(target).size() == QFileInfo(src).size()) {
                            continue;
                        }
                        QFile::remove(target);
                        if (QFile::copy(src, target))
                            ++copiedJars;
                    }
                    qWarning() << "[AndroidLaunch] 已从图形层包铺开原生库:" << copiedLibs
                               << "jar:" << copiedJars << "来源:" << layer.dir;
                }
            }

            // 游戏目录下的 logs/ 要先建好：log4j 打开 logs/latest.log 失败会直接中断启动
            QDir().mkpath(gameDir + QStringLiteral("/logs"));

                // 图形层原生库必须由「启动器自己的原生代码」预加载：
                // 游戏类是由 URLClassLoader 加载的，它调 System.load 会被安卓放进匿名
                // linker 命名空间，读不到应用数据目录里的 .so（真机报 not accessible for the
                // namespace "(anonymous)"）；这里先用应用自己的命名空间 dlopen 一遍，
                // 之后游戏侧再按同一个名字加载就能命中已加载的映像。
                {
                    const QStringList preload = {
                        nativesDir + QStringLiteral("/libc++_shared.so"),
                        nativesDir + QStringLiteral("/libSDL3.so"),
                        nativesDir + QStringLiteral("/lwjgl/liblwjgl.so"),
                        nativesDir + QStringLiteral("/lwjgl/liblwjgl_opengl.so"),
                        nativesDir + QStringLiteral("/lwjgl/liblwjgl_stb.so"),
                        nativesDir + QStringLiteral("/lwjgl/liblwjgl_tinyfd.so"),
                        nativesDir + QStringLiteral("/lwjgl/liblwjgl_vma.so"),
                        nativesDir + QStringLiteral("/lwjgl/liblwjgl_nanovg.so"),
                        nativesDir + QStringLiteral("/lwjgl/liblwjgl_spng.so"),
                        nativesDir + QStringLiteral("/lwjgl/libfreetype.so"),
                        nativesDir + QStringLiteral("/lwjgl/libshaderc.so"),
                        nativesDir + QStringLiteral("/libopenal.so"),
                        nativesDir + QStringLiteral("/libgl4es_114.so"),
                        nativesDir + QStringLiteral("/libng_gl4es.so"),
                        nativesDir + QStringLiteral("/libshaderconv.so"),
                        nativesDir + QStringLiteral("/libjnidispatch.so"),
                    };
                    int loaded = 0;
                    for (const QString& lib : preload) {
                        if (!QFileInfo::exists(lib)) {
                            continue;
                        }
                        if (dlopen(lib.toUtf8().constData(), RTLD_NOW | RTLD_GLOBAL)) {
                            ++loaded;
                        }
                    }
                    qWarning() << "[AndroidLaunch] 已预加载图形层原生库:" << loaded;
                    // SDL 要求「自带 main 的应用」在建窗口之前先调一次 SDL_SetMainReady()，
                    // 否则 SDL_Init 会直接报 "Application didn't initialize properly ... SDL_main.h"。
                    {
                        for (const QString& sdlPath : { QCoreApplication::applicationDirPath() + QStringLiteral("/libSDL3.so"),
                                                       nativesDir + QStringLiteral("/libSDL3.so") }) {
                            if (!QFileInfo::exists(sdlPath)) {
                                continue;
                            }
                            void* sdlHandle = dlopen(sdlPath.toUtf8().constData(), RTLD_NOW | RTLD_GLOBAL);
                            if (!sdlHandle) {
                                continue;
                            }
                            using SetMainReadyFn = void (*)();
                            SetMainReadyFn setMainReady = reinterpret_cast<SetMainReadyFn>(dlsym(sdlHandle, "SDL_SetMainReady"));
                            if (setMainReady) {
                                setMainReady();
                                qWarning() << "[AndroidLaunch] 已调用 SDL_SetMainReady:" << sdlPath;
                            }
                            break;
                        }
                    }
                }
            // LWJGL / JNA / netty 的平台库目录也要改到内部目录：
            // 启动行里原始值是实例目录（外部存储），dlopen 会被 linker 的 namespace 拒绝
            // （真机与模拟器上都实测到 "not accessible for the namespace"）。
            {
                const QByteArray nativePath = nativeSearch.join(QLatin1Char(':')).toUtf8();
                std::vector<std::string> rewritten;
                rewritten.reserve(spec.vmOptions.size());
                for (const std::string& option : spec.vmOptions) {
                    const std::string internal = nativePath.constData();
                    if (option.rfind("-Djava.library.path=", 0) == 0
                        || option.rfind("-Dorg.lwjgl.librarypath=", 0) == 0
                        || option.rfind("-Dorg.lwjgl.system.SharedLibraryExtractPath=", 0) == 0
                        || option.rfind("-Djna.tmpdir=", 0) == 0
                        || option.rfind("-Dio.netty.native.workdir=", 0) == 0) {
                        const std::string key = option.substr(0, option.find('=') + 1);
                        rewritten.push_back(key + internal);
                        continue;
                    }
                    rewritten.push_back(option);
                }
                spec.vmOptions.swap(rewritten);
            }
            // JNA 要用图形层包里的安卓版原生库，默认它会把桌面版从 jar 里解出来（dlopen 必失败）
            spec.vmOptions.push_back("-Djna.boot.library.path=" + nativeSearch.join(QLatin1Char(':')).toStdString());
            spec.vmOptions.push_back("-Djna.library.path=" + nativeSearch.join(QLatin1Char(':')).toStdString());
            spec.vmOptions.push_back("-Duser.dir=" + gameDir.toStdString());
            // LWJGL 在 Linux 平台会先按 org.lwjgl.librarypath 找 liblwjgl_opengl.so 等；
            // 不给的话它会去 SharedLibraryExtractPath/版本目录里找（真机报 3.4.1-snapshot 不存在）。
            spec.vmOptions.push_back("-Dorg.lwjgl.librarypath=" + nativeSearch.join(QLatin1Char(58)).toStdString());
                spec.vmOptions.push_back(QStringLiteral("-Dbb.nativeDir=").toStdString() + QCoreApplication::applicationDirPath().toStdString());

            // 启动前打个标记：进程内 JVM 一旦半路挂掉，进程会直接消失，
            // 下一次启动看到这个标记就知道「上一轮没善终」，把游戏的 stderr 尾部
            // 存成一份可读报告，用户只要发这一个文件就能定位问题。
            const QString launchMarker = gameDir + QStringLiteral("/.bb_launch_marker");
            {
                QFile marker(launchMarker);
                if (marker.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                    marker.write(QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toUtf8());
                }
            }

            const auto post = [this](const QString& text) {
                QMetaObject::invokeMethod(
                    this, [this, text]() { emit launchDetailAdded(text); }, Qt::QueuedConnection);
            };

            // ── 分进程模式（Pojav 式）──
            // 数据目录里放 child_process.flag 时，游戏跑在独立进程里：
            // libbbexec.so 在应用 lib 目录（可执行），自己 dlopen libjvm 起 JVM。
            // 这样游戏崩溃/退出不会带走启动器，Qt 的图形状态也不会被污染。
            {
                const QString flagFile = gameDir + QStringLiteral("/../child_process.flag");
                if (QFileInfo::exists(flagFile)) {
                    const QString execPath =
                        QCoreApplication::applicationDirPath() + QStringLiteral("/libbbexec.so");
                    const QString argsPath = gameDir + QStringLiteral("/.bbexec_args");
                    QFile argsFile(argsPath);
                    if (argsFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                        QTextStream out(&argsFile);
                        for (const std::string& option : spec.vmOptions) {
                            out << QString::fromStdString(option) << QLatin1Char('\n');
                        }
                        out << QString::fromStdString(spec.classPath) << QLatin1Char('\n');
                    }
                    argsFile.close();

                    // 游戏参数单独一份文件（一行一个），交给 bbexec 转成 String[]
                    const QString appArgsPath = gameDir + QStringLiteral("/.bbexec_appargs");
                    {
                        QFile appArgsFile(appArgsPath);
                        if (appArgsFile.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                            QTextStream out(&appArgsFile);
                            for (const std::string& arg : spec.appArgs) {
                                out << QString::fromStdString(arg) << QLatin1Char('\n');
                            }
                        }
                    }

                    const QString jvmSo = QString::fromStdString(spec.jdkRoot)
                                          + QStringLiteral("/lib/server/libjvm.so");
                    const QString mainClass = QString::fromStdString(spec.mainClass);
                    const QString workDir = gameDir;

                    post(QStringLiteral("分进程模式：正在启动游戏进程…"));

                    // QProcess 必须在主线程创建与启动（安卓上 IO 线程没有事件循环，
                    // 在启动线程里 start() 会一直卡住）
                    QMetaObject::invokeMethod(this, [this, execPath, argsPath, jvmSo, mainClass, appArgsPath, workDir]() {
                        qWarning() << "[AndroidLaunch] 分进程: 启动" << execPath;
                        auto* process = new QProcess(this);
                        process->setProgram(execPath);
                        process->setArguments({ jvmSo, argsPath, mainClass, appArgsPath });
                        process->setProcessChannelMode(QProcess::MergedChannels);
                        process->setWorkingDirectory(workDir);

                        connect(process, &QProcess::started, this, [this]() {
                            m_status = Running;
                            emit launchStatusChanged(m_status);
                            emit launchDetailAdded(QStringLiteral("游戏进程已启动"));
                        });
                        connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError) {
                            qWarning() << "[AndroidLaunch] 分进程错误:" << process->errorString();
                            emit launchDetailAdded(QStringLiteral("分进程启动失败：%1").arg(process->errorString()));
                        });
                        connect(process, &QProcess::readyRead, this, [this, process, workDir]() {
                            const QByteArray chunk = process->readAll();
                            emit launchDetailAdded(QString::fromLocal8Bit(chunk));
                            QFile log(workDir + QStringLiteral("/jvm_stderr.log"));
                            if (log.open(QIODevice::Append)) {
                                log.write(chunk);
                            }
                        });
                        connect(process, QOverload<int, QProcess::ExitStatus>::of(&QProcess::finished),
                                this, [this, process](int code, QProcess::ExitStatus) {
                                    qWarning() << "[AndroidLaunch] 游戏进程退出:" << code;
                                    emit launchDetailAdded(QStringLiteral("游戏进程已退出（%1）").arg(code));
                                    process->deleteLater();
                                });
                        process->start();
                    }, Qt::QueuedConnection);

                    return;
                }
            }

            // ── 图形层：窗口层 + GL 翻译层 + LWJGL 原生库 ──
            // 先把它加载进进程（依赖库优先）：这样 LWJGL 之后按同一条路径加载时
            // 命中已加载的实例，不会因为 NEEDED 库搜不到而失败；加载失败也能在
            // 起 JVM 之前把原因说清楚（进程内 JVM 失败的表现是整进程消失，什么都看不到）。
            AndroidGraphicsLayer::Layer graphicsLayer = AndroidGraphicsLayer::resolve(mcVersion);
            {
                QString graphicsError;
                const bool checkBeforeLaunch = MobileGraphicsSettings::autoPrepare();
                bool graphicsOk = graphicsLayer.isUsable();
                // 库一律加载一遍（依赖库要先进进程）；「启动前检查」只决定失败时拦不拦
                if (graphicsOk)
                    graphicsOk = AndroidGraphicsLayer::prepare(graphicsLayer, &graphicsError);
                if (!graphicsOk) {
                    if (graphicsError.isEmpty())
                        graphicsError = graphicsLayer.detail;
                    post(QStringLiteral("图形层不可用：%1").arg(graphicsError));
                    if (checkBeforeLaunch) {
                        // 关掉「启动前检查」的用户可以照旧启动（自己知道在调什么）；
                        // 默认开着时就别起 JVM 了：进程内 JVM 半途失败的表现是整进程消失
                        {
                            QJniEnvironment hideEnv;
                            if (hideEnv.jniEnv() != nullptr) {
                                QJniObject activity = QNativeInterface::QAndroidApplication::context();
                                activity.callMethod<void>("hideGameSurface");
                            }
                        }
                        QMetaObject::invokeMethod(
                            this,
                            [this, graphicsError]() {
                                if (m_userCancelled) {
                                    m_status = Stopped;
                                    emit launchStatusChanged(m_status);
                                    return;
                                }
                                m_errorMessage = QStringLiteral(
                                    "游戏需要图形层才能出画面，但现在用不了：%1\n"
                                    "可以到「设置 → 图形层」安装 / 更新图形层包后再试。")
                                    .arg(graphicsError);
                                m_status = Failed;
                                emit launchStatusChanged(m_status);
                                emit gameCrashed(m_errorMessage);
                            },
                            Qt::QueuedConnection);
                        return;
                    }
                } else {
                    post(QStringLiteral("图形层：%1（%2）")
                             .arg(graphicsLayer.detail, graphicsLayer.dir));
                }
                for (const QString& option : AndroidGraphicsLayer::vmOptions(graphicsLayer)) {
                    spec.vmOptions.push_back(option.toStdString());
                }
                for (const QString& entry : AndroidGraphicsLayer::environment(graphicsLayer)) {
                    const int split = entry.indexOf(QLatin1Char('='));
                    if (split <= 0) {
                        continue;
                    }
                    ::setenv(entry.left(split).toUtf8().constData(),
                             entry.mid(split + 1).toUtf8().constData(), 1);
                    qWarning() << "[AndroidLaunch] 图形层环境变量:" << entry;
                }
            }

        // ── 分进程：游戏在 :game 进程的 GameActivity（SDLActivity 子类）里跑 ──
        // 启动器（Qt 界面）留在主进程；游戏（嵌入式 JVM + SDL3）在独立进程里，
        // GL / ART 线程状态彻底分开：游戏崩了也不会带走启动器，界面重绘也不打架。
        {
            const QString argsPath = gameDir + QStringLiteral("/.bbexec_args");
            {
                QFile f(argsPath);
                if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                    QTextStream out(&f);
                    for (const std::string& option : spec.vmOptions) {
                        out << QString::fromStdString(option) << QLatin1Char('\n');
                    }
                    out << QString::fromStdString(spec.classPath) << QLatin1Char('\n');
                }
            }
            const QString appArgsPath = gameDir + QStringLiteral("/.bbexec_appargs");
            {
                QFile f(appArgsPath);
                if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                    QTextStream out(&f);
                    for (const std::string& arg : spec.appArgs) {
                        out << QString::fromStdString(arg) << QLatin1Char('\n');
                    }
                }
            }
            const QString envPath = gameDir + QStringLiteral("/.bbgame_env");
            {
                QFile f(envPath);
                if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
                    QTextStream out(&f);
                    for (const QString& entry : AndroidGraphicsLayer::environment(graphicsLayer)) {
                        out << entry << QLatin1Char('\n');
                    }
                }
            }
            const QString exitFile = gameDir + QStringLiteral("/.bbgame_exit");
            QFile::remove(exitFile);
            const QString jvmSo = QString::fromStdString(spec.jdkRoot)
                + QStringLiteral("/lib/server/libjvm.so");
            const QString mainClass = QString::fromStdString(spec.mainClass);

            post(QStringLiteral("分进程：拉起游戏进程（:game）…"));
            QMetaObject::invokeMethod(
                this,
                [this, jvmSo, argsPath, mainClass, appArgsPath, envPath, exitFile]() {
                    QJniEnvironment jni;
                    if (!jni.jniEnv()) {
                        qWarning() << "[AndroidLaunch] 分进程: 没有 JNIEnv";
                        return;
                    }
                    QJniObject activity = QNativeInterface::QAndroidApplication::context();
                    QJniObject jvm = QJniObject::fromString(jvmSo);
                    QJniObject args = QJniObject::fromString(argsPath);
                    QJniObject mc = QJniObject::fromString(mainClass);
                    QJniObject appArgs = QJniObject::fromString(appArgsPath);
                    QJniObject env = QJniObject::fromString(envPath);
                    QJniObject exitF = QJniObject::fromString(exitFile);
                    activity.callMethod<void>(
                        "startGameProcess",
                        "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;"
                        "Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V",
                        jvm.object(), args.object(), mc.object(),
                        appArgs.object(), env.object(), exitF.object());
                    qWarning() << "[AndroidLaunch] 分进程: startActivity 已发出";
                },
                Qt::QueuedConnection);

            m_gameStartedSuccessfully = true;
            QMetaObject::invokeMethod(
                this,
                [this]() {
                    m_status = Running;
                    emit launchStatusChanged(m_status);
                    emit launchProgressChanged(100, QStringLiteral("游戏进程已启动"));
                    emit launchDetailAdded(QStringLiteral("游戏已交给 :game 进程"));
                    emit gameStarted();
                },
                Qt::QueuedConnection);

            // 等游戏结束：轮询退出标记 + :game 进程是否还在
            int exitCode = 0;
            bool exitSeen = false;
            for (int i = 0; i < 7200; ++i) {
                QThread::msleep(500);
                QFile ef(exitFile);
                if (ef.exists() && ef.open(QIODevice::ReadOnly | QIODevice::Text)) {
                    exitCode = ef.readAll().trimmed().toInt();
                    exitSeen = true;
                    break;
                }
                QJniEnvironment jni;
                if (!jni.jniEnv()) {
                    continue;
                }
                QJniObject activity = QNativeInterface::QAndroidApplication::context();
                const bool running = activity.callMethod<jboolean>("isGameProcessRunning");
                if (!running) {
                    // 给退出标记一点时间落地（main() 返回后才会写）
                    QThread::msleep(1200);
                    QFile ef2(exitFile);
                    if (ef2.exists() && ef2.open(QIODevice::ReadOnly | QIODevice::Text)) {
                        exitCode = ef2.readAll().trimmed().toInt();
                        exitSeen = true;
                    }
                    break;
                }
            }
            qWarning() << "[AndroidLaunch] 分进程: 游戏结束 seen=" << exitSeen
                       << "code=" << exitCode;
            if (exitSeen) {
                QMetaObject::invokeMethod(
                    this,
                    [this, exitCode]() {
                        m_status = Stopped;
                        emit gameStopped(exitCode);
                        emit launchStatusChanged(m_status);
                    },
                    Qt::QueuedConnection);
            } else {
                QMetaObject::invokeMethod(
                    this,
                    [this]() {
                        m_errorMessage = QStringLiteral("游戏进程异常退出（没有留下退出标记）");
                        m_status = Failed;
                        emit launchStatusChanged(m_status);
                        emit gameCrashed(m_errorMessage);
                    },
                    Qt::QueuedConnection);
            }
        }
    });
    gameThread->start();
    emit launchDetailAdded(QStringLiteral("分进程：游戏在 :game 进程中启动"));
    }
#else
    m_gameProcess->start(javaPath, args);
#endif

    emit launchDetailAdded("游戏启动命令已发送，正在启动...");
}

bool GameLauncher::wasGameStartedSuccessfully() const
{
    return m_gameStartedSuccessfully;
}

bool GameLauncher::wasUserCancelled() const
{
    return m_userCancelled;
}

QString GameLauncher::currentInstancePath() const
{
    return m_currentConfig.instancePath;
}

void GameLauncher::sendTouchInput(const QString &action, qreal x, qreal y, bool pressed)
{
#if defined(HARMONY_OS)
    // 鸿蒙：游戏画在启动器窗口上，屏幕按键直接把键鼠事件注入游戏原生层
    if (m_harmonySurface) {
        const auto moveKey = [this](const QString &keyName, bool want, bool *state) {
            if (*state == want)
                return;
            *state = want;
            m_harmonySurface->injectKeyByName(keyName, want);
        };
        if (action == QLatin1String("move")) {
            constexpr qreal kDeadZone = 0.35;
            moveKey(QStringLiteral("W"), y < -kDeadZone, &m_touchMoveForward);
            moveKey(QStringLiteral("S"), y > kDeadZone, &m_touchMoveBack);
            moveKey(QStringLiteral("A"), x < -kDeadZone, &m_touchMoveLeft);
            moveKey(QStringLiteral("D"), x > kDeadZone, &m_touchMoveRight);
            return;
        }
        if (action == QLatin1String("look")) {
            m_harmonySurface->injectCursorDelta(x, y);
            return;
        }
        if (action == QLatin1String("jump")) {
            m_harmonySurface->injectKeyByName(QStringLiteral("Space"), pressed);
            return;
        }
        if (action == QLatin1String("sneak")) {
            m_harmonySurface->injectKeyByName(QStringLiteral("Shift"), pressed);
            return;
        }
        if (action == QLatin1String("sprint")) {
            m_harmonySurface->injectKeyByName(QStringLiteral("Ctrl"), pressed);
            return;
        }
        if (action == QLatin1String("attack")) {
            m_harmonySurface->injectMouseButton(0, pressed);
            return;
        }
        if (action == QLatin1String("use")) {
            m_harmonySurface->injectMouseButton(1, pressed);
            return;
        }
        if (action == QLatin1String("inventory")) {
            m_harmonySurface->injectKeyByName(QStringLiteral("E"), pressed);
            return;
        }
        return;
    }
#endif
#ifdef Q_OS_ANDROID
    // 安卓：游戏跑在本进程里，没有进程间管道可写，直接把触屏操作翻成
    // 键鼠事件交给图形层的窗口层（它在游戏线程的 glfwPollEvents 里派发）。
    {
        const auto moveKey = [](const QString &key, bool want, bool *state) {
            if (*state == want)
                return;
            *state = want;
            AndroidGraphicsLayer::injectKey(key, want);
        };
        if (action == QLatin1String("move")) {
            // 摇杆向量 → WASD：中间留一段死区，免得手指发抖走出「抽搐步」
            constexpr qreal kDeadZone = 0.35;
            moveKey(QStringLiteral("W"), y < -kDeadZone, &m_touchMoveForward);
            moveKey(QStringLiteral("S"), y > kDeadZone, &m_touchMoveBack);
            moveKey(QStringLiteral("A"), x < -kDeadZone, &m_touchMoveLeft);
            moveKey(QStringLiteral("D"), x > kDeadZone, &m_touchMoveRight);
            return;
        }
        if (action == QLatin1String("look")) {
            AndroidGraphicsLayer::injectCursorDelta(x, y);
            return;
        }
        if (action == QLatin1String("jump")) {
            AndroidGraphicsLayer::injectKey(QStringLiteral("Space"), pressed);
            return;
        }
        if (action == QLatin1String("sneak")) {
            AndroidGraphicsLayer::injectKey(QStringLiteral("Shift"), pressed);
            return;
        }
        if (action == QLatin1String("sprint")) {
            AndroidGraphicsLayer::injectKey(QStringLiteral("Ctrl"), pressed);
            return;
        }
        if (action == QLatin1String("attack")) {
            AndroidGraphicsLayer::injectMouseButton(0, pressed);
            return;
        }
        if (action == QLatin1String("use")) {
            AndroidGraphicsLayer::injectMouseButton(1, pressed);
            return;
        }
        if (action == QLatin1String("inventory")) {
            AndroidGraphicsLayer::injectKey(QStringLiteral("E"), pressed);
            return;
        }
    }
#endif
    if (!m_gameProcess || m_gameProcess->state() != QProcess::Running)
        return;

    // BlockBox 输入协议：一行一个 JSON，前缀 BBIN 便于游戏侧逐行扫描。
    // move/look 携带向量，动作键带 state；写入失败不影响启动器本身。
    QJsonObject input;
    input.insert(QStringLiteral("action"), action);
    input.insert(QStringLiteral("x"), x);
    input.insert(QStringLiteral("y"), y);
    input.insert(QStringLiteral("state"), pressed ? 1 : 0);
    const QByteArray line = "BBIN "
        + QJsonDocument(input).toJson(QJsonDocument::Compact) + '\n';
    m_gameProcess->write(line);
}

void GameLauncher::sendTouchInputKeys(const QStringList &keys, bool pressed)
{
#if defined(HARMONY_OS)
    if (m_harmonySurface && !keys.isEmpty()) {
        for (const QString &key : keys)
            m_harmonySurface->injectKeyByName(key, pressed);
        return;
    }
#endif
#ifdef Q_OS_ANDROID
    // 安卓：自定义键位（"Ctrl" + "Q" 这类）同样直接翻成按键注入
    if (!keys.isEmpty()) {
        for (const QString &key : keys)
            AndroidGraphicsLayer::injectKey(key, pressed);
        return;
    }
#endif
    if (!m_gameProcess || m_gameProcess->state() != QProcess::Running
        || keys.isEmpty())
        return;

    // 自定义键值 / 组合键：{"action":"keys","keys":["Ctrl","Q"],"state":1}
    QJsonObject input;
    input.insert(QStringLiteral("action"), QStringLiteral("keys"));
    QJsonArray keyArray;
    for (const QString &key : keys)
        keyArray.append(key);
    input.insert(QStringLiteral("keys"), keyArray);
    input.insert(QStringLiteral("state"), pressed ? 1 : 0);
    const QByteArray line = "BBIN "
        + QJsonDocument(input).toJson(QJsonDocument::Compact) + '\n';
    m_gameProcess->write(line);
}

void GameLauncher::setTouchControlsActive(bool active)
{
#if defined(HARMONY_OS)
    if (m_harmonySurface)
        m_harmonySurface->setDirectTouchPassthrough(!active);
#else
    Q_UNUSED(active);
#endif
}

quintptr GameLauncher::gameWindowId() const
{
#ifdef Q_OS_WIN
    if (!m_gameProcess || m_gameProcess->state() != QProcess::Running)
        return 0;
    const DWORD pid = DWORD(m_gameProcess->processId());
    if (pid == 0)
        return 0;

    struct Search
    {
        DWORD pid;
        HWND best;
        long area;
    } search{pid, nullptr, 0};

    EnumWindows([](HWND hwnd, LPARAM lParam) -> BOOL {
        auto *data = reinterpret_cast<Search *>(lParam);
        if (!IsWindowVisible(hwnd) || IsIconic(hwnd) || GetWindow(hwnd, GW_OWNER) != nullptr)
            return TRUE;
        DWORD windowPid = 0;
        GetWindowThreadProcessId(hwnd, &windowPid);
        if (windowPid != data->pid)
            return TRUE;
        RECT rect{};
        if (!GetWindowRect(hwnd, &rect))
            return TRUE;
        const long width = rect.right - rect.left;
        const long height = rect.bottom - rect.top;
        if (width < 320 || height < 240)
            return TRUE;
        const long area = width * height;
        if (area > data->area) {
            data->area = area;
            data->best = hwnd;
        }
        return TRUE;
    }, reinterpret_cast<LPARAM>(&search));

    return reinterpret_cast<quintptr>(search.best);
#else
    return 0;
#endif
}

void GameLauncher::stopGame()
{
#if defined(HARMONY_OS)
    if (m_harmonyGame && m_harmonyGame->isRunning()) {
        // 与子进程那条路保持同样的语义：先打「用户取消」标记，再让游戏自己退
        m_userCancelled = true;
        m_harmonyGame->stop();
        cleanup();
        m_status = Stopped;
        emit launchStatusChanged(m_status);
        emit gameStopped(0);
        return;
    }
#endif
#if defined(Q_OS_ANDROID)
    // 安卓：游戏跑在本进程的 JVM 里，没有子进程可杀。
    // 先请求游戏自己退（System.exit(0)），退出后由游戏线程统一上报停止；
    // 标记「用户取消」，避免把这次正常退出报成崩溃。
    if (bb::harmony::JvmHost *jvm = m_androidJvm.load()) {
        m_userCancelled = true;
        jvm->RequestExit();
        return;
    }
#endif
    if (m_gameProcess && m_gameProcess->state() == QProcess::Running) {
        // 标记本次进程结束由用户手动取消触发，供 onProcessFinished/onProcessError
        // 以及 UI 层区分"用户取消"与"游戏自然退出/崩溃"，避免误报错误信息或触发自动重试
        m_userCancelled = true;
        m_gameProcess->kill();
        m_gameProcess->waitForFinished(3000);
        cleanup();
        m_status = Stopped;
        emit launchStatusChanged(m_status);
        emit gameStopped(0);
    }
}

bool GameLauncher::isGameRunning()
{
#if defined(HARMONY_OS)
    if (m_harmonyGame && m_harmonyGame->isRunning()) {
        return true;
    }
#endif
#if defined(Q_OS_ANDROID)
    // 安卓是进程内 JVM：没有子进程可问，按会话状态判断（gameStarted 之后为 Running）
    if (m_status == Running) {
        return true;
    }
#endif
    return m_gameProcess && m_gameProcess->state() == QProcess::Running;
}

void GameLauncher::cleanup()
{
#if defined(HARMONY_OS)
    // 进程内 JVM 没有外部句柄要关；线程已在 HarmonyGameProcess 里回收
    return;
#endif
    if (m_gameProcess) {
        m_gameProcess->close();
    }
}

void GameLauncher::logError(const QString& errorType, const QString& errorMessage, const QString& details)
{
    QString logMessage = QString("[ERROR] [%1] %2").arg(errorType).arg(errorMessage);
    if (!details.isEmpty()) {
        logMessage += " - " + details;
    }
    
    qDebug() << "[GameLauncher]" << logMessage;
    emit launchDetailAdded(logMessage);
}

void GameLauncher::logInfo(const QString& message)
{
    qDebug() << "[GameLauncher]" << "[INFO]" << message;
    emit launchDetailAdded(QString("[INFO] %1").arg(message));
}

void GameLauncher::analyzeError(const QString& errorOutput, int exitCode)
{
    if (errorOutput.isEmpty() || !m_errorAnalyzer)
        return;

    emit launchDetailAdded("开始分析错误...");
    ErrorAnalyzer::ErrorInfo errorInfo = m_errorAnalyzer->analyzeLog(errorOutput, exitCode);

    // 退出码为 0 的正常退出只有在规则库明确命中问题时才弹报告，
    // 避免用户正常游玩退出后被误报打扰；异常退出保持原有行为（无论是否命中都出报告）
    if (exitCode == 0 && errorInfo.ruleId.isEmpty()) {
        emit launchDetailAdded("游戏正常退出，未发现明显的错误特征");
        return;
    }

    QString report = m_errorAnalyzer->generateErrorReport(errorInfo);
    emit errorReportGenerated(report);
    emit launchDetailAdded("错误分析完成");

    // 记录错误分析结果
    logError("Analysis", "错误分析完成", report.left(200) + (report.length() > 200 ? "..." : ""));
}

void GameLauncher::waitForGameWindow()
{
#if defined(HARMONY_OS)
    // 游戏跑在本进程里、画在启动器自己的窗口上，没有「外部游戏窗口」可枚举
    emit launchDetailAdded("等待游戏画面输出...");
#else
    emit launchDetailAdded("等待游戏窗口出现...");
#endif

    const int checkInterval = 100;

    if (!m_windowCheckTimer) {
        m_windowCheckTimer = new QTimer(this);
    }

    m_windowCheckTimer->setInterval(checkInterval);

    disconnect(m_windowCheckTimer, &QTimer::timeout, this, nullptr);
    m_windowWaitElapsedMs = 0;

    connect(m_windowCheckTimer, &QTimer::timeout, this, [this, checkInterval]() {
        m_windowWaitElapsedMs += checkInterval;

        if (m_windowWaitElapsedMs >= 30000) {
            m_windowCheckTimer->stop();
            emit launchDetailAdded("等待游戏窗口超时");
            m_windowWaitElapsedMs = 0;
            return;
        }

        if (!isGameRunning()) {
            m_windowCheckTimer->stop();
            emit launchDetailAdded("游戏进程已结束");
            m_windowWaitElapsedMs = 0;
            return;
        }

#if defined(Q_OS_ANDROID)
        // 安卓：游戏是子进程，不会在本进程里出现名为 Minecraft 的 Qt 窗口，
        // 桌面版的窗口检测在安卓永远判不中。改为进程存活确认法：进程跑着
        // 且已有输出（说明 JVM 真起来了），或进程稳定存活超过 10 秒，即认定
        // 启动成功 —— 悬浮图标、任务卡"运行中"、运行期崩溃分类据此生效
        if (m_processOutput.isEmpty() && m_windowWaitElapsedMs < 10000)
            return;
        m_gameStartedSuccessfully = true;
        m_windowCheckTimer->stop();
        emit launchDetailAdded("游戏进程已稳定运行");
        emit launchProgressChanged(100, "游戏启动成功！");
        emit gameStarted();
        m_windowWaitElapsedMs = 0;
#elif defined(HARMONY_OS)
        // 鸿蒙：游戏在本进程里跑、画在启动器窗口上，没有独立窗口可认。
        // 判据与安卓一致：JVM 已经把日志写出来，或稳定存活超过 10 秒，即算启动成功；
        // 真失败（找不到主类 / 图形层缺失）会由进程结束或 failed 信号先一步报到。
        if (m_processOutput.isEmpty() && m_windowWaitElapsedMs < 10000)
            return;
        m_gameStartedSuccessfully = true;
        m_windowCheckTimer->stop();
        emit launchDetailAdded(m_processOutput.isEmpty()
                                   ? QStringLiteral("游戏进程已稳定运行（暂无日志输出）")
                                   : QStringLiteral("游戏已开始输出日志"));
        emit launchProgressChanged(100, "游戏启动成功！");
        emit gameStarted();
        m_windowWaitElapsedMs = 0;
#else
        bool foundGameWindow = false;
#ifdef Q_OS_WIN
        // 游戏是独立 java 进程，窗口不属于本进程，QApplication::allWindows() 永远看不到它
        const DWORD gamePid = m_gameProcess ? DWORD(m_gameProcess->processId()) : 0;
        foundGameWindow = hasGameWindow(gamePid);
#endif

        if (foundGameWindow) {
            m_windowCheckTimer->stop();
            // 标记游戏窗口已成功出现，用于区分启动期崩溃与运行期崩溃
            m_gameStartedSuccessfully = true;
            emit launchDetailAdded("游戏窗口已出现");
            emit launchProgressChanged(100, "游戏启动成功！");
            emit gameStarted();
            m_windowWaitElapsedMs = 0;
            return;
        }

        // 兜底：进程活着并稳定跑了 15 秒，就按启动成功处理。
        // 有些整合包会改窗口标题、或者把窗口画在别的进程里，光靠认窗口名会一直
        // 等不到，进而卡在「启动中」、游戏里的时长统计和大厅状态也不上报。
        // 真启动失败（JVM 报错退出）走的是上面的「游戏进程已结束」分支，不会误判。
        if (m_windowWaitElapsedMs >= 15000) {
            m_windowCheckTimer->stop();
            m_gameStartedSuccessfully = true;
            emit launchDetailAdded("游戏进程已稳定运行（未识别到窗口标题）");
            emit launchProgressChanged(100, "游戏启动成功！");
            emit gameStarted();
            m_windowWaitElapsedMs = 0;
            return;
        }

        int progress = (m_windowWaitElapsedMs * 100) / 30000;
        emit launchProgressChanged(95 + (progress / 20), QString("等待游戏窗口出现 (%1%)").arg(progress));
#endif
    });

    m_windowCheckTimer->start();
}

void GameLauncher::onProcessStarted()
{
    m_status = Running;
    emit launchStatusChanged(m_status);
#if defined(HARMONY_OS)
    emit launchProgressChanged(95, "游戏已启动（进程内 JVM），等待画面输出...");
#else
    emit launchProgressChanged(95, "游戏进程已启动，等待窗口出现...");
#endif
    
    waitForGameWindow();
}

void GameLauncher::onProcessFinished(int exitCode, QProcess::ExitStatus exitStatus)
{
    // 用户手动取消启动时不视为崩溃，不发射 gameCrashed 信号、不进行错误分析，
    // 避免误报错误信息或触发自动重试。stopGame() 会随后统一发射 gameStopped(0)。
    if (m_userCancelled) {
        m_status = Stopped;
        emit launchStatusChanged(m_status);
        cleanup();
        return;
    }

    if (exitStatus == QProcess::CrashExit) {
        m_status = Failed;
        m_errorMessage = "游戏崩溃";
        emit gameCrashed(m_errorMessage);
        analyzeError(m_processOutput, exitCode);
    } else {
        m_status = Stopped;
        emit gameStopped(exitCode);
        // 退出码 0 的正常退出也做一次轻量规则检查：只有显式声明"退出码 0 也算问题"的
        // 规则（如退出码 0 却生成了崩溃报告）才可能命中，普通规则不会触发，解决
        // "退出码 0 但有报错特征/缺前置模组无异常退出码"被漏检的问题
        analyzeError(m_processOutput, exitCode);
    }

    emit launchStatusChanged(m_status);
    cleanup();
}

void GameLauncher::onProcessError(QProcess::ProcessError error)
{
    // 用户手动取消启动时不视为错误，不发射 gameCrashed 信号、不进行错误分析
    if (m_userCancelled) {
        m_status = Stopped;
        emit launchStatusChanged(m_status);
        cleanup();
        return;
    }

    switch (error) {
    case QProcess::FailedToStart:
        m_errorMessage = "无法启动游戏进程，请检查Java路径";
        break;
    case QProcess::Crashed:
        m_errorMessage = "游戏进程崩溃";
        break;
    case QProcess::Timedout:
        m_errorMessage = "游戏进程超时";
        break;
    default:
        m_errorMessage = "游戏进程发生错误";
        break;
    }

    m_status = Failed;
    emit launchStatusChanged(m_status);
    emit gameCrashed(m_errorMessage);
    analyzeError(m_processOutput, -1);
    cleanup();
}

void GameLauncher::onProcessOutput()
{
    // Handle process output if needed
    if (m_gameProcess) {
        QByteArray output = m_gameProcess->readAllStandardOutput();
        QByteArray error = m_gameProcess->readAllStandardError();

        // 游戏日志自带的时间戳（如 [20:48:45]），启动器在显示时会统一添加自己的时间戳，
        // 这里删除游戏日志行首的时间戳，避免时间戳重复显示。
        static const QRegularExpression gameTimestampRE("^\\[\\d{1,2}:\\d{2}:\\d{2}\\]\\s*");

        auto emitLines = [this](const QByteArray &data) {
            // 启动参数里强制了 -Dstdout.encoding=UTF-8 / -Dfile.encoding=UTF-8，
            // 优先按 UTF-8 解码；极少数老版本仍输出本地编码时再兜底。
            QString dataStr = QString::fromUtf8(data);
            if (dataStr.contains(QChar::ReplacementCharacter))
                dataStr = QString::fromLocal8Bit(data);
            m_processOutput += dataStr;
            QStringList lines = dataStr.split('\n', Qt::SkipEmptyParts);
            for (const QString &line : lines) {
                QString trimmed = line.trimmed();
                trimmed.remove(gameTimestampRE);
                emit launchDetailAdded(trimmed);
            }
        };

        if (!output.isEmpty()) {
            emitLines(output);
        }
        if (!error.isEmpty()) {
            emitLines(error);
        }
    }
}




















