/*
 * HarmonyJavaCommand 解析回归：拿真实 Minecraft 启动命令的形态校验拆分结果。
 *
 * 编译运行（WSL/Linux，不需要 JDK）：
 *   g++ -std=c++17 -I<repo>/utils/harmony parse-test.cpp <repo>/utils/harmony/HarmonyJavaCommand.cpp -o parse-test
 *   ./parse-test
 */
#include "HarmonyJavaCommand.h"

#include <cstdio>
#include <string>
#include <vector>

using bb::harmony::JavaLaunchPlan;
using bb::harmony::ParseJavaCommand;

namespace {

int g_failed = 0;

void Check(bool cond, const char* what)
{
    if (!cond) {
        std::printf("  [FAIL] %s\n", what);
        ++g_failed;
    } else {
        std::printf("  [ ok ] %s\n", what);
    }
}

// 1.20.1 + Forge 形态：大量 -D、-cp、主类、一堆 --key value
void CaseForge()
{
    std::printf("== 原版/Forge 形态 ==\n");
    const std::string java = "/data/storage/el2/base/files/jdk/jre17/bin/java";
    const std::vector<std::string> args = {
        "-Dfile.encoding=UTF-8",
        "-Dstderr.encoding=UTF-8",
        "-Djava.library.path=/data/storage/el2/base/files/instance/natives",
        "-DignoreList=client-extra.jar,1.20.1.jar,1.20.1-forge-47.4.0.jar",
        "-Xmx2048M",
        "-XX:+UseG1GC",
        "-cp",
        "/data/a.jar:/data/b.jar:/data/c.jar",
        "net.minecraft.client.main.Main",
        "--username", "Steve",
        "--version", "1.20.1-forge-47.4.0",
        "--gameDir", "/data/storage/el2/base/files/instance",
        "--assetsDir", "/data/storage/el2/base/files/assets",
        "--assetIndex", "5",
        "--uuid", "00000000000000000000000000000000",
        "--accessToken", "0",
        "--userType", "legacy",
    };

    const JavaLaunchPlan plan = ParseJavaCommand(java, args);
    Check(plan.valid, "解析成功");
    Check(plan.error.empty(), "无错误信息");
    Check(plan.jdkRoot == "/data/storage/el2/base/files/jdk/jre17", "jdkRoot 去掉了 /bin/java");
    Check(plan.classPath == "/data/a.jar:/data/b.jar:/data/c.jar", "classpath 正确");
    Check(plan.mainClass == "net.minecraft.client.main.Main", "主类正确");
    Check(plan.vmOptions.size() == 6, "6 个 JVM 参数");
    Check(plan.vmOptions.back() == "-XX:+UseG1GC", "VM 参数顺序保持");
    Check(plan.appArgs.size() == 16, "16 个游戏参数");
    Check(plan.appArgs.front() == "--username" && plan.appArgs[1] == "Steve", "游戏参数原样保留");
}

// -cp 写在最前面的变体 + -cp=xxx 形式
void CaseCpFirst()
{
    std::printf("== -cp 前置 / -cp= 形式 ==\n");
    const std::string java = "/files/java/bin/java";
    {
        const std::vector<std::string> args = {"-classpath", "/x.jar", "com.example.Main", "-a", "1"};
        const JavaLaunchPlan p = ParseJavaCommand(java, args);
        Check(p.valid && p.classPath == "/x.jar" && p.mainClass == "com.example.Main", "-classpath 形式");
        Check(p.appArgs.size() == 2 && p.appArgs[0] == "-a", "主类后的 -a 属于游戏参数");
    }
    {
        const std::vector<std::string> args = {"-cp=/y.jar", "com.example.Main"};
        const JavaLaunchPlan p = ParseJavaCommand(java, args);
        Check(p.valid && p.classPath == "/y.jar" && p.mainClass == "com.example.Main", "-cp= 形式");
        Check(p.vmOptions.empty() && p.appArgs.empty(), "无多余参数");
    }
}

// 错误路径：这些情况必须明确失败，而不是悄悄起一个空 JVM
void CaseErrors()
{
    std::printf("== 错误输入 ==\n");
    {
        const JavaLaunchPlan p = ParseJavaCommand("/usr/bin/env", {"-cp", "/a.jar", "X"});
        Check(!p.valid && !p.error.empty(), "非 bin/java 路径被拒");
    }
    {
        const JavaLaunchPlan p = ParseJavaCommand("/files/bin/java", {"-cp"});
        Check(!p.valid, "-cp 缺值被拒");
    }
    {
        const JavaLaunchPlan p = ParseJavaCommand("/files/bin/java", {"-Xmx1G", "Main.class"});
        Check(!p.valid && p.error.find("classpath") != std::string::npos, "缺 classpath 被拒");
    }
    {
        const JavaLaunchPlan p = ParseJavaCommand("/files/bin/java", {"-cp", "/a.jar", "-Xmx1G"});
        Check(!p.valid && p.error.find("主类") != std::string::npos, "缺主类被拒");
    }
}

}  // namespace

int main()
{
    CaseForge();
    CaseCpFirst();
    CaseErrors();
    std::printf("\n%s（失败 %d 项）\n", g_failed == 0 ? "全部通过" : "存在失败", g_failed);
    return g_failed == 0 ? 0 : 1;
}
