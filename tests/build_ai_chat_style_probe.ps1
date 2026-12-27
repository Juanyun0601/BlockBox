# AI 助手回答样式探针：复用 build-win-release/release 目标文件，只重编改动过的翻译单元与样式资源
# 用法：pwsh -NoProfile -File tests\build_ai_chat_style_probe.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$env:PATH = 'D:\APP\Qt\6.11.1\mingw_64\bin;D:\APP\Qt\Tools\mingw1310_64\bin;' + $env:PATH

$objDir = 'build-win-release\release'
$objScript = "$objDir\object_script.BlockBoxWindows.Release"
$outDir = '.tmp_ai_style_probe'
$probeObj = "$outDir\probe.o"
$probeExe = "$outDir\ai_chat_style_probe.exe"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$qt = 'D:\APP\Qt\6.11.1\mingw_64'
$def = @(
    '-DUNICODE','-D_UNICODE','-DWIN32','-DMINGW_HAS_SECURE_API=1','-DQT_DEPRECATED_WARNINGS',
    '-D_WIN32_WINNT=0x0601','-DWINVER=0x0601','-DWINDOWS_OS','-DQT_NO_DEBUG','-DQT_SVG_LIB',
    '-DQT_OPENGLWIDGETS_LIB','-DQT_OPENGL_LIB','-DQT_WIDGETS_LIB','-DQT_GUI_LIB','-DQT_NETWORK_LIB',
    '-DQT_CONCURRENT_LIB','-DQT_CORE_LIB','-DQT_NEEDS_QMAIN'
)
$inc = @(
    '-I.','-Istyles','-Ithird_party/cubiomes','-Ithird_party/webview2/include',
    "-I$qt\include","-I$qt\include\QtSvg","-I$qt\include\QtOpenGLWidgets","-I$qt\include\QtOpenGL",
    "-I$qt\include\QtWidgets","-I$qt\include\QtGui","-I$qt\include\QtNetwork",
    "-I$qt\include\QtConcurrent","-I$qt\include\QtCore","-I$qt\mkspecs\win32-g++"
)

function Compile($src, $obj, $extra = @()) {
    Write-Host "=== compile $src ==="
    & g++.exe -c -pipe -fno-keep-inline-dllexport -O1 -fexceptions -mthreads @def @inc @extra -o $obj $src
    if ($LASTEXITCODE -ne 0) { throw "compile failed: $src" }
}

Write-Host '=== regenerate data resources (style.qss / ai_agent_tools.json) ==='
& "$qt\bin\rcc.exe" -name resources_data --no-zstd resources_data.qrc -o "$outDir\qrc_resources_data.cpp"
if ($LASTEXITCODE -ne 0) { throw 'rcc failed' }

Write-Host '=== probe + changed sources ==='
Compile 'tests\ai_chat_style_probe.cpp' $probeObj
Compile 'pages\AiChatPage.cpp' "$outDir\AiChatPage.o"
Compile 'utils\AiMarkdownStyle.cpp' "$outDir\AiMarkdownStyle.o"
Compile 'utils\ThemeManager.cpp' "$outDir\ThemeManager.o"
Compile 'utils\UpdateChecker.cpp' "$outDir\UpdateChecker.o"
Compile 'pages\OnboardingWizard.cpp' "$outDir\OnboardingWizard.o"
Compile "$outDir\qrc_resources_data.cpp" "$outDir\qrc_resources_data.o"

Write-Host '=== building link args ==='
$overridden = @('AiChatPage.o','AiMarkdownStyle.o','ThemeManager.o','UpdateChecker.o','OnboardingWizard.o','qrc_resources_data.o')
$objects = Get-Content $objScript | Where-Object { $_ -match '\.o$' } |
    ForEach-Object { $_.Trim() } |
    Where-Object { $_ -ne 'release/main.o' -and $_ -ne 'main.o' } |
    Where-Object { $overridden -notcontains (Split-Path -Leaf ($_ -replace '\\', '/')) } |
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
    if ($a -match '^release[\\/]') { $a = "build-win-release\" + $a }
    $libs += $a
}

$final = @('-Wl,-subsystem,console', '-mthreads', '-o', $probeExe) + $objects +
    @($probeObj, "$outDir\AiChatPage.o", "$outDir\AiMarkdownStyle.o",
      "$outDir\ThemeManager.o", "$outDir\UpdateChecker.o", "$outDir\OnboardingWizard.o",
      "$outDir\qrc_resources_data.o") + $libs
Write-Host "objects=$($objects.Count) libargs=$($libs.Count)"

$rsp = "$outDir\link.rsp"
$final | ForEach-Object { ($_ -replace '\\', '/') } | Set-Content -Path $rsp -Encoding ASCII
& g++.exe "@$rsp"
if ($LASTEXITCODE -ne 0) { throw 'link failed' }
Write-Host 'PROBE-BUILD-OK'
