#include "HarmonyGameSurface.h"

#if defined(HARMONY_OS)

#include <QEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QTouchEvent>
#include <QWheelEvent>
#include <QWindow>

#include <dlfcn.h>
#include <native_window/external_window.h>

namespace {

// GLFW 键码（与 bb_glfw.h 保持一致）
enum : int {
    kKeySpace = 32,
    kKeyEscape = 256,
    kKeyEnter = 257,
    kKeyTab = 258,
    kKeyBackspace = 259,
    kKeyInsert = 260,
    kKeyDelete = 261,
    kKeyRight = 262,
    kKeyLeft = 263,
    kKeyDown = 264,
    kKeyUp = 265,
    kKeyPageUp = 266,
    kKeyPageDown = 267,
    kKeyHome = 268,
    kKeyEnd = 269,
    kKeyCapsLock = 280,
    kKeyF1 = 290,
    kKeyLeftShift = 340,
    kKeyLeftControl = 341,
    kKeyLeftAlt = 342,
    kKeyRightShift = 344,
    kKeyRightControl = 345,
    kKeyRightAlt = 346,
};

int QtKeyToGlfw(int key)
{
    if (key >= Qt::Key_A && key <= Qt::Key_Z) {
        return 'A' + (key - Qt::Key_A);
    }
    if (key >= Qt::Key_0 && key <= Qt::Key_9) {
        return '0' + (key - Qt::Key_0);
    }
    if (key >= Qt::Key_F1 && key <= Qt::Key_F12) {
        return kKeyF1 + (key - Qt::Key_F1);
    }
    switch (key) {
    case Qt::Key_Space:
        return kKeySpace;
    case Qt::Key_Escape:
        return kKeyEscape;
    case Qt::Key_Return:
    case Qt::Key_Enter:
        return kKeyEnter;
    case Qt::Key_Tab:
        return kKeyTab;
    case Qt::Key_Backspace:
        return kKeyBackspace;
    case Qt::Key_Insert:
        return kKeyInsert;
    case Qt::Key_Delete:
        return kKeyDelete;
    case Qt::Key_Right:
        return kKeyRight;
    case Qt::Key_Left:
        return kKeyLeft;
    case Qt::Key_Down:
        return kKeyDown;
    case Qt::Key_Up:
        return kKeyUp;
    case Qt::Key_PageUp:
        return kKeyPageUp;
    case Qt::Key_PageDown:
        return kKeyPageDown;
    case Qt::Key_Home:
        return kKeyHome;
    case Qt::Key_End:
        return kKeyEnd;
    case Qt::Key_CapsLock:
        return kKeyCapsLock;
    case Qt::Key_Shift:
        return kKeyLeftShift;
    case Qt::Key_Control:
        return kKeyLeftControl;
    case Qt::Key_Alt:
        return kKeyLeftAlt;
    case Qt::Key_Comma:
        return ',';
    case Qt::Key_Period:
        return '.';
    case Qt::Key_Slash:
        return '/';
    case Qt::Key_Semicolon:
        return ';';
    case Qt::Key_Apostrophe:
        return '\'';
    case Qt::Key_BracketLeft:
        return '[';
    case Qt::Key_BracketRight:
        return ']';
    case Qt::Key_Backslash:
        return '\\';
    case Qt::Key_Minus:
        return '-';
    case Qt::Key_Equal:
        return '=';
    case Qt::Key_QuoteLeft:
        return '`';
    default:
        return -1;
    }
}

// 「操作设置」里保存的键名（"W" / "Space" / "Shift"…）→ GLFW 键码，
// 与安卓窗口层的 bb_glfw_android_keycode 保持同一套名字。
int KeyNameToGlfw(const QString& keyName)
{
    const QByteArray bytes = keyName.trimmed().toUtf8();
    if (bytes.isEmpty()) {
        return -1;
    }
    if (bytes.size() == 1) {
        const char c = bytes.at(0);
        if (c >= 'a' && c <= 'z') {
            return 'A' + (c - 'a');
        }
        if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            return c;
        }
    }
    struct NamedKey { const char* name; int code; };
    static const NamedKey kNames[] = {
        {"Space", 32}, {"Apostrophe", 39}, {"Comma", 44}, {"Minus", 45},
        {"Period", 46}, {"Slash", 47}, {"Semicolon", 59}, {"Equal", 61},
        {"LeftBracket", 91}, {"Backslash", 92}, {"RightBracket", 93},
        {"GraveAccent", 96}, {"Escape", 256}, {"Enter", 257}, {"Tab", 258},
        {"Backspace", 259}, {"Insert", 260}, {"Delete", 261}, {"Right", 262},
        {"Left", 263}, {"Down", 264}, {"Up", 265}, {"PageUp", 266},
        {"PageDown", 267}, {"Home", 268}, {"End", 269}, {"CapsLock", 280},
        {"ScrollLock", 281}, {"NumLock", 282}, {"PrintScreen", 283},
        {"Pause", 284}, {"F1", 290}, {"F2", 291}, {"F3", 292}, {"F4", 293},
        {"F5", 294}, {"F6", 295}, {"F7", 296}, {"F8", 297}, {"F9", 298},
        {"F10", 299}, {"F11", 300}, {"F12", 301}, {"LeftShift", 340},
        {"Shift", 340}, {"LeftControl", 341}, {"Ctrl", 341},
        {"Control", 341}, {"LeftAlt", 342}, {"Alt", 342},
        {"LeftSuper", 343}, {"RightShift", 344}, {"RightControl", 345},
        {"RightAlt", 346},
    };
    for (const NamedKey& entry : kNames) {
        if (qstrcmp(bytes.constData(), entry.name) == 0) {
            return entry.code;
        }
    }
    return -1;
}

