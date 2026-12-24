#pragma once

// ============================================================================
//  ASL/Runtime/Environment.h
//  进程与操作系统环境（对应 System.Environment）
//
//  约定：
//    * 所有字符串统一为 UTF-8 的 String；Windows 上内部走 W 系列 API 再转换，
//      因此中文路径 / 用户名不会出现乱码；
//    * 与磁盘相关的 CurrentDirectory 直接复用 IO::Path，避免两套实现漂移。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../IO/Path.h"
#include "../String.h"
#include "../Text/Encoding.h"

#include <cstdio>
#include <cstdlib>

#if defined(_WIN32)
    #ifndef WIN32_LEAN_AND_MEAN
        #define WIN32_LEAN_AND_MEAN
    #endif
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
    #include "../Internal/WindowsAnsiMapping.h"
#else
    #include <sys/utsname.h>
    #include <unistd.h>
#endif

namespace ASL::Runtime
{
    namespace Implementation
    {
#if defined(_WIN32)
        /// <summary>UTF-16 -&gt; UTF-8</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String FromWide(const wchar_t* text, int length = -1)
        {
            if (text == nullptr)
            {
                return String();
            }
            int count = (length < 0) ? static_cast<int>(::wcslen(text)) : length;
            if (count <= 0)
            {
                return String();
            }

            Collections::List<char> utf8;
            (void)Text::Utf8Codec::ConvertUtf16ToUtf8(
                Collections::Span<const char16_t>(reinterpret_cast<const char16_t*>(text),
                                                 static_cast<SizeType>(count)),
                utf8);
            return String(utf8.Data(), utf8.Count());
        }
#endif
    }  // namespace Implementation

    // ========================================================================
    //  Environment
    // ========================================================================
    /// <summary>类型 <c>Environment</c>：职责与用法见下列公开成员。</summary>
    class Environment final
    {
    public:
        /// <summary>提供 <c>Environment</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Environment() = delete;

        /// <summary>平台换行符：Windows 为 "\r\n"，其余为 "\n"</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const char* NewLine() noexcept
        {
#if defined(_WIN32)
            return "\r\n";
#else
            return "\n";
#endif
        }

        /// <summary>逻辑处理器数量（含超线程）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType ProcessorCount() noexcept
        {
#if defined(_WIN32)
            SYSTEM_INFO info;
            ::GetSystemInfo(&info);
            return static_cast<SizeType>(info.dwNumberOfProcessors);
#else
            long count = ::sysconf(_SC_NPROCESSORS_ONLN);
            return count > 0 ? static_cast<SizeType>(count) : 1;
#endif
        }

        /// <summary>内存页大小（字节）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType SystemPageSize() noexcept
        {
#if defined(_WIN32)
            SYSTEM_INFO info;
            ::GetSystemInfo(&info);
            return static_cast<SizeType>(info.dwPageSize);
#else
            long size = ::sysconf(_SC_PAGESIZE);
            return size > 0 ? static_cast<SizeType>(size) : 4096;
#endif
        }

        /// <summary>提供 <c>MachineName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String MachineName()
        {
#if defined(_WIN32)
            wchar_t buffer[256] = {};
            DWORD length = 256;
            if (::GetComputerNameW(buffer, &length) == 0)
            {
                return String();
            }
            return Implementation::FromWide(buffer, static_cast<int>(length));
#else
            char buffer[256] = {};
            if (::gethostname(buffer, sizeof(buffer)) != 0)
            {
                return String();
            }
            return String(buffer);
#endif
        }

        /// <summary>
        /// 当前登录用户名
        ///
        /// 直接读环境变量而不是 GetUserNameW：后者在 advapi32 里，
        /// 会让纯头文件的库多出一个链接依赖；而 USERNAME 由系统在登录时
        /// 写入，语义与 GetUserNameW 一致。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String UserName()
        {
#if defined(_WIN32)
            return GetEnvironmentVariable("USERNAME");
#else
            return GetEnvironmentVariable("USER");
#endif
        }

