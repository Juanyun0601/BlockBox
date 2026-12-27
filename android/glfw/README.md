# 安卓图形层：窗口层 `libglfw.so`

安卓没有 GLFW 后端，而 Minecraft（LWJGL3）的窗口、输入、GL 上下文全部走 GLFW。
这里编出一个只实现「Minecraft 用得到的那部分 GLFW」的小库，名字就叫 `libglfw.so`
（LWJGL 只认这个名字），游戏就能在安卓上把画面画出来。

## 它长什么样

源码与鸿蒙版共用一份：`harmony/glfw/src/bb_glfw.cpp`，头文件 `harmony/glfw/include/bb_glfw.h`。
两边只是后端不同：

| 平台 | 窗口来源 | 编译条件 |
| --- | --- | --- |
| 鸿蒙 | 宿主给的 surfaceId（`bb_glfw_set_surface_id`） | 默认 |
| 安卓 | 启动器把 `SurfaceView` 的 `ANativeWindow` 交进来（`bb_glfw_android_set_window`） | `__ANDROID__` |
| 主机单测 | 不碰 EGL，只跑状态机 | `BB_GLFW_HOST_TEST` |

## 和启动器怎么配合

1. 启动前（起 JVM 之前）启动器调 `bb_glfw_android_set_window(ANativeWindow*)` 交画布；
2. 游戏线程里 `glfwCreateWindow()` 用这块画布建 EGL 表面，并把 gl4es 初始化好
   （`initialize_gl4es()`，必须在上下文就绪之后）；
3. 输入不从系统事件来：Qt 侧把触屏操作入队
   （`bb_glfw_android_inject_key` / `_mouse_button` / `_cursor_delta` / `_scroll` / `_char`），
   游戏线程在 `glfwPollEvents()` 里取出来派发成 GLFW 回调——跨线程直接回调会踩渲染线程。

## 编译

```powershell
pwsh -File android/glfw/build-glfw-so.ps1 -Abi all
```

产物：`out/arm64-v8a/libglfw.so`、`out/x86_64/libglfw.so`。
它不再随 APK 内置：`deps/pack_android_graphics.ps1` 会把它打进图形层依赖包，
用户第一次用手机 Java 版时再下载安装。缺了它打出来的图形层包装上去也出不了画面。

## 依赖

只依赖 NDK 自带的 `libEGL` / `libGLESv2` / `libandroid` / `liblog` / `libdl`，
不依赖 SDL、不依赖 `libboat.so`（`libboat.so` 仍然会喂一份画布，兼容走 boat 桥的图形层包）。
