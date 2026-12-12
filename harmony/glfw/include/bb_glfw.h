/*
 * bb_glfw.h —— 给 Minecraft(LWJGL3) 用的 GLFW 兼容层（鸿蒙版）。
 *
 * 为什么需要自己写：鸿蒙没有 GLFW 后端，而 Minecraft 的窗口/输入/上下文全靠 GLFW。
 * LWJGL 的 Java 侧只认 libglfw.so 里那些 C 函数，所以这里按 GLFW 3.3 的签名实现
 * Minecraft 真正会用到的那一部分，底层换成 OHOS 的 EGL + OHNativeWindow。
 *
 * 约定：
 *   - 窗口不自己创建系统窗口，而是复用方块盒子 Qt 窗口的 surfaceId，
 *     由宿主在起 JVM 之前通过 bb_glfw_set_surface_id() 告知；
 *   - 输入不来自系统事件，而由 Qt 侧调用 bb_glfw_inject_* 注入状态，
 *     GLFW 的「状态查询 + 回调」两种接口都按注入结果回答；
 *   - 非 OHOS 构建可以走 NULL 后端，只为在主机上跑状态机单测。
 */
#ifndef BB_GLFW_H
#define BB_GLFW_H

/*
 * 安卓后端开关：只有「安卓 + 真机后端」才启用。
 * 主机测试（BB_GLFW_HOST_TEST）不碰原生窗口，也不该依赖 NDK 头文件，
 * 所以这里把「安卓」与「安卓后端」分开，编译条件统一用 BB_GLFW_ANDROID_API。
 */
#if defined(__ANDROID__) && !defined(BB_GLFW_HOST_TEST)
#define BB_GLFW_ANDROID_API 1
#endif

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ── 基础类型（与 GLFW 3.3 一致的 ABI 形态）────────────────── */
typedef struct GLFWwindow GLFWwindow;
typedef struct GLFWmonitor GLFWmonitor;
typedef struct GLFWcursor GLFWcursor;
typedef void (*GLFWerrorfun)(int, const char*);
typedef void (*GLFWwindowposfun)(GLFWwindow*, int, int);
typedef void (*GLFWwindowsizefun)(GLFWwindow*, int, int);
typedef void (*GLFWwindowclosefun)(GLFWwindow*);
typedef void (*GLFWwindowrefreshfun)(GLFWwindow*);
typedef void (*GLFWwindowfocusfun)(GLFWwindow*, int);
typedef void (*GLFWwindowiconifyfun)(GLFWwindow*, int);
typedef void (*GLFWwindowmaximizefun)(GLFWwindow*, int);
typedef void (*GLFWframebuffersizefun)(GLFWwindow*, int, int);
typedef void (*GLFWwindowcontentscalefun)(GLFWwindow*, float, float);
typedef void (*GLFWkeyfun)(GLFWwindow*, int, int, int, int);
typedef void (*GLFWcharfun)(GLFWwindow*, unsigned int);
typedef void (*GLFWcharmodsfun)(GLFWwindow*, unsigned int, int);
typedef void (*GLFWmousebuttonfun)(GLFWwindow*, int, int, int);
typedef void (*GLFWcursorposfun)(GLFWwindow*, double, double);
typedef void (*GLFWcursorenterfun)(GLFWwindow*, int);
typedef void (*GLFWscrollfun)(GLFWwindow*, double, double);
typedef void (*GLFWdropfun)(GLFWwindow*, int, const char**);
typedef void (*GLFWjoystickfun)(int, int);
typedef struct GLFWvidmode {
    int width;
    int height;
    int redBits;
    int greenBits;
    int blueBits;
    int refreshRate;
} GLFWvidmode;
typedef struct GLFWgammaramp {
    unsigned short* red;
    unsigned short* green;
    unsigned short* blue;
    unsigned int size;
} GLFWgammaramp;
typedef struct GLFWimage {
    int width;
    int height;
    unsigned char* pixels;
} GLFWimage;

/* ── 常量：只列本层用得到的（数值与 GLFW 3.3 一致）────────── */
#define BBGLFW_TRUE 1
#define BBGLFW_FALSE 0

