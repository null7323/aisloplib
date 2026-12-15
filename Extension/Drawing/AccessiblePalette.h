#pragma once

// ============================================================================
//  Extension/AccessiblePalette.h
//  由品牌色生成满足 WCAG 对比度要求的 UI 配色
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    ColorSpaces 只回答「某两个颜色对比度是多少」，不回答「给定品牌色，
//    文字色、边框、悬停态该取什么颜色才能达标」。手工调色通常靠肉眼和在线
//    计算器反复试，容易漏掉深色模式、边框 3:1 图形对比度、以及 disabled
//    状态被误当成正文要求 4.5:1。本头把常用角色一次算齐，并保证可重现。
//
//  规则
//  --------------------------------------------------------------------------
//    * OnBrand / OnSurface 取黑或白中对比度更高的一个；
//    * Border 从品牌色出发，向「远离表面色」的方向调整到对比度 >= 3.0
//      （WCAG 非文本 / 图形组件阈值）；
//    * Hover / Active 固定向白色混合 12% / 24%，与主题无关，结果可预测；
//    * Disabled 与表面色混合 55%；disabled 属于 WCAG 对比度豁免场景，
//      其文字色只保证「黑或白中更清晰的那个」；
//    * 深色模式表面为 #121212、正文为白色。
//
//  命名空间按功能命名为 ASL::Drawing，不带 Extension 层。
// ============================================================================

#include "ColorSpaces.h"

#include "../../ASL/Core/Types.h"

#include <algorithm>
#include <cmath>

namespace ASL::Drawing
{
    /// <summary>一套可访问性配色。</summary>
    struct AccessiblePalette
    {
        /// <summary>品牌主色。</summary>
        Color Brand;
        /// <summary>品牌色上的文字色。</summary>
        Color OnBrand;
        /// <summary>页面表面色。</summary>
        Color Surface;
        /// <summary>表面上的正文色。</summary>
        Color OnSurface;
        /// <summary>边框 / 分隔线。</summary>
        Color Border;
        /// <summary>悬停态主色。</summary>
        Color Hover;
        /// <summary>按下态主色。</summary>
        Color Active;
        /// <summary>禁用态主色。</summary>
        Color Disabled;
        /// <summary>禁用态文字色。</summary>
        Color OnDisabled;
        /// <summary>是否为深色模式。</summary>
        bool IsDark = false;
    };

    /// <summary>可访问性配色生成器。</summary>
    class PaletteBuilder final
    {
    private:
        /// <summary>调整步数。</summary>
        static constexpr int Steps = 64;

    public:
        /// <summary>把颜色向目标端调整到满足最小对比度。</summary>
        /// <param name="foreground">前景色。</param>
        /// <param name="background">背景色。</param>
        /// <param name="minimumRatio">最小对比度。</param>
        /// <param name="preferLighter">为真时向白色调整，否则向黑色调整。</param>
        /// <returns>满足对比度的颜色；无法满足时返回目标端点。</returns>
        [[nodiscard]] static Color EnsureContrast(const Color& foreground,
                                                  const Color& background,
                                                  Float64 minimumRatio,
                                                  bool preferLighter)
        {
            if (ColorSpaces::ContrastRatio(foreground, background) >= minimumRatio)
            {
                return foreground;
            }
            const Color target = preferLighter ? Color(255, 255, 255) : Color(0, 0, 0);
            for (int step = 1; step <= Steps; ++step)
            {
                const Float64 ratio = static_cast<Float64>(step) /
                                      static_cast<Float64>(Steps);
                const Color candidate = ColorSpaces::Mix(foreground, target, ratio);
                if (ColorSpaces::ContrastRatio(candidate, background) >= minimumRatio)
                {
                    return candidate;
                }
            }
            return target;
        }

        /// <summary>由品牌色生成整套配色。</summary>
        /// <param name="brand">品牌主色。</param>
        /// <param name="darkMode">是否深色模式。</param>
        /// <returns>配色方案。</returns>
        [[nodiscard]] static AccessiblePalette Build(const Color& brand,
                                                     bool darkMode = false)
        {
            AccessiblePalette palette;
            palette.Brand = brand;
            palette.IsDark = darkMode;
            palette.Surface = darkMode ? Color(18, 18, 18) : Color(255, 255, 255);
            palette.OnSurface = darkMode ? Color(255, 255, 255) : Color(0, 0, 0);
            palette.OnBrand = ColorSpaces::ReadableForeground(brand);
            // 边框需要 3:1；深色模式下向白调整，浅色模式下向黑调整
            palette.Border = EnsureContrast(brand, palette.Surface, 3.0, darkMode);
            palette.Hover = ColorSpaces::Mix(brand, Color(255, 255, 255), 0.12);
            palette.Active = ColorSpaces::Mix(brand, Color(255, 255, 255), 0.24);
            palette.Disabled = ColorSpaces::Mix(brand, palette.Surface, 0.55);
            palette.OnDisabled = ColorSpaces::ReadableForeground(palette.Disabled);
            return palette;
        }
    };
}  // namespace ASL::Drawing
