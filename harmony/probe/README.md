# 鸿蒙运行时探针（P0）

一个独立的小 HAP，只做一件事：把「进程内 JVM + 游戏上屏」依赖的设备能力测出真实值。
它不依赖方块盒子主程序，也不依赖 Qt，纯 ArkTS + Native C++，装在任何鸿蒙设备 / 模拟器上都能跑。

## 它能测什么

| 按钮 / 触发 | 测的东西 | 为什么要测 |
| --- | --- | --- |
| 打开页面自动跑 | EGL / GLES：EGL 版本与扩展、GL 版本与渲染器、GL 扩展列表、surface 尺寸，并持续画出流动色块 | MobileGlues 要把桌面 OpenGL 翻译成 GLES，先得知道这台机器给的是 GLES2 还是 GLES3.x、有没有需要的扩展；色块在动才说明「原生 GL 能直接画进鸿蒙窗口」 |
| 「基础环境」 | ABI、页大小、CPU 数、`OH_GetSdkApiVersion`、设备类型、`/proc/self/maps` 可读性 | JVM 判断内存与线程时要读 /proc，缺了会直接起不来 |
| 「JIT 内存」 | `mmap(RWX)`、`mmap(RW)→mprotect(RWX)`、再降回 RW | 这是 OpenJDK 能不能开 JIT 的命门。拿不到可写可执行内存就只能解释执行，Minecraft 会慢到没法玩 |
| 「外部程序」 | `posix_spawn` 系统程序；在应用沙箱里写脚本再执行 | 决定还能不能走「下载 JDK 后 exec `bin/java`」这条路，还是必须做进程内 JVM |
| 「运行时链路」 | 真正走一遍游戏的运行时栈：`libglfw.so`（自研窗口层）→ EGL → `libgl4es.so`（GL 翻译层）→ 连续渲染 | 这是「能不能出画面」的验收：色块在动 + 日志里有 `gl4es GL_VERSION=` 就说明整条栈通了 |
| 「MobileGlues」 | 走新版/光影路线：`libmobileglues.so` 自己的 `egl*` 接口建上下文 → 清屏渲染 | 绿色色块在动 + 日志有 `mg EGL_VERSION=` / `mg GL_VERSION=`，说明 GL 3.2 翻译层能在这台机器上工作 |
| 「起 JVM」 | 用 `HarmonyJvmHost` 在进程内 `dlopen` 一份 JDK 并跑 `JavaProbe` | 验证 JDK 能不能在鸿蒙上起来、有没有 JIT（bench 耗时） |

### 推 JDK 与探针 jar（可选，「起 JVM」需要）

```powershell
$hdc = "D:\APP\DevEco Studio\DevEco Studio\sdk\default\openharmony\toolchains\hdc.exe"
# 目录结构：files/jdk/jre17（JDK 根，含 bin/lib）与 files/probe.jar
& $hdc shell mkdir -p /data/storage/el2/base/haps/entry/files/jdk
& $hdc file send -b com.blockbox.probe .\jdk17 /data/storage/el2/base/haps/entry/files/jdk/jre17
& $hdc file send -b com.blockbox.probe .\probe.jar /data/storage/el2/base/haps/entry/files/probe.jar
```

「起 JVM」写死读 `files/jdk/jre17` 与 `files/probe.jar`，所以路径要对上；JDK 用 `deps/harmony-runtime.json` 里那个 ohos 版 OpenJDK 即可（解压后根目录有 `bin/`、`lib/`）。

所有结果同时进 hilog（`TAG=BlockBoxProbe`）和界面，「导出报告」会把全部内容写到应用沙箱的
`files/probe-report.txt`，用一条 `hdc file recv` 就能取回。

## 构建

需要 DevEco Studio（本机为 SDK API 26）。一条命令：

```powershell
pwsh -File D:\BlockBox\C-BlockBox\harmony\probe\build-probe.ps1
```

产物：`out\BlockBoxProbe-<版本>.hap`（已用 SDK 自带 OpenHarmony 测试根证书签名，可装到开发者模式的设备 / 模拟器）。
HAP 里同时含 `arm64-v8a` 与 `x86_64` 两套 `libprobe.so`，真机与 x86_64 模拟器都能用。

## 安装与取证

```powershell
$hdc = "D:\APP\DevEco Studio\DevEco Studio\sdk\default\openharmony\toolchains\hdc.exe"
& $hdc install -r "D:\BlockBox\C-BlockBox\harmony\probe\out\BlockBoxProbe-0.1.0.hap"
& $hdc shell aa start -a EntryAbility -b com.blockbox.probe -m entry
# 看日志
& $hdc shell hilog -r; & $hdc shell hilog | Select-String BlockBoxProbe
# 取报告
& $hdc file recv /data/app/el2/100/base/com.blockbox.probe/haps/entry/files/probe-report.txt .\probe-report.txt
```

装不上时按顺序排查：设备是否开了开发者模式 / USB 调试；`hdc list targets` 是否能列出设备；
签名是否用的同一套测试根证书（本脚本默认就是）。

## 结论怎么读

- **JIT 内存两项都失败**：说明这台设备（或这份签名）没拿到可写可执行内存权限，
  Minecraft 只能解释执行，方案要改成「申请受限权限」或「换真机验证」。
- **只有 `mmap(RWX)` 失败、`mprotect` 成功**：正常且够用，OpenJDK 走的就是后者。
- **EGL 起不来 / 没有 window surface**：图形这层要先解决，JVM 再快也没用。
- **沙箱脚本能执行**：exec 路线可行，能省掉一部分 JNI 工作量；不能执行也在预期内，
  按进程内 JVM 设计继续。
