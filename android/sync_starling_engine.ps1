# sync_starling_engine.ps1 — 把 Starling/Sunrise 的 Android 游戏本体同步进方块盒子
#
# 用途：安卓 APK 打包前，从 Starling 的上游安装包里取出原生引擎库和引擎资产，
#       放到 C-BlockBox/android/libs/<abi>/ 与 C-BlockBox/android/assets/。
#       方块盒子的安卓包因此自带 Rust 版游戏本体，不再在运行时下载或安装
#       单独的 Starling APK；用户装一次方块盒子就能进 Rust 版。
#
# 用法：powershell -ExecutionPolicy Bypass -File android/sync_starling_engine.ps1 -Abi arm64-v8a
#       不带 -Version 时读取 resources/starling_engine_version.json 的 version。
#       同一版本会缓存，重复打包不会重复下载；-Force 可重新下载。
#
# 注意：这里只取出 lib/<abi>/*.so 与 assets，上游 APK 本身不会进入方块盒子。

param(
    [string]$Abi = "arm64-v8a",
    [string]$Version = "",
    [switch]$Force
)

$ErrorActionPreference = "Stop"

$Proj = Split-Path -Parent $PSScriptRoot
$CacheRoot = Join-Path $Proj "android\.starling-cache"
$LibsRoot = Join-Path $Proj "android\libs"
$AssetsRoot = Join-Path $Proj "android\assets"

$knownAbis = @("arm64-v8a", "armeabi-v7a", "x86_64", "x86")
if ($knownAbis -notcontains $Abi) {
    throw "不支持的架构：$Abi（可用：$($knownAbis -join ', ')）"
}

if ([string]::IsNullOrWhiteSpace($Version)) {
    $versionPath = Join-Path $Proj "resources\starling_engine_version.json"
    if (-not (Test-Path $versionPath)) {
        throw "未找到 $versionPath，请用 -Version 手动指定版本"
    }
    $versionJson = Get-Content -Raw -Encoding UTF8 $versionPath | ConvertFrom-Json
    $Version = [string]$versionJson.version
}
$Version = $Version.Trim().TrimStart("v", "V")
if ([string]::IsNullOrWhiteSpace($Version)) {
    throw "Starling 引擎版本号为空，请检查 resources/starling_engine_version.json"
}

$apkName = "starling-$Version-$Abi.apk"
$urlPath = "https://github.com/starling-client/starling/releases/download/v$Version/$apkName"
$mirrors = @(
    "https://gh-proxy.org/",
    "https://ghfast.top/",
    "https://cdn.gh-proxy.org/",
    ""
)

$cacheDir = Join-Path $CacheRoot $Abi
$apkPath = Join-Path $cacheDir $apkName

function Test-ZipFile {
    param([string]$Path)
    if (-not (Test-Path $Path)) { return $false }
    if ((Get-Item $Path).Length -lt 10MB) { return $false }
    $stream = [System.IO.File]::OpenRead($Path)
    try {
        $magic = New-Object byte[] 2
        $read = $stream.Read($magic, 0, 2)
        return ($read -eq 2 -and $magic[0] -eq 0x50 -and $magic[1] -eq 0x4B)
    } finally {
        $stream.Dispose()
    }
}

if ($Force -or -not (Test-ZipFile $apkPath)) {
    New-Item -ItemType Directory -Force -Path $cacheDir | Out-Null
    $tmpPath = "$apkPath.part"
    if (Test-Path $tmpPath) { Remove-Item $tmpPath -Force }
    $ok = $false
    foreach ($mirror in $mirrors) {
        $url = $mirror + $urlPath
        try {
            Write-Host "Starling engine $Version ($Abi): $url"
            Invoke-WebRequest -Uri $url -OutFile $tmpPath -UseBasicParsing -TimeoutSec 600
            if (Test-ZipFile $tmpPath) {
                $ok = $true
                break
            }
            Write-Host "  not a valid APK, trying next mirror"
            Remove-Item $tmpPath -Force -ErrorAction SilentlyContinue
        } catch {
            Write-Host "  failed: $($_.Exception.Message)"
            Remove-Item $tmpPath -Force -ErrorAction SilentlyContinue
        }
    }
    if (-not $ok) {
        throw "下载 Starling 引擎 $Version ($Abi) 失败：已尝试上游和加速镜像"
    }
    Move-Item -Force -Path $tmpPath -Destination $apkPath
}
Write-Host "Starling engine $Version ($Abi) cached: $apkPath"

