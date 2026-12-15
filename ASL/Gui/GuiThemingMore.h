#pragma once
#ifndef ASL_GUI_THEMING_MORE_H
#define ASL_GUI_THEMING_MORE_H

// ============================================================================
//  ASL/Gui/GuiThemingMore.h
//  主题派生、主题切换动画与主题管理器
//
//  背景
//  --------------------------------------------------------------------------
//  GuiThemes.h 提供静态主题与样式表。本头在其上补齐运行时主题能力：
//    * AccentPalette —— 由单一强调色派生悬停/按下/柔和/前景四色；
//    * AnimatedTheme  —— 两套主题之间按进度插值全部调色板字段，
//                        调用方按固定 dt 推进，可中途改道；
//    * ThemeManager   —— 命名主题注册表，切换当前主题并按样式表应用到树。
//  三者都不持有元素所有权，也不依赖定时器。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 强调色派生使用线性混合，前景色按亮度选择黑或白；
//  * 主题动画时长为 0 时立即完成；进度钳制到 0..1 并可用缓动；
//  * 管理器内同名主题后注册者覆盖先注册者，未知名称切换返回 false；
//  * 样式表应用发生在主题之后，因此可以覆盖主题默认值。
// ============================================================================

// 依赖 Gui.h 末尾带出的 GuiTheme/StyleSheet。不能直接包含 GuiThemes.h：
// 独立包含本头时 GuiThemes.h 处于处理中，会先展开 Gui.h 尾部并再次
// 包含本头，导致 GuiTheme 尚未定义。包含 Gui.h 则保证主题层先完成。
#include "Gui.h"

#include <vector>

namespace ASL::Gui
{
    /// <summary>由强调色派生的配色组。</summary>
    struct AccentPalette final
    {
        /// <summary>基础强调色。</summary>
        Drawing::Color Base = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>悬停色（向白色混合）。</summary>
        Drawing::Color Hover = Drawing::Color::FromArgb(0xFF6BA0FFu);
        /// <summary>按下色（向黑色混合）。</summary>
        Drawing::Color Pressed = Drawing::Color::FromArgb(0xFF3A6FD8u);
        /// <summary>柔和背景色（低 Alpha）。</summary>
        Drawing::Color Soft = Drawing::Color::FromArgb(0x334F8CFFu);
        /// <summary>强调色上的前景色（黑或白）。</summary>
        Drawing::Color OnAccent = Drawing::Color::White;

        /// <summary>由基础色派生整套强调色。</summary>
        /// <param name="base">基础强调色。</param>
        /// <returns>派生配色。</returns>
        [[nodiscard]] static AccentPalette From(const Drawing::Color& base)
        {
            AccentPalette palette;
            palette.Base = base;
            palette.Hover = Mix(base, Drawing::Color::White, 48);
            palette.Pressed = Mix(base, Drawing::Color::Black, 48);
            palette.Soft = Drawing::Color::FromArgb(0x33u, base.R, base.G,
                                                    base.B);
            const UInt32 luminance =
                static_cast<UInt32>(base.R) * 299u
                + static_cast<UInt32>(base.G) * 587u
                + static_cast<UInt32>(base.B) * 114u;
            palette.OnAccent = (luminance > 150000u) ? Drawing::Color::Black
                                                     : Drawing::Color::White;
            return palette;
        }

    private:
        /// <summary>颜色线性混合（weight 0..255 向 other）。</summary>
        [[nodiscard]] static Drawing::Color Mix(const Drawing::Color& base,
                                                 const Drawing::Color& other,
                                                 UInt32 weight) noexcept
        {
            const UInt32 w = weight > 255u ? 255u : weight;
            const UInt32 inverse = 255u - w;
            const auto channel = [inverse, w](UInt8 a, UInt8 b) -> UInt8
            {
                return static_cast<UInt8>(
                    (static_cast<UInt32>(a) * inverse
                     + static_cast<UInt32>(b) * w)
                    / 255u);
            };
            return Drawing::Color::FromArgb(channel(base.A, other.A),
                                            channel(base.R, other.R),
                                            channel(base.G, other.G),
                                            channel(base.B, other.B));
        }
    };

