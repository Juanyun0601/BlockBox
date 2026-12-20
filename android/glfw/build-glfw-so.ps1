# 构建安卓版 libglfw.so（给 LWJGL / Minecraft 用的窗口层）。
#
# 源码与鸿蒙版是同一份（harmony/glfw/src/bb_glfw.cpp），只是安卓后端换成
# ANativeWindow：窗口由启动器把 Activity 上的 SurfaceView 交进来
# （见 bb_glfw_android_set_window），输入走队列在游戏线程派发。
#
#   pwsh -File build-glfw-so.ps1 [-Abi all|arm64|x86_64] [-Ndk <NDK 目录>]
#
# 产物：out\<abi>\libglfw.so。打包脚本会把它放进 APK 的 lib\<abi>\，
# android-deploy 通过 BlockBox.pro 的 ANDROID_EXTRA_LIBS 带上。
param(
    [string]$Abi = 'all',
    [string]$Ndk = 'D:\APP\Android\Sdk\ndk\27.2.12479018'
)

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo = Resolve-Path (Join-Path $here '..\..')
$clang = Join-Path $Ndk 'toolchains\llvm\prebuilt\windows-x86_64\bin\clang++.exe'
if (-not (Test-Path $clang)) { Write-Host "[glfw] 缺少 NDK clang++: $clang"; exit 1 }

$targets = switch ($Abi) {
    'arm64' { ,@([pscustomobject]@{ Triple = 'aarch64-linux-android28'; Abi = 'arm64-v8a' }) }
    'x86_64' { ,@([pscustomobject]@{ Triple = 'x86_64-linux-android28'; Abi = 'x86_64' }) }
    default {
        ,@(
            [pscustomobject]@{ Triple = 'aarch64-linux-android28'; Abi = 'arm64-v8a' },
            [pscustomobject]@{ Triple = 'x86_64-linux-android28'; Abi = 'x86_64' }
        )
    }
}

# 源码与头文件跟鸿蒙版共用：一套 GLFW 兼容层，两个平台各挑自己的后端
$src = Join-Path $repo 'harmony\glfw\src\bb_glfw.cpp'
$inc = Join-Path $repo 'harmony\glfw\include'
if (-not (Test-Path $src)) { Write-Host "[glfw] 找不到源码: $src"; exit 1 }

foreach ($t in $targets) {
    $triple = $t.Triple
    $abiDir = Join-Path $here "out\$($t.Abi)"
    New-Item -ItemType Directory -Force -Path $abiDir | Out-Null
    $out = Join-Path $abiDir 'libglfw.so'

    Write-Host "  [glfw] 编译 $triple ..."
    & $clang "--target=$triple" -std=c++17 -fPIC -shared -O2 -Wall -Wextra `
        "-Wl,-soname,libglfw.so" "-I$inc" $src -o $out `
        -lEGL -lGLESv2 -llog -landroid -ldl
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $out)) { Write-Host "  [glfw] $triple 编译失败"; exit 1 }
    Write-Host ("  [glfw] -> {0} ({1:N0} KB)" -f $out, ((Get-Item $out).Length / 1KB))
}

Write-Host '  [glfw] 完成'