        /// <summary>操作系统版本描述，例如 "Windows 10.0.22631" 或 "Linux 6.8.0"</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String OSVersion()
        {
#if defined(_WIN32)
            // GetVersionEx 在 Win8.1 之后会对未声明兼容性的进程撒谎，
            // 这里直接问 ntdll 的 RtlGetVersion，拿到真实版本号。
            using RtlGetVersionType = LONG (*)(PRTL_OSVERSIONINFOW);

            StringBuilder builder;
            builder.Append("Windows ");

            HMODULE module = ::GetModuleHandleW(L"ntdll.dll");
            RTL_OSVERSIONINFOW info = {};
            info.dwOSVersionInfoSize = sizeof(info);
            bool resolved = false;
            if (module != nullptr)
            {
                auto function = reinterpret_cast<RtlGetVersionType>(
                    reinterpret_cast<void*>(::GetProcAddress(module, "RtlGetVersion")));
                if (function != nullptr && function(&info) == 0)
                {
                    resolved = true;
                }
            }

            if (!resolved)
            {
                return String("Windows");
            }

            builder.Append(static_cast<Int64>(info.dwMajorVersion));
            builder.Append('.');
            builder.Append(static_cast<Int64>(info.dwMinorVersion));
            builder.Append('.');
            builder.Append(static_cast<Int64>(info.dwBuildNumber));
            return builder.ToStringMove();
#else
            struct utsname info = {};
            if (::uname(&info) != 0)
            {
                return String();
            }
            return String(info.sysname) + String(" ") + String(info.release);
#endif
        }

        /// <summary>提供 <c>Is64BitProcess</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool Is64BitProcess() noexcept
        {
#if defined(_WIN64) || defined(__x86_64__) || defined(__aarch64__) || defined(_M_ARM64)
            return true;
#else
            return false;
#endif
        }

        /// <summary>提供 <c>Is64BitOperatingSystem</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool Is64BitOperatingSystem() noexcept
        {
#if defined(_WIN32)
            BOOL isWow64 = 0;
            if (::IsWow64Process(::GetCurrentProcess(), &isWow64) != 0 && isWow64 != 0)
            {
                return true;   // 32 位进程跑在 64 位系统上
            }
            return Is64BitProcess();
#else
            return Is64BitProcess();
#endif
        }

        /// <summary>提供 <c>CurrentDirectory</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String CurrentDirectory()
        {
            return IO::Path::GetCurrentDirectory();
        }

        /// <summary>设置 <c>SetCurrentDirectory</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="path">文件或路径字符串。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool SetCurrentDirectory(const String& path)
        {
            return IO::Path::SetCurrentDirectory(path);
        }

        /// <summary>当前进程的命令行（Windows 上原样返回 GetCommandLineW）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String CommandLine()
        {
#if defined(_WIN32)
            return Implementation::FromWide(::GetCommandLineW());
#else
            // 通过 /proc/self/cmdline 还原，参数之间以 '\0' 分隔
            FILE* file = std::fopen("/proc/self/cmdline", "rb");
            if (file == nullptr)
            {
                return String();
            }
            char buffer[4096] = {};
            SizeType read = std::fread(buffer, 1, sizeof(buffer) - 1, file);
            std::fclose(file);
            if (read == 0)
            {
                return String();
            }
            StringBuilder builder;
            for (SizeType i = 0; i < read; ++i)
            {
                builder.Append(buffer[i] == '\0' ? ' ' : buffer[i]);
            }
            return builder.ToString().Trim();
#endif
        }

        /// <summary>系统启动以来的毫秒数（对应 Environment.TickCount64）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int64 TickCount() noexcept
        {
#if defined(_WIN32)
            return static_cast<Int64>(::GetTickCount64());
#else
            struct timespec now = {};
            ::clock_gettime(CLOCK_MONOTONIC, &now);
            return static_cast<Int64>(now.tv_sec) * 1000 + now.tv_nsec / 1000000;
#endif
        }

        /// <summary>提供 <c>ProcessId</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 ProcessId() noexcept
        {
#if defined(_WIN32)
            return static_cast<UInt32>(::GetCurrentProcessId());
#else
            return static_cast<UInt32>(::getpid());
#endif
        }

