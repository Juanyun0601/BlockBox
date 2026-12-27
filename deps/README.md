# 移动端运行依赖清单

启动器在移动设备（安卓 / 鸿蒙）上检查更新时，除了检查自身版本，还会拉取本目录下的
依赖清单，把「启动器更新」和「运行依赖更新」合并到同一个窗口里展示。用户点
「一键安装运行依赖」后，启动器会下载、校验、解压依赖包到应用数据目录，
不需要用户手动解压或配置。

> **位置要求**：客户端默认读
> `https://raw.githubusercontent.com/Juanyun0601/BlockBox/main/deps/<平台>-runtime.json`，
> 所以本目录必须位于仓库根（`C-BlockBox/deps/`）并推到 `main` 分支。
> 以前这份文件放在仓库外面，线上地址一直是 404，手机端「检查运行依赖」必然失败。

清单按平台分开，因为两边的 Java 运行时不能混用：

| 平台 | 清单文件 | 下载包 abi 键 |
| --- | --- | --- |
| 安卓 | `android-runtime.json` | `arm64-v8a`、`x86_64`、`armeabi-v7a`、`x86` |
| 鸿蒙 | `harmony-runtime.json` | `harmony-arm64-v8a`、`ohos-arm64`、`ohos-arm64-v8a` |

鸿蒙端只认带 `harmony-` / `ohos-` 前缀的架构键，避免把安卓或桌面 Linux 的 JDK 装到鸿蒙设备上
（装上了也跑不起来）。如果某个包两端确实都能用，用 `default` 作为通用键即可。

也可以在设置里把 `runtime_deps_manifest` 设置项改成其他地址（便于本地调试）。

## 字段说明

| 字段 | 说明 |
| --- | --- |
| `id` | 依赖唯一标识，同时作为安装目录名，只能用字母、数字和 `-` |
| `name` | 显示名称 |
| `kind` | `java` 表示装到 Java 运行目录（启动器会自动扫描到），`graphics` 表示图形层包（安卓），`runtime` 表示装到通用运行库目录 |
| `version` | 最新版本号，客户端用它和本地已安装版本比较 |
| `required` | 是否必需依赖（仅用于展示上的强调） |
| `available` | 有没有可下载的包。**没准备好包时必须写 `false`**，客户端会把该项显示成「官方包尚未发布」并不提供安装按钮；不写默认 `true` |
| `note` | 配合 `available:false` 的一句话说明，会原样显示在界面和更新窗口里 |
| `description` | 一句话说明 |
| `packages` | 按 CPU 架构给下载地址，支持 `arm64-v8a`、`x86_64`、`armeabi-v7a`、`x86`，鸿蒙可用 `harmony-arm64-v8a` / `ohos-arm64`，也可以用 `default` 作为通用项 |
| `packages.*.url` | 依赖包下载地址，支持 `.zip` 与 `.tar.gz` |
| `packages.*.size` | 文件字节数，填 0 表示不校验大小 |
| `packages.*.sha256` | 文件 SHA-256，留空表示不校验；建议填写 |

## 安装位置

- `kind: "java"` → `<应用内部目录>/BlockBox/java/<id>`，启动器扫描 Java 时会把这里每个
  子目录都当作候选运行时（要求存在 `bin/java`）。
- `kind: "graphics"` → `<应用内部目录>/BlockBox/graphics/<id>`；图形层现在只从这里来
  （见下面「安卓图形层」）。
- `kind: "runtime"` → `<应用内部目录>/BlockBox/runtime/<id>`。

> **安卓必须装内部目录**（`/data/user/0/<包名>/files`）：放 `/storage/emulated/0`
> （包括应用专属外部目录）时，`libjvm.so` 会被 linker 的 namespace 拦住，
> dlopen 直接报 `is not accessible for namespace "classloader-namespace"`。
> 真机（HONOR X10 / Android 10）实测过：同一份 JRE 在外部目录起不来、搬到内部目录立刻成功。

