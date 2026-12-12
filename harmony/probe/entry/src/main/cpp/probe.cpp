/*
 * 方块盒子鸿蒙端运行时探针（P0）
 *
 * 目的：在不引入 JVM 的前提下，把后面做「进程内 JVM + 游戏上屏」必须依赖的设备能力
 * 逐项测出来，每项都给可观察到的事实（版本号、errno、帧率），不做任何推测。
 *
 *   1. 基础环境：ABI、页大小、CPU 数、系统版本、能否读 /proc
 *   2. 可写可执行内存：mmap(RWX) 与 mmap(RW)→mprotect(RWX)，决定 JVM 能不能 JIT
 *   3. 执行外部二进制：posix_spawn 系统程序、spawn 应用沙箱里的脚本，决定能不能走 exec 路线
 *   4. EGL / GLES：在 XComponent 的 OHNativeWindow 上真实建 surface、拿版本与扩展、跑帧
 *
 * 所有结果同时写 hilog（TAG=BlockBoxProbe）并返回给 ArkTS 落到 files/probe-report.txt。
 */
#include <napi/native_api.h>

#include <hilog/log.h>
#include <deviceinfo.h>
#include <native_window/external_window.h>

#include "HarmonyJvmHost.h"

#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>

#include <dlfcn.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <spawn.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <time.h>

#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdlib>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

extern char** environ;

