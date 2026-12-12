/*
 * bb_glfw.cpp —— GLFW 兼容层实现（鸿蒙 / 安卓共用同一份源码）。
 *
 * 三个后端：
 *   - Android（定义 __ANDROID__）：EGL + ANativeWindow，窗口由启动器经
 *     bb_glfw_android_set_window() 交进来（对应 Activity 上的 SurfaceView）；
 *   - OHOS（默认）：EGL + OHNativeWindow，窗口 surface 由宿主（方块盒子 Qt 侧）给定；
 *   - 主机测试（定义 BB_GLFW_HOST_TEST）：不碰 EGL，只跑窗口/输入/回调状态机。
 *
 * 目标不是「实现完整 GLFW」，而是「Minecraft 用到的部分行为正确」：
 * 窗口尺寸与帧缓冲、键鼠状态与回调、光标模式、时间、交换缓冲。
 *
 * 输入两条路：
 *   - 鸿蒙宿主直接调 bb_glfw_inject_*（立即派发回调）；
 *   - 安卓宿主跑在 Qt 线程，不能直接进游戏的渲染线程，所以用
 *     bb_glfw_android_* 把事件排进队列，由游戏线程在 glfwPollEvents 里取走派发。
 */
#include "bb_glfw.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#ifndef BB_GLFW_HOST_TEST
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <dlfcn.h>
#if defined(BB_GLFW_ANDROID_API)
// 安卓：窗口是一块 ANativeWindow（由启动器把 Activity 的 SurfaceView 交过来），
// 与鸿蒙的 OHNativeWindow 只差一层类型，EGL 那条路完全一样。
#include <android/native_window.h>
#include <android/native_window_jni.h>
#else
#include <native_window/external_window.h>
#endif
#endif

namespace {

#ifndef BB_GLFW_HOST_TEST
#if defined(BB_GLFW_ANDROID_API)
typedef ANativeWindow BBNativeWindow;
#else
typedef OHNativeWindow BBNativeWindow;
#endif

/** 释放一块原生窗口（两个平台的 API 名字不同，这里统一掉） */
void ReleaseNativeWindow(BBNativeWindow* window)
{
    if (window == nullptr) {
        return;
    }
#if defined(BB_GLFW_ANDROID_API)
    ANativeWindow_release(window);
#else
    OH_NativeWindow_DestroyNativeWindow(window);
#endif
}
#endif  // BB_GLFW_HOST_TEST

// ── 窗口与状态 ───────────────────────────────────────────────
struct WindowState {
    int width = 1280;
    int height = 720;
    int fbWidth = 1280;
    int fbHeight = 720;
    int xpos = 0;
    int ypos = 0;
    std::string title;
    bool shouldClose = false;
    bool focused = true;
    bool visible = true;
    bool iconified = false;
    bool maximized = false;
    bool resizable = true;
    int cursorMode = BBGLFW_CURSOR_NORMAL;
    int stickyKeys = 0;
    int stickyMouse = 0;
    int rawMouse = 0;
    int swapInterval = 1;
    double cursorX = 0.0;
    double cursorY = 0.0;
    void* userPointer = nullptr;

    GLFWwindowposfun posCb = nullptr;
    GLFWwindowsizefun sizeCb = nullptr;
    GLFWwindowclosefun closeCb = nullptr;
    GLFWwindowrefreshfun refreshCb = nullptr;
    GLFWwindowfocusfun focusCb = nullptr;
    GLFWwindowiconifyfun iconifyCb = nullptr;
    GLFWwindowmaximizefun maximizeCb = nullptr;
    GLFWframebuffersizefun fbSizeCb = nullptr;
    GLFWwindowcontentscalefun contentScaleCb = nullptr;
    GLFWkeyfun keyCb = nullptr;
    GLFWcharfun charCb = nullptr;
    GLFWcharmodsfun charModsCb = nullptr;
    GLFWmousebuttonfun mouseButtonCb = nullptr;
    GLFWcursorposfun cursorPosCb = nullptr;
    GLFWcursorenterfun cursorEnterCb = nullptr;
    GLFWscrollfun scrollCb = nullptr;
    GLFWdropfun dropCb = nullptr;

#ifndef BB_GLFW_HOST_TEST
    BBNativeWindow* nativeWindow = nullptr;
    EGLSurface eglSurface = EGL_NO_SURFACE;
    EGLContext eglContext = EGL_NO_CONTEXT;
#endif
};

struct HintState {
    int clientApi = BBGLFW_CLIENT_API_OPENGL;
    int contextMajor = 3;
    int contextMinor = 2;
    int coreProfile = 1;
    int forwardCompat = 1;
    int samples = 0;
    int depthBits = 24;
    int stencilBits = 8;
    int visible = 1;
    int resizable = 1;
    int decorated = 1;
    int doubleBuffer = 1;
};
GLFWwindow* g_window = nullptr;
HintState g_hints;
WindowState* g_state = nullptr;

bool g_initialized = false;
int g_errorCode = 0;
std::string g_errorMessage;
GLFWerrorfun g_errorCb = nullptr;

bool g_keys[1024] = {false};
int g_mouseButtons[32] = {0};
std::chrono::steady_clock::time_point g_timeBase;

uint64_t g_surfaceId = 0;
int g_sizeHintWidth = 0;
int g_sizeHintHeight = 0;

std::mutex g_mutex;

#if defined(BB_GLFW_ANDROID_API)
// 启动器交进来的画布（引用由本层持有，换画布时释放上一块）
BBNativeWindow* g_androidWindow = nullptr;
// 安卓宿主跑在 Qt 线程：输入先排队，游戏线程在 glfwPollEvents 里取走派发
std::mutex g_inputMutex;
struct PendingInput {
    enum class Kind {
        Key,
        Char,
        MouseButton,
        CursorPos,
        Scroll,
        Framebuffer,
        Focus,
        ShouldClose
    };
    Kind kind = Kind::Key;
    int i0 = 0;
    int i1 = 0;
    int i2 = 0;
    double d0 = 0.0;
    double d1 = 0.0;
};
std::vector<PendingInput> g_inputQueue;
// 视角拖动按增量给：这里累加成虚拟光标位置，游戏照它算差值
double g_virtualCursorX = 0.0;
double g_virtualCursorY = 0.0;

void EnqueueInput(const PendingInput& event)
{
    std::lock_guard<std::mutex> lock(g_inputMutex);
    // 队列封顶：手指狂点时宁可丢最早的，也不让内存一直涨
    if (g_inputQueue.size() >= 1024) {
        g_inputQueue.erase(g_inputQueue.begin());
    }
    g_inputQueue.push_back(event);
}
#endif

void SetError(int code, const char* message)
{
    g_errorCode = code;
    g_errorMessage = message ? message : "";
    if (g_errorCb) {
        g_errorCb(code, g_errorMessage.c_str());
    }
}

double NowSeconds()
{
    const auto now = std::chrono::steady_clock::now();
    return std::chrono::duration<double>(now - g_timeBase).count();
}

}  // namespace

