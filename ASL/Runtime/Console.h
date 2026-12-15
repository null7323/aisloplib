#pragma once

// ============================================================================
//  ASL/Runtime/Console.h
//  标准输出 / 错误输出（对应 System.Console）
//
//  设计要点：
//    * 所有写入走同一把互斥量，多线程打日志时不会出现行内交错；
//    * Windows 上用 SetConsoleTextAttribute 改色，POSIX 上发 ANSI 转义序列；
//    * 不提供格式化字符串——需要格式化时先用 StringBuilder 拼好，
//      避免在库内部再造一套 printf 方言。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstdio>
#include <cstring>
#include <mutex>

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
    #include <unistd.h>
#endif

namespace ASL::Runtime
{
    /// <summary>控制台颜色（与 System.ConsoleColor 同名同序）</summary>
    enum class ConsoleColor : UInt8
    {
        /// <summary>枚举值 <c>Black</c>。</summary>
        Black = 0,
        /// <summary>枚举值 <c>DarkBlue</c>。</summary>
        DarkBlue = 1,
        /// <summary>枚举值 <c>DarkGreen</c>。</summary>
        DarkGreen = 2,
        /// <summary>枚举值 <c>DarkCyan</c>。</summary>
        DarkCyan = 3,
        /// <summary>枚举值 <c>DarkRed</c>。</summary>
        DarkRed = 4,
        /// <summary>枚举值 <c>DarkMagenta</c>。</summary>
        DarkMagenta = 5,
        /// <summary>枚举值 <c>DarkYellow</c>。</summary>
        DarkYellow = 6,
        /// <summary>枚举值 <c>Gray</c>。</summary>
        Gray = 7,
        /// <summary>枚举值 <c>DarkGray</c>。</summary>
        DarkGray = 8,
        /// <summary>枚举值 <c>Blue</c>。</summary>
        Blue = 9,
        /// <summary>枚举值 <c>Green</c>。</summary>
        Green = 10,
        /// <summary>枚举值 <c>Cyan</c>。</summary>
        Cyan = 11,
        /// <summary>枚举值 <c>Red</c>。</summary>
        Red = 12,
        /// <summary>枚举值 <c>Magenta</c>。</summary>
        Magenta = 13,
        /// <summary>枚举值 <c>Yellow</c>。</summary>
        Yellow = 14,
        /// <summary>枚举值 <c>White</c>。</summary>
        White = 15
    };

    /// <summary>类型 <c>Console</c>：职责与用法见下列公开成员。</summary>
    class Console final
    {
    private:
        /// <summary>提供 <c>SyncRoot</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static std::mutex& SyncRoot() noexcept
        {
            static std::mutex mutex;
            return mutex;
        }

        /// <summary>执行 <c>WriteRaw</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <param name="toError">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteRaw(const char* text, SizeType length, bool toError)
        {
            if (text == nullptr || length == 0)
            {
                return;
            }
            std::lock_guard<std::mutex> guard(SyncRoot());
            std::FILE* stream = toError ? stderr : stdout;
            std::fwrite(text, 1, length, stream);
            std::fflush(stream);
        }

    public:
        /// <summary>提供 <c>Console</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Console() = delete;

        // --------------------------------------------------------------------
        //  输出
        // --------------------------------------------------------------------
        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Write(const String& value)
        {
            WriteRaw(value.Data(), value.Length(), false);
        }

