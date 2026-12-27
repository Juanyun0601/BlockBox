# 把安卓端图形层打成一个可下载的依赖包，并生成 deps/android-runtime.json 需要的片段。
#
#   pwsh -File pack_android_graphics.ps1 [-Abi arm64-v8a] [-DepId graphics-gl4es] [-Version 1.0.0]
#
# 图形层从安装包里移出去了：APK 不再内置窗口层、GL 翻译层与 LWJGL 原生库 / jar，
# 第一次用到时由客户端按 deps/android-runtime.json 下载本脚本打出的包。
#
# 包内容：
#   lib/    窗口层 libglfw.so + GL 翻译层 + LWJGL 安卓原生库 + SDL3 等运行库
#   lwjgl/  LWJGL 的 jar（通用 jar 放 deps/android-graphics-src/lwjgl，
#           按架构编译的 lwjgl-*-merged-modules.jar 放 deps/android-graphics-src/<abi>/lwjgl）
#
# 产物：graphics-<渲染层>-android-<abi>.tar.gz。
# 传完后把下面的输出填进 deps/android-runtime.json 的对应项，并把 available 改成 true。
param(
    [string]$Abi = 'arm64-v8a',
    [string]$DepId = 'graphics-gl4es',
    [string]$Version = '1.0.0',
    [string]$OutDir = '',
    [string]$PublicUrl = ''
)

$ErrorActionPreference = 'Stop'

$knownAbis = @('arm64-v8a', 'x86_64')
if ($knownAbis -notcontains $Abi) {
    throw "不支持的架构：$Abi（当前只有 $($knownAbis -join ', ')）"
}

$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo = Resolve-Path (Join-Path $here '..')
$nativeDir = Join-Path $repo "third_party\zalith\libs\$Abi"
$glfwLib = Join-Path $repo "android\glfw\out\$Abi\libglfw.so"
$commonJarDir = Join-Path $repo 'deps\android-graphics-src\lwjgl'
$abiJarDir = Join-Path $repo "deps\android-graphics-src\$Abi\lwjgl"

if (-not (Test-Path $glfwLib)) {
    Write-Host "[图形包] 缺少窗口层: $glfwLib（先跑 android/glfw/build-glfw-so.ps1 -Abi $Abi）"
    exit 1
}

# GL 翻译层：GL4ES 包带 ng_gl4es，MobileGlues 包带 libMobileGlues.so（没有就说明还没编）
$glLibs = switch -Wildcard ($DepId) {
    '*mobileglues*' { @('libMobileGlues.so') }
    default { @('libng_gl4es.so', 'libgl4es_114.so', 'libshaderconv.so') }
}
# LWJGL 原生库与同一套运行库，缺了游戏起不来
$lwjglLibs = @(
    'liblwjgl.so', 'liblwjgl_opengl.so', 'liblwjgl_stb.so', 'liblwjgl_tinyfd.so',
    'liblwjgl_vma.so', 'liblwjgl_nanovg.so', 'liblwjgl_spng.so',
    'libopenal.so', 'libSDL3.so', 'libc++_shared.so', 'libfreetype.so',
    'libshaderc.so', 'libjnidispatch.so'
)
$required = @($glLibs) + $lwjglLibs

$missing = @()
foreach ($name in $required) {
    if (-not (Test-Path (Join-Path $nativeDir $name))) {
        $missing += $name
    }
}
if ($missing.Count -gt 0) {
    Write-Host ("[图形包] $Abi 缺少原生库: {0}" -f ($missing -join ', '))
    Write-Host '[图形包] 图形层已不再内置，缺库时打出来的包装上也用不了，先补齐再打。'
    exit 1
}

$stage = Join-Path $here ".tmp-android-graphics-$Abi"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
$libStage = Join-Path $stage 'lib'
$jarStage = Join-Path $stage 'lwjgl'
New-Item -ItemType Directory -Force -Path $libStage | Out-Null
New-Item -ItemType Directory -Force -Path $jarStage | Out-Null

Copy-Item $glfwLib (Join-Path $libStage 'libglfw.so') -Force
$copied = @('libglfw.so')
foreach ($name in $required) {
    Copy-Item (Join-Path $nativeDir $name) (Join-Path $libStage $name) -Force
    $copied += $name
}
Write-Host ("  [图形包] 原生库 {0} 个: {1}" -f $copied.Count, ($copied -join ', '))

# LWJGL jar：通用 jar + 本架构的 merged-modules.jar
$jarCount = 0
foreach ($dir in @($commonJarDir, $abiJarDir)) {
    if (-not (Test-Path $dir)) { continue }
    Get-ChildItem $dir -Filter '*.jar' -File | ForEach-Object {
        Copy-Item $_.FullName (Join-Path $jarStage $_.Name) -Force
        $jarCount++
    }
}
if ($jarCount -eq 0 -or -not (Test-Path (Join-Path $jarStage 'lwjgl.jar'))) {
    Write-Host '[图形包] 找不到 LWJGL jar（deps/android-graphics-src 里的 LWJGL 源文件缺失）'
    exit 1
}
Write-Host "  [图形包] LWJGL jar 共 $jarCount 个"

if (-not $OutDir) { $OutDir = Join-Path $here 'android-graphics-out' }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$archive = Join-Path $OutDir ("{0}-android-{1}.tar.gz" -f $DepId, $Abi)
if (Test-Path $archive) { Remove-Item -Force $archive }

& tar -czf $archive -C $stage 'lib' 'lwjgl'
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $archive)) { Write-Host '[图形包] tar 失败'; exit 1 }
Remove-Item -Recurse -Force $stage

$size = (Get-Item $archive).Length
$sha = (Get-FileHash -Algorithm SHA256 -Path $archive).Hash.ToLower()
$url = if ($PublicUrl) { $PublicUrl } else { "https://github.com/Juanyun0601/BlockBox/releases/download/deps-$DepId/$([System.IO.Path]::GetFileName($archive))" }

Write-Host ''
Write-Host ("  [图形包] 产物: {0}（{1:N1} MB）" -f $archive, ($size / 1MB))
Write-Host ("  [图形包] SHA256: {0}" -f $sha)
Write-Host ''
Write-Host '  —— 填进 deps/android-runtime.json（kind: "graphics"），并把 available 改成 true ——'
Write-Host ("    `"version`": `"{0}`"," -f $Version)
Write-Host '    "available": true,'
Write-Host ("    `"packages`": {{ `"{0}`": {{ `"url`": `"{1}`", `"size`": {2}, `"sha256`": `"{3}`" }} }}" -f $Abi, $url, $size, $sha)