// ── 宿主注入接口 ─────────────────────────────────────────────
void bb_glfw_set_surface_id(uint64_t surfaceId)
{
    g_surfaceId = surfaceId;
}

void bb_glfw_set_window_size_hint(int width, int height)
{
    g_sizeHintWidth = width;
    g_sizeHintHeight = height;
}

#if defined(BB_GLFW_ANDROID_API)
// ── 安卓宿主接口 ─────────────────────────────────────────────
// 启动器在起 JVM 之前把 Activity 上那块 SurfaceView 的 ANativeWindow 交进来，
// glfwCreateWindow 时直接用它做 EGL 窗口表面。
void bb_glfw_android_set_window(ANativeWindow* window)
{
    ANativeWindow* previous = nullptr;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        previous = g_androidWindow;
        g_androidWindow = window;
        if (window != nullptr) {
            ANativeWindow_acquire(window);
        }
    }
    if (previous != nullptr) {
        ANativeWindow_release(previous);
    }
    if (window != nullptr) {
        bb_glfw_set_window_size_hint(ANativeWindow_getWidth(window), ANativeWindow_getHeight(window));
    }
}

/** 屏幕尺寸变了（旋转 / 分屏）：交给游戏线程按帧缓冲变化处理 */
void bb_glfw_android_resize(int width, int height)
{
    bb_glfw_set_window_size_hint(width, height);
    PendingInput event;
    event.kind = PendingInput::Kind::Framebuffer;
    event.i0 = width;
    event.i1 = height;
    EnqueueInput(event);
}

/** 按下 / 抬起一个键（参数是 GLFW 键值，可用 bb_glfw_android_keycode 从名字转） */
void bb_glfw_android_inject_key(int key, int action)
{
    PendingInput event;
    event.kind = PendingInput::Kind::Key;
    event.i0 = key;
    event.i1 = action;
    EnqueueInput(event);
}

/** 鼠标按键（MC：0 左键攻击 / 1 右键使用） */
void bb_glfw_android_inject_mouse_button(int button, int action)
{
    PendingInput event;
    event.kind = PendingInput::Kind::MouseButton;
    event.i0 = button;
    event.i1 = action;
    EnqueueInput(event);
}

/** 视角拖动：按像素增量累加成虚拟光标位置 */
void bb_glfw_android_inject_cursor_delta(double dx, double dy)
{
    PendingInput event;
    event.kind = PendingInput::Kind::CursorPos;
    event.d0 = dx;
    event.d1 = dy;
    EnqueueInput(event);
}

/** 触屏拖拽产生的滚轮（背包翻页等） */
void bb_glfw_android_inject_scroll(double dx, double dy)
{
    PendingInput event;
    event.kind = PendingInput::Kind::Scroll;
    event.d0 = dx;
    event.d1 = dy;
    EnqueueInput(event);
}

/** 文字输入（聊天框）：码点直接进 char 回调 */
void bb_glfw_android_inject_char(unsigned int codepoint, int mods)
{
    PendingInput event;
    event.kind = PendingInput::Kind::Char;
    event.i0 = static_cast<int>(codepoint);
    event.i1 = mods;
    EnqueueInput(event);
}

/**
 * @brief 名字 → GLFW 键值
 *
 * 触屏键位里存的是 "W" / "Space" / "Shift" 这种可读名字，
 * 这里转成 GLFW 的键值（与 GLFW 3.3 常量一致），找不到返回 -1。
 */
