package com.blockbox.launcher;

import android.app.Activity;
import android.content.Context;
import android.content.Intent;
import android.content.pm.ShortcutInfo;
import android.content.pm.ShortcutManager;
import android.graphics.Bitmap;
import android.graphics.BitmapFactory;
import android.graphics.drawable.Icon;
import android.net.Uri;
import android.os.Build;
import android.util.Log;

/**
 * 安卓桌面快捷启动桥接层。
 *
 * C++ 侧（AndroidBridge）通过 JNI 调用本类静态方法；所有异常都在这里吞掉
 * 并转成返回值，避免 JNI 异常跨层抛出。固定快捷方式
 * （ShortcutManager.requestPinShortcut）需要 Android 8.0（API 26）起才有，
 * 低版本直接返回 false 由调用方提示。
 *
 * 快捷方式的 Intent 带着载荷 JSON（extra blockbox.quicklaunch）拉起
 * BlockBoxActivity：
 *  - 冷启动：载荷先存在 pending 静态字段里，C++ 启动完成后经
 *    takePendingQuickLaunchPayload 取走；
 *  - 应用已运行（singleTop onNewIntent）：直接回调 native
 *    dispatchQuickLaunchPayload（由 C++ 的 setQuickLaunchPayloadHandler 注册）。
 *
 * 同一套路径也搬运 blockbox:// 链接（浏览器 / 微信授权完成页回跳拉起软件）：
 * 冷启动经 takePendingExternalUrl，运行中经 native dispatchExternalUrl
 * （由 C++ 的 setExternalUrlHandler 注册）。
 */
public final class BlockBoxBridge {
    private static final String TAG = "BlockBoxBridge";

    /** 快捷启动载荷所在的 Intent extra 名（与 C++ 侧约定一致） */
    public static final String EXTRA_QUICK_LAUNCH = "blockbox.quicklaunch";

    /** 固定快捷方式需要 Android 8.0（ShortcutManager.requestPinShortcut 是 API 26） */
    private static final int MIN_PIN_SDK = Build.VERSION_CODES.O;

    /** 冷启动暂存的快捷启动载荷（onNewIntent 不经过这里） */
    private static volatile String pendingQuickLaunchPayload = null;

    /** 冷启动暂存的 blockbox:// 链接（浏览器 / 微信授权完回跳拉起软件时带进来） */
    private static volatile String pendingExternalUrl = null;

    /** 本应用的自定义协议：浏览器授权完成页跳到 blockbox://… 就能把软件叫回来 */
    private static final String URL_SCHEME = "blockbox";

    private BlockBoxBridge() {
    }

    /** Activity onCreate 后回调：只把载荷暂存起来，等 C++ 侧启动完成后取走 */
    public static void onActivityCreated(Activity activity, Intent intent) {
        pendingQuickLaunchPayload = extractPayload(intent);
        pendingExternalUrl = extractExternalUrl(intent);
    }

    /** 应用已运行时再次点快捷方式 / 回跳链接：直接推给 C++；推不进去就退回暂存兜底 */
    public static void onNewIntent(Activity activity, Intent intent) {
        String url = extractExternalUrl(intent);
        if (url != null && !url.isEmpty()) {
            try {
                dispatchExternalUrl(url);
            } catch (UnsatisfiedLinkError | RuntimeException ignored) {
                // native 侧还没就绪：存起来让冷启动兜底路径取走
                pendingExternalUrl = url;
            }
            return;
        }

        String payload = extractPayload(intent);
        if (payload == null || payload.isEmpty()) {
            return;
        }
        try {
            dispatchQuickLaunchPayload(payload);
        } catch (UnsatisfiedLinkError | RuntimeException ignored) {
            // native 侧恰好还没就绪（极少见）：存起来让冷启动兜底路径取走
            pendingQuickLaunchPayload = payload;
        }
    }

    /** 从 Intent 里取快捷启动载荷（没有返回 null） */
    private static String extractPayload(Intent intent) {
        if (intent == null || intent.getExtras() == null) {
            return null;
        }
        return intent.getExtras().getString(EXTRA_QUICK_LAUNCH);
    }

    /**
     * 从 Intent 里取 blockbox:// 链接（浏览器 / 微信授权完回跳时带进来，没有返回 null）。
     *
     * 只认 VIEW + blockbox 协议：桌面快捷方式那边用的也是 ACTION_VIEW，但带的是载荷
     * extra 而不是 data，所以不会互相抢。
     */
    private static String extractExternalUrl(Intent intent) {
        if (intent == null || !Intent.ACTION_VIEW.equals(intent.getAction())) {
            return null;
        }
        Uri data = intent.getData();
        if (data == null || data.getScheme() == null) {
            return null;
        }
        if (!URL_SCHEME.equalsIgnoreCase(data.getScheme())) {
            return null;
        }
        return data.toString();
    }

    /** C++ 启动完成后取走冷启动载荷（取走即清空，保证只处理一次） */
    public static synchronized String takePendingQuickLaunchPayload() {
        String payload = pendingQuickLaunchPayload;
        pendingQuickLaunchPayload = null;
        return payload;
    }

    /**
     * C++ 侧收到 onNewIntent 回调但 Qt 应用还没建好时（极窄窗口），
     * 把载荷存回 pending，让启动完成后的兜底读取路径取走。
     */
    public static synchronized void stashPendingQuickLaunchPayload(String payload) {
        if (payload != null && !payload.isEmpty()) {
            pendingQuickLaunchPayload = payload;
        }
    }

    /** native 回调：C++ 侧 AndroidBridge::setQuickLaunchPayloadHandler 注册 */
    public static native void dispatchQuickLaunchPayload(String payload);

