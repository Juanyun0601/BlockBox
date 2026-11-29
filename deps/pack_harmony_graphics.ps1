# 把鸿蒙端图形运行库打成一个可下载的依赖包，并生成 harmony-runtime.json 需要的片段。
#
#   pwsh -File pack_harmony_graphics.ps1 -LibDir <目录> [-DepId gl4es] [-Version 1.0.0]
#
# LibDir 里应当至少有 libgl4es.so 或 libMobileGlues.so（二选一），可选 liblwjgl*.so。
# 产物：<DepId>-harmony-arm64-v8a.tar.gz + 屏幕打印的 JSON 片段。
param(
    [Parameter(Mandatory = $true)][string]$LibDir,
    [string]$DepId = 'graphics-gl4es',
    [string]$Version = '1.0.0',
    [string]$AbiTag = 'harmony-arm64-v8a',
    [string]$OutDir = '',
    [string]$PublicUrl = ''
)

$ErrorActionPreference = 'Stop'
if (-not (Test-Path $LibDir)) { Write-Host "[图形包] 目录不存在: $LibDir"; exit 1 }
$LibDir = (Resolve-Path $LibDir).Path

$required = @('libgl4es.so', 'libMobileGlues.so', 'libGL.so')
$hasGl = $required | Where-Object { Test-Path (Join-Path $LibDir $_) } | Select-Object -First 1
if (-not $hasGl) {
    Write-Host "[图形包] 找不到图形库（$($required -join ' / ')），这个包装了也没用"
    exit 1
}
Write-Host "  [图形包] 图形库: $hasGl"
$lwjgl = Get-ChildItem $LibDir -Filter 'liblwjgl*.so' -ErrorAction SilentlyContinue
Write-Host ("  [图形包] LWJGL native: {0} 个" -f @($lwjgl).Count)

if (-not $OutDir) { $OutDir = Split-Path -Parent $LibDir }
New-Item -ItemType Directory -Force -Path $OutDir | Out-Null
$archive = Join-Path $OutDir ("{0}-{1}.tar.gz" -f $DepId, $AbiTag)
if (Test-Path $archive) { Remove-Item -Force $archive }

$parent = Split-Path -Parent $LibDir
$leaf = Split-Path -Leaf $LibDir
& tar -czf $archive -C $parent $leaf
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $archive)) { Write-Host '[图形包] tar 失败'; exit 1 }

$size = (Get-Item $archive).Length
$sha = (Get-FileHash -Algorithm SHA256 -Path $archive).Hash.ToLower()
$url = if ($PublicUrl) { $PublicUrl } else { "https://github.com/Juanyun0601/BlockBox/releases/download/deps-$DepId/$([System.IO.Path]::GetFileName($archive))" }

Write-Host ''
Write-Host ("  [图形包] 产物: {0}（{1:N1} MB）" -f $archive, ($size / 1MB))
Write-Host ("  [图形包] SHA256: {0}" -f $sha)
Write-Host ''
Write-Host '  —— 填进 deps/harmony-runtime.json（kind: "runtime"）——'
Write-Host ("    `"version`": `"{0}`"," -f $Version)
Write-Host '    "available": true,'
Write-Host ("    `"packages`": {{ `"{0}`": {{ `"url`": `"{1}`", `"size`": {2}, `"sha256`": `"{3}`" }} }}" -f $AbiTag, $url, $size, $sha)
