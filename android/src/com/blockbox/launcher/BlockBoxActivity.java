package com.blockbox.launcher;

import android.content.Intent;
import android.os.Bundle;
import android.view.Surface;
import android.view.SurfaceView;
import android.view.ViewGroup;
import android.widget.FrameLayout;

import org.qtproject.qt.android.bindings.QtActivity;

/**
 * 方块盒子主 Activity：继承 QtActivity，其余启动逻辑全部沿用 Qt 官方绑定实现。
 *
 * 仅在生命周期里把桌面快捷方式带来的 Intent 转交给 BlockBoxBridge：
 *  - 冷启动（进程被杀后点快捷方式）：载荷先存进 BlockBoxBridge 的 pending，
 *    等 C++ 侧启动完成后由 takePendingQuickLaunchPayload 统一取走；
 *  - 应用已在运行（singleTop 收到 onNewIntent）：直接回调 native 侧处理。
 *
 * 另外提供游戏画面用的 SurfaceView：安卓上 GLFW 不自己建窗口，
 * 必须由宿主给一块 Surface（C++ 侧转成 ANativeWindow 交给 libboat.so）。
 */
public class BlockBoxActivity extends QtActivity {
    /** 游戏画面画布（叠在启动器界面之上，默认不创建） */
    private SurfaceView gameSurfaceView;
    private FrameLayout gameSurfaceContainer;

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // 此时 Qt 还在初始化，不回调 C++，只把载荷暂存起来
        BlockBoxBridge.onActivityCreated(this, getIntent());
        try { SdlBridgeHelper.setActivity(this); } catch (Throwable ignored) { }
        // SDL 的 Android 端需要在「SDLActivity 生命周期」里完成初始化；
        // 我们的 Activity 是 QtActivity，不会走 SDLActivity.onCreate，只能手动补：
        // setupJNI（nativeSetupJNI 注册全部 JNI 绑定）+ initialize（静态状态复位）+ setContext(this)。
        try {
            Class<?> sdl = Class.forName("org.libsdl.app.SDL");
            sdl.getMethod("setupJNI").invoke(null);
            sdl.getMethod("initialize").invoke(null);
            sdl.getMethod("setContext", android.app.Activity.class).invoke(null, this);
        } catch (Throwable t) {
            android.util.Log.w("BlockBox", "SDL java init failed", t);
        }
        // 给还没跑过 JNI_OnLoad 的那份 libSDL3 补跑一次（用 ART 的 JavaVM、App 类加载器上下文），
        // 让 SDL 的 Android 后端能回调 org.libsdl.app.SDLActivity。
        // 轮询：libSDL3 一般要等游戏启动时才被加载出来，等它出现后再补跑 JNI_OnLoad。
        new Thread(new Runnable() {
            @Override
            public void run() {
                try {
                    for (int i = 0; i < 600; i++) {
                        if (nativeFixSdl()) {
                            break;
                        }
                        Thread.sleep(200);
                    }
                } catch (Throwable t) {
                    android.util.Log.w("BlockBox", "nativeFixSdl failed", t);
                }
            }
        }, "bb-sdlfix").start();
    }

    /** 实现在 libBlockBoxAndroid.so 里（HarmonyJvmHost.cpp）。返回 true 表示已处理过。 */
    public static native boolean nativeFixSdl();

    @Override
    public void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        // 换了新 Intent：后续 getIntent() 要拿到最新的（快捷方式载荷 / blockbox:// 回跳链接）
        setIntent(intent);
        // 应用已运行：再次点桌面快捷方式、或浏览器授权完回跳 blockbox:// 会走到这里
        BlockBoxBridge.onNewIntent(this, intent);
    }

    /**
     * 给游戏准备一块画布：在界面之上叠一个铺满窗口的 SurfaceView，返回它的 Surface。
     * 调用方（C++）拿到后交给 libboat.so → glfw → 游戏自己渲染到这块画布上。
     */
    public Surface showGameSurface() {
        runOnUiThread(() -> {
            if (gameSurfaceView == null) {
                // 优先用 SDL 自己的 SurfaceView：SDL3 的安卓窗口后端会按 SDLSurface 的接口
                // 去取缓冲区信息，用普通 SurfaceView 时它拿不到，表现为「没有 surface」。
                SurfaceView sdlView = null;
                try {
                    Class<?> cls = Class.forName("org.libsdl.app.SDLSurface");
                    java.lang.reflect.Constructor<?> ctor =
                            cls.getDeclaredConstructor(android.content.Context.class);
                    ctor.setAccessible(true);
                    sdlView = (SurfaceView) ctor.newInstance(this);
                } catch (Throwable ignored) {
                }
                gameSurfaceView = sdlView != null ? sdlView : new SurfaceView(this);
                FrameLayout container = new FrameLayout(this);
                gameSurfaceContainer = container;
                container.addView(gameSurfaceView, new FrameLayout.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
                addContentView(container, new ViewGroup.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
            }
            gameSurfaceView.setVisibility(SurfaceView.VISIBLE);
            // 游戏独占屏幕：把 Qt 界面这一层藏起来。
            // 否则启动器还在重绘，首页那个 3D 皮肤 QOpenGLWidget 会和游戏的 GL 上下文打架，
            // 真机/模拟器上都出现过 QThreadStorageData::get 空指针崩溃。
            android.view.View root = getWindow().getDecorView();
            if (root instanceof android.view.ViewGroup) {
                android.view.ViewGroup group = (android.view.ViewGroup) root;
                for (int i = 0; i < group.getChildCount(); ++i) {
                    android.view.View child = group.getChildAt(i);
                    if (child != gameSurfaceContainer) {
                        child.setVisibility(android.view.View.GONE);
                    }
                }
            }
        });

        // SurfaceView 的创建/布局是异步的：轮询到 Surface 可用为止（最多 5 秒）
        for (int i = 0; i < 200; ++i) {
            SurfaceView view = gameSurfaceView;
            Surface surface = view == null ? null : view.getHolder().getSurface();
            // 画布必须是「有效且已经量好尺寸」的：SDL 建窗口时会直接读宽高，
            // 尺寸还是 0 会让游戏判定窗口初始化失败。
            if (surface != null && surface.isValid() && view.getWidth() > 0 && view.getHeight() > 0) {
                // 把宿主 Activity 和这块画布交给 SDL 的 Java 层：
                // 游戏（MC 26.x）用的是 SDL3 后端，SDL 原生代码会通过
                // org.libsdl.app.SDLActivity.getContext()/getNativeSurface() 取画布，
                // 我们没继承 SDLActivity，所以这里手动外挂进去。
                try {
                    // 把这块 SDLSurface 登记成 SDL 的「当前画布」（静态字段），
                    // SDL 原生层读字段比调方法更直接。
                    Class<?> sdlCls = Class.forName("org.libsdl.app.SDLSurface");
                    if (sdlCls.isInstance(view)) {
                        Class<?> act = Class.forName("org.libsdl.app.SDLActivity");
                        java.lang.reflect.Field f = act.getDeclaredField("mSurface");
                        f.setAccessible(true);
                        f.set(null, view);
                    }
                } catch (Throwable ignored) {
                }
                try {
                    Class<?> sdl = Class.forName("org.libsdl.app.SDLActivity");
                    sdl.getMethod("setExternalContext", android.app.Activity.class)
                       .invoke(null, this);
                    sdl.getMethod("setExternalSurface", Surface.class)
                       .invoke(null, surface);
                } catch (Throwable ignored) {
                }
                return surface;
            }
            try {
                Thread.sleep(25);
            } catch (InterruptedException ignored) {
                Thread.currentThread().interrupt();
                break;
            }
        }
        return null;
    }

    /** 收起游戏画布（游戏退出或启动失败时调用） */
    public void hideGameSurface() {
        runOnUiThread(() -> {
            if (gameSurfaceView != null) {
                gameSurfaceView.setVisibility(SurfaceView.GONE);
            }
        });
    }

    @Override
    public void onBackPressed() {
        // 内嵌登录窗口开着时，返回键先关它（网页能后退就后退），别把整个启动器退了
        if (AuthWebWindow.handleBackPressed()) {
            return;
        }
        super.onBackPressed();
    }
}










