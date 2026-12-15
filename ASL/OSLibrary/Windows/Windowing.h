// ============================================================================
//  ASL/OSLibrary/Windows/Windowing.h
//
//  顶层窗口查询和管理：前台窗口、标题/类名、矩形、枚举、显示/关闭。
//  与 InputDevices.h 配合构成基础的桌面自动化能力。
//
//  公开接口不暴露 HWND：句柄用 void* 包装；字符串统一 UTF-8 String。
//  非 Windows / 关闭平台绑定时保留安全空实现。
// ============================================================================
#pragma once

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../Text/Encoding.h"

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
    #include "Internal/Api.h"
#endif

namespace ASL::OSLibrary::Windows
{
    /// <summary>窗口矩形（屏幕坐标）。</summary>
    struct WindowRect final
    {
        /// <summary>左上角 X。</summary>
        Int32 X = 0;
        /// <summary>左上角 Y。</summary>
        Int32 Y = 0;
        /// <summary>宽度。</summary>
        Int32 Width = 0;
        /// <summary>高度。</summary>
        Int32 Height = 0;
    };

    /// <summary>窗口句柄包装（不暴露 Win32 类型）。</summary>
    class WindowHandle final
    {
    public:
        /// <summary>默认构造空句柄。</summary>
        WindowHandle() noexcept = default;

        /// <summary>从原生指针构造。</summary>
        /// <param name="value">原生句柄。</param>
        explicit WindowHandle(void* value) noexcept : value(value) {}

        /// <summary>句柄是否有效。</summary>
        [[nodiscard]] bool IsValid() const noexcept { return value != nullptr; }

        /// <summary>原生句柄（仅在确认平台时使用）。</summary>
        [[nodiscard]] void* Native() const noexcept { return value; }

        /// <summary>相等比较。</summary>
        /// <param name="other">另一个句柄。</param>
        /// <returns>相同返回 true。</returns>
        [[nodiscard]] bool operator==(const WindowHandle& other) const noexcept
        {
            return value == other.value;
        }

        /// <summary>不等比较。</summary>
        /// <param name="other">另一个句柄。</param>
        /// <returns>不同返回 true。</returns>
        [[nodiscard]] bool operator!=(const WindowHandle& other) const noexcept
        {
            return !(*this == other);
        }

    private:
        void* value = nullptr;
    };

    /// <summary>顶层窗口快照。</summary>
    struct WindowInfo final
    {
        /// <summary>窗口句柄。</summary>
        WindowHandle Handle;
        /// <summary>窗口标题。</summary>
        String Title;
        /// <summary>窗口类名。</summary>
        String ClassName;
        /// <summary>窗口矩形。</summary>
        WindowRect Rect;
        /// <summary>是否可见。</summary>
        bool IsVisible = false;
    };

    /// <summary>顶层窗口查询与管理。</summary>
    class Windowing final
    {
    public:
        /// <summary>当前前台窗口。</summary>
        /// <returns>句柄；没有前台窗口时无效。</returns>
        [[nodiscard]] static WindowHandle Foreground() noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            return WindowHandle(::GetForegroundWindow());
#else
            return WindowHandle();
#endif
        }

        /// <summary>把窗口置于前台。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SetForeground(WindowHandle handle) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return false; }
            ::SetForegroundWindow(static_cast<HWND>(handle.Native()));
            return ::GetForegroundWindow() == static_cast<HWND>(handle.Native());
#else
            (void)handle;
            return false;
#endif
        }

        /// <summary>按标题查找顶层窗口。</summary>
        /// <param name="title">标题文本。</param>
        /// <param name="exact">是否要求完全一致；否则按子串匹配。</param>
        /// <returns>找到的句柄。</returns>
        [[nodiscard]] static WindowHandle FindByTitle(StringView title,
                                                      bool exact = true) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (title.IsEmpty()) { return WindowHandle(); }
            FindState state;
            state.Text = title;
            state.Exact = exact;
            auto callback = [](HWND hwnd, LPARAM parameter) -> BOOL
            {
                auto* find = reinterpret_cast<FindState*>(parameter);
                const String text = GetTitle(WindowHandle(hwnd));
                const bool match = find->Exact
                    ? text == String(find->Text)
                    : text.Contains(find->Text);
                if (!match) { return 1; }
                find->Result = hwnd;
                return 0;   // 停止枚举
            };
            (void)::EnumWindows(callback, reinterpret_cast<LPARAM>(&state));
            return WindowHandle(state.Result);
