# 用成熟 release 构建树链接「AI 工作模式 UI 性能」探针。
# 只取 BlockBoxWindows 自己的对象表，避免把 release/ 里其他探针/测试对象一起链进来。
# 用法：pwsh -NoProfile -File .syntax_check/build_ai_work_perf_probe.ps1
param([string]$Name = 'ai_work_perf_probe')
$ErrorActionPreference = 'Stop'
$root = 'D:\BlockBox\C-BlockBox'
Set-Location $root

$qt = 'D:/APP/Qt/6.11.1/mingw_64'
$mingw = 'D:/APP/Qt/Tools/mingw1310_64/bin'
$objDir = 'build-win-release/probe_out'
New-Item -ItemType Directory -Force -Path $objDir | Out-Null

$defs = '-DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DQT_DEPRECATED_WARNINGS ' +
        '-D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -DWINDOWS_OS -DQT_NO_DEBUG ' +
        '-DQT_SVG_LIB -DQT_OPENGLWIDGETS_LIB -DQT_OPENGL_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB ' +
        '-DQT_NETWORK_LIB -DQT_CONCURRENT_LIB -DQT_CORE_LIB -DQT_NEEDS_QMAIN'
$incs = "-I. -Icomponents -Istyles -Ithird_party/cubiomes -I$qt/include -I$qt/include/QtSvg " +
        "-I$qt/include/QtOpenGLWidgets -I$qt/include/QtOpenGL -I$qt/include/QtWidgets " +
        "-I$qt/include/QtGui -I$qt/include/QtNetwork -I$qt/include/QtConcurrent " +
        "-I$qt/include/QtCore -I$qt/mkspecs/win32-g++"

$objRoot = 'build-win-release/release'
$mkFile = 'build-win-release/Makefile.Release'
$libs = (Select-String -Path $mkFile -Pattern '^LIBS' | Select-Object -First 1).Line
$libs = $libs.Substring($libs.IndexOf('=') + 1).Trim()
# 资源 .res 只有 exe 图标/清单，探针不需要
$libs = $libs -replace 'release\\BlockBoxWindows_resource_res\.o', ''

$appObjects = Get-Content 'build-win-release/release/object_script.BlockBoxWindows.Release'
# 这两个文件是当前正在改的，直接现场重编，确保探针测到的是最新源码
$overrideSources = @('pages/AiChatPage.cpp', 'components/OutlinedTextEdit.cpp')
$overrideNames = @{}
foreach ($s in $overrideSources) { $overrideNames[[IO.Path]::GetFileNameWithoutExtension($s) + '.o'] = $true }

$script = New-Object System.Collections.Generic.List[string]
foreach ($line in $appObjects)
{
    $p = $line.Trim()
    if (!$p) { continue }
    if ($p -match '(^|/)main\.o$' -or $p -match '(^|/)moc_main\.o$') { continue }
    if ($overrideNames.ContainsKey([IO.Path]::GetFileName($p))) { continue }
    if ($p.StartsWith('release/')) { $p = 'build-win-release/' + $p }
    $script.Add($p)
}
foreach ($src in $overrideSources)
{
    $base = [IO.Path]::GetFileNameWithoutExtension($src)
    $script.Add("$objDir/$base.o")
}
$script.Add("$objDir/$Name.o")
Set-Content -Path "$objDir\object_script.Probe.Release" -Value $script -Encoding ASCII
Write-Host "PROBE-OBJECTS: $($script.Count)"

$compileOverrides = (($overrideSources | ForEach-Object {
    $b = [IO.Path]::GetFileNameWithoutExtension($_)
    "g++ -c -pipe -fno-keep-inline-dllexport -O2 -Wall -fexceptions -mthreads $defs $incs -o $objDir/$b.o $_`r`nif errorlevel 1 exit /b 1"
}) -join "`r`n")

$batch = @"
set PATH=$mingw;$qt/bin;%PATH%
set TEMP=D:\BlockBox\C-BlockBox\.tmp_cc
set TMP=D:\BlockBox\C-BlockBox\.tmp_cc
cd /d $root
g++ -c -pipe -fno-keep-inline-dllexport -O2 -Wall -fexceptions -mthreads $defs $incs -o $objDir\$Name.o tests\$Name.cpp
if errorlevel 1 exit /b 1
$compileOverrides
g++ -Wl,-subsystem,console -mthreads -o $objDir\$Name.exe @$objDir\object_script.Probe.Release $libs
if errorlevel 1 exit /b 1
echo PROBE-BUILD-OK
"@
$tmp = 'D:\BlockBox\C-BlockBox\.syntax_check\_build_ai_work_perf_probe.bat'
Set-Content -Path $tmp -Value $batch -Encoding ASCII
cmd /c "$tmp 2>&1" | Select-Object -Last 15
if ($LASTEXITCODE -ne 0) { exit 1 }