#define BBGLFW_CLIENT_API 0x00022001
#define BBGLFW_CONTEXT_VERSION_MAJOR 0x00022002
#define BBGLFW_CONTEXT_VERSION_MINOR 0x00022003
#define BBGLFW_OPENGL_FORWARD_COMPAT 0x00022006
#define BBGLFW_OPENGL_DEBUG_CONTEXT 0x00022007
#define BBGLFW_OPENGL_PROFILE 0x00022008
#define BBGLFW_OPENGL_CORE_PROFILE 0x00032001
#define BBGLFW_OPENGL_ANY_PROFILE 0
#define BBGLFW_CLIENT_API_OPENGL 0x00030001
#define BBGLFW_CLIENT_API_OPENGL_ES 0x00030002
#define BBGLFW_CLIENT_API_NONE 0x00000000
#define BBGLFW_DOUBLEBUFFER 0x00021010
#define BBGLFW_RED_BITS 0x00021001
#define BBGLFW_GREEN_BITS 0x00021002
#define BBGLFW_BLUE_BITS 0x00021003
#define BBGLFW_ALPHA_BITS 0x00021004
#define BBGLFW_DEPTH_BITS 0x00021005
#define BBGLFW_STENCIL_BITS 0x00021007
#define BBGLFW_SAMPLES 0x0002100D
#define BBGLFW_RESIZABLE 0x00020003
#define BBGLFW_VISIBLE 0x00020004
#define BBGLFW_DECORATED 0x00020005
#define BBGLFW_FOCUSED 0x00020001
#define BBGLFW_FLOATING 0x00020007
#define BBGLFW_MAXIMIZED 0x00020008
#define BBGLFW_ICONIFIED 0x00020002

#define BBGLFW_CURSOR 0x00033001
#define BBGLFW_STICKY_KEYS 0x00033002
#define BBGLFW_STICKY_MOUSE_BUTTONS 0x00033003
#define BBGLFW_CURSOR_NORMAL 0x00034001
#define BBGLFW_CURSOR_HIDDEN 0x00034002
#define BBGLFW_CURSOR_DISABLED 0x00034003
#define BBGLFW_RAW_MOUSE_MOTION 0x00033008

#define BBGLFW_PRESS 1
#define BBGLFW_RELEASE 0
#define BBGLFW_REPEAT 2

#define BBGLFW_MOUSE_BUTTON_1 0
#define BBGLFW_MOUSE_BUTTON_LEFT 0
#define BBGLFW_MOUSE_BUTTON_RIGHT 1
#define BBGLFW_MOUSE_BUTTON_MIDDLE 2
#define BBGLFW_MOUSE_BUTTON_4 3
#define BBGLFW_MOUSE_BUTTON_5 4
#define BBGLFW_MOUSE_BUTTON_6 5
#define BBGLFW_MOUSE_BUTTON_7 6
#define BBGLFW_MOUSE_BUTTON_8 7
#define BBGLFW_MOUSE_BUTTON_LAST BBGLFW_MOUSE_BUTTON_8

