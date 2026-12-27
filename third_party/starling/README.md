# Starling / Sunrise Android 引擎

方块盒子安卓端的 Rust 版（原 Starling / Horizon Android）直接内置了上游
[starling-client/starling](https://github.com/starling-client/starling) 0.9.3 的
Android 原生引擎和启动器资源，不再在运行时下载或安装独立的 Starling APK。

- `android/src/io/github/juanluci/starling/`：上游的 Android Java 桥接，按方块盒子的包名与资源做了最少的改动（R 引用、更新器关闭等）。
- `android/res/values/starling_colors.xml`、`diagnostics.xml`、`folders.xml`、`themes.xml` 与 `values-v31/themes.xml`：上游 Android 资源。
- 原生库（`android/libs/<abi>/*.so`）与引擎资产（`prepare-kit.zip`、`lowbudget.zip`、`StarlingVisuals.zip`、`diagnostic-fonts/`）由
  `android/sync_starling_engine.ps1` 在打包前从上游 0.9.3 安装包中取出，不随源码仓库提交。

上游代码与引擎按 Starling/Sunrise 的许可证提供（见同目录 `LICENSE` 与 `LICENSING.md`），
Required Notice 为：

> Required Notice: Copyright The Sunrise contributors (https://github.com/sunrise-org/sunrise)

方块盒子只做了接入和页面整合，没有修改或替换上游的游戏引擎行为。
