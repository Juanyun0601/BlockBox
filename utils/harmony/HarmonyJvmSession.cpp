#include "HarmonyJvmSession.h"

#include "HarmonyBootstrap.h"
#include "HarmonyJavaCommand.h"
#include "HarmonyJvmHost.h"

#include <QDebug>
#include <QFileInfo>

#include <string>
#include <vector>

namespace bb {
namespace harmony {

HarmonyJvmSession& HarmonyJvmSession::instance()
{
    static HarmonyJvmSession session;
    return session;
}

bool HarmonyJvmSession::ensureStarted(const QString& javaPath, QString* error)
{
    const auto fail = [error](const QString& message) {
        if (error) {
            *error = message;
        }
        return false;
    };

    if (m_started && m_host && m_host->IsRunning()) {
        return true;
    }
    if (!m_startError.isEmpty()) {
        // 之前失败过就不再反复尝试（JVM 建失败后进程状态不可靠）
        return fail(m_startError);
    }

    const std::string jdkRoot = DeriveJdkRoot(javaPath.toStdString());
    if (jdkRoot.empty()) {
        m_startError = QStringLiteral("不是标准的 <jdk>/bin/java 路径: %1").arg(javaPath);
        return fail(m_startError);
    }
    const std::string treeError = JvmHost::ValidateJdkTree(jdkRoot);
    if (!treeError.empty()) {
        m_startError = QStringLiteral("Java 运行环境不可用: %1").arg(QString::fromStdString(treeError));
        return fail(m_startError);
    }

    std::string bootstrapError;
    const std::string bootstrapJar = EnsureBootstrapJar(&bootstrapError);
    if (bootstrapJar.empty()) {
        m_startError = QStringLiteral("启动壳不可用: %1").arg(QString::fromStdString(bootstrapError));
        return fail(m_startError);
    }
    m_bootstrapJar = QString::fromStdString(bootstrapJar);

    auto host = std::make_unique<JvmHost>();
    JvmLaunchSpec spec;
    spec.jdkRoot = jdkRoot;
    spec.classPath = bootstrapJar;
    // 只是建 VM 并让 main 立刻返回：VM 建好后会留着，后续都用 RunClass 跑别的东西
    spec.mainClass = "bb.launcher.ClassRunner";
    spec.appArgs = {};
    spec.vmOptions.push_back("-Djava.security.manager=allow");
    spec.maxHeapMb = 1024;

    const JvmHostReport report = host->Start(spec);
    if (!report.ok) {
        m_startError = QStringLiteral("建立 JVM 失败: %1 / %2")
                           .arg(QString::fromStdString(report.stage),
                                QString::fromStdString(report.detail));
        return fail(m_startError);
    }

    m_host = std::move(host);
    m_started = true;
    qInfo() << "[HarmonyJvmSession] JVM 已建立, java=" << QString::fromStdString(report.javaVersion)
            << "arch=" << QString::fromStdString(report.osArch);
    return true;
}

bool HarmonyJvmSession::isRunning() const
{
    return m_started && m_host && m_host->IsRunning();
}

bool HarmonyJvmSession::runTool(const QString& classPath, const QString& mainClass, const QStringList& args,
                                const QString& captureFile, QString* error)
{
    if (!isRunning()) {
        if (error) {
            *error = QStringLiteral("JVM 会话还没建立");
        }
        return false;
    }

    std::vector<std::string> toolArgs;
    toolArgs.push_back(classPath.toStdString());
    toolArgs.push_back(mainClass.toStdString());
    if (!captureFile.isEmpty()) {
        toolArgs.push_back("--capture=" + captureFile.toStdString());
    }
    for (const QString& arg : args) {
        toolArgs.push_back(arg.toStdString());
    }

    // 通过常驻 VM 里的 ClassRunner 执行，避免再建第二个 JVM
    const JvmHostReport report = m_host->RunClass(m_bootstrapJar.toStdString(), "bb.launcher.ClassRunner",
                                                  toolArgs);
    if (!report.ok) {
        if (error) {
            *error = QStringLiteral("%1: %2").arg(QString::fromStdString(report.stage),
                                                  QString::fromStdString(report.detail));
        }
        return false;
    }
    return true;
}

}  // namespace harmony
}  // namespace bb