/* 常用键位（Minecraft 直接用的那些） */
#define BBGLFW_KEY_UNKNOWN -1
#define BBGLFW_KEY_SPACE 32
#define BBGLFW_KEY_APOSTROPHE 39
#define BBGLFW_KEY_COMMA 44
#define BBGLFW_KEY_MINUS 45
#define BBGLFW_KEY_PERIOD 46
#define BBGLFW_KEY_SLASH 47
#define BBGLFW_KEY_0 48
#define BBGLFW_KEY_1 49
#define BBGLFW_KEY_2 50
#define BBGLFW_KEY_3 51
#define BBGLFW_KEY_4 52
#define BBGLFW_KEY_5 53
#define BBGLFW_KEY_6 54
#define BBGLFW_KEY_7 55
#define BBGLFW_KEY_8 56
#define BBGLFW_KEY_9 57
#define BBGLFW_KEY_SEMICOLON 59
#define BBGLFW_KEY_EQUAL 61
#define BBGLFW_KEY_A 65
#define BBGLFW_KEY_B 66
#define BBGLFW_KEY_C 67
#define BBGLFW_KEY_D 68
#define BBGLFW_KEY_E 69
#define BBGLFW_KEY_F 70
#define BBGLFW_KEY_G 71
#define BBGLFW_KEY_H 72
#define BBGLFW_KEY_I 73
#define BBGLFW_KEY_J 74
#define BBGLFW_KEY_K 75
#define BBGLFW_KEY_L 76
#define BBGLFW_KEY_M 77
#define BBGLFW_KEY_N 78
#define BBGLFW_KEY_O 79
#define BBGLFW_KEY_P 80
#define BBGLFW_KEY_Q 81
#define BBGLFW_KEY_R 82
#define BBGLFW_KEY_S 83
#define BBGLFW_KEY_T 84
#define BBGLFW_KEY_U 85
#define BBGLFW_KEY_V 86
#define BBGLFW_KEY_W 87
#define BBGLFW_KEY_X 88
#define BBGLFW_KEY_Y 89
#define BBGLFW_KEY_Z 90
#define BBGLFW_KEY_LEFT_BRACKET 91
#define BBGLFW_KEY_BACKSLASH 92
#define BBGLFW_KEY_RIGHT_BRACKET 93
#define BBGLFW_KEY_GRAVE_ACCENT 96
#define BBGLFW_KEY_ESCAPE 256
#define BBGLFW_KEY_ENTER 257
#define BBGLFW_KEY_TAB 258
#define BBGLFW_KEY_BACKSPACE 259
#define BBGLFW_KEY_INSERT 260
#define BBGLFW_KEY_DELETE 261
#define BBGLFW_KEY_RIGHT 262
#define BBGLFW_KEY_LEFT 263
#define BBGLFW_KEY_DOWN 264
#define BBGLFW_KEY_UP 265
#define BBGLFW_KEY_PAGE_UP 266
#define BBGLFW_KEY_PAGE_DOWN 267
#define BBGLFW_KEY_HOME 268
#define BBGLFW_KEY_END 269
#define BBGLFW_KEY_CAPS_LOCK 280
#define BBGLFW_KEY_F1 290
#define BBGLFW_KEY_F2 291
#define BBGLFW_KEY_F3 292
#define BBGLFW_KEY_F4 293
#define BBGLFW_KEY_F5 294
#define BBGLFW_KEY_F6 295
#define BBGLFW_KEY_F7 296
#define BBGLFW_KEY_F8 297
#define BBGLFW_KEY_F9 298
#define BBGLFW_KEY_F10 299
#define BBGLFW_KEY_F11 300
#define BBGLFW_KEY_F12 301
#define BBGLFW_KEY_KP_0 320
#define BBGLFW_KEY_KP_1 321
#define BBGLFW_KEY_KP_2 322
#define BBGLFW_KEY_KP_3 323
#define BBGLFW_KEY_KP_4 324
#define BBGLFW_KEY_KP_5 325
#define BBGLFW_KEY_KP_6 326
#define BBGLFW_KEY_KP_7 327
#define BBGLFW_KEY_KP_8 328
#define BBGLFW_KEY_KP_9 329
#define BBGLFW_KEY_LEFT_SHIFT 340
#define BBGLFW_KEY_LEFT_CONTROL 341
#define BBGLFW_KEY_LEFT_ALT 342
#define BBGLFW_KEY_RIGHT_SHIFT 344
#define BBGLFW_KEY_RIGHT_CONTROL 345
#define BBGLFW_KEY_RIGHT_ALT 346
#define BBGLFW_KEY_LAST 348
#define BBGLFW_MOUSE_BUTTON_1_ 0

/* ── 宿主侧（方块盒子）专用：不属于 GLFW 的注入接口 ───────── */
/* 指定要渲染进来的鸿蒙 surface（Qt 窗口），必须在 glfwCreateWindow 之前调用 */
void bb_glfw_set_surface_id(uint64_t surfaceId);
void bb_glfw_set_window_size_hint(int width, int height);

/* 输入注入：Qt 收到事件后调用，GLFW 侧据此维护状态并触发回调 */
void bb_glfw_inject_key(int key, int scancode, int action, int mods);
void bb_glfw_inject_char(unsigned int codepoint, int mods);
void bb_glfw_inject_mouse_button(int button, int action, int mods);
void bb_glfw_inject_cursor_pos(double x, double y);
void bb_glfw_inject_scroll(double dx, double dy);
void bb_glfw_inject_framebuffer_size(int width, int height);
void bb_glfw_inject_focus(int focused);
void bb_glfw_inject_should_close(void);

/* 宿主/测试用：查询本层是否已经启动、当前是否有窗口 */
int bb_glfw_is_initialized(void);
GLFWwindow* bb_glfw_current_window(void);
/* 当前光标模式（GLFW_CURSOR_NORMAL / HIDDEN / DISABLED 的数值），宿主据此决定注入绝对值还是相对位移 */
int bb_glfw_cursor_mode(void);

/* ── 安卓专用：窗口由启动器的 SurfaceView 交进来，输入走队列 ────────
 *
 * 安卓上宿主（方块盒子 Qt 侧）与游戏在同一个进程但不同线程：
 * 窗口必须在 glfwCreateWindow 之前用 bb_glfw_android_set_window() 交进来；
 * 输入不能直接回调（会踩渲染线程），先入队，由游戏线程在 glfwPollEvents 派发。
 */
