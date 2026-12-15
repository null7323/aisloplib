// ============================================================================
//  ASL/OSLibrary/Windows/InputDevices.h
//
//  系统级键盘/鼠标能力（Win32 SendInput + 异步键状态）。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 公开接口不出现 Win32 类型：虚拟键用 UInt16 枚举（与 VK_* 数值一致），
//     鼠标按钮用独立枚举，坐标用本文件定义的 ScreenPoint。
//  2. 所有真实输入调用都在 ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API 下；
//     其它平台保留同名 API 的安全空实现，便于跨平台代码编译。
//  3. 文本输入走 KEYEVENTF_UNICODE，自动把 UTF-8 String 转成 UTF-16 码元，
//     避免受当前键盘布局影响；按键 tap 走扫描码，避免 CapsLock 影响字母。
//  4. KeyStateTracker 提供“本帧刚按下”的边沿检测；上层轮询 Update() 即可。
// ============================================================================
#pragma once

#include "../../Core/Types.h"
#include "../../Core/Features.h"
#include "../../String.h"
#include "../../Collections/List.h"
#include "../../Text/Encoding.h"
#include <vector>

#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
    #include "Internal/Api.h"
#endif

namespace ASL::OSLibrary::Windows
{
    /// <summary>虚拟键（数值与 Win32 VK_* 一致，便于互操作）。</summary>
    enum class VirtualKey : UInt16
    {
        /// <summary>退格。</summary>
        Backspace = 0x08,
        /// <summary>Tab。</summary>
        Tab = 0x09,
        /// <summary>回车。</summary>
        Enter = 0x0D,
        /// <summary>Shift。</summary>
        Shift = 0x10,
        /// <summary>Ctrl。</summary>
        Control = 0x11,
        /// <summary>Alt。</summary>
        Alt = 0x12,
        /// <summary>Pause。</summary>
        Pause = 0x13,
        /// <summary>Caps Lock。</summary>
        CapsLock = 0x14,
        /// <summary>Escape。</summary>
        Escape = 0x1B,
        /// <summary>空格。</summary>
        Space = 0x20,
        /// <summary>Page Up。</summary>
        PageUp = 0x21,
        /// <summary>Page Down。</summary>
        PageDown = 0x22,
        /// <summary>End。</summary>
        End = 0x23,
        /// <summary>Home。</summary>
        Home = 0x24,
        /// <summary>左箭头。</summary>
        Left = 0x25,
        /// <summary>上箭头。</summary>
        Up = 0x26,
        /// <summary>右箭头。</summary>
        Right = 0x27,
        /// <summary>下箭头。</summary>
        Down = 0x28,
        /// <summary>Insert。</summary>
        Insert = 0x2D,
        /// <summary>Delete。</summary>
        Delete = 0x2E,
        /// <summary>数字 0。</summary>
        Digit0 = 0x30,
        /// <summary>数字 1。</summary>
        Digit1 = 0x31,
        /// <summary>数字 2。</summary>
        Digit2 = 0x32,
        /// <summary>数字 3。</summary>
        Digit3 = 0x33,
        /// <summary>数字 4。</summary>
        Digit4 = 0x34,
        /// <summary>数字 5。</summary>
        Digit5 = 0x35,
        /// <summary>数字 6。</summary>
        Digit6 = 0x36,
        /// <summary>数字 7。</summary>
        Digit7 = 0x37,
        /// <summary>数字 8。</summary>
        Digit8 = 0x38,
        /// <summary>数字 9。</summary>
        Digit9 = 0x39,
        /// <summary>字母 A。</summary>
        KeyA = 0x41,
        /// <summary>字母 B。</summary>
        KeyB = 0x42,
        /// <summary>字母 C。</summary>
        KeyC = 0x43,
        /// <summary>字母 V。</summary>
        KeyV = 0x56,
        /// <summary>字母 X。</summary>
        KeyX = 0x58,
        /// <summary>字母 Y。</summary>
        KeyY = 0x59,
        /// <summary>字母 Z。</summary>
        KeyZ = 0x5A,
        /// <summary>左 Win 键。</summary>
        LeftWindows = 0x5B,
        /// <summary>右 Win 键。</summary>
        RightWindows = 0x5C,
        /// <summary>数字键盘 0。</summary>
        NumPad0 = 0x60,
        /// <summary>数字键盘 9。</summary>
        NumPad9 = 0x69,
        /// <summary>乘号（小键盘）。</summary>
        Multiply = 0x6A,
        /// <summary>加号（小键盘）。</summary>
        Add = 0x6B,
        /// <summary>减号（小键盘）。</summary>
        Subtract = 0x6D,
        /// <summary>小数点（小键盘）。</summary>
        Decimal = 0x6E,
        /// <summary>除号（小键盘）。</summary>
        Divide = 0x6F,
        /// <summary>F1。</summary>
        F1 = 0x70,
        /// <summary>F12。</summary>
        F12 = 0x7B,
        /// <summary>Num Lock。</summary>
        NumLock = 0x90,
        /// <summary>Scroll Lock。</summary>
        ScrollLock = 0x91,
        /// <summary>左 Shift。</summary>
        LeftShift = 0xA0,
        /// <summary>右 Shift。</summary>
        RightShift = 0xA1,
        /// <summary>左 Ctrl。</summary>
        LeftControl = 0xA2,
        /// <summary>右 Ctrl。</summary>
        RightControl = 0xA3,
        /// <summary>左 Alt。</summary>
        LeftAlt = 0xA4,
        /// <summary>右 Alt。</summary>
        RightAlt = 0xA5
    };

