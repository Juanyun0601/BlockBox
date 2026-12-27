package com.blockbox.launcher;

import android.content.Intent;
import android.os.Bundle;
import android.util.Log;

import org.libsdl.app.SDLActivity;

/**
 * 分进程方案里的「游戏进程」活动（android:process=":game"）。
 *
 * 本类直接继承 SDLActivity：SDL3 的 Java 胶水（SDLActivity/SDLSurface/SDL...）在这里
 * 是原汁原味的用法，不需要再手工灌 JNI 状态；而启动器（Qt 界面）在另一个进程里，
 * 两边的 EGL/GL 上下文、ART 线程状态互不干扰。
 *
 * SDLActivity.onCreate 会完成 SDL 的 Java 侧初始化并建好 SDLSurface；
 * 这里只把 SDLActivity.main() 改写成「起嵌入式 JVM 跑游戏主类」。
 */
public class GameActivity extends SDLActivity {
    private static final String TAG = "BlockBoxGame";

    static {
        System.loadLibrary("bbgame");
    }

    public static native int nativeStartGame(String jvmPath, String argsPath,
            String mainClass, String appArgsPath, String envPath);

    public static native boolean nativeFixSdl();

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // 游戏（嵌入式 JVM）加载的那份 libSDL3.so 需要补 JNI_OnLoad / nativeSetupJNI，
        // 这份轮询线程负责补；补完就不用再管了。
        Thread t = new Thread(new Runnable() {
            @Override
            public void run() {
                for (int i = 0; i < 900; ++i) {
                    try {
                        nativeFixSdl();
                    } catch (Throwable ignored) {
                    }
                    try {
                        Thread.sleep(200);
                    } catch (InterruptedException e) {
                        return;
                    }
                }
            }
        }, "bb-sdlfix-game");
        t.setDaemon(true);
        t.start();
    }

    @Override
    protected void main() {
        final Intent it = getIntent();
        final String jvmPath = it.getStringExtra("bb.jvmPath");
        final String argsPath = it.getStringExtra("bb.argsPath");
        final String mainClass = it.getStringExtra("bb.mainClass");
        final String appArgsPath = it.getStringExtra("bb.appArgsPath");
        final String envPath = it.getStringExtra("bb.envPath");
        final String exitFile = it.getStringExtra("bb.exitFile");
        int code = 13;
        try {
            code = nativeStartGame(jvmPath, argsPath, mainClass, appArgsPath, envPath);
        } catch (Throwable t2) {
            Log.w(TAG, "nativeStartGame failed", t2);
        }
        // 给启动器留个退出标记（正常退出 / JVM 报错都会走到这里）
        try {
            if (exitFile != null) {
                java.io.FileWriter w = new java.io.FileWriter(exitFile, false);
                w.write(Integer.toString(code));
                w.close();
            }
        } catch (Throwable ignored) {
        }
        finish();
    }
}
