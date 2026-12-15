# AISlopLibrary (ASL)
# A standard-library-grade C++ extension class library.
#
# Modules: collections (List/LinkedList/Dictionary/Concurrent/ObjectModel),
#          buffers (ArrayPool/MemoryPool), channels (Channel<T>), algorithms,
#          string/text (incl. regex), mathematics (BigInt/BigFloat),
#          cryptography (AES-NI / SHA-NI accelerated), reflection + JSON,
#          network, IO (Enumeration / Pipes / Pipelines / Compression / Readers),
#          time, timers, threading (Parallel / Interlocked), runtime facade
#          (incl. SIMD), diagnostics (Debug / Trace / Activity / Logging / Process),
#          LINQ-style queries, XML (DOM / XmlReader / XmlWriter / XPath / Linq),
#          caching (MemoryCache), formats (Tar), component model,
#          buffers (BinaryPrimitives / Utf8Formatter / Base64),
#          rate limiting, interop (NativeMemory / MemoryMarshal), metrics,
#          immutable + frozen collections, mutable JSON DOM (JsonNode),
#          EventSource tracing, resources (ResourceManager), memory-mapped files,
#          WebSockets, XML Schema validation, XML serialization, XSLT subset,
#          expression trees, DataTable/DataSet + SqlTypes (System.Data), CBOR,
#          Security.Principal, Microsoft.Win32.Registry,
#          platform bindings (Drawing / Media, gated by ASL_ENABLE_* macros),
#          high-performance allocators.
#
# Build (Visual Studio clang toolset):
#   cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=clang++
#   cmake --build build --config Release -j
#   ctest --test-dir build --output-on-failure

cmake_minimum_required(VERSION 3.16)
project(ASL VERSION 1.0.0 LANGUAGES CXX)

# 语言标准：默认 C++20；可用 -DASL_CXX_STANDARD=23（或 26）切到更新的标准。
# 库本身只依赖 C++20 特性，新标准下同样编译通过（clang -std=c++2c、MSVC /std:c++latest 均已验证）。
set(ASL_CXX_STANDARD "20" CACHE STRING "C++ standard version for ASL (20 / 23 / 26)")
set(CMAKE_CXX_STANDARD ${ASL_CXX_STANDARD})
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

option(BUILD_TESTS "Build the ASL test suite" ON)
option(BUILD_BENCHMARKS "Build the ASL benchmark (performance smoke test)" OFF)

# 预编译头（默认关闭）。实测（clang 22 / MSVC STL，8 个中小 TU）：
#   串行 145.7s → 并行 23.3s → 并行 + PCH 6.4s（合计约 22.6x）。
# 但 PCH 对**单个巨型 TU 是负收益**（本仓库 37921 行测试 TU：156.7s → 338s），
# 因为省下的前端时间抵不过反序列化开销。因此默认关闭，只在把源码拆成多个
# 中小型 TU 的工程里开启；ASL_Tests 本身不启用。
option(ASL_ENABLE_PCH "Use a precompiled header for multi-TU consumers" OFF)

# 按需包含：若只用某个门类，包含分域汇总头即可（无需 ASL/ASL.h 全量 556078 行）：
#   ASL/Core/Core.h · ASL/Algorithms/Algorithms.h · ASL/Mathematics/Mathematics.h
#   ASL/Cryptography/Cryptography.h · ASL/Time/Time.h · ASL/Net/Net.h
#   Extension/Utility/Utility.h
# 实测前端：全量汇总头约 12.3s → Core 分域头 2.3s（约 5.4x）。

if(MSVC)
    # /utf-8   : 源文件是 UTF-8 无 BOM，cl.exe 默认按系统代码页读会刷 C4819
    # /bigobj  : 测试套件模板实例化太多，默认 obj 格式会报 C1128
    # 不强制 /Zc:preprocessor：库已避免 __VA_OPT__，传统预处理器也能编
    add_compile_options(/W4 /wd4200 /wd4201 /wd4505 /EHsc /GR- /Zc:__cplusplus /utf-8 /bigobj)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(/O2 /DNDEBUG)
    else()
        add_compile_options(/Od /DDEBUG)
    endif()
else()
    # clang / gcc（含 VS 的 clang 工具集）
    add_compile_options(-Wall -Wextra -Wpedantic -Wno-character-conversion)
    if(CMAKE_BUILD_TYPE STREQUAL "Release")
        add_compile_options(-O2 -DNDEBUG)
    else()
        add_compile_options(-g -O0)
    endif()
endif()

