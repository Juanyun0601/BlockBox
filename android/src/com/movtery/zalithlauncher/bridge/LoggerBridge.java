package com.movtery.zalithlauncher.bridge;

/** 兼容层：ZL2 的 pojavexec 原生库会回调这个类（日志桥）。 */
public class LoggerBridge {
    public static void appendInfo(String msg) { }
    public static void appendTitle(String title) { }
    public static native void append(String msg);
}