#if defined(BB_GLFW_ANDROID_API)
struct ANativeWindow;
void bb_glfw_android_set_window(struct ANativeWindow* window);
void bb_glfw_android_resize(int width, int height);
void bb_glfw_android_inject_key(int key, int action);
void bb_glfw_android_inject_mouse_button(int button, int action);
void bb_glfw_android_inject_cursor_delta(double dx, double dy);
void bb_glfw_android_inject_scroll(double dx, double dy);
void bb_glfw_android_inject_char(unsigned int codepoint, int mods);
/* 名字（"W" / "Space" / "Shift"…）→ GLFW 键值，找不到返回 -1 */
int bb_glfw_android_keycode(const char* name);
#endif

/* ── GLFW 3.3 兼容 API（Minecraft 用到的子集）──────────────── */
int glfwInit(void);
void glfwTerminate(void);
void glfwGetVersion(int* major, int* minor, int* rev);
const char* glfwGetVersionString(void);
int glfwGetError(const char** description);
GLFWerrorfun glfwSetErrorCallback(GLFWerrorfun callback);

void glfwDefaultWindowHints(void);
void glfwWindowHint(int hint, int value);
GLFWwindow* glfwCreateWindow(int width, int height, const char* title, GLFWmonitor* monitor, GLFWwindow* share);
void glfwDestroyWindow(GLFWwindow* window);
void glfwSetWindowShouldClose(GLFWwindow* window, int value);
int glfwWindowShouldClose(GLFWwindow* window);
void glfwSetWindowTitle(GLFWwindow* window, const char* title);
void glfwSetWindowIcon(GLFWwindow* window, int count, const GLFWimage* images);
void glfwGetWindowPos(GLFWwindow* window, int* xpos, int* ypos);
void glfwSetWindowPos(GLFWwindow* window, int xpos, int ypos);
void glfwGetWindowSize(GLFWwindow* window, int* width, int* height);
void glfwSetWindowSize(GLFWwindow* window, int width, int height);
void glfwSetWindowSizeLimits(GLFWwindow* window, int minwidth, int minheight, int maxwidth, int maxheight);
void glfwSetWindowAspectRatio(GLFWwindow* window, int numer, int denom);
void glfwGetFramebufferSize(GLFWwindow* window, int* width, int* height);
void glfwGetWindowFrameSize(GLFWwindow* window, int* left, int* top, int* right, int* bottom);
void glfwGetWindowContentScale(GLFWwindow* window, float* xscale, float* yscale);
void glfwIconifyWindow(GLFWwindow* window);
void glfwRestoreWindow(GLFWwindow* window);
void glfwMaximizeWindow(GLFWwindow* window);
void glfwShowWindow(GLFWwindow* window);
void glfwHideWindow(GLFWwindow* window);
void glfwFocusWindow(GLFWwindow* window);
void glfwRequestWindowAttention(GLFWwindow* window);
GLFWmonitor* glfwGetWindowMonitor(GLFWwindow* window);
void glfwSetWindowMonitor(GLFWwindow* window, GLFWmonitor* monitor, int xpos, int ypos, int width, int height,
                          int refreshRate);
int glfwGetWindowAttrib(GLFWwindow* window, int attrib);
void glfwSetWindowAttrib(GLFWwindow* window, int attrib, int value);
void glfwSetWindowUserPointer(GLFWwindow* window, void* pointer);
void* glfwGetWindowUserPointer(GLFWwindow* window);

GLFWwindowposfun glfwSetWindowPosCallback(GLFWwindow* window, GLFWwindowposfun callback);
GLFWwindowsizefun glfwSetWindowSizeCallback(GLFWwindow* window, GLFWwindowsizefun callback);
GLFWwindowclosefun glfwSetWindowCloseCallback(GLFWwindow* window, GLFWwindowclosefun callback);
GLFWwindowrefreshfun glfwSetWindowRefreshCallback(GLFWwindow* window, GLFWwindowrefreshfun callback);
GLFWwindowfocusfun glfwSetWindowFocusCallback(GLFWwindow* window, GLFWwindowfocusfun callback);
GLFWwindowiconifyfun glfwSetWindowIconifyCallback(GLFWwindow* window, GLFWwindowiconifyfun callback);
GLFWwindowmaximizefun glfwSetWindowMaximizeCallback(GLFWwindow* window, GLFWwindowmaximizefun callback);
GLFWframebuffersizefun glfwSetFramebufferSizeCallback(GLFWwindow* window, GLFWframebuffersizefun callback);
GLFWwindowcontentscalefun glfwSetWindowContentScaleCallback(GLFWwindow* window, GLFWwindowcontentscalefun callback);