    /// <summary>鼠标按钮。</summary>
    enum class MouseButton : UInt8
    {
        /// <summary>左键。</summary>
        Left,
        /// <summary>右键。</summary>
        Right,
        /// <summary>中键。</summary>
        Middle,
        /// <summary>扩展按钮 1。</summary>
        X1,
        /// <summary>扩展按钮 2。</summary>
        X2
    };

    /// <summary>屏幕坐标（像素，原点在虚拟屏幕左上角）。</summary>
    struct ScreenPoint final
    {
        /// <summary>X 坐标。</summary>
        Int32 X = 0;
        /// <summary>Y 坐标。</summary>
        Int32 Y = 0;

        /// <summary>相等比较。</summary>
        /// <param name="other">另一个点。</param>
        /// <returns>坐标完全相同返回 true。</returns>
        [[nodiscard]] bool operator==(const ScreenPoint& other) const noexcept
        {
            return X == other.X && Y == other.Y;
        }

        /// <summary>不等比较。</summary>
        /// <param name="other">另一个点。</param>
        /// <returns>任一坐标不同返回 true。</returns>
        [[nodiscard]] bool operator!=(const ScreenPoint& other) const noexcept
        {
            return !(*this == other);
        }
    };

    /// <summary>虚拟键的可读名称（调试/日志用）。</summary>
    /// <param name="key">虚拟键。</param>
    /// <returns>名称；未收录返回 "Key"。</returns>
    [[nodiscard]] inline StringView KeyName(VirtualKey key) noexcept
    {
        switch (key)
        {
        case VirtualKey::Enter: return StringView("Enter");
        case VirtualKey::Escape: return StringView("Escape");
        case VirtualKey::Space: return StringView("Space");
        case VirtualKey::Tab: return StringView("Tab");
        case VirtualKey::Backspace: return StringView("Backspace");
        case VirtualKey::Delete: return StringView("Delete");
        case VirtualKey::Insert: return StringView("Insert");
        case VirtualKey::Home: return StringView("Home");
        case VirtualKey::End: return StringView("End");
        case VirtualKey::PageUp: return StringView("PageUp");
        case VirtualKey::PageDown: return StringView("PageDown");
        case VirtualKey::Left: return StringView("Left");
        case VirtualKey::Up: return StringView("Up");
        case VirtualKey::Right: return StringView("Right");
        case VirtualKey::Down: return StringView("Down");
        case VirtualKey::Shift: return StringView("Shift");
        case VirtualKey::Control: return StringView("Control");
        case VirtualKey::Alt: return StringView("Alt");
        case VirtualKey::CapsLock: return StringView("CapsLock");
        case VirtualKey::NumLock: return StringView("NumLock");
        case VirtualKey::ScrollLock: return StringView("ScrollLock");
        default: break;
        }
        const UInt16 code = static_cast<UInt16>(key);
        if (code >= static_cast<UInt16>(VirtualKey::KeyA) &&
            code <= static_cast<UInt16>(VirtualKey::KeyZ))
        {
            static char buffer[16];
            buffer[0] = static_cast<char>('A' + (code - static_cast<UInt16>(VirtualKey::KeyA)));
            buffer[1] = '\0';
            return StringView(buffer);
        }
        return StringView("Key");
    }

