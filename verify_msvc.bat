@echo off
rem ============================================================================
rem  verify_msvc.bat —— MSVC 验证驱动（/std:c++20 与 /std:c++latest 两套）
rem
rem  为什么不用 vcvars64.bat
rem  --------------------------------------------------------------------------
rem  vcvars64.bat 内部会调用 reg.exe 探测注册表，而当前工作区的安全策略阻止
rem  reg.exe 执行，导致环境变量初始化失败（表现为 C1083: 无法打开 stddef.h）。
rem  这里改为**显式**设置工具集与 SDK 路径，完全不碰注册表。
rem
rem  用法（项目根目录）：
rem      verify_msvc.bat            rem /std:c++20  /W4
rem      verify_msvc.bat 20         rem 同上（显式）
rem      verify_msvc.bat latest     rem /std:c++latest /W4
rem
rem  若本机 MSVC / SDK 版本不同，改下面三个变量即可。
rem ============================================================================
setlocal
set "VCTOOLS=C:\Program Files\Microsoft Visual Studio\18\Community\VC\Tools\MSVC\14.52.37025"
set "SDKROOT=C:\Program Files (x86)\Windows Kits\10"
set "SDKVER=10.0.26100.0"
set "INCLUDE=%VCTOOLS%\include;%SDKROOT%\Include\%SDKVER%\ucrt;%SDKROOT%\Include\%SDKVER%\shared;%SDKROOT%\Include\%SDKVER%\um;%SDKROOT%\Include\%SDKVER%\winrt"
set "LIB=%VCTOOLS%\lib\x64;%SDKROOT%\Lib\%SDKVER%\ucrt\x64;%SDKROOT%\Lib\%SDKVER%\um\x64"
set "PATH=%VCTOOLS%\bin\Hostx64\x64;%PATH%"
set STDFLAG=/std:c++20
set TAG=20
if /i "%~1"=="latest" set STDFLAG=/std:c++latest
if /i "%~1"=="latest" set TAG=latest
if not exist build mkdir build
"%VCTOOLS%\bin\Hostx64\x64\cl.exe" /nologo %STDFLAG% /EHsc /O2 /utf-8 /bigobj /W4 /STACK:16777216 /DNDEBUG /Fe:build\ASL_Tests_msvc%TAG%.exe /Fo:build\ASL_Tests_msvc%TAG%.obj tests\ASL_Tests.cpp ws2_32.lib psapi.lib iphlpapi.lib winmm.lib advapi32.lib user32.lib shell32.lib ole32.lib uuid.lib userenv.lib version.lib crypt32.lib d3d11.lib d3d12.lib d3d9.lib dxgi.lib d3dcompiler.lib opengl32.lib gdi32.lib
if errorlevel 1 exit /b 1
build\ASL_Tests_msvc%TAG%.exe
exit /b %errorlevel%
