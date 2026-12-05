# HarmonyJavaProbe 主机回归

验证「鸿蒙端不 exec、只按文件认 JDK」这条判据（`utils/harmony/HarmonyJavaProbe.h`）：
能读 `release` 里的版本、release 缺失时按目录名兜底、缺 `libjvm.so` 的目录会被拒绝、
ELF 位数识别正确。

不需要鸿蒙设备，也不需要 JDK：

```powershell
cd D:\BlockBox\C-BlockBox\tests\harmony_java_probe_test
& "D:\APP\Qt\6.11.1\mingw_64\bin\qmake.exe" harmony_java_probe_test.pro -spec win32-g++ CONFIG+=release
$env:Path = "D:\APP\Qt\Tools\mingw1310_64\bin;" + $env:Path
mingw32-make -j4
.\release\harmony_java_probe_test.exe
```

期望输出 `ALL PASS (0)`（9 项断言）。改了探测逻辑后先跑这一套，再打鸿蒙包。

说明：测试里给 `bb::harmony::JvmHost::ValidateJdkTree` 打了一个只认文件的桩，
真实实现在 `utils/harmony/HarmonyJvmHost.cpp`（只在 `HARMONY_OS` 构建里编译），
所以这里可以脱离鸿蒙工具链单独跑。