Add-Type -AssemblyName System.IO.Compression.FileSystem
$zip = [System.IO.Compression.ZipFile]::OpenRead($apkPath)
try {
    $outLibs = Join-Path $LibsRoot $Abi
    New-Item -ItemType Directory -Force -Path $outLibs | Out-Null

    # 只取出 Starling 自己的引擎库；libc++_shared.so 与方块盒子其它原生库共用一份，
    # 避免和 Qt 已打包的那份重名冲突。
    $libPrefix = "lib/$Abi/"
    $skipped = @("libc++_shared.so")
    $libCount = 0
    foreach ($entry in $zip.Entries) {
        if (-not $entry.FullName.StartsWith($libPrefix, [System.StringComparison]::OrdinalIgnoreCase)) {
            continue
        }
        $leaf = [System.IO.Path]::GetFileName($entry.FullName)
        if ([string]::IsNullOrEmpty($leaf)) { continue }
        if ($skipped -contains $leaf) {
            Write-Host "  skipped shared STL: $leaf"
            continue
        }
        $dest = Join-Path $outLibs $leaf
        if (Test-Path $dest) { Remove-Item $dest -Force }
        [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $dest, $true)
        $libCount++
    }
    if ($libCount -eq 0) {
        throw "Starling 安装包里没有找到 $Abi 的原生引擎库"
    }

    # 引擎资产：prepare-kit.zip、lowbudget.zip、StarlingVisuals.zip、诊断字体等。
    # 全部放在 assets 根目录，与 Starling 自己的路径约定一致；方块盒子已有资产不重名。
    $assetCount = 0
    foreach ($entry in $zip.Entries) {
        if (-not $entry.FullName.StartsWith("assets/", [System.StringComparison]::OrdinalIgnoreCase)) {
            continue
        }
        if ($entry.FullName.EndsWith("/")) { continue }
        $rel = $entry.FullName.Substring("assets/".Length)
        $dest = Join-Path $AssetsRoot ($rel -replace "/", "\")
        $destDir = Split-Path -Parent $dest
        if (-not (Test-Path $destDir)) {
            New-Item -ItemType Directory -Force -Path $destDir | Out-Null
        }
        if (Test-Path $dest) { Remove-Item $dest -Force }
        [System.IO.Compression.ZipFileExtensions]::ExtractToFile($entry, $dest, $true)
        $assetCount++
    }
    # 把许可证与来源说明随 APK 一起带上，便于在设备的应用资料里核对上游。
    $noticeSrc = Join-Path $Proj "third_party\starling\README.md"
    if (Test-Path $noticeSrc) {
        Copy-Item -Force -Path $noticeSrc -Destination (Join-Path $AssetsRoot "starling-engine-notice.txt")
    }
    $licenseSrc = Join-Path $Proj "third_party\starling\LICENSE"
    if (Test-Path $licenseSrc) {
        Copy-Item -Force -Path $licenseSrc -Destination (Join-Path $AssetsRoot "starling-engine-license.txt")
    }    Write-Host "Starling engine extracted: $libCount libs -> $outLibs, $assetCount assets -> $AssetsRoot"
} finally {
    $zip.Dispose()
}

$marker = [ordered]@{
    version = $Version
    abi = $Abi
    libs = $libCount
    assets = $assetCount
    builtIn = $true
}
$marker | ConvertTo-Json -Compress | Set-Content -Encoding ASCII (Join-Path $Proj "android\starling_engine.json")
Write-Host "Starling engine ready for $Abi (no separate APK is shipped to players)."
