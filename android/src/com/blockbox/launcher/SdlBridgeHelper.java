package com.blockbox.launcher;

import android.app.Activity;
import java.lang.reflect.Field;

/**
 * 兼容 ZL2 的 pojavexec 回调桥：SDL 的 Java 初始化由它完成。
 *
 * pojavexec 里的 nativeNotifyLauncher 会回调 CallbackBridge.notifyLauncher(int, int[])，
 * 原实现（ZL2）会在里面加载 SDL3、设置 JNI、把 SDLSurface 挂上；
 * 我们的 CallbackBridge 是 LWJGL 3.4.1 的原版，没有这段逻辑，所以在打包时把
 * notifyLauncher 改成了调用这里的 notifyLauncher()。
 */
public class SdlBridgeHelper {
    private static Activity sActivity;
    private static boolean sSdlInitialized = false;

    public static void setActivity(Activity activity) {
        sActivity = activity;
    }

    private static void trace(String msg) {
        try {
            if (sActivity == null) return;
            java.io.File dir = sActivity.getExternalFilesDir(null);
            if (dir == null) return;
            java.io.File out = new java.io.File(dir, "sdl_bridge.txt");
            java.io.FileOutputStream fos = new java.io.FileOutputStream(out, true);
            fos.write((System.currentTimeMillis() + " " + msg + "\n").getBytes("UTF-8"));
            fos.close();
        } catch (Throwable ignored) { }
    }

    public static boolean markSdlInitialized() {
        if (sSdlInitialized) {
            return false;
        }
        sSdlInitialized = true;
        return true;
    }

    public static void clearSdlInitialized() {
        sSdlInitialized = false;
    }

    public static boolean setupJNI() {
        try {
            Class<?> sdl = Class.forName("org.libsdl.app.SDL");
            sdl.getMethod("setupJNI").invoke(null);
            sdl.getMethod("initialize").invoke(null);
            if (sActivity != null) {
                sdl.getMethod("setContext", Activity.class).invoke(null, sActivity);
            }
            return true;
        } catch (Throwable t) {
            android.util.Log.w("BlockBox", "SdlBridgeHelper.setupJNI failed", t);
            return false;
        }
    }

    /** 对应 ZL2 的 CallbackBridge.notifyLauncher：初始化 SDL 的 Java 侧并把画布挂上。 */
    public static boolean notifyLauncher() {
        trace("notifyLauncher called");
        if (!markSdlInitialized()) {
            return true;   // 已经初始化过
        }
        try {
            trace("loading SDL3");
            System.loadLibrary("SDL3");
            trace("SDL3 loaded; setupJNI");
            setupJNI();
            trace("setupJNI done");
            Class<?> act = Class.forName("org.libsdl.app.SDLActivity");
            Field f = act.getDeclaredField("mSurface");
            f.setAccessible(true);
            Object surface = f.get(null);
            if (surface != null) {
                surface.getClass().getMethod("surfaceChanged").invoke(surface);
            }
            trace("notifyLauncher done ok");
            return true;
        } catch (Throwable t) {
            trace("notifyLauncher failed: " + t);
            android.util.Log.w("BlockBox", "SdlBridgeHelper.notifyLauncher failed", t);
            sSdlInitialized = false;
            return false;
        }
    }
}

