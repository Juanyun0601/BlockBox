/*
 * bbgame —— 分进程方案里「游戏进程」的原生部分（由 GameActivity 以 JNI 调用）。
 *
 * 游戏跑在独立的 :game 进程里（GameActivity 继承 SDLActivity），这样：
 *  - 游戏崩溃不会把启动器一起带走；
 *  - Qt（启动器界面）和游戏的 EGL/GL 上下文不在同一个进程里，互不打架；
 *  - SDL3 的 Java 胶水就是这个进程里的真 SDLActivity，不用再手工灌 JNI 状态。
 *
 * 这里做两件事：
 *   nativeStartGame(...) —— 在 SDLMain 线程里起嵌入式 JVM，跑游戏主类；
 *   nativeFixSdl()       —— 轮询 libSDL3.so 的映射，给「游戏类加载器」加载的
 *                           那份补 JNI_OnLoad / nativeSetupJNI / SDL_SetMainReady。
 */

#include <jni.h>
#include <dlfcn.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <unistd.h>
#include <fcntl.h>

#define BB_LOG "/sdcard/Android/data/com.blockbox.launcher/files/bbgame.log"

typedef jint (*CreateJavaVMFn)(JavaVM **, void **, void *);

static void bb_log(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    FILE *f = fopen(BB_LOG, "a");
    if (f) {
        vfprintf(f, fmt, ap);
        fputc('\n', f);
        fclose(f);
    }
    va_end(ap);
}

static char *bb_read_file(const char *path, long *out_len)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        return NULL;
    }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (len <= 0) {
        fclose(f);
        return NULL;
    }
    char *buf = (char *)malloc((size_t)len + 1);
    if (!buf) {
        fclose(f);
        return NULL;
    }
    size_t got = fread(buf, 1, (size_t)len, f);
    fclose(f);
    buf[got] = '\0';
    if (out_len) {
        *out_len = (long)got;
    }
    return buf;
}

static const char *bb_jstr(JNIEnv *env, jstring s)
{
    if (!s) {
        return "";
    }
    const char *utf = (*env)->GetStringUTFChars(env, s, NULL);
    return utf ? utf : "";
}