int bb_glfw_android_keycode(const char* name)
{
    if (name == nullptr) {
        return -1;
    }
    std::string key(name);
    if (key.size() == 1) {
        const char c = key[0];
        if (c >= 'A' && c <= 'Z') {
            return static_cast<int>(c);          // GLFW_KEY_A = 65
        }
        if (c >= 'a' && c <= 'z') {
            return static_cast<int>(c - 'a' + 'A');
        }
        if (c >= '0' && c <= '9') {
            return static_cast<int>(c);          // GLFW_KEY_0 = 48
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
        if (key == entry.name) {
            return entry.code;
        }
    }
    return -1;
}
#endif  // BB_GLFW_ANDROID_API

int bb_glfw_is_initialized(void)
{
    return g_initialized ? 1 : 0;
}

GLFWwindow* bb_glfw_current_window(void)
{
    return g_window;
}

int bb_glfw_cursor_mode(void)
{
    return g_state ? g_state->cursorMode : BBGLFW_CURSOR_NORMAL;
}

void bb_glfw_inject_key(int key, int scancode, int action, int mods)
{
    if (!g_state) {
        return;
    }
    if (key >= 0 && key < 1024) {
        if (action == BBGLFW_RELEASE) {
            g_keys[key] = false;
        } else {
            g_keys[key] = true;
        }
    }
    (void)scancode;
    if (g_state->keyCb) {
        g_state->keyCb(g_window, key, scancode, action, mods);
    }
}

void bb_glfw_inject_char(unsigned int codepoint, int mods)
{
    if (!g_state) {
        return;
    }
    if (g_state->charModsCb) {
        g_state->charModsCb(g_window, codepoint, mods);
    }
    if (g_state->charCb) {
        g_state->charCb(g_window, codepoint);
    }
}

void bb_glfw_inject_mouse_button(int button, int action, int mods)
{
    if (!g_state) {
        return;
    }
    if (button >= 0 && button < 32) {
        g_mouseButtons[button] = (action == BBGLFW_RELEASE) ? 0 : 1;
    }
    if (g_state->mouseButtonCb) {
        g_state->mouseButtonCb(g_window, button, action, mods);
    }
}

void bb_glfw_inject_cursor_pos(double x, double y)
{
    if (!g_state) {
        return;
    }
    g_state->cursorX = x;
    g_state->cursorY = y;
    if (g_state->cursorPosCb) {
        g_state->cursorPosCb(g_window, x, y);
    }
}

void bb_glfw_inject_scroll(double dx, double dy)
{
    if (!g_state) {
        return;
    }
    if (g_state->scrollCb) {
        g_state->scrollCb(g_window, dx, dy);
    }
}

void bb_glfw_inject_framebuffer_size(int width, int height)
{
    if (!g_state || width <= 0 || height <= 0) {
        return;
    }
    g_state->width = width;
    g_state->height = height;
    g_state->fbWidth = width;
    g_state->fbHeight = height;
    if (g_state->sizeCb) {
        g_state->sizeCb(g_window, width, height);
    }
    if (g_state->fbSizeCb) {
        g_state->fbSizeCb(g_window, width, height);
    }
}

void bb_glfw_inject_focus(int focused)
{
    if (!g_state) {
        return;
    }
    g_state->focused = focused != 0;
    if (g_state->focusCb) {
        g_state->focusCb(g_window, g_state->focused ? 1 : 0);
    }
}

void bb_glfw_inject_should_close(void)
{
    if (!g_state) {
        return;
    }
    g_state->shouldClose = true;
    if (g_state->closeCb) {
        g_state->closeCb(g_window);
    }
}

#if defined(BB_GLFW_ANDROID_API)
/**
 * @brief 把排队中的输入派发成 GLFW 回调（只在游戏线程的 glfwPollEvents 里调用）
 *
 * 跨线程直接回调 MC 的输入处理会踩渲染线程，所以 Qt 侧只入队，
 * 真正的状态更新与回调都留在这里。
 */
void DispatchPendingInput()
{
    std::vector<PendingInput> pending;
    {
        std::lock_guard<std::mutex> lock(g_inputMutex);
        if (g_inputQueue.empty()) {
            return;
        }
        pending.swap(g_inputQueue);
    }
    for (const PendingInput& event : pending) {
        switch (event.kind) {
        case PendingInput::Kind::Key:
            bb_glfw_inject_key(event.i0, 0, event.i1, 0);
            break;
        case PendingInput::Kind::Char:
            bb_glfw_inject_char(static_cast<unsigned int>(event.i0), event.i1);
            break;
        case PendingInput::Kind::MouseButton:
            bb_glfw_inject_mouse_button(event.i0, event.i1, 0);
            break;
        case PendingInput::Kind::CursorPos:
            g_virtualCursorX += event.d0;
            g_virtualCursorY += event.d1;
            bb_glfw_inject_cursor_pos(g_virtualCursorX, g_virtualCursorY);
            break;
        case PendingInput::Kind::Scroll:
            bb_glfw_inject_scroll(event.d0, event.d1);
            break;
        case PendingInput::Kind::Framebuffer:
            bb_glfw_inject_framebuffer_size(event.i0, event.i1);
            break;
        case PendingInput::Kind::Focus:
            bb_glfw_inject_focus(event.i0);
            break;
        case PendingInput::Kind::ShouldClose:
            bb_glfw_inject_should_close();
            break;
        }
    }
}
#endif  // BB_GLFW_ANDROID_API

// ── 初始化 / 收尾 ────────────────────────────────────────────
int glfwInit(void)
{
    if (g_initialized) {
        return BBGLFW_TRUE;
    }
    g_timeBase = std::chrono::steady_clock::now();
    glfwDefaultWindowHints();

#ifndef BB_GLFW_HOST_TEST
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) {
        SetError(0x00010001 /* GLFW_PLATFORM_ERROR */, "eglGetDisplay 失败");
        return BBGLFW_FALSE;
    }
    EGLint major = 0;
    EGLint minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        SetError(0x00010001, "eglInitialize 失败");
        return BBGLFW_FALSE;
    }
#endif

    g_initialized = true;
    return BBGLFW_TRUE;
}

void glfwTerminate(void)
{
#ifndef BB_GLFW_HOST_TEST
    if (g_state) {
        if (g_state->nativeWindow) {
            ReleaseNativeWindow(g_state->nativeWindow);
            g_state->nativeWindow = nullptr;
        }
        delete g_state;
        g_state = nullptr;
        g_window = nullptr;
    }
#else
    delete g_state;
    g_state = nullptr;
    g_window = nullptr;
#endif
    g_initialized = false;
}

void glfwGetVersion(int* major, int* minor, int* rev)
{
    if (major) {
        *major = 3;
    }
    if (minor) {
        *minor = 3;
    }
    if (rev) {
        *rev = 8;
    }
}

