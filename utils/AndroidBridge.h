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
#include <QStringList>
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

/**
 * @brief 手机端第三方登录（微信 / QQ）：在软件内打开授权页并自动拉起对应软件
 *
 * 桌面端、非微信 / QQ 方式或参数不合法时返回 false，由调用方回退系统浏览器。
 * 安卓端用一个几乎不可见的 WebView 加载 http(s) 授权地址，自动点击页面上的
 * 授权按钮并截住微信 / QQ 的协议跳转；没装对应软件或页面加载失败时，
 * 内部会自动改回浏览器打开同一个授权地址。
 *
 * @param url      设备码授权地址（必须为 http/https）
 * @param provider 登录方式 id：wechat 或 qq
 * @return 是否已排队开始应用内拉起
 */
bool openAuthInApp(const QString &url, const QString &provider);

/**
 * 内嵌登录窗口的回调：用户关掉窗口 / 页面打不开。
 * 关掉窗口时调用方要取消这次登录；页面打不开时调用方回退系统浏览器。
 */
struct WebLoginCallbacks
{
    std::function<void()> onClosed;
    std::function<void(const QString &error)> onError;
};

/**
 * @brief 手机端在方块盒子里打开微软设备码验证页（带标题栏和关闭按钮）
 *
 * 安卓端在方块盒子界面上盖一层全屏 WebView，带「关闭」按钮和返回键处理；
 * 验证页会自动把设备码填进去。用户关窗 / 页面加载失败会走 callbacks。
 * 非安卓端、参数不合法或已有登录窗口在显示时返回 false。
 *
 * @param url          微软验证页地址（http/https）
 * @param title        标题栏文字
 * @param autoFillCode 设备码；非空时自动用 otc 参数预填
 * @param hint         标题栏下面的一行说明
 * @param accentColor  标题栏底色（用方块盒子当前主题色，如 #2E7D32）
 */
bool openWebLogin(const QString &url, const QString &title, const QString &autoFillCode,
                  const QString &hint, const QString &accentColor,
                  WebLoginCallbacks callbacks);
/// 关掉当前的内嵌登录窗口（不发 onClosed 回调）
void closeWebLogin();

/**
 * 内嵌网页窗口的回调：用户关掉窗口 / 页面打不开。
 * 和登录窗口共用同一层全屏 WebView，但走各自独立的回调。
 */
struct WebPageCallbacks
{
    /// 网页里点了下载：下载地址、建议文件名、所在页面地址
    std::function<void(const QString &url, const QString &fileName,
                       const QString &pageUrl)> onDownload;
    std::function<void()> onClosed;
    std::function<void(const QString &error)> onError;
};

/**
 * @brief 手机端在方块盒子里打开一个普通网页（带标题栏和关闭按钮）
 *
 * 安卓端在方块盒子界面上盖一层全屏 WebView，返回键先走网页后退、退到头再关窗。
 * 非安卓端、参数不合法或已有内嵌窗口在显示时返回 false。
 *
 * @param url         网页地址（http/https）
 * @param title       标题栏文字
 * @param hint        标题栏下面的一行说明
 * @param accentColor 标题栏底色（用方块盒子当前主题色，如 #2E7D32）
 * @param stayHosts   留在内置窗口里浏览的域名（如 "mcapks.net"）；非空时点到其它域名的
 *                    链接会交给系统浏览器打开。留空表示照旧全部留在窗口里。
 */
bool openWebPage(const QString &url, const QString &title, const QString &hint,
                 const QString &accentColor, WebPageCallbacks callbacks,
                 const QStringList &stayHosts = QStringList());
/// 关掉当前的内嵌网页窗口（不发 onClosed 回调；不会关掉登录窗口）
void closeWebPage();

/**
 * @brief 更新内嵌网页窗口顶部的提示文字（下载中 / 下载结果）
 *
 * 传空字符串恢复默认提示。只在网页窗口开着时生效，登录窗口不受影响。
 */
void setWebPageStatus(const QString &text, bool busy);

/// 设置普通网页窗口要注入的控件中文翻译脚本（打开页面前调用；登录窗口不注入）
void setWebPageTranslationScript(const QString &script);

/// 通过包名启动已安装应用（ACTION_MAIN / CATEGORY_LAUNCHER / NEW_TASK）
bool launchApp(const QString &packageName);

/// 启动基岩版 Minecraft（com.mojang.minecraftpe）
bool launchBedrock();

/// 启动方块盒子内置的 Rust 版（Starling/Sunrise 原生启动器与游戏本体，同包内）
bool launchEmbeddedRust();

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
 * @brief 用指定应用打开方块盒子自己目录里的文件（FileProvider content:// URI）
 *
 * 和 openPathWith 的区别：走 FileProvider，安卓 7.0 起也能把应用私有目录里的
 * 文件安全地交给别的应用（例如把下载好的 .hmod 交给 Starling 导入）。
 */
bool openFileWithApp(const QString &packageName, const QString &filePath,
                     const QString &mimeType);

/**
 * @brief 把方块盒子自己目录里的资源文件交给内置 Rust 版导入
 *
 * 走 FileProvider content:// URI 和同包的 LauncherActivity，不需要另外安装
 * Starling；下载好的模组、资源包、光影包会进入内置引擎自己的导入队列。
 */
bool importFileIntoEmbeddedRust(const QString &filePath, const QString &mimeType);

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
