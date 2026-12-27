#include "HarmonyJvmHost.h"

#if defined(HARMONY_OS) || defined(ANDROID_OS)

#if defined(ANDROID_OS)
#include <jni.h>
#else
#include "third_party/jni/jni.h"
#endif

#include <dlfcn.h>
#include <dirent.h>
#include <sys/stat.h>
#include <cerrno>
#include <cstring>
#include <cstdio>

namespace bb {
namespace harmony {
namespace {

// 不同 JDK 版本的 libjvm.so 位置不一样，按优先级排一遍
const char* kLibJvmCandidates[] = {
    "lib/server/libjvm.so",              // JDK 9+ （17 / 21 / 25）
    "lib/aarch64/server/libjvm.so",      // 部分移植版 JDK 8
    "jre/lib/aarch64/server/libjvm.so",  // 老 JDK 8 布局
    "jre/lib/server/libjvm.so",
};

bool FileExists(const std::string& path)
{
    struct stat st {};
    return ::stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode);
}

bool DirExists(const std::string& path)
{
    struct stat st {};
    return ::stat(path.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

std::string JoinPath(const std::string& a, const std::string& b)
{
    if (a.empty()) {
        return b;
    }
    if (a.back() == '/') {
        return a + b;
    }
    return a + "/" + b;
}

using CreateJavaVmFn = jint (*)(JavaVM**, void**, void*);

std::string ProbeLibJvm(const std::string& jdkRoot)
{
    for (const char* candidate : kLibJvmCandidates) {
        const std::string path = JoinPath(jdkRoot, candidate);
        if (FileExists(path)) {
            return path;
        }
    }
    return std::string();
}

// ohos 版 OpenJDK 的 libjvm.so 没有 RUNPATH，它依赖的 libcxxabi_shim.so / libc++_shared.so
// 必须提前预加载成 RTLD_GLOBAL，否则 dlopen 会以 "cannot locate symbol" 失败。
// 这两个库就在 JDK 自己的 lib/ 里（实测 jdk17-ohos 包内带），优先用 JDK 自带的那份。
//
// 安卓同样有这个问题，而且更明显：JVM 内部会 dlopen("libnet.so") / ("libnio.so")
// 这类**只有文件名**的库（DT_NEEDED 也是裸名），linker 不会去 JDK 的 lib 目录找。
// 真机实测的报错是：
//   libnio.so: dlopen failed: library "libnet.so" not found
// 所以这里把 JDK lib 目录下的 .so 全部以 RTLD_GLOBAL 预加载一遍，
// 让后面对裸名的 dlopen 直接命中已加载的库。
void PreloadJdkRuntimeLibs(const std::string& jdkRoot)
{
    static const char* kPreload[] = {
        "lib/libcxxabi_shim.so",
        "lib/libc++_shared.so",
    };
    for (const char* rel : kPreload) {
        const std::string path = JoinPath(jdkRoot, rel);
        if (!FileExists(path)) {
            continue;
        }
        ::dlopen(path.c_str(), RTLD_NOW | RTLD_GLOBAL);
    }

#if defined(ANDROID_OS)
    // 收集 <jdk>/lib 与 <jdk>/lib/server 下的 .so（跳过 libjvm 本身，它单独加载）
    std::vector<std::string> pending;
    const char* kLibDirs[] = {"lib", "lib/server", "lib/aarch64"};
    for (const char* relDir : kLibDirs) {
        const std::string dir = JoinPath(jdkRoot, relDir);
        DIR* handle = ::opendir(dir.c_str());
        if (handle == nullptr) {
            continue;
        }
        struct dirent* entry = nullptr;
        while ((entry = ::readdir(handle)) != nullptr) {
            const std::string name = entry->d_name;
            if (name.size() < 4 || name.compare(name.size() - 3, 3, ".so") != 0) {
                continue;
            }
            if (name == "libjvm.so") {
                continue;
            }
            const std::string path = JoinPath(dir, name);
            if (FileExists(path)) {
                pending.push_back(path);
            }
        }
        ::closedir(handle);
    }

    // 库之间有互相依赖（libnio → libnet），一轮可能因为依赖还没加载而失败，
    // 多跑几轮直到没有新增成功项
    std::vector<bool> loaded(pending.size(), false);
    for (int pass = 0; pass < 4; ++pass) {
        bool progressed = false;
        for (size_t i = 0; i < pending.size(); ++i) {
            if (loaded[i]) {
                continue;
            }
            if (::dlopen(pending[i].c_str(), RTLD_LAZY | RTLD_GLOBAL) != nullptr) {
                loaded[i] = true;
                progressed = true;
            }
        }
        if (!progressed) {
            break;
        }
    }
#endif
}

}  // namespace

JvmHost::~JvmHost()
{
    Stop();
    if (m_libHandle != nullptr) {
        ::dlclose(m_libHandle);
        m_libHandle = nullptr;
    }
}

bool JvmHost::IsSupported()
{
    return true;
}

std::string JvmHost::ValidateJdkTree(const std::string& jdkRoot)
{
    if (jdkRoot.empty()) {
        return "JDK 目录为空";
    }
    if (!DirExists(jdkRoot)) {
        return "JDK 目录不存在: " + jdkRoot;
    }
    if (ProbeLibJvm(jdkRoot).empty()) {
        return "JDK 目录里找不到 libjvm.so（可能是安卓/桌面的包，或是没解压完整）: " + jdkRoot;
    }
    // JDK 9+ 用 lib/modules 存类库，缺失时 JVM 起来也会立刻失败。
    // JDK 8 的老布局有两种：完整 JDK 是 jre/lib/rt.jar，安卓上常见的
    // "JRE 直接当根目录"的包则是 lib/rt.jar —— 两种都要认。
    if (!FileExists(JoinPath(jdkRoot, "lib/modules"))) {
        const bool hasJdk8RtJar = FileExists(JoinPath(jdkRoot, "jre/lib/rt.jar"))
                                  || FileExists(JoinPath(jdkRoot, "lib/rt.jar"));
        if (!hasJdk8RtJar) {
            return "JDK 目录缺少 lib/modules 或 lib/rt.jar，类库不完整: " + jdkRoot;
        }
    }
    return std::string();
}

JvmHostReport JvmHost::Start(const JvmLaunchSpec& spec)
{
    JvmHostReport report;

    if (m_vm != nullptr) {
        report.stage = "create";
        report.detail = "已经有一个 JVM 在运行，不能重复创建（一个进程只能有一个 JVM）";
        return report;
    }

    // ── 1. 定位并加载 libjvm.so ──
    report.stage = "locate";
    const std::string libjvm = ProbeLibJvm(spec.jdkRoot);
    if (libjvm.empty()) {
        report.detail = "找不到 libjvm.so: " + spec.jdkRoot;
        return report;
    }

    report.stage = "dlopen";
    // 先把 JDK 自带的 libcxxabi_shim / libc++_shared 预加载进全局符号表（libjvm 没有 RUNPATH）
    PreloadJdkRuntimeLibs(spec.jdkRoot);
    ::dlerror();
    // RTLD_GLOBAL: libjava / 各类 native 库要靠它解析符号
    void* handle = ::dlopen(libjvm.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (handle == nullptr) {
        const char* err = ::dlerror();
        report.detail = std::string("dlopen 失败: ") + (err ? err : "unknown") + " <- " + libjvm;
        return report;
    }
    m_libHandle = handle;

#if defined(ANDROID_OS)
    // 安卓必须在 libjvm 加载**之后**再预加载 JDK 内部库：libjava / libnet 的
    // DT_NEEDED 里有 libjvm.so，libjvm 没在进程里之前它们根本加载不了。
    // 这一步做完，JVM 之后再 dlopen("libnet.so") 这类裸名就能命中已加载的库。
    PreloadJdkRuntimeLibs(spec.jdkRoot);
#endif

    report.stage = "dlsym";
    ::dlerror();
    auto createVm = reinterpret_cast<CreateJavaVmFn>(::dlsym(handle, "JNI_CreateJavaVM"));
    if (createVm == nullptr) {
        const char* err = ::dlerror();
        report.detail = std::string("libjvm.so 里没有 JNI_CreateJavaVM: ") + (err ? err : "unknown");
        return report;
    }

    // ── 2. 组装 JVM 参数 ──
    // 注意：这些字符串必须活到 JVM 创建完成，所以放在本函数的 vector 里
    std::vector<std::string> optionStore;
    optionStore.reserve(8 + spec.vmOptions.size());
    optionStore.push_back("-Djava.home=" + spec.jdkRoot);
    if (!spec.classPath.empty()) {
        optionStore.push_back("-Djava.class.path=" + spec.classPath);
    }
    if (!spec.nativesDir.empty()) {
        optionStore.push_back("-Djava.library.path=" + spec.nativesDir);
        optionStore.push_back("-Dorg.lwjgl.librarypath=" + spec.nativesDir);
    }
    // 调用方自己给了 -Xmx 就不要再塞一个：重复的堆参数会让 JVM 取第一个，反而覆盖实例设置
    bool hasHeapOption = false;
    for (const std::string& opt : spec.vmOptions) {
        if (opt.rfind("-Xmx", 0) == 0 || opt.rfind("-Xms", 0) == 0) {
            hasHeapOption = true;
            break;
        }
    }
    if (!hasHeapOption) {
        optionStore.push_back("-Xmx" + std::to_string(spec.maxHeapMb <= 0 ? 1024 : spec.maxHeapMb) + "m");
    }
    // 鸿蒙上文件编码与桌面不同，显式声明，避免中文路径/名称乱码
    optionStore.push_back("-Dfile.encoding=UTF-8");
    optionStore.push_back("-Dsun.jnu.encoding=UTF-8");
    for (const std::string& opt : spec.vmOptions) {
        if (!opt.empty()) {
            optionStore.push_back(opt);
        }
    }

    std::vector<JavaVMOption> options(optionStore.size());
    for (size_t i = 0; i < optionStore.size(); ++i) {
        options[i].optionString = const_cast<char*>(optionStore[i].c_str());
        options[i].extraInfo = nullptr;
    }

    JavaVMInitArgs vmArgs {};
    vmArgs.version = JNI_VERSION_1_6;  // JDK 8 起的实现都接受 1.6
    vmArgs.nOptions = static_cast<jint>(options.size());
    vmArgs.options = options.data();
    vmArgs.ignoreUnrecognized = spec.ignoreUnrecognizedOptions ? JNI_TRUE : JNI_FALSE;

    // ── 3. 建虚拟机（这一步会跑 JIT，最可能失败的地方）──
    report.stage = "create";
    JavaVM* vm = nullptr;
    JNIEnv* env = nullptr;
    const jint rc = createVm(&vm, reinterpret_cast<void**>(&env), &vmArgs);
    if (rc != JNI_OK || vm == nullptr) {
        report.detail = "JNI_CreateJavaVM 失败，返回码 " + std::to_string(rc) +
                        "（-4=版本不支持 -5=内存不足 -6=线程创建失败 -2/-3=参数或运行时错误）";
        return report;
    }
    m_vm = vm;
    m_env = env;

    // 虚拟机已建好：先通知界面切成「运行中」，再进 main（MC 的 main 会跑到游戏退出才返回）
    if (spec.onJvmCreated) {
        spec.onJvmCreated();
    }

    // ── 4. 跑主类 ──
    report.stage = "main";
    if (spec.mainClass.empty()) {
        report.detail = "没有指定主类";
        return report;
    }

    // JNI 的 FindClass 要的是斜杠形式（bb/probe/Main），调用方习惯写点号（bb.probe.Main），
    // 这里统一转换。测试里就是漏了这一步，导致「JVM 起来了但找不到主类」。
    std::string jniClassName = spec.mainClass;
    for (char& ch : jniClassName) {
        if (ch == '.') {
            ch = '/';
        }
    }

    jclass mainClazz = env->FindClass(jniClassName.c_str());
    if (mainClazz == nullptr) {
        // 把 JVM 的原话打到 stderr（会落到游戏的 jvm_stderr.log），
        // 里面有 ClassNotFoundException 的完整类名与加载器信息
        env->ExceptionDescribe();
        env->ExceptionClear();
        report.detail = "找不到主类（classpath 不对？）: " + spec.mainClass;
        return report;
    }

    jmethodID mainMethod = env->GetStaticMethodID(mainClazz, "main", "([Ljava/lang/String;)V");
    if (mainMethod == nullptr) {
        env->ExceptionClear();
        report.detail = "主类里没有 public static void main(String[]): " + spec.mainClass;
        return report;
    }

    jclass stringClass = env->FindClass("java/lang/String");
    jobjectArray args = env->NewObjectArray(static_cast<jsize>(spec.appArgs.size()), stringClass, nullptr);
    if (args == nullptr) {
        report.detail = "构造 main 参数数组失败（内存不足？）";
        return report;
    }
    for (size_t i = 0; i < spec.appArgs.size(); ++i) {
        jstring item = env->NewStringUTF(spec.appArgs[i].c_str());
        if (item == nullptr) {
            report.detail = "构造第 " + std::to_string(i) + " 个 main 参数失败";
            return report;
        }
        env->SetObjectArrayElement(args, static_cast<jsize>(i), item);
        env->DeleteLocalRef(item);
    }

    env->CallStaticVoidMethod(mainClazz, mainMethod, args);
    if (env->ExceptionCheck() == JNI_TRUE) {
        env->ExceptionDescribe();
        env->ExceptionClear();
        report.detail = "主类 main 抛异常（具体见游戏日志）";
        return report;
    }

    // ── 5. 收尾：把关键属性记下来，方便日志核对 ──
    report.stage = "ok";
    report.ok = true;
    report.javaVersion = GetSystemProperty("java.version");
    report.osArch = GetSystemProperty("os.arch");
    report.jvmImpl = GetSystemProperty("java.vm.name");
    return report;
}

JvmHostReport JvmHost::Probe(const std::string& jdkRoot)
{
    JvmHostReport report;
    if (m_vm != nullptr) {
        report.stage = "create";
        report.detail = "已经有 JVM 在运行，不能再建一个做自检（一个进程只能有一个 JVM）";
        return report;
    }

    JvmLaunchSpec spec;
    spec.jdkRoot = jdkRoot;
    spec.maxHeapMb = 64;  // 自检不需要游戏那套堆

    // 不指定主类：Start() 把虚拟机建好后就停在「没有指定主类」，正好当探针用，
    // 不必再复制一份 dlopen / JNI_CreateJavaVM 的代码
    report = Start(spec);
    if (m_vm == nullptr) {
        return report;  // 起不来：report 里已经写清失败在哪一步
    }

    report.javaVersion = GetSystemProperty("java.version");
    report.osArch = GetSystemProperty("os.arch");
    report.jvmImpl = GetSystemProperty("java.vm.name");
    if (!report.javaVersion.empty()) {
        report.ok = true;
        report.stage = "probe-ok";
        report.detail.clear();
    }

    Stop();
    return report;
}

void JvmHost::Stop()
{
    if (m_vm == nullptr) {
        return;
    }
    auto vm = reinterpret_cast<JavaVM*>(m_vm);
    vm->DestroyJavaVM();
    m_vm = nullptr;
    m_env = nullptr;
}

void JvmHost::RequestExit()
{
    if (m_env == nullptr) {
        return;
    }
    auto env = reinterpret_cast<JNIEnv*>(m_env);
    jclass systemClass = env->FindClass("java/lang/System");
    if (systemClass == nullptr) {
        env->ExceptionClear();
        return;
    }
    jmethodID exitMethod = env->GetStaticMethodID(systemClass, "exit", "(I)V");
    if (exitMethod == nullptr) {
        env->ExceptionClear();
        return;
    }
    env->CallStaticVoidMethod(systemClass, exitMethod, static_cast<jint>(0));
    if (env->ExceptionCheck() == JNI_TRUE) {
        env->ExceptionClear();
    }
}

JvmHostReport JvmHost::RunClass(const std::string& classPath, const std::string& mainClass,
                                const std::vector<std::string>& args)
{
    JvmHostReport report;
    report.stage = "run-class";

    if (m_env == nullptr) {
        report.detail = "JVM 还没建好，不能执行类";
        return report;
    }
    auto env = reinterpret_cast<JNIEnv*>(m_env);
    const auto fail = [&report, env](const char* where) {
        if (env->ExceptionCheck() == JNI_TRUE) {
            env->ExceptionDescribe();
            env->ExceptionClear();
        }
        report.detail = std::string("JNI 调用失败: ") + where;
        return report;
    };

    // ── 1. classpath → java.net.URL[] ──
    std::vector<std::string> entries;
    {
        std::string::size_type start = 0;
        while (start <= classPath.size()) {
            const std::string::size_type sep = classPath.find(':', start);
            const std::string piece =
                classPath.substr(start, sep == std::string::npos ? std::string::npos : sep - start);
            if (!piece.empty()) {
                entries.push_back(piece);
            }
            if (sep == std::string::npos) {
                break;
            }
            start = sep + 1;
        }
    }
    if (entries.empty()) {
        report.detail = "classpath 为空";
        return report;
    }

    jclass urlClass = env->FindClass("java/net/URL");
    jclass fileClass = env->FindClass("java/io/File");
    jclass uriClass = env->FindClass("java/net/URI");
    if (!urlClass || !fileClass || !uriClass) {
        return fail("FindClass(URL/File/URI)");
    }
    jmethodID fileCtor = env->GetMethodID(fileClass, "<init>", "(Ljava/lang/String;)V");
    jmethodID toUri = env->GetMethodID(fileClass, "toURI", "()Ljava/net/URI;");
    jmethodID toUrl = env->GetMethodID(uriClass, "toURL", "()Ljava/net/URL;");
    if (!fileCtor || !toUri || !toUrl) {
        return fail("GetMethodID(File/URI)");
    }

    jobjectArray urls = env->NewObjectArray(static_cast<jsize>(entries.size()), urlClass, nullptr);
    if (!urls) {
        return fail("NewObjectArray(URL)");
    }
    for (size_t i = 0; i < entries.size(); ++i) {
        jstring path = env->NewStringUTF(entries[i].c_str());
        jobject file = env->NewObject(fileClass, fileCtor, path);
        jobject uri = file ? env->CallObjectMethod(file, toUri) : nullptr;
        jobject url = uri ? env->CallObjectMethod(uri, toUrl) : nullptr;
        if (path) {
            env->DeleteLocalRef(path);
        }
        if (file) {
            env->DeleteLocalRef(file);
        }
        if (uri) {
            env->DeleteLocalRef(uri);
        }
        if (!url) {
            return fail("File.toURI().toURL()");
        }
        env->SetObjectArrayElement(urls, static_cast<jsize>(i), url);
        env->DeleteLocalRef(url);
    }

    // ── 2. 独立的 URLClassLoader（parent 为空：只看这份 classpath）──
    jclass loaderClass = env->FindClass("java/net/URLClassLoader");
    if (!loaderClass) {
        return fail("FindClass(URLClassLoader)");
    }
    jmethodID loaderCtor = env->GetMethodID(loaderClass, "<init>", "([Ljava/net/URL;Ljava/lang/ClassLoader;)V");
    jmethodID loadClass = env->GetMethodID(loaderClass, "loadClass", "(Ljava/lang/String;Z)Ljava/lang/Class;");
    if (!loaderCtor || !loadClass) {
        return fail("GetMethodID(URLClassLoader)");
    }
    // 父加载器必须给「系统类加载器」：传 null 只挂在 bootstrap 上，
    // java.sql / java.desktop 这些平台模块的类会找不到（实测报 java.sql.Time 缺失）
    jobject parentLoader = nullptr;
    {
        jclass classLoaderClass = env->FindClass("java/lang/ClassLoader");
        if (classLoaderClass != nullptr) {
            jmethodID getSystem = env->GetStaticMethodID(classLoaderClass, "getSystemClassLoader",
                                                         "()Ljava/lang/ClassLoader;");
            if (getSystem != nullptr) {
                parentLoader = env->CallStaticObjectMethod(classLoaderClass, getSystem);
            }
            env->DeleteLocalRef(classLoaderClass);
        }
        if (env->ExceptionCheck() == JNI_TRUE) {
            env->ExceptionClear();
        }
    }
    jobject loader = env->NewObject(loaderClass, loaderCtor, urls, parentLoader);
    if (parentLoader != nullptr) {
        env->DeleteLocalRef(parentLoader);
    }
    if (!loader) {
        return fail("new URLClassLoader");
    }

    std::string binaryName = mainClass;
    for (char& ch : binaryName) {
        if (ch == '/') {
            ch = '.';
        }
    }
    jstring jname = env->NewStringUTF(binaryName.c_str());
    auto clazz = env->CallObjectMethod(loader, loadClass, jname, JNI_FALSE);
    env->DeleteLocalRef(jname);
    if (!clazz) {
        // 取 Java 异常自己的话（ClassNotFoundException 的 message 里带着真正的类名与路径），
        // 直接放进报告里，省得还要去翻 stderr
        std::string reason;
        if (env->ExceptionCheck() == JNI_TRUE) {
            jthrowable throwable = env->ExceptionOccurred();
            env->ExceptionClear();
            jclass throwableClass = env->FindClass("java/lang/Throwable");
            if (throwableClass != nullptr && throwable != nullptr) {
                jmethodID toString = env->GetMethodID(throwableClass, "toString",
                                                      "()Ljava/lang/String;");
                if (toString != nullptr) {
                    auto text = static_cast<jstring>(
                        env->CallObjectMethod(throwable, toString));
                    if (text != nullptr) {
                        const char* chars = env->GetStringUTFChars(text, nullptr);
                        if (chars != nullptr) {
                            reason = chars;
                            env->ReleaseStringUTFChars(text, chars);
                        }
                        env->DeleteLocalRef(text);
                    }
                }
                env->DeleteLocalRef(throwableClass);
            }
            if (throwable != nullptr) {
                env->DeleteLocalRef(throwable);
            }
        }
        report.detail = "classpath 里找不到主类: " + mainClass;
        if (!reason.empty()) {
            report.detail += "（" + reason + "）";
        }
        return report;
    }

    // ── 3. getMethod("main", String[].class) ──
    jclass classClass = env->FindClass("java/lang/Class");
    jclass stringArrayClass = env->FindClass("[Ljava/lang/String;");
    jmethodID getMethod = env->GetMethodID(classClass, "getMethod",
                                           "(Ljava/lang/String;[Ljava/lang/Class;)Ljava/lang/reflect/Method;");
    if (!classClass || !stringArrayClass || !getMethod) {
        return fail("GetMethodID(Class.getMethod)");
    }
    jobjectArray paramTypes = env->NewObjectArray(1, classClass, stringArrayClass);
    jstring jmain = env->NewStringUTF("main");
    auto method = env->CallObjectMethod(clazz, getMethod, jmain, paramTypes);
    env->DeleteLocalRef(jmain);
    if (!method) {
        if (env->ExceptionCheck() == JNI_TRUE) {
            env->ExceptionDescribe();
            env->ExceptionClear();
        }
        report.detail = "主类没有 public static void main(String[]): " + mainClass;
        return report;
    }

    // ── 4. 参数与反射调用 ──
    jclass stringClass = env->FindClass("java/lang/String");
    jobjectArray argv = env->NewObjectArray(static_cast<jsize>(args.size()), stringClass, nullptr);
    for (size_t i = 0; i < args.size(); ++i) {
        jstring item = env->NewStringUTF(args[i].c_str());
        env->SetObjectArrayElement(argv, static_cast<jsize>(i), item);
        env->DeleteLocalRef(item);
    }
    jclass objectClass = env->FindClass("java/lang/Object");
    jobjectArray invokeArgs = env->NewObjectArray(1, objectClass, argv);
    jclass methodClass = env->FindClass("java/lang/reflect/Method");
    jmethodID invoke = env->GetMethodID(methodClass, "invoke",
                                        "(Ljava/lang/Object;[Ljava/lang/Object;)Ljava/lang/Object;");
    if (!stringClass || !objectClass || !methodClass || !invoke) {
        return fail("GetMethodID(Method.invoke)");
    }
    env->CallObjectMethod(method, invoke, nullptr, invokeArgs);


    if (env->ExceptionCheck() == JNI_TRUE) {
        // 退出拦截器抛出的 BlockedExit 属于「正常结束」，不当失败。
        // 注意反射调用会把真实异常包在 InvocationTargetException 里，要拆开看。
        jthrowable throwable = env->ExceptionOccurred();
        env->ExceptionClear();

        std::string thrownName;
        jmethodID getName = env->GetMethodID(classClass, "getName", "()Ljava/lang/String;");
        jclass throwableClass = env->FindClass("java/lang/Throwable");
        jmethodID getCause = throwableClass ? env->GetMethodID(throwableClass, "getCause", "()Ljava/lang/Throwable;")
                                            : nullptr;

        jobject current = throwable;
        for (int depth = 0; current != nullptr && depth < 4; ++depth) {
            jclass currentClass = env->GetObjectClass(current);
            std::string currentName;
            if (getName && currentClass) {
                auto nameObj = static_cast<jstring>(env->CallObjectMethod(currentClass, getName));
                if (nameObj) {
                    const char* chars = env->GetStringUTFChars(nameObj, nullptr);
                    if (chars) {
                        currentName = chars;
                        env->ReleaseStringUTFChars(nameObj, chars);
                    }
                    env->DeleteLocalRef(nameObj);
                }
            }
            if (current != throwable) {
                env->DeleteLocalRef(current);
            }
            if (currentClass) {
                env->DeleteLocalRef(currentClass);
            }

            thrownName = currentName;
            if (currentName == "bb.launcher.GameBootstrap$BlockedExit") {
                report.stage = "ok";
                report.ok = true;
                if (throwable) {
                    env->DeleteLocalRef(throwable);
                }
                return report;
            }
            if (currentName != "java.lang.reflect.InvocationTargetException" || !getCause) {
                break;
            }
            current = env->CallObjectMethod(throwable, getCause);
        }
        std::string extra;
        if (throwable != nullptr) {
            // 取最内层异常（InvocationTargetException 包着真实异常）的 toString，
            // 里面通常带着人话原因（找不到资源 / 没有图形上下文 / 缺库 …）
            jobject deepest = throwable;
            if (getCause != nullptr) {
                for (int depth = 0; depth < 4; ++depth) {
                    jobject cause = env->CallObjectMethod(deepest, getCause);
                    if (cause == nullptr) {
                        break;
                    }
                    if (deepest != throwable) {
                        env->DeleteLocalRef(deepest);
                    }
                    deepest = cause;
                }
            }
            jmethodID toString = env->GetMethodID(throwableClass, "toString",
                                                  "()Ljava/lang/String;");
            if (toString != nullptr && deepest != nullptr) {
                auto text = static_cast<jstring>(env->CallObjectMethod(deepest, toString));
                if (text != nullptr) {
                    const char* chars = env->GetStringUTFChars(text, nullptr);
                    if (chars != nullptr) {
                        extra = chars;
                        env->ReleaseStringUTFChars(text, chars);
                    }
                    env->DeleteLocalRef(text);
                }
            }
            if (deepest != throwable) {
                env->DeleteLocalRef(deepest);
            }
        }
        if (throwable) {
            env->DeleteLocalRef(throwable);
        }
        report.detail = "主类抛异常: " + (thrownName.empty() ? std::string("(未知)") : thrownName);
        if (!extra.empty()) {
            report.detail += "（" + extra + "）";
        }
        return report;
    }

    report.stage = "ok";
    report.ok = true;
    return report;
}

std::string JvmHost::GetSystemProperty(const std::string& key)
{
    if (m_env == nullptr) {
        return std::string();
    }
    auto env = reinterpret_cast<JNIEnv*>(m_env);

    jclass systemClass = env->FindClass("java/lang/System");
    if (systemClass == nullptr) {
        env->ExceptionClear();
        return std::string();
    }
    jmethodID getProperty = env->GetStaticMethodID(systemClass, "getProperty",
                                                   "(Ljava/lang/String;)Ljava/lang/String;");
    if (getProperty == nullptr) {
        env->ExceptionClear();
        return std::string();
    }
    jstring jkey = env->NewStringUTF(key.c_str());
    auto value = static_cast<jstring>(env->CallStaticObjectMethod(systemClass, getProperty, jkey));
    env->DeleteLocalRef(jkey);
    if (value == nullptr) {
        env->ExceptionClear();
        return std::string();
    }
    const char* chars = env->GetStringUTFChars(value, nullptr);
    std::string out = chars ? chars : "";
    if (chars) {
        env->ReleaseStringUTFChars(value, chars);
    }
    env->DeleteLocalRef(value);
    return out;
}

}  // namespace harmony
}  // namespace bb

#else  // 非移动平台（桌面）：保留同名实现，避免调用方到处写 #if

namespace bb {
namespace harmony {

JvmHost::~JvmHost() = default;

bool JvmHost::IsSupported()
{
    return false;
}

std::string JvmHost::ValidateJdkTree(const std::string&)
{
    return "只有鸿蒙 / 安卓构建支持进程内 JVM";
}

JvmHostReport JvmHost::Probe(const std::string&)
{
    JvmHostReport report;
    report.stage = "unsupported";
    report.detail = "只有鸿蒙 / 安卓构建支持进程内 JVM";
    return report;
}

JvmHostReport JvmHost::Start(const JvmLaunchSpec&)
{
    JvmHostReport report;
    report.stage = "unsupported";
    report.detail = "只有鸿蒙 / 安卓构建支持进程内 JVM";
    return report;
}

void JvmHost::Stop() {}

void JvmHost::RequestExit() {}

JvmHostReport JvmHost::RunClass(const std::string&, const std::string&, const std::vector<std::string>&)
{
    JvmHostReport report;
    report.stage = "unsupported";
    report.detail = "只有鸿蒙构建支持进程内 JVM";
    return report;
}

std::string JvmHost::GetSystemProperty(const std::string&)
{
    return std::string();
}

}  // namespace harmony
}  // namespace bb

#endif  // HARMONY_OS

#if defined(ANDROID_OS)
// 由 BlockBoxActivity(ART 线程 + App 类加载器) 调用：
// 对每个还没跑过 JNI_OnLoad 的 libSDL3 映射，用 ART 的 JavaVM 补跑一次它的 JNI_OnLoad。
// 关键点：必须在 ART 的 Java 线程里调用（FindClass 要用 App 类加载器找 org.libsdl.app.*）。
extern "C" JNIEXPORT jboolean JNICALL
Java_com_blockbox_launcher_BlockBoxActivity_nativeFixSdl(JNIEnv *env, jclass)
{
    JavaVM *vm = nullptr;
    if (env->GetJavaVM(&vm) != JNI_OK || vm == nullptr) {
        return JNI_FALSE;
    }
    FILE *f = ::fopen("/proc/self/maps", "r");
    if (!f) {
        return JNI_FALSE;
    }
    unsigned long bases[8];
    int nbases = 0;
    char line[2048];
    while (::fgets(line, sizeof(line), f)) {
        if (!::strstr(line, "libSDL3.so")) {
            continue;
        }
        unsigned long start = 0, end = 0, offset = 0;
        char perms[8] = {0};
        if (::sscanf(line, "%lx-%lx %7s %lx", &start, &end, perms, &offset) != 4) {
            continue;
        }
        if (offset != 0 || perms[0] != 'r' || perms[2] != 'x') {
            continue;
        }
        bool dup = false;
        for (int i = 0; i < nbases; ++i) {
            if (bases[i] == start) {
                dup = true;
                break;
            }
        }
        if (!dup && nbases < 8) {
            bases[nbases++] = start;
        }
    }
    ::fclose(f);
    bool fixed = false;
    for (int i = 0; i < nbases; ++i) {
        void *curVm = nullptr;
        ::memcpy(&curVm, reinterpret_cast<void *>(bases[i] + 0x20cbe0UL), sizeof(curVm));
        if (curVm != nullptr) {
            continue;
        }
        typedef jint (*JniOnLoadFn)(JavaVM *, void *);
        JniOnLoadFn onLoad = reinterpret_cast<JniOnLoadFn>(bases[i] + 0xb2c9cUL);
        jint r = onLoad(vm, nullptr);
        char msg[256];
        ::snprintf(msg, sizeof(msg), "[bb_fix_sdl] JNI_OnLoad @%p base=%p -> %d\n",
                   reinterpret_cast<void *>(onLoad), reinterpret_cast<void *>(bases[i]), static_cast<int>(r));
        ::fwrite(msg, 1, ::strlen(msg), stderr);
        FILE *lf = ::fopen("/sdcard/Android/data/com.blockbox.launcher/files/bb_fix_sdl.log", "a");
        if (!lf) {
            lf = ::fopen("/storage/emulated/0/Android/data/com.blockbox.launcher/files/bb_fix_sdl.log", "a");
        }
        if (lf) {
            ::fputs(msg, lf);
        }
        if (env->ExceptionCheck()) {
            env->ExceptionClear();
            if (lf) ::fputs("[bb_fix_sdl] cleared pending exception after JNI_OnLoad\n", lf);
        } else {
            if (lf) ::fputs("[bb_fix_sdl] no pending exception after JNI_OnLoad\n", lf);
        }
        if (lf) ::fclose(lf);
        // JNI_OnLoad 只注册 native 方法；SDL 的类/方法 ID 缓存是在
        // SDLActivity.nativeSetupJNI()（Java 侧 SDL.setupJNI() 会调）里做的。
        // 我们补跑一次，把这份映射的全局缓存填上，否则后面调 minimizeWindow 等会 mid==null。
        {
            FILE *sl = ::fopen("/sdcard/Android/data/com.blockbox.launcher/files/bb_fix_sdl.log", "a");
            if (!sl) sl = ::fopen("/storage/emulated/0/Android/data/com.blockbox.launcher/files/bb_fix_sdl.log", "a");
            jclass actCls = env->FindClass("org/libsdl/app/SDLActivity");
            if (env->ExceptionCheck()) { env->ExceptionClear(); actCls = nullptr; }
            if (actCls) {
                typedef void (*SetupJniFn)(JNIEnv *, jclass);
                SetupJniFn setupJni = reinterpret_cast<SetupJniFn>(bases[i] + 0xB2F94UL);
                setupJni(env, actCls);
                if (sl) {
                    if (env->ExceptionCheck()) { env->ExceptionClear(); ::fputs("diag: nativeSetupJNI threw (cleared)\n", sl); }
                    else { ::fputs("diag: nativeSetupJNI called\n", sl); }
                    ::fflush(sl);
                }
                env->DeleteLocalRef(actCls);
            }
            if (sl) ::fclose(sl);
        }        // 诊断：用 ART 的 env 直接调几个 SDL3 会缓存的 Java 静态方法，看谁抛异常
        {
            FILE *dl = ::fopen("/sdcard/Android/data/com.blockbox.launcher/files/bb_fix_sdl.log", "a");
            if (!dl) dl = ::fopen("/storage/emulated/0/Android/data/com.blockbox.launcher/files/bb_fix_sdl.log", "a");
            auto logLine = [&](const char *s) {
                if (dl) { ::fputs(s, dl); ::fputc('\n', dl); ::fflush(dl); }
            };
            auto logEx = [&](const char *where) {
                jthrowable thr = env->ExceptionOccurred();
                if (!thr) { logLine("diag: no exception"); return; }
                env->ExceptionClear();
                char b[400];
                ::snprintf(b, sizeof(b), "diag: EXCEPTION @ %s", where);
                logLine(b);
                jclass thrCls = env->FindClass("java/lang/Throwable");
                if (thrCls) {
                    jmethodID toStr = env->GetMethodID(thrCls, "toString", "()Ljava/lang/String;");
                    if (toStr) {
                        jstring js = (jstring)env->CallObjectMethod(thr, toStr);
                        if (js) {
                            const char *utf = env->GetStringUTFChars(js, nullptr);
                            if (utf) { logLine(utf); env->ReleaseStringUTFChars(js, utf); }
                            env->DeleteLocalRef(js);
                        }
                    }
                    env->DeleteLocalRef(thrCls);
                }
                env->DeleteLocalRef(thr);
                if (env->ExceptionCheck()) env->ExceptionClear();
            };
            jclass act = env->FindClass("org/libsdl/app/SDLActivity");
            if (env->ExceptionCheck()) { logEx("FindClass SDLActivity"); act = nullptr; }
            else { logLine(act ? "diag: FindClass SDLActivity ok" : "diag: FindClass SDLActivity null"); }
            if (act) {
                const char *names[] = {"getContext", "getDeviceFormFactor", "isAndroidTV", "isChromebook", "isDeXMode"};
                const char *sigs[] = {"()Landroid/app/Activity;", "()Ljava/lang/String;", "()Z", "()Z", "()Z"};
                for (int k = 0; k < 5; ++k) {
                    jmethodID mid = env->GetStaticMethodID(act, names[k], sigs[k]);
                    if (env->ExceptionCheck()) {
                        char w[120]; ::snprintf(w, sizeof(w), "GetStaticMethodID %s", names[k]);
                        logEx(w);
                        continue;
                    }
                    if (!mid) { char b[160]; ::snprintf(b, sizeof(b), "diag: GetStaticMethodID %s null", names[k]); logLine(b); continue; }
                    if (k == 0) { jobject r = env->CallStaticObjectMethod(act, mid); }
                    else if (k == 1) { jobject r = env->CallStaticObjectMethod(act, mid); }
                    else { jboolean r = env->CallStaticBooleanMethod(act, mid); }
                    if (env->ExceptionCheck()) {
                        char w[120]; ::snprintf(w, sizeof(w), "call %s", names[k]);
                        logEx(w);
                    } else {
                        char b[160]; ::snprintf(b, sizeof(b), "diag: call %s ok", names[k]); logLine(b);
                    }
                }
                // 试调 SDL 用缓存 methodID 调过的那几个方法，看 ART 是否同样 abort
                {
                    const char *cand[] = {"minimizeWindow", "supportsRelativeMouse", "isTablet"};
                    const char *csig[] = {"()V", "()Z", "()Z"};
                    for (int c = 0; c < 3; ++c) {
                        jmethodID m2 = env->GetStaticMethodID(act, cand[c], csig[c]);
                        if (env->ExceptionCheck()) { char w[120]; ::snprintf(w, sizeof(w), "GetStaticMethodID %s", cand[c]); logEx(w); continue; }
                        if (!m2) continue;
                        if (c == 0) { env->CallStaticVoidMethod(act, m2); }
                        else { env->CallStaticBooleanMethod(act, m2); }
                        if (env->ExceptionCheck()) { char w[120]; ::snprintf(w, sizeof(w), "call %s", cand[c]); logEx(w); }
                        else { char b[160]; ::snprintf(b, sizeof(b), "diag: call %s ok", cand[c]); logLine(b); }
                    }
                }
                // 看看 JNI_OnLoad 有没有把类/方法 ID（0xc00 / 0xcb8）填上；没填就手动补
                {
                    void *gcls = nullptr;
                    void *gmid = nullptr;
                    ::memcpy(&gcls, reinterpret_cast<void *>(bases[i] + 0x20cc00UL), sizeof(gcls));
                    ::memcpy(&gmid, reinterpret_cast<void *>(bases[i] + 0x20ccb8UL), sizeof(gmid));
                    char mb[220];
                    ::snprintf(mb, sizeof(mb), "diag: globals cls@20cc00=%p mid@20ccb8=%p", gcls, gmid);
                    logLine(mb);
                    if (gmid == nullptr && act != nullptr) {
                        jmethodID mm = env->GetStaticMethodID(act, "minimizeWindow", "()V");
                        if (env->ExceptionCheck()) { env->ExceptionClear(); logLine("diag: GetStaticMethodID minimizeWindow failed"); }
                        else if (mm != nullptr) {
                            ::memcpy(reinterpret_cast<void *>(bases[i] + 0x20ccb8UL), &mm, sizeof(mm));
                            logLine("diag: patched mid@20ccb8 = minimizeWindow");
                        }
                    }
                }                env->DeleteLocalRef(act);
            }
            if (dl) ::fclose(dl);
        }
        // SDL 的 "main ready" 标志：对每个 libSDL3 映射都调一次 SDL_SetMainReady()
        {
            typedef void (*SetMainReadyFn)(void);
            for (int bi = 0; bi < nbases; ++bi) {
                SetMainReadyFn fn = reinterpret_cast<SetMainReadyFn>(bases[bi] + 0x94d30UL);
                fn();
            }
        }
        fixed = true;
    }
    // 始终返回 false：libSDL3 可能有多个映射先后出现（ART 预加载的 + 游戏
    // 类加载器加载的），要一直轮询到它们都跑过 JNI_OnLoad 为止。
    (void)fixed;
    return JNI_FALSE;
}
#endif