    /// <summary>两套主题之间的进度插值。</summary>
    class AnimatedTheme final
    {
    public:
        /// <summary>缓动函数。</summary>
        GuiEasing Easing = EaseInOutCubic;

        /// <summary>构造：默认从暗色开始。</summary>
        AnimatedTheme()
            : fromTheme(GuiTheme::Dark())
            , toTheme(GuiTheme::Dark())
        {}

        /// <summary>立即设置为指定主题（不播放动画）。</summary>
        /// <param name="theme">主题。</param>
        void SetImmediate(const GuiTheme& theme)
        {
            fromTheme = theme;
            toTheme = theme;
            elapsed = 0.0;
            duration = 0.0;
            active = false;
        }

        /// <summary>从当前取样主题过渡到目标主题。</summary>
        /// <param name="target">目标主题。</param>
        /// <param name="seconds">时长（秒，负值按 0）。</param>
        void TransitionTo(const GuiTheme& target, double seconds)
        {
            fromTheme = Sample();
            toTheme = target;
            duration = seconds > 0.0 ? seconds : 0.0;
            elapsed = 0.0;
            active = true;
            if (duration <= 0.0)
            {
                elapsed = 0.0;
                active = false;
            }
        }

        /// <summary>推进动画。</summary>
        /// <param name="deltaSeconds">增量（秒，负值忽略）。</param>
        void Advance(double deltaSeconds) noexcept
        {
            if (!active || deltaSeconds <= 0.0)
            {
                return;
            }
            elapsed += deltaSeconds;
            if (elapsed >= duration)
            {
                elapsed = duration;
                active = false;
            }
        }

        /// <summary>是否仍在过渡。</summary>
        [[nodiscard]] bool IsAnimating() const noexcept { return active; }

        /// <summary>原始进度（0..1）。</summary>
        [[nodiscard]] float Progress() const noexcept
        {
            if (duration <= 0.0)
            {
                return 1.0f;
            }
            double ratio = elapsed / duration;
            if (ratio < 0.0) { ratio = 0.0; }
            if (ratio > 1.0) { ratio = 1.0; }
            return static_cast<float>(ratio);
        }

        /// <summary>目标主题。</summary>
        [[nodiscard]] const GuiTheme& Target() const noexcept { return toTheme; }

        /// <summary>按当前进度取样主题。</summary>
        /// <returns>插值后的主题。</returns>
        [[nodiscard]] GuiTheme Sample() const
        {
            if (!active && elapsed <= 0.0 && duration <= 0.0)
            {
                return toTheme;
            }
            const float raw = Progress();
            const float eased =
                Easing != nullptr ? Easing(raw) : raw;
            const float t = eased < 0.0f ? 0.0f
                                         : (eased > 1.0f ? 1.0f : eased);
            GuiTheme result;
            result.Palette.Window = Lerp(fromTheme.Palette.Window,
                                         toTheme.Palette.Window, t);
            result.Palette.Surface = Lerp(fromTheme.Palette.Surface,
                                          toTheme.Palette.Surface, t);
            result.Palette.SurfaceAlt = Lerp(fromTheme.Palette.SurfaceAlt,
                                             toTheme.Palette.SurfaceAlt, t);
            result.Palette.SurfaceHover = Lerp(fromTheme.Palette.SurfaceHover,
                                               toTheme.Palette.SurfaceHover,
                                               t);
            result.Palette.TextPrimary = Lerp(fromTheme.Palette.TextPrimary,
                                              toTheme.Palette.TextPrimary, t);
            result.Palette.TextSecondary =
                Lerp(fromTheme.Palette.TextSecondary,
                     toTheme.Palette.TextSecondary, t);
            result.Palette.Accent = Lerp(fromTheme.Palette.Accent,
                                         toTheme.Palette.Accent, t);
            result.Palette.AccentHover = Lerp(fromTheme.Palette.AccentHover,
                                              toTheme.Palette.AccentHover, t);
            result.Palette.AccentPressed =
                Lerp(fromTheme.Palette.AccentPressed,
                     toTheme.Palette.AccentPressed, t);
            result.Palette.Border = Lerp(fromTheme.Palette.Border,
                                         toTheme.Palette.Border, t);
            result.Palette.Shadow = Lerp(fromTheme.Palette.Shadow,
                                         toTheme.Palette.Shadow, t);
            return result;
        }