        /// <summary>执行 <c>Write</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Write(const char* value)
        {
            if (value != nullptr)
            {
                WriteRaw(value, std::strlen(value), false);
            }
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine()
        {
            WriteRaw("\n", 1, false);
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(const String& value)
        {
            WriteRaw(value.Data(), value.Length(), false);
            WriteRaw("\n", 1, false);
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(const char* value)
        {
            Write(value);
            WriteLine();
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(bool value)
        {
            WriteLine(value ? String("True") : String("False"));
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(Int64 value)
        {
            StringBuilder builder;
            builder.Append(value);
            WriteLine(builder.ToString());
        }

        /// <summary>执行 <c>WriteLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteLine(double value)
        {
            char buffer[64];
            int written = std::snprintf(buffer, sizeof(buffer), "%g", value);
            if (written > 0)
            {
                WriteRaw(buffer, static_cast<SizeType>(written), false);
                WriteLine();
            }
        }

        /// <summary>执行 <c>WriteErrorLine</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void WriteErrorLine(const String& value)
        {
            WriteRaw(value.Data(), value.Length(), true);
            WriteRaw("\n", 1, true);
        }

        // --------------------------------------------------------------------
        //  输入
        // --------------------------------------------------------------------
        /// <summary>读取一行（不含换行符）；遇到文件结束返回 false</summary>
        /// <param name="line">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool TryReadLine(String& line)
        {
            std::lock_guard<std::mutex> guard(SyncRoot());
            StringBuilder builder;
            int character = 0;
            bool any = false;
            while ((character = std::fgetc(stdin)) != EOF)
            {
                any = true;
                if (character == '\n')
                {
                    break;
                }
                if (character != '\r')
                {
                    builder.Append(static_cast<char>(character));
                }
            }
            line = builder.ToString();
            return any;
        }

        // --------------------------------------------------------------------
        //  颜色与清屏
        // --------------------------------------------------------------------
        /// <summary>设置 <c>SetForegroundColor</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="color">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetForegroundColor(ConsoleColor color)
        {
#if defined(_WIN32)
            HANDLE handle = ::GetStdHandle(STD_OUTPUT_HANDLE);
            if (handle == INVALID_HANDLE_VALUE || handle == nullptr)
            {
                return;
            }
            // .NET 的枚举值与 Win32 的 FOREGROUND_* 位组合并不一致，
            // 这里按位展开：低 3 位是 BGR，第 3 位是"高亮"。
            UInt8 value = static_cast<UInt8>(color);
            WORD attribute = 0;
            if ((value & 0x1) != 0) { attribute |= FOREGROUND_BLUE; }
            if ((value & 0x2) != 0) { attribute |= FOREGROUND_GREEN; }
            if ((value & 0x4) != 0) { attribute |= FOREGROUND_RED; }
            if ((value & 0x8) != 0) { attribute |= FOREGROUND_INTENSITY; }
            std::lock_guard<std::mutex> guard(SyncRoot());
            ::SetConsoleTextAttribute(handle, attribute);
#else
            // ANSI：30 + 颜色序号，高亮用 1;3x
            char sequence[16];
            int value = static_cast<int>(color);
            int written = (value >= 8)
                ? std::snprintf(sequence, sizeof(sequence), "\x1b[1;%dm", 30 + (value - 8))
                : std::snprintf(sequence, sizeof(sequence), "\x1b[%dm", 30 + value);
            if (written > 0)
            {
                WriteRaw(sequence, static_cast<SizeType>(written), false);
            }
#endif
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ResetColor()
        {
#if defined(_WIN32)
            HANDLE handle = ::GetStdHandle(STD_OUTPUT_HANDLE);
            if (handle == INVALID_HANDLE_VALUE || handle == nullptr)
            {
                return;
            }
            std::lock_guard<std::mutex> guard(SyncRoot());
            ::SetConsoleTextAttribute(handle, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
#else
            WriteRaw("\x1b[0m", 4, false);
#endif
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Clear()
        {
#if defined(_WIN32)
            HANDLE handle = ::GetStdHandle(STD_OUTPUT_HANDLE);
            CONSOLE_SCREEN_BUFFER_INFO info;
            if (handle == INVALID_HANDLE_VALUE || handle == nullptr ||
                ::GetConsoleScreenBufferInfo(handle, &info) == 0)
            {
                return;
            }
            DWORD cellCount = static_cast<DWORD>(info.dwSize.X) * static_cast<DWORD>(info.dwSize.Y);
            COORD home = { 0, 0 };
            DWORD written = 0;
            std::lock_guard<std::mutex> guard(SyncRoot());
            ::FillConsoleOutputCharacterA(handle, ' ', cellCount, home, &written);
            ::SetConsoleCursorPosition(handle, home);
#else
            WriteRaw("\x1b[2J\x1b[H", 7, false);
#endif
        }

        /// <summary>输出是否被重定向到文件 / 管道（重定向时颜色无意义）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool IsOutputRedirected() noexcept
        {
#if defined(_WIN32)
            HANDLE handle = ::GetStdHandle(STD_OUTPUT_HANDLE);
            DWORD mode = 0;
            return ::GetConsoleMode(handle, &mode) == 0;
#else
            return ::isatty(STDOUT_FILENO) == 0;
#endif
        }
    };
}  // namespace ASL::Runtime
