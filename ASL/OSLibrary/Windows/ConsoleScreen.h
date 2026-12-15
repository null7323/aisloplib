#pragma once

// ============================================================================
//  ASL/OSLibrary/Windows/ConsoleScreen.h
//  控制台屏幕缓冲区：颜色 / 光标 / 尺寸 / 标题 / 清屏
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. Runtime/Console 关心的是「标准输入输出流」（ReadLine / Write / 重定向），
//     这一层关心的是「屏幕缓冲区」本身：字符属性、光标位置、窗口尺寸、
//     标题栏、以及 VT 转义序列开关。两者互补，不重叠。
//  2. 颜色用 <c>ScreenColor</c> 而不是复用 <c>Runtime::ConsoleColor</c>：
//     同名类型放在两个命名空间里，用户一旦同时 using 就会歧义——
//     这正是本模块一直避免的事。
//  3. stdout 被重定向（管道、文件）时没有屏幕缓冲区：查询类返回 false / 0，
//     <c>Write</c> 退化成普通 fwrite，保证脚本场景仍然能输出；
//     颜色、光标、清屏这类操作直接返回 false，不抛异常。
//  4. 所有修改都只作用于当前进程的控制台，退出前不做恢复——
//     需要恢复时调用方用 <c>GetTitle</c> / <c>GetColors</c> 自己存一份。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API

    #include "Internal/Api.h"

    #include <cstdio>

namespace ASL::OSLibrary::Windows
{
    // ========================================================================
    //  颜色
    // ========================================================================

    /// <summary>控制台字符颜色（数值与 <c>FOREGROUND_*</c> 的低四位一致）。</summary>
    enum class ScreenColor : UInt16
    {
        /// <summary>黑。</summary>
        Black = 0,
        /// <summary>深蓝。</summary>
        DarkBlue = 1,
        /// <summary>深绿。</summary>
        DarkGreen = 2,
        /// <summary>深青。</summary>
        DarkCyan = 3,
        /// <summary>深红。</summary>
        DarkRed = 4,
        /// <summary>深紫。</summary>
        DarkMagenta = 5,
        /// <summary>深黄（土黄）。</summary>
        DarkYellow = 6,
        /// <summary>浅灰。</summary>
        Gray = 7,
        /// <summary>深灰。</summary>
        DarkGray = 8,
        /// <summary>蓝。</summary>
        Blue = 9,
        /// <summary>绿。</summary>
        Green = 10,
        /// <summary>青。</summary>
        Cyan = 11,
        /// <summary>红。</summary>
        Red = 12,
        /// <summary>紫。</summary>
        Magenta = 13,
        /// <summary>黄。</summary>
        Yellow = 14,
        /// <summary>白。</summary>
        White = 15,
    };

    /// <summary>把颜色枚举转成稳定文本。</summary>
    /// <param name="color">颜色。</param>
    /// <returns>例如 <c>"Yellow"</c>。</returns>
    [[nodiscard]] inline const char* ToString(ScreenColor color) noexcept
    {
        switch (color)
        {
            case ScreenColor::Black:        return "Black";
            case ScreenColor::DarkBlue:     return "DarkBlue";
            case ScreenColor::DarkGreen:    return "DarkGreen";
            case ScreenColor::DarkCyan:     return "DarkCyan";
            case ScreenColor::DarkRed:      return "DarkRed";
            case ScreenColor::DarkMagenta:  return "DarkMagenta";
            case ScreenColor::DarkYellow:   return "DarkYellow";
            case ScreenColor::Gray:         return "Gray";
            case ScreenColor::DarkGray:     return "DarkGray";
            case ScreenColor::Blue:         return "Blue";
            case ScreenColor::Green:        return "Green";
            case ScreenColor::Cyan:         return "Cyan";
            case ScreenColor::Red:          return "Red";
            case ScreenColor::Magenta:      return "Magenta";
            case ScreenColor::Yellow:       return "Yellow";
            default:                        return "White";
        }
    }