#else
            (void)title;
            (void)exact;
            return WindowHandle();
#endif
        }

        /// <summary>按窗口类名查找顶层窗口。</summary>
        /// <param name="className">类名（区分大小写）。</param>
        /// <returns>找到的句柄。</returns>
        [[nodiscard]] static WindowHandle FindByClass(StringView className) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (className.IsEmpty()) { return WindowHandle(); }
            FindState state;
            state.Text = className;
            state.Exact = true;
            auto callback = [](HWND hwnd, LPARAM parameter) -> BOOL
            {
                auto* find = reinterpret_cast<FindState*>(parameter);
                if (GetClassName(WindowHandle(hwnd)) != String(find->Text)) { return 1; }
                find->Result = hwnd;
                return 0;
            };
            (void)::EnumWindows(callback, reinterpret_cast<LPARAM>(&state));
            return WindowHandle(state.Result);
#else
            (void)className;
            return WindowHandle();
#endif
        }

        /// <summary>枚举全部顶层窗口。</summary>
        /// <returns>窗口快照列表（包含不可见窗口）。</returns>
        [[nodiscard]] static Collections::List<WindowInfo> EnumerateTopLevel()
        {
            Collections::List<WindowInfo> result;
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            auto callback = [](HWND hwnd, LPARAM parameter) -> BOOL
            {
                auto* list = reinterpret_cast<Collections::List<WindowInfo>*>(parameter);
                WindowInfo info;
                info.Handle = WindowHandle(hwnd);
                info.Title = ReadText([hwnd] { return ::GetWindowTextLengthW(hwnd); },
                                      [hwnd](char16_t* buffer, Int32 length)
                                      { return ::GetWindowTextW(hwnd,
                                          reinterpret_cast<wchar_t*>(buffer), length); });
                info.ClassName = ReadClassName(hwnd);
                RECT rect{};
                if (::GetWindowRect(hwnd, &rect) != 0)
                {
                    info.Rect = WindowRect(static_cast<Int32>(rect.left),
                                           static_cast<Int32>(rect.top),
                                           static_cast<Int32>(rect.right - rect.left),
                                           static_cast<Int32>(rect.bottom - rect.top));
                }
                info.IsVisible = ::IsWindowVisible(hwnd) != 0;
                list->PushBack(info);
                return 1;
            };
            (void)::EnumWindows(callback, reinterpret_cast<LPARAM>(&result));
#endif
            return result;
        }

        /// <summary>读取窗口标题。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>UTF-8 标题；失败返回空串。</returns>
        [[nodiscard]] static String GetTitle(WindowHandle handle) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return String(); }
            HWND hwnd = static_cast<HWND>(handle.Native());
            return ReadText([hwnd] { return ::GetWindowTextLengthW(hwnd); },
                            [hwnd](char16_t* buffer, Int32 length)
                            { return ::GetWindowTextW(hwnd,
                                reinterpret_cast<wchar_t*>(buffer), length); });
#else
            (void)handle;
            return String();
#endif
        }

        /// <summary>读取窗口类名。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>UTF-8 类名；失败返回空串。</returns>
        [[nodiscard]] static String GetClassName(WindowHandle handle) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return String(); }
            return ReadClassName(static_cast<HWND>(handle.Native()));
#else
            (void)handle;
            return String();
