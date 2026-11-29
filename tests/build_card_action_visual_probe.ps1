# CardActionBar 独立视觉探针：只编组件 + 探针，不碰整包目标文件
# 用法：pwsh -NoProfile -File tests\build_card_action_visual_probe.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$env:PATH = 'D:\APP\Qt\6.11.1\mingw_64\bin;D:\APP\Qt\Tools\mingw1310_64\bin;' + $env:PATH
$qt = 'D:\APP\Qt\6.11.1\mingw_64'
$outDir = '.tmp_card_action_visual'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$def = @(
    '-DUNICODE','-D_UNICODE','-DWIN32','-DMINGW_HAS_SECURE_API=1','-DQT_DEPRECATED_WARNINGS',
    '-D_WIN32_WINNT=0x0601','-DWINVER=0x0601','-DWINDOWS_OS','-DQT_NO_DEBUG',
    '-DQT_WIDGETS_LIB','-DQT_GUI_LIB','-DQT_NETWORK_LIB','-DQT_CORE_LIB'
)
# fake ThemeManager 在前：组件只依赖 currentThemeColor/currentTheme
$inc = @(
    '-Itests/file_filter_probe/fake','-I.',
    "-I$qt\include","-I$qt\include\QtWidgets","-I$qt\include\QtGui","-I$qt\include\QtNetwork",
    "-I$qt\include\QtCore","-I$qt\mkspecs\win32-g++"
)

Write-Host '=== moc ==='
& "$qt\bin\moc.exe" @def @inc -o "$outDir\moc_CardActionBar.cpp" 'components\CardActionBar.h'
if ($LASTEXITCODE -ne 0) { throw 'moc failed' }
& "$qt\bin\moc.exe" @def @inc -o "$outDir\moc_ThemeManager.cpp" 'tests\file_filter_probe\fake\utils\ThemeManager.h'
if ($LASTEXITCODE -ne 0) { throw 'moc ThemeManager failed' }

Write-Host '=== compile ==='
& g++.exe -c -pipe -fexceptions -mthreads -O1 @def @inc -o "$outDir\CardActionBar.o" 'components\CardActionBar.cpp'
if ($LASTEXITCODE -ne 0) { throw 'component compile failed' }
& g++.exe -c -pipe -fexceptions -mthreads -O1 @def @inc -o "$outDir\moc_CardActionBar.o" "$outDir\moc_CardActionBar.cpp"
if ($LASTEXITCODE -ne 0) { throw 'moc compile failed' }
& g++.exe -c -pipe -fexceptions -mthreads -O1 @def @inc -o "$outDir\moc_ThemeManager.o" "$outDir\moc_ThemeManager.cpp"
if ($LASTEXITCODE -ne 0) { throw 'moc ThemeManager compile failed' }
& g++.exe -c -pipe -fexceptions -mthreads -O1 @def @inc -o "$outDir\probe.o" 'tests\card_action_visual_probe.cpp'
if ($LASTEXITCODE -ne 0) { throw 'probe compile failed' }

Write-Host '=== link ==='
& g++.exe '-Wl,-subsystem,console' -mthreads -o "$outDir\card_action_visual_probe.exe" `
    "$outDir\CardActionBar.o" "$outDir\moc_CardActionBar.o" "$outDir\moc_ThemeManager.o" "$outDir\probe.o" `
    "$qt\lib\libQt6Widgets.a" "$qt\lib\libQt6Gui.a" "$qt\lib\libQt6Core.a" `
    -lmingw32 "$qt\lib\libQt6EntryPoint.a" -lshell32 -luser32 -lgdi32 -lole32 -luuid -loleaut32 -lws2_32
if ($LASTEXITCODE -ne 0) { throw 'link failed' }
Write-Host 'VISUAL-PROBE-BUILD-OK'