安装完成后会在目录里写入 `.blockbox-dependency.json` 记录版本，卸载或更新都以它为准。
安装时会自动给 `bin/` 下的文件补上可执行权限。

## 发布新版本

1. 把新的依赖包上传到 GitHub Releases（示例里的地址形如
   `https://github.com/Juanyun0601/BlockBox/releases/download/deps-jre21/harmony-arm64-v8a.tar.gz`）。
2. 修改对应清单里该依赖的 `available`、`note`、`packages`（`url` / `size` / `sha256`）、`version`。
3. 跑一遍 `软件发布/packaging/check_runtime_deps.ps1`，确认清单地址和每个包地址都能访问、
   大小与清单一致（发布前检查里也会自动跑）。
4. 提交到 `main` 分支，用户下次检查更新时就会看到这一项可安装/可更新。

打包工具：鸿蒙用 `deps/pack_harmony_jdk.ps1`，安卓用 `deps/pack_android_jre.ps1`
（都只认 `.tar.gz` / `.zip`，启动器自带的解压没有 xz 支持）。

## 安卓图形层

安卓没有桌面 OpenGL，Java 版要靠一层「图形层」才能出画面，它由三部分组成：

| 部分 | 文件 | 说明 |
| --- | --- | --- |
| 窗口层 | `libglfw.so` | LWJGL 的 GLFW 绑定只认这个名字；源码与鸿蒙版共用 `harmony/glfw/src/bb_glfw.cpp`，安卓后端画在启动器给的 SurfaceView 上 |
| GL 翻译层 | `libng_gl4es.so`（GL4ES）/ `libMobileGlues.so`（MobileGlues） | 把电脑版 OpenGL 翻译成手机的 OpenGL ES；1.17 起必须 MobileGlues |
| LWJGL 原生库 | `liblwjgl*.so`、`libopenal.so` | 游戏引擎自己的 native 库 |

- 这套库不再随安装包内置（`BlockBox.pro` 不再把它们挂进 `ANDROID_EXTRA_LIBS`）：
  第一次用手机 Java 版时，新手引导或「设置 → 图形层」会按依赖清单下载
  `graphics-gl4es`（arm64-v8a / x86_64 各一份），装好后启动游戏会自动铺开使用。
- 发布 / 更新图形层：用 `deps/pack_android_graphics.ps1 -Abi <abi>` 打包，把生成的两个
  `graphics-gl4es-android-<abi>.tar.gz` 上传到 GitHub Releases 的 `deps-graphics-gl4es`
  标签，再把 `android-runtime.json` 里的 `available`、`size`、`sha256` 更新（当前清单已按
  本地打出的包填好）。图形层 jar 的源文件在 `deps/android-graphics-src/`，原生库在
  `third_party/zalith/libs/<abi>/`。
- 重新编窗口层：`pwsh -File android/glfw/build-glfw-so.ps1 -Abi all`（需要 NDK）。
- 用户可选的渲染层与画面参数在「设置 → 图形层」，存于 `mobile/graphics/*`，
  启动时由 `utils/android/AndroidGraphicsLayer` 换算成 JVM 参数与 gl4es 环境变量。

## 已知限制

- **安卓**：不能 exec 应用数据目录里的二进制（Android 10+ 的 W^X 限制），所以走的是
  **进程内 JVM**——dlopen `lib/jvm` 的 `libjvm.so` + `JNI_CreateJavaVM`，实现在
  `utils/harmony/HarmonyJvmHost.cpp`（鸿蒙与安卓共用）。这条路已在 HONOR X10
  （Android 10 / arm64-v8a）真机上验证：`java.version = 1.8.0_272`、`os.arch = aarch64`。
- **鸿蒙**是 OpenHarmony 的 musl 环境，必须使用专门构建的 ohos JDK，不能直接用安卓或桌面 Linux 的 JDK。