#endif
        }

        /// <summary>读取窗口矩形。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>矩形；失败返回全 0。</returns>
        [[nodiscard]] static WindowRect GetRect(WindowHandle handle) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return WindowRect(); }
            RECT rect{};
            if (::GetWindowRect(static_cast<HWND>(handle.Native()), &rect) == 0)
            {
                return WindowRect();
            }
            return WindowRect(static_cast<Int32>(rect.left), static_cast<Int32>(rect.top),
                              static_cast<Int32>(rect.right - rect.left),
                              static_cast<Int32>(rect.bottom - rect.top));
#else
            (void)handle;
            return WindowRect();
#endif
        }

        /// <summary>窗口是否可见。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>可见返回 true。</returns>
        [[nodiscard]] static bool IsVisible(WindowHandle handle) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            return handle.IsValid() &&
                   ::IsWindowVisible(static_cast<HWND>(handle.Native())) != 0;
#else
            (void)handle;
            return false;
#endif
        }

        /// <summary>移动并调整窗口矩形（不改变 Z 序与激活状态）。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <param name="rect">目标矩形（屏幕坐标）。</param>
        /// <param name="repaint">是否立即重绘。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SetBounds(WindowHandle handle, const WindowRect& rect,
                                           bool repaint = true) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return false; }
            const UINT flags = SWP_NOZORDER | SWP_NOACTIVATE |
                               (repaint ? 0u : SWP_NOREDRAW);
            return ::SetWindowPos(static_cast<HWND>(handle.Native()), nullptr,
                                  rect.X, rect.Y, rect.Width, rect.Height,
                                  flags) != 0;
#else
            (void)handle;
            (void)rect;
            (void)repaint;
            return false;
#endif
        }

        /// <summary>相对移动窗口（保持大小）。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <param name="deltaX">X 增量。</param>
        /// <param name="deltaY">Y 增量。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Move(WindowHandle handle, Int32 deltaX,
                                       Int32 deltaY) noexcept
        {
            const WindowRect current = GetRect(handle);
            return SetBounds(handle, WindowRect(current.X + deltaX, current.Y + deltaY,
                                                current.Width, current.Height));
        }

        /// <summary>调整窗口大小（保持位置）。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <param name="width">新宽度（不得为负）。</param>
        /// <param name="height">新高度（不得为负）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Resize(WindowHandle handle, Int32 width,
                                         Int32 height) noexcept
        {
            if (width < 0 || height < 0) { return false; }
            const WindowRect current = GetRect(handle);
            return SetBounds(handle, WindowRect(current.X, current.Y, width, height));
        }

        /// <summary>显示或隐藏窗口。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <param name="visible">是否显示。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Show(WindowHandle handle, bool visible) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return false; }
            ::ShowWindow(static_cast<HWND>(handle.Native()), visible ? SW_SHOW : SW_HIDE);
            return true;
#else
            (void)handle;
            (void)visible;
            return false;
#endif
        }

        /// <summary>最小化窗口。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Minimize(WindowHandle handle) noexcept
        {
            return ShowState(handle, SW_MINIMIZE);
        }

        /// <summary>最大化窗口。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Maximize(WindowHandle handle) noexcept
        {
            return ShowState(handle, SW_MAXIMIZE);
        }

        /// <summary>还原窗口（从最小化/最大化恢复）。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Restore(WindowHandle handle) noexcept
        {
            return ShowState(handle, SW_RESTORE);
        }

        /// <summary>窗口是否最小化。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>最小化返回 true。</returns>
        [[nodiscard]] static bool IsMinimized(WindowHandle handle) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            return handle.IsValid() &&
                   ::IsIconic(static_cast<HWND>(handle.Native())) != 0;
#else
            (void)handle;
            return false;
#endif
        }

        /// <summary>窗口是否最大化。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>最大化返回 true。</returns>
        [[nodiscard]] static bool IsMaximized(WindowHandle handle) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            return handle.IsValid() &&
                   ::IsZoomed(static_cast<HWND>(handle.Native())) != 0;