const char* glfwGetVersionString(void)
{
#if defined(BB_GLFW_ANDROID_API)
    return "3.3.8 BlockBox-Android";
#else
    return "3.3.8 BlockBox-OHOS";
#endif
}

int glfwGetError(const char** description)
{
    if (description) {
        *description = g_errorMessage.empty() ? nullptr : g_errorMessage.c_str();
    }
    return g_errorCode;
}

GLFWerrorfun glfwSetErrorCallback(GLFWerrorfun callback)
{
    GLFWerrorfun previous = g_errorCb;
    g_errorCb = callback;
    return previous;
}

void glfwDefaultWindowHints(void)
{
    g_hints = HintState();
}

void glfwWindowHint(int hint, int value)
{
    switch (hint) {
    case BBGLFW_CLIENT_API:
        g_hints.clientApi = value;
        break;
    case BBGLFW_CONTEXT_VERSION_MAJOR:
        g_hints.contextMajor = value;
        break;
    case BBGLFW_CONTEXT_VERSION_MINOR:
        g_hints.contextMinor = value;
        break;
    case BBGLFW_OPENGL_PROFILE:
        g_hints.coreProfile = (value == BBGLFW_OPENGL_CORE_PROFILE) ? 1 : 0;
        break;
    case BBGLFW_OPENGL_FORWARD_COMPAT:
        g_hints.forwardCompat = value;
        break;
    case BBGLFW_SAMPLES:
        g_hints.samples = value;
        break;
    case BBGLFW_DEPTH_BITS:
        g_hints.depthBits = value;
        break;
    case BBGLFW_STENCIL_BITS:
        g_hints.stencilBits = value;
        break;
    case BBGLFW_VISIBLE:
        g_hints.visible = value;
        break;
    case BBGLFW_RESIZABLE:
        g_hints.resizable = value;
        break;
    case BBGLFW_DECORATED:
        g_hints.decorated = value;
        break;
    case BBGLFW_DOUBLEBUFFER:
        g_hints.doubleBuffer = value;
        break;
    default:
        break;
    }
}

// ── 窗口 ─────────────────────────────────────────────────────
GLFWwindow* glfwCreateWindow(int width, int height, const char* title, GLFWmonitor* monitor, GLFWwindow* share)
{
    (void)monitor;
    (void)share;

    if (!g_initialized) {
        SetError(0x00010001, "先调用 glfwInit");
        return nullptr;
    }
    if (g_state) {
        SetError(0x00010009 /* GLFW_ALREADY_INITIALIZED */, "当前实现只支持一个窗口");
        return nullptr;
    }

    auto* state = new WindowState();
    state->width = width > 0 ? width : 1280;
    state->height = height > 0 ? height : 720;
    if (g_sizeHintWidth > 0 && g_sizeHintHeight > 0) {
        state->width = g_sizeHintWidth;
        state->height = g_sizeHintHeight;
    }
    state->fbWidth = state->width;
    state->fbHeight = state->height;
    state->title = title ? title : "";
    state->resizable = g_hints.resizable != 0;
    state->visible = g_hints.visible != 0;
    state->cursorMode = BBGLFW_CURSOR_NORMAL;

#ifndef BB_GLFW_HOST_TEST
#if defined(BB_GLFW_ANDROID_API)
    // 安卓：画布由启动器交进来（SurfaceView 的 ANativeWindow）。
    // 没交也能建「逻辑窗口」，但交换缓冲会失败——先允许，让游戏把窗口对象建出来，
    // 真正出画面的问题在 swap 阶段报错更直观。
    if (g_androidWindow != nullptr) {
        state->nativeWindow = g_androidWindow;
        ANativeWindow_acquire(state->nativeWindow);
        const int windowWidth = ANativeWindow_getWidth(state->nativeWindow);
        const int windowHeight = ANativeWindow_getHeight(state->nativeWindow);
        if (windowWidth > 0 && windowHeight > 0) {
            state->width = windowWidth;
            state->height = windowHeight;
            state->fbWidth = windowWidth;
            state->fbHeight = windowHeight;
        }
    }
#else
    if (g_surfaceId == 0) {
        // 没有 surface 时也能建「逻辑窗口」，但交换缓冲会失败——先允许，
        // 让游戏能把窗口对象建出来，真正画面问题在 swap 阶段报错更直观。
        state->nativeWindow = nullptr;
    } else {
        OHNativeWindow* window = nullptr;
        const int32_t rc = OH_NativeWindow_CreateNativeWindowFromSurfaceId(g_surfaceId, &window);
        if (rc != 0 || window == nullptr) {
            SetError(0x00010001, "CreateNativeWindowFromSurfaceId 失败");
            delete state;
            return nullptr;
        }
        state->nativeWindow = window;
    }
#endif

    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    const EGLint cfgAttribs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, g_hints.clientApi == BBGLFW_CLIENT_API_OPENGL ? EGL_OPENGL_ES3_BIT : EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, g_hints.depthBits > 0 ? g_hints.depthBits : 24,
        EGL_STENCIL_SIZE, g_hints.stencilBits > 0 ? g_hints.stencilBits : 8,
        EGL_NONE,
    };
    EGLConfig config = nullptr;
    EGLint numConfigs = 0;
    if (!eglChooseConfig(display, cfgAttribs, &config, 1, &numConfigs) || numConfigs < 1) {
        SetError(0x00010001, "eglChooseConfig 失败");
        delete state;
        return nullptr;
    }

    eglBindAPI(EGL_OPENGL_ES_API);
    if (state->nativeWindow) {
        state->eglSurface = eglCreateWindowSurface(display, config,
                                                   reinterpret_cast<EGLNativeWindowType>(state->nativeWindow), nullptr);
        if (state->eglSurface == EGL_NO_SURFACE) {
            SetError(0x00010001, "eglCreateWindowSurface 失败");
            ReleaseNativeWindow(state->nativeWindow);
            delete state;
            return nullptr;
        }
    }

    const EGLint ctxAttribs[] = {
        EGL_CONTEXT_MAJOR_VERSION, g_hints.contextMajor,
        EGL_CONTEXT_MINOR_VERSION, g_hints.contextMinor,
        EGL_NONE,
    };
    state->eglContext = eglCreateContext(display, config, EGL_NO_CONTEXT, ctxAttribs);
    if (state->eglContext == EGL_NO_CONTEXT) {
        const EGLint ctxAttribs2[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
        state->eglContext = eglCreateContext(display, config, EGL_NO_CONTEXT, ctxAttribs2);
    }
    if (state->eglContext == EGL_NO_CONTEXT) {
        SetError(0x00010001, "eglCreateContext 失败");
        if (state->eglSurface != EGL_NO_SURFACE) {
            eglDestroySurface(display, state->eglSurface);
        }
        if (state->nativeWindow) {
            ReleaseNativeWindow(state->nativeWindow);
        }
        delete state;
        return nullptr;
    }
    eglMakeCurrent(display, state->eglSurface, state->eglSurface, state->eglContext);
    // 若进程里装了 gl4es（NO_INIT_CONSTRUCTOR 构建），在上下文就绪后替它调一次初始化，
    // 否则游戏第一次调用 GL 就会在 gl4es 内部空指针崩溃。
    if (auto gl4esInit = reinterpret_cast<void (*)()>(::dlsym(RTLD_DEFAULT, "initialize_gl4es"))) {
        static bool gl4esInitialized = false;
        if (!gl4esInitialized) {
            gl4esInitialized = true;
            gl4esInit();
        }
    }
#endif

    g_state = state;
    g_window = reinterpret_cast<GLFWwindow*>(state);
    std::memset(g_keys, 0, sizeof(g_keys));
    std::memset(g_mouseButtons, 0, sizeof(g_mouseButtons));
    return g_window;
}

