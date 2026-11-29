/*
 * HarmonyJvmSession —— 进程级「一个 JVM，反复用」。
 *
 * 鸿蒙上 JVM 一个进程只能建一次，但很多操作需要连着跑好几段 Java：
 * 加载器安装器 → 安装处理器 → 校验……。所以这里做一个进程级会话：
 *   - 第一次用到时建 VM（主类是一个立刻返回的壳，VM 建好后留着）；
 *   - 之后每次要跑东西，都通过同一个 VM 里的 bb.launcher.ClassRunner 按 classpath 执行，
 *     输出落到调用方给的捕获文件，宿主可以边跑边读（进度）。
 *
 * 注意：这是「同步执行」的接口，调用方自己放到后台线程里跑，别卡界面。
 */
#ifndef BB_HARMONY_JVM_SESSION_H
#define BB_HARMONY_JVM_SESSION_H

#include <QString>
#include <QStringList>

#include <memory>

namespace bb {
namespace harmony {
class JvmHost;

class HarmonyJvmSession {
public:
    static HarmonyJvmSession& instance();

    // 建/复用 VM。javaPath 形如 <jdk>/bin/java；首次调用才真正建，之后忽略
    bool ensureStarted(const QString& javaPath, QString* error);

    bool isRunning() const;

    // 在常驻 VM 里跑 classPath + mainClass；输出写进 captureFile
    bool runTool(const QString& classPath, const QString& mainClass, const QStringList& args,
                 const QString& captureFile, QString* error);

private:
    HarmonyJvmSession() = default;
    ~HarmonyJvmSession() = default;
    HarmonyJvmSession(const HarmonyJvmSession&) = delete;
    HarmonyJvmSession& operator=(const HarmonyJvmSession&) = delete;

    std::unique_ptr<JvmHost> m_host;
    QString m_bootstrapJar;
    bool m_started = false;
    QString m_startError;
};

}  // namespace harmony
}  // namespace bb

#endif  // BB_HARMONY_JVM_SESSION_H