    /// <summary>键盘状态查询（不产生输入事件）。</summary>
    class KeyboardState final
    {
    public:
        /// <summary>键当前是否按下。</summary>
        /// <param name="key">虚拟键。</param>
        /// <returns>按下返回 true；非 Windows 平台恒为 false。</returns>
        [[nodiscard]] static bool IsDown(VirtualKey key) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            return (::GetAsyncKeyState(static_cast<Int32>(key)) & 0x8000u) != 0;
#else
            (void)key;
            return false;
#endif
        }

        /// <summary>切换键（Caps/Num/Scroll）当前是否处于打开状态。</summary>
        /// <param name="key">切换键。</param>
        /// <returns>打开返回 true。</returns>
        [[nodiscard]] static bool IsToggled(VirtualKey key) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            return (::GetKeyState(static_cast<Int32>(key)) & 1u) != 0;
#else
            (void)key;
            return false;
#endif
        }
    };

    /// <summary>键盘边沿状态追踪：两次 Update 之间新按下的键。</summary>
    class KeyStateTracker final
    {
    public:
        /// <summary>刷新状态（每帧调用一次）。</summary>
        void Update() noexcept
        {
            for (Int32 index = 0; index < KeyCount; ++index)
            {
                const bool down = KeyboardState::IsDown(static_cast<VirtualKey>(index));
                pressedThisFrame[index] = down && !previous[index];
                previous[index] = down;
            }
        }

        /// <summary>当前是否按下。</summary>
        /// <param name="key">虚拟键。</param>
        /// <returns>状态。</returns>
        [[nodiscard]] bool IsDown(VirtualKey key) const noexcept
        {
            return previous[static_cast<SizeType>(key)];
        }

        /// <summary>本次 Update 是否为刚按下。</summary>
        /// <param name="key">虚拟键。</param>
        /// <returns>边沿触发返回 true。</returns>
        [[nodiscard]] bool WasPressed(VirtualKey key) const noexcept
        {
            return pressedThisFrame[static_cast<SizeType>(key)];
        }

        /// <summary>清空全部状态。</summary>
        void Reset() noexcept
        {
            for (Int32 index = 0; index < KeyCount; ++index)
            {
                previous[index] = false;
                pressedThisFrame[index] = false;
            }
        }

    private:
        static constexpr Int32 KeyCount = 256;
        bool previous[KeyCount] = {};
        bool pressedThisFrame[KeyCount] = {};
    };

    /// <summary>键盘输入注入。</summary>
    class Keyboard final
    {
    public:
        /// <summary>按下键（直到调用 Up）。</summary>
        /// <param name="key">虚拟键。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Down(VirtualKey key) noexcept
        {
            return SendVirtualKey(key, false);
        }

        /// <summary>释放键。</summary>
        /// <param name="key">虚拟键。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Up(VirtualKey key) noexcept
        {
            return SendVirtualKey(key, true);
        }

        /// <summary>按下并释放键。</summary>
        /// <param name="key">虚拟键。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Tap(VirtualKey key) noexcept
        {
            return Down(key) && Up(key);
        }

        /// <summary>组合键（先按下修饰键，再点击主键，逆序释放）。</summary>
        /// <param name="modifier">修饰键（Control/Shift/Alt）。</param>
        /// <param name="key">主键。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Chord(VirtualKey modifier, VirtualKey key) noexcept
        {
            if (!Down(modifier)) { return false; }
            const bool tapped = Tap(key);
            const bool released = Up(modifier);
            return tapped && released;
        }

        /// <summary>输入 UTF-8 文本（Unicode 注入，与键盘布局无关）。</summary>
        /// <param name="text">要输入的文本。</param>
        /// <returns>成功返回 true；空文本返回 true。</returns>
        [[nodiscard]] static bool TypeText(const String& text)
        {
            if (text.IsEmpty()) { return true; }
            Collections::List<char16_t> utf16;
            const auto converted = Text::Utf8Codec::ConvertUtf8ToUtf16(
                Collections::Span<const char>(text.Data(), text.Length()), utf16);
            if (converted != Text::ConversionResult::Success || utf16.IsEmpty()) { return false; }
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            // 批量投递：每个字符一对按下/释放，一次 SendInput 提交整串，
            // 避免逐字符两次系统调用带来的延迟和输入丢失。
            std::vector<INPUT> events;
            events.reserve(utf16.Count() * 2);
            for (char16_t unit : utf16)
            {
                INPUT down{};
                down.type = INPUT_KEYBOARD;
                down.ki.wScan = static_cast<WORD>(unit);
                down.ki.dwFlags = KEYEVENTF_UNICODE;
                events.push_back(down);
                INPUT up{};
                up.type = INPUT_KEYBOARD;
                up.ki.wScan = static_cast<WORD>(unit);
                up.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
                events.push_back(up);
            }
            const UINT total = static_cast<UINT>(events.size());
            const UINT sent = ::SendInput(total, events.data(), sizeof(INPUT));
            return sent == total;
#else
            (void)utf16;
            return false;
#endif
        }

    private:
        [[nodiscard]] static bool SendVirtualKey(VirtualKey key, bool release) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            INPUT input{};
            input.type = INPUT_KEYBOARD;
            input.ki.wVk = 0;
            input.ki.wScan = static_cast<WORD>(
                ::MapVirtualKeyW(static_cast<UInt32>(key), MAPVK_VK_TO_VSC));
            input.ki.dwFlags = KEYEVENTF_SCANCODE | (release ? KEYEVENTF_KEYUP : 0u);
            return ::SendInput(1, &input, sizeof(INPUT)) == 1;
#else
            (void)key;
            (void)release;
            return false;
#endif
        }

    };

    /// <summary>鼠标状态查询与输入注入。</summary>
    class Mouse final
    {
    public:
        /// <summary>当前光标位置。</summary>
        /// <returns>屏幕坐标；失败返回 {0,0}。</returns>
        [[nodiscard]] static ScreenPoint Position() noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            POINT point{};
            if (::GetCursorPos(&point) == 0) { return ScreenPoint(); }
            return ScreenPoint(static_cast<Int32>(point.x), static_cast<Int32>(point.y));
#else
            return ScreenPoint();
#endif
        }

        /// <summary>移动光标到绝对位置。</summary>
        /// <param name="point">屏幕坐标。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SetPosition(const ScreenPoint& point) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            return ::SetCursorPos(point.X, point.Y) != 0;