// OHOS 上 Qt 的 winId 是 WindowNode*，其首个字段就是 OHNativeWindow*
void* NativeWindowOf(QWindow* window)
{
    if (!window) {
        return nullptr;
    }
    void* node = reinterpret_cast<void*>(window->winId());
    if (!node) {
        return nullptr;
    }
    return *reinterpret_cast<void**>(node);
}

}  // namespace

HarmonyGameSurface::HarmonyGameSurface(QObject* parent)
    : QObject(parent)
{
}

HarmonyGameSurface::~HarmonyGameSurface()
{
    if (m_lib) {
        ::dlclose(m_lib);
        m_lib = nullptr;
    }
}

bool HarmonyGameSurface::attach(const QString& fallbackPath, QString* error)
{
    const QByteArray primary = "libglfw.so";
    m_lib = ::dlopen(primary.constData(), RTLD_NOW | RTLD_LOCAL);
    if (!m_lib && !fallbackPath.isEmpty()) {
        m_lib = ::dlopen(fallbackPath.toUtf8().constData(), RTLD_NOW | RTLD_LOCAL);
    }
    if (!m_lib) {
        const char* err = ::dlerror();
        if (error) {
            *error = QStringLiteral("加载 libglfw.so 失败: %1").arg(QString::fromUtf8(err ? err : "unknown"));
        }
        return false;
    }

    m_setSurfaceId = reinterpret_cast<void (*)(unsigned long long)>(::dlsym(m_lib, "bb_glfw_set_surface_id"));
    m_setSizeHint = reinterpret_cast<void (*)(int, int)>(::dlsym(m_lib, "bb_glfw_set_window_size_hint"));
    m_injectKey = reinterpret_cast<void (*)(int, int, int, int)>(::dlsym(m_lib, "bb_glfw_inject_key"));
    m_injectChar = reinterpret_cast<void (*)(unsigned int, int)>(::dlsym(m_lib, "bb_glfw_inject_char"));
    m_injectMouseButton = reinterpret_cast<void (*)(int, int, int)>(::dlsym(m_lib, "bb_glfw_inject_mouse_button"));
    m_injectCursorPos = reinterpret_cast<void (*)(double, double)>(::dlsym(m_lib, "bb_glfw_inject_cursor_pos"));
    m_injectScroll = reinterpret_cast<void (*)(double, double)>(::dlsym(m_lib, "bb_glfw_inject_scroll"));
    m_injectFramebufferSize = reinterpret_cast<void (*)(int, int)>(::dlsym(m_lib, "bb_glfw_inject_framebuffer_size"));
    m_injectFocus = reinterpret_cast<void (*)(int)>(::dlsym(m_lib, "bb_glfw_inject_focus"));
    m_cursorMode = reinterpret_cast<int (*)()>(::dlsym(m_lib, "bb_glfw_cursor_mode"));

    if (!m_setSurfaceId || !m_injectKey || !m_injectCursorPos) {
        if (error) {
            *error = QStringLiteral("libglfw.so 里缺少注入接口（版本不匹配？）");
        }
        return false;
    }
    return true;
}

bool HarmonyGameSurface::bindWindow(QWindow* window, QString* error)
{
    if (!m_setSurfaceId) {
        if (error) {
            *error = QStringLiteral("还没加载 libglfw.so");
        }
        return false;
    }
    void* nativeWindow = NativeWindowOf(window);
    if (!nativeWindow) {
        if (error) {
            *error = QStringLiteral("拿不到窗口的 OHNativeWindow");
        }
        return false;
    }
    uint64_t surfaceId = 0;
    const int32_t rc = OH_NativeWindow_GetSurfaceId(reinterpret_cast<OHNativeWindow*>(nativeWindow), &surfaceId);
    if (rc != 0 || surfaceId == 0) {
        if (error) {
            *error = QStringLiteral("OH_NativeWindow_GetSurfaceId 失败: rc=%1").arg(rc);
        }
        return false;
    }
    m_setSurfaceId(surfaceId);
    if (m_setSizeHint && window) {
        m_setSizeHint(window->width(), window->height());
    }
    return true;
}

