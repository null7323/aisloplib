#pragma once

// ============================================================================
//  ASL/Core/SystemTypes.h
//  System 命名空间下的一批“小而必需”的类型
//
//    * TypeCode        —— 基础类型分类枚举（Convert / IConvertible 的公共语言）
//    * PlatformID      —— 平台标识（与 OperatingSystem 的现代写法并存）
//    * ConsoleModifiers / ConsoleKey / ConsoleKeyInfo
//                      —— 控制台按键模型（Console.ReadKey 的返回值）
//    * AppContext      —— 运行时开关与数据槽（TryGetSwitch / SetSwitch / GetData）
//
//  说明
//  --------------------------------------------------------------------------
//  * ConsoleKey 的取值与 .NET（Win32 虚拟键码）完全一致，便于把按键表
//    直接搬过来；C++ 侧没有“按键事件”，主要给 Console 模拟与测试用。
//  * AppContext 的 GetData 在 .NET 里返回 object；C++ 没有统一对象模型，
//    这里退化为字符串槽（SetData/GetData），并在文档里写明。
// ============================================================================

#include "Types.h"
#include "../String.h"
#include "../Collections/Dictionary.h"
#include "../Runtime/Exceptions.h"

#include <mutex>

namespace ASL
{
    // ========================================================================
    //  TypeCode
    // ========================================================================
    /// <summary>类型 <c>TypeCode</c>：职责与用法见下列公开成员。</summary>
    enum class TypeCode : Int32
    {
        /// <summary>枚举值 <c>Empty</c>。</summary>
        Empty = 0,
        /// <summary>枚举值 <c>Object</c>。</summary>
        Object = 1,
        /// <summary>枚举值 <c>DBNull</c>。</summary>
        DBNull = 2,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean = 3,
        /// <summary>枚举值 <c>Char</c>。</summary>
        Char = 4,
        /// <summary>枚举值 <c>SByte</c>。</summary>
        SByte = 5,
        /// <summary>枚举值 <c>Byte</c>。</summary>
        Byte = 6,
        /// <summary>枚举值 <c>Int16</c>。</summary>
        Int16 = 7,
        /// <summary>枚举值 <c>UInt16</c>。</summary>
        UInt16 = 8,
        /// <summary>枚举值 <c>Int32</c>。</summary>
        Int32 = 9,
        /// <summary>枚举值 <c>UInt32</c>。</summary>
        UInt32 = 10,
        /// <summary>枚举值 <c>Int64</c>。</summary>
        Int64 = 11,
        /// <summary>枚举值 <c>UInt64</c>。</summary>
        UInt64 = 12,
        /// <summary>枚举值 <c>Single</c>。</summary>
        Single = 13,
        /// <summary>枚举值 <c>Double</c>。</summary>
        Double = 14,
        /// <summary>枚举值 <c>Decimal</c>。</summary>
        Decimal = 15,
        /// <summary>枚举值 <c>DateTime</c>。</summary>
        DateTime = 16,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 18
    };

    // ========================================================================
    //  PlatformID
    // ========================================================================
    /// <summary>类型 <c>PlatformID</c>：职责与用法见下列公开成员。</summary>
    enum class PlatformID : Int32
    {
        /// <summary>枚举值 <c>Win32S</c>。</summary>
        Win32S = 0,
        /// <summary>枚举值 <c>Win32Windows</c>。</summary>
        Win32Windows = 1,
        /// <summary>枚举值 <c>Win32NT</c>。</summary>
        Win32NT = 2,
        /// <summary>枚举值 <c>WinCE</c>。</summary>
        WinCE = 3,
        /// <summary>枚举值 <c>Unix</c>。</summary>
        Unix = 4,
        /// <summary>枚举值 <c>Xbox</c>。</summary>
        Xbox = 5,
        /// <summary>枚举值 <c>MacOSX</c>。</summary>
        MacOSX = 6,
        /// <summary>枚举值 <c>Other</c>。</summary>
        Other = 7
    };