#else
            (void)point;
            return false;
#endif
        }

        /// <summary>相对移动光标。</summary>
        /// <param name="deltaX">X 增量。</param>
        /// <param name="deltaY">Y 增量。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool MoveBy(Int32 deltaX, Int32 deltaY) noexcept
        {
            const ScreenPoint current = Position();
            return SetPosition(ScreenPoint(current.X + deltaX, current.Y + deltaY));
        }

        /// <summary>按键状态查询。</summary>
        /// <param name="button">鼠标按钮。</param>
        /// <returns>按下返回 true。</returns>
        [[nodiscard]] static bool IsDown(MouseButton button) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            const Int32 key = MouseKey(button);
            return key >= 0 && (::GetAsyncKeyState(key) & 0x8000u) != 0;
#else
            (void)button;
            return false;
#endif
        }

        /// <summary>按下鼠标按钮。</summary>
        /// <param name="button">鼠标按钮。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Down(MouseButton button) noexcept
        {
            return SendMouse(button, true);
        }

        /// <summary>释放鼠标按钮。</summary>
        /// <param name="button">鼠标按钮。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Up(MouseButton button) noexcept
        {
            return SendMouse(button, false);
        }

        /// <summary>点击。</summary>
        /// <param name="button">鼠标按钮。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Click(MouseButton button) noexcept
        {
            return Down(button) && Up(button);
        }

        /// <summary>双击（两次点击，间隔由系统双击时间决定，这里用 60ms）。</summary>
        /// <param name="button">鼠标按钮。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool DoubleClick(MouseButton button) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            if (!Click(button)) { return false; }
            ::Sleep(60);
            return Click(button);