#else
            (void)handle;
            return false;
#endif
        }

        /// <summary>设置/取消置顶。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <param name="topmost">是否置顶。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SetTopmost(WindowHandle handle, bool topmost) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return false; }
            return ::SetWindowPos(static_cast<HWND>(handle.Native()),
                                  topmost ? HWND_TOPMOST : HWND_NOTOPMOST,
                                  0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE) != 0;
#else
            (void)handle;
            (void)topmost;
            return false;
#endif
        }

        /// <summary>设置窗口标题。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <param name="title">UTF-8 标题。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SetTitle(WindowHandle handle, StringView title) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return false; }
            const String text(title);
            Collections::List<char16_t> units;
            if (Text::Utf8Codec::ConvertUtf8ToUtf16(
                    Collections::Span<const char>(text.Data(), text.Length()),
                    units) != Text::ConversionResult::Success)
            {
                return false;
            }
            units.PushBack(u'\0');
            return ::SetWindowTextW(static_cast<HWND>(handle.Native()),
                                    reinterpret_cast<LPCWSTR>(units.Data())) != 0;
#else
            (void)handle;
            (void)title;
            return false;
#endif
        }

        /// <summary>请求窗口关闭（投递 WM_CLOSE，不强制终止）。</summary>
        /// <param name="handle">窗口句柄。</param>
        /// <returns>投递成功返回 true。</returns>
        [[nodiscard]] static bool Close(WindowHandle handle) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return false; }
            return ::PostMessageW(static_cast<HWND>(handle.Native()), WM_CLOSE, 0, 0) != 0;
#else
            (void)handle;
            return false;
#endif
        }

    private:
        struct FindState
        {
            StringView Text;
            bool Exact = true;
            HWND Result = nullptr;
        };

        /// <summary>按 ShowWindow 命令切换窗口显示状态。</summary>
        [[nodiscard]] static bool ShowState(WindowHandle handle, Int32 command) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!handle.IsValid()) { return false; }
            return ::ShowWindow(static_cast<HWND>(handle.Native()), command) != 0;
#else
            (void)handle;
            (void)command;
            return false;
#endif
        }

        /// <summary>类名不能用 GetClassNameW(hwnd,nullptr,0) 查长度，须给固定缓冲。</summary>
        /// <param name="hwnd">窗口句柄。</param>
        /// <returns>UTF-8 类名。</returns>
        [[nodiscard]] static String ReadClassName(HWND hwnd) noexcept
        {
            char16_t buffer[256] = {};
            const int written = static_cast<int>(::GetClassNameW(
                hwnd, reinterpret_cast<wchar_t*>(buffer), 256));
            if (written <= 0) { return String(); }
            Collections::List<char> utf8;
            if (Text::Utf8Codec::ConvertUtf16ToUtf8(
                    Collections::Span<const char16_t>(buffer,
                                                      static_cast<SizeType>(written)),
                    utf8) != Text::ConversionResult::Success)
            {
                return String();
            }
            return String(utf8.Data(), utf8.Count());
        }

        template <typename SizeFn, typename ReadFn>
        [[nodiscard]] static String ReadText(SizeFn sizeFn, ReadFn readFn) noexcept
        {
            const int length = static_cast<int>(sizeFn());
            if (length <= 0) { return String(); }
            Collections::List<char16_t> units;
            units.Resize(static_cast<SizeType>(length) + 1);
            const int written = static_cast<int>(readFn(units.Data(), length + 1));
            if (written <= 0) { return String(); }
            units.Resize(static_cast<SizeType>(written));
            Collections::List<char> utf8;
            if (Text::Utf8Codec::ConvertUtf16ToUtf8(
                    Collections::Span<const char16_t>(units.Data(), units.Count()),
                    utf8) != Text::ConversionResult::Success)
            {
                return String();
            }
            return String(utf8.Data(), utf8.Count());
        }
    };
}  // namespace ASL::OSLibrary::Windows