    // ========================================================================
    //  控制台按键
    // ========================================================================
    /// <summary>类型 <c>ConsoleModifiers</c>：职责与用法见下列公开成员。</summary>
    enum class ConsoleModifiers : Int32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>Alt</c>。</summary>
        Alt = 1,
        /// <summary>枚举值 <c>Shift</c>。</summary>
        Shift = 2,
        /// <summary>枚举值 <c>Control</c>。</summary>
        Control = 4
    };

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] constexpr ConsoleModifiers operator|(ConsoleModifiers left,
                                                       ConsoleModifiers right) noexcept
    {
        return static_cast<ConsoleModifiers>(static_cast<Int32>(left) | static_cast<Int32>(right));
    }

    /// <summary>判断当前对象是否具有 <c>HasFlag</c> 描述的特征或成员。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="flag">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] constexpr bool HasFlag(ConsoleModifiers value, ConsoleModifiers flag) noexcept
    {
        return (static_cast<Int32>(value) & static_cast<Int32>(flag)) == static_cast<Int32>(flag);
    }

    /// <summary>与 .NET ConsoleKey 一致（值就是 Win32 虚拟键码）</summary>
    enum class ConsoleKey : Int32
    {
        /// <summary>枚举值 <c>Backspace</c>。</summary>
        Backspace = 8,
        /// <summary>枚举值 <c>Tab</c>。</summary>
        Tab = 9,
        /// <summary>枚举值 <c>Clear</c>。</summary>
        Clear = 12,
        /// <summary>枚举值 <c>Enter</c>。</summary>
        Enter = 13,
        /// <summary>枚举值 <c>Pause</c>。</summary>
        Pause = 19,
        /// <summary>枚举值 <c>Escape</c>。</summary>
        Escape = 27,
        /// <summary>枚举值 <c>Spacebar</c>。</summary>
        Spacebar = 32,
        /// <summary>枚举值 <c>PageUp</c>。</summary>
        PageUp = 33,
        /// <summary>枚举值 <c>PageDown</c>。</summary>
        PageDown = 34,
        /// <summary>枚举值 <c>End</c>。</summary>
        End = 35,
        /// <summary>枚举值 <c>Home</c>。</summary>
        Home = 36,
        /// <summary>枚举值 <c>LeftArrow</c>。</summary>
        LeftArrow = 37,
        /// <summary>枚举值 <c>UpArrow</c>。</summary>
        UpArrow = 38,
        /// <summary>枚举值 <c>RightArrow</c>。</summary>
        RightArrow = 39,
        /// <summary>枚举值 <c>DownArrow</c>。</summary>
        DownArrow = 40,
        /// <summary>枚举值 <c>Select</c>。</summary>
        Select = 41,
        /// <summary>枚举值 <c>Print</c>。</summary>
        Print = 42,
        /// <summary>枚举值 <c>Execute</c>。</summary>
        Execute = 43,
        /// <summary>枚举值 <c>PrintScreen</c>。</summary>
        PrintScreen = 44,
        /// <summary>枚举值 <c>Insert</c>。</summary>
        Insert = 45,
        /// <summary>枚举值 <c>Delete</c>。</summary>
        Delete = 46,
        /// <summary>枚举值 <c>Help</c>。</summary>
        Help = 47,
        /// <summary>枚举值 <c>D0</c>。</summary>
        D0 = 48,
        /// <summary>枚举值 <c>D1</c>。</summary>
        D1 = 49,
        /// <summary>枚举值 <c>D2</c>。</summary>
        D2 = 50,
        /// <summary>枚举值 <c>D3</c>。</summary>
        D3 = 51,
        /// <summary>枚举值 <c>D4</c>。</summary>
        D4 = 52,
        /// <summary>枚举值 <c>D5</c>。</summary>
        D5 = 53,
        /// <summary>枚举值 <c>D6</c>。</summary>
        D6 = 54,
        /// <summary>枚举值 <c>D7</c>。</summary>
        D7 = 55,
        /// <summary>枚举值 <c>D8</c>。</summary>
        D8 = 56,
        /// <summary>枚举值 <c>D9</c>。</summary>
        D9 = 57,
        /// <summary>枚举值 <c>A</c>。</summary>
        A = 65,
        /// <summary>枚举值 <c>B</c>。</summary>
        B = 66,
        /// <summary>枚举值 <c>C</c>。</summary>
        C = 67,
        /// <summary>枚举值 <c>D</c>。</summary>
        D = 68,
        /// <summary>枚举值 <c>E</c>。</summary>
        E = 69,
        /// <summary>枚举值 <c>F</c>。</summary>
        F = 70,
        /// <summary>枚举值 <c>G</c>。</summary>
        G = 71,
        /// <summary>枚举值 <c>H</c>。</summary>
        H = 72,
        /// <summary>枚举值 <c>I</c>。</summary>
        I = 73,
        /// <summary>枚举值 <c>J</c>。</summary>
        J = 74,
        /// <summary>枚举值 <c>K</c>。</summary>
        K = 75,
        /// <summary>枚举值 <c>L</c>。</summary>
        L = 76,
        /// <summary>枚举值 <c>M</c>。</summary>
        M = 77,
        /// <summary>枚举值 <c>N</c>。</summary>
        N = 78,
        /// <summary>枚举值 <c>O</c>。</summary>
        O = 79,
        /// <summary>枚举值 <c>P</c>。</summary>
        P = 80,
        /// <summary>枚举值 <c>Q</c>。</summary>
        Q = 81,
        /// <summary>枚举值 <c>R</c>。</summary>
        R = 82,
        /// <summary>枚举值 <c>S</c>。</summary>
        S = 83,
        /// <summary>枚举值 <c>T</c>。</summary>
        T = 84,
        /// <summary>枚举值 <c>U</c>。</summary>
        U = 85,
        /// <summary>枚举值 <c>V</c>。</summary>
        V = 86,
        /// <summary>枚举值 <c>W</c>。</summary>
        W = 87,
        /// <summary>枚举值 <c>X</c>。</summary>
        X = 88,
        /// <summary>枚举值 <c>Y</c>。</summary>
        Y = 89,
        /// <summary>枚举值 <c>Z</c>。</summary>
        Z = 90,
        /// <summary>枚举值 <c>LeftWindows</c>。</summary>
        LeftWindows = 91,
        /// <summary>枚举值 <c>RightWindows</c>。</summary>
        RightWindows = 92,
        /// <summary>枚举值 <c>Applications</c>。</summary>
        Applications = 93,
        /// <summary>枚举值 <c>Sleep</c>。</summary>
        Sleep = 95,
        /// <summary>枚举值 <c>NumPad0</c>。</summary>
        NumPad0 = 96,
        /// <summary>枚举值 <c>NumPad1</c>。</summary>
        NumPad1 = 97,
        /// <summary>枚举值 <c>NumPad2</c>。</summary>
        NumPad2 = 98,
        /// <summary>枚举值 <c>NumPad3</c>。</summary>
        NumPad3 = 99,
        /// <summary>枚举值 <c>NumPad4</c>。</summary>
        NumPad4 = 100,
        /// <summary>枚举值 <c>NumPad5</c>。</summary>
        NumPad5 = 101,
        /// <summary>枚举值 <c>NumPad6</c>。</summary>
        NumPad6 = 102,
        /// <summary>枚举值 <c>NumPad7</c>。</summary>
        NumPad7 = 103,
        /// <summary>枚举值 <c>NumPad8</c>。</summary>
        NumPad8 = 104,
        /// <summary>枚举值 <c>NumPad9</c>。</summary>
        NumPad9 = 105,
        /// <summary>枚举值 <c>Multiply</c>。</summary>
        Multiply = 106,
        /// <summary>枚举值 <c>Add</c>。</summary>
        Add = 107,
        /// <summary>枚举值 <c>Separator</c>。</summary>
        Separator = 108,
        /// <summary>枚举值 <c>Subtract</c>。</summary>
        Subtract = 109,
        /// <summary>枚举值 <c>Decimal</c>。</summary>
        Decimal = 110,
        /// <summary>枚举值 <c>Divide</c>。</summary>
        Divide = 111,
        /// <summary>枚举值 <c>F1</c>。</summary>
        F1 = 112,
        /// <summary>枚举值 <c>F2</c>。</summary>
        F2 = 113,
        /// <summary>枚举值 <c>F3</c>。</summary>
        F3 = 114,
        /// <summary>枚举值 <c>F4</c>。</summary>
        F4 = 115,
        /// <summary>枚举值 <c>F5</c>。</summary>
        F5 = 116,
        /// <summary>枚举值 <c>F6</c>。</summary>
        F6 = 117,
        /// <summary>枚举值 <c>F7</c>。</summary>
        F7 = 118,
        /// <summary>枚举值 <c>F8</c>。</summary>
        F8 = 119,
        /// <summary>枚举值 <c>F9</c>。</summary>
        F9 = 120,
        /// <summary>枚举值 <c>F10</c>。</summary>
        F10 = 121,
        /// <summary>枚举值 <c>F11</c>。</summary>
        F11 = 122,
        /// <summary>枚举值 <c>F12</c>。</summary>
        F12 = 123,
        /// <summary>枚举值 <c>F13</c>。</summary>
        F13 = 124,
        /// <summary>枚举值 <c>F14</c>。</summary>
        F14 = 125,
        /// <summary>枚举值 <c>F15</c>。</summary>
        F15 = 126,
        /// <summary>枚举值 <c>F16</c>。</summary>
        F16 = 127,
        /// <summary>枚举值 <c>F17</c>。</summary>
        F17 = 128,
        /// <summary>枚举值 <c>F18</c>。</summary>
        F18 = 129,
        /// <summary>枚举值 <c>F19</c>。</summary>
        F19 = 130,
        /// <summary>枚举值 <c>F20</c>。</summary>
        F20 = 131,
        /// <summary>枚举值 <c>F21</c>。</summary>
        F21 = 132,
        /// <summary>枚举值 <c>F22</c>。</summary>
        F22 = 133,
        /// <summary>枚举值 <c>F23</c>。</summary>
        F23 = 134,
        /// <summary>枚举值 <c>F24</c>。</summary>
        F24 = 135,
        /// <summary>枚举值 <c>NumLock</c>。</summary>
        NumLock = 144,
        /// <summary>枚举值 <c>Scroll</c>。</summary>
        Scroll = 145,
        /// <summary>枚举值 <c>LeftShift</c>。</summary>
        LeftShift = 160,
        /// <summary>枚举值 <c>RightShift</c>。</summary>
        RightShift = 161,
        /// <summary>枚举值 <c>LeftControl</c>。</summary>
        LeftControl = 162,
        /// <summary>枚举值 <c>RightControl</c>。</summary>
        RightControl = 163,
        /// <summary>枚举值 <c>LeftAlt</c>。</summary>
        LeftAlt = 164,
        /// <summary>枚举值 <c>RightAlt</c>。</summary>
        RightAlt = 165,
        /// <summary>枚举值 <c>BrowserBack</c>。</summary>
        BrowserBack = 166,
        /// <summary>枚举值 <c>BrowserForward</c>。</summary>
        BrowserForward = 167,
        /// <summary>枚举值 <c>BrowserRefresh</c>。</summary>
        BrowserRefresh = 168,
        /// <summary>枚举值 <c>BrowserStop</c>。</summary>
        BrowserStop = 169,
        /// <summary>枚举值 <c>BrowserSearch</c>。</summary>
        BrowserSearch = 170,
        /// <summary>枚举值 <c>BrowserFavorites</c>。</summary>
        BrowserFavorites = 171,
        /// <summary>枚举值 <c>BrowserHome</c>。</summary>
        BrowserHome = 172,
        /// <summary>枚举值 <c>VolumeMute</c>。</summary>
        VolumeMute = 173,
        /// <summary>枚举值 <c>VolumeDown</c>。</summary>
        VolumeDown = 174,
        /// <summary>枚举值 <c>VolumeUp</c>。</summary>
        VolumeUp = 175,
        /// <summary>枚举值 <c>MediaNext</c>。</summary>
        MediaNext = 176,
        /// <summary>枚举值 <c>MediaPrevious</c>。</summary>
        MediaPrevious = 177,
        /// <summary>枚举值 <c>MediaStop</c>。</summary>
        MediaStop = 178,
        /// <summary>枚举值 <c>MediaPlay</c>。</summary>
        MediaPlay = 179,
        /// <summary>枚举值 <c>LaunchMail</c>。</summary>
        LaunchMail = 180,
        /// <summary>枚举值 <c>LaunchMediaSelect</c>。</summary>
        LaunchMediaSelect = 181,
        /// <summary>枚举值 <c>LaunchApp1</c>。</summary>
        LaunchApp1 = 182,
        /// <summary>枚举值 <c>LaunchApp2</c>。</summary>
        LaunchApp2 = 183,
        /// <summary>枚举值 <c>Oem1</c>。</summary>
        Oem1 = 186,
        /// <summary>枚举值 <c>OemPlus</c>。</summary>
        OemPlus = 187,
        /// <summary>枚举值 <c>OemComma</c>。</summary>
        OemComma = 188,
        /// <summary>枚举值 <c>OemMinus</c>。</summary>
        OemMinus = 189,
        /// <summary>枚举值 <c>OemPeriod</c>。</summary>
        OemPeriod = 190,
        /// <summary>枚举值 <c>Oem2</c>。</summary>
        Oem2 = 191,
        /// <summary>枚举值 <c>Oem3</c>。</summary>
        Oem3 = 192,
        /// <summary>枚举值 <c>Oem4</c>。</summary>
        Oem4 = 219,
        /// <summary>枚举值 <c>Oem5</c>。</summary>
        Oem5 = 220,
        /// <summary>枚举值 <c>Oem6</c>。</summary>
        Oem6 = 221,
        /// <summary>枚举值 <c>Oem7</c>。</summary>
        Oem7 = 222,
        /// <summary>枚举值 <c>Oem8</c>。</summary>
        Oem8 = 223,
        /// <summary>枚举值 <c>Oem102</c>。</summary>
        Oem102 = 226,
        /// <summary>枚举值 <c>Process</c>。</summary>
        Process = 229,
        /// <summary>枚举值 <c>Packet</c>。</summary>
        Packet = 231,
        /// <summary>枚举值 <c>Attention</c>。</summary>
        Attention = 246,
        /// <summary>枚举值 <c>CrSel</c>。</summary>
        CrSel = 247,
        /// <summary>枚举值 <c>ExSel</c>。</summary>
        ExSel = 248,
        /// <summary>枚举值 <c>EraseEndOfFile</c>。</summary>
        EraseEndOfFile = 249,
        /// <summary>枚举值 <c>Play</c>。</summary>
        Play = 250,
        /// <summary>枚举值 <c>Zoom</c>。</summary>
        Zoom = 251,
        /// <summary>枚举值 <c>NoName</c>。</summary>
        NoName = 252,
        /// <summary>枚举值 <c>Pa1</c>。</summary>
        Pa1 = 253,
        /// <summary>枚举值 <c>OemClear</c>。</summary>
        OemClear = 254
    };

    /// <summary>对应 System.ConsoleKeyInfo</summary>
    struct ConsoleKeyInfo
    {
        /// <summary>保存 <c>KeyChar</c> 的状态；类型与取值范围见声明。</summary>
        char KeyChar = '\0';
        /// <summary>保存 <c>Key</c> 的状态；类型与取值范围见声明。</summary>
        ConsoleKey Key = static_cast<ConsoleKey>(0);
        /// <summary>保存 <c>Modifiers</c> 的状态；类型与取值范围见声明。</summary>
        ConsoleModifiers Modifiers = ConsoleModifiers::None;

        /// <summary>提供 <c>ConsoleKeyInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConsoleKeyInfo() = default;

        /// <summary>提供 <c>ConsoleKeyInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="keyChar">其类型与用途由方法签名决定。</param>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="shift">其类型与用途由方法签名决定。</param>
        /// <param name="alt">其类型与用途由方法签名决定。</param>
        /// <param name="control">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConsoleKeyInfo(char keyChar, ConsoleKey key, bool shift, bool alt, bool control)
            : KeyChar(keyChar)
            , Key(key)
            , Modifiers((shift ? ConsoleModifiers::Shift : ConsoleModifiers::None) |
                        (alt ? ConsoleModifiers::Alt : ConsoleModifiers::None) |
                        (control ? ConsoleModifiers::Control : ConsoleModifiers::None))
        {}

        /// <summary>提供 <c>Shift</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Shift() const noexcept
        {
            return HasFlag(Modifiers, ConsoleModifiers::Shift);
        }

        /// <summary>提供 <c>Alt</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Alt() const noexcept
        {
            return HasFlag(Modifiers, ConsoleModifiers::Alt);
        }

        /// <summary>提供 <c>Control</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Control() const noexcept
        {
            return HasFlag(Modifiers, ConsoleModifiers::Control);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator==(const ConsoleKeyInfo& other) const noexcept
        {
            return KeyChar == other.KeyChar && Key == other.Key && Modifiers == other.Modifiers;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator!=(const ConsoleKeyInfo& other) const noexcept
        {
            return !(*this == other);
        }
    };

    // ========================================================================
    //  AppContext —— 运行时开关与数据槽
    // ========================================================================
    /// <summary>类型 <c>AppContext</c>：职责与用法见下列公开成员。</summary>
    class AppContext final
    {
    private:
        /// <summary>别名 <c>SwitchMap</c>：等价于声明中的目标类型。</summary>
        using SwitchMap = Collections::Dictionary<String, bool>;
        /// <summary>别名 <c>DataMap</c>：等价于声明中的目标类型。</summary>
        using DataMap = Collections::Dictionary<String, String>;

        /// <summary>提供 <c>Switches</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static SwitchMap& Switches()
        {
            static SwitchMap switches;
            return switches;
        }

        /// <summary>提供 <c>DataSlots</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static DataMap& DataSlots()
        {
            static DataMap data;
            return data;
        }

        /// <summary>提供 <c>Sync</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static std::mutex& Sync()
        {
            static std::mutex mutex;
            return mutex;
        }

    public:
        /// <summary>提供 <c>AppContext</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        AppContext() = delete;

        /// <summary>读取开关；未设置时返回 false（对应 .NET 的 TryGetSwitch）</summary>
        /// <param name="switchName">其类型与用途由方法签名决定。</param>
        /// <param name="isEnabled">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool TryGetSwitch(const String& switchName, bool& isEnabled)
        {
            std::lock_guard<std::mutex> lock(Sync());
            bool* found = Switches().TryGetValue(switchName);
            if (found == nullptr)
            {
                isEnabled = false;
                return false;
            }
            isEnabled = *found;
            return true;
        }

        /// <summary>设置 <c>SetSwitch</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="switchName">其类型与用途由方法签名决定。</param>
        /// <param name="isEnabled">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetSwitch(const String& switchName, bool isEnabled)
        {
            if (switchName.IsEmpty())
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentNullException>(String("switchName"));
            }
            std::lock_guard<std::mutex> lock(Sync());
            Switches().InsertOrAssign(switchName, isEnabled);
        }

        /// <summary>对应 GetData；C++ 侧没有统一对象模型，值退化为字符串</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetData(const String& name)
        {
            std::lock_guard<std::mutex> lock(Sync());
            String* found = DataSlots().TryGetValue(name);
            return found == nullptr ? String() : *found;
        }

        /// <summary>设置 <c>SetData</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SetData(const String& name, const String& value)
        {
            if (name.IsEmpty())
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentNullException>(String("name"));
            }
            std::lock_guard<std::mutex> lock(Sync());
            DataSlots().InsertOrAssign(name, value);
        }

        /// <summary>清空全部开关与数据槽（测试用；.NET 没有对应 API）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Reset()
        {
            std::lock_guard<std::mutex> lock(Sync());
            Switches().Clear();
            DataSlots().Clear();
        }

        // BaseDirectory 不在 Core 层提供：它等价于
        // Runtime::Environment::CurrentDirectory()（内部复用 IO::Path），
        // 放在这里会让 Core 反过来依赖 IO，层级就乱了。

        /// <summary>目标框架名（本库固定为 "ASL"）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String TargetFrameworkName()
        {
            return String("ASL");
        }
    };
}  // namespace ASL
