# 交叉编译 MobileGlues（OpenGL 3.2 → GLES，覆盖 MC 1.13+ 与光影）到鸿蒙。
#   pwsh -File build-mobileglues-ohos.ps1 -SrcDir <MobileGlues-cpp 目录>
# 产物：out\<abi>\libmobileglues.so
#
# 前置：源码树里的 3rdparty/glslang、3rdparty/SPIRV-Cross、3rdparty/xxhash、include/ska
# 必须是真实内容（上游用 git submodule，tarball 里是空的）；PROFILING 默认关，
# 所以不需要 perfetto。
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
$clangxx = Join-Path $OhosSdk 'llvm\bin\clang++.exe'
$sysroot = Join-Path $OhosSdk 'sysroot'
$cmake = Join-Path $DevecoSdk 'openharmony\native\build-tools\cmake\bin\cmake.exe'
$ninja = Join-Path $DevecoSdk 'openharmony\native\build-tools\cmake\bin\ninja.exe'
foreach ($p in @($clang, $clangxx, $cmake, $ninja, (Join-Path $SrcDir 'CMakeLists.txt'))) {
    if (-not (Test-Path $p)) { Write-Host "  [mg] 缺少: $p"; exit 1 }
}
foreach ($sub in @('3rdparty\glslang\CMakeLists.txt', '3rdparty\SPIRV-Cross\CMakeLists.txt', 'include\ska\flat_hash_map.hpp')) {
    if (-not (Test-Path (Join-Path $SrcDir $sub))) {
        Write-Host "  [mg] 缺少依赖: $sub（子模块没拉下来？）"
        exit 1
    }
}

$triple = if ($Abi -eq 'x86_64') { 'x86_64-linux-ohos' } else { 'aarch64-linux-ohos' }
# 构建目录放系统临时目录：ninja 在仓库目录里做日志 recompaction 会被文件锁/杀软拦住
# （实测报 "failed recompaction: Permission denied"），换到 TEMP 就正常。
$buildDir = Join-Path $env:TEMP "bb-mg-build-$Abi"
$outDir = Join-Path $here "out\$Abi"
New-Item -ItemType Directory -Force -Path $buildDir, $outDir | Out-Null

$toolchain = Join-Path $buildDir 'ohos-toolchain.cmake'
@"
set(CMAKE_SYSTEM_NAME Linux)
set(CMAKE_SYSTEM_PROCESSOR aarch64)
set(CMAKE_C_COMPILER "$($clang -replace '\\','/')")
set(CMAKE_CXX_COMPILER "$($clangxx -replace '\\','/')")
set(CMAKE_C_COMPILER_WORKS 1)
set(CMAKE_CXX_COMPILER_WORKS 1)
set(CMAKE_FIND_ROOT_PATH "$($sysroot -replace '\\','/')")
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
"@ | Set-Content -Path $toolchain -Encoding ascii

$sysUnix = $sysroot -replace '\\','/'
$common = "--target=$triple --sysroot=$sysUnix -fPIC -O2"

Write-Host "  [mg] cmake configure ($Abi) ..."
& $cmake -G Ninja -S $SrcDir -B $buildDir "-DCMAKE_TOOLCHAIN_FILE=$toolchain" `
    "-DCMAKE_BUILD_TYPE=Release" "-DCMAKE_MAKE_PROGRAM=$ninja" `
    "-DCMAKE_C_FLAGS=$common" "-DCMAKE_CXX_FLAGS=$common" `
    -DANDROID=OFF -DPROFILING=OFF
if ($LASTEXITCODE -ne 0) { Write-Host '  [mg] configure 失败'; exit 1 }

Write-Host '  [mg] build ...'
& $cmake --build $buildDir -j 8
if ($LASTEXITCODE -ne 0) { Write-Host '  [mg] 构建失败'; exit 1 }

$built = Get-ChildItem $buildDir -Recurse -Include 'libmobileglues.so','libMobileGlues.so','libGL.so*' -ErrorAction SilentlyContinue |
    Select-Object -First 1 -ExpandProperty FullName
if (-not $built) { Write-Host '  [mg] 没找到产物 so'; exit 1 }
$out = Join-Path $outDir 'libmobileglues.so'
Copy-Item $built $out -Force
Write-Host ("  [mg] 完成: {0} ({1:N0} KB)" -f $out, ((Get-Item $out).Length / 1KB))
