#pragma once

// ============================================================================
//  Extension/ColorSpaces.h
//  色彩空间转换、Hex 解析与 WCAG 可访问性计算
//
//  与现有模块的分工
//  --------------------------------------------------------------------------
//    ASL/Drawing/Color.h 只提供 ARGB 值语义与预置颜色：颜色怎么加减、怎么
//    转 HSL、怎么判断深浅底上该用黑字还是白字，都不在它的职责里。本头复用
//    Color 作为输入 / 输出类型，补齐这些纯计算，不依赖位图或平台 API。
//
//  约定
//  --------------------------------------------------------------------------
//    * H 为 0 到 360 度，S / L / V 为 0 到 1；转换忽略 alpha，
//      FromHsl / FromHsv 生成的 Color 的 A 恒为 255；
//    * Hex 支持 #RGB 与 #RRGGBB（# 可省略），大小写不敏感；ToHex 输出大写；
//    * Mix 在 sRGB 数值空间做线性插值并把 t 裁剪到 0 到 1（不做伽马校正，
//      这是 UI 渐变最常用的插值方式，文档明确说明避免误用）；
//    * WCAG 相对亮度按 sRGB 线性化公式计算，对比度范围 1 到 21；
//      AA 阈值为正文 4.5、大文本 3.0。
//
//  命名空间按功能命名为 ASL::Drawing，不带 Extension 层。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Drawing/Color.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>

namespace ASL::Drawing
{
    /// <summary>HSL 颜色（H 为度，S / L 为 0 到 1）。</summary>
    struct HslColor
    {
        /// <summary>色相，0 到 360。</summary>
        Float64 H = 0.0;
        /// <summary>饱和度，0 到 1。</summary>
        Float64 S = 0.0;
        /// <summary>亮度，0 到 1。</summary>
        Float64 L = 0.0;
    };

    /// <summary>HSV 颜色（H 为度，S / V 为 0 到 1）。</summary>
    struct HsvColor
    {
        /// <summary>色相，0 到 360。</summary>
        Float64 H = 0.0;
        /// <summary>饱和度，0 到 1。</summary>
        Float64 S = 0.0;
        /// <summary>明度，0 到 1。</summary>
        Float64 V = 0.0;
    };

    /// <summary>色彩空间与可访问性计算。</summary>
    class ColorSpaces final
    {
    private:
        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>把角度归一化到 0 到 360。</summary>
        /// <param name="degrees">角度。</param>
        /// <returns>归一化角度。</returns>
        [[nodiscard]] static Float64 NormalizeHue(Float64 degrees)
        {
            Float64 result = std::fmod(degrees, 360.0);
            if (result < 0.0) { result += 360.0; }
            return result;
        }

        /// <summary>把 0 到 1 的分量转成 UInt8（四舍五入并裁剪）。</summary>
        /// <param name="value">分量。</param>
        /// <returns>字节值。</returns>
        [[nodiscard]] static UInt8 ToByte(Float64 value)
        {
            const Float64 clamped = std::clamp(value, 0.0, 1.0);
            return static_cast<UInt8>(std::lround(clamped * 255.0));
        }

        /// <summary>单个 sRGB 通道线性化。</summary>
        /// <param name="channel">0 到 255 的通道值。</param>
        /// <returns>线性分量，0 到 1。</returns>
        [[nodiscard]] static Float64 Linearize(UInt8 channel)
        {
            const Float64 c = static_cast<Float64>(channel) / 255.0;
            return c <= 0.04045 ? c / 12.92 : std::pow((c + 0.055) / 1.055, 2.4);
        }

        /// <summary>十六进制字符转数值。</summary>
        /// <param name="c">字符。</param>
        /// <param name="value">数值。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool HexDigit(char c, UInt32& value)
        {
            if (c >= '0' && c <= '9') { value = static_cast<UInt32>(c - '0'); return true; }
            if (c >= 'a' && c <= 'f') { value = static_cast<UInt32>(c - 'a' + 10); return true; }
            if (c >= 'A' && c <= 'F') { value = static_cast<UInt32>(c - 'A' + 10); return true; }
            return false;
        }

        /// <summary>按扇区计算 RGB' 三元组。</summary>
        /// <param name="hue">归一化色相。</param>
        /// <param name="chroma">色度 C。</param>
        /// <param name="secondary">中间值 X。</param>
        /// <param name="r">红分量输出。</param>
        /// <param name="g">绿分量输出。</param>
        /// <param name="b">蓝分量输出。</param>
        static void Sector(Float64 hue, Float64 chroma, Float64 secondary,
                           Float64& r, Float64& g, Float64& b)
        {
            const Int32 index = static_cast<Int32>(hue / 60.0) % 6;
            switch (index)
            {
                case 0: r = chroma; g = secondary; b = 0.0; break;
                case 1: r = secondary; g = chroma; b = 0.0; break;
                case 2: r = 0.0; g = chroma; b = secondary; break;
                case 3: r = 0.0; g = secondary; b = chroma; break;
                case 4: r = secondary; g = 0.0; b = chroma; break;
                default: r = chroma; g = 0.0; b = secondary; break;
            }
        }

