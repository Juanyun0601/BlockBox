# 把安卓端图形层打成一个可下载的依赖包，并生成 deps/android-runtime.json 需要的片段。
#
#   pwsh -File pack_android_graphics.ps1 [-Abi arm64-v8a] [-DepId graphics-gl4es] [-Version 1.0.0]
#
# 包内容 = 窗口层 libglfw.so（android/glfw/out/<abi>/，先跑 android/glfw/build-glfw-so.ps1）
#        + GL 翻译层与 LWJGL 原生库（third_party/zalith/libs/）
# 产物：graphics-<渲染层>-android-<abi>.tar.gz，里面是一个 lib/ 目录。
#
# 说明：安装包里已经内置了同一套图形层，用户开箱就能启动；这个包是给
# 「设置 → 图形层」的更新通道准备的，上传到 GitHub Releases 后把清单里的
# available 改成 true 才会对用户可见。
param(
    [string]$Abi = 'arm64-v8a',
    [string]$DepId = 'graphics-gl4es',
    [string]$Version = '1.0.0',
    [string]$OutDir = '',
    [string]$PublicUrl = ''
)

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$repo = Resolve-Path (Join-Path $here '..')

$glfwDir = Join-Path $repo "android\glfw\out\$Abi"
$zalithDir = Join-Path $repo 'third_party\zalith\libs'

$glfwLib = Join-Path $glfwDir 'libglfw.so'
if (-not (Test-Path $glfwLib)) {
    Write-Host "[图形包] 缺少窗口层: $glfwLib（先跑 android/glfw/build-glfw-so.ps1）"
    exit 1
}

# GL 翻译层：GL4ES 包带 ng_gl4es，MobileGlues 包带 libMobileGlues.so（没有就说明还没编）
$glLibs = switch -Wildcard ($DepId) {
    '*mobileglues*' { @('libMobileGlues.so') }
    default { @('libng_gl4es.so', 'libgl4es_114.so', 'libshaderconv.so') }
}
$lwjglLibs = @('liblwjgl.so', 'liblwjgl_opengl.so', 'liblwjgl_stb.so', 'liblwjgl_tinyfd.so', 'libopenal.so')

$stage = Join-Path $here ".tmp-android-graphics-$Abi"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
$libStage = Join-Path $stage 'lib'
New-Item -ItemType Directory -Force -Path $libStage | Out-Null

Copy-Item $glfwLib (Join-Path $libStage 'libglfw.so') -Force
$copied = @('libglfw.so')
foreach ($name in ($glLibs + $lwjglLibs)) {
    $src = Join-Path $zalithDir $name
    if (Test-Path $src) {
        Copy-Item $src (Join-Path $libStage $name) -Force
        $copied += $name
    }
}
$hasGl = $glLibs | Where-Object { $copied -contains $_ } | Select-Object -First 1
if (-not $hasGl) {
    Write-Host "[图形包] 找不到图形翻译层（$($glLibs -join ' / ')），这个包装了也用不了"
    exit 1
}
Write-Host "  [图形包] 图形翻译层: $hasGl"
Write-Host ("  [图形包] 共 {0} 个库: {1}" -f $copied.Count, ($copied -join ', '))

if (-not $OutDir) { $OutDir = Join-Path $here 'android-graphics-out' }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$archive = Join-Path $OutDir ("{0}-android-{1}.tar.gz" -f $DepId, $Abi)
if (Test-Path $archive) { Remove-Item -Force $archive }

& tar -czf $archive -C $stage 'lib'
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
