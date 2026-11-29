# 把一份「能在鸿蒙上跑」的 JDK 目录打成启动器可下载的依赖包，并生成
# deps/harmony-runtime.json 需要的那一段 JSON。
#
#   pwsh -File pack_harmony_jdk.ps1 -JdkDir <解压后的 JDK 根目录> -Version 17.0.13 [-AbiTag harmony-arm64-v8a]
#
# 产物：
#   <输出目录>/jre17-harmony-arm64-v8a.tar.gz
#   屏幕打印 packages 片段（url 留占位，需要换成真实下载地址）
#
# 注意：JDK 根目录里应当是 bin/、lib/、conf/ 这一层，不要多套一层压缩包目录。
param(
    [Parameter(Mandatory = $true)][string]$JdkDir,
    [Parameter(Mandatory = $true)][string]$Version,
    [string]$DepId = 'jre17',
    [string]$AbiTag = 'harmony-arm64-v8a',
    [string]$OutDir = '',
    [string]$PublicUrl = ''
)

$ErrorActionPreference = 'Stop'

if (-not (Test-Path $JdkDir)) { Write-Host "[打包] JDK 目录不存在: $JdkDir"; exit 1 }
$JdkDir = (Resolve-Path $JdkDir).Path

# 基本完整性：libjvm.so 与 lib/modules（JDK9+）或 rt.jar（JDK8）
$libjvm = @(
    (Join-Path $JdkDir 'lib\server\libjvm.so'),
    (Join-Path $JdkDir 'lib\aarch64\server\libjvm.so'),
    (Join-Path $JdkDir 'jre\lib\aarch64\server\libjvm.so')
) | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $libjvm) { Write-Host "[打包] 目录里找不到 libjvm.so，可能不是 ohos 版 JDK: $JdkDir"; exit 1 }

$hasModules = Test-Path (Join-Path $JdkDir 'lib\modules')
$hasRt = Test-Path (Join-Path $JdkDir 'jre\lib\rt.jar')
if (-not $hasModules -and -not $hasRt) {
    Write-Host "[打包] 缺少 lib/modules 或 jre/lib/rt.jar，类库不完整"; exit 1
}
Write-Host "  [打包] libjvm: $libjvm"
Write-Host "  [打包] 类库: $(if ($hasModules) { 'lib/modules' } else { 'jre/lib/rt.jar' })"

if (-not $OutDir) { $OutDir = Split-Path -Parent $JdkDir }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$archive = Join-Path $OutDir ("{0}-{1}.tar.gz" -f $DepId, $AbiTag)
if (Test-Path $archive) { Remove-Item -Force $archive }

# 用 tar 而非 Compress-Archive：JDK 里有不少符号链接与可执行位，tar 才保得住
$parent = Split-Path -Parent $JdkDir
$leaf = Split-Path -Leaf $JdkDir
Write-Host "  [打包] 压缩中（-C $parent $leaf）..."
& tar -czf $archive -C $parent $leaf
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $archive)) { Write-Host '[打包] tar 失败'; exit 1 }

$size = (Get-Item $archive).Length
$sha = (Get-FileHash -Algorithm SHA256 -Path $archive).Hash.ToLower()

$url = if ($PublicUrl) { $PublicUrl } else { "https://github.com/Juanyun0601/BlockBox/releases/download/deps-$DepId/$([System.IO.Path]::GetFileName($archive))" }

Write-Host ''
Write-Host "  [打包] 产物: $archive"
Write-Host ("  [打包] 大小: {0:N1} MB, SHA256: {1}" -f ($size / 1MB), $sha)
Write-Host ''
Write-Host '  —— 填进 deps/harmony-runtime.json 对应项 ——'
Write-Host ("    `"version`": `"{0}`"," -f $Version)
Write-Host '    "available": true,'
Write-Host ("    `"packages`": {{ `"{0}`": {{ `"url`": `"{1}`", `"size`": {2}, `"sha256`": `"{3}`" }} }}" -f $AbiTag, $url, $size, $sha)