    private:
        /// <summary>起始主题。</summary>
        GuiTheme fromTheme;
        /// <summary>目标主题。</summary>
        GuiTheme toTheme;
        /// <summary>时长（秒）。</summary>
        double duration = 0.0;
        /// <summary>已累计时间。</summary>
        double elapsed = 0.0;
        /// <summary>是否正在过渡。</summary>
        bool active = false;

        /// <summary>颜色线性插值。</summary>
        [[nodiscard]] static Drawing::Color Lerp(const Drawing::Color& a,
                                                  const Drawing::Color& b,
                                                  float t) noexcept
        {
            const auto channel = [t](UInt8 x, UInt8 y) -> UInt8
            {
                const float value = static_cast<float>(x)
                                    + (static_cast<float>(y)
                                       - static_cast<float>(x)) * t;
                return static_cast<UInt8>(value + 0.5f);
            };
            return Drawing::Color::FromArgb(channel(a.A, b.A),
                                            channel(a.R, b.R),
                                            channel(a.G, b.G),
                                            channel(a.B, b.B));
        }
    };

    /// <summary>命名主题注册表。</summary>
    class ThemeManager final
    {
    public:
        /// <summary>构造：默认注册 Dark 与 Light。</summary>
        ThemeManager()
        {
            Register(String("Dark"), GuiTheme::Dark());
            Register(String("Light"), GuiTheme::Light());
            Current = GuiTheme::Dark();
            CurrentName = String("Dark");
        }

        /// <summary>注册或覆盖命名主题。</summary>
        /// <param name="name">名称。</param>
        /// <param name="theme">主题。</param>
        void Register(const String& name, const GuiTheme& theme)
        {
            for (Entry& entry : entries)
            {
                if (entry.Name == name)
                {
                    entry.Theme = theme;
                    return;
                }
            }
            Entry entry;
            entry.Name = name;
            entry.Theme = theme;
            entries.push_back(std::move(entry));
        }

        /// <summary>是否存在指定名称。</summary>
        /// <param name="name">名称。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Has(const String& name) const
        {
            for (const Entry& entry : entries)
            {
                if (entry.Name == name) { return true; }
            }
            return false;
        }

        /// <summary>切换当前主题；未知名称返回 false。</summary>
        /// <param name="name">名称。</param>
        /// <returns>切换成功返回 true。</returns>
        bool SetTheme(const String& name)
        {
            for (const Entry& entry : entries)
            {
                if (entry.Name == name)
                {
                    Current = entry.Theme;
                    CurrentName = name;
                    return true;
                }
            }
            return false;
        }

        /// <summary>当前主题。</summary>
        [[nodiscard]] const GuiTheme& CurrentTheme() const noexcept { return Current; }

        /// <summary>当前主题名称。</summary>
        [[nodiscard]] const String& CurrentThemeName() const noexcept { return CurrentName; }

        /// <summary>注册主题数量。</summary>
        [[nodiscard]] SizeType ThemeCount() const noexcept { return entries.size(); }

        /// <summary>把当前主题应用到元素树。</summary>
        /// <param name="root">根元素。</param>
        void Apply(UiElement& root) const
        {
            Current.Apply(root);
        }

        /// <summary>先应用当前主题再应用样式表。</summary>
        /// <param name="root">根元素。</param>
        /// <param name="sheet">样式表。</param>
        void ApplyStyled(UiElement& root, const StyleSheet& sheet) const
        {
            Current.Apply(root);
            sheet.Apply(root);
        }

    private:
        /// <summary>注册项。</summary>
        struct Entry final
        {
            /// <summary>名称。</summary>
            String Name;
            /// <summary>主题。</summary>
            GuiTheme Theme;
        };

        /// <summary>注册项列表。</summary>
        std::vector<Entry> entries;
        /// <summary>当前主题。</summary>
        GuiTheme Current;
        /// <summary>当前主题名称。</summary>
        String CurrentName;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_THEMING_MORE_H
