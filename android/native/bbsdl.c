#include <jni.h>
#include <dlfcn.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/*
 * 让所有已加载的那份 libSDL3 调用一次 SDL_SetMainReady()。
 *
 * 安卓上同一个 .so 可能被不同 linker namespace 映射成多份（不可见、全局变量不共享）：
 * 应用进程自己的那份和游戏类加载器里的那份各有一个 SDL_main_ready 标志。
 * 这里直接扫 /proc/self/maps，对每个 libSDL3 映射的基址算出 SDL_SetMainReady
 * 的地址（文件内偏移 0x94d30）并逐个调用。
 */

static void bb_log(const char *msg)
{
    FILE *f = fopen("/sdcard/Android/data/com.blockbox.launcher/files/bbsdl.log", "a");
    if (!f) {
        f = fopen("/storage/emulated/0/Android/data/com.blockbox.launcher/files/bbsdl.log", "a");
    }
    if (f) {
        fputs(msg, f);
        fputc('\n', f);
        fclose(f);
    }
}

#define SDL_SETMAINREADY_OFFSET 0x94d30UL

JNIEXPORT void JNICALL Java_org_lwjgl_glfw_CallbackBridge_nativeBbSetMainReady(JNIEnv *env, jclass cls)
{
    (void)env;
    (void)cls;

    FILE *f = fopen("/proc/self/maps", "r");
    if (!f) {
        bb_log("maps open failed");
        return;
    }
    unsigned long bases[8];
    int nbases = 0;
    char line[2048];
    while (fgets(line, sizeof(line), f)) {
        if (!strstr(line, "libSDL3.so")) {
            continue;
        }
        /* 行格式：地址-地址 权限 offset dev inode 路径 */
        unsigned long start = 0, end = 0, offset = 0;
        char perms[8] = {0};
        if (sscanf(line, "%lx-%lx %7s %lx", &start, &end, perms, &offset) != 4) {
            continue;
        }
        if (offset != 0 || perms[0] != 'r' || perms[2] != 'x') {
            continue;
        }
        int dup = 0;
        for (int i = 0; i < nbases; ++i) {
            if (bases[i] == start) {
                dup = 1;
                break;
            }
        }
        if (!dup && nbases < 8) {
            bases[nbases++] = start;
            char buf[160];
            unsigned long jvm = 0;
            memcpy(&jvm, (void *)(start + 0x20cbe0UL), sizeof(jvm));
            snprintf(buf, sizeof(buf), "base=%p javaVm_at_20cbe0=%p", (void *)start, (void *)jvm);
            bb_log(buf);
        }
    }
    fclose(f);

    if (nbases == 0) {
        bb_log("no libSDL3 mapping found");
        return;
    }
    typedef void (*SetMainReadyFn)(void);
    for (int i = 0; i < nbases; ++i) {
        SetMainReadyFn fn = (SetMainReadyFn)(bases[i] + SDL_SETMAINREADY_OFFSET);
        fn();
        char buf[128];
        snprintf(buf, sizeof(buf), "called SDL_SetMainReady @%p", (void *)fn);
        bb_log(buf);
    }

   