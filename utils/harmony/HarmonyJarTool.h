/*
 * HarmonyJarTool —— 在鸿蒙上用进程内 JVM 跑「可执行 jar」（Forge / Fabric / NeoForge 安装器）。
 *
 * 桌面端这条链路是 `java -jar installer.jar --installClient <dir>`，鸿蒙不能 exec，只能同进程开 JVM：
 *   - 主类用 bb.launcher.GameBootstrap（装退出拦截，安装器结束时常直接 System.exit）；
 *   - 真正的主类交给 bb.launcher.JarRunner（它自己读 jar 的 MANIFEST 找 Main-Class）；
 *   - 安装器的控制台输出进不了 C++ 的管道，所以让它写到日志文件，这里定时 tail 出来，
 *     再按行 emit 给调用方做进度解析。
 */
#ifndef BB_HARMONY_JAR_TOOL_H
#define BB_HARMONY_JAR_TOOL_H

#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <memory>
#include <thread>

class QTimer;

namespace bb {
namespace harmony {
class JvmHost;
}
}  // namespace bb::harmony

class HarmonyJarTool : public QObject {
    Q_OBJECT

public:
    explicit HarmonyJarTool(QObject* parent = nullptr);
    ~HarmonyJarTool() override;

    bool start(const QString& javaPath, const QString& jarPath, const QStringList& args,
               const QString& workingDir, QString* error);
    bool isRunning() const;
    void stop();

signals:
    void output(const QString& line);
    void finished(int exitCode, const QString& detail);

private slots:
    void drainLog();

private:
    std::unique_ptr<bb::harmony::JvmHost> m_host;
    std::thread m_thread;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_stopRequested{false};
    QTimer* m_tailTimer = nullptr;
    QString m_logPath;
    qint64 m_logPos = 0;
};

#endif  // BB_HARMONY_JAR_TOOL_H
