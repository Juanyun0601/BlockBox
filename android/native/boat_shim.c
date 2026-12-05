/*
 * libboat.so —— glfw-boat 依赖的「Boat」桥接层（方块盒子 Android 端自实现）。
 *
 * glfw-boat（安卓上的 GLFW 移植）本身不建窗口：它通过 dlopen("libboat.so")
 * 拿到下面这些符号，向宿主（启动器）要一块 ANativeWindow 和键鼠事件。
 * 我们把这个 ABI 自己实现掉，就能把方块盒子自己的画布交给游戏。
 *
 * 只依赖 NDK（android/native_window.h + pthread），不需要额外依赖。
 */

#include <android/native_window.h>
#include <pthread.h>
#include <errno.h>
#include <string.h>
#include <time.h>

/* 与 boat/include/boat_event.h 保持一致（事件结构一旦对不上，glfw 会读错字段） */
#define BOAT_KEY_PRESS        2
#define BOAT_KEY_RELEASE      3
#define BOAT_BUTTON_PRESS     4
#define BOAT_BUTTON_RELEASE   5
#define BOAT_MOTION_NOTIFY    6
#define BOAT_CONFIGURE_NOTIFY 22
#define BOAT_MESSAGE          37

typedef struct {
    long long time;
    int type;
    int state;
    int button;
    int message;
    int x;
    int y;
    int keycode;
    int keychar;
    int width;
    int height;
} BoatEvent;

#define BOAT_QUEUE_MAX 256

static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t g_cond = PTHREAD_COND_INITIALIZER;

static ANativeWindow *g_window = NULL;
static BoatEvent g_queue[BOAT_QUEUE_MAX];
static int g_head = 0;
static int g_tail = 0;
static char g_clip[2048] = {0};

static int queue_count_locked(void)
{
    return (g_tail - g_head + BOAT_QUEUE_MAX) % BOAT_QUEUE_MAX;
}

static long long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (long long)ts.tv_sec * 1000LL + ts.tv_nsec / 1000000LL;
}

/* ── Boat ABI（glfw-boat 通过 dlsym 调用的部分）── */

ANativeWindow *boatGetNativeWindow(void)
{
    return g_window;
}

/* 返回 1 表示有事件，0 表示超时/没有事件（glfw 的约定：0 = 直接返回） */
int boatWaitForEvent(int timeout)
{
    pthread_mutex_lock(&g_lock);
    if (queue_count_locked() > 0) {
        pthread_mutex_unlock(&g_lock);
        return 1;
    }
    if (timeout < 0) {
        while (queue_count_locked() == 0) {
            pthread_cond_wait(&g_cond, &g_lock);
        }
        pthread_mutex_unlock(&g_lock);
        return 1;
    }
    if (timeout > 0) {
        struct timespec deadline;
        clock_gettime(CLOCK_REALTIME, &deadline);
        deadline.tv_sec += timeout / 1000;
        deadline.tv_nsec += (long)(timeout % 1000) * 1000000L;
        if (deadline.tv_nsec >= 1000000000L) {
            deadline.tv_sec += 1;
            deadline.tv_nsec -= 1000000000L;
        }
        while (queue_count_locked() == 0) {
            if (pthread_cond_timedwait(&g_cond, &g_lock, &deadline) == ETIMEDOUT) {
                break;
            }
        }
    }
    const int has = queue_count_locked() > 0;
    pthread_mutex_unlock(&g_lock);
    return has ? 1 : 0;
}

int boatPollEvent(BoatEvent *event)
{
    if (event == NULL) {
        return 0;
    }
    pthread_mutex_lock(&g_lock);
    if (queue_count_locked() == 0) {
        pthread_mutex_unlock(&g_lock);
        return 0;
    }
    *event = g_queue[g_head];
    g_head = (g_head + 1) % BOAT_QUEUE_MAX;
    pthread_mutex_unlock(&g_lock);
    return 1;
}

int boatGetEventFd(void)
{
    return -1;
}

void boatSetCursorMode(int mode)
{
    (void)mode; /* 真正抓鼠标记在宿主侧 */
}

void boatSetPrimaryClipString(const char* string)
{
    if (string == NULL) {
        return;
    }
    pthread_mutex_lock(&g_lock);
    strncpy(g_clip, string, sizeof(g_clip) - 1);
    g_clip[sizeof(g_clip) - 1] = 0;
    pthread_mutex_unlock(&g_lock);
}

const char* boatGetPrimaryClipString(void)
{
    return g_clip;
}

/* ── 方块盒子自己的入口（glfw-boat 不用，由启动器调用）── */

/* 交给 glfw 的窗口：传 NULL 表示清空 */
void bb_boat_set_native_window(ANativeWindow *window)
{
    pthread_mutex_lock(&g_lock);
    ANativeWindow *old = g_window;
    g_window = window;
    if (window != NULL) {
        ANativeWindow_acquire(window);
    }
    pthread_mutex_unlock(&g_lock);
    if (old != NULL) {
        ANativeWindow_release(old);
    }
    /* 尺寸变化要通知 glfw，否则游戏拿到的宽高是 0 */
    if (window != NULL) {
        BoatEvent event;
        memset(&event, 0, sizeof(event));
        event.type = BOAT_CONFIGURE_NOTIFY;
        event.width = ANativeWindow_getWidth(window);
        event.height = ANativeWindow_getHeight(window);
        event.time = now_ms();
        pthread_mutex_lock(&g_lock);
        if (queue_count_locked() < BOAT_QUEUE_MAX) {
            g_queue[g_tail] = event;
            g_tail = (g_tail + 1) % BOAT_QUEUE_MAX;
            pthread_cond_broadcast(&g_cond);
        }
        pthread_mutex_unlock(&g_lock);
    }
}

/* 推一个事件（键鼠/触摸的注入入口，后续由 Qt 事件转发调用） */
int bb_boat_push_event(const BoatEvent *event)
{
    if (event == NULL) {
        return 0;
    }
    pthread_mutex_lock(&g_lock);
    if (queue_count_locked() >= BOAT_QUEUE_MAX) {
        pthread_mutex_unlock(&g_lock);
        return 0;
    }
    g_queue[g_tail] = *event;
    g_queue[g_tail].time = now_ms();
    g_tail = (g_tail + 1) % BOAT_QUEUE_MAX;
    pthread_cond_broadcast(&g_cond);
    pthread_mutex_unlock(&g_lock);
    return 1;
}

void bb_boat_push_configure(int width, int height)
{
    BoatEvent event;
    memset(&event, 0, sizeof(event));
    event.type = BOAT_CONFIGURE_NOTIFY;
    event.width = width;
    event.height = height;
    bb_boat_push_event(&event);
}
