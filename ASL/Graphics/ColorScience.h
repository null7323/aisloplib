#pragma once

// ============================================================================
//  ASL/Graphics/ColorScience.h
//  颜色科学四件套：RGB->HSL / sRGB 线性化（伽马）/ WCAG 相对亮度 / 对比度
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Graphics/ 有颜色类型与位图，但缺"颜色科学"的换算：HSL 便于调色板生成，
//  伽马线性化是正确混合与光照的前提，WCAG 相对亮度/对比度是无障碍合规的
//  硬指标。这些公式常被抄错（阈值 0.04045、系数 0.2126/0.7152/0.0722），
//  本文件按规范实现，可用 Python 对拍。
//
//  实现要点
//  * HSL 用整数万分比输出，避免浮点对拍误差；
//  * sRGB 线性化用 0.04045 阈值与 2.4 指数；
//  * 相对亮度 = 0.2126R + 0.7152G + 0.0722B（线性化后）；
//  * 对比度 = (L1+0.05)/(L2+0.05)，L1 为较亮者。
//
//  边界
//  --------------------------------------------------------------------------
//  输入 0..255；HSL 的 hue 用 0..36000 表示 0..360 度。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

namespace ASL::Graphics
{
    /// <summary>RGB 颜色。</summary>
    struct RgbColor
    {
        /// <summary>红。</summary>
        UInt8 R = 0;
        /// <summary>绿。</summary>
        UInt8 G = 0;
        /// <summary>蓝。</summary>
        UInt8 B = 0;
    };

    /// <summary>HSL 颜色（整数万分比）。</summary>
    struct HslColor
    {
        /// <summary>色相 0..36000（0.01 度）。</summary>
        Int32 Hue = 0;
        /// <summary>饱和度 0..10000。</summary>
        Int32 Saturation = 0;
        /// <summary>亮度 0..10000。</summary>
        Int32 Lightness = 0;
    };

    /// <summary>颜色科学工具集。</summary>
    class ColorScience final
    {
    public:
        /// <summary>构造 <c>ColorScience</c>：按参数初始化实例。</summary>
        ColorScience() = delete;

        /// <summary>RGB 转 HSL。</summary>
        /// <param name="color">RGB。</param>
        /// <returns>HSL（万分比）。</returns>
        [[nodiscard]] static HslColor ToHsl(RgbColor color) noexcept
        {
            const double r = color.R / 255.0;
            const double g = color.G / 255.0;
            const double b = color.B / 255.0;
            const double maximum = (r > g) ? ((r > b) ? r : b) : ((g > b) ? g : b);
            const double minimum = (r < g) ? ((r < b) ? r : b) : ((g < b) ? g : b);
            const double lightness = (maximum + minimum) / 2.0;
            HslColor result;
            if (maximum == minimum)
            {
                result.Hue = 0;
                result.Saturation = 0;
            }
            else
            {
                const double delta = maximum - minimum;
                const double saturation = (lightness > 0.5)
                    ? (delta / (2.0 - maximum - minimum))
                    : (delta / (maximum + minimum));
                double hue = 0.0;
                if (maximum == r) { hue = ((g - b) / delta + ((g < b) ? 6.0 : 0.0)) / 6.0; }
                else if (maximum == g) { hue = ((b - r) / delta + 2.0) / 6.0; }
                else { hue = ((r - g) / delta + 4.0) / 6.0; }
                result.Hue = static_cast<Int32>(std::floor(hue * 36000.0 + 0.5));
                result.Saturation = static_cast<Int32>(std::floor(saturation * 10000.0 + 0.5));
            }
            result.Lightness = static_cast<Int32>(std::floor(lightness * 10000.0 + 0.5));
            return result;
        }

        /// <summary>HSL 转 RGB。</summary>
        /// <param name="hsl">HSL。</param>
        /// <returns>RGB。</returns>
        [[nodiscard]] static RgbColor FromHsl(HslColor hsl) noexcept
        {
            const double h = static_cast<double>(hsl.Hue) / 36000.0;
            const double s = static_cast<double>(hsl.Saturation) / 10000.0;
            const double l = static_cast<double>(hsl.Lightness) / 10000.0;
            auto hueToRgb = [](double p, double q, double t) -> double
            {
                if (t < 0.0) { t += 1.0; }
                if (t > 1.0) { t -= 1.0; }
                if (t < 1.0 / 6.0) { return p + (q - p) * 6.0 * t; }
                if (t < 0.5) { return q; }
                if (t < 2.0 / 3.0) { return p + (q - p) * (2.0 / 3.0 - t) * 6.0; }
                return p;
            };
            double r = l;
            double g = l;
            double b = l;
            if (s != 0.0)
            {
                const double q = (l < 0.5) ? (l * (1.0 + s)) : (l + s - l * s);
                const double p = 2.0 * l - q;
                r = hueToRgb(p, q, h + 1.0 / 3.0);
                g = hueToRgb(p, q, h);
                b = hueToRgb(p, q, h - 1.0 / 3.0);
            }
            auto clamp = [](double value) -> UInt8
            {
                const Int32 scaled = static_cast<Int32>(std::floor(value * 255.0 + 0.5));
                return static_cast<UInt8>(scaled < 0 ? 0 : (scaled > 255 ? 255 : scaled));
            };
            RgbColor result;
            result.R = clamp(r);
            result.G = clamp(g);
            result.B = clamp(b);
            return result;
        }

        /// <summary>sRGB 分量线性化（输出万分比，便于对拍）。</summary>
        /// <param name="srgb">0..255 分量。</param>
        /// <returns>线性值 * 10000。</returns>
        [[nodiscard]] static Int32 SrgbToLinearTimes10000(UInt8 srgb) noexcept
        {
            const double c = srgb / 255.0;
            const double linear = (c <= 0.04045) ? (c / 12.92) : std::pow((c + 0.055) / 1.055, 2.4);
            return static_cast<Int32>(std::floor(linear * 10000.0 + 0.5));
        }

        /// <summary>WCAG 相对亮度（输出万分比）。</summary>
        /// <param name="color">RGB。</param>
        /// <returns>亮度 * 10000。</returns>
        [[nodiscard]] static Int32 RelativeLuminanceTimes10000(RgbColor color) noexcept
        {
            const double r = SrgbToLinearTimes10000(color.R) / 10000.0;
            const double g = SrgbToLinearTimes10000(color.G) / 10000.0;
            const double b = SrgbToLinearTimes10000(color.B) / 10000.0;
            const double luminance = 0.2126 * r + 0.7152 * g + 0.0722 * b;
            return static_cast<Int32>(std::floor(luminance * 10000.0 + 0.5));
        }

        /// <summary>WCAG 对比度（输出百分之一，即 21.00 -> 2100）。</summary>
        /// <param name="first">颜色 1。</param>
        /// <param name="second">颜色 2。</param>
        /// <returns>对比度 * 100。</returns>
        [[nodiscard]] static Int32 ContrastRatioTimes100(RgbColor first, RgbColor second) noexcept
        {
            const double a = RelativeLuminanceTimes10000(first) / 10000.0;
            const double b = RelativeLuminanceTimes10000(second) / 10000.0;
            const double brighter = (a > b) ? a : b;
            const double darker = (a > b) ? b : a;
            const double ratio = (brighter + 0.05) / (darker + 0.05);
            return static_cast<Int32>(std::floor(ratio * 100.0 + 0.5));
        }
    };
}  // namespace ASL::Graphics