# 库本身是 header-only：INTERFACE 目标只负责传递包含目录与平台依赖
add_library(ASL INTERFACE)
target_include_directories(ASL INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# PCH 作为 INTERFACE 目标传出：消费者 `target_link_libraries(app PRIVATE ASL ASL_Pch)`
# 即可让多个 TU 共享同一份预编译头。C++20 语法，clang / GCC / MSVC 均可。
if(ASL_ENABLE_PCH)
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/ASL_Pch.h"
         "#pragma once\n#include \"ASL/ASL.h\"\n#include \"Extension/Extension.h\"\n")
    add_library(ASL_Pch INTERFACE)
    target_include_directories(ASL_Pch INTERFACE ${CMAKE_CURRENT_BINARY_DIR})
    # target_precompile_headers 自 CMake 3.16 起支持 INTERFACE 库
    target_precompile_headers(ASL_Pch INTERFACE "${CMAKE_CURRENT_BINARY_DIR}/ASL_Pch.h")
endif()

# 平台依赖：
#   ws2_32    —— 网络模块（Winsock）
#   psapi     —— Runtime::GC 读取进程工作集
#   advapi32  —— Security::Principal（进程令牌）与 Microsoft.Win32.Registry
#   user32    —— OSLibrary::Windows（屏幕度量 / 剪贴板 / MessageBox）
#   shell32   —— OSLibrary::Windows（ShellExecute / 已知文件夹 / 回收站）
#   ole32     —— OSLibrary::Windows（CoTaskMemFree / COM 套间）
#   uuid      —— OSLibrary::Windows（FOLDERID_* 常量定义）
#   userenv   —— OSLibrary::Windows（GetUserProfileDirectory）
#   d3d11     —— Graphics::Direct3D11 后端
#   d3d9      —— Graphics::Direct3D9 后端（SM3）
#   d3d12     —— Graphics::Direct3D12 后端
#   dxgi      —— Graphics::Direct3D11/12 交换链 / 适配器枚举
#   d3dcompiler —— Graphics 运行时编译 HLSL
#   gdi32     —— Graphics::OpenGL 后端的隐藏窗口像素格式（ChoosePixelFormat）
#   注意：OpenGL 后端不链接 opengl32.lib（函数指针全部运行期解析），
#         Vulkan 后端不链接 vulkan-1.lib（动态 LoadLibrary）。
if(WIN32)
    target_link_libraries(ASL INTERFACE ws2_32 psapi iphlpapi winmm advapi32
                                      user32 shell32 ole32 uuid userenv
                                      d3d11 d3d12 d3d9 dxgi d3dcompiler gdi32)
endif()

if(BUILD_TESTS)
    enable_testing()

    add_executable(ASL_Tests tests/ASL_Tests.cpp)
    target_link_libraries(ASL_Tests PRIVATE ASL)

    if(NOT MSVC)
        target_compile_options(ASL_Tests PRIVATE -O2)
    else()
        target_compile_options(ASL_Tests PRIVATE /O2 /Zc:__cplusplus)
    endif()

    add_test(NAME ASL_Tests COMMAND ASL_Tests)
endif()

if(BUILD_BENCHMARKS)
    add_executable(ASL_SortBenchmark bench/ASL_SortBenchmark.cpp)
    target_link_libraries(ASL_SortBenchmark PRIVATE ASL)
    if(NOT MSVC)
        target_compile_options(ASL_SortBenchmark PRIVATE -O2)
    else()
        target_compile_options(ASL_SortBenchmark PRIVATE /O2 /Zc:__cplusplus)
    endif()

    add_executable(ASL_Benchmark bench/ASL_Benchmark.cpp)
    target_link_libraries(ASL_Benchmark PRIVATE ASL)
    if(NOT MSVC)
        target_compile_options(ASL_Benchmark PRIVATE -O2)
    else()
        target_compile_options(ASL_Benchmark PRIVATE /O2 /Zc:__cplusplus)
    endif()

    # 脚本引擎执行基准：为 VM 优化提供可重复的量化基线
    add_executable(ASL_DelegateBenchmark bench/ASL_DelegateBenchmark.cpp)
    target_link_libraries(ASL_DelegateBenchmark PRIVATE ASL)
    if(NOT MSVC)
        target_compile_options(ASL_DelegateBenchmark PRIVATE -O2)
    else()
        target_compile_options(ASL_DelegateBenchmark PRIVATE /O2 /Zc:__cplusplus)
    endif()

    add_executable(ASL_ScriptBenchmark bench/ASL_ScriptBenchmark.cpp)
    target_link_libraries(ASL_ScriptBenchmark PRIVATE ASL)
    if(NOT MSVC)
        target_compile_options(ASL_ScriptBenchmark PRIVATE -O2)
    else()
        target_compile_options(ASL_ScriptBenchmark PRIVATE /O2 /Zc:__cplusplus)
    endif()
endif()
