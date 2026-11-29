# 交叉编译 gl4es（OpenGL 2.1 → GLES 翻译层）到鸿蒙。
#   pwsh -File build-gl4es-ohos.ps1 -SrcDir <gl4es 源码根目录>
# 产物：out\<abi>\libgl4es.so（源文件 libGL.so.1 改名，供 -Dorg.lwjgl.opengl.libname 指过去）
#
# 参考 AMCL 的 OHOS 配方：-DNOX11=ON -DNOEGL=ON -DNO_GBM=ON -DNO_INIT_CONSTRUCTOR=ON，
# C 标志带 -DNOX11 -DNOEGL -DNO_GBM -D__OHOS__，只构建 GL 目标。
param(
    [Parameter(Mandatory = $true)][string]$SrcDir,
    [string]$OhosSdk = 'D:\BlockBox\qt-ohos\script\work\ohos-sdk\15\native',
    [string]$Abi = 'arm64-v8a',
    [string]$DevecoSdk = 'D:\APP\DevEco Studio\DevEco Studio\sdk\default'
)

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$SrcDir = (Resolve-Path $SrcDir).Path

$clang = Join-Path $OhosSdk 'llvm\bin\clang.exe'
$sysroot = Join-Path $OhosSdk 'sysroot'
$cmake = Join-Path $DevecoSdk 'openharmony\native\build-tools\cmake\bin\cmake.exe'
$ninja = Join-Path $DevecoSdk 'openharmony\native\build-tools\cmake\bin\ninja.exe'
foreach ($p in @($clang, $cmake, $ninja, (Join-Path $SrcDir 'CMakeLists.txt'))) {
    if (-not (Test-Path $p)) { Write-Host "  [gl4es] 缺少: $p"; exit 1 }
}

$triple = if ($Abi -eq 'x86_64') { 'x86_64-linux-ohos' } else { 'aarch64-linux-ohos' }
$buildDir = Join-Path $here "build\$Abi"
$outDir = Join-Path $here "out\$Abi"
New-Item -ItemType Directory -Force -Path $buildDir, $outDir | Out-Null

# gl4es 把产物固定输出到 <源码>/lib，两个 ABI 共用一个输出路径会互相误用。
# 每次构建前清掉源码里的产物与本地缓存标记，保证一定重新链接。
$marker = Join-Path $buildDir 'abi.txt'
$known = if (Test-Path $marker) { (Get-Content $marker -Raw).Trim() } else { '' }
if ($known -ne $Abi) {
    Remove-Item $buildDir -Recurse -Force -ErrorAction SilentlyContinue
    New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
    Set-Content -Path $marker -Value $Abi -Encoding ascii
}
Remove-Item (Join-Path $SrcDir 'lib') -Recurse -Force -ErrorAction SilentlyContinue

$toolchain = Join-Path $buildDir 'ohos-toolchain.cmake'
$toolchainBody = @"
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER "$($clang -replace '\\','/')")
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_FIND_ROOT_PATH "$($sysroot -replace '\\','/')")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
"@
Set-Content -Path $toolchain -Value $toolchainBody -Encoding ascii

$cflags = "-O2 -fPIC -fvisibility=hidden -DNOX11 -DNOEGL -DNO_GBM -D__OHOS__ --target=$triple --sysroot=$($sysroot -replace '\\','/')"

Write-Host "  [gl4es] cmake configure ($Abi) ..."
& $cmake -G Ninja -S $SrcDir -B $buildDir "-DCMAKE_TOOLCHAIN_FILE=$toolchain" `
    "-DCMAKE_BUILD_TYPE=Release" `
    "-DCMAKE_MAKE_PROGRAM=$ninja" `
    -DNOX11=ON -DNOEGL=ON -DNO_GBM=ON -DNO_INIT_CONSTRUCTOR=ON `
    "-DCMAKE_C_FLAGS=$cflags"
if ($LASTEXITCODE -ne 0) { Write-Host '  [gl4es] configure 失败'; exit 1 }

Write-Host '  [gl4es] build target GL ...'
& $cmake --build $buildDir --target GL
if ($LASTEXITCODE -ne 0) { Write-Host '  [gl4es] 构建失败'; exit 1 }

# gl4es 的 CMakeLists 把产物固定输出到 <源码>/lib 下，不一定是构建目录
$candidates = @(
    (Join-Path $SrcDir 'lib\libGL.so.1'),
    (Join-Path $SrcDir 'lib\libGL.so')
)
$built = $candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $built) {
    $built = Get-ChildItem $buildDir -Recurse -Filter 'libGL.so*' -ErrorAction SilentlyContinue |
        Select-Object -First 1 -ExpandProperty FullName
}
if (-not $built) { Write-Host '  [gl4es] 没找到 libGL.so.1'; exit 1 }
$out = Join-Path $outDir 'libgl4es.so'
Copy-Item $built $out -Force

# 防呆：gl4es 的输出目录和源码树共用（<源码>/lib），两个 ABI 先后构建会互相覆盖，
# 所以复制完立刻把源码里的产物删掉，并按 ELF 头核一次架构，避免把 x86_64 当 arm64 发出去。
$bytes = [System.IO.File]::ReadAllBytes($out)
$machine = [int]$bytes[18] -bor ([int]$bytes[19] -shl 8)
$expected = if ($triple -eq 'x86_64-linux-ohos') { 62 } else { 183 }
if ($machine -ne $expected) {
    Write-Host "  [gl4es] 产物架构不对（e_machine=$machine，期望 $expected），已删除"
    Remove-Item $out -Force
    exit 1
}
Remove-Item (Join-Path $SrcDir 'lib') -Recurse -Force -ErrorAction SilentlyContinue

Write-Host ("  [gl4es] 完成: {0} ({1:N0} KB, e_machine={2})" -f $out, ((Get-Item $out).Length / 1KB), $machine)
