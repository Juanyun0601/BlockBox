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

#include <QApplication>
#include <QDebug>
#include <QDir>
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
                // 手机端：官方运行环境包还没发布时，别把用户指到「一键安装」再失败一次
                RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
                const bool blocked = deps->pendingCount() == 0 && !deps->unavailableDependencies().isEmpty();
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
    if (!validateJavaPath(javaPath, javaInfo)) {
        if (RuntimeDependencyManager::isSupportedPlatform()) {
            RuntimeDependencyManager *deps = RuntimeDependencyManager::instance();
            const bool blocked = deps->pendingCount() == 0 && !deps->unavailableDependencies().isEmpty();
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
    emit launchDetailAdded("等待游戏窗口出现...");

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
    emit launchProgressChanged(95, "游戏进程已启动，等待窗口出现...");
    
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
