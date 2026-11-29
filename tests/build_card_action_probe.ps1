# 本地资源卡片「4 + 更多」探针：复用 build-win-release/release 已有目标文件，
# 只重编受影响的页面与探针本体，链接成独立 exe。
# 用法：pwsh -NoProfile -File tests\build_card_action_probe.ps1
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
Set-Location $root

$env:PATH = 'D:\APP\Qt\6.11.1\mingw_64\bin;D:\APP\Qt\Tools\mingw1310_64\bin;' + $env:PATH

$qt = 'D:\APP\Qt\6.11.1\mingw_64'
$objDir = 'build-win-release\release'
$objScript = "$objDir\object_script.BlockBoxWindows.Release"
$outDir = '.tmp_card_action_probe'
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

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

# 需要重编的目标：Src 为空表示只重编 moc；NoMoc 表示两个都不编
$rebuilds = @(
    @{ Src = 'pages\InstanceFilePage.cpp'; Obj = 'InstanceFilePage'; Hdr = 'pages\InstanceFilePage.h' },
    @{ Src = 'pages\InstanceModsPage.cpp'; Obj = 'InstanceModsPage'; Hdr = 'pages\InstanceModsPage.h' },
    @{ Src = 'components\CardActionBar.cpp'; Obj = 'CardActionBar'; Hdr = 'components\CardActionBar.h' },
    @{ Src = 'components\MasonryContentCard.cpp'; Obj = 'MasonryContentCard'; Hdr = 'components\MasonryContentCard.h' },
    @{ Src = 'pages\InstanceResourcesPage.cpp'; Obj = 'InstanceResourcesPage'; Hdr = 'pages\InstanceResourcesPage.h' },
    @{ Src = 'pages\PublishPlatformPage.cpp'; Obj = 'PublishPlatformPage'; Hdr = 'pages\PublishPlatformPage.h' },
    @{ Src = 'utils\QuickLaunchManager.cpp'; Obj = 'QuickLaunchManager'; Hdr = 'utils\QuickLaunchManager.h' },
    @{ Src = 'utils\AndroidBridge.cpp'; Obj = 'AndroidBridge'; Hdr = 'utils\AndroidBridge.h' },
    @{ Src = 'pages\ForumSchematicListPage.cpp'; Obj = 'ForumSchematicListPage'; Hdr = 'pages\ForumSchematicListPage.h' },
    @{ Src = 'utils\LocalSearchProvider.cpp'; Obj = 'LocalSearchProvider'; Hdr = 'utils\LocalSearchProvider.h' },
    @{ Src = 'pages\SearchPage.cpp'; Obj = 'SearchPage'; Hdr = 'pages\SearchPage.h' },
    @{ Src = 'MainWindowPages.cpp'; Obj = 'MainWindowPages'; Hdr = ''; NoMoc = $true },
    @{ Src = 'utils\Shimu\ShimuProjectionApi.cpp'; Obj = 'ShimuProjectionApi'; Hdr = 'utils\Shimu\ShimuProjectionApi.h' },
    @{ Src = 'utils\Shimu\ShimuAuth.cpp'; Obj = 'ShimuAuth'; Hdr = 'utils\Shimu\ShimuAuth.h' }
)
$extraObjects = @()
foreach ($r in $rebuilds) {
    if ($r.Src -and (Test-Path $r.Src)) {
        $obj = Join-Path $outDir ($r.Obj + '.o')
        Write-Host "=== compile $($r.Src) ==="
        & g++.exe -c -pipe -fno-keep-inline-dllexport -O1 -fexceptions -mthreads @def @inc -o $obj $r.Src
        if ($LASTEXITCODE -ne 0) { throw "compile failed: $($r.Src)" }
        $extraObjects += $obj
    }
    if ($r.NoMoc) { continue }
    if (-not (Test-Path $r.Hdr)) { continue }
    $mocObj = Join-Path $outDir ('moc_' + $r.Obj + '.o')
    $mocCpp = Join-Path $outDir ('moc_' + $r.Obj + '.cpp')
    & "$qt\bin\moc.exe" @def @inc -o $mocCpp $r.Hdr
    if ($LASTEXITCODE -ne 0) { throw "moc failed: $($r.Hdr)" }
    & g++.exe -c -pipe -fno-keep-inline-dllexport -O1 -fexceptions -mthreads @def @inc -o $mocObj $mocCpp
    if ($LASTEXITCODE -ne 0) { throw "moc compile failed: $($r.Hdr)" }
    $extraObjects += $mocObj
}

Write-Host '=== probe ==='
$probeObj = "$outDir\probe.o"
& g++.exe -c -pipe -fno-keep-inline-dllexport -O1 -fexceptions -mthreads @def @inc -o $probeObj 'tests\card_action_probe.cpp'
if ($LASTEXITCODE -ne 0) { throw 'probe compile failed' }

Write-Host '=== collecting objects ==='
$exclude = @('main.o', 'InstanceFilePage.o', 'moc_InstanceFilePage.o',
             'InstanceModsPage.o', 'moc_InstanceModsPage.o',
             'CardActionBar.o', 'moc_CardActionBar.o',
             'MasonryContentCard.o', 'moc_MasonryContentCard.o',
             'InstanceResourcesPage.o', 'moc_InstanceResourcesPage.o',
             'PublishPlatformPage.o', 'moc_PublishPlatformPage.o',
             'QuickLaunchManager.o', 'moc_QuickLaunchManager.o',
             'AndroidBridge.o', 'moc_AndroidBridge.o',
             'ForumSchematicListPage.o', 'moc_ForumSchematicListPage.o',
             'LocalSearchProvider.o', 'moc_LocalSearchProvider.o',
             'SearchPage.o', 'moc_SearchPage.o',
             'MainWindowPages.o',
             'ShimuProjectionApi.o', 'moc_ShimuProjectionApi.o',
             'ShimuAuth.o', 'moc_ShimuAuth.o',
             'ShimuProjectionPage.o', 'moc_ShimuProjectionPage.o')
$objects = Get-Content $objScript | Where-Object { $_ -match '\.o$' } |
    ForEach-Object { $_.Trim() } |
    Where-Object { $_ -ne 'release/main.o' -and $_ -ne 'main.o' } |
    ForEach-Object { 'build-win-release\release\' + ($_ -replace '^release[\\/]', '') } |
    Where-Object { $n = Split-Path $_ -Leaf; $exclude -notcontains $n }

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

$probeExe = "$outDir\card_action_probe.exe"
$final = @('-Wl,-subsystem,console', '-mthreads', '-o', $probeExe) + $objects + $extraObjects + @($probeObj) + $libs
Write-Host "objects=$($objects.Count) rebuilt=$($extraObjects.Count)"

Write-Host '=== linking ==='
$rsp = "$outDir\link.rsp"
$final | ForEach-Object { ($_ -replace '\\', '/') } | Set-Content -Path $rsp -Encoding ASCII
& g++.exe "@$rsp"
if ($LASTEXITCODE -ne 0) { throw 'link failed' }
Write-Host 'PROBE-BUILD-OK'








