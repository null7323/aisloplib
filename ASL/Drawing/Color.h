#pragma once

// ============================================================================
//  ASL/Drawing/Color.h
//  Color —— 对应 System.Drawing.Color
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 与 .NET 一样按 A / R / G / B 四通道存储（各 8 位），
//     ToArgb() 返回 0xAARRGGBB，和 .NET 完全一致。
//  2. 预置颜色是 `static const` 成员（不是函数），因此可以写
//     `Color::Red` 而不是 `Color::Red()` —— 与 .NET 的属性写法一致。
//  3. 整个命名空间受 ASL_ENABLE_DRAWING 控制（见 Core/Features.h）。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Features.h"
#include "../String.h"

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>类型 <c>Color</c>：职责与用法见下列公开成员。</summary>
    struct Color
    {
        /// <summary>保存 <c>A</c> 的状态；类型与取值范围见声明。</summary>
        UInt8 A;
        /// <summary>保存 <c>R</c> 的状态；类型与取值范围见声明。</summary>
        UInt8 R;
        /// <summary>保存 <c>G</c> 的状态；类型与取值范围见声明。</summary>
        UInt8 G;
        /// <summary>保存 <c>B</c> 的状态；类型与取值范围见声明。</summary>
        UInt8 B;

        /// <summary>提供 <c>Color</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Color() noexcept
            : A(0)
            , R(0)
            , G(0)
            , B(0)
        {}

        /// <summary>提供 <c>Color</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="red">其类型与用途由方法签名决定。</param>
        /// <param name="green">其类型与用途由方法签名决定。</param>
        /// <param name="blue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Color(UInt8 red, UInt8 green, UInt8 blue) noexcept
            : A(255)
            , R(red)
            , G(green)
            , B(blue)
        {}

        /// <summary>提供 <c>Color</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="alpha">其类型与用途由方法签名决定。</param>
        /// <param name="red">其类型与用途由方法签名决定。</param>
        /// <param name="green">其类型与用途由方法签名决定。</param>
        /// <param name="blue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Color(UInt8 alpha, UInt8 red, UInt8 green, UInt8 blue) noexcept
            : A(alpha)
            , R(red)
            , G(green)
            , B(blue)
        {}

        /// <summary>对应 Color.FromArgb(int, int, int)</summary>
        /// <param name="red">其类型与用途由方法签名决定。</param>
        /// <param name="green">其类型与用途由方法签名决定。</param>
        /// <param name="blue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Color FromArgb(Int32 red, Int32 green, Int32 blue) noexcept
        {
            return Color(255, static_cast<UInt8>(red & 0xFF), static_cast<UInt8>(green & 0xFF),
                         static_cast<UInt8>(blue & 0xFF));
        }

        /// <summary>对应 Color.FromArgb(int, int, int, int)</summary>
        /// <param name="alpha">其类型与用途由方法签名决定。</param>
        /// <param name="red">其类型与用途由方法签名决定。</param>
        /// <param name="green">其类型与用途由方法签名决定。</param>
        /// <param name="blue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Color FromArgb(Int32 alpha, Int32 red, Int32 green, Int32 blue) noexcept
        {
            return Color(static_cast<UInt8>(alpha & 0xFF), static_cast<UInt8>(red & 0xFF),
                         static_cast<UInt8>(green & 0xFF), static_cast<UInt8>(blue & 0xFF));
        }

        /// <summary>对应 Color.FromArgb(int)（32 位 ARGB 打包值）</summary>
        /// <param name="argb">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Color FromArgb(UInt32 argb) noexcept
        {
            return Color(static_cast<UInt8>((argb >> 24) & 0xFF),
                         static_cast<UInt8>((argb >> 16) & 0xFF),
                         static_cast<UInt8>((argb >> 8) & 0xFF),
                         static_cast<UInt8>(argb & 0xFF));
        }

        /// <summary>对应 Color.ToArgb()</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr UInt32 ToArgb() const noexcept
        {
            return (static_cast<UInt32>(A) << 24) | (static_cast<UInt32>(R) << 16) |
                   (static_cast<UInt32>(G) << 8) | static_cast<UInt32>(B);
        }

        /// <summary>
        /// 对应 Color.IsEmpty：只有"全零"才算空
        /// （.NET 靠内部 state 区分 Empty 与 Black，这里用 ARGB 全零近似；
        ///  因此 Color::Black 不算空，但 FromArgb(0,0,0,0) 会被算作空。）
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept
        {
            return ToArgb() == 0;
        }

        /// <summary>判断 <c>IsTransparent</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsTransparent() const noexcept
        {
            return A == 0;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Equals(const Color& other) const noexcept
        {
            return ToArgb() == other.ToArgb();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const Color& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const Color& other) const noexcept { return !Equals(other); }

        /// <summary>对应 Color.GetHashCode</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr SizeType GetHashCode() const noexcept { return static_cast<SizeType>(ToArgb()); }

        /// <summary>对应 Color.Name：只认识预置色，其余返回 "#AARRGGBB"</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] String ToString() const
        {
            static const struct { UInt32 Argb; const char* Name; } known[] = {
                { 0x00000000u, "Transparent" }, { 0xFFFFFFFFu, "White" },   { 0xFF000000u, "Black" },
                { 0xFFFF0000u, "Red" },         { 0xFF00FF00u, "Lime" },    { 0xFF0000FFu, "Blue" },
                { 0xFFFFFF00u, "Yellow" },      { 0xFF808080u, "Gray" },    { 0xFFFFA500u, "Orange" },
                { 0xFF800080u, "Purple" },      { 0xFF00FFFFu, "Cyan" },     { 0xFFFF00FFu, "Magenta" },
                { 0xFFA52A2Au, "Brown" },       { 0xFFFFC0CBu, "Pink" },     { 0xFFD3D3D3u, "LightGray" },
                { 0xFF404040u, "DarkGray" },    { 0xFF008000u, "Green" },    { 0xFF000080u, "Navy" },
            };
            UInt32 argb = ToArgb();
            for (const auto& entry : known)
            {
                if (entry.Argb == argb)
                {
                    return String(entry.Name);
                }
            }

            char buffer[12];
            static const char* digits = "0123456789ABCDEF";
            buffer[0] = '#';
            for (int i = 0; i < 8; ++i)
            {
                buffer[i + 1] = digits[(argb >> ((7 - i) * 4)) & 0xF];
            }
            buffer[9] = '\0';
            return String(buffer);
        }

        /// <summary>保存 <c>Empty</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Empty;
        /// <summary>保存 <c>Transparent</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Transparent;
        /// <summary>保存 <c>Black</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Black;
        /// <summary>保存 <c>White</c> 的状态；类型与取值范围见声明。</summary>
        static const Color White;
        /// <summary>保存 <c>Red</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Red;
        /// <summary>保存 <c>Green</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Green;
        /// <summary>保存 <c>Lime</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Lime;
        /// <summary>保存 <c>Blue</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Blue;
        /// <summary>保存 <c>Yellow</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Yellow;
        /// <summary>保存 <c>Gray</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Gray;
        /// <summary>保存 <c>LightGray</c> 的状态；类型与取值范围见声明。</summary>
        static const Color LightGray;
        /// <summary>保存 <c>DarkGray</c> 的状态；类型与取值范围见声明。</summary>
        static const Color DarkGray;
        /// <summary>保存 <c>Orange</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Orange;
        /// <summary>保存 <c>Purple</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Purple;
        /// <summary>保存 <c>Brown</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Brown;
        /// <summary>保存 <c>Pink</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Pink;
        /// <summary>保存 <c>Cyan</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Cyan;
        /// <summary>保存 <c>Magenta</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Magenta;
        /// <summary>保存 <c>Navy</c> 的状态；类型与取值范围见声明。</summary>
        static const Color Navy;
    };

    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="u">输入参数 <c>u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Empty = Color::FromArgb(0u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="x00FFFFFFu">输入参数 <c>x00FFFFFFu</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Transparent = Color::FromArgb(0x00FFFFFFu);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF000000u">输入参数 <c>xFF000000u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Black = Color::FromArgb(0xFF000000u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFFFFFFFFu">输入参数 <c>xFFFFFFFFu</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::White = Color::FromArgb(0xFFFFFFFFu);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFFFF0000u">输入参数 <c>xFFFF0000u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Red = Color::FromArgb(0xFFFF0000u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF008000u">输入参数 <c>xFF008000u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Green = Color::FromArgb(0xFF008000u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF00FF00u">输入参数 <c>xFF00FF00u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Lime = Color::FromArgb(0xFF00FF00u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF0000FFu">输入参数 <c>xFF0000FFu</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Blue = Color::FromArgb(0xFF0000FFu);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFFFFFF00u">输入参数 <c>xFFFFFF00u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Yellow = Color::FromArgb(0xFFFFFF00u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF808080u">输入参数 <c>xFF808080u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Gray = Color::FromArgb(0xFF808080u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFFD3D3D3u">输入参数 <c>xFFD3D3D3u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::LightGray = Color::FromArgb(0xFFD3D3D3u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF404040u">输入参数 <c>xFF404040u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::DarkGray = Color::FromArgb(0xFF404040u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFFFFA500u">输入参数 <c>xFFFFA500u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Orange = Color::FromArgb(0xFFFFA500u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF800080u">输入参数 <c>xFF800080u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Purple = Color::FromArgb(0xFF800080u);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFFA52A2Au">输入参数 <c>xFFA52A2Au</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Brown = Color::FromArgb(0xFFA52A2Au);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFFFFC0CBu">输入参数 <c>xFFFFC0CBu</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Pink = Color::FromArgb(0xFFFFC0CBu);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF00FFFFu">输入参数 <c>xFF00FFFFu</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Cyan = Color::FromArgb(0xFF00FFFFu);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFFFF00FFu">输入参数 <c>xFFFF00FFu</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Magenta = Color::FromArgb(0xFFFF00FFu);
    /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
    /// <param name="xFF000080u">输入参数 <c>xFF000080u</c>。</param>
    /// <returns>操作结果。</returns>
    inline const Color Color::Navy = Color::FromArgb(0xFF000080u);
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