void HarmonyGameSurface::updateSize(int width, int height)
{
    if (m_injectFramebufferSize && width > 0 && height > 0) {
        m_injectFramebufferSize(width, height);
    }
}

void HarmonyGameSurface::setInputEnabled(bool enabled)
{
    if (!m_inputEnabled && enabled && parent()) {
        if (QWindow* window = qobject_cast<QWindow*>(parent())) {
            window->installEventFilter(this);
        }
    } else if (m_inputEnabled && !enabled && parent()) {
        if (QWindow* window = qobject_cast<QWindow*>(parent())) {
            window->removeEventFilter(this);
        }
    }
    m_inputEnabled = enabled;
    if (m_injectFocus) {
        m_injectFocus(enabled ? 1 : 0);
    }
}

void HarmonyGameSurface::injectKeyByName(const QString& keyName, bool pressed)
{
    if (!m_injectKey) {
        return;
    }
    const int code = KeyNameToGlfw(keyName);
    if (code < 0) {
        return;
    }
    m_injectKey(code, code, pressed ? 1 : 0, 0);
}

void HarmonyGameSurface::injectMouseButton(int button, bool pressed)
{
    if (m_injectMouseButton) {
        m_injectMouseButton(button, pressed ? 1 : 0, 0);
    }
}

void HarmonyGameSurface::injectCursorDelta(double dx, double dy)
{
    if (!m_injectCursorPos) {
        return;
    }
    const bool locked = (m_cursorMode != nullptr)
        && (m_cursorMode() == 0x00034003 /* CURSOR_DISABLED */);
    if (locked) {
        // 锁视角时游戏吃的是累计虚拟坐标，和 fromMouse 的用法一致
        m_virtualX += dx;
        m_virtualY += dy;
        m_pointerX = m_virtualX;
        m_pointerY = m_virtualY;
        m_injectCursorPos(m_virtualX, m_virtualY);
    } else {
        // 菜单里没有锁定光标：按真实光标位置累加，点击才落得准
        m_pointerX += dx;
        m_pointerY += dy;
        m_virtualX = m_pointerX;
        m_virtualY = m_pointerY;
        m_injectCursorPos(m_pointerX, m_pointerY);
    }
}

void HarmonyGameSurface::setDirectTouchPassthrough(bool enabled)
{
    m_directTouchPassthrough = enabled;
}

bool HarmonyGameSurface::eventFilter(QObject* watched, QEvent* event)
{
    if (!m_inputEnabled || !m_injectKey) {
        return QObject::eventFilter(watched, event);
    }
    // 悬浮按键铺在窗口上时，鼠标 / 触屏由悬浮层处理并转成注入输入，
    // 原始事件不再直接喂给游戏，避免同一个点击被响应两次；键盘照常转发。
    if (!m_directTouchPassthrough) {
        switch (event->type()) {
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseMove:
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate:
        case QEvent::TouchEnd:
        case QEvent::TouchCancel:
        case QEvent::Wheel:
            return QObject::eventFilter(watched, event);
        default:
            break;
        }
    }
    switch (event->type()) {
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
        forwardKey(event);
        break;
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseMove:
        forwardMouse(event);
        break;
    case QEvent::Wheel:
        forwardWheel(event);
        break;
    case QEvent::TouchBegin:
    case QEvent::TouchUpdate:
    case QEvent::TouchEnd:
        forwardTouch(event);
        break;
    default:
        break;
    }
    return QObject::eventFilter(watched, event);
}

void HarmonyGameSurface::forwardKey(QEvent* event)
{
    auto* key = static_cast<QKeyEvent*>(event);
    const int glfwKey = QtKeyToGlfw(key->key());
    if (glfwKey < 0) {
        return;
    }
    const int action = (event->type() == QEvent::KeyPress) ? 1 : 0;  // 1=PRESS 0=RELEASE
    m_injectKey(glfwKey, glfwKey, action, 0);
    if (action == 1 && m_injectChar) {
        const QString text = key->text();
        if (text.size() == 1) {
            const uint cp = text.at(0).unicode();
            if (cp >= 32) {
                m_injectChar(cp, 0);
            }
        }
    }
}

