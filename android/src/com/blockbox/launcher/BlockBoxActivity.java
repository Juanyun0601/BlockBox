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

    @Override
    public void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        // 此时 Qt 还在初始化，不回调 C++，只把载荷暂存起来
        BlockBoxBridge.onActivityCreated(this, getIntent());
    }

    @Override
    public void onNewIntent(Intent intent) {
        super.onNewIntent(intent);
        // 应用已运行：再次点桌面快捷方式会走到这里，直接推给 C++
        BlockBoxBridge.onNewIntent(this, intent);
    }

    /**
     * 给游戏准备一块画布：在界面之上叠一个铺满窗口的 SurfaceView，返回它的 Surface。
     * 调用方（C++）拿到后交给 libboat.so → glfw → 游戏自己渲染到这块画布上。
     */
    public Surface showGameSurface() {
        runOnUiThread(() -> {
            if (gameSurfaceView == null) {
                gameSurfaceView = new SurfaceView(this);
                FrameLayout container = new FrameLayout(this);
                container.addView(gameSurfaceView, new FrameLayout.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
                addContentView(container, new ViewGroup.LayoutParams(
                        ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
            }
            gameSurfaceView.setVisibility(SurfaceView.VISIBLE);
        });

        // SurfaceView 的创建/布局是异步的：轮询到 Surface 可用为止（最多 5 秒）
        for (int i = 0; i < 200; ++i) {
            SurfaceView view = gameSurfaceView;
            Surface surface = view == null ? null : view.getHolder().getSurface();
            if (surface != null && surface.isValid()) {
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
}
