/*
 * HarmonyJvmHost —— 方块盒子鸿蒙端的进程内 JVM 宿主。
 *
 * 背景：鸿蒙（和安卓一样）不允许从应用数据目录 exec 二进制，所以「下载 JDK 后
 * 跑 bin/java」这条路走不通。可行做法是把设备上的 libjvm.so 用 dlopen 装进本进程，
 * 再 JNI_CreateJavaVM 建虚拟机——这也正是 AMCL / PojavLauncher 的做法。
 *
 * 本文件只依赖 C++ 标准库与 libdl，不依赖 Qt，方便单独交叉编译和单元测试；
 * 与启动器界面的接线放在 Qt 侧完成。
 *
 * 鸿蒙与安卓都禁止从应用数据目录 exec 二进制，所以两端共用这套「进程内 JVM」实现；
 * 其它平台编译成空实现（IsSupported() 返回 false）。
 */
#ifndef BB_HARMONY_JVM_HOST_H
#define BB_HARMONY_JVM_HOST_H

#include <functional>
#include <string>
#include <vector>

namespace bb {
namespace harmony {

// 一次启动需要的全部信息
struct JvmLaunchSpec {
    std::string jdkRoot;                 // JDK 解压根目录（下面应有 lib/server/libjvm.so）
    std::string classPath;               // 用 ':' 分隔，鸿蒙是 Linux 语义
    std::string mainClass;               // 主类全名，例如 net.minecraft.client.main.Main
    std::vector<std::string> appArgs;    // 传给 main(String[]) 的参数
    std::vector<std::string> vmOptions;  // 额外 JVM 参数（-D / -X 开头）
    int maxHeapMb = 1024;                // 默认堆上限，实际由实例设置覆盖
    std::string nativesDir;              // -Djava.library.path
    // 安卓上启动行里混着不少「启动器级」参数（-p / --module-path 之类），
    // JNI 建虚拟机时不认识它们，严格模式会直接返回 -1。置 true 让 JVM 忽略不认识的选项。
    bool ignoreUnrecognizedOptions = false;
    // JVM 建好、主类还没跑之前回调一次：界面可以在这里把状态切成「运行中」
    std::function<void()> onJvmCreated;
};

// 宿主状态报告：给启动日志和自检页用，每一行都是可核对的事实
struct JvmHostReport {
    bool ok = false;
    std::string stage;                   // 失败在哪一步：locate / dlopen / create / main / stop
    std::string detail;                  // 人话说明（含 errno / JNI 返回码）
    std::string javaVersion;             // 成功后的 java.version
    std::string osArch;                  // 成功后的 os.arch
    std::string jvmImpl;                 // java.vm.name
    std::string output;                  // RunClass 期间被重定向捕获的标准输出
};

class JvmHost {
public:
    JvmHost() = default;
    ~JvmHost();

    JvmHost(const JvmHost&) = delete;
    JvmHost& operator=(const JvmHost&) = delete;

    // 当前平台是否支持进程内 JVM（鸿蒙构建为 true，其余平台为 false）
    static bool IsSupported();

    // 检查一个 JDK 目录是否完整（不建 VM，只做文件级校验），返回空串表示通过
    static std::string ValidateJdkTree(const std::string& jdkRoot);

    // 一次性自检：建 VM、读几条版本属性、销毁 VM，不跑任何主类。
    // 手机端「检测运行环境」用它确认 libjvm 能不能在本进程里起来。
    JvmHostReport Probe(const std::string& jdkRoot);

    // 建 VM 并同步执行 main；返回后 VM 仍在运行（游戏自己的线程还在跑时不要 Stop）
    JvmHostReport Start(const JvmLaunchSpec& spec);

    // 销毁 VM（会等非守护线程退出，可能阻塞）
    void Stop();

    // 请求游戏退出（调 System.exit(0)），用于「停止游戏」按钮；比强杀线程温和
    void RequestExit();

    // 在已建好的 VM 里按指定 classpath 跑一个主类（给安装器处理器链用）。
    // 一个进程只能有一个 JVM，但可以反复往同一个 VM 里加载不同 classpath 的类——
    // 用独立的 URLClassLoader，互不污染。
    JvmHostReport RunClass(const std::string& classPath, const std::string& mainClass,
                           const std::vector<std::string>& args);

    bool IsRunning() const { return m_vm != nullptr; }

    // VM 建立后查一条系统属性（如 java.version），失败返回空串
    std::string GetSystemProperty(const std::string& key);

private:
    void* m_libHandle = nullptr;
    void* m_vm = nullptr;   // JavaVM*
    void* m_env = nullptr;  // JNIEnv*
};

}  // namespace harmony
}  // namespace bb

#endif  // BB_HARMONY_JVM_HOST_H