JNIEXPORT jint JNICALL Java_com_blockbox_launcher_GameActivity_nativeStartGame(
    JNIEnv *env, jclass cls, jstring jvmPathS, jstring argsPathS,
    jstring mainClassS, jstring appArgsPathS, jstring envPathS)
{
    const char *jvmPath = bb_jstr(env, jvmPathS);
    const char *argsPath = bb_jstr(env, argsPathS);
    const char *mainClass = bb_jstr(env, mainClassS);
    const char *appArgsPath = bb_jstr(env, appArgsPathS);
    const char *envPath = bb_jstr(env, envPathS);

    bb_log("[bbgame] nativeStartGame jvm=%s args=%s main=%s", jvmPath, argsPath, mainClass);

    /* 图形层环境变量（LIBGL_* 等） */
    if (envPath && *envPath) {
        char *envText = bb_read_file(envPath, NULL);
        if (envText) {
            char *save = NULL;
            for (char *line = strtok_r(envText, "\r\n", &save); line;
                 line = strtok_r(NULL, "\r\n", &save)) {
                char *eq = strchr(line, '=');
                if (eq) {
                    *eq = 0;
                    setenv(line, eq + 1, 1);
                }
            }
            free(envText);
        }
    }

    void *jvmHandle = dlopen(jvmPath, RTLD_NOW | RTLD_GLOBAL);
    if (!jvmHandle) {
        bb_log("[bbgame] dlopen libjvm failed: %s", dlerror());
        return 10;
    }
    /* 预加载 JDK 的 lib 目录下所有 .so（libnio/libnet 等依赖） */
    {
        char jdkLibDir[1024];
        snprintf(jdkLibDir, sizeof(jdkLibDir), "%s", jvmPath);
        char *p = strrchr(jdkLibDir, '/');
        if (p) {
            *p = 0;
            p = strrchr(jdkLibDir, '/');
            if (p) {
                *p = 0;
            }
        }
        DIR *dir = opendir(jdkLibDir);
        if (dir) {
            struct dirent *ent = NULL;
            while ((ent = readdir(dir)) != NULL) {
                const char *n = ent->d_name;
                size_t len = strlen(n);
                if (len > 3 && strcmp(n + len - 3, ".so") == 0) {
                    char full[1400];
                    snprintf(full, sizeof(full), "%s/%s", jdkLibDir, n);
                    dlopen(full, RTLD_NOW | RTLD_GLOBAL);
                }
            }
            closedir(dir);
        }
    }

    CreateJavaVMFn createVm = (CreateJavaVMFn)dlsym(jvmHandle, "JNI_CreateJavaVM");
    if (!createVm) {
        bb_log("[bbgame] JNI_CreateJavaVM not found");
        return 10;
    }

    char *argsText = bb_read_file(argsPath, NULL);
    if (!argsText) {
        bb_log("[bbgame] cannot read args file %s", argsPath);
        return 10;
    }
    /* 按行切：最后一行是 classpath，其余是 JVM 选项 */
    static char *options[2304];
    int optionCount = 0;
    int lineCount = 0;
    {
        char *save = NULL;
        char *line = strtok_r(argsText, "\r\n", &save);
        while (line && lineCount < 2303) {
            options[lineCount++] = line;
            line = strtok_r(NULL, "\r\n", &save);
        }
    }
    if (lineCount < 2) {
        bb_log("[bbgame] args file malformed");
        return 10;
    }
    char *classPath = options[lineCount - 1];
    optionCount = lineCount - 1;

    static char cpOption[1 << 16];
    snprintf(cpOption, sizeof(cpOption), "-Djava.class.path=%s", classPath);
    options[optionCount++] = cpOption;

    JavaVMInitArgs vmArgs;
    vmArgs.version = JNI_VERSION_1_6;
    vmArgs.nOptions = optionCount;
    vmArgs.options = (JavaVMOption *)calloc((size_t)optionCount, sizeof(JavaVMOption));
    for (int i = 0; i < optionCount; ++i) {
        vmArgs.options[i].optionString = options[i];
        vmArgs.options[i].extraInfo = NULL;
    }
    vmArgs.ignoreUnrecognized = JNI_TRUE;

    JavaVM *vm = NULL;
    JNIEnv *jenv = NULL;
    jint rc = createVm(&vm, (void **)&jenv, &vmArgs);
    if (rc != JNI_OK || !jenv) {
        bb_log("[bbgame] JNI_CreateJavaVM failed: %d", (int)rc);
        return 11;
    }
    bb_log("[bbgame] jvm created");

    static char slashName[512];
    snprintf(slashName, sizeof(slashName), "%s", mainClass);
    for (char *p = slashName; *p; ++p) {
        if (*p == '.') {
            *p = '/';
        }
    }

    jclass cls2 = (*jenv)->FindClass(jenv, slashName);
    if (!cls2) {
        if ((*jenv)->ExceptionCheck(jenv)) {
            (*jenv)->ExceptionDescribe(jenv);
            (*jenv)->ExceptionClear(jenv);
        }
        bb_log("[bbgame] main class not found: %s", slashName);
        return 12;
    }
    jmethodID mainMethod = (*jenv)->GetStaticMethodID(jenv, cls2, "main", "([Ljava/lang/String;)V");
    if (!mainMethod) {
        if ((*jenv)->ExceptionCheck(jenv)) {
            (*jenv)->ExceptionClear(jenv);
        }
        bb_log("[bbgame] main(String[]) not found");
        return 12;
    }

    jclass stringClass = (*jenv)->FindClass(jenv, "java/lang/String");
    jobjectArray mainArgs = NULL;
    {
        char *appArgsText = (appArgsPath && *appArgsPath) ? bb_read_file(appArgsPath, NULL) : NULL;
        char *tokens[512];
        int count = 0;
        if (appArgsText) {
            char *line = strtok(appArgsText, "\n");
            while (line && count < 512) {
                size_t l = strlen(line);
                if (l > 0 && line[l - 1] == 13) {
                    line[l - 1] = 0;
                }
                if (l > 0) {
                    tokens[count++] = line;
                }
                line = strtok(NULL, "\n");
            }
        }
        mainArgs = (*jenv)->NewObjectArray(jenv, count, stringClass, NULL);
        for (int i = 0; i < count; ++i) {
            jstring js = (*jenv)->NewStringUTF(jenv, tokens[i]);
            (*jenv)->SetObjectArrayElement(jenv, mainArgs, i, js);
            (*jenv)->DeleteLocalRef(jenv, js);
        }
    }
    (*jenv)->CallStaticVoidMethod(jenv, cls2, mainMethod, mainArgs);
    jint exitCode = 0;
    if ((*jenv)->ExceptionCheck(jenv)) {
        (*jenv)->ExceptionDescribe(jenv);
        (*jenv)->ExceptionClear(jenv);
        exitCode = 13;
    }
    bb_log("[bbgame] game main returned %d", (int)exitCode);
    return (int)exitCode;
}

