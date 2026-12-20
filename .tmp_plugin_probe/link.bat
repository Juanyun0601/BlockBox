@echo off
setlocal
set PATH=D:\APP\Qt\Tools\mingw1310_64\bin;D:\APP\Qt\6.11.1\mingw_64\bin;%PATH%
cd /d D:\BlockBox\C-BlockBox\build-win-release
for /f "tokens=2 delims==" %%a in ('findstr /b /c:"LIBS" Makefile.Release') do set LIBS=%%a
g++ -Wl,-subsystem,console -mthreads -o ..\.tmp_plugin_probe\plugin_probe.exe @release\object_script.NavGroupsProbe.Release ..\.tmp_plugin_probe\probe.o %LIBS%
