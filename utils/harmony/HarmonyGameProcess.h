/*
 * HarmonyGameProcess —— 鸿蒙端「游戏进程」的替身。
 *
 * 桌面端 GameLauncher 用 QProcess 跑 `java <args>`；鸿蒙不允许 exec，只能在本进程里
 * JNI_CreateJavaVM。这个类刻意做成 QProcess 的姿态（start / isRunning / stop + 同样的信号），
 * 让 GameLauncher 只换实现、不改流程。
 *
 * 真正的 main 由 bb.launcher.GameBootstrap 代理：先装退出拦截，再反射调用游戏主类，
 * 避免 Minecraft 退出时 System.exit 把启动器一起带走。
 */
#ifndef BB_HARMONY_GAME_PROCESS_H
#define BB_HARMONY_GAME_PROCESS_H

#include <QByteArray>
#include <QObject>
#include <QString>
#include <QStringList>

#include <atomic>
#include <memory>
#include <thread>

class QFile;
class QTimer;

namespace bb {
namespace harmony {
class JvmHost;
}
}  // namespace bb::harmony

class HarmonyGameProcess : public QObject {
    Q_OBJECT

public:
    explicit HarmonyGameProcess(QObject* parent = nullptr);
    ~HarmonyGameProcess() override;

    // javaPath 形如 <jdk>/bin/java；args 为桌面端完整命令行（含 -cp 与主类）
    // gameDir 用于 -Duser.dir（进程内 JVM 不能改整个进程的 cwd，否则会带偏 Qt）
    bool start(const QString& javaPath, const QStringList& args, const QString& gameDir, QString* error);

    bool isRunning() const;
    void stop();

    int lastExitCode() const { return m_exitCode.load(); }

    /** 本次启动的游戏日志文件（<应用数据>/logs/harmony-game.log），未启动时为空 */
    QString gameLogPath() const { return m_logPath; }

signals:
    void started();
    void finished(int exitCode, const QString& detail);
    void failed(const QString& detail);
    // 启动过程的细节（路径、参数）直接进启动日志，方便设备上排查
    void launchDetail(const QString& detail);
    // 游戏自己的输出：进程内 JVM 的 stdout 不经过 QProcess，
    // 这里从游戏日志文件增量读出来，界面的启动日志页才看得到游戏输出
    void outputLine(const QString& line);

private:
    void launchThread();
    void startLogTail(const QString& logPath);
    void stopLogTail();
    void drainGameLog();

    std::unique_ptr<bb::harmony::JvmHost> m_host;
    std::thread m_thread;
    std::atomic<bool> m_running{false};
    std::atomic<bool> m_stopRequested{false};
    std::atomic<int> m_exitCode{0};

    QString m_logPath;
    qint64 m_logOffset = 0;
    QTimer* m_logTimer = nullptr;
    QByteArray m_logPending;
};

#endif  // BB_HARMONY_GAME_PROCESS_H