/*
 * 给「游戏类加载器」加载的那份 libSDL3.so 补上 Android 的 JNI 初始化：
 * 这份映射的 JNI_OnLoad 不是 ART 调起来的（或是另一个 JVM 调的），
 * 它的 g_JavaVM 指向不对/为空，SDL 调 Java 方法就会失败。
 *
 * 固定偏移（对应 APK 里那份 libSDL3.so）：
 *   0x20cbe0  g_JavaVM
 *   0xb2c9c   JNI_OnLoad
 *   0xb2f94   Java_org_libsdl_app_SDLActivity_nativeSetupJNI
 *   0x94d30   SDL_SetMainReady
 */
JNIEXPORT jboolean JNICALL Java_com_blockbox_launcher_GameActivity_nativeFixSdl(
    JNIEnv *env, jclass cls)
{
    (void)cls;
    JavaVM *artVm = NULL;
    if ((*env)->GetJavaVM(env, &artVm) != JNI_OK || artVm == NULL) {
        return JNI_FALSE;
    }
    FILE *f = fopen("/proc/self/maps", "r");
    if (!f) {
        return JNI_FALSE;
    }
    unsigned long bases[8];
    int nbases = 0;
    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        if (!strstr(line, "libSDL3.so")) {
            continue;
        }
        unsigned long start = 0, end = 0, offset = 0;
        char perms[8] = {0};
        if (sscanf(line, "%lx-%lx %7s %lx", &start, &end, perms, &offset) != 4) {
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
    fclose(f);

    for (int i = 0; i < nbases; ++i) {
        void *curVm = NULL;
        memcpy(&curVm, (void *)(bases[i] + 0x20cbe0UL), sizeof(curVm));
        if (curVm == (void *)artVm) {
            continue;
        }
        typedef jint (*OnLoadFn)(JavaVM *, void *);
        OnLoadFn onLoad = (OnLoadFn)(bases[i] + 0xb2c9cUL);
        jint ver = onLoad(artVm, NULL);
        if ((*env)->ExceptionCheck(env)) {
            (*env)->ExceptionClear(env);
        }
        jclass act = (*env)->FindClass(env, "org/libsdl/app/SDLActivity");
        if (act) {
            typedef void (*SetupFn)(JNIEnv *, jclass);
            SetupFn setup = (SetupFn)(bases[i] + 0xb2f94UL);
            setup(env, act);
            if ((*env)->ExceptionCheck(env)) {
                (*env)->ExceptionClear(env);
            }
            (*env)->DeleteLocalRef(env, act);
        }
        typedef void (*SetMainReadyFn)(void);
        ((SetMainReadyFn)(bases[i] + 0x94d30UL))();
        bb_log("[bbgame] fixed libSDL3 base=%p jni_onload=%d", (void *)bases[i], (int)ver);
    }
    return JNI_FALSE;
}
