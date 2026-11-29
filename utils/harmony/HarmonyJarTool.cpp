#include "HarmonyJarTool.h"

#include "HarmonyBootstrap.h"
#include "HarmonyJavaCommand.h"
#include "HarmonyJvmHost.h"
#include "HarmonyRuntimePaths.h"

#include <QDebug>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>
#include <QTimer>

#include <string>
#include <vector>

namespace {

QString ToolStdOutDir()
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) {
        base = QDir::homePath();
    }
    const QString dir = base + QStringLiteral("/logs");
    QDir().mkpath(dir);
    return dir;
}

}  // namespace

HarmonyJarTool::HarmonyJarTool(QObject* parent)
    : QObject(parent)
{
}

HarmonyJarTool::~HarmonyJarTool()
{
    stop();
    if (m_thread.joinable()) {
        m_thread.join();
    }
}

bool HarmonyJarTool::start(const QString& javaPath, const QString& jarPath, const QStringList& args,
                           const QString& workingDir, QString* error)
{
    const auto fail = [error](const QString& text) {
        if (error) {
            *error = text;
        }
        return false;
    };

    if (m_running.load()) {
        return fail(QStringLiteral("已有安装器在运行"));
    }
    if (!QFileInfo::exists(jarPath)) {
        return fail(QStringLiteral("安装器不存在: %1").arg(jarPath));
    }
    if (m_thread.joinable()) {
        m_thread.join();
    }

    // javaPath 形如 <jdk>/bin/java，直接复用同一个路径推导逻辑
    const std::string jdkRoot = bb::harmony::DeriveJdkRoot(javaPath.toStdString());
    if (jdkRoot.empty()) {
        return fail(QStringLiteral("不是标准的 <jdk>/bin/java 路径: %1").arg(javaPath));
    }
    const std::string treeError = bb::harmony::JvmHost::ValidateJdkTree(jdkRoot);
    if (!treeError.empty()) {
        return fail(QStringLiteral("Java 运行环境不可用: %1").arg(QString::fromStdString(treeError)));
    }

    // 启动器自己的 bootstrap.jar（GameBootstrap + JarRunner）内嵌在 so 里，
    // 这里落一份到应用目录并拿到路径
    std::string bootstrapError;
    const std::string bootstrapJarStd = bb::harmony::EnsureBootstrapJar(&bootstrapError);
    const QString launcherJar = QString::fromStdString(bootstrapJarStd);
    if (launcherJar.isEmpty() || !QFileInfo::exists(launcherJar)) {
        return fail(QStringLiteral("缺少启动壳 bootstrap.jar（%1）").arg(QString::fromStdString(bootstrapError)));
    }

    m_logPath = ToolStdOutDir() + QStringLiteral("/installer.log");
    QFile::remove(m_logPath);

    auto spec = std::make_shared<bb::harmony::JvmLaunchSpec>();
    spec->jdkRoot = jdkRoot;
    spec->classPath = launcherJar.toStdString();
    spec->mainClass = "bb.launcher.GameBootstrap";
    spec->vmOptions.push_back("-Djava.security.manager=allow");
    spec->vmOptions.push_back("-Dblockbox.logfile=" + m_logPath.toStdString());
    if (!workingDir.isEmpty()) {
        // 安装器对相对路径敏感；进程内不能 chdir（会带偏 Qt），用 user.dir 告诉 JVM
        spec->vmOptions.push_back("-Duser.dir=" + workingDir.toStdString());
    }
    // GameBootstrap <MainClass> <args...>：这里主类是同在 bootstrap.jar 里的 JarRunner
    spec->appArgs.push_back("bb.launcher.JarRunner");
    spec->appArgs.push_back(jarPath.toStdString());
    for (const QString& arg : args) {
        spec->appArgs.push_back(arg.toStdString());
    }
    spec->maxHeapMb = 512;

    m_host = std::make_unique<bb::harmony::JvmHost>();
    auto host = m_host.get();
    m_stopRequested.store(false);

    m_thread = std::thread([this, host, spec]() {
        const auto report = host->Start(*spec);
        m_running.store(false);
        if (!report.ok) {
            emit finished(-1, QStringLiteral("%1 / %2").arg(QString::fromStdString(report.stage),
                                                             QString::fromStdString(report.detail)));
            return;
        }
        host->Stop();
        emit finished(0, QString());
    });

    m_running.store(true);

    if (!m_tailTimer) {
        m_tailTimer = new QTimer(this);
        m_tailTimer->setInterval(400);
        connect(m_tailTimer, &QTimer::timeout, this, &HarmonyJarTool::drainLog);
    }
    m_logPos = 0;
    m_tailTimer->start();
    return true;
}

bool HarmonyJarTool::isRunning() const
{
    return m_running.load();
}

void HarmonyJarTool::stop()
{
    m_stopRequested.store(true);
    if (m_tailTimer) {
        m_tailTimer->stop();
    }
    if (m_host) {
        m_host->RequestExit();
    }
}

void HarmonyJarTool::drainLog()
{
    QFile file(m_logPath);
    if (!file.open(QIODevice::ReadOnly)) {
        return;
    }
    if (file.size() <= m_logPos) {
        file.close();
        return;
    }
    file.seek(m_logPos);
    const QByteArray chunk = file.readAll();
    m_logPos = file.pos();
    file.close();

    const QString text = QString::fromUtf8(chunk);
    const QStringList lines = text.split(QLatin1Char('\n'), Qt::SkipEmptyParts);
    for (const QString& line : lines) {
        emit output(line);
    }

    if (!m_running.load() && m_tailTimer) {
        m_tailTimer->stop();
    }
}
