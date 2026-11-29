/*
 * ValidateJdkTree 针对真实 ohos JDK 包的回归。
 *
 * 为什么单独测：设备上最常见的失败是「JDK 装了但校验不通过」——路径布局认错、解压多套一层、
 * 不是 ohos 版。这里拿真实包（deps/harmony-runtime.json 里那个 jdk17）解出来的目录验一遍，
 * 保证校验逻辑对真实产物是放行的，而不是到设备上才发现误判。
 *
 * 编译运行（Linux/WSL，不需要 JDK）：
 *   g++ -std=c++17 -DHARMONY_OS -I<repo>/utils/harmony validate-test.cpp <repo>/utils/harmony/HarmonyJvmHost.cpp -o validate-test -ldl
 *   ./validate-test /path/to/jdk17-ohos [另一个应失败的目录]
 */
#include "HarmonyJvmHost.h"

#include <cstdio>
#include <string>

int main(int argc, char** argv)
{
    int failed = 0;
    if (argc < 2) {
        std::printf("用法: validate-test <jdk根目录> [应被判失败的目录]\n");
        return 2;
    }

    const std::string jdk = argv[1];
    const std::string err = bb::harmony::JvmHost::ValidateJdkTree(jdk);
    std::printf("== ValidateJdkTree(%s) ==\n", jdk.c_str());
    if (err.empty()) {
        std::printf("  [ ok ] 通过（认得出这是可用的 JDK）\n");
    } else {
        std::printf("  [FAIL] 被拒绝: %s\n", err.c_str());
        ++failed;
    }

    if (argc >= 3) {
        const std::string bad = argv[2];
        const std::string badErr = bb::harmony::JvmHost::ValidateJdkTree(bad);
        std::printf("== ValidateJdkTree(%s) ==\n", bad.c_str());
        if (!badErr.empty()) {
            std::printf("  [ ok ] 正确拒绝: %s\n", badErr.c_str());
        } else {
            std::printf("  [FAIL] 本该拒绝却通过了\n");
            ++failed;
        }
    }

    std::printf("\n%s（失败 %d 项）\n", failed == 0 ? "全部通过" : "存在失败", failed);
    return failed == 0 ? 0 : 1;
}
