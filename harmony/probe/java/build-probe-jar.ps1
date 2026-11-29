# 编译设备侧 JVM 自检类并打成 probe.jar（Main-Class: bb.probe.JavaProbe）。
#   pwsh -File build-probe-jar.ps1
# 产物：probe.jar（同级目录）
#
# 用 --release 8 编译：JDK 8 / 17 / 21 / 25 四种运行时都能加载同一份字节码，
# 免得在设备上「JDK 能起来但类版本不对」。
param(
    [string]$DevecoHome = 'D:\APP\DevEco Studio\DevEco Studio'
)

$ErrorActionPreference = 'Stop'
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$javac = Join-Path $DevecoHome 'jbr\bin\javac.exe'
if (-not (Test-Path $javac)) { Write-Host "[jar] 找不到 javac: $javac"; exit 1 }

$classes = Join-Path $here 'classes'
if (Test-Path $classes) { Remove-Item -Recurse -Force $classes }
New-Item -ItemType Directory -Force -Path $classes | Out-Null

Push-Location $here
try {
    $sources = Get-ChildItem $here -Recurse -Filter *.java | ForEach-Object { $_.FullName }
    if (-not $sources) { Write-Host '[jar] 没找到 .java 源文件'; exit 1 }
    & $javac --release 8 -encoding UTF-8 -Xlint:-options -d $classes $sources
    if ($LASTEXITCODE -ne 0) { Write-Host '[jar] javac 失败'; exit 1 }
} finally {
    Pop-Location
}

$classFile = Join-Path $classes 'bb\probe\JavaProbe.class'
if (-not (Test-Path $classFile)) { Write-Host '[jar] 没有产出 class 文件'; exit 1 }

# class 文件第 8 字节是主版本号：52 = Java 8
$bytes = [System.IO.File]::ReadAllBytes($classFile)
$major = [int]$bytes[7]
Write-Host "  [jar] class 主版本=$major ($(if ($major -eq 52) { 'Java 8' } elseif ($major -eq 61) { 'Java 17' } else { '其他' }))"

function New-Jar([string]$target, [string]$mainClass, [string[]]$include) {
    if (Test-Path $target) { Remove-Item -Force $target }
    $zip = [System.IO.Compression.ZipFile]::Open($target, [System.IO.Compression.ZipArchiveMode]::Create)
    try {
        $manifest = "Manifest-Version: 1.0`r`nMain-Class: $mainClass`r`n`r`n"
        $entry = $zip.CreateEntry('META-INF/MANIFEST.MF')
        $writer = New-Object System.IO.StreamWriter($entry.Open(), (New-Object System.Text.UTF8Encoding($false)))
        $writer.Write($manifest)
        $writer.Dispose()
        foreach ($rel in $include) {
            $src = Join-Path $classes $rel
            if (Test-Path $src) {
                [System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zip, $src, $rel) | Out-Null
            }
        }
    } finally {
        $zip.Dispose()
    }
}

New-Jar (Join-Path $here 'probe.jar') 'bb.probe.JavaProbe' @('bb/probe/JavaProbe.class', 'bb/launcher/GameBootstrap.class', 'bb/launcher/GameBootstrap$1.class', 'bb/launcher/GameBootstrap$2.class', 'bb/launcher/GameBootstrap$3.class', 'bb/launcher/GameBootstrap$BlockedExit.class', 'bb/launcher/GameBootstrap$ExitGuard.class', 'bb/launcher/GameBootstrap$TeeStream.class', 'bb/launcher/JarRunner.class', 'bb/launcher/ClassRunner.class', 'bb/launcher/ClassRunner$Tee.class', 'bb/probe/ExitProbe.class')
# 让「能跑可执行 jar」这条链路可回归：一个只 System.exit(7) 的小 jar
New-Jar (Join-Path $here 'testapp.jar') 'bb.probe.ExitProbe' @('bb/probe/ExitProbe.class')

$size = (Get-Item (Join-Path $here 'probe.jar')).Length
Write-Host "  [jar] 完成: probe.jar ($size 字节) + testapp.jar"
