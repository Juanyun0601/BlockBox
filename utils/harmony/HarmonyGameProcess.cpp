#include "HarmonyGameProcess.h"

#include "HarmonyBootstrap.h"
#include "HarmonyJavaCommand.h"
#include "HarmonyJvmHost.h"
#include "HarmonyRuntimePaths.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QStandardPaths>
#include <QTimer>

#include <string>
#include <vector>

namespace {

std::string ToStd(const QString& value)
{
    return value.toStdString();
}

QString FromStd(const std::string& value)
{
    return QString::fromStdString(value);
}

// 运行依赖装在这里（与 RuntimeDependencyManager 的落点保持一致）
QString RuntimeRootDir()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
    if (base.isEmpty()) {
        base = QDir::homePath();
    }
    return base + QStringLiteral("/BlockBox/runtime");
}

// 在运行依赖目录下找图形翻译库（gl4es / MobileGlues），以及 JDK 之外的其它 so
QString FindGraphicsLibrary()
{
    const QDir root(RuntimeRootDir());
    if (!root.exists()) {
        return QString();
    }
    const QStringList candidates = {QStringLiteral("libgl4es.so"), QStringLiteral("libMobileGlues.so"),
                                    QStringLiteral("libGL.so")};
    const QFileInfoList subDirs = root.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QFileInfo& sub : subDirs) {
        const QDir dir(sub.absoluteFilePath());
        for (const QString& name : candidates) {
            const QString path = dir.absoluteFilePath(name);
            if (QFileInfo::exists(path)) {
                return path;
            }
        }
        // 有些包会多套一层 lib/ 目录
        const QDir libDir(sub.absoluteFilePath() + QStringLiteral("/lib"));
        for (const QString& name : candidates) {
            const QString path = libDir.absoluteFilePath(name);
            if (QFileInfo::exists(path)) {
                return path;
            }
        }
    }
    return QString();
}

}  // namespace

HarmonyGameProcess::HarmonyGameProcess(QObject* parent)
    : QObject(parent)
{
}

HarmonyGameProcess::~HarmonyGameProcess()
{
    stop();
    if (m_thread.joinable()) {
        m_thread.join();
    }
    stopLogTail();
}

void HarmonyGameProcess::startLogTail(const QString& logPath)
{
    stopLogTail();
    m_logPath = logPath;
    m_logOffset = 0;
    m_logPending.clear();

    if (!m_logTimer) {
        m_logTimer = new QTimer(this);
        m_logTimer->setInterval(300);
        connect(m_logTimer, &QTimer::timeout, this, &HarmonyGameProcess::drainGameLog);
    }
    // 文件要等 GameBootstrap 第一次输出时才创建，drainGameLog 会不断重试打开
    m_logTimer->start();
}

void HarmonyGameProcess::stopLogTail()
{
    if (m_logTimer) {
        m_logTimer->stop();
    }
    m_logPending.clear();
}

void HarmonyGameProcess::drainGameLog()
{
    if (m_logPath.isEmpty()) {
        return;
    }

    // 每次按「上次读到的位置」重新打开文件：GameBootstrap 是边跑边追加的，
    // 常驻句柄在读到 EOF 后未必还能看到新内容，按偏移量读最稳。
    QFile file(m_logPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;   // 游戏还没开始输出
    }
    const qint64 size = file.size();
    if (size < m_logOffset) {
        m_logOffset = 0;   // 文件被截断/替换过，从头再来
    }
    if (size <= m_logOffset || !file.seek(m_logOffset)) {
        file.close();
        return;
    }
    const QByteArray chunk = file.read(size - m_logOffset);
    file.close();
    if (chunk.isEmpty()) {
        return;
    }
    m_logOffset += chunk.size();
    m_logPending += chunk;

    // 逐行投递；单次最多 200 行，剩下的留到下一次 tick，避免开局刷屏卡住界面线程
    int emitted = 0;
    int newlinePos = -1;
    while (emitted < 200 && (newlinePos = m_logPending.indexOf('\n')) >= 0) {
        QByteArray line = m_logPending.left(newlinePos);
        m_logPending.remove(0, newlinePos + 1);
        if (line.endsWith('\r')) {
            line.chop(1);
        }
        const QString text = QString::fromUtf8(line);
        if (!text.trimmed().isEmpty()) {
            emit outputLine(text);
            ++emitted;
        }
    }

    // 长时间没有换行的异常输出（不是正常日志）：截断成一行发出去，别让它无限占内存
    if (m_logPending.size() > 64 * 1024) {
        emit outputLine(QString::fromUtf8(m_logPending));
        m_logPending.clear();
    }
}