    public:
        /// <summary>RGB 转 HSL。</summary>
        /// <param name="color">颜色。</param>
        /// <returns>HSL 值。</returns>
        [[nodiscard]] static HslColor ToHsl(const Color& color)
        {
            const Float64 r = static_cast<Float64>(color.R) / 255.0;
            const Float64 g = static_cast<Float64>(color.G) / 255.0;
            const Float64 b = static_cast<Float64>(color.B) / 255.0;
            const Float64 maximum = std::max({r, g, b});
            const Float64 minimum = std::min({r, g, b});
            const Float64 delta = maximum - minimum;
            HslColor result;
            result.L = (maximum + minimum) / 2.0;
            if (delta <= 0.0) { return result; }
            result.S = delta / (1.0 - std::fabs(2.0 * result.L - 1.0));
            Float64 hue = 0.0;
            if (maximum == r) { hue = std::fmod((g - b) / delta, 6.0); }
            else if (maximum == g) { hue = (b - r) / delta + 2.0; }
            else { hue = (r - g) / delta + 4.0; }
            result.H = NormalizeHue(hue * 60.0);
            return result;
        }

        /// <summary>HSL 转 RGB（alpha 恒为 255）。</summary>
        /// <param name="hsl">HSL 值。</param>
        /// <returns>颜色。</returns>
        [[nodiscard]] static Color FromHsl(const HslColor& hsl)
        {
            const Float64 l = std::clamp(hsl.L, 0.0, 1.0);
            const Float64 s = std::clamp(hsl.S, 0.0, 1.0);
            const Float64 chroma = (1.0 - std::fabs(2.0 * l - 1.0)) * s;
            const Float64 hue = NormalizeHue(hsl.H);
            const Float64 secondary = chroma *
                (1.0 - std::fabs(std::fmod(hue / 60.0, 2.0) - 1.0));
            const Float64 offset = l - chroma / 2.0;
            Float64 r = 0.0;
            Float64 g = 0.0;
            Float64 b = 0.0;
            Sector(hue, chroma, secondary, r, g, b);
            return Color(ToByte(r + offset), ToByte(g + offset), ToByte(b + offset));
        }

        /// <summary>RGB 转 HSV。</summary>
        /// <param name="color">颜色。</param>
        /// <returns>HSV 值。</returns>
        [[nodiscard]] static HsvColor ToHsv(const Color& color)
        {
            const Float64 r = static_cast<Float64>(color.R) / 255.0;
            const Float64 g = static_cast<Float64>(color.G) / 255.0;
            const Float64 b = static_cast<Float64>(color.B) / 255.0;
            const Float64 maximum = std::max({r, g, b});
            const Float64 minimum = std::min({r, g, b});
            const Float64 delta = maximum - minimum;
            HsvColor result;
            result.V = maximum;
            result.S = maximum <= 0.0 ? 0.0 : delta / maximum;
            if (delta <= 0.0) { return result; }
            Float64 hue = 0.0;
            if (maximum == r) { hue = std::fmod((g - b) / delta, 6.0); }
            else if (maximum == g) { hue = (b - r) / delta + 2.0; }
            else { hue = (r - g) / delta + 4.0; }
            result.H = NormalizeHue(hue * 60.0);
            return result;
        }

        /// <summary>HSV 转 RGB（alpha 恒为 255）。</summary>
        /// <param name="hsv">HSV 值。</param>
        /// <returns>颜色。</returns>
        [[nodiscard]] static Color FromHsv(const HsvColor& hsv)
        {
            const Float64 v = std::clamp(hsv.V, 0.0, 1.0);
            const Float64 s = std::clamp(hsv.S, 0.0, 1.0);
            const Float64 chroma = v * s;
            const Float64 hue = NormalizeHue(hsv.H);
            const Float64 secondary = chroma *
                (1.0 - std::fabs(std::fmod(hue / 60.0, 2.0) - 1.0));
            const Float64 offset = v - chroma;
            Float64 r = 0.0;
            Float64 g = 0.0;
            Float64 b = 0.0;
            Sector(hue, chroma, secondary, r, g, b);
            return Color(ToByte(r + offset), ToByte(g + offset), ToByte(b + offset));
        }

