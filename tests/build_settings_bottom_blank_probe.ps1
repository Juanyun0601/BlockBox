# 设置页「滚到底后下面多出一截空白」探针构建脚本
# 复用 build-win-release/release 里的目标文件（与 beta 发布包同一批），只编探针本身再链接。
# 用法：pwsh -NoProfile -File tests\build_settings_bottom_blank_probe.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$env:PATH = 'D:\APP\Qt\6.11.1\mingw_64\bin;D:\APP\Qt\Tools\mingw1310_64\bin;' + $env:PATH
chcp 65001 | Out-Null
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$objDir = 'build-win-release\release'
$objScript = "$objDir\object_script.BlockBoxWindows.Release"
$outDir = '.tmp_settings_bottom_blank_probe'
$probeObj = "$outDir\probe.o"
$probeExe = "$outDir\settings_bottom_blank_probe.exe"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$qt = 'D:\APP\Qt\6.11.1\mingw_64'
$def = @(
    '-DUNICODE','-D_UNICODE','-DWIN32','-DMINGW_HAS_SECURE_API=1','-DQT_DEPRECATED_WARNINGS',
    '-D_WIN32_WINNT=0x0601','-DWINVER=0x0601','-DWINDOWS_OS','-DQT_NO_DEBUG','-DQT_SVG_LIB',
    '-DQT_OPENGLWIDGETS_LIB','-DQT_OPENGL_LIB','-DQT_WIDGETS_LIB','-DQT_GUI_LIB','-DQT_NETWORK_LIB',
    '-DQT_CONCURRENT_LIB','-DQT_CORE_LIB','-DQT_NEEDS_QMAIN'
)
$inc = @(
    '-I.','-Istyles','-Ithird_party/cubiomes',
    "-I$qt\include","-I$qt\include\QtSvg","-I$qt\include\QtOpenGLWidgets","-I$qt\include\QtOpenGL",
    "-I$qt\include\QtWidgets","-I$qt\include\QtGui","-I$qt\include\QtNetwork",
    "-I$qt\include\QtConcurrent","-I$qt\include\QtCore","-I$qt\mkspecs\win32-g++"
)

Write-Host '=== compile probe ==='
& g++.exe -c -pipe -fno-keep-inline-dllexport -O1 -fexceptions -mthreads @def @inc `
    -o $probeObj 'tests\settings_bottom_blank_probe.cpp'
if ($LASTEXITCODE -ne 0) { throw 'compile failed: probe' }

# 放行探针覆盖的翻译单元（默认全部沿用 release 目标文件）
$overrides = [ordered]@{}
foreach ($name in $overrides.Keys) {
    & g++.exe -c -pipe -fno-keep-inline-dllexport -O1 -fexceptions -mthreads @def @inc `
        -o "$outDir\$name" $overrides[$name]
    if ($LASTEXITCODE -ne 0) { throw "compile failed: $($overrides[$name])" }
}

Write-Host '=== building link args ==='
$objects = Get-Content $objScript | Where-Object { $_ -match '\.o$' } |
    ForEach-Object { $_.Trim() } |
    Where-Object { $_ -ne 'release/main.o' -and $_ -ne 'main.o' } |
    Where-Object { -not $overrides.Contains((Split-Path -Leaf ($_ -replace '\\', '/'))) } |
    ForEach-Object { "$objDir\" + ($_ -replace '^release[\\/]', '') }

$linkLine = (Get-Content 'build-win-release\link_fix.bat' | Where-Object { $_ -match '^g\+\+' } | Select-Object -First 1)
$libs = @()
$started = $false
foreach ($a in ($linkLine -split '\s+')) {
    if ($a -eq '') { continue }
    if (-not $started) {
        if ($a -match 'libQt6' -or $a -match '\.a$' -or $a -match '^-l') { $started = $true }
        else { continue }
    }
    if ($a -match '^echo$' -or $a -match 'ERRORLEVEL') { break }
    $libs += $a
}

# 链接脚本里的 release\xxx.o 是相对 build-win-release 的，这里统一成仓库根目录下的路径
$libs = $libs | ForEach-Object {
    if ($_ -match '^release[\\/]') { 'build-win-release\' + $_ } else { $_ }
}

$final = @('-Wl,-subsystem,console', '-mthreads', '-o', $probeExe) + $objects + @($probeObj) + $libs
Write-Host "objects=$($objects.Count) libargs=$($libs.Count)"

Write-Host '=== linking ==='
$rsp = "$outDir\link.rsp"
$final | ForEach-Object { ($_ -replace '\\', '/') } | Set-Content -Path $rsp -Encoding ASCII
& g++.exe "@$rsp"
if ($LASTEXITCODE -ne 0) { throw 'link failed' }
Write-Host 'PROBE-BUILD-OK'

Write-Host '=== running probe ==='
$log = "$outDir\probe.log"
& ".\$probeExe" 2>&1 | Tee-Object -FilePath $log
Write-Host "log: $log"
