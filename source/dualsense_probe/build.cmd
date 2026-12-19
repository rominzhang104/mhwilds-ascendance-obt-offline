@echo off
setlocal
cd /d "%~dp0" || exit /b 1
if not exist "%SDL3_DIR%\lib\x64\SDL3.lib" (
    echo Set SDL3_DIR to the extracted SDL3 VC development directory.
    exit /b 1
)
if /i not "%VSCMD_ARG_TGT_ARCH%"=="x64" call "%~dp0..\msvc_env.cmd"
if errorlevel 1 exit /b 1
if not exist out mkdir out
cl /nologo /utf-8 /O2 /EHsc /std:c++17 /MT /I"%SDL3_DIR%\include" /Foout\ /Feout\DualSenseProbe.exe sensor.cpp probe.cpp "%SDL3_DIR%\lib\x64\SDL3.lib"
if errorlevel 1 exit /b 1
copy /Y "%SDL3_DIR%\lib\x64\SDL3.dll" out\ >nul || exit /b 1
out\DualSenseProbe.exe --self-test
exit /b %errorlevel%