#else
            (void)button;
            return false;
#endif
        }

        /// <summary>滚轮（正值向上）。</summary>
        /// <param name="delta">滚轮增量（通常 120 的倍数）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Scroll(Int32 delta) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            INPUT input{};
            input.type = INPUT_MOUSE;
            input.mi.dwFlags = MOUSEEVENTF_WHEEL;
            input.mi.mouseData = static_cast<DWORD>(delta);
            return ::SendInput(1, &input, sizeof(INPUT)) == 1;
#else
            (void)delta;
            return false;
#endif
        }

        /// <summary>拖动：按下 → 线性移动 → 释放。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="steps">中间步数（至少 1）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Drag(const ScreenPoint& from, const ScreenPoint& to,
                                       Int32 steps = 12) noexcept
        {
            if (!SetPosition(from) || !Down(MouseButton::Left)) { return false; }
            const Int32 count = steps < 1 ? 1 : steps;
            bool ok = true;
            for (Int32 step = 1; step <= count; ++step)
            {
                const Int32 x = from.X + (to.X - from.X) * step / count;
                const Int32 y = from.Y + (to.Y - from.Y) * step / count;
                if (!SetPosition(ScreenPoint(x, y))) { ok = false; break; }
            }
            const bool released = Up(MouseButton::Left);
            return ok && released;
        }

    private:
        [[nodiscard]] static Int32 MouseKey(MouseButton button) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            switch (button)
            {
            case MouseButton::Left: return VK_LBUTTON;
            case MouseButton::Right: return VK_RBUTTON;
            case MouseButton::Middle: return VK_MBUTTON;
            case MouseButton::X1: return VK_XBUTTON1;
            case MouseButton::X2: return VK_XBUTTON2;
            default: return -1;
            }
#else
            (void)button;
            return -1;
#endif
        }

        [[nodiscard]] static bool SendMouse(MouseButton button, bool release) noexcept
        {
#if ASL_PLATFORM_WINDOWS && ASL_ENABLE_WINDOWS_API
            INPUT input{};
            input.type = INPUT_MOUSE;
            switch (button)
            {
            case MouseButton::Left:
                input.mi.dwFlags = release ? MOUSEEVENTF_LEFTUP : MOUSEEVENTF_LEFTDOWN;
                break;
            case MouseButton::Right:
                input.mi.dwFlags = release ? MOUSEEVENTF_RIGHTUP : MOUSEEVENTF_RIGHTDOWN;
                break;
            case MouseButton::Middle:
                input.mi.dwFlags = release ? MOUSEEVENTF_MIDDLEUP : MOUSEEVENTF_MIDDLEDOWN;
                break;
            case MouseButton::X1:
                input.mi.dwFlags = MOUSEEVENTF_XDOWN;
                input.mi.mouseData = XBUTTON1;
                if (release) { input.mi.dwFlags = MOUSEEVENTF_XUP; }
                break;
            case MouseButton::X2:
                input.mi.dwFlags = MOUSEEVENTF_XDOWN;
                input.mi.mouseData = XBUTTON2;
                if (release) { input.mi.dwFlags = MOUSEEVENTF_XUP; }
                break;
            default:
                return false;
            }
            return ::SendInput(1, &input, sizeof(INPUT)) == 1;
#else
            (void)button;
            (void)release;
            return false;
#endif
        }
    };
}  // namespace ASL::OSLibrary::Windows
