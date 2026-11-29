/*
 * HarmonyJvmHost 的主机侧回归测试（不需要鸿蒙设备）。
 *
 * 目的：在普通 Linux + 桌面 JDK 上跑一遍「进程内建 JVM → 调主类 main → 读系统属性 → 销毁」
 * 这条链路，验证我们自己的宿主代码（参数拼接、classpath、JNI 调用、错误分段）是对的。
 * 设备上换成 ohos JDK 与 arm64 才是真验证，但这一步能先排掉大部分「我们自己写错」的可能。
 *
 * 编译（WSL/Linux，需要 g++ 与一份 JDK）：
 *   g++ -std=c++17 -DHARMONY_OS -I<repo>/utils/harmony host-test.cpp <repo>/utils/harmony/HarmonyJvmHost.cpp -o host-test -ldl
 * 运行：
 *   ./host-test /usr/lib/jvm/java-17-openjdk-amd64 <probe.jar 路径>
 */
#include "HarmonyJvmHost.h"

#include <cstdio>
#include <string>

using bb::harmony::JvmHost;
using bb::harmony::JvmLaunchSpec;

int main(int argc, char** argv)
{
    const std::string jdkRoot = argc > 1 ? argv[1] : "/usr/lib/jvm/java-17-openjdk-amd64";
    const std::string classPath = argc > 2 ? argv[2] : "probe.jar";

    std::printf("== HarmonyJvmHost 主机回归 ==\n");
    std::printf("jdk=%s\nclasspath=%s\n", jdkRoot.c_str(), classPath.c_str());

    const std::string treeError = JvmHost::ValidateJdkTree(jdkRoot);
    if (!treeError.empty()) {
        std::printf("ValidateJdkTree 失败: %s\n", treeError.c_str());
        return 1;
    }
    std::printf("ValidateJdkTree: OK\n");

    JvmHost host;
    JvmLaunchSpec spec;
    spec.jdkRoot = jdkRoot;
    spec.classPath = classPath;
    // 可选：第 3 个参数起是「主类 + 游戏参数」，默认跑 JavaProbe --bench
    spec.mainClass = argc > 3 ? argv[3] : "bb.probe.JavaProbe";
    if (argc > 3) {
        for (int i = 4; i < argc; ++i) {
            spec.appArgs.push_back(argv[i]);
        }
    } else {
        spec.appArgs = {"--bench"};
    }
    // 安全管理器需要显式允许（JDK 17+），模拟真实启动时会被 wrapper 自动加上
    spec.vmOptions = {"-Djava.security.manager=allow"};
    // 允许外部塞额外 JVM 参数（用分号分隔），便于验证日志重定向等选项
    if (const char* extra = std::getenv("BB_TEST_VMOPT")) {
        std::string text(extra);
        std::string::size_type start = 0;
        while (start <= text.size()) {
            const std::string::size_type sep = text.find(';', start);
            const std::string piece = text.substr(start, sep == std::string::npos ? std::string::npos : sep - start);
            if (!piece.empty()) {
                spec.vmOptions.push_back(piece);
            }
            if (sep == std::string::npos) {
                break;
            }
            start = sep + 1;
        }
    }
    spec.maxHeapMb = 256;

    const auto report = host.Start(spec);
    std::printf("Start.ok=%d\nstage=%s\ndetail=%s\njava=%s\narch=%s\nvm=%s\n",
                report.ok ? 1 : 0, report.stage.c_str(), report.detail.c_str(),
                report.javaVersion.c_str(), report.osArch.c_str(), report.jvmImpl.c_str());
    std::printf("sys.java.home=%s\nsys.java.class.path=%s\n",
                host.GetSystemProperty("java.home").c_str(),
                host.GetSystemProperty("java.class.path").c_str());

    host.Stop();
    std::printf("Stop: done\n");
    return report.ok ? 0 : 2;
}