namespace {

constexpr int kDomain = 0x3200;
constexpr const char* kTag = "BlockBoxProbe";

std::recursive_mutex g_mutex;          // 保护 g_report / 供多个探针顺序写
std::string g_report;        // 累积报告（ArkTS 侧读取）
std::atomic<bool> g_glRunning{false};
std::atomic<int> g_surfaceWidth{1280};
std::atomic<int> g_surfaceHeight{720};
std::thread g_glThread;
OHNativeWindow* g_window = nullptr;
EGLDisplay g_display = EGL_NO_DISPLAY;
EGLSurface g_surface = EGL_NO_SURFACE;
EGLContext g_context = EGL_NO_CONTEXT;

void LogE(const std::string& line)
{
    OH_LOG_Print(LOG_APP, LOG_INFO, kDomain, kTag, "%{public}s", line.c_str());
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    g_report += line;
    g_report += '\n';
}

std::string Fmt(const char* fmt, ...)
{
    char buf[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    return std::string(buf);
}

// ── 1. 基础环境 ────────────────────────────────────────────────
void ProbeBasic()
{
    LogE("==== [1] 基础环境 ====");

    struct utsname u;
    if (uname(&u) == 0) {
        LogE(Fmt("uname: sysname=%s release=%s version=%s machine=%s", u.sysname, u.release, u.version, u.machine));
    } else {
        LogE(Fmt("uname 失败: errno=%d (%s)", errno, strerror(errno)));
    }

    long pageSize = sysconf(_SC_PAGESIZE);
    long cores = sysconf(_SC_NPROCESSORS_ONLN);
    LogE(Fmt("pointer=%zu bit, pageSize=%ld, cpu=%ld", sizeof(void*) * 8, pageSize, cores));

#if defined(__aarch64__)
    LogE("compile arch: __aarch64__");
#elif defined(__x86_64__)
    LogE("compile arch: __x86_64__");
#elif defined(__arm__)
    LogE("compile arch: __arm__");
#else
    LogE("compile arch: unknown");
#endif

    LogE(Fmt("OH_GetSdkApiVersion=%d, OH_GetDeviceType=%s", OH_GetSdkApiVersion(),
             OH_GetDeviceType() ? OH_GetDeviceType() : "(null)"));

    // /proc 能不能读：JVM 判断内存、线程信息时会用到
    FILE* f = fopen("/proc/self/maps", "r");
    if (f) {
        char line[256] = {0};
        LogE("/proc/self/maps 可读，首行:");
        if (fgets(line, sizeof(line) - 1, f)) {
            LogE(std::string("  ") + line);
        }
        fclose(f);
    } else {
        LogE(Fmt("/proc/self/maps 不可读: errno=%d (%s)", errno, strerror(errno)));
    }
}

// ── 2. 可写可执行内存（JIT 的命门）────────────────────────────
void ProbeMemory()
{
    LogE("==== [2] 可写可执行内存 ====");

    const size_t len = 64 * 1024;

    // 2.1 直接申请 RWX
    errno = 0;
    void* p = mmap(nullptr, len, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (p == MAP_FAILED) {
        LogE(Fmt("mmap(RWX) 失败: errno=%d (%s)  → 该设备/签名可能不允许 JIT 内存", errno, strerror(errno)));
    } else {
        // 真写点东西进去，确认不是「映射成功但不可执行」的假成功
        memset(p, 0xC3, len);
        __builtin___clear_cache(reinterpret_cast<char*>(p), reinterpret_cast<char*>(p) + 64);
        LogE("mmap(RWX) 成功，可写且已写入 0xC3(ret)");
        munmap(p, len);
    }

    // 2.2 先 RW 再 mprotect 成 RWX（OpenJDK 的常规做法）
    errno = 0;
    void* q = mmap(nullptr, len, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (q == MAP_FAILED) {
        LogE(Fmt("mmap(RW) 失败: errno=%d (%s)", errno, strerror(errno)));
        return;
    }
    memset(q, 0xC3, len);
    errno = 0;
    if (mprotect(q, len, PROT_READ | PROT_WRITE | PROT_EXEC) == 0) {
        LogE("mmap(RW)->mprotect(RWX) 成功");
    } else {
        LogE(Fmt("mprotect(RWX) 失败: errno=%d (%s)", errno, strerror(errno)));
    }
    // 2.3 再降回 RW（W^X 分阶段写法）
    errno = 0;
    if (mprotect(q, len, PROT_READ | PROT_WRITE) == 0) {
        LogE("mprotect 回 RW 成功");
    } else {
        LogE(Fmt("mprotect 回 RW 失败: errno=%d (%s)", errno, strerror(errno)));
    }
    munmap(q, len);
}

// ── 3. 执行外部程序 ────────────────────────────────────────────
void RunSpawnTest(const char* what, const char* path, char* const argv[])
{
    errno = 0;
    pid_t pid = -1;
    int rc = posix_spawn(&pid, path, nullptr, nullptr, argv, environ);
    if (rc != 0) {
        LogE(Fmt("%s 启动失败: posix_spawn rc=%d (%s)", what, rc, strerror(rc)));
        return;
    }
    int status = 0;
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) {
        LogE(Fmt("%s 启动成功，退出码=%d", what, WEXITSTATUS(status)));
    } else {
        LogE(Fmt("%s 已启动但异常结束，status=0x%x", what, status));
    }
}

void ProbeExec(const std::string& sandboxDir)
{
    LogE("==== [3] 执行外部程序 ====");

    // 3.1 系统目录里的程序（不做游戏运行时，只看系统是否允许子进程）
    if (access("/system/bin/ls", X_OK) == 0) {
        char* argv[] = {const_cast<char*>("/system/bin/ls"), const_cast<char*>("/"), nullptr};
        RunSpawnTest("/system/bin/ls", "/system/bin/ls", argv);
    } else {
        LogE("/system/bin/ls 不存在或不可执行，跳过");
    }

    // 3.2 应用沙箱里落一个脚本再执行——这条通了，才谈得上「下载 JDK 后 exec bin/java」
    if (sandboxDir.empty()) {
        LogE("未提供沙箱目录，跳过沙箱 exec 测试");
        return;
    }
    const std::string scriptPath = sandboxDir + "/probe_exec_test.sh";
    FILE* f = fopen(scriptPath.c_str(), "w");
    if (!f) {
        LogE(Fmt("写沙箱脚本失败: errno=%d (%s)", errno, strerror(errno)));
        return;
    }
    fprintf(f, "#!/system/bin/sh\necho probe-exec-ok\n");
    fclose(f);
    chmod(scriptPath.c_str(), 0700);

    if (access(scriptPath.c_str(), X_OK) != 0) {
        LogE(Fmt("沙箱脚本 chmod 后仍不可执行: errno=%d (%s)", errno, strerror(errno)));
        return;
    }
    char* argv[] = {const_cast<char*>(scriptPath.c_str()), nullptr};
    RunSpawnTest("沙箱脚本", scriptPath.c_str(), argv);
}

// ── 4. EGL / GLES ─────────────────────────────────────────────
std::string GlGetStringSafe(GLenum name)
{
    const GLubyte* s = glGetString(name);
    return s ? std::string(reinterpret_cast<const char*>(s)) : std::string("(null)");
}

void StopGl();

bool StartGl(uint64_t surfaceId)
{
    LogE("==== [4] EGL / GLES ====");

    if (g_glRunning.load()) {
        LogE("GL 已在运行，忽略重复启动");
        return true;
    }

    errno = 0;
    OHNativeWindow* window = nullptr;
    int32_t rc = OH_NativeWindow_CreateNativeWindowFromSurfaceId(surfaceId, &window);
    if (rc != 0 || window == nullptr) {
        LogE(Fmt("CreateNativeWindowFromSurfaceId 失败: rc=%d", rc));
        return false;
    }
    g_window = window;
    LogE(Fmt("OHNativeWindow 创建成功, surfaceId=%llu", static_cast<unsigned long long>(surfaceId)));

    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY) {
        LogE("eglGetDisplay 返回 EGL_NO_DISPLAY");
        return false;
    }
    EGLint major = 0;
    EGLint minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        LogE(Fmt("eglInitialize 失败: 0x%x", eglGetError()));
        return false;
    }
    g_display = display;
    LogE(Fmt("EGL_VERSION=%s", eglQueryString(display, EGL_VERSION) ? eglQueryString(display, EGL_VERSION) : "(null)"));
    LogE(Fmt("EGL_VENDOR=%s", eglQueryString(display, EGL_VENDOR) ? eglQueryString(display, EGL_VENDOR) : "(null)"));
    LogE(Fmt("EGL_CLIENT_APIS=%s",
             eglQueryString(display, EGL_CLIENT_APIS) ? eglQueryString(display, EGL_CLIENT_APIS) : "(null)"));
    const char* exts = eglQueryString(display, EGL_EXTENSIONS);
    LogE(Fmt("EGL_EXTENSIONS=%s", exts ? exts : "(null)"));

    // 优先 GLES3；拿不到再退 GLES2 —— 版本决定 MobileGlues 能不能用
    const EGLint cfg3[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                           EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
                           EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8, EGL_NONE};
    EGLConfig config = nullptr;
    EGLint numConfigs = 0;
    if (!eglChooseConfig(display, cfg3, &config, 1, &numConfigs) || numConfigs < 1) {
        const EGLint cfg2[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
                               EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
                               EGL_DEPTH_SIZE, 16, EGL_NONE};
        if (!eglChooseConfig(display, cfg2, &config, 1, &numConfigs) || numConfigs < 1) {
            LogE(Fmt("eglChooseConfig 失败: 0x%x", eglGetError()));
            return false;
        }
        LogE("使用 GLES2 配置");
    } else {
        LogE("使用 GLES3 配置");
    }

    eglBindAPI(EGL_OPENGL_ES_API);
    g_surface = eglCreateWindowSurface(display, config, reinterpret_cast<EGLNativeWindowType>(window), nullptr);
    if (g_surface == EGL_NO_SURFACE) {
        LogE(Fmt("eglCreateWindowSurface 失败: 0x%x", eglGetError()));
        return false;
    }

    const EGLint ctx3[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_CONTEXT_MINOR_VERSION, 2, EGL_NONE};
    g_context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctx3);
    if (g_context == EGL_NO_CONTEXT) {
        LogE(Fmt("GLES3.2 上下文失败(0x%x)，改用 GLES2", eglGetError()));
        const EGLint ctx2[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
        g_context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctx2);
    }
    if (g_context == EGL_NO_CONTEXT) {
        LogE(Fmt("eglCreateContext 失败: 0x%x", eglGetError()));
        return false;
    }
    if (!eglMakeCurrent(display, g_surface, g_surface, g_context)) {
        LogE(Fmt("eglMakeCurrent 失败: 0x%x", eglGetError()));
        return false;
    }