void HarmonyGameSurface::forwardMouse(QEvent* event)
{
    auto* mouse = static_cast<QMouseEvent*>(event);
    const QPointF pos = mouse->position();

    // 光标锁定（游戏里锁视角）时，游戏期望的是「一直在增长的虚拟坐标」，
    // 直接喂屏幕绝对坐标会让视角在两次移动间来回跳；这里自己维护虚拟坐标。
    const bool locked = (m_cursorMode != nullptr) && (m_cursorMode() == 0x00034003 /* CURSOR_DISABLED */);
    if (locked) {
        m_virtualX += pos.x() - m_pointerX;
        m_virtualY += pos.y() - m_pointerY;
        m_pointerX = pos.x();
        m_pointerY = pos.y();
        if (m_injectCursorPos) {
            m_injectCursorPos(m_virtualX, m_virtualY);
        }
    } else {
        m_pointerX = pos.x();
        m_pointerY = pos.y();
        m_virtualX = pos.x();
        m_virtualY = pos.y();
        if (m_injectCursorPos) {
            m_injectCursorPos(pos.x(), pos.y());
        }
    }

    const int button = (mouse->button() == Qt::LeftButton) ? 0 : (mouse->button() == Qt::RightButton ? 1 : 2);
    if (event->type() == QEvent::MouseButtonPress && m_injectMouseButton) {
        m_injectMouseButton(button, 1, 0);
    } else if (event->type() == QEvent::MouseButtonRelease && m_injectMouseButton) {
        m_injectMouseButton(button, 0, 0);
    }
}

void HarmonyGameSurface::forwardWheel(QEvent* event)
{
    auto* wheel = static_cast<QWheelEvent*>(event);
    const double dy = wheel->angleDelta().y() / 120.0;
    const double dx = wheel->angleDelta().x() / 120.0;
    if (m_injectScroll) {
        m_injectScroll(dx, dy);
    }
}

void HarmonyGameSurface::forwardTouch(QEvent* event)
{
    auto* touch = static_cast<QTouchEvent*>(event);
    const auto points = touch->points();
    if (points.isEmpty()) {
        return;
    }
    // 手机端先按「单指 = 鼠标左键」映射，保证菜单能点；虚拟按键后续再接
    const QPointF pos = points.first().position();
    const bool locked = (m_cursorMode != nullptr) && (m_cursorMode() == 0x00034003 /* CURSOR_DISABLED */);
    if (locked) {
        // 锁视角时按拖动位移累计，这就是手机「拖动看四周」的手感
        m_virtualX += pos.x() - m_pointerX;
        m_virtualY += pos.y() - m_pointerY;
        m_pointerX = pos.x();
        m_pointerY = pos.y();
        if (m_injectCursorPos) {
            m_injectCursorPos(m_virtualX, m_virtualY);
        }
    } else {
        m_pointerX = pos.x();
        m_pointerY = pos.y();
        m_virtualX = pos.x();
        m_virtualY = pos.y();
        if (m_injectCursorPos) {
            m_injectCursorPos(pos.x(), pos.y());
        }
    }
    if (!m_injectMouseButton) {
        return;
    }
    if (event->type() == QEvent::TouchBegin && !m_leftDown) {
        m_leftDown = true;
        m_injectMouseButton(0, 1, 0);
    } else if (event->type() == QEvent::TouchEnd && m_leftDown) {
        m_leftDown = false;
        m_injectMouseButton(0, 0, 0);
    }
}

#else  // 非鸿蒙：保留同名实现，避免调用方到处写 #if

HarmonyGameSurface::HarmonyGameSurface(QObject* parent)
    : QObject(parent)
{
}

HarmonyGameSurface::~HarmonyGameSurface() = default;

bool HarmonyGameSurface::attach(const QString&, QString* error)
{
    if (error) {
        *error = QStringLiteral("只有鸿蒙构建支持游戏 surface 注入");
    }
    return false;
}

bool HarmonyGameSurface::bindWindow(QWindow*, QString* error)
{
    if (error) {
        *error = QStringLiteral("只有鸿蒙构建支持游戏 surface 注入");
    }
    return false;
}

void HarmonyGameSurface::updateSize(int, int) {}

void HarmonyGameSurface::setInputEnabled(bool enabled)
{
    m_inputEnabled = enabled;
}

void HarmonyGameSurface::injectKeyByName(const QString&, bool) {}
void HarmonyGameSurface::injectMouseButton(int, bool) {}
void HarmonyGameSurface::injectCursorDelta(double, double) {}
void HarmonyGameSurface::setDirectTouchPassthrough(bool enabled)
{
    m_directTouchPassthrough = enabled;
}

bool HarmonyGameSurface::eventFilter(QObject* watched, QEvent* event)
{
    return QObject::eventFilter(watched, event);
}

void HarmonyGameSurface::forwardKey(QEvent*) {}
void HarmonyGameSurface::forwardMouse(QEvent*) {}
void HarmonyGameSurface::forwardWheel(QEvent*) {}
void HarmonyGameSurface::forwardTouch(QEvent*) {}

#endif  // HARMONY_OS
