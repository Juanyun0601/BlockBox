# 构建鸿蒙版 libglfw.so（给 LWJGL / Minecraft 用）。
#   pwsh -File build-glfw-so.ps1 [-Abi all|arm64|x86_64]
# 产物：out\arm64-v8a\libglfw.so、out\x86_64\libglfw.so
param(
    [string]$Abi = 'all',
    [string]$OhosSdk = 'D:\BlockBox\qt-ohos\script\work\ohos-sdk\15\native'
)

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$clang = Join-Path $OhosSdk 'llvm\bin\clang++.exe'
$sysroot = Join-Path $OhosSdk 'sysroot'
if (-not (Test-Path $clang)) { Write-Host "[glfw] 缺少 OHOS clang: $clang"; exit 1 }

$targets = switch ($Abi) {
    'arm64' { @(@('aarch64-linux-ohos', 'arm64-v8a')) }
    'x86_64' { @(@('x86_64-linux-ohos', 'x86_64')) }
    default { @(@('aarch64-linux-ohos', 'arm64-v8a'), @('x86_64-linux-ohos', 'x86_64')) }
}

$src = Join-Path $here 'src\bb_glfw.cpp'
$inc = Join-Path $here 'include'

foreach ($t in $targets) {
    $triple = $t[0]
    $abiDir = Join-Path $here "out\$($t[1])"
    New-Item -ItemType Directory -Force -Path $abiDir | Out-Null
    $out = Join-Path $abiDir 'libglfw.so'
    $libDir = Join-Path $sysroot "usr\lib\$triple"

    Write-Host "  [glfw] 编译 $triple ..."
    & $clang "--target=$triple" "--sysroot=$sysroot" -std=c++17 -fPIC -shared -O2 -Wall -Wextra `
        "-I$inc" $src -o $out "-L$libDir" -lEGL -lGLESv2 -lnative_window
    if ($LASTEXITCODE -ne 0 -or -not (Test-Path $out)) { Write-Host "  [glfw] $triple 编译失败"; exit 1 }
    Write-Host ("  [glfw] -> {0} ({1:N0} KB)" -f $out, ((Get-Item $out).Length / 1KB))
}

Write-Host '  [glfw] 完成'