    // ========================================================================
    //  ConsoleScreen
    // ========================================================================

    /// <summary>控制台屏幕缓冲区门面。</summary>
    /// <remarks>
    /// 典型用法：
    /// <code>
    /// if (ConsoleScreen::IsAvailable())
    /// {
    ///     ConsoleScreen::Clear();
    ///     ConsoleScreen::SetColors(ScreenColor::Yellow, ScreenColor::DarkBlue);
    ///     ConsoleScreen::WriteLine("带颜色的输出");
    ///     ConsoleScreen::ResetColors();
    /// }
    /// </code>
    /// </remarks>
    class ConsoleScreen final
    {
    private:
        /// <summary>标准输出句柄（可能不是控制台）。</summary>
        /// <returns>句柄；失败时为 nullptr。</returns>
        [[nodiscard]] static HANDLE Output() noexcept
        {
            return ::GetStdHandle(STD_OUTPUT_HANDLE);
        }

        /// <summary>读取当前屏幕缓冲区信息。</summary>
        /// <param name="info">输出结构。</param>
        /// <returns>stdout 是控制台时为 true。</returns>
        [[nodiscard]] static bool Query(CONSOLE_SCREEN_BUFFER_INFO& info) noexcept
        {
            const HANDLE handle = Output();
            if (handle == nullptr || handle == INVALID_HANDLE_VALUE)
            {
                return false;
            }
            return ::GetConsoleScreenBufferInfo(handle, &info) != 0;
        }

    public:
        /// <summary>当前进程是否挂着真实控制台（stdout 未被重定向）。</summary>
        /// <returns>是控制台时为 true。</returns>
        [[nodiscard]] static bool IsAvailable() noexcept
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            return Query(info);
        }