bool HarmonyGameProcess::start(const QString& javaPath, const QStringList& args, const QString& gameDir,
                               QString* error)
{
    const auto setError = [error](const QString& text) {
        if (error) {
            *error = text;
        }
        return false;
    };

    if (m_running.load()) {
        return setError(QStringLiteral("游戏已经在运行"));
    }
    if (m_thread.joinable()) {
        m_thread.join();  // 上一局已经退出，回收线程
    }

    // 1. 把命令行拆成进程内 JVM 需要的几段（纯文本解析，主机上已有单测）
    std::vector<std::string> rawArgs;
    rawArgs.reserve(static_cast<size_t>(args.size()));
    for (const QString& arg : args) {
        rawArgs.push_back(ToStd(arg));
    }
    const bb::harmony::JavaLaunchPlan plan = bb::harmony::ParseJavaCommand(ToStd(javaPath), rawArgs);
    if (!plan.valid) {
        return setError(QStringLiteral("启动参数解析失败: %1").arg(FromStd(plan.error)));
    }

    // 2. JDK 树先校验，别等 dlopen 才报错
    const std::string treeError = bb::harmony::JvmHost::ValidateJdkTree(plan.jdkRoot);
    if (!treeError.empty()) {
        return setError(QStringLiteral("Java 运行环境不可用: %1").arg(FromStd(treeError)));
    }

    // 3. 组装 spec：主类换成退出拦截壳，游戏主类作为第一个参数传进去
    auto spec = std::make_shared<bb::harmony::JvmLaunchSpec>();
    spec->jdkRoot = plan.jdkRoot;
    // 启动壳 bootstrap.jar（GameBootstrap）必须在 classpath 上，否则主类找不到
    std::string bootstrapError;
    const std::string bootstrapJar = bb::harmony::EnsureBootstrapJar(&bootstrapError);
    spec->classPath = plan.classPath;
    if (!bootstrapJar.empty()) {
        spec->classPath += ":" + bootstrapJar;
    } else {
        qWarning() << "[HarmonyGameProcess] bootstrap.jar 不可用:" << QString::fromStdString(bootstrapError);
    }
    spec->mainClass = "bb.launcher.GameBootstrap";

    // 3.1 native 搜索路径：应用自己的 so 目录（libglfw.so 在这里） + 运行依赖目录
    const QString appLibDir = FromStd(bb::harmony::AppLibDirectory());
    const QString glfwPath = FromStd(bb::harmony::FindLibrary(ToStd(appLibDir), "libglfw"));
    const QString graphicsLib = FindGraphicsLibrary();

    QStringList nativeDirs;
    if (!appLibDir.isEmpty()) {
        nativeDirs << appLibDir;
    }
    if (!graphicsLib.isEmpty()) {
        nativeDirs << QFileInfo(graphicsLib).absolutePath();
    }

    spec->vmOptions.clear();
    for (const std::string& option : plan.vmOptions) {
        // 桌面端那条命令里的 -Djava.library.path 指向实例的 natives，鸿蒙还要加上自己的 so 目录，
        // 所以先剔掉、最后统一拼一条，避免两条参数互相覆盖
        if (option.rfind("-Djava.library.path=", 0) == 0) {
            continue;
        }
        spec->vmOptions.push_back(option);
    }
    if (!nativeDirs.isEmpty()) {
        spec->vmOptions.push_back("-Djava.library.path=" + ToStd(nativeDirs.join(QLatin1Char(':'))));
    }
    // 退出拦截需要安全管理器；JDK 17+ 默认不允许安装，必须显式放开
    spec->vmOptions.push_back("-Djava.security.manager=allow");

    // 3.3 游戏 stdout/stderr 同时落一份文件：进程内 JVM 的输出进不了 QProcess 的管道，
    // 启动器日志页拿不到，设备上排查只能靠这个文件
    QString logPath;    {
        QString dataDir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (dataDir.isEmpty()) {
            dataDir = QDir::homePath();
        }
        const QString logDir = dataDir + QStringLiteral("/logs");
        QDir().mkpath(logDir);
        logPath = logDir + QStringLiteral("/harmony-game.log");
        spec->vmOptions.push_back("-Dblockbox.logfile=" + ToStd(logPath));
    }

    // 每次启动先清掉上次的日志：GameBootstrap 以追加方式写文件，不清会混进上一局内容。
    // 之后由定时器增量读取，游戏输出才能显示在启动器的启动日志页里
    QFile::remove(logPath);
    startLogTail(logPath);

    // 3.4 工作目录：桌面端靠 QProcess::setWorkingDirectory，进程内没有这层。
    //     这里用 -Duser.dir 告诉 JVM，不能真的 chdir —— 那会把 Qt 自己的相对路径带偏。
    if (!gameDir.isEmpty()) {
        spec->vmOptions.push_back("-Duser.dir=" + ToStd(gameDir));
    }

    // 3.2 明确告诉 LWJGL 从哪加载窗口层与 GL 翻译层，别让它去猜系统 libGL
    if (!glfwPath.isEmpty()) {
        spec->vmOptions.push_back("-Dorg.lwjgl.glfw.libname=" + ToStd(glfwPath));
    }
    if (!graphicsLib.isEmpty()) {
        spec->vmOptions.push_back("-Dorg.lwjgl.opengl.libname=" + ToStd(graphicsLib));
    }

    qInfo() << "[HarmonyGameProcess] appLibDir=" << appLibDir << "glfw=" << glfwPath
            << "graphics=" << graphicsLib << "log=" << logPath;
    emit launchDetail(QStringLiteral("鸿蒙运行层: libglfw=%1, 图形库=%2, 游戏日志=%3")
                          .arg(glfwPath.isEmpty() ? QStringLiteral("(缺失)") : glfwPath,
                               graphicsLib.isEmpty() ? QStringLiteral("(缺失)") : graphicsLib, logPath));
    if (glfwPath.isEmpty() || graphicsLib.isEmpty()) {
        // 缺这两样，游戏一定卡在建窗口/建 GL 上下文那一步，提前说清楚该装什么
        emit launchDetail(QStringLiteral(
            "提示: 缺少窗口层或图形翻译库，游戏会在创建窗口时失败；"
            "请先在「设置 → 关于 → 运行依赖」里安装图形运行库，再启动一次"));
    }

    spec->appArgs.push_back(plan.mainClass);
    for (const std::string& arg : plan.appArgs) {
        spec->appArgs.push_back(arg);
    }

    m_host = std::make_unique<bb::harmony::JvmHost>();
    m_stopRequested.store(false);
    m_exitCode.store(0);

    auto host = m_host.get();
    spec->onJvmCreated = [this]() {
        m_running.store(true);
        emit started();
    };

    m_thread = std::thread([this, host, spec]() {
        const auto report = host->Start(*spec);
        if (!report.ok) {
            m_running.store(false);
            const QString text = QStringLiteral("%1 / %2").arg(FromStd(report.stage), FromStd(report.detail));
            qWarning() << "[HarmonyGameProcess] 启动失败:" << text;
            emit failed(text);
            // 把失败前已经写进日志的内容也送进界面，再收掉读取器
            QMetaObject::invokeMethod(this, [this]() {
                drainGameLog();
                stopLogTail();
            }, Qt::QueuedConnection);
            return;
        }
        // 游戏 main 已返回（或被退出拦截器接住），收尾
        host->Stop();
        m_running.store(false);
        const bool cancelled = m_stopRequested.load();
        m_exitCode.store(0);
        emit finished(m_exitCode.load(), cancelled ? QStringLiteral("已由用户停止") : QString());
        QMetaObject::invokeMethod(this, [this]() {
            drainGameLog();
            stopLogTail();
        }, Qt::QueuedConnection);
    });

    return true;
}

bool HarmonyGameProcess::isRunning() const
{
    return m_running.load();
}

void HarmonyGameProcess::stop()
{
    if (!m_host) {
        return;
    }
    m_stopRequested.store(true);
    // 走 System.exit 让游戏自己收尾（保存世界、关闭 GL），比强杀线程温和
    m_host->RequestExit();
}