void glfwDestroyWindow(GLFWwindow* window)
{
    if (!window || !g_state) {
        return;
    }
#ifndef BB_GLFW_HOST_TEST
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (g_state->eglContext != EGL_NO_CONTEXT) {
        eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroyContext(display, g_state->eglContext);
    }
    if (g_state->eglSurface != EGL_NO_SURFACE) {
        eglDestroySurface(display, g_state->eglSurface);
    }
    if (g_state->nativeWindow) {
        ReleaseNativeWindow(g_state->nativeWindow);
    }
#endif
    delete g_state;
    g_state = nullptr;
    g_window = nullptr;
}

void glfwSetWindowShouldClose(GLFWwindow* window, int value)
{
    if (g_state) {
        g_state->shouldClose = value != 0;
    }
    (void)window;
}

int glfwWindowShouldClose(GLFWwindow* window)
{
    (void)window;
    return (g_state && g_state->shouldClose) ? 1 : 0;
}

void glfwSetWindowTitle(GLFWwindow* window, const char* title)
{
    (void)window;
    if (g_state && title) {
        g_state->title = title;
    }
}

void glfwSetWindowIcon(GLFWwindow* window, int count, const GLFWimage* images)
{
    (void)window;
    (void)count;
    (void)images;
}

void glfwGetWindowPos(GLFWwindow* window, int* xpos, int* ypos)
{
    (void)window;
    if (xpos) {
        *xpos = g_state ? g_state->xpos : 0;
    }
    if (ypos) {
        *ypos = g_state ? g_state->ypos : 0;
    }
}

void glfwSetWindowPos(GLFWwindow* window, int xpos, int ypos)
{
    (void)window;
    if (g_state) {
        g_state->xpos = xpos;
        g_state->ypos = ypos;
        if (g_state->posCb) {
            g_state->posCb(g_window, xpos, ypos);
        }
    }
}

void glfwGetWindowSize(GLFWwindow* window, int* width, int* height)
{
    (void)window;
    if (width) {
        *width = g_state ? g_state->width : 0;
    }
    if (height) {
        *height = g_state ? g_state->height : 0;
    }
}

void glfwSetWindowSize(GLFWwindow* window, int width, int height)
{
    (void)window;
    bb_glfw_inject_framebuffer_size(width, height);
}

void glfwSetWindowSizeLimits(GLFWwindow* window, int minwidth, int minheight, int maxwidth, int maxheight)
{
    (void)window;
    (void)minwidth;
    (void)minheight;
    (void)maxwidth;
    (void)maxheight;
}

void glfwSetWindowAspectRatio(GLFWwindow* window, int numer, int denom)
{
    (void)window;
    (void)numer;
    (void)denom;
}

void glfwGetFramebufferSize(GLFWwindow* window, int* width, int* height)
{
    (void)window;
#if defined(BB_GLFW_ANDROID_API)
    // 画布可能在游戏运行中变过大小（旋转 / 分屏）：直接问 ANativeWindow，
    // 免得游戏一直按开局那次的尺寸画，画面被拉伸
    if (g_state && g_state->nativeWindow != nullptr) {
        const int liveWidth = ANativeWindow_getWidth(g_state->nativeWindow);
        const int liveHeight = ANativeWindow_getHeight(g_state->nativeWindow);
        if (liveWidth > 0 && liveHeight > 0) {
            g_state->width = liveWidth;
            g_state->height = liveHeight;
            g_state->fbWidth = liveWidth;
            g_state->fbHeight = liveHeight;
        }
    }
#endif
    if (width) {
        *width = g_state ? g_state->fbWidth : 0;
    }
    if (height) {
        *height = g_state ? g_state->fbHeight : 0;
    }
}

