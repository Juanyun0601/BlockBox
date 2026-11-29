/*
 * HarmonyRuntimePaths —— 鸿蒙端运行时文件位置发现。
 *
 * 进程内 JVM 需要知道两类目录：
 *   1. 应用自己的 native 库目录（libBlockBoxHarmony.so、libglfw.so 都在这里）；
 *   2. 用户装好的运行依赖目录（JDK、图形库）。
 * 第 1 类没法靠「当前工作目录」猜——鸿蒙把 so 放在 bundle 的 libs/ 下，
 * 所以用 dladdr 从本进程里已加载的符号反推，最可靠。
 */
#ifndef BB_HARMONY_RUNTIME_PATHS_H
#define BB_HARMONY_RUNTIME_PATHS_H

#include <string>

namespace bb {
namespace harmony {

// 返回本模块（libBlockBoxHarmony.so）所在目录；失败返回空串
std::string AppLibDirectory();

// 在 dir 里找一个文件名前缀匹配的库（如 "libglfw"），返回绝对路径；找不到返回空串
std::string FindLibrary(const std::string& dir, const std::string& prefix);

// 把多个目录拼成 LD 风格的搜索路径（冒号分隔，跳过空项与重复项）
std::string JoinSearchPath(const std::string& a, const std::string& b);

}  // namespace harmony
}  // namespace bb

#endif  // BB_HARMONY_RUNTIME_PATHS_H