    /**
     * C++ 侧收到 onNewIntent 回调但 Qt 应用还没建好时（极窄窗口），
     * 把链接存回 pending，让启动完成后的兜底读取路径取走。
     */
    public static synchronized void stashPendingExternalUrl(String url) {
        if (url != null && !url.isEmpty()) {
            pendingExternalUrl = url;
        }
    }

    /** C++ 启动完成后取走冷启动链接（取走即清空，保证只处理一次） */
    public static synchronized String takePendingExternalUrl() {
        String url = pendingExternalUrl;
        pendingExternalUrl = null;
        return url;
    }

    /** native 回调：C++ 侧 AndroidBridge::setExternalUrlHandler 注册 */
    public static native void dispatchExternalUrl(String url);

    /** native 回调：内嵌登录窗口被用户关掉（C++ 侧 AndroidBridge 注册） */
    public static native void dispatchWebLoginClosed();

    /** native 回调：内嵌登录窗口里的页面打不开（C++ 侧 AndroidBridge 注册） */
    public static native void dispatchWebLoginError(String message);

    /** native 回调：内嵌网页窗口被用户关掉（C++ 侧 AndroidBridge 注册） */
    public static native void dispatchWebPageClosed();

    /** native 回调：内嵌网页窗口里的页面打不开（C++ 侧 AndroidBridge 注册） */
    public static native void dispatchWebPageError(String message);

    /** native 回调：内嵌网页窗口里点了下载（下载地址 / 建议文件名 / 所在页面） */
    public static native void dispatchWebPageDownload(String url, String fileName, String pageUrl);

    /**
     * 把一个快捷启动目标固定到手机桌面（系统会先弹确认框，用户点了「添加」才落图标）。
     *
     * @param context 调用方传入的 Activity 上下文
     * @param id      稳定 ID：同 ID 重新发送会更新桌面上已有的快捷方式
     * @param label   桌面图标下显示的名字
     * @param pngIcon PNG 图标字节（存档封面 / 服务器图标），可为 null（用应用图标兜底）
     * @param payload 快捷启动载荷 JSON
     * @return 是否成功发起固定请求（返回 true 时系统确认框应当已弹出）
     */
    public static boolean pinShortcut(Context context, String id, String label,
                                      byte[] pngIcon, String payload) {
        if (context == null || id == null || id.isEmpty()
                || label == null || label.isEmpty()
                || payload == null || payload.isEmpty()) {
            return false;
        }
        if (Build.VERSION.SDK_INT < MIN_PIN_SDK) {
            return false;
        }
        try {
            ShortcutManager shortcuts = context.getSystemService(ShortcutManager.class);
            if (shortcuts == null || !shortcuts.isRequestPinShortcutSupported()) {
                return false;
            }

            Intent launch = new Intent(Intent.ACTION_VIEW);
            launch.setClass(context, BlockBoxActivity.class);
            launch.putExtra(EXTRA_QUICK_LAUNCH, payload);
            launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);

            ShortcutInfo.Builder builder = new ShortcutInfo.Builder(context, id)
                    .setShortLabel(label)
                    .setLongLabel(label)
                    .setIntent(launch);
            Icon icon = shortcutIcon(context, pngIcon);
            if (icon != null) {
                builder.setIcon(icon);
            }
            // 回调 IntentSender 传 null：结果不回传，桌面图标有没有落由用户看得到
            shortcuts.requestPinShortcut(builder.build(), null);
            return true;
        } catch (Exception e) {
            Log.w(TAG, "pinShortcut failed: " + e);
            return false;
        }
    }

    /** PNG 字节 → 自适应图标；空字节退回应用自身图标（再拿不到就返回 null 用默认） */
    private static Icon shortcutIcon(Context context, byte[] pngIcon) {
        Bitmap bitmap = null;
        if (pngIcon != null && pngIcon.length > 0) {
            try {
                Bitmap decoded = BitmapFactory.decodeByteArray(pngIcon, 0, pngIcon.length);
                if (decoded != null) {
                    // 桌面图标尺寸有限，超大的封面图先压到 256 再交给自适应图标
                    bitmap = (decoded.getWidth() <= 256 && decoded.getHeight() <= 256)
                            ? decoded
                            : scaleToFit(decoded, 256);
                }
            } catch (Exception e) {
                Log.w(TAG, "decode shortcut icon failed: " + e);
            }
        }
        if (bitmap != null) {
            return Icon.createWithAdaptiveBitmap(bitmap);
        }
        try {
            return Icon.createWithResource(context, context.getApplicationInfo().icon);
        } catch (Exception e) {
            return null;
        }
    }

    /** 启动内置的 Rust 版（Starling/Sunrise，同包内）：由 LauncherActivity 拉起原生游戏。 */
    public static boolean launchEmbeddedRust(Activity activity) {
        if (activity == null) {
            return false;
        }
        try {
            Intent intent = new Intent();
            intent.setClassName(activity.getPackageName(), "io.github.juanluci.starling.LauncherActivity");
            intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
            activity.startActivity(intent);
            return true;
        } catch (Throwable error) {
            Log.w(TAG, "launchEmbeddedRust failed", error);
            return false;
        }
    }

    /** 等比缩到位图最长边不超过 maxSide */
    private static Bitmap scaleToFit(Bitmap source, int maxSide) {
        int longest = Math.max(source.getWidth(), source.getHeight());
        if (longest <= maxSide || longest <= 0) {
            return source;
        }
        float scale = (float) maxSide / (float) longest;
        int width = Math.max(1, Math.round(source.getWidth() * scale));
        int height = Math.max(1, Math.round(source.getHeight() * scale));
        Bitmap scaled = Bitmap.createScaledBitmap(source, width, height, true);
        if (scaled != source) {
            source.recycle();
        }
        return scaled;
    }
}