void glfwPollEvents(void);
void glfwWaitEvents(void);
void glfwWaitEventsTimeout(double timeout);
void glfwPostEmptyEvent(void);

int glfwGetInputMode(GLFWwindow* window, int mode);
void glfwSetInputMode(GLFWwindow* window, int mode, int value);
int glfwRawMouseMotionSupported(void);
const char* glfwGetKeyName(int key, int scancode);
int glfwGetKeyScancode(int key);
int glfwGetKey(GLFWwindow* window, int key);
int glfwGetMouseButton(GLFWwindow* window, int button);
void glfwGetCursorPos(GLFWwindow* window, double* xpos, double* ypos);
void glfwSetCursorPos(GLFWwindow* window, double xpos, double ypos);
GLFWcursor* glfwCreateCursor(const GLFWimage* image, int xhot, int yhot);
GLFWcursor* glfwCreateStandardCursor(int shape);
void glfwDestroyCursor(GLFWcursor* cursor);
void glfwSetCursor(GLFWwindow* window, GLFWcursor* cursor);

GLFWkeyfun glfwSetKeyCallback(GLFWwindow* window, GLFWkeyfun callback);
GLFWcharfun glfwSetCharCallback(GLFWwindow* window, GLFWcharfun callback);
GLFWcharmodsfun glfwSetCharModsCallback(GLFWwindow* window, GLFWcharmodsfun callback);
GLFWmousebuttonfun glfwSetMouseButtonCallback(GLFWwindow* window, GLFWmousebuttonfun callback);
GLFWcursorposfun glfwSetCursorPosCallback(GLFWwindow* window, GLFWcursorposfun callback);
GLFWcursorenterfun glfwSetCursorEnterCallback(GLFWwindow* window, GLFWcursorenterfun callback);
GLFWscrollfun glfwSetScrollCallback(GLFWwindow* window, GLFWscrollfun callback);
GLFWdropfun glfwSetDropCallback(GLFWwindow* window, GLFWdropfun callback);

void glfwSetClipboardString(GLFWwindow* window, const char* string);
const char* glfwGetClipboardString(GLFWwindow* window);

double glfwGetTime(void);
void glfwSetTime(double time);
uint64_t glfwGetTimerValue(void);
uint64_t glfwGetTimerFrequency(void);

void glfwMakeContextCurrent(GLFWwindow* window);
GLFWwindow* glfwGetCurrentContext(void);
void glfwSwapBuffers(GLFWwindow* window);
void glfwSwapInterval(int interval);
int glfwExtensionSupported(const char* extension);
void* glfwGetProcAddress(const char* procname);

GLFWmonitor* glfwGetPrimaryMonitor(void);
GLFWmonitor** glfwGetMonitors(int* count);
void glfwGetMonitorPos(GLFWmonitor* monitor, int* xpos, int* ypos);
void glfwGetMonitorWorkarea(GLFWmonitor* monitor, int* xpos, int* ypos, int* width, int* height);
void glfwGetMonitorPhysicalSize(GLFWmonitor* monitor, int* widthMM, int* heightMM);
void glfwGetMonitorContentScale(GLFWmonitor* monitor, float* xscale, float* yscale);
const char* glfwGetMonitorName(GLFWmonitor* monitor);
const GLFWvidmode* glfwGetVideoModes(GLFWmonitor* monitor, int* count);
const GLFWvidmode* glfwGetVideoMode(GLFWmonitor* monitor);
void glfwSetGamma(GLFWmonitor* monitor, float gamma);
const GLFWgammaramp* glfwGetGammaRamp(GLFWmonitor* monitor);
void glfwSetGammaRamp(GLFWmonitor* monitor, const GLFWgammaramp* ramp);

int glfwJoystickPresent(int jid);
const float* glfwGetJoystickAxes(int jid, int* count);
const unsigned char* glfwGetJoystickButtons(int jid, int* count);
const unsigned char* glfwGetJoystickHats(int jid, int* count);
const char* glfwGetJoystickName(int jid);
const char* glfwGetJoystickGUID(int jid);
void glfwSetJoystickUserPointer(int jid, void* pointer);
void* glfwGetJoystickUserPointer(int jid);
int glfwJoystickIsGamepad(int jid);
int glfwUpdateGamepadMappings(const char* string);
const char* glfwGetGamepadName(int jid);
int glfwGetGamepadState(int jid, void* state);
GLFWjoystickfun glfwSetJoystickCallback(GLFWjoystickfun callback);

int glfwVulkanSupported(void);
const char** glfwGetRequiredInstanceExtensions(uint32_t* count);

#ifdef __cplusplus
}
#endif

#endif  // BB_GLFW_H