void glfwGetWindowFrameSize(GLFWwindow* window, int* left, int* top, int* right, int* bottom)
{
    (void)window;
    if (left) {
        *left = 0;
    }
    if (top) {
        *top = 0;
    }
    if (right) {
        *right = 0;
    }
    if (bottom) {
        *bottom = 0;
    }
}

void glfwGetWindowContentScale(GLFWwindow* window, float* xscale, float* yscale)
{
    (void)window;
    if (xscale) {
        *xscale = 1.0f;
    }
    if (yscale) {
        *yscale = 1.0f;
    }
}

void glfwIconifyWindow(GLFWwindow* window)
{
    (void)window;
    if (g_state) {
        g_state->iconified = true;
        if (g_state->iconifyCb) {
            g_state->iconifyCb(g_window, 1);
        }
    }
}

void glfwRestoreWindow(GLFWwindow* window)
{
    (void)window;
    if (g_state) {
        g_state->iconified = false;
        if (g_state->iconifyCb) {
            g_state->iconifyCb(g_window, 0);
        }
    }
}

void glfwMaximizeWindow(GLFWwindow* window)
{
    (void)window;
    if (g_state) {
        g_state->maximized = true;
        if (g_state->maximizeCb) {
            g_state->maximizeCb(g_window, 1);
        }
    }
}

void glfwShowWindow(GLFWwindow* window)
{
    (void)window;
    if (g_state) {
        g_state->visible = true;
    }
}

void glfwHideWindow(GLFWwindow* window)
{
    (void)window;
    if (g_state) {
        g_state->visible = false;
    }
}

void glfwFocusWindow(GLFWwindow* window)
{
    (void)window;
    bb_glfw_inject_focus(1);
}

void glfwRequestWindowAttention(GLFWwindow* window)
{
    (void)window;
}

GLFWmonitor* glfwGetWindowMonitor(GLFWwindow* window)
{
    (void)window;
    return nullptr;
}

void glfwSetWindowMonitor(GLFWwindow* window, GLFWmonitor* monitor, int xpos, int ypos, int width, int height,
                          int refreshRate)
{
    (void)monitor;
    (void)xpos;
    (void)ypos;
    (void)refreshRate;
    if (width > 0 && height > 0) {
        glfwSetWindowSize(window, width, height);
    }
}

int glfwGetWindowAttrib(GLFWwindow* window, int attrib)
{
    (void)window;
    if (!g_state) {
        return 0;
    }
    switch (attrib) {
    case BBGLFW_FOCUSED:
        return g_state->focused ? 1 : 0;
    case BBGLFW_VISIBLE:
        return g_state->visible ? 1 : 0;
    case BBGLFW_RESIZABLE:
        return g_state->resizable ? 1 : 0;
    case BBGLFW_ICONIFIED:
        return g_state->iconified ? 1 : 0;
    case BBGLFW_MAXIMIZED:
        return g_state->maximized ? 1 : 0;
    case BBGLFW_DECORATED:
        return 0;  // 鸿蒙侧无系统装饰
    case BBGLFW_CLIENT_API:
        return BBGLFW_CLIENT_API_OPENGL_ES;
    default:
        return 0;
    }
}

void glfwSetWindowAttrib(GLFWwindow* window, int attrib, int value)
{
    (void)window;
    if (!g_state) {
        return;
    }
    if (attrib == BBGLFW_RESIZABLE) {
        g_state->resizable = value != 0;
    } else if (attrib == BBGLFW_VISIBLE) {
        g_state->visible = value != 0;
    }
}

void glfwSetWindowUserPointer(GLFWwindow* window, void* pointer)
{
    (void)window;
    if (g_state) {
        g_state->userPointer = pointer;
    }
}

void* glfwGetWindowUserPointer(GLFWwindow* window)
{
    (void)window;
    return g_state ? g_state->userPointer : nullptr;
}

// ── 回调注册 ─────────────────────────────────────────────────
#define BB_DEFINE_CB_SETTER(NAME, FIELD, TYPE)      \
    TYPE glfwSet##NAME(GLFWwindow* window, TYPE cb) \
    {                                               \
        (void)window;                               \
        if (!g_state) {                             \
            return nullptr;                         \
        }                                           \
        TYPE previous = g_state->FIELD;             \
        g_state->FIELD = cb;                        \
        return previous;                            \
    }

BB_DEFINE_CB_SETTER(WindowPosCallback, posCb, GLFWwindowposfun)
BB_DEFINE_CB_SETTER(WindowSizeCallback, sizeCb, GLFWwindowsizefun)
BB_DEFINE_CB_SETTER(WindowCloseCallback, closeCb, GLFWwindowclosefun)
BB_DEFINE_CB_SETTER(WindowRefreshCallback, refreshCb, GLFWwindowrefreshfun)
BB_DEFINE_CB_SETTER(WindowFocusCallback, focusCb, GLFWwindowfocusfun)
BB_DEFINE_CB_SETTER(WindowIconifyCallback, iconifyCb, GLFWwindowiconifyfun)
BB_DEFINE_CB_SETTER(WindowMaximizeCallback, maximizeCb, GLFWwindowmaximizefun)
BB_DEFINE_CB_SETTER(FramebufferSizeCallback, fbSizeCb, GLFWframebuffersizefun)
BB_DEFINE_CB_SETTER(WindowContentScaleCallback, contentScaleCb, GLFWwindowcontentscalefun)
BB_DEFINE_CB_SETTER(KeyCallback, keyCb, GLFWkeyfun)
BB_DEFINE_CB_SETTER(CharCallback, charCb, GLFWcharfun)
BB_DEFINE_CB_SETTER(CharModsCallback, charModsCb, GLFWcharmodsfun)
BB_DEFINE_CB_SETTER(MouseButtonCallback, mouseButtonCb, GLFWmousebuttonfun)
BB_DEFINE_CB_SETTER(CursorPosCallback, cursorPosCb, GLFWcursorposfun)
BB_DEFINE_CB_SETTER(CursorEnterCallback, cursorEnterCb, GLFWcursorenterfun)
BB_DEFINE_CB_SETTER(ScrollCallback, scrollCb, GLFWscrollfun)
BB_DEFINE_CB_SETTER(DropCallback, dropCb, GLFWdropfun)

