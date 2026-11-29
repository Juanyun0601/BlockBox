#include "HarmonyJavaCommand.h"

namespace bb {
namespace harmony {
namespace {

bool IsPrefix(const std::string& value, const char* prefix)
{
    const std::string p(prefix);
    return value.size() >= p.size() && value.compare(0, p.size(), p) == 0;
}

}  // namespace

std::string DeriveJdkRoot(const std::string& javaExecutablePath)
{
    if (javaExecutablePath.empty()) {
        return std::string();
    }
    // 只认以 /bin/java 结尾的路径，别把别的可执行文件误当 java
    static const char* kSuffix = "/bin/java";
    const std::string suffix(kSuffix);
    if (javaExecutablePath.size() <= suffix.size()
        || javaExecutablePath.compare(javaExecutablePath.size() - suffix.size(), suffix.size(), suffix) != 0) {
        return std::string();
    }
    return javaExecutablePath.substr(0, javaExecutablePath.size() - suffix.size());
}

JavaLaunchPlan ParseJavaCommand(const std::string& javaExecutablePath,
                                const std::vector<std::string>& args)
{
    JavaLaunchPlan plan;

    plan.jdkRoot = DeriveJdkRoot(javaExecutablePath);
    if (plan.jdkRoot.empty()) {
        plan.error = "不是标准的 <jdk>/bin/java 路径: " + javaExecutablePath;
        return plan;
    }

    for (size_t i = 0; i < args.size(); ++i) {
        const std::string& arg = args[i];

        // -cp / -classpath：下一个元素是 classpath
        if (arg == "-cp" || arg == "-classpath" || arg == "--class-path") {
            if (i + 1 >= args.size()) {
                plan.error = "-cp 后面没有跟 classpath";
                return plan;
            }
            plan.classPath = args[++i];
            continue;
        }
        // -cp=xxx 形式
        if (IsPrefix(arg, "-cp=") || IsPrefix(arg, "--class-path=")) {
            plan.classPath = arg.substr(arg.find('=') + 1);
            continue;
        }

        if (plan.mainClass.empty()) {
            if (!arg.empty() && arg[0] == '-') {
                plan.vmOptions.push_back(arg);
            } else {
                plan.mainClass = arg;
            }
        } else {
            plan.appArgs.push_back(arg);
        }
    }

    if (plan.classPath.empty()) {
        plan.error = "命令行里没有 -cp / -classpath，无法确定 classpath";
        return plan;
    }
    if (plan.mainClass.empty()) {
        plan.error = "命令行里找不到主类";
        return plan;
    }
    plan.valid = true;
    return plan;
}

}  // namespace harmony
}  // namespace bb