        /// <summary>缓冲区宽度（列）。</summary>
        /// <returns>列数；非控制台时为 0。</returns>
        [[nodiscard]] static Int32 Width() noexcept
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            return Query(info) ? static_cast<Int32>(info.dwSize.X) : 0;
        }

        /// <summary>缓冲区高度（行）。</summary>
        /// <returns>行数；非控制台时为 0。</returns>
        [[nodiscard]] static Int32 Height() noexcept
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            return Query(info) ? static_cast<Int32>(info.dwSize.Y) : 0;
        }

        /// <summary>可见窗口宽度（列）。</summary>
        /// <returns>列数；非控制台时为 0。</returns>
        [[nodiscard]] static Int32 WindowWidth() noexcept
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!Query(info))
            {
                return 0;
            }
            return static_cast<Int32>(info.srWindow.Right - info.srWindow.Left + 1);
        }

        /// <summary>可见窗口高度（行）。</summary>
        /// <returns>行数；非控制台时为 0。</returns>
        [[nodiscard]] static Int32 WindowHeight() noexcept
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!Query(info))
            {
                return 0;
            }
            return static_cast<Int32>(info.srWindow.Bottom - info.srWindow.Top + 1);
        }

        /// <summary>写入文本（不换行）。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>stdout 被重定向时退化为 <c>fwrite</c>，仍然返回 true。</remarks>
        static bool Write(const String& text)
        {
            if (text.IsEmpty())
            {
                return true;
            }

            const HANDLE handle = Output();
            if (handle != nullptr && handle != INVALID_HANDLE_VALUE)
            {
                DWORD mode = 0;
                if (::GetConsoleMode(handle, &mode) != 0)
                {
                    const std::wstring native = Internal::Widen(text);
                    DWORD written = 0;
                    // 文本按 UTF-16 交给控制台；长度用 DWORD 截断是安全的，
                    // 单次写入超过 4GB 不现实。
                    return ::WriteConsoleW(handle, native.c_str(),
                                           static_cast<DWORD>(native.size()),
                                           &written, nullptr) != 0;
                }
            }

            return std::fwrite(text.CStr(), 1, text.Length(), stdout) == text.Length();
        }

        /// <summary>写入文本并换行。</summary>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>成功时为 true。</returns>
        static bool WriteLine(const String& text)
        {
            return Write(text + "\n");
        }

        /// <summary>在指定位置写入文本。</summary>
        /// <param name="column">列（从 0 开始）。</param>
        /// <param name="row">行（从 0 开始）。</param>
        /// <param name="text">UTF-8 文本。</param>
        /// <returns>成功时为 true。</returns>
        static bool WriteAt(Int32 column, Int32 row, const String& text)
        {
            if (!SetCursorPosition(column, row))
            {
                return false;
            }
            return Write(text);
        }

        /// <summary>清屏并把光标移到左上角，使用当前颜色填充。</summary>
        /// <returns>成功时为 true。</returns>
        static bool Clear() noexcept
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            const HANDLE handle = Output();
            if (handle == nullptr || handle == INVALID_HANDLE_VALUE || !Query(info))
            {
                return false;
            }

            const DWORD cells = static_cast<DWORD>(info.dwSize.X) * static_cast<DWORD>(info.dwSize.Y);
            const COORD home{ 0, 0 };
            DWORD written = 0;
            if (::FillConsoleOutputCharacterW(handle, L' ', cells, home, &written) == 0)
            {
                return false;
            }
            if (::FillConsoleOutputAttribute(handle, info.wAttributes, cells, home, &written) == 0)
            {
                return false;
            }
            return ::SetConsoleCursorPosition(handle, home) != 0;
        }

        /// <summary>同时设置前景色与背景色。</summary>
        /// <param name="foreground">前景色。</param>
        /// <param name="background">背景色。</param>
        /// <returns>成功时为 true。</returns>
        static bool SetColors(ScreenColor foreground, ScreenColor background)
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!Query(info))
            {
                return false;
            }
            const WORD attribute = static_cast<WORD>(
                (static_cast<WORD>(foreground) & 0x0Fu) |
                ((static_cast<WORD>(background) & 0x0Fu) << 4));
            return ::SetConsoleTextAttribute(Output(), attribute) != 0;
        }

        /// <summary>只设置前景色。</summary>
        /// <param name="foreground">前景色。</param>
        /// <returns>成功时为 true。</returns>
        static bool SetForeground(ScreenColor foreground)
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!Query(info))
            {
                return false;
            }
            const WORD background = static_cast<WORD>(info.wAttributes & 0x00F0u);
            const WORD attribute = static_cast<WORD>(background | (static_cast<WORD>(foreground) & 0x0Fu));
            return ::SetConsoleTextAttribute(Output(), attribute) != 0;
        }

        /// <summary>恢复创建时（准确说是当前缓冲区默认）的属性。</summary>
        /// <returns>成功时为 true。</returns>
        static bool ResetColors()
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!Query(info))
            {
                return false;
            }
            return ::SetConsoleTextAttribute(Output(), info.wAttributes) != 0;
        }

        /// <summary>读取当前字符属性。</summary>
        /// <param name="foreground">输出前景色。</param>
        /// <param name="background">输出背景色。</param>
        /// <returns>成功时为 true。</returns>
        static bool GetColors(ScreenColor& foreground, ScreenColor& background) noexcept
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!Query(info))
            {
                return false;
            }
            foreground = static_cast<ScreenColor>(info.wAttributes & 0x000Fu);
            background = static_cast<ScreenColor>((info.wAttributes & 0x00F0u) >> 4);
            return true;
        }

        /// <summary>移动光标。</summary>
        /// <param name="column">列（从 0 开始）。</param>
        /// <param name="row">行（从 0 开始）。</param>
        /// <returns>成功时为 true。</returns>
        static bool SetCursorPosition(Int32 column, Int32 row) noexcept
        {
            if (column < 0 || row < 0)
            {
                return false;
            }
            const COORD position{ static_cast<SHORT>(column), static_cast<SHORT>(row) };
            return ::SetConsoleCursorPosition(Output(), position) != 0;
        }

        /// <summary>读取光标位置。</summary>
        /// <param name="column">输出列。</param>
        /// <param name="row">输出行。</param>
        /// <returns>成功时为 true。</returns>
        static bool GetCursorPosition(Int32& column, Int32& row) noexcept
        {
            CONSOLE_SCREEN_BUFFER_INFO info{};
            if (!Query(info))
            {
                return false;
            }
            column = static_cast<Int32>(info.dwCursorPosition.X);
            row = static_cast<Int32>(info.dwCursorPosition.Y);
            return true;
        }

        /// <summary>显示或隐藏光标。</summary>
        /// <param name="visible">是否可见。</param>
        /// <returns>成功时为 true。</returns>
        static bool SetCursorVisible(bool visible) noexcept
        {
            CONSOLE_CURSOR_INFO info{};
            const HANDLE handle = Output();
            if (handle == nullptr || handle == INVALID_HANDLE_VALUE ||
                ::GetConsoleCursorInfo(handle, &info) == 0)
            {
                return false;
            }
            info.bVisible = visible ? 1 : 0;
            return ::SetConsoleCursorInfo(handle, &info) != 0;
        }

        /// <summary>调整缓冲区大小。</summary>
        /// <param name="width">列数。</param>
        /// <param name="height">行数。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 缓冲区不能小于当前可见窗口，否则 Win32 会拒绝——这种情况返回 false，
        /// 不做"顺手帮你缩小窗口"这种隐式动作。
        /// </remarks>
        static bool SetSize(Int32 width, Int32 height) noexcept
        {
            if (width <= 0 || height <= 0)
            {
                return false;
            }
            const COORD size{ static_cast<SHORT>(width), static_cast<SHORT>(height) };
            return ::SetConsoleScreenBufferSize(Output(), size) != 0;
        }

        /// <summary>设置标题栏文本。</summary>
        /// <param name="title">标题。</param>
        /// <returns>成功时为 true。</returns>
        static bool SetTitle(const String& title)
        {
            return ::SetConsoleTitleW(Internal::Widen(title).c_str()) != 0;
        }

        /// <summary>读取标题栏文本。</summary>
        /// <returns>标题；失败时返回空串。</returns>
        static String GetTitle()
        {
            DWORD length = ::GetConsoleTitleW(nullptr, 0);
            if (length == 0)
            {
                return String();
            }
            std::wstring buffer(static_cast<SizeType>(length) + 1, L'\0');
            if (::GetConsoleTitleW(buffer.data(), length + 1) == 0)
            {
                return String();
            }
            return Internal::Narrow(buffer.c_str());
        }

        /// <summary>开启 VT（ANSI 转义序列）处理。</summary>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// 打开后可以直接输出 <c>"\x1b[31m"</c> 这类序列，和在 Linux 上一样。
        /// </remarks>
        static bool EnableVirtualTerminal() noexcept
        {
            const HANDLE handle = Output();
            if (handle == nullptr || handle == INVALID_HANDLE_VALUE)
            {
                return false;
            }
            DWORD mode = 0;
            if (::GetConsoleMode(handle, &mode) == 0)
            {
                return false;
            }
            if ((mode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0)
            {
                return true;
            }
            return ::SetConsoleMode(handle, mode | ENABLE_VIRTUAL_TERMINAL_PROCESSING) != 0;
        }

        /// <summary>把缓冲区内容立刻刷给终端。</summary>
        /// <returns>成功时为 true。</returns>
        static bool Flush() noexcept
        {
            std::fflush(stdout);
            const HANDLE handle = Output();
            return handle != nullptr && handle != INVALID_HANDLE_VALUE;
        }
    };
}  // namespace ASL::OSLibrary::Windows

#endif  // ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
