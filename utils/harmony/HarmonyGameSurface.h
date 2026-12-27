/*
 * HarmonyGameSurface —— 把方块盒子的窗口与输入交给游戏的原生层（libglfw.so）。
 *
 * 鸿蒙端游戏跑在启动器进程里，游戏要的是「一块能画的 surface」和「键鼠事件」，
 * 这两样只有 Qt 这边知道。于是：
 *   - surface：Qt 窗口的 winId 在 OHOS 上就是 WindowNode*，其首个字段是 OHNativeWindow*，
 *     取到之后用 OH_NativeWindow_GetSurfaceId 换成 surfaceId，再调用 libglfw 的注入接口；
 *   - 输入：Qt 事件 → GLFW 键码 → bb_glfw_inject_*。
 *
 * libglfw.so 用 dlopen 动态加载：启动器本身不链接它，避免和其它平台的 GLFW 打架。
 */
#ifndef BB_HARMONY_GAME_SURFACE_H
#define BB_HARMONY_GAME_SURFACE_H

#include <QObject>
#include <QString>

class QWindow;

class HarmonyGameSurface : public QObject {
    Q_OBJECT

public:
    explicit HarmonyGameSurface(QObject* parent = nullptr);
    ~HarmonyGameSurface() override;

    // 载入 libglfw.so（默认按名字找，找不到就用 fallbackPath）
    bool attach(const QString& fallbackPath, QString* error);

    // 把 Qt 窗口的 surface 交给游戏原生层
    bool bindWindow(QWindow* window, QString* error);

    // 同步窗口尺寸（像素）
    void updateSize(int width, int height);

    // 开始/停止把 Qt 事件转发给游戏
    void setInputEnabled(bool enabled);
    bool inputEnabled() const { return m_inputEnabled; }

    // 屏幕触屏控件用：按「操作设置」里的键名 / 鼠标键 / 视角增量注入游戏
    void injectKeyByName(const QString& keyName, bool pressed);
    void injectMouseButton(int button, bool pressed);
    void injectCursorDelta(double dx, double dy);

    // 悬浮按键铺开时停止把原始鼠标 / 触屏直接转发给游戏（键盘仍照常转发），
    // 免得点屏幕按键时游戏也收到一次同样的点击
    void setDirectTouchPassthrough(bool enabled);
    bool directTouchPassthrough() const { return m_directTouchPassthrough; }

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void forwardKey(QEvent* event);
    void forwardMouse(QEvent* event);
    void forwardWheel(QEvent* event);
    void forwardTouch(QEvent* event);

    void* m_lib = nullptr;
    void (*m_setSurfaceId)(unsigned long long) = nullptr;
    void (*m_setSizeHint)(int, int) = nullptr;
    void (*m_injectKey)(int, int, int, int) = nullptr;
    void (*m_injectChar)(unsigned int, int) = nullptr;
    void (*m_injectMouseButton)(int, int, int) = nullptr;
    void (*m_injectCursorPos)(double, double) = nullptr;
    void (*m_injectScroll)(double, double) = nullptr;
    void (*m_injectFramebufferSize)(int, int) = nullptr;
    void (*m_injectFocus)(int) = nullptr;
    int (*m_cursorMode)() = nullptr;

    bool m_inputEnabled = false;
    bool m_directTouchPassthrough = true;
    double m_pointerX = 0.0;
    double m_pointerY = 0.0;
    // 光标锁定（FPS 模式）时喂给游戏的是「累计虚拟坐标」，避免视角在屏幕坐标间乱跳
    double m_virtualX = 0.0;
    double m_virtualY = 0.0;
    bool m_leftDown = false;
    bool m_rightDown = false;
};

#endif  // BB_HARMONY_GAME_SURFACE_H
