# 鸿蒙版 GLFW 兼容层（libglfw.so）

Minecraft 的窗口、输入、上下文全靠 GLFW，而鸿蒙没有 GLFW 后端。这一层按 **GLFW 3.3 的函数签名**
实现 Minecraft 实际用到的子集，底层换成 OHOS 的 **EGL + OHNativeWindow**，让 LWJGL 能照常加载。

## 为什么是「兼容层」而不是移植 GLFW

LWJGL 的 Java 侧只认 `libglfw.so` 里那些 C 函数，不关心内部实现。我们只需要：

1. 窗口尺寸/帧缓冲尺寸、`glfwSwapBuffers` 真的把画面推上屏；
2. 键鼠状态与回调有正确语义（`glfwGetKey` 与 `glfwSet*Callback` 两套接口一致）；
3. 光标模式（`GLFW_CURSOR_DISABLED` 要真的能锁视角）；
4. `glfwGetTime` 单调、`glfwWindowShouldClose` 可被宿主置位。

所以不搬整套 GLFW，而是写「按需子集 + 宿主注入」：窗口 surface 由方块盒子给，输入由 Qt 事件注入。

## 宿主怎么接

| 宿主动作 | 调用 | 说明 |
| --- | --- | --- |
| 起 JVM 前，把 Qt 窗口交给它 | `bb_glfw_set_surface_id(surfaceId)` | 由 `QWindow::winId()` → `OH_NativeWindow_GetSurfaceId` 得到 |
| 窗口尺寸变化 | `bb_glfw_set_window_size_hint(w, h)` 或 `bb_glfw_inject_framebuffer_size(w, h)` | 后者会触发 size/framebuffer 回调 |
| 键盘/触摸按键 | `bb_glfw_inject_key(key, scancode, action, mods)` | key 用 GLFW 键码 |
| 文本输入 | `bb_glfw_inject_char(codepoint, mods)` | 聊天栏/输入框 |
| 鼠标键/触摸点击 | `bb_glfw_inject_mouse_button(button, action, mods)` | 左键=0 |
| 视角/光标移动 | `bb_glfw_inject_cursor_pos(x, y)` | 锁定光标时喂相对位移量 |
| 滚轮/双指滑动 | `bb_glfw_inject_scroll(dx, dy)` | 物品栏翻页 |
| 前后台切换 | `bb_glfw_inject_focus(focused)` | 失焦时游戏会暂停 |
| 用户要退游戏 | `bb_glfw_inject_should_close()` | 触发 close 回调 |

## 构建

```powershell
pwsh -File D:\BlockBox\C-BlockBox\harmony\glfw\build-glfw-so.ps1
```

产物 `out\arm64-v8a\libglfw.so`（约 57 KB）与 `out\x86_64\libglfw.so`，随 HAP 的 `entry/libs/<abi>/` 一起打包，
并在启动参数里把 `-Djava.library.path` 指到该目录。

## 测试

不依赖设备的状态机回归（NULL 后端，26 项断言）：

```bash
g++ -std=c++17 -DBB_GLFW_HOST_TEST -Iharmony/glfw/include \
    harmony/glfw/tests/bb-glfw-test.cpp harmony/glfw/src/bb_glfw.cpp -o bb-glfw-test
./bb-glfw-test
```

覆盖：窗口尺寸与帧缓冲、按键按下/抬起状态、鼠标键、光标位置、字符、滚轮、尺寸变化回调、
光标模式、时间单调、关闭标志与回调、虚拟显示器跟随。

EGL 那部分（真实上屏）只能在设备上验：探针 HAP 的「EGL / GLES」一栏已经在测同一条链路。

## 已知边界

- 只实现单窗口；`glfwCreateWindow` 第二次调用会失败并给出 GLFW_ALREADY_INITIALIZED；
- 手柄（joystick/gamepad）全部返回「不支持」，Minecraft 会当作没接手柄；
- Vulkan 返回不支持，走 OpenGL 路线；
- 剪贴板是进程内字符串，不接系统剪贴板（MC 里复制/粘贴暂时只在启动器内部生效）；
- 高分屏缩放按 1:1 处理（`contentScale` 固定 1.0）。