#undef BB_DEFINE_CB_SETTER

// ── 事件轮询（事件由宿主注入，这里只留节流）──────────────────
void glfwPollEvents(void)
{
#if defined(BB_GLFW_ANDROID_API)
    // 安卓：宿主（Qt 线程）只负责入队，真正的回调在这里、在游戏线程上派发
    DispatchPendingInput();
#endif
}
void glfwWaitEvents(void)
{
#if defined(BB_GLFW_ANDROID_API)
    DispatchPendingInput();
#endif
}
void glfwWaitEventsTimeout(double timeout)
{
    (void)timeout;
#if defined(BB_GLFW_ANDROID_API)
    DispatchPendingInput();
#endif
}
void glfwPostEmptyEvent(void) {}

// ── 输入 ─────────────────────────────────────────────────────
int glfwGetInputMode(GLFWwindow* window, int mode)
{
    (void)window;
    if (!g_state) {
        return 0;
    }
    switch (mode) {
    case BBGLFW_CURSOR:
        return g_state->cursorMode;
    case BBGLFW_STICKY_KEYS:
        return g_state->stickyKeys;
    case BBGLFW_STICKY_MOUSE_BUTTONS:
        return g_state->stickyMouse;
    case BBGLFW_RAW_MOUSE_MOTION:
        return g_state->rawMouse;
    default:
        return 0;
    }
}

void glfwSetInputMode(GLFWwindow* window, int mode, int value)
{
    (void)window;
    if (!g_state) {
        return;
    }
    switch (mode) {
    case BBGLFW_CURSOR:
        g_state->cursorMode = value;
        break;
    case BBGLFW_STICKY_KEYS:
        g_state->stickyKeys = value;
        break;
    case BBGLFW_STICKY_MOUSE_BUTTONS:
        g_state->stickyMouse = value;
        break;
    case BBGLFW_RAW_MOUSE_MOTION:
        g_state->rawMouse = value;
        break;
    default:
        break;
    }
}

int glfwRawMouseMotionSupported(void)
{
    return BBGLFW_TRUE;
}

const char* glfwGetKeyName(int key, int scancode)
{
    (void)key;
    (void)scancode;
    return nullptr;
}

int glfwGetKeyScancode(int key)
{
    return key;
}

int glfwGetKey(GLFWwindow* window, int key)
{
    (void)window;
    if (key < 0 || key >= 1024) {
        return BBGLFW_RELEASE;
    }
    return g_keys[key] ? BBGLFW_PRESS : BBGLFW_RELEASE;
}

int glfwGetMouseButton(GLFWwindow* window, int button)
{
    (void)window;
    if (button < 0 || button >= 32) {
        return BBGLFW_RELEASE;
    }
    return g_mouseButtons[button] ? BBGLFW_PRESS : BBGLFW_RELEASE;
}

void glfwGetCursorPos(GLFWwindow* window, double* xpos, double* ypos)
{
    (void)window;
    if (xpos) {
        *xpos = g_state ? g_state->cursorX : 0.0;
    }
    if (ypos) {
        *ypos = g_state ? g_state->cursorY : 0.0;
    }
}

void glfwSetCursorPos(GLFWwindow* window, double xpos, double ypos)
{
    (void)window;
    if (g_state) {
        g_state->cursorX = xpos;
        g_state->cursorY = ypos;
    }
}

GLFWcursor* glfwCreateCursor(const GLFWimage* image, int xhot, int yhot)
{
    (void)image;
    (void)xhot;
    (void)yhot;
    return nullptr;
}

GLFWcursor* glfwCreateStandardCursor(int shape)
{
    (void)shape;
    return nullptr;
}

void glfwDestroyCursor(GLFWcursor* cursor)
{
    (void)cursor;
}

void glfwSetCursor(GLFWwindow* window, GLFWcursor* cursor)
{
    (void)window;
    (void)cursor;
}

// ── 剪贴板 ───────────────────────────────────────────────────
static std::string g_clipboard;

void glfwSetClipboardString(GLFWwindow* window, const char* string)
{
    (void)window;
    g_clipboard = string ? string : "";
}

const char* glfwGetClipboardString(GLFWwindow* window)
{
    (void)window;
    return g_clipboard.c_str();
}

// ── 时间 ─────────────────────────────────────────────────────
double glfwGetTime(void)
{
    return NowSeconds();
}

void glfwSetTime(double time)
{
    g_timeBase = std::chrono::steady_clock::now()
                 - std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(time));
}

uint64_t glfwGetTimerValue(void)
{
    return static_cast<uint64_t>(
        std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now().time_since_epoch())
            .count());
}

uint64_t glfwGetTimerFrequency(void)
{
    return 1000000ull;
}

// ── 上下文 / 交换 ────────────────────────────────────────────
void glfwMakeContextCurrent(GLFWwindow* window)
{
    g_window = window;
#ifndef BB_GLFW_HOST_TEST
    if (g_state && g_state->eglSurface != EGL_NO_SURFACE) {
        EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        eglMakeCurrent(display, g_state->eglSurface, g_state->eglSurface, g_state->eglContext);
    }
#endif
}