    LogE(Fmt("GL_VERSION=%s", GlGetStringSafe(GL_VERSION).c_str()));
    LogE(Fmt("GL_RENDERER=%s", GlGetStringSafe(GL_RENDERER).c_str()));
    LogE(Fmt("GL_VENDOR=%s", GlGetStringSafe(GL_VENDOR).c_str()));
    LogE(Fmt("GL_SHADING_LANGUAGE_VERSION=%s", GlGetStringSafe(GL_SHADING_LANGUAGE_VERSION).c_str()));

    const std::string glVersion = GlGetStringSafe(GL_VERSION);
    if (glVersion.rfind("OpenGL ES 3", 0) == 0) {
        GLint numExt = 0;
        glGetIntegerv(GL_NUM_EXTENSIONS, &numExt);
        LogE(Fmt("GL 扩展数量=%d，前 40 个：", numExt));
        std::string extLine;
        for (GLint i = 0; i < numExt && i < 40; ++i) {
            const char* e = reinterpret_cast<const char*>(glGetStringi(GL_EXTENSIONS, static_cast<GLuint>(i)));
            extLine += e ? e : "?";
            extLine += ' ';
        }
        LogE(extLine.empty() ? "(空)" : extLine);
    } else {
        // GLES2 没有 glGetStringi，只能拿整串
        LogE(Fmt("GL_EXTENSIONS=%s", GlGetStringSafe(GL_EXTENSIONS).c_str()));
    }

