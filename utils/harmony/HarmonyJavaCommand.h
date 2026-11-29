/*
 * HarmonyJavaCommand —— 把「桌面端那条 java 命令行」翻译成进程内 JVM 需要的启动计划。
 *
 * 桌面端启动游戏是 QProcess 跑 `java <args>`；鸿蒙不能 exec，只能在同一进程里
 * JNI_CreateJavaVM，所以必须先把命令行拆成：JDK 根目录、classpath、主类、JVM 参数、游戏参数。
 *
 * 这里只做**纯文本解析**，不碰 Qt、不碰 JNI，方便在主机上单测——拆分错一个字符，
 * 设备上就会表现成「JVM 起来了但主类找不到」或者「参数全跑到 JVM 里去了」。
 */
#ifndef BB_HARMONY_JAVA_COMMAND_H
#define BB_HARMONY_JAVA_COMMAND_H

#include <string>
#include <vector>

namespace bb {
namespace harmony {

struct JavaLaunchPlan {
    bool valid = false;
    std::string error;

    std::string jdkRoot;                // 由 java 可执行路径推出（去掉 /bin/java）
    std::string classPath;              // -cp / -classpath 的值
    std::string mainClass;              // 主类全名（点号形式）
    std::vector<std::string> vmOptions; // 主类之前、-cp 之外的 -D / -X / -XX / -javaagent 等
    std::vector<std::string> appArgs;   // 主类之后的参数，原样交给 main(String[])
};

// javaExecutablePath 形如 /data/.../java/jre17/bin/java
JavaLaunchPlan ParseJavaCommand(const std::string& javaExecutablePath,
                                const std::vector<std::string>& args);

// 从 java 可执行路径推 JDK 根目录；推不出来时返回空串
std::string DeriveJdkRoot(const std::string& javaExecutablePath);

}  // namespace harmony
}  // namespace bb

#endif  // BB_HARMONY_JAVA_COMMAND_H
