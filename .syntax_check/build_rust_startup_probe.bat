@echo off
set PATH=D:\APP\Qt\Tools\mingw1310_64\bin;D:\APP\Qt\6.11.1\mingw_64\bin;%PATH%
cd /d D:\BlockBox\C-BlockBox
if not exist .tmp_rust_startup_probe mkdir .tmp_rust_startup_probe
g++ -c -include build-win-release\release\pch.h -fno-keep-inline-dllexport -pipe -O2 -Wall -Wextra -fexceptions -mthreads -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DBLOCKBOX_OFFICIAL_BUILD -DQT_DEPRECATED_WARNINGS -DBLOCKBOX_BUILD_VERSION=\"beta13\" -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -DWINDOWS_OS -DQT_NO_DEBUG -DQT_SVG_LIB -DQT_OPENGLWIDGETS_LIB -DQT_OPENGL_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_NETWORK_LIB -DQT_CONCURRENT_LIB -DQT_CORE_LIB -DQT_NEEDS_QMAIN -ID:/BlockBox/C-BlockBox -ID:/BlockBox/C-BlockBox/styles -ID:/BlockBox/C-BlockBox/third_party/cubiomes -ID:/APP/Qt/6.11.1/mingw_64/include -ID:/APP/Qt/6.11.1/mingw_64/include/QtSvg -ID:/APP/Qt/6.11.1/mingw_64/include/QtOpenGLWidgets -ID:/APP/Qt/6.11.1/mingw_64/include/QtOpenGL -ID:/APP/Qt/6.11.1/mingw_64/include/QtWidgets -ID:/APP/Qt/6.11.1/mingw_64/include/QtGui -ID:/APP/Qt/6.11.1/mingw_64/include/QtNetwork -ID:/APP/Qt/6.11.1/mingw_64/include/QtConcurrent -ID:/APP/Qt/6.11.1/mingw_64/include/QtCore -ID:/APP/Qt/6.11.1/mingw_64/mkspecs/win32-g++ -Ibuild-win-release/release -o .tmp_rust_startup_probe\probe.o tests\rust_startup_probe.cpp
if errorlevel 1 exit /b 1
g++ -Wl,-subsystem,console -mthreads -o .tmp_rust_startup_probe\rust_startup_probe.exe @.tmp_rust_startup_probe\link.rsp
if errorlevel 1 exit /b 1
echo PROBE-BUILD-OK
