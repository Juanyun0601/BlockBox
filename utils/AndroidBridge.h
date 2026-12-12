/**
 * @file   AndroidBridge.h
 * @brief  Android 运行时桥接 — 通过 JNI 调用系统 Intent 的轻量封装
 *
 * 仅在 Q_OS_ANDROID 下有真实实现（QJniObject，Qt 6.4+）；
 * 桌面平台所有接口安全返回 false，调用方无需关心平台差异。
 *
 * 参考 PojavLauncher / FCL (Fold Craft Launcher) 的安卓端实践：
 *  - 启动基岩版：ACTION_MAIN + setPackage("com.mojang.minecraftpe")
 *  - 安装 APK：ACTION_VIEW + FileProvider content:// URI（若宿主
 *    gradle 未引入 androidx.core 则优雅降级返回 false，由调用方
 *    提示用户到文件管理器手动安装）
 */
#pragma once

#include <QString>
#include <QtGlobal>

#include <functional>

QT_BEGIN_NAMESPACE
class QPixmap;
QT_END_NAMESPACE

namespace AndroidBridge
{
/// 编译期是否为安卓目标（桌面恒为 false）
bool isAndroidRuntime();

/// 系统栏（顶部状态栏 / 底部导航条）当前状态
enum class SystemBarsState
{
    Unknown, ///< 窗口还没拿到 insets，无法判断
    Hidden,  ///< 已沉浸：两条系统栏都不显示
    Visible  ///< 至少有一条系统栏正露在外面
};

/// 隐藏状态栏等系统栏（沉浸式，顶部时间/电量不再显示）；
/// 必须在 Qt 主线程（即 Android UI 线程）调用。返回是否成功下发。
bool applyImmersiveMode();

/// 查询系统栏现在是否还露着（用来判断需不需要重新下发隐藏）
SystemBarsState systemBarsState();

/**
 * @brief 安装沉浸模式维持器：启动时先隐藏一次，之后在窗口显示/重新获得
 *        焦点、从后台切回、旋转屏幕时自动补回，并低频自检系统是否又把
 *        系统栏放了回来。必须在 QApplication 构造之后、Qt 主线程调用。
 *        桌面端为空实现。
 */
void installImmersiveMode();

/**
 * @brief 安卓 11+：仅检查是否已获得"所有文件访问"权限，不跳转
 * @return 当前是否已授权。API 30 以下恒返回 true（走 requestLegacyExternalStorage）。
 */
bool hasAllFilesAccess();

/**
 * @brief 安卓 11+：检查"所有文件访问"权限（MANAGE_EXTERNAL_STORAGE）
 * @return 当前是否已授权。未授权时会跳转本应用的系统授权页，
 *         用户授权返回后由调用方重新进入目录。API 30 以下恒返回 true
 *         （走 requestLegacyExternalStorage）。
 */
bool ensureAllFilesAccess();

/**
 * @brief 旧版存储权限（READ/WRITE_EXTERNAL_STORAGE，清单里声明到 API 32）
 *        是否已授权。API 33+ 权限本身已失效，恒返回 true；API 30-32 拿到
 *        「所有文件访问」时会自动带上，一般走 ensureAllFilesAccess 即可。
 */
bool hasLegacyStoragePermission();

/**
 * @brief 弹系统授权框申请旧版存储权限（API 23-32）：
 *        23-28 申请读写两条，29-32 只申请 READ（WRITE 已从清单移除）。
 *        系统弹窗异步出结果，无需等待，之后用 hasLegacyStoragePermission 复查。
 * @return 是否成功发起申请（无权限可申请 / 上下文缺失时返回 false）。
 */
bool requestLegacyStoragePermissions();

/// 通过包名启动已安装应用（ACTION_MAIN / CATEGORY_LAUNCHER / NEW_TASK）
bool launchApp(const QString &packageName);

/// 启动基岩版 Minecraft（com.mojang.minecraftpe）
bool launchBedrock();

/// 调用系统安装器安装 APK；失败（无 FileProvider 等）返回 false
bool installApk(const QString &apkPath);

/// 通过系统分享面板把文件分享给其他应用（用于把导出包发给安卓启动器）
bool shareFile(const QString &filePath, const QString &mimeType);

/// 检测某包名应用是否已安装
bool isAppInstalled(const QString &packageName);

/**
 * @brief 用指定应用打开本地路径（ACTION_VIEW + file:// URI + setPackage）
 * @param packageName 目标应用包名，如 MT 管理器的 mt.sorter
 * @param path        要打开的文件或目录绝对路径
 * @param mimeType    传给目标应用的 MIME，目录一般用 resource/folder
 * @return 未安装、URI 组装失败或 Intent 被拒绝时返回 false，由调用方回退
 */
bool openPathWith(const QString &packageName, const QString &path, const QString &mimeType);

/**
 * @brief 安卓桌面快捷启动：把一个目标固定到手机桌面（系统 ShortcutManager）
 *
 * 系统会先弹确认框，用户点「添加」后桌面出现带图标的快捷方式；快捷方式的
 * Intent 携带 @p payloadJson（extra blockbox.quicklaunch）拉起应用，C++ 侧
 * 经 takePendingQuickLaunchPayload（冷启动）或 setQuickLaunchPayloadHandler
 * 注册的回调（应用已运行，singleTop onNewIntent）收到同一份载荷。
 *
 * @param shortcutId  稳定 ID：同 ID 重新发送会更新桌面上已有的快捷方式
 * @param label       桌面图标下显示的名字
 * @param payloadJson 快捷启动载荷 JSON（与 .blockbox 文件载荷同一格式）
 * @param icon        桌面图标（存档封面 / 服务器图标），为空时用应用图标兜底
 * @return 是否成功发起固定请求（系统确认框应当已弹出）。
 *         系统版本低于 Android 8.0 或桌面不支持时返回 false 并给出原因。
 */
bool requestHomeScreenShortcut(const QString &shortcutId, const QString &label,
                               const QString &payloadJson, const QPixmap &icon,
                               QString *errorMessage = nullptr);

/**
 * @brief 取走冷启动时暂存的快捷启动载荷（点桌面快捷方式拉起应用的那次）
 *
 * 冷启动路径上 Qt 还没就绪，Java 侧先把载荷存了起来；启动流程完成、
 * 主窗口就绪后调这个接口取走处理。取走即清空，保证只处理一次。
 * 应用已运行（onNewIntent）的载荷不走这里，直接经 handler 回调送达。
 */
QString takePendingQuickLaunchPayload();

/** 快捷启动载荷回调：收到快捷方式 Intent 里的载荷 JSON（Qt 主线程调用） */
using QuickLaunchPayloadHandler = std::function<void(const QString &payloadJson)>;

/**
 * @brief 注册热启动（应用运行中再次点桌面快捷方式）的载荷回调
 *
 * 内部在 com/blockbox/launcher/BlockBoxBridge 上注册 native
 * dispatchQuickLaunchPayload：Android UI 线程触发，自动转投 Qt 主线程
 * 后调用 @p handler（载荷 JSON）。应用生命周期内注册一次即可。
 */
void setQuickLaunchPayloadHandler(QuickLaunchPayloadHandler handler);

/**
 * @brief 取走冷启动时暂存的 blockbox:// 链接（浏览器 / 微信授权完回跳拉起软件）
 *
 * 和快捷启动载荷同一条路：点链接拉起应用时 Qt 还没就绪，Java 侧先存起来，
 * 主窗口就绪后取走交给 MainWindow::handleExternalJoinUrl。取走即清空。
 */
QString takePendingExternalUrl();

/** blockbox:// 链接回调：软件已在运行时浏览器回跳过来（Qt 主线程调用） */
using ExternalUrlHandler = std::function<void(const QString &url)>;

/**
 * @brief 注册「软件运行中收到 blockbox:// 链接」的回调
 *
 * 内部在 com/blockbox/launcher/BlockBoxBridge 上注册 native dispatchExternalUrl。
 * 用于浏览器 / 微信授权完成后回跳把软件拉到前台（登录本身靠设备码轮询完成）。
 * 应用生命周期内注册一次即可。
 */
void setExternalUrlHandler(ExternalUrlHandler handler);

} // namespace AndroidBridge