GLFWwindow* glfwGetCurrentContext(void)
{
    return g_window;
}

void glfwSwapBuffers(GLFWwindow* window)
{
    (void)window;
#ifndef BB_GLFW_HOST_TEST
    if (g_state && g_state->eglSurface != EGL_NO_SURFACE) {
        EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        eglSwapBuffers(display, g_state->eglSurface);
    }
#endif
}

void glfwSwapInterval(int interval)
{
    if (g_state) {
        g_state->swapInterval = interval;
    }
}

int glfwExtensionSupported(const char* extension)
{
    (void)extension;
    return BBGLFW_FALSE;
}

void* glfwGetProcAddress(const char* procname)
{
    (void)procname;
#ifndef BB_GLFW_HOST_TEST
    return reinterpret_cast<void*>(eglGetProcAddress(procname));
#else
    return nullptr;
#endif
}

// ── 显示器（单一虚拟显示器）─────────────────────────────────
static GLFWmonitor* g_monitor = reinterpret_cast<GLFWmonitor*>(0x1);
static GLFWvidmode g_videoMode = {1280, 720, 8, 8, 8, 60};

GLFWmonitor* glfwGetPrimaryMonitor(void)
{
    return g_monitor;
}

GLFWmonitor** glfwGetMonitors(int* count)
{
    static GLFWmonitor* monitors[1] = {g_monitor};
    if (count) {
        *count = 1;
    }
    return monitors;
}

void glfwGetMonitorPos(GLFWmonitor* monitor, int* xpos, int* ypos)
{
    (void)monitor;
    if (xpos) {
        *xpos = 0;
    }
    if (ypos) {
        *ypos = 0;
    }
}

void glfwGetMonitorWorkarea(GLFWmonitor* monitor, int* xpos, int* ypos, int* width, int* height)
{
    (void)monitor;
    if (xpos) {
        *xpos = 0;
    }
    if (ypos) {
        *ypos = 0;
    }
    if (width) {
        *width = g_state ? g_state->width : 1280;
    }
    if (height) {
        *height = g_state ? g_state->height : 720;
    }
}

void glfwGetMonitorPhysicalSize(GLFWmonitor* monitor, int* widthMM, int* heightMM)
{
    (void)monitor;
    if (widthMM) {
        *widthMM = 300;
    }
    if (heightMM) {
        *heightMM = 200;
    }
}

void glfwGetMonitorContentScale(GLFWmonitor* monitor, float* xscale, float* yscale)
{
    (void)monitor;
    if (xscale) {
        *xscale = 1.0f;
    }
    if (yscale) {
        *yscale = 1.0f;
    }
}

const char* glfwGetMonitorName(GLFWmonitor* monitor)
{
    (void)monitor;
    return "BlockBox Display";
}

const GLFWvidmode* glfwGetVideoModes(GLFWmonitor* monitor, int* count)
{
    (void)monitor;
    if (g_state) {
        g_videoMode.width = g_state->width;
        g_videoMode.height = g_state->height;
    }
    if (count) {
        *count = 1;
    }
    return &g_videoMode;
}

const GLFWvidmode* glfwGetVideoMode(GLFWmonitor* monitor)
{
    (void)monitor;
    if (g_state) {
        g_videoMode.width = g_state->width;
        g_videoMode.height = g_state->height;
    }
    return &g_videoMode;
}

void glfwSetGamma(GLFWmonitor* monitor, float gamma)
{
    (void)monitor;
    (void)gamma;
}

const GLFWgammaramp* glfwGetGammaRamp(GLFWmonitor* monitor)
{
    (void)monitor;
    return nullptr;
}

void glfwSetGammaRamp(GLFWmonitor* monitor, const GLFWgammaramp* ramp)
{
    (void)monitor;
    (void)ramp;
}

// ── 手柄（暂不支持，但接口要能回答）─────────────────────────
int glfwJoystickPresent(int jid)
{
    (void)jid;
    return BBGLFW_FALSE;
}

const float* glfwGetJoystickAxes(int jid, int* count)
{
    (void)jid;
    if (count) {
        *count = 0;
    }
    return nullptr;
}

const unsigned char* glfwGetJoystickButtons(int jid, int* count)
{
    (void)jid;
    if (count) {
        *count = 0;
    }
    return nullptr;
}

const unsigned char* glfwGetJoystickHats(int jid, int* count)
{
    (void)jid;
    if (count) {
        *count = 0;
    }
    return nullptr;
}

const char* glfwGetJoystickName(int jid)
{
    (void)jid;
    return nullptr;
}

const char* glfwGetJoystickGUID(int jid)
{
    (void)jid;
    return nullptr;
}

void glfwSetJoystickUserPointer(int jid, void* pointer)
{
    (void)jid;
    (void)pointer;
}

void* glfwGetJoystickUserPointer(int jid)
{
    (void)jid;
    return nullptr;
}

int glfwJoystickIsGamepad(int jid)
{
    (void)jid;
    return BBGLFW_FALSE;
}

int glfwUpdateGamepadMappings(const char* string)
{
    (void)string;
    return BBGLFW_FALSE;
}

const char* glfwGetGamepadName(int jid)
{
    (void)jid;
    return nullptr;
}

int glfwGetGamepadState(int jid, void* state)
{
    (void)jid;
    (void)state;
    return BBGLFW_FALSE;
}

GLFWjoystickfun glfwSetJoystickCallback(GLFWjoystickfun callback)
{
    (void)callback;
    return nullptr;
}

// ── Vulkan（暂不支持）────────────────────────────────────────
int glfwVulkanSupported(void)
{
    return BBGLFW_FALSE;
}

const char** glfwGetRequiredInstanceExtensions(uint32_t* count)
{
    if (count) {
        *count = 0;
    }
    return nullptr;
}
