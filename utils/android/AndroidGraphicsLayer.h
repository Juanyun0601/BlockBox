/**
 * @file   AndroidGraphicsLayer.h
 * @brief  安卓端图形层（窗口层 + GL 翻译层 + LWJGL 原生库）的解析、自检与启动参数
 * @author BlockBox Team
 * @date   2026-12-12
 *
 * 安卓没有桌面 OpenGL：Minecraft 要跑起来，必须先有一套「图形层」——
 *   1. 窗口层 libglfw.so：LWJGL 的 GLFW 绑定只认这个名字，它把画面画到启动器给的 Surface 上；
 *   2. GL 翻译层：把电脑版 OpenGL 调用翻译成手机的 OpenGL ES
 *      （GL4ES 走 GL 2.1，MobileGlues 支持 GL 3.2，新版与光影要用后者）；
 *   3. LWJGL 安卓原生库 liblwjgl*.so / libopenal.so。
 *
 * 这一层不再随安装包内置：由新手引导或「设置 → 图形层」按依赖清单下载到应用
 * 私有目录（BlockBox/graphics/<id>），也可以手工解压到 graphics/ 下的子目录。
 * 本模块负责：
 *   - 按用户选的渲染层 + 游戏版本挑一套图形层（见 resolve()）；
 *   - 启动前把库真正 dlopen 一遍（见 prepare()），缺库 / 架构不对当场说清楚；
 *   - 产出 JVM 启动参数与环境变量（见 vmOptions() / environment()）。
 *
 * 非安卓平台（桌面 / 鸿蒙）调用时一律返回「不支持」，不会影响原有启动链路。
 */
#ifndef ANDROIDGRAPHICSLAYER_H
#define ANDROIDGRAPHICSLAYER_H

#include <QString>
#include <QStringList>

#include "utils/MobileGraphicsSettings.h"

namespace AndroidGraphicsLayer {

/** 图形层的来源 */
enum class Source {
    None = 0,       ///< 没找到
    Bundled,        ///< 安装包里内置的
    Dependency      ///< 设置里下载安装的图形层包
};

/** 一次解析的结果：这套图形层能不能用、用在哪里、缺什么 */
struct Layer
{
    bool supported = false;               ///< 当前平台是否有图形层概念（仅安卓为 true）
    bool ready = false;                   ///< 关键库是否齐全
    Source source = Source::None;         ///< 来自安装包还是下载包
    MobileGraphicsSettings::Renderer renderer = MobileGraphicsSettings::Renderer::Gl4es; ///< 实际使用的渲染层
    QString rendererName;                 ///< 渲染层显示名（GL4ES / MobileGlues）
    QString dir;                          ///< 图形层所在目录
    QString version;                      ///< 下载包的版本号（内置时为空）
    QString glfwLib;                      ///< libglfw.so 的绝对路径
    QString glLib;                        ///< GL 翻译层的绝对路径
    QString openalLib;                    ///< libopenal.so（可选，缺了没声音）
    QStringList loadedLibs;               ///< 其余可一并交给 LWJGL 的库
    QStringList missing;                  ///< 缺哪些关键库
    QString detail;                       ///< 一句话状态（界面直接显示）

    /** 状态是否可用 */
    bool isUsable() const { return ready && !glfwLib.isEmpty() && !glLib.isEmpty(); }
};

/** 当前平台是否支持图形层（安卓） */
bool isSupported();

/** 安装包里内置原生库的目录（APK 的 lib/<abi>），拿不到时返回空 */
QString bundledLibDir();

/** 图形层包（下载安装）的根目录：<应用私有目录>/BlockBox/graphics */
QString installedRoot();

/**
 * @brief 按设置与游戏版本挑一套图形层（只做查文件，不加载任何库）
 * @param minecraftVersion 实例的 Minecraft 版本号（用于「自动」判定，可空）
 */
Layer resolve(const QString &minecraftVersion = QString());

/**
 * @brief 启动前真正把图形层加载一遍，并把路径回填到 layer
 *
 * 进程内 JVM 和游戏在同一个进程里：这里先 dlopen（依赖库优先、RTLD_GLOBAL），
 * 之后 LWJGL 再按同一条绝对路径加载就能直接拿到已经加载好的实例，
 * 不会因为 NEEDED 库搜不到而失败。顺便把「这个包在这台设备上到底能不能用」
 * 变成一句可读的失败原因。
 *
 * @param layer  入参为 resolve() 的结果，成功时会被补全
 * @param error  失败原因
 * @return 是否准备成功
 */
bool prepare(Layer &layer, QString *error);

/** 交给 JVM 的启动参数（-D 开头），顺序无关 */
QStringList vmOptions(const Layer &layer);

/** 需要给进程设置的环境变量（形如 KEY=VALUE） */
QStringList environment(const Layer &layer);

/** 界面上的一句话状态：已就绪 / 缺少什么 */
QString statusText(const Layer &layer);

/** 版本号是否属于「必须 OpenGL 3.2」的版本（1.17 及以后） */
bool needsModernOpenGl(const QString &minecraftVersion);

// ── 画布与输入（prepare() 之后才有效）────────────────────────────
/**
 * @brief 把 Activity 上那块 Surface 的 ANativeWindow 交给窗口层
 *
 * 必须在游戏创建窗口之前调用（启动器在起 JVM 前给），否则游戏拿到的是
 * 一块空画布、画面出不来。
 * @param nativeWindow ANativeWindow*（非安卓平台忽略）
 */
bool attachWindow(void *nativeWindow);

/** 画布尺寸变化（旋转 / 分屏） */
void resizeWindow(int width, int height);

/**
 * @brief 触屏输入转成游戏能收到的键鼠事件
 *
 * keyName 用可读名字（"W" / "Space" / "Shift" / "E"…），窗口层自己翻成 GLFW 键值。
 */
bool injectKey(const QString &keyName, bool pressed);
/** 鼠标按键：0 左键（攻击）/ 1 右键（使用）/ 2 中键 */
bool injectMouseButton(int button, bool pressed);
/** 视角拖动：像素增量 */
bool injectCursorDelta(double dx, double dy);
/** 滚轮 */
bool injectScroll(double dx, double dy);
/** 文字输入（聊天） */
bool injectChar(uint codepoint);

} // namespace AndroidGraphicsLayer

#endif // ANDROIDGRAPHICSLAYER_H
