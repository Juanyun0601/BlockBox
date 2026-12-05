# 把一份「能在安卓上跑」的 JRE/JDK 目录打成启动器可下载的依赖包，并生成
# deps/android-runtime.json 需要的那一段 JSON。
#
#   pwsh -File pack_android_jre.ps1 -JreDir <解压后的 JRE 根目录> -Version 1.8.0_272 [-DepId jre8] [-AbiTag arm64-v8a]
#
# 产物：
#   <输出目录>/jre8-android-arm64-v8a.tar.gz
#   屏幕打印 packages 片段（url 留占位，上传到 Releases 后填真实地址）
#
# 注意：
#   1. JRE 根目录里应当是 bin/、lib/ 这一层，不要多套一层压缩包目录。
#   2. 运行环境必须装进应用内部目录（/data/user/0/<包名>/files）；
#      放到 /storage/emulated/0 时 libjvm.so 会被 linker 的 namespace 拒绝
#      （dlopen 报 "is not accessible for namespace"），进程内 JVM 起不来。
#   3. 安卓包必须是 .tar.gz 或 .zip：启动器自带的解压只认这两种（没有 xz）。

param(
    [Parameter(Mandatory = $true)][string]$JreDir,
    [Parameter(Mandatory = $true)][string]$Version,
    [string]$DepId = 'jre8',
    [string]$AbiTag = 'arm64-v8a',
    [string]$OutDir = '',
    [string]$PublicUrl = ''
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path $JreDir)) { Write-Host "[打包] JRE 目录不存在: $JreDir"; exit 1 }
$JreDir = (Resolve-Path $JreDir).Path

# 基本完整性：libjvm.so + 类库（JDK9+ 是 lib/modules，JDK8 是 lib/rt.jar 或 jre/lib/rt.jar）
$libjvm = @(
    (Join-Path $JreDir 'lib\server\libjvm.so'),
    (Join-Path $JreDir 'lib\aarch64\server\libjvm.so'),
    (Join-Path $JreDir 'jre\lib\aarch64\server\libjvm.so'),
    (Join-Path $JreDir 'lib\arm64\server\libjvm.so')
) | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $libjvm) { Write-Host "[打包] 目录里找不到 libjvm.so，可能不是安卓版 JRE: $JreDir"; exit 1 }

$hasModules = Test-Path (Join-Path $JreDir 'lib\modules')
$hasRt = (Test-Path (Join-Path $JreDir 'lib\rt.jar')) -or (Test-Path (Join-Path $JreDir 'jre\lib\rt.jar'))
if (-not $hasModules -and -not $hasRt) {
    Write-Host "[打包] 缺少 lib/modules 或 lib/rt.jar，类库不完整"; exit 1
}

if (-not (Test-Path (Join-Path $JreDir 'bin\java'))) {
    Write-Host "[打包] 缺少 bin/java：启动器靠它判定「这个目录是一套 Java」"; exit 1
}

Write-Host "  [打包] libjvm: $libjvm"
Write-Host "  [打包] 类库: $(if ($hasModules) { 'lib/modules' } else { 'lib/rt.jar' })"

if (-not $OutDir) { $OutDir = Split-Path -Parent $JreDir }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$archive = Join-Path $OutDir ("{0}-android-{1}.tar.gz" -f $DepId, $AbiTag)
if (Test-Path $archive) { Remove-Item -Force $archive }

# 用 tar 而不是 Compress-Archive：JRE 里有符号链接与可执行位，tar 才保得住
$parent = Split-Path -Parent $JreDir
$leaf = Split-Path -Leaf $JreDir
Write-Host "  [打包] 压缩中（-C $parent $leaf）..."
& tar -czf $archive -C $parent $leaf
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $archive)) { Write-Host '[打包] tar 失败'; exit 1 }

$size = (Get-Item $archive).Length
$sha = (Get-FileHash -Algorithm SHA256 -Path $archive).Hash.ToLower()

$url = if ($PublicUrl) { $PublicUrl } else { "https://github.com/Juanyun0601/BlockBox/releases/download/deps-$DepId/$([System.IO.Path]::GetFileName($archive))" }

Write-Host ''
Write-Host "  [打包] 产物: $archive"
Write-Host ("  [打包] 大小: {0:N0} 字节, SHA256: {1}" -f $size, $sha)
Write-Host ''
Write-Host '  —— 填进 deps/android-runtime.json 对应项 ——'
Write-Host ("    `"version`": `"{0}`"," -f $Version)
Write-Host '    "available": true,'
Write-Host ("    `"packages`": {{ `"{0}`": {{ `"url`": `"{1}`", `"size`": {2}, `"sha256`": `"{3}`" }} }}" -f $AbiTag, $url, $size, $sha)
Write-Host ''
Write-Host '  上传依赖包后记得跑一遍 软件发布/packaging/check_runtime_deps.ps1 自检。'
