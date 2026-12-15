@echo off
rem ===========================================================================
rem  AISlopLibrary —— MSVC（cl.exe）构建脚本
rem
rem  用法：先打开 "x64 Native Tools Command Prompt for VS"，然后在本目录执行
rem      build_msvc.bat
rem
rem  说明：
rem    /utf-8   源文件是 UTF-8 无 BOM，不加会刷几百条 C4819
rem    /bigobj  测试套件模板实例化太多，默认 obj 格式会报 C1128
rem    本库已避免 __VA_OPT__，所以**不需要** /Zc:preprocessor
rem ===========================================================================
setlocal
rem  Language standard: default C++20, pass "latest" to use /std:c++latest
set ASL_STD=/std:c++20
if /i "%1"=="latest" set ASL_STD=/std:c++latest
where cl >nul 2>&1
if errorlevel 1 (
    echo [!] 找不到 cl.exe，请在 "x64 Native Tools Command Prompt for VS" 里运行本脚本。
    exit /b 1
)
if not exist build mkdir build

echo === 编译测试套件 ===
cl /nologo %ASL_STD% /EHsc /O2 /utf-8 /bigobj /W3 /STACK:16777216 /DNDEBUG ^
   /Fe:build\ASL_Tests.exe /Fo:build\ASL_Tests_msvc.obj ^
   tests\ASL_Tests.cpp ws2_32.lib psapi.lib iphlpapi.lib winmm.lib advapi32.lib user32.lib shell32.lib ole32.lib uuid.lib userenv.lib d3d11.lib d3d12.lib d3d9.lib dxgi.lib d3dcompiler.lib opengl32.lib gdi32.lib
if errorlevel 1 (
    echo [!] 编译失败
    exit /b 1
)

echo.
echo === 运行测试套件 ===
build\ASL_Tests.exe
exit /b %errorlevel%
