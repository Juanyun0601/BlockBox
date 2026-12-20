package com.movtery.zalithlauncher.bridge;

import android.app.Activity;

/** 兼容层：ZL2 的 pojavexec 原生库在窗口/退出事件里回调这个类。 */
public class ZLNativeInvoker {
    public static void a(String name, Activity activity) { }
    public static void b(Activity activity) { }
    public static void c(String a, String b, Activity activity) { }
    public static void jvmExit(int code, boolean crashed) { }
}
