#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/Internal/Api.h
//  Windows 平台层：系统头包含 + 宏隔离 + 字符串/错误码桥接
//
//  这个头是本模块**唯一**接触 <windows.h> 的地方，其余公开头只依赖它。
//  公开 API 一律不出现 Win32 类型（HANDLE / HWND / DWORD / BOOL …），
//  句柄用 void*、错误码用 UInt32、布尔用 bool，这样：
//    * 用户不需要为了用本模块而包含 windows.h；
//    * 不会因为 HANDLE 与 void* 的隐式转换、BOOL 与 bool 的宽度差异出问题；
//    * 换平台时公开接口的形状不变。
//
//  宏卫生
//  --------------------------------------------------------------------------
//  windows.h 会把 min / max / small / interface / ERROR 这类普通标识符
//  定义成宏，静默改写用户代码。本头在包含完系统头之后立刻执行
//  Internal/StripWindowsMacros.h 的清理清单：
//    * 通用名宏无条件清理（撤掉不影响任何 API）；
//    * ANSI/WIDE 映射宏（CreateFile → CreateFileA/W）默认清理，
//      清单在 Internal/WindowsAnsiMapping.h，并且**每个**引入 windows.h
//      的 ASL 头都会立刻执行一遍，保证 ASL 的声明不随 TU 的 UNICODE
//      设置改名。需要保留隐式映射时定义 ASL_WINDOWS_KEEP_ANSI_MAPPING=1。
//  本模块自己的所有 Win32 调用都显式写 ...W，不依赖映射宏。
// ============================================================================

