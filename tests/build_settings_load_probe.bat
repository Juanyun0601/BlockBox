@echo off
REM ============================================================================
REM 设置页加载耗时探针（tests/settings_load_timing_probe.cpp）的构建脚本
REM
REM 前提：build-win-release 里已经把主程序编好（release\object_script.BlockBoxWindows.Release
REM       是 qmake 链接时生成的目标文件清单，这里借它把主程序全部目标文件链进探针，
REM       只把 release\main.o 换成探针自己的 main）。
REM
REM 用法：build_settings_load_probe.bat
REM       然后跑 build-win-release\probe_out\settings_load_timing_probe.exe
REM       （想在没有显示器的环境里跑，先 set QT_QPA_PLATFORM=offscreen）
REM ============================================================================
setlocal
set PATH=D:/APP/Qt/Tools/mingw1310_64/bin;D:/APP/Qt/6.11.1/mingw_64/bin;%PATH%
set ROOT=%~dp0..
set QT=D:/APP/Qt/6.11.1/mingw_64

cd /d "%ROOT%\build-win-release" || exit /b 1
if not exist release\object_script.BlockBoxWindows.Release (
    echo [x] 找不到 release\object_script.BlockBoxWindows.Release，请先在 build-win-release 里完整编译一次主程序
    exit /b 1
)

set DEFS=-c -include release\pch.h -fno-keep-inline-dllexport -pipe -O2 -fexceptions -mthreads -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DQT_DEPRECATED_WARNINGS -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -DWINDOWS_OS -DBLOCKBOX_WORLDMAP_REMOTE_MODULE -DQT_NO_DEBUG -DQT_SVG_LIB -DQT_OPENGLWIDGETS_LIB -DQT_OPENGL_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_NETWORK_LIB -DQT_CONCURRENT_LIB -DQT_CORE_LIB -DQT_NEEDS_QMAIN
set INCS=-I.. -I. -I../styles -I../third_party/cubiomes -I%QT%/include -I%QT%/include/QtSvg -I%QT%/include/QtOpenGLWidgets -I%QT%/include/QtOpenGL -I%QT%/include/QtWidgets -I%QT%/include/QtGui -I%QT%/include/QtNetwork -I%QT%/include/QtConcurrent -I%QT%/include/QtCore -I%QT%/mkspecs/win32-g++
set LIBS=-lz -lpdh -liphlpapi -ldwmapi -lgdi32 -lole32 -lshell32 -lshlwapi -luuid -lcomdlg32 -lpsapi -luser32 -ladvapi32 -lws2_32 -loleaut32 %QT%/lib/libQt6Svg.a %QT%/lib/libQt6OpenGLWidgets.a %QT%/lib/libQt6OpenGL.a %QT%/lib/libQt6Widgets.a %QT%/lib/libQt6Gui.a %QT%/lib/libQt6Network.a %QT%/lib/libQt6Concurrent.a %QT%/lib/libQt6Core.a release\BlockBoxWindows_resource_res.o -lmingw32 %QT%/lib/libQt6EntryPoint.a -lshell32

echo [1/2] 编译探针...
g++ %DEFS% %INCS% -o probe_out\settings_load_timing_probe.o ..\tests\settings_load_timing_probe.cpp || exit /b 1

echo [2/2] 链接探针（借用主程序目标文件，去掉 release\main.o）...
findstr /v /c:"release/main.o" release\object_script.BlockBoxWindows.Release > probe_out\object_script.SettingsLoadProbe.Release
echo probe_out/settings_load_timing_probe.o>> probe_out\object_script.SettingsLoadProbe.Release
g++ -Wl,-s -Wl,-subsystem,console -mthreads -o probe_out\settings_load_timing_probe.exe @probe_out\object_script.SettingsLoadProbe.Release %LIBS% || exit /b 1

echo.
echo [ok] 探针已生成：build-win-release\probe_out\settings_load_timing_probe.exe
endlocal
