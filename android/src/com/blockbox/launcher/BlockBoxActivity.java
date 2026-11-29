package com.blockbox.launcher;

import android.content.Intent;
import android.os.Bundle;

import org.qtproject.qt.android.bindings.QtActivity;

/**
 * 方块盒子主 Activity：继承 QtActivity，其余启动逻辑全部沿用 Qt 官方绑定实现。
 *
 * 仅在生命周期里把桌面快捷方式带来的 Intent 转交给 BlockBoxBridge：
 *  - 冷启动（进程被杀后点快捷方式）：载荷先存进 BlockBoxBridge 的 pending，
 *    等 C++ 侧启动完成后由 takePendingQuickLaunchPayload 统一取走；
 *  - 应用已在运行（singleTop 收到 onNewIntent）：直接回调 native 侧处理。
 */
public class BlockBoxActivity extends QtActivity {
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
}