#include "../../../Core/Types.h"
#include "../../../Core/Features.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #ifndef WINVER
        #define WINVER 0x0A00
    #endif
    #ifndef _WIN32_WINNT
        #define _WIN32_WINNT 0x0A00
    #endif

    // 系统头一次性全部在这里引入：清理清单执行之后不再包含任何 SDK 头，
    // 避免"清理完又被新头文件重新弄脏"。
    #include <windows.h>
    #include <tlhelp32.h>      // 进程 / 线程 / 模块快照
    #include <psapi.h>        // GetProcessMemoryInfo
    #include <iphlpapi.h>     // GetAdaptersAddresses（网络接口枚举）
    #include <sddl.h>         // ConvertSidToStringSidW
    #include <wincrypt.h>     // 证书存储枚举（CertOpenStore / CertEnumCertificatesInStore）
    #include <shellapi.h>     // ShellExecuteExW / SHEmptyRecycleBinW / SHFileOperationW
    #include <knownfolders.h> // FOLDERID_*（只需要 GUID 常量）
    #include <shlobj_core.h>  // SHGetKnownFolderPath

    // 注意：这里**不**包含 <shlobj.h>。它会连带拉进 shldisp.h，而后者在全局
    // 命名空间里声明了 `typedef class Shell Shell;`——用户一旦
    // `using namespace ASL::OSLibrary::Windows;`，`Shell` 就会和本模块的
    // ShellIntegration 撞名（即使我们已经避开了这个名字，别的类型也可能撞）。
    // 用 shlobj_core.h 能拿到同一个 SHGetKnownFolderPath，头文件还小一圈。
    #include <userenv.h>      // GetUserProfileDirectoryW

    #include "StripWindowsMacros.h"

    #include "../../../String.h"

    #include <cstddef>
    #include <cstring>
    #include <cwchar>
    #include <string>
    #include <string_view>

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  本模块所有句柄的公开表示
    // ========================================================================

    /// <summary>
    /// 原生句柄的不透明表示。
    /// </summary>
    /// <remarks>
    /// 与 <c>HANDLE</c> 的布局完全一致（都是指针宽度），但类型是 <c>void*</c>，
    /// 因此公开头文件不需要 <c>&lt;windows.h&gt;</c>，也不会把 <c>HANDLE</c>
    /// 这个 typedef 带进用户命名空间。
    /// 内部使用时用 <c>reinterpret_cast&lt;HANDLE&gt;</c> 换回去，这在
    /// Windows 上是 value-preserving 的。
    /// </remarks>
    using NativeHandle = void*;

    /// <summary>无效句柄：Win32 侧的 <c>NULL</c> / <c>INVALID_HANDLE_VALUE</c> 由各封装自行判定。</summary>
    inline constexpr NativeHandle InvalidNativeHandle = nullptr;

    namespace Internal
    {
        // --------------------------------------------------------------------
        //  UTF-8 <-> UTF-16
        //
        //  这里不走 Text/UnicodeString.h：那条路径会拖进整个 Unicode 数据库，
        //  而平台层只需要"原样搬运码元"。Windows 的 W 系列 API 收 UTF-16，
        //  本库的 String 是 UTF-8，所以只有这一处需要转换。
        // --------------------------------------------------------------------

        /// <summary>把 UTF-8 文本转成 UTF-16（供 Win32 的 W 系列 API 使用）。</summary>
        /// <param name="text">UTF-8 起始位置。</param>
        /// <param name="length">字节数；传 <c>InvalidIndex</c> 表示按 '\0' 结尾计算。</param>
        /// <returns>UTF-16 文本；转换失败时返回空串。</returns>
        [[nodiscard]] inline std::wstring Widen(const char* text, SizeType length = InvalidIndex)
        {
            if (text == nullptr)
            {
                return std::wstring();
            }
            const int inputLength = (length == InvalidIndex)
                                        ? static_cast<int>(std::strlen(text))
                                        : static_cast<int>(length);
            if (inputLength <= 0)
            {
                return std::wstring();
            }

            const int needed = ::MultiByteToWideChar(CP_UTF8, 0, text, inputLength, nullptr, 0);
            if (needed <= 0)
            {
                return std::wstring();
            }
            std::wstring result(static_cast<SizeType>(needed), L'\0');
            const int written = ::MultiByteToWideChar(CP_UTF8, 0, text, inputLength,
                                                      result.data(), needed);
            if (written <= 0)
            {
                return std::wstring();
            }
            result.resize(static_cast<SizeType>(written));
            return result;
        }

        /// <summary>把 UTF-8 文本转成 UTF-16。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>UTF-16 文本。</returns>
        [[nodiscard]] inline std::wstring Widen(const String& text)
        {
            return Widen(text.CStr(), text.Length());
        }

        /// <summary>把 UTF-16 文本转成 UTF-8。</summary>
        /// <param name="text">UTF-16 起始位置。</param>
        /// <param name="length">码元数；传 -1 表示按 '\0' 结尾计算。</param>
        /// <returns>UTF-8 文本；失败时返回空串。</returns>
        [[nodiscard]] inline String Narrow(const wchar_t* text, int length = -1)
        {
            if (text == nullptr)
            {
                return String();
            }
            const int inputLength = (length < 0) ? static_cast<int>(std::wcslen(text)) : length;
            if (inputLength <= 0)
            {
                return String();
            }

            const int needed = ::WideCharToMultiByte(CP_UTF8, 0, text, inputLength,
                                                     nullptr, 0, nullptr, nullptr);
            if (needed <= 0)
            {
                return String();
            }
            std::string buffer(static_cast<SizeType>(needed), '\0');
            const int written = ::WideCharToMultiByte(CP_UTF8, 0, text, inputLength,
                                                      buffer.data(), needed, nullptr, nullptr);
            if (written <= 0)
            {
                return String();
            }
            return String(buffer.c_str(), static_cast<SizeType>(written));
        }

        /// <summary>把 UTF-16 文本转成 UTF-8。</summary>
        /// <param name="text">UTF-16 文本。</param>
        /// <returns>UTF-8 文本。</returns>
        [[nodiscard]] inline String Narrow(const std::wstring& text)
        {
            return Narrow(text.c_str(), static_cast<int>(text.size()));
        }

        // --------------------------------------------------------------------
        //  错误码
        // --------------------------------------------------------------------

        /// <summary>读取线程最近一次失败的错误码（对应 <c>GetLastError</c>）。</summary>
        /// <returns>错误码。</returns>
        [[nodiscard]] inline UInt32 LastError() noexcept
        {
            return static_cast<UInt32>(::GetLastError());
        }

        /// <summary>写入线程最近一次错误码（对应 <c>SetLastError</c>）。</summary>
        /// <param name="code">错误码。</param>
        inline void SetLastError(UInt32 code) noexcept
        {
            ::SetLastError(static_cast<DWORD>(code));
        }

        // --------------------------------------------------------------------
        //  等待超时常量
        // --------------------------------------------------------------------

        /// <summary>无限等待（对应 <c>INFINITE</c>）。</summary>
        inline constexpr UInt32 InfiniteTimeout = 0xFFFFFFFFu;

        /// <summary>UTF-8 代码页（对应 <c>CP_UTF8</c>）。</summary>
        inline constexpr UInt32 Utf8CodePage = 65001u;
    }  // namespace Internal
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