        /// <summary>提供 <c>Exit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="exitCode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Exit(int exitCode) noexcept
        {
            std::exit(exitCode);
        }

        /// <summary>读取环境变量；不存在时返回空串</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetEnvironmentVariable(const char* name)
        {
            if (name == nullptr)
            {
                return String();
            }
#if defined(_WIN32)
            wchar_t wideName[256] = {};
            int converted = ::MultiByteToWideChar(CP_UTF8, 0, name, -1, wideName, 256);
            if (converted <= 0)
            {
                return String();
            }
            DWORD length = ::GetEnvironmentVariableW(wideName, nullptr, 0);
            if (length == 0)
            {
                return String();
            }
            Collections::List<wchar_t> buffer;
            buffer.Resize(static_cast<SizeType>(length));
            DWORD written = ::GetEnvironmentVariableW(wideName, buffer.Data(), length);
            if (written == 0)
            {
                return String();
            }
            return Implementation::FromWide(buffer.Data(), static_cast<int>(written));
#else
            const char* value = ::getenv(name);
            return value != nullptr ? String(value) : String();
#endif
        }

        /// <summary>设置 <c>SetEnvironmentVariable</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool SetEnvironmentVariable(const char* name, const char* value)
        {
            if (name == nullptr)
            {
                return false;
            }
#if defined(_WIN32)
            wchar_t wideName[256] = {};
            wchar_t wideValue[1024] = {};
            if (::MultiByteToWideChar(CP_UTF8, 0, name, -1, wideName, 256) <= 0)
            {
                return false;
            }
            if (value != nullptr && ::MultiByteToWideChar(CP_UTF8, 0, value, -1, wideValue, 1024) <= 0)
            {
                return false;
            }
            return ::SetEnvironmentVariableW(wideName, value == nullptr ? nullptr : wideValue) != 0;
#else
            if (value == nullptr)
            {
                return ::unsetenv(name) == 0;
            }
            return ::setenv(name, value, 1) == 0;
#endif
        }

        /// <summary>展开 "%VAR%"（Windows）或 "$VAR" / "${VAR}"（POSIX）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String ExpandEnvironmentVariables(const String& text)
        {
            StringBuilder builder;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                char current = text[index];
#if defined(_WIN32)
                if (current == '%')
                {
                    SizeType end = index + 1;
                    while (end < text.Length() && text[end] != '%')
                    {
                        ++end;
                    }
                    if (end < text.Length())
                    {
                        // 注意：SubString 得到的切片不保证以 '\0' 结尾，
                        // 必须先复制成独立字符串再取 CStr。
                        String name = text.SubString(index + 1, end - index - 1);
                        String value = GetEnvironmentVariable(String::FromStd(name.ToStdString()).CStr());
                        if (!value.IsEmpty())
                        {
                            builder.Append(value);
                        }
                        else
                        {
                            builder.Append(text.Data() + index, end - index + 1);
                        }
                        index = end + 1;
                        continue;
                    }
                }
#else
                if (current == '$' && index + 1 < text.Length())
                {
                    SizeType start = index + 1;
                    SizeType end = start;
                    if (text[start] == '{')
                    {
                        ++start;
                        end = start;
                        while (end < text.Length() && text[end] != '}')
                        {
                            ++end;
                        }
                    }
                    else
                    {
                        while (end < text.Length() &&
                               ((text[end] >= 'A' && text[end] <= 'Z') ||
                                (text[end] >= 'a' && text[end] <= 'z') ||
                                (text[end] >= '0' && text[end] <= '9') ||
                                text[end] == '_'))
                        {
                            ++end;
                        }
                    }
                    String name = text.SubString(start, end - start);
                    String value = GetEnvironmentVariable(String::FromStd(name.ToStdString()).CStr());
                    if (!value.IsEmpty())
                    {
                        builder.Append(value);
                    }
                    index = (end < text.Length() && text[end] == '}') ? end + 1 : end;
                    continue;
                }
#endif
                builder.Append(current);
                ++index;
            }
            return builder.ToStringMove();
        }
    };
}  // namespace ASL::Runtime
