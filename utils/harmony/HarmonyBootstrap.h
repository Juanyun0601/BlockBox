/*
 * HarmonyBootstrap —— 把内嵌在 so 里的启动壳 jar 落到应用目录。
 *
 * GameBootstrap（退出拦截 + 日志重定向）和 JarRunner（按 MANIFEST 跑可执行 jar）都在这颗 jar 里，
 * 进程内跑游戏与安装器都要用到它。jar 通过 Qt 资源内嵌（:/harmony/bootstrap.jar），
 * 首次使用时写到 <应用数据目录>/bootstrap.jar，之后直接复用。
 */
#ifndef BB_HARMONY_BOOTSTRAP_H
#define BB_HARMONY_BOOTSTRAP_H

#include <string>

namespace bb {
namespace harmony {

// 返回 bootstrap.jar 的绝对路径；写不出来返回空串。error 里带失败原因（可选）
std::string EnsureBootstrapJar(std::string* error = nullptr);

}  // namespace harmony
}  // namespace bb

#endif  // BB_HARMONY_BOOTSTRAP_H