        /// <summary>解析 #RGB / #RRGGBB（# 可省略）。</summary>
        /// <param name="text">Hex 文本。</param>
        /// <param name="color">成功时写入颜色（A=255）。</param>
        /// <returns>合法时 true。</returns>
        [[nodiscard]] static bool TryParseHex(const String& text, Color& color)
        {
            std::string source = ToStd(text);
            if (!source.empty() && source[0] == '#') { source.erase(0, 1); }
            if (source.size() != 3 && source.size() != 6) { return false; }
            UInt32 digits[6] = {0, 0, 0, 0, 0, 0};
            for (SizeType i = 0; i < source.size(); ++i)
            {
                if (!HexDigit(source[static_cast<std::string::size_type>(i)],
                              digits[i])) { return false; }
            }
            UInt32 r = 0;
            UInt32 g = 0;
            UInt32 b = 0;
            if (source.size() == 3)
            {
                r = digits[0] * 16 + digits[0];
                g = digits[1] * 16 + digits[1];
                b = digits[2] * 16 + digits[2];
            }
            else
            {
                r = digits[0] * 16 + digits[1];
                g = digits[2] * 16 + digits[3];
                b = digits[4] * 16 + digits[5];
            }
            color = Color(static_cast<UInt8>(r), static_cast<UInt8>(g),
                          static_cast<UInt8>(b));
            return true;
        }

        /// <summary>输出大写 Hex。</summary>
        /// <param name="color">颜色。</param>
        /// <param name="includeAlpha">是否输出 #AARRGGBB。</param>
        /// <returns>Hex 文本。</returns>
        [[nodiscard]] static String ToHex(const Color& color, bool includeAlpha = false)
        {
            char buffer[16];
            if (includeAlpha)
            {
                std::snprintf(buffer, sizeof(buffer), "#%02X%02X%02X%02X",
                              static_cast<unsigned>(color.A), static_cast<unsigned>(color.R),
                              static_cast<unsigned>(color.G), static_cast<unsigned>(color.B));
            }
            else
            {
                std::snprintf(buffer, sizeof(buffer), "#%02X%02X%02X",
                              static_cast<unsigned>(color.R), static_cast<unsigned>(color.G),
                              static_cast<unsigned>(color.B));
            }
            return String(buffer);
        }

        /// <summary>在 sRGB 数值空间线性混合两色。</summary>
        /// <param name="left">起点颜色。</param>
        /// <param name="right">终点颜色。</param>
        /// <param name="t">混合比例，自动裁剪到 0 到 1。</param>
        /// <returns>混合颜色。</returns>
        [[nodiscard]] static Color Mix(const Color& left, const Color& right, Float64 t)
        {
            const Float64 ratio = std::isfinite(t) ? std::clamp(t, 0.0, 1.0) : 0.0;
            auto blend = [ratio](UInt8 a, UInt8 b)
            {
                const Float64 value = static_cast<Float64>(a) +
                    ratio * (static_cast<Float64>(b) - static_cast<Float64>(a));
                return static_cast<UInt8>(std::lround(std::clamp(value, 0.0, 255.0)));
            };
            return Color(blend(left.A, right.A), blend(left.R, right.R),
                         blend(left.G, right.G), blend(left.B, right.B));
        }

        /// <summary>WCAG 相对亮度（0 到 1）。</summary>
        /// <param name="color">颜色。</param>
        /// <returns>相对亮度。</returns>
        [[nodiscard]] static Float64 RelativeLuminance(const Color& color)
        {
            return 0.2126 * Linearize(color.R) + 0.7152 * Linearize(color.G) +
                   0.0722 * Linearize(color.B);
        }

        /// <summary>WCAG 对比度（1 到 21）。</summary>
        /// <param name="first">颜色一。</param>
        /// <param name="second">颜色二。</param>
        /// <returns>对比度。</returns>
        [[nodiscard]] static Float64 ContrastRatio(const Color& first,
                                                   const Color& second)
        {
            const Float64 a = RelativeLuminance(first);
            const Float64 b = RelativeLuminance(second);
            const Float64 lighter = std::max(a, b);
            const Float64 darker = std::min(a, b);
            return (lighter + 0.05) / (darker + 0.05);
        }

        /// <summary>是否满足 WCAG AA 文本对比度。</summary>
        /// <param name="foreground">前景色。</param>
        /// <param name="background">背景色。</param>
        /// <param name="largeText">是否为大文本（阈值 3.0）。</param>
        /// <returns>满足时 true。</returns>
        [[nodiscard]] static bool MeetsWcagAA(const Color& foreground,
                                              const Color& background,
                                              bool largeText = false)
        {
            return ContrastRatio(foreground, background) >= (largeText ? 3.0 : 4.5);
        }

        /// <summary>按对比度选择黑色或白色前景。</summary>
        /// <param name="background">背景色。</param>
        /// <returns>对比度更高的纯黑或纯白。</returns>
        [[nodiscard]] static Color ReadableForeground(const Color& background)
        {
            const Color black(0, 0, 0);
            const Color white(255, 255, 255);
            return ContrastRatio(black, background) >= ContrastRatio(white, background)
                       ? black
                       : white;
        }

        /// <summary>色相旋转 180 度的补色（保持 S / L）。</summary>
        /// <param name="color">颜色。</param>
        /// <returns>补色。</returns>
        [[nodiscard]] static Color Complement(const Color& color)
        {
            HslColor hsl = ToHsl(color);
            hsl.H = NormalizeHue(hsl.H + 180.0);
            return FromHsl(hsl);
        }
    };
}  // namespace ASL::Drawing
