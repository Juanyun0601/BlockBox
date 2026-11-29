/*
 * GLFW 兼容层状态机回归（主机，NULL 后端）。
 *
 *   g++ -std=c++17 -DBB_GLFW_HOST_TEST -I../include bb-glfw-test.cpp ../src/bb_glfw.cpp -o bb-glfw-test
 *   ./bb-glfw-test
 *
 * 只验证「不依赖设备的逻辑」：窗口尺寸、注入后的键鼠状态、回调是否按 GLFW 语义触发、
 * 光标模式、时间单调递增、关闭标志。EGL 那部分只能在设备上验。
 */
#include "bb_glfw.h"

#include <cmath>
#include <cstdio>
#include <cstring>

namespace {

int g_failed = 0;
int g_keyEvents = 0;
int g_mouseEvents = 0;
int g_charEvents = 0;
int g_scrollEvents = 0;
int g_sizeEvents = 0;
int g_closeEvents = 0;
double g_lastScrollY = 0.0;
int g_lastKeyAction = -1;

void Check(bool cond, const char* what)
{
    std::printf(cond ? "  [ ok ] %s\n" : "  [FAIL] %s\n", what);
    if (!cond) {
        ++g_failed;
    }
}

void KeyCb(GLFWwindow*, int, int, int action, int)
{
    ++g_keyEvents;
    g_lastKeyAction = action;
}

void MouseCb(GLFWwindow*, int, int, int)
{
    ++g_mouseEvents;
}

void CharCb(GLFWwindow*, unsigned int)
{
    ++g_charEvents;
}

void ScrollCb(GLFWwindow*, double, double y)
{
    ++g_scrollEvents;
    g_lastScrollY = y;
}

void SizeCb(GLFWwindow*, int, int)
{
    ++g_sizeEvents;
}

void CloseCb(GLFWwindow*)
{
    ++g_closeEvents;
}

}  // namespace

int main()
{
    std::printf("== GLFW 兼容层状态机 ==\n");

    Check(glfwInit() == BBGLFW_TRUE, "glfwInit 成功");
    Check(bb_glfw_is_initialized() == 1, "已初始化标记");

    glfwDefaultWindowHints();
    GLFWwindow* window = glfwCreateWindow(800, 600, "test", nullptr, nullptr);
    Check(window != nullptr, "创建窗口");
    if (!window) {
        return 1;
    }

    int w = 0;
    int h = 0;
    glfwGetWindowSize(window, &w, &h);
    Check(w == 800 && h == 600, "窗口尺寸 800x600");
    glfwGetFramebufferSize(window, &w, &h);
    Check(w == 800 && h == 600, "帧缓冲尺寸同步");

    glfwSetKeyCallback(window, KeyCb);
    glfwSetMouseButtonCallback(window, MouseCb);
    glfwSetCharCallback(window, CharCb);
    glfwSetScrollCallback(window, ScrollCb);
    glfwSetFramebufferSizeCallback(window, SizeCb);
    glfwSetWindowCloseCallback(window, CloseCb);

    Check(glfwGetKey(window, BBGLFW_KEY_W) == BBGLFW_RELEASE, "未按键时为 RELEASE");
    bb_glfw_inject_key(BBGLFW_KEY_W, BBGLFW_KEY_W, BBGLFW_PRESS, 0);
    Check(glfwGetKey(window, BBGLFW_KEY_W) == BBGLFW_PRESS, "按下后为 PRESS");
    Check(g_keyEvents == 1 && g_lastKeyAction == BBGLFW_PRESS, "按键回调被调用");
    bb_glfw_inject_key(BBGLFW_KEY_W, BBGLFW_KEY_W, BBGLFW_RELEASE, 0);
    Check(glfwGetKey(window, BBGLFW_KEY_W) == BBGLFW_RELEASE, "抬起后回到 RELEASE");

    bb_glfw_inject_mouse_button(BBGLFW_MOUSE_BUTTON_LEFT, BBGLFW_PRESS, 0);
    Check(glfwGetMouseButton(window, BBGLFW_MOUSE_BUTTON_LEFT) == BBGLFW_PRESS, "鼠标左键按下");
    Check(g_mouseEvents == 1, "鼠标回调被调用");
    bb_glfw_inject_mouse_button(BBGLFW_MOUSE_BUTTON_LEFT, BBGLFW_RELEASE, 0);
    Check(glfwGetMouseButton(window, BBGLFW_MOUSE_BUTTON_LEFT) == BBGLFW_RELEASE, "鼠标左键抬起");

    double cx = 0.0;
    double cy = 0.0;
    bb_glfw_inject_cursor_pos(123.5, 456.5);
    glfwGetCursorPos(window, &cx, &cy);
    Check(cx == 123.5 && cy == 456.5, "光标位置注入生效");

    bb_glfw_inject_char('A', 0);
    Check(g_charEvents == 1, "字符回调被调用");

    bb_glfw_inject_scroll(0.0, 2.0);
    Check(g_scrollEvents == 1 && g_lastScrollY == 2.0, "滚轮回调带数值");

    bb_glfw_inject_framebuffer_size(1000, 700);
    glfwGetWindowSize(window, &w, &h);
    Check(w == 1000 && h == 700, "尺寸变化生效");
    Check(g_sizeEvents == 1, "尺寸回调被调用");

    Check(glfwGetInputMode(window, BBGLFW_CURSOR) == BBGLFW_CURSOR_NORMAL, "默认光标模式");
    glfwSetInputMode(window, BBGLFW_CURSOR, BBGLFW_CURSOR_DISABLED);
    Check(glfwGetInputMode(window, BBGLFW_CURSOR) == BBGLFW_CURSOR_DISABLED, "光标锁定模式生效");

    const double t0 = glfwGetTime();
    const double t1 = glfwGetTime();
    Check(t1 >= t0, "时间单调不减");

    Check(glfwWindowShouldClose(window) == 0, "默认不关闭");
    bb_glfw_inject_should_close();
    Check(glfwWindowShouldClose(window) == 1, "关闭标志生效");
    Check(g_closeEvents == 1, "关闭回调被调用");

    const GLFWvidmode* mode = glfwGetVideoMode(glfwGetPrimaryMonitor());
    Check(mode != nullptr && mode->width == 1000, "虚拟显示器跟随窗口尺寸");

    glfwDestroyWindow(window);
    Check(bb_glfw_current_window() == nullptr, "销毁后没有当前窗口");
    glfwTerminate();
    Check(bb_glfw_is_initialized() == 0, "glfwTerminate 复位");

    std::printf("\n%s（失败 %d 项）\n", g_failed == 0 ? "全部通过" : "存在失败", g_failed);
    return g_failed == 0 ? 0 : 1;
}
