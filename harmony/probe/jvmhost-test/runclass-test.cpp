/*
 * 常驻 JVM 会话回归：一个 VM，反复以 ClassRunner 跑不同 classpath 的工具，并各自落输出。
 *
 * 这正是鸿蒙上「加载器安装 + 处理器链」需要的形态：一个进程只能建一次 JVM。
 *
 *   g++ -std=c++17 -DHARMONY_OS -I<repo>/utils/harmony runclass-test.cpp <repo>/utils/harmony/HarmonyJvmHost.cpp -o runclass-test -ldl
 *   ./runclass-test <JDK> <probe.jar> <testapp.jar> <捕获目录>
 */
#include "HarmonyJvmHost.h"

#include <cstdio>
#include <string>
#include <vector>

using bb::harmony::JvmHost;
using bb::harmony::JvmLaunchSpec;

namespace {

int g_failed = 0;

void Check(bool cond, const char* what)
{
    std::printf(cond ? "  [ ok ] %s\n" : "  [FAIL] %s\n", what);
    if (!cond) {
        ++g_failed;
    }
}

std::string ReadAll(const std::string& path)
{
    std::string text;
    FILE* f = std::fopen(path.c_str(), "rb");
    if (!f) {
        return text;
    }
    char buf[4096];
    size_t n = 0;
    while ((n = std::fread(buf, 1, sizeof(buf), f)) > 0) {
        text.append(buf, n);
    }
    std::fclose(f);
    return text;
}

}  // namespace

int main(int argc, char** argv)
{
    if (argc < 4) {
        std::printf("用法: runclass-test <JDK> <probe.jar> <testapp.jar> [捕获目录默认/tmp]\n");
        return 2;
    }
    const std::string jdk = argv[1];
    const std::string probeJar = argv[2];
    const std::string testAppJar = argv[3];
    const std::string captureDir = argc > 4 ? argv[4] : "/tmp";

    JvmHost host;
    JvmLaunchSpec spec;
    spec.jdkRoot = jdk;
    spec.classPath = probeJar;
    // 会话形态：主类只做「装好退出拦截然后立刻返回」，VM 留着给后面的工具用
    spec.mainClass = "bb.launcher.GameBootstrap";
    spec.appArgs = {"bb.launcher.ClassRunner"};
    spec.vmOptions = {"-Djava.security.manager=allow"};
    spec.maxHeapMb = 256;

    const auto startReport = host.Start(spec);
    std::printf("Start.ok=%d stage=%s %s\n", startReport.ok ? 1 : 0, startReport.stage.c_str(),
                startReport.detail.c_str());
    if (!startReport.ok) {
        return 1;
    }

    std::printf("== 会话内连续执行工具 ==\n");

    // 1) 工具 A：会 System.exit 的 jar，输出要落到自己的捕获文件
    {
        const std::string cap = captureDir + "/cap-a.log";
        std::remove(cap.c_str());
        const auto r = host.RunClass(probeJar, "bb.launcher.ClassRunner",
                                     {testAppJar, "bb.probe.ExitProbe", "--capture=" + cap});
        Check(r.ok, "工具 A 执行成功（退出被拦截）");
        const std::string text = ReadAll(cap);
        Check(text.find("准备 System.exit") != std::string::npos, "工具 A 输出已落盘");
    }

    // 2) 工具 B：同一 VM 再跑另一套 classpath
    {
        const std::string cap = captureDir + "/cap-b.log";
        std::remove(cap.c_str());
        const auto r = host.RunClass(probeJar, "bb.launcher.ClassRunner",
                                     {probeJar, "bb.probe.JavaProbe", "--bench", "--capture=" + cap});
        Check(r.ok, "工具 B 执行成功");
        const std::string text = ReadAll(cap);
        Check(text.find("JVM_PROBE_OK") != std::string::npos, "工具 B 输出已落盘");
    }

    // 3) 负例：类不存在要明确失败
    {
        const auto r = host.RunClass(probeJar, "bb.launcher.ClassRunner",
                                     {probeJar, "bb.probe.NotThere"});
        Check(!r.ok, "不存在的主类被判定失败");
    }

    host.Stop();
    std::printf("\n%s（失败 %d 项）\n", g_failed == 0 ? "全部通过" : "存在失败", g_failed);
    return g_failed == 0 ? 0 : 1;
}
