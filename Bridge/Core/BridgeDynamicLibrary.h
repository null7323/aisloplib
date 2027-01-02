#pragma once

// ============================================================================
//  Bridge/Core/BridgeDynamicLibrary.h
//  跨平台动态库加载与符号解析（不引入 <windows.h>）
//
//  用途
//  --------------------------------------------------------------------------
//  Python / Lua / Node / .NET hostfxr 等运行时都以动态库形式存在。为了保持
//  ASL 头文件可独立包含、且不污染 Windows 宏命名空间，这里仅声明最小的
//  kernel32 入口（Windows）或包含 <dlfcn.h>（POSIX），把 C ABI 函数指针
//  安全地解析成强类型指针。
//
//  安全约定
//  * 加载失败返回 BridgeStatus::LibraryLoadFailed；
//  * 符号缺失返回 BridgeStatus::SymbolNotFound；
//  * 析构时自动释放库句柄，禁止在库卸载后使用已解析的函数指针。
// ============================================================================

#include "../../ASL/Core/Features.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstring>
#include "BridgeError.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
    // 与 Windows SDK（libloaderapi.h，保护宏 _APISETLIBLOADER_）声明保持类型一致：
    // HMODULE 即 HINSTANCE__*，FARPROC 在 x64 上为 long long (__stdcall*)()。
    // 无论本头先于或后于 <windows.h> 被包含都不会产生冲突的重声明。
    #ifndef _APISETLIBLOADER_
        struct HINSTANCE__;
        using AslFarProc = long long(__stdcall*)();
        extern "C"
        {
            /// <summary>Win32 LoadLibraryA 声明（与 SDK 签名一致）。</summary>
            __declspec(dllimport) HINSTANCE__* __stdcall LoadLibraryA(const char* fileName);
            /// <summary>Win32 FreeLibrary 声明（与 SDK 签名一致）。</summary>
            __declspec(dllimport) int __stdcall FreeLibrary(HINSTANCE__* module);
            /// <summary>Win32 GetProcAddress 声明（与 SDK 签名一致）。</summary>
            __declspec(dllimport) AslFarProc __stdcall GetProcAddress(HINSTANCE__* module,
                                                                      const char* name);
        }
    #endif
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
    #include <dlfcn.h>
#endif

namespace ASL::Bridge
{
    /// <summary>动态库句柄持有者：RAII 加载与符号解析。</summary>
    class BridgeDynamicLibrary final
    {
    public:
        /// <summary>构造空的库持有者。</summary>
        BridgeDynamicLibrary() noexcept = default;

        /// <summary>析构时自动卸载动态库。</summary>
        ~BridgeDynamicLibrary() { Close(); }

        /// <summary>禁止拷贝（避免重复释放库句柄）。</summary>
        BridgeDynamicLibrary(const BridgeDynamicLibrary&) = delete;

        /// <summary>禁止拷贝赋值。</summary>
        BridgeDynamicLibrary& operator=(const BridgeDynamicLibrary&) = delete;

        /// <summary>移动构造并转移库句柄所有权。</summary>
        /// <param name="other">被移动的库持有者。</param>
        BridgeDynamicLibrary(BridgeDynamicLibrary&& other) noexcept
            : handle(other.handle)
        {
            other.handle = nullptr;
        }

        /// <summary>移动赋值并释放当前库句柄。</summary>
        /// <param name="other">被移动的库持有者。</param>
        /// <returns>当前对象引用。</returns>
        BridgeDynamicLibrary& operator=(BridgeDynamicLibrary&& other) noexcept
        {
            if (this != &other)
            {
                Close();
                handle = other.handle;
                other.handle = nullptr;
            }
            return *this;
        }

        /// <summary>按平台名称加载动态库。</summary>
        /// <param name="fileName">库文件名或绝对路径；Windows 可为 "python313.dll"。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>加载成功返回 true。</returns>
        bool Open(const String& fileName, BridgeError& error)
        {
            Close();
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            handle = ::LoadLibraryA(fileName.CStr());
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            handle = ::dlopen(fileName.CStr(), RTLD_NOW | RTLD_LOCAL);
#else
            (void)fileName;
            error = BridgeError(BridgeStatus::Unsupported,
                                String("dynamic library loading is disabled on this platform"),
                                String("BridgeDynamicLibrary"));
            return false;
#endif
            if (handle == nullptr)
            {
                error = BridgeError(BridgeStatus::LibraryLoadFailed,
                                    String("failed to load dynamic library: ") + fileName,
                                    String("BridgeDynamicLibrary"));
                return false;
            }
            return true;
        }

        /// <summary>卸载当前动态库（可重复调用）。</summary>
        void Close() noexcept
        {
            if (handle == nullptr) { return; }
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            ::FreeLibrary(static_cast<HINSTANCE__*>(handle));
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            ::dlclose(handle);
#endif
            handle = nullptr;
        }

        /// <summary>判断是否已成功加载库。</summary>
        /// <returns>句柄非空返回 true。</returns>
        [[nodiscard]] bool IsOpen() const noexcept { return handle != nullptr; }

        /// <summary>解析符号为无类型函数地址。</summary>
        /// <param name="symbolName">导出符号名。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>符号地址；缺失时返回 nullptr。</returns>
        [[nodiscard]] void* ResolveRaw(const char* symbolName, BridgeError& error) const noexcept
        {
            if (handle == nullptr || symbolName == nullptr)
            {
                error = BridgeError(BridgeStatus::InvalidArgument,
                                    String("library is closed or symbol name is null"),
                                    String("BridgeDynamicLibrary"));
                return nullptr;
            }
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            void* address = reinterpret_cast<void*>(
                ::GetProcAddress(static_cast<HINSTANCE__*>(handle), symbolName));
#elif ASL_PLATFORM_POSIX && ASL_ENABLE_PLATFORM_BINDINGS
            void* address = ::dlsym(handle, symbolName);
#else
            (void)symbolName;
            void* address = nullptr;
#endif
            if (address == nullptr)
            {
                error = BridgeError(BridgeStatus::SymbolNotFound,
                                    String("symbol not found: ") + String(symbolName),
                                    String("BridgeDynamicLibrary"));
            }
            return address;
        }

        /// <summary>把符号解析为指定函数指针类型（C++ 严格别名安全的 memcpy 转换）。</summary>
        /// <typeparam name="Fn">目标函数指针类型。</typeparam>
        /// <param name="symbolName">导出符号名。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>函数指针；失败时为 nullptr。</returns>
        template <typename Fn>
        [[nodiscard]] Fn Resolve(const char* symbolName, BridgeError& error) const noexcept
        {
            void* raw = ResolveRaw(symbolName, error);
            Fn fn = nullptr;
            if (raw != nullptr)
            {
                std::memcpy(&fn, &raw, sizeof(fn));
            }
            return fn;
        }

    private:
        /// <summary>平台原生库句柄。</summary>
        void* handle = nullptr;
    };
}
