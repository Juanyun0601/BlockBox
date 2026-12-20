@echo off
set PATH=D:\APP\Qt\Tools\mingw1310_64\bin;D:\APP\Qt\6.11.1\mingw_64\bin;%PATH%
cd /d D:\BlockBox\C-BlockBox\build-win-release
set CXXFLAGS=-c -include release\pch.h -fno-keep-inline-dllexport -pipe -O2 -Wall -Wextra -fexceptions -mthreads -DUNICODE -D_UNICODE -DWIN32 -DMINGW_HAS_SECURE_API=1 -DBLOCKBOX_OFFICIAL_BUILD -DQT_DEPRECATED_WARNINGS -DBLOCKBOX_BUILD_VERSION=\"beta13\" -D_WIN32_WINNT=0x0601 -DWINVER=0x0601 -DWINDOWS_OS -DBLOCKBOX_WORLDMAP_REMOTE_MODULE -DQT_NO_DEBUG -DQT_SVG_LIB -DQT_OPENGLWIDGETS_LIB -DQT_OPENGL_LIB -DQT_WIDGETS_LIB -DQT_GUI_LIB -DQT_NETWORK_LIB -DQT_CONCURRENT_LIB -DQT_CORE_LIB -DQT_NEEDS_QMAIN -I../../C-BlockBox -I. -I../styles -I../third_party/cubiomes -I../../../APP/Qt/6.11.1/mingw_64/include -I../../../APP/Qt/6.11.1/mingw_64/include/QtSvg -I../../../APP/Qt/6.11.1/mingw_64/include/QtOpenGLWidgets -I../../../APP/Qt/6.11.1/mingw_64/include/QtOpenGL -I../../../APP/Qt/6.11.1/mingw_64/include/QtWidgets -I../../../APP/Qt/6.11.1/mingw_64/include/QtGui -I../../../APP/Qt/6.11.1/mingw_64/include/QtNetwork -I../../../APP/Qt/6.11.1/mingw_64/include/QtConcurrent -I../../../APP/Qt/6.11.1/mingw_64/include/QtCore -Irelease -I/include -I../../../APP/Qt/6.11.1/mingw_64/mkspecs/win32-g++
g++ %CXXFLAGS% -o release\TopBar.o ..\components\TopBar.cpp
if errorlevel 1 exit /b 1
g++ %CXXFLAGS% -o release\mainwindow.o ..\mainwindow.cpp
if errorlevel 1 exit /b 1
echo REBUILD-OK
