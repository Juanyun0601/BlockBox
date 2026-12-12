/*
 * bbexec —— 方块盒子的游戏进程启动器（分进程方案的第一块）
 *
 * 安卓上游戏必须跑在独立进程里：进程内 JVM 一旦崩溃会把启动器一起带走，
 * 而且游戏的 EGL/GL 原生代码会破坏 Qt 的线程局部状态。
 *
 * 用法（由启动器以 QProcess 拉起）：
 *   libbbexec.so <jvm.so 路径> <参数文件> <主类名>
 *
 * 参数文件：每行一条 JVM 选项（-D... / -X...），最后一行是 classpath。
 * 标准输出/错误直接继承给父进程（启动器会把它们写进日志）。
 *
 * 退出码：0 正常；10 找不到 libjvm；11 创建 JVM 失败；12 找不到主类；13 运行异常
 */

#include <dlfcn.h>
#include <jni.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>
#include <libgen.h>
#include <unistd.h>
#include <fcntl.h>

typedef jint (*CreateJavaVMFn)(JavaVM **, void **, void *);

static char *read_file(const char *path, long *out_len)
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

int main(int argc, char **argv)
{
    if (argc < 4) {
        fprintf(stderr, "[bbexec] usage: bbexec <libjvm.so> <argsfile> <mainClass>\n");
        return 1;
    }

    const char *jvmPath = argv[1];
    const char *argsFile = argv[2];
    const char *mainClass = argv[3];

    /* 把本进程的输出落到一个「谁都能读」的文件里：
       游戏崩了以后启动器/日志直接读它，避免 jvm_stderr.log 权限问题。 */
    {
        int out = open("game_output.log", O_WRONLY | O_CREAT | O_TRUNC, 0644);
        if (out >= 0) {
            dup2(out, 1);
            dup2(out, 2);
            close(out);
            chmod("game_output.log", 0644);
        }
    }

    void *jvmHandle = dlopen(jvmPath, RTLD_NOW | RTLD_GLOBAL);
    if (!jvmHandle) {
        fprintf(stderr, "[bbexec] dlopen libjvm failed: %s\n", dlerror());
        return 10;
    }
    /* 预加载 JDK 的 lib/*.so：libnio 等依赖 libnet/libjava，
       不先放进进程的话 FindClass 阶段会报 "library libnet.so not found" */
    {
        char jdkLibDir[1024];
        snprintf(jdkLibDir, sizeof(jdkLibDir), "%s", jvmPath);
        char *p = strrchr(jdkLibDir, 47);              /* .../lib/server/libjvm.so -> .../lib/server */
        if (p) {
            *p = 0;
            p = strrchr(jdkLibDir, 47);                 /* -> .../lib */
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
        fprintf(stderr, "[bbexec] JNI_CreateJavaVM not found\n");
        return 10;
    }

    long len = 0;
    char *argsText = read_file(argsFile, &len);
    if (!argsText) {
        fprintf(stderr, "[bbexec] cannot read args file: %s\n", argsFile);
        return 10;
    }

    /* 按行切分：除最后一行外都是 JVM 选项；最后一行是 classpath */
    char **options = (char **)calloc((size_t)len / 2 + 8, sizeof(char *));
    int optionCount = 0;
    char *classPath = NULL;
    if (options) {
        char *line = strtok(argsText, "\r\n");
        while (line) {
            char *next = strtok(NULL, "\r\n");
            if (!next) {
                classPath = line;  /* 最后一行 */
                break;
            }
            options[optionCount++] = line;
            line = next;
        }
    }
    if (!classPath || optionCount == 0) {
        fprintf(stderr, "[bbexec] args file malformed\n");
        return 10;
    }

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
    JNIEnv *env = NULL;
    jint rc = createVm(&vm, (void **)&env, &vmArgs);
    if (rc != JNI_OK || !env) {
        fprintf(stderr, "[bbexec] JNI_CreateJavaVM failed: %d\n", (int)rc);
        return 11;
    }

    /* 主类名里的点换成斜杠 */
    static char slashName[512];
    snprintf(slashName, sizeof(slashName), "%s", mainClass);
    for (char *p = slashName; *p; ++p) {
        if (*p == '.') {
            *p = '/';
        }
    }

    /* 诊断：把关键事实写到游戏目录（权限 644，便于日志抓取） */
    {
        char dbgPath[1024];
        snprintf(dbgPath, sizeof(dbgPath), "%s/bbexec_debug.txt", classPath);
        char *slash = strrchr(dbgPath, '/');
        if (slash) {
            *slash = '\0';
        }
        FILE *dbg = fopen("bbexec_debug.txt", "w");
        if (dbg) {
            fprintf(dbg, "jvm=%s\nargc=%d\noptions=%d\nclasspath_len=%zu\nclasspath_head=%.200s\nclasspath_tail=%.200s\nmain=%s\n",
                    jvmPath, argc, optionCount, strlen(classPath), classPath,
                    classPath + (strlen(classPath) > 200 ? strlen(classPath) - 200 : 0), slashName);
            fclose(dbg);
            chmod("bbexec_debug.txt", 0644);
        }
    }

    jclass cls = (*env)->FindClass(env, slashName);
    if (!cls) {
        FILE *dbg = fopen("bbexec_class_error.txt", "w");
        if ((*env)->ExceptionCheck(env)) {
            jthrowable ex = (*env)->ExceptionOccurred(env);
            (*env)->ExceptionClear(env);
            if (ex) {
                jclass clsThrowable = (*env)->FindClass(env, "java/lang/Throwable");
                jmethodID toStr = (*env)->GetMethodID(env, clsThrowable, "toString", "()Ljava/lang/String;");
                jstring msg = (jstring)(*env)->CallObjectMethod(env, ex, toStr);
                const char *utf = msg ? (*env)->GetStringUTFChars(env, msg, NULL) : NULL;
                if (dbg) {
                    fprintf(dbg, "FindClass failed for %s\n%s\n", slashName, utf ? utf : "(no message)");
                    fclose(dbg);
                    chmod("bbexec_class_error.txt", 0644);
                }
                if (utf) {
                    (*env)->ReleaseStringUTFChars(env, msg, utf);
                }
            }
        } else if (dbg) {
            fprintf(dbg, "FindClass returned null without exception for %s\n", slashName);
            fclose(dbg);
            chmod("bbexec_class_error.txt", 0644);
        }
        fprintf(stderr, "[bbexec] main class not found: %s\n", slashName);
        return 12;
    }

    jmethodID mainMethod = (*env)->GetStaticMethodID(env, cls, "main", "([Ljava/lang/String;)V");
    if (!mainMethod) {
        fprintf(stderr, "[bbexec] main(String[]) not found\n");
        return 12;
    }

    /* 游戏参数：第五个命令行参数是一个「一行一个」的参数文件 */
    jclass stringClass = (*env)->FindClass(env, "java/lang/String");
    jobjectArray mainArgs = NULL;
    {
        char *appArgsText = (argc >= 5) ? read_file(argv[4], NULL) : NULL;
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
        mainArgs = (*env)->NewObjectArray(env, count, stringClass, NULL);
        for (int i = 0; i < count; ++i) {
            jstring js = (*env)->NewStringUTF(env, tokens[i]);
            (*env)->SetObjectArrayElement(env, mainArgs, i, js);
            (*env)->DeleteLocalRef(env, js);
        }
    }    (*env)->CallStaticVoidMethod(env, cls, mainMethod, mainArgs);

    jint exitCode = 0;
    if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionDescribe(env);
        (*env)->ExceptionClear(env);
        exitCode = 13;
    }
    (*vm)->DestroyJavaVM(vm);
    return (int)exitCode;
}