    EGLint w = 0;
    EGLint h = 0;
    eglQuerySurface(display, g_surface, EGL_WIDTH, &w);
    eglQuerySurface(display, g_surface, EGL_HEIGHT, &h);
    g_surfaceWidth.store(w > 0 ? w : 1280);
    g_surfaceHeight.store(h > 0 ? h : 720);
    LogE(Fmt("surface 尺寸=%dx%d", w, h));

    // 真正上一帧：连续清屏 + swap，证明「游戏能画到鸿蒙窗口上」
    g_glRunning.store(true);
    g_glThread = std::thread([]() {
        int frames = 0;
        auto t0 = std::chrono::steady_clock::now();
        while (g_glRunning.load()) {
            float phase = static_cast<float>(frames % 240) / 240.0f;
            glViewport(0, 0, g_surfaceWidth.load(), g_surfaceHeight.load());
            glClearColor(0.10f + 0.55f * phase, 0.20f, 0.75f - 0.55f * phase, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);
            eglSwapBuffers(g_display, g_surface);
            ++frames;

            auto now = std::chrono::steady_clock::now();
            double elapsed = std::chrono::duration<double>(now - t0).count();
            if (elapsed >= 2.0) {
                LogE(Fmt("渲染中：近 %.1fs 画了 %d 帧，约 %.1f FPS", elapsed, frames, frames / elapsed));
                frames = 0;
                t0 = now;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
        LogE("GL 渲染线程退出");
    });
    return true;
}

void StopGl()
{
    if (!g_glRunning.exchange(false)) {
        return;
    }
    if (g_glThread.joinable()) {
        g_glThread.join();
    }
    if (g_display != EGL_NO_DISPLAY) {
        eglMakeCurrent(g_display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (g_context != EGL_NO_CONTEXT) {
            eglDestroyContext(g_display, g_context);
            g_context = EGL_NO_CONTEXT;
        }
        if (g_surface != EGL_NO_SURFACE) {
            eglDestroySurface(g_display, g_surface);
            g_surface = EGL_NO_SURFACE;
        }
        eglTerminate(g_display);
        g_display = EGL_NO_DISPLAY;
    }
    if (g_window) {
        OH_NativeWindow_DestroyNativeWindow(g_window);
        g_window = nullptr;
    }
}

// ── 5. 整套游戏运行时链路：libglfw（窗口层） + gl4es（GL 翻译层）──
std::string ThisModuleDir()
{
    Dl_info info {};
    if (::dladdr(reinterpret_cast<void*>(&ThisModuleDir), &info) == 0 || info.dli_fname == nullptr) {
        return std::string();
    }
    const std::string full(info.dli_fname);
    const auto slash = full.find_last_of('/');
    return slash == std::string::npos ? std::string() : full.substr(0, slash);
}

std::atomic<bool> g_stackRunning{false};
std::thread g_stackThread;

bool StartGameStack(uint64_t surfaceId, std::string* report)
{
    const std::string dir = ThisModuleDir();
    const std::string glfwPath = dir + "/libglfw.so";
    void* glfw = ::dlopen(glfwPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!glfw) {
        glfw = ::dlopen("libglfw.so", RTLD_NOW | RTLD_GLOBAL);
    }
    if (!glfw) {
        *report += "dlopen libglfw.so 失败: " + std::string(::dlerror() ? ::dlerror() : "?") + "\n";
        return false;
    }
    *report += "libglfw 已加载: " + glfwPath + "\n";

    auto setSurface = reinterpret_cast<void (*)(uint64_t)>(::dlsym(glfw, "bb_glfw_set_surface_id"));
    auto setHint = reinterpret_cast<void (*)(int, int)>(::dlsym(glfw, "bb_glfw_set_window_size_hint"));
    auto init = reinterpret_cast<int (*)()>(::dlsym(glfw, "glfwInit"));
    auto defaults = reinterpret_cast<void (*)()>(::dlsym(glfw, "glfwDefaultWindowHints"));
    auto hint = reinterpret_cast<void (*)(int, int)>(::dlsym(glfw, "glfwWindowHint"));
    auto createWindow = reinterpret_cast<void* (*)(int, int, const char*, void*, void*)>(::dlsym(glfw, "glfwCreateWindow"));
    auto makeCurrent = reinterpret_cast<void (*)(void*)>(::dlsym(glfw, "glfwMakeContextCurrent"));
    auto swapBuffers = reinterpret_cast<void (*)(void*)>(::dlsym(glfw, "glfwSwapBuffers"));
    auto getErr = reinterpret_cast<int (*)(const char**)>(::dlsym(glfw, "glfwGetError"));

    if (!setSurface || !init || !createWindow || !makeCurrent || !swapBuffers) {
        *report += "libglfw 缺少必要符号（版本不匹配？）\n";
        return false;
    }

    setSurface(surfaceId);
    if (setHint) {
        setHint(1280, 720);
    }
    if (!init()) {
        *report += "glfwInit 失败\n";
        return false;
    }
    if (defaults) {
        defaults();
    }
    if (hint) {
        hint(0x00022001, 0x00030002);  // CLIENT_API = OPENGL_ES
        hint(0x00022002, 2);           // 版本 2.0（gl4es 只到 GL 2.1）
    }
    void* window = createWindow(1280, 720, "probe", nullptr, nullptr);
    if (!window) {
        const char* err = nullptr;
        if (getErr) {
            getErr(&err);
        }
        *report += std::string("glfwCreateWindow 失败: ") + (err ? err : "(无错误信息)") + "\n";
        return false;
    }
    makeCurrent(window);
    *report += "glfw 窗口创建成功，EGL 上下文已就绪\n";

    // gl4es：名字都叫 libgl4es.so，直接按符号调用它的 gl*
    const std::string gl4esPath = dir + "/libgl4es.so";
    void* gl = ::dlopen(gl4esPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!gl) {
        gl = ::dlopen("libGL.so.1", RTLD_NOW | RTLD_GLOBAL);
    }
    if (!gl) {
        *report += "dlopen libgl4es.so 失败（图形翻译层没打进包里？）\n";
        return false;
    }
    auto glGetString = reinterpret_cast<const unsigned char* (*)(unsigned)>(::dlsym(gl, "glGetString"));
    auto glClearColor = reinterpret_cast<void (*)(float, float, float, float)>(::dlsym(gl, "glClearColor"));
    auto glClear = reinterpret_cast<void (*)(unsigned)>(::dlsym(gl, "glClear"));
    auto glViewport = reinterpret_cast<void (*)(int, int, int, int)>(::dlsym(gl, "glViewport"));
    if (!glGetString || !glClearColor || !glClear) {
        *report += "libgl4es 缺少 glGetString/glClear，导出不正常\n";
        return false;
    }

    // gl4es 编译时关掉了自动构造初始化（NO_INIT_CONSTRUCTOR），必须在上下文就绪后显式初始化，
    // 否则第一次 glGetString 就会因为内部状态为空而段错误（实测 SIGSEGV @0x1828）。
    if (auto glInit = reinterpret_cast<void (*)()>(::dlsym(gl, "initialize_gl4es"))) {
        glInit();
    }

    const unsigned char* version = glGetString(0x1F02);   // GL_VERSION
    const unsigned char* renderer = glGetString(0x1F01);  // GL_RENDERER
    *report += std::string("gl4es GL_VERSION=") + (version ? reinterpret_cast<const char*>(version) : "(null)") + "\n";
    *report += std::string("gl4es GL_RENDERER=") + (renderer ? reinterpret_cast<const char*>(renderer) : "(null)") + "\n";

    g_stackRunning.store(true);
    g_stackThread = std::thread([glClearColor, glClear, swapBuffers, window, glViewport]() {
        int frames = 0;
        while (g_stackRunning.load()) {
            if (glViewport) {
                glViewport(0, 0, 1280, 720);
            }
            const float phase = static_cast<float>(frames % 180) / 180.0f;
            glClearColor(0.9f - 0.7f * phase, 0.35f, 0.15f + 0.6f * phase, 1.0f);
            glClear(0x00004000);  // GL_COLOR_BUFFER_BIT
            swapBuffers(window);
            ++frames;
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
    });
    *report += "已开始通过 gl4es 连续渲染（屏幕应出现流动色块）\n";
    return true;
}

void StopGameStack()
{
    if (g_stackRunning.exchange(false) && g_stackThread.joinable()) {
        g_stackThread.join();
    }
}

// ── 6. MobileGlues 通道：用它的 egl* 自建上下文并清屏 ─────────
std::atomic<bool> g_mgRunning{false};
std::thread g_mgThread;

bool StartMobileGlues(uint64_t surfaceId, std::string* report)
{
    const std::string dir = ThisModuleDir();
    const std::string path = dir + "/libmobileglues.so";
    void* lib = ::dlopen(path.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!lib) {
        lib = ::dlopen("libmobileglues.so", RTLD_NOW | RTLD_GLOBAL);
    }
    if (!lib) {
        *report += "dlopen libmobileglues.so 失败: " + std::string(::dlerror() ? ::dlerror() : "?") + "\n";
        return false;
    }
    *report += "libmobileglues 已加载: " + path + "\n";

    auto eglGetDisplay = reinterpret_cast<void* (*)(void*)>(::dlsym(lib, "eglGetDisplay"));
    auto eglInitialize = reinterpret_cast<int (*)(void*, int*, int*)>(::dlsym(lib, "eglInitialize"));
    auto eglChooseConfig = reinterpret_cast<int (*)(void*, const int*, void**, int, int*)>(::dlsym(lib, "eglChooseConfig"));
    auto eglCreateWindowSurface = reinterpret_cast<void* (*)(void*, void*, void*, const int*)>(::dlsym(lib, "eglCreateWindowSurface"));
    auto eglCreateContext = reinterpret_cast<void* (*)(void*, void*, void*, const int*)>(::dlsym(lib, "eglCreateContext"));
    auto eglMakeCurrent = reinterpret_cast<int (*)(void*, void*, void*, void*)>(::dlsym(lib, "eglMakeCurrent"));
    auto eglSwapBuffers = reinterpret_cast<int (*)(void*, void*)>(::dlsym(lib, "eglSwapBuffers"));
    auto eglQueryString = reinterpret_cast<const char* (*)(void*, int)>(::dlsym(lib, "eglQueryString"));
    auto glGetString = reinterpret_cast<const unsigned char* (*)(unsigned)>(::dlsym(lib, "glGetString"));
    auto glClearColor = reinterpret_cast<void (*)(float, float, float, float)>(::dlsym(lib, "glClearColor"));
    auto glClear = reinterpret_cast<void (*)(unsigned)>(::dlsym(lib, "glClear"));
    auto glViewport = reinterpret_cast<void (*)(int, int, int, int)>(::dlsym(lib, "glViewport"));

    if (!eglGetDisplay || !eglInitialize || !eglChooseConfig || !eglCreateContext || !eglMakeCurrent
        || !glClearColor || !glClear) {
        *report += "libmobileglues 缺少必要的 egl*/gl* 符号\n";
        return false;
    }

    OHNativeWindow* window = nullptr;
    const int32_t rc = OH_NativeWindow_CreateNativeWindowFromSurfaceId(surfaceId, &window);
    if (rc != 0 || window == nullptr) {
        *report += "CreateNativeWindowFromSurfaceId 失败\n";
        return false;
    }

    void* display = eglGetDisplay(reinterpret_cast<void*>(EGL_DEFAULT_DISPLAY));
    if (!display) {
        *report += "mg eglGetDisplay 返回空\n";
        return false;
    }
    int major = 0;
    int minor = 0;
    if (!eglInitialize(display, &major, &minor)) {
        *report += "mg eglInitialize 失败\n";
        return false;
    }
    if (eglQueryString) {
        const char* ver = eglQueryString(display, 0x3054);  // EGL_VERSION
        *report += std::string("mg EGL_VERSION=") + (ver ? ver : "(null)") + "\n";
    }

    const int cfg[] = {0x3033 /*SURFACE_TYPE*/, 0x4 /*WINDOW_BIT*/, 0x3040 /*RENDERABLE_TYPE*/, 0x40 /*ES3*/,
                       0x3024, 8, 0x3023, 8, 0x3022, 8, 0x3021, 8, 0x3025, 24, 0x3026, 8, 0x3038 /*NONE*/};
    void* config = nullptr;
    int numConfigs = 0;
    if (!eglChooseConfig(display, cfg, &config, 1, &numConfigs) || numConfigs < 1) {
        *report += "mg eglChooseConfig 失败\n";
        return false;
    }

    void* surface = nullptr;
    if (eglCreateWindowSurface) {
        surface = eglCreateWindowSurface(display, config,
                                         reinterpret_cast<void*>(window), nullptr);
        if (!surface) {
            *report += "mg eglCreateWindowSurface 失败（surface 交接有问题？）\n";
        }
    }

    const int ctxAttribs[] = {0x3098 /*CLIENT_VERSION*/, 3, 0x3038};
    void* context = eglCreateContext(display, config, nullptr, ctxAttribs);
    if (!context) {
        *report += "mg eglCreateContext 失败\n";
        return false;
    }
    if (!eglMakeCurrent(display, surface, surface, context)) {
        *report += "mg eglMakeCurrent 失败\n";
        return false;
    }

    if (glGetString) {
        const unsigned char* version = glGetString(0x1F02);
        const unsigned char* renderer = glGetString(0x1F01);
        *report += std::string("mg GL_VERSION=") + (version ? reinterpret_cast<const char*>(version) : "(null)") + "\n";
        *report += std::string("mg GL_RENDERER=") + (renderer ? reinterpret_cast<const char*>(renderer) : "(null)") + "\n";
    }

    g_mgRunning.store(true);
    g_mgThread = std::thread([glClearColor, glClear, glViewport, eglSwapBuffers, display, surface]() {
        int frames = 0;
        while (g_mgRunning.load()) {
            if (glViewport) {
                glViewport(0, 0, 1280, 720);
            }
            const float phase = static_cast<float>(frames % 180) / 180.0f;
            glClearColor(0.15f, 0.85f - 0.6f * phase, 0.35f, 1.0f);
            glClear(0x00004000);
            if (eglSwapBuffers && surface) {
                eglSwapBuffers(display, surface);
            }
            ++frames;
            std::this_thread::sleep_for(std::chrono::milliseconds(16));
        }
    });
    *report += "已通过 MobileGlues 开始渲染（屏幕应出现绿色流动色块）\n";
    return true;
}

void StopMobileGlues()
{
    if (g_mgRunning.exchange(false) && g_mgThread.joinable()) {
        g_mgThread.join();
    }
}

// ── NAPI 绑定 ─────────────────────────────────────────────────
napi_value ToNapi(napi_env env, const std::string& s)
{
    napi_value out = nullptr;
    napi_create_string_utf8(env, s.c_str(), s.size(), &out);
    return out;
}

napi_value NapiRunBasic(napi_env env, napi_callback_info)
{
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    g_report.clear();
    ProbeBasic();
    return ToNapi(env, g_report);
}

napi_value NapiRunMemory(napi_env env, napi_callback_info)
{
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    g_report.clear();
    ProbeMemory();
    return ToNapi(env, g_report);
}

napi_value NapiRunExec(napi_env env, napi_callback_info info)
{
    size_t argc = 1;
    napi_value args[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, args, nullptr, nullptr);

    char dir[1024] = {0};
    size_t len = 0;
    if (argc >= 1) {
        napi_get_value_string_utf8(env, args[0], dir, sizeof(dir) - 1, &len);
    }

    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    g_report.clear();
    ProbeExec(std::string(dir));
    return ToNapi(env, g_report);
}

napi_value NapiStartGl(napi_env env, napi_callback_info info)
{
    size_t argc = 1;
    napi_value args[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, args, nullptr, nullptr);

    char idText[64] = {0};
    size_t len = 0;
    if (argc >= 1) {
        napi_get_value_string_utf8(env, args[0], idText, sizeof(idText) - 1, &len);
    }
    uint64_t surfaceId = strtoull(idText, nullptr, 10);

    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    g_report.clear();
    bool ok = StartGl(surfaceId);
    return ToNapi(env, g_report + (ok ? "" : "GL 启动失败\n"));
}

napi_value NapiStopGl(napi_env env, napi_callback_info)
{
    StopGl();
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    return ToNapi(env, "GL 已停止");
}

napi_value NapiDumpReport(napi_env env, napi_callback_info)
{
    std::lock_guard<std::recursive_mutex> lock(g_mutex);
    return ToNapi(env, g_report);
}

napi_value NapiStartStack(napi_env env, napi_callback_info info)
{
    size_t argc = 1;
    napi_value args[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, args, nullptr, nullptr);
    char idText[64] = {0};
    size_t len = 0;
    if (argc >= 1) {
        napi_get_value_string_utf8(env, args[0], idText, sizeof(idText) - 1, &len);
    }
    const uint64_t surfaceId = strtoull(idText, nullptr, 10);

    // 同一块 surface 不能同时被两套 EGL 上下文使用：先停掉自动跑的 GL 测试\n    StopGl();
    std::string report = "==== 游戏运行时链路（libglfw + gl4es）====\n";
    {
        std::lock_guard<std::recursive_mutex> lock(g_mutex);
        StartGameStack(surfaceId, &report);
        g_report += report;
    }
    return ToNapi(env, report);
}

napi_value NapiStopStack(napi_env env, napi_callback_info)
{
    StopGameStack();
    return ToNapi(env, "游戏运行时链路已停止");
}

napi_value NapiRunJvm(napi_env env, napi_callback_info info)
{
    size_t argc = 2;
    napi_value args[2] = {nullptr};
    napi_get_cb_info(env, info, &argc, args, nullptr, nullptr);
    char jdkRoot[1024] = {0};
    char classPath[2048] = {0};
    size_t len = 0;
    if (argc >= 1) {
        napi_get_value_string_utf8(env, args[0], jdkRoot, sizeof(jdkRoot) - 1, &len);
    }
    if (argc >= 2) {
        napi_get_value_string_utf8(env, args[1], classPath, sizeof(classPath) - 1, &len);
    }

    std::string text = "==== 进程内 JVM ====\n";
    const std::string treeError = bb::harmony::JvmHost::ValidateJdkTree(jdkRoot);
    if (!treeError.empty()) {
        text += "环境不可用: " + treeError + "\n";
        return ToNapi(env, text);
    }
    bb::harmony::JvmHost host;
    bb::harmony::JvmLaunchSpec spec;
    spec.jdkRoot = jdkRoot;
    spec.classPath = classPath;
    spec.mainClass = "bb.probe.JavaProbe";
    spec.appArgs = {"--bench"};
    spec.vmOptions = {"-Djava.security.manager=allow"};
    spec.maxHeapMb = 256;
    const auto rep = host.Start(spec);
    text += "ok=" + std::string(rep.ok ? "1" : "0") + " stage=" + rep.stage + "\n";
    if (!rep.detail.empty()) {
        text += "detail=" + rep.detail + "\n";
    }
    if (rep.ok) {
        text += "java=" + rep.javaVersion + " arch=" + rep.osArch + " vm=" + rep.jvmImpl + "\n";
    }
    host.Stop();
    {
        std::lock_guard<std::recursive_mutex> lock(g_mutex);
        g_report += text;
    }
    return ToNapi(env, text);
}

napi_value NapiStartMobileGlues(napi_env env, napi_callback_info info)
{
    size_t argc = 1;
    napi_value args[1] = {nullptr};
    napi_get_cb_info(env, info, &argc, args, nullptr, nullptr);
    char idText[64] = {0};
    size_t len = 0;
    if (argc >= 1) {
        napi_get_value_string_utf8(env, args[0], idText, sizeof(idText) - 1, &len);
    }
    const uint64_t surfaceId = strtoull(idText, nullptr, 10);

    // 同上：先停掉已有的 GL 渲染线程，避免两个上下文抢同一 surface
    StopGl();
    StopGameStack();
    std::string report = "==== MobileGlues 通道（GL 3.2 翻译层）====\n";
    {
        std::lock_guard<std::recursive_mutex> lock(g_mutex);
        StartMobileGlues(surfaceId, &report);
        g_report += report;
    }
    return ToNapi(env, report);
}

napi_value NapiStopMobileGlues(napi_env env, napi_callback_info)
{
    StopMobileGlues();
    return ToNapi(env, "MobileGlues 通道已停止");
}

napi_value Init(napi_env env, napi_value exports)
{
    napi_property_descriptor desc[] = {
        {"runBasic", nullptr, NapiRunBasic, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"runMemory", nullptr, NapiRunMemory, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"runExec", nullptr, NapiRunExec, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"startGl", nullptr, NapiStartGl, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"stopGl", nullptr, NapiStopGl, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"dumpReport", nullptr, NapiDumpReport, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"startStack", nullptr, NapiStartStack, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"stopStack", nullptr, NapiStopStack, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"runJvm", nullptr, NapiRunJvm, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"startMobileGlues", nullptr, NapiStartMobileGlues, nullptr, nullptr, nullptr, napi_default, nullptr},
        {"stopMobileGlues", nullptr, NapiStopMobileGlues, nullptr, nullptr, nullptr, napi_default, nullptr},
    };
    napi_define_properties(env, exports, sizeof(desc) / sizeof(desc[0]), desc);
    return exports;
}

}  // namespace

static napi_module g_module = {
    .nm_version = 1,
    .nm_flags = 0,
    .nm_filename = nullptr,
    .nm_register_func = Init,
    .nm_modname = "probe",
    .nm_priv = nullptr,
    .reserved = {0},
};

extern "C" __attribute__((constructor)) void RegisterProbeModule()
{
    napi_module_register(&g_module);
}
