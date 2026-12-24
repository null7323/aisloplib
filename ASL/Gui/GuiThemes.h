#pragma once
#ifndef ASL_GUI_THEMES_H
#define ASL_GUI_THEMES_H

// ============================================================================
//  ASL/Gui/GuiThemes.h
//  WPF 风格主题、样式表与可复用视觉预设
//
//  背景
//  --------------------------------------------------------------------------
//  在 Gui.h 的圆角、渐变与柔和阴影之上，本头提供两层样式能力：
//    * GuiTheme   —— 一套调色板 + 按控件类型的默认样式（暗色/亮色/自定义强调色）；
//    * StyleSheet —— 按 类型 / StyleKey / Name 匹配的样式规则，可覆盖主题；
//  两者都递归应用到整棵元素树，样式只写入显式给出的字段，未给出的保持原值。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 选择器为空字段表示“不限制”；同时给出的条件必须全部匹配；
//  * 规则按 specificity（Key 4 / Name 2 / Type 1）升序应用，同分按插入顺序；
//  * 颜色字段使用 Color::Empty 表示“不覆盖”；通过 IsEmpty 判断；
//  * 主题只覆盖已知控件（TextBlock/Button/TextBox/CheckBox/进度条/滑杆等），
//    未知控件仅设置公共字段；
//  * 本模块不持有元素所有权，调用方负责在 Apply 后重新布局/渲染。
// ============================================================================

#include "Gui.h"


#include <algorithm>
#include <cmath>
#include <functional>
#include <utility>
#include <vector>

namespace ASL::Gui
{
    /// <summary>主题调色板。</summary>
    struct GuiPalette final
    {
        /// <summary>窗口背景。</summary>
        Drawing::Color Window = Drawing::Color::FromArgb(0xFF1E1E1E);
        /// <summary>卡片/面板表面。</summary>
        Drawing::Color Surface = Drawing::Color::FromArgb(0xFF252526);
        /// <summary>次级表面（按钮常态、输入框）。</summary>
        Drawing::Color SurfaceAlt = Drawing::Color::FromArgb(0xFF2D2D30);
        /// <summary>悬停表面。</summary>
        Drawing::Color SurfaceHover = Drawing::Color::FromArgb(0xFF3E3E42);
        /// <summary>主文本。</summary>
        Drawing::Color TextPrimary = Drawing::Color::FromArgb(0xFFF5F5F5);
        /// <summary>次级文本。</summary>
        Drawing::Color TextSecondary = Drawing::Color::FromArgb(0xFFB0B0B0);
        /// <summary>强调色。</summary>
        Drawing::Color Accent = Drawing::Color::FromArgb(0xFF4F8CFF);
        /// <summary>强调色悬停。</summary>
        Drawing::Color AccentHover = Drawing::Color::FromArgb(0xFF6BA0FF);
        /// <summary>强调色按下。</summary>
        Drawing::Color AccentPressed = Drawing::Color::FromArgb(0xFF3A6FD8);
        /// <summary>边框。</summary>
        Drawing::Color Border = Drawing::Color::FromArgb(0xFF3F3F46);
        /// <summary>阴影。</summary>
        Drawing::Color Shadow = Drawing::Color::FromArgb(0x80000000);
    };

    /// <summary>颜色对比度工具：按 WCAG 相对亮度挑选可读的前景色。</summary>
    /// <remarks>
    /// 主题、样式与 XAML 都可能把背景改成任意颜色（包括强调色），
    /// 文字色不能写死。这里用 Rec.709 亮度与 WCAG 对比度公式，
    /// 在「浅色前景」与「深色前景」中选对比度更高的那个。
    /// </remarks>
    class GuiColorContrast
    {
    public:
        /// <summary>相对亮度（0..1，已做 sRGB 反伽马）。</summary>
        /// <param name="color">颜色。</param>
        /// <returns>亮度。</returns>
        [[nodiscard]] static Float32 Luminance(const Drawing::Color& color) noexcept
        {
            const Float32 r = Linearize(color.R) * 0.2126f;
            const Float32 g = Linearize(color.G) * 0.7152f;
            const Float32 b = Linearize(color.B) * 0.0722f;
            return r + g + b;
        }

        /// <summary>对比度（1..21）。</summary>
        /// <param name="first">颜色一。</param>
        /// <param name="second">颜色二。</param>
        /// <returns>对比度。</returns>
        [[nodiscard]] static Float32 Ratio(const Drawing::Color& first,
                                           const Drawing::Color& second) noexcept
        {
            Float32 lighter = Luminance(first);
            Float32 darker = Luminance(second);
            if (lighter < darker)
            {
                const Float32 swap = lighter;
                lighter = darker;
                darker = swap;
            }
            return (lighter + 0.05f) / (darker + 0.05f);
        }

        /// <summary>背景是否偏暗。</summary>
        /// <param name="background">背景色。</param>
        /// <returns>亮度低于 0.5 时返回 true。</returns>
        [[nodiscard]] static bool IsDark(const Drawing::Color& background) noexcept
        {
            return Luminance(background) < 0.5f;
        }

        /// <summary>为背景挑选可读前景色。</summary>
        /// <param name="background">背景色。</param>
        /// <param name="light">浅色候选（默认白）。</param>
        /// <param name="dark">深色候选（默认近黑）。</param>
        /// <returns>对比度更高的候选。</returns>
        [[nodiscard]] static Drawing::Color BestForeground(
            const Drawing::Color& background,
            const Drawing::Color& light = Drawing::Color::FromArgb(0xFFFFFFFFu),
            const Drawing::Color& dark = Drawing::Color::FromArgb(0xFF1A1A1Au)) noexcept
        {
            return Ratio(background, light) >= Ratio(background, dark) ? light : dark;
        }

        /// <summary>保证前景与背景达到最小对比度，不够就换成更合适的候选。</summary>
        /// <param name="foreground">期望前景色。</param>
        /// <param name="background">背景色。</param>
        /// <param name="minimum">最小对比度（WCAG AA 正文为 4.5）。</param>
        /// <returns>满足对比度的前景色。</returns>
        [[nodiscard]] static Drawing::Color EnsureContrast(
            const Drawing::Color& foreground, const Drawing::Color& background,
            Float32 minimum = 4.5f) noexcept
        {
            if (Ratio(foreground, background) >= minimum) { return foreground; }
            return BestForeground(background);
        }

    private:
        /// <summary>sRGB 通道 → 线性亮度分量。</summary>
        [[nodiscard]] static Float32 Linearize(UInt8 channel) noexcept
        {
            const Float32 value = static_cast<Float32>(channel) / 255.0f;
            return value <= 0.03928f ? value / 12.92f
                                     : std::pow((value + 0.055f) / 1.055f, 2.4f);
        }
    };

    /// <summary>把前景色写到具体控件（各控件字段名一致但基类没有 Foreground）。</summary>
    /// <remarks>
    /// UiElement::ApplyThemeForeground 默认是空实现，只有覆盖过它的控件才生效；
    /// 样式与 XAML 的自动选色必须真正落到 TextBlock/Button 等字段上，
    /// 否则「自动选出的颜色」会被静默丢掉。
    /// </remarks>
    class GuiColorApply
    {
    public:
        /// <summary>写入前景色。</summary>
        /// <param name="element">目标控件。</param>
        /// <param name="color">颜色。</param>
        /// <returns>命中了具体控件字段返回 true。</returns>
        static bool Foreground(UiElement& element, const Drawing::Color& color)
        {
            if (auto* text = dynamic_cast<TextBlock*>(&element))
            {
                text->Foreground = color;
                return true;
            }
            if (auto* button = dynamic_cast<Button*>(&element))
            {
                // 走虚函数：IconButton 等派生类会同时更新自己的绘制颜色
                button->ApplyThemeForeground(color);
                return true;
            }
            if (auto* box = dynamic_cast<TextBox*>(&element))
            {
                box->Foreground = color;
                return true;
            }
            if (auto* check = dynamic_cast<CheckBox*>(&element))
            {
                check->Foreground = color;
                return true;
            }
            if (auto* radio = dynamic_cast<RadioButton*>(&element))
            {
                radio->Foreground = color;
                return true;
            }
            element.ApplyThemeForeground(color);
            return false;
        }

        /// <summary>元素是否自带不透明背景（A != 0）。</summary>
        /// <param name="element">元素。</param>
        /// <returns>自带背景返回 true。</returns>
        [[nodiscard]] static bool HasOwnBackground(const UiElement& element) noexcept
        {
            return element.Background.A != 0;
        }
    };

    /// <summary>一套主题（调色板 + 应用逻辑）。</summary>
    struct GuiTheme final
    {
        /// <summary>调色板。</summary>
        GuiPalette Palette;

        /// <summary>暗色主题。</summary>
        /// <returns>主题。</returns>
        [[nodiscard]] static GuiTheme Dark()
        {
            return GuiTheme{};
        }

        /// <summary>亮色主题。</summary>
        /// <returns>主题。</returns>
        [[nodiscard]] static GuiTheme Light()
        {
            GuiTheme theme;
            theme.Palette.Window = Drawing::Color::FromArgb(0xFFF3F3F3u);
            theme.Palette.Surface = Drawing::Color::FromArgb(0xFFFFFFFFu);
            theme.Palette.SurfaceAlt = Drawing::Color::FromArgb(0xFFF7F7F7u);
            theme.Palette.SurfaceHover = Drawing::Color::FromArgb(0xFFEDEDEDu);
            theme.Palette.TextPrimary = Drawing::Color::FromArgb(0xFF202020u);
            theme.Palette.TextSecondary = Drawing::Color::FromArgb(0xFF707070u);
            theme.Palette.Accent = Drawing::Color::FromArgb(0xFF0078D7u);
            theme.Palette.AccentHover = Drawing::Color::FromArgb(0xFF1E90FFu);
            theme.Palette.AccentPressed = Drawing::Color::FromArgb(0xFF005FA3u);
            theme.Palette.Border = Drawing::Color::FromArgb(0xFFD0D0D0u);
            theme.Palette.Shadow = Drawing::Color::FromArgb(0x40000000u);
            return theme;
        }

        /// <summary>Fluent（WinUI）暗色预设。</summary>
        /// <returns>主题。</returns>
        [[nodiscard]] static GuiTheme FluentDark()
        {
            GuiTheme theme;
            // 取自 WinUI 3 的 SolidBackgroundFillColorBase / ControlFillColorDefault
            theme.Palette.Window = Drawing::Color::FromArgb(0xFF202020u);
            theme.Palette.Surface = Drawing::Color::FromArgb(0xFF272727u);
            theme.Palette.SurfaceAlt = Drawing::Color::FromArgb(0xFF323232u);
            theme.Palette.SurfaceHover = Drawing::Color::FromArgb(0xFF3A3A3Au);
            theme.Palette.TextPrimary = Drawing::Color::FromArgb(0xFFFFFFFFu);
            theme.Palette.TextSecondary = Drawing::Color::FromArgb(0xFFC5C5C5u);
            theme.Palette.Accent = Drawing::Color::FromArgb(0xFF0078D4u);
            theme.Palette.AccentHover = Drawing::Color::FromArgb(0xFF1A86D9u);
            theme.Palette.AccentPressed = Drawing::Color::FromArgb(0xFF005A9Eu);
            theme.Palette.Border = Drawing::Color::FromArgb(0xFF3D3D3Du);
            theme.Palette.Shadow = Drawing::Color::FromArgb(0x66000000u);
            return theme;
        }

        /// <summary>Fluent（WinUI）亮色预设。</summary>
        /// <returns>主题。</returns>
        [[nodiscard]] static GuiTheme FluentLight()
        {
            GuiTheme theme;
            theme.Palette.Window = Drawing::Color::FromArgb(0xFFF3F3F3u);
            theme.Palette.Surface = Drawing::Color::FromArgb(0xFFFFFFFFu);
            theme.Palette.SurfaceAlt = Drawing::Color::FromArgb(0xFFFFFFFFu);
            theme.Palette.SurfaceHover = Drawing::Color::FromArgb(0xFFE9E9E9u);
            theme.Palette.TextPrimary = Drawing::Color::FromArgb(0xFF1A1A1Au);
            theme.Palette.TextSecondary = Drawing::Color::FromArgb(0xFF5D5D5Du);
            theme.Palette.Accent = Drawing::Color::FromArgb(0xFF0078D4u);
            theme.Palette.AccentHover = Drawing::Color::FromArgb(0xFF1A86D9u);
            theme.Palette.AccentPressed = Drawing::Color::FromArgb(0xFF005A9Eu);
            theme.Palette.Border = Drawing::Color::FromArgb(0xFFD6D6D6u);
            theme.Palette.Shadow = Drawing::Color::FromArgb(0x33000000u);
            return theme;
        }

        /// <summary>以亮色为底、替换强调色。</summary>
        /// <param name="accent">强调色。</param>
        /// <returns>主题。</returns>
        [[nodiscard]] static GuiTheme WithAccent(const Drawing::Color& accent)
        {
            GuiTheme theme = Light();
            theme.Palette.Accent = accent;
            theme.Palette.AccentHover = Blend(accent, Drawing::Color::White, 48);
            theme.Palette.AccentPressed = Blend(accent, Drawing::Color::Black, 48);
            return theme;
        }

        /// <summary>递归应用主题默认样式；只给根元素铺窗口背景。</summary>
        /// <param name="root">根元素。</param>
        /// <remarks>
        /// 子元素背景保持原值：若主题也覆盖子元素背景，调用方预先设置的
        /// 彩色色块、卡片表面与角标会被统一刷成窗口色，组合结果无法预期。
        /// </remarks>
        void Apply(UiElement& root) const
        {
            root.Background = Palette.Window;
            ApplyElement(root);
            for (SizeType index = 0; index < root.ChildCount(); ++index)
            {
                ApplyTree(*root.GetChildAt(index));
            }
        }

    private:
        /// <summary>递归应用元素样式（不改背景）。</summary>
        void ApplyTree(UiElement& element) const
        {
            ApplyElement(element);
            for (SizeType index = 0; index < element.ChildCount(); ++index)
            {
                ApplyTree(*element.GetChildAt(index));
            }
        }

        /// <summary>应用单个元素。</summary>
        void ApplyElement(UiElement& element) const
        {
            const char* type = element.GetTypeName();
            if (IsType(type, "TextBlock"))
            {
                TextBlock& text = static_cast<TextBlock&>(element);
                // 文本可能落在窗口、卡片或彩色块上：按自己的实际背景挑可读色
                const Drawing::Color background =
                    GuiColorApply::HasOwnBackground(text) ? text.Background : Palette.Window;
                text.Foreground = GuiColorContrast::EnsureContrast(
                    Palette.TextPrimary, background);
            }
            else if (IsType(type, "Button"))
            {
                Button& button = static_cast<Button&>(element);
                button.Foreground = GuiColorContrast::EnsureContrast(
                    Palette.TextPrimary, Palette.SurfaceAlt);
                button.NormalBackground = Palette.SurfaceAlt;
                button.HoverBackground = Palette.SurfaceHover;
                button.PressedBackground = Palette.AccentPressed;
                button.ButtonBorder = Palette.Border;
                button.BorderBrush = Palette.Border;
                button.BorderThickness = 1;
                button.CornerRadius = 6;
                button.Padding = UiThickness(10, 5, 10, 5);
            }
            else if (IsType(type, "IconButton"))
            {
                // IconButton 派生自 Button：静态转换安全，虚函数同时更新图标色
                Button& button = static_cast<Button&>(element);
                element.ApplyThemeForeground(GuiColorContrast::EnsureContrast(
                    Palette.TextPrimary, Palette.SurfaceAlt));
                button.NormalBackground = Palette.SurfaceAlt;
                button.HoverBackground = Palette.SurfaceHover;
                button.PressedBackground = Palette.AccentPressed;
                button.ButtonBorder = Palette.Border;
                button.BorderBrush = Palette.Border;
                button.BorderThickness = 1;
                button.CornerRadius = 6;
                button.Padding = UiThickness(4, 4, 4, 4);
            }
            else if (IsType(type, "TextBox"))
            {
                TextBox& textBox = static_cast<TextBox&>(element);
                textBox.Background = Palette.SurfaceAlt;
                textBox.Foreground = Palette.TextPrimary;
                textBox.BorderBrush = Palette.Border;
                textBox.FocusBorder = Palette.Accent;
                textBox.BorderThickness = 1;
                textBox.CornerRadius = 4;
                textBox.Padding = UiThickness(5, 3, 5, 3);
            }
            else if (IsType(type, "CheckBox"))
            {
                CheckBox& checkBox = static_cast<CheckBox&>(element);
                checkBox.Foreground = Palette.TextPrimary;
                checkBox.BoxBorder = Palette.Border;
                checkBox.CheckFill = Palette.Accent;
            }
            else if (IsType(type, "RadioButton"))
            {
                static_cast<RadioButton&>(element).Foreground =
                    Palette.TextPrimary;
            }
            else if (IsType(type, "ProgressBar"))
            {
                ProgressBar& progress = static_cast<ProgressBar&>(element);
                progress.TrackColor = Palette.SurfaceHover;
                progress.Fill = Palette.Accent;
                progress.CornerRadius = 8;
            }
            else if (IsType(type, "Slider"))
            {
                Slider& slider = static_cast<Slider&>(element);
                slider.TrackColor = Palette.Border;
                slider.ThumbColor = Palette.Accent;
            }
            else if (IsType(type, "Label"))
            {
                // Label 自身通过 ApplyThemeForeground/Surface 钩子取色
            }
            else if (IsType(type, "StatusBar"))
            {
                // StatusBar 通过 ApplyThemeSurface 取底色与分隔线色
            }
            else if (IsType(type, "Separator"))
            {
                // Separator 通过 ApplyThemeSurface 取线色
            }
            else if (IsType(type, "ToggleButton"))
            {
                ToggleButton& toggle = static_cast<ToggleButton&>(element);
                toggle.Foreground = Palette.TextPrimary;
                toggle.NormalBackground = Palette.SurfaceAlt;
                toggle.HoverBackground = Palette.SurfaceHover;
                toggle.BorderBrush = Palette.Border;
                toggle.CornerRadius = 6;
            }
            else if (IsType(type, "ComboBox"))
            {
                ComboBox& combo = static_cast<ComboBox&>(element);
                combo.Background = Palette.SurfaceAlt;
                combo.Foreground = Palette.TextPrimary;
                combo.BorderBrush = Palette.Border;
                combo.DropDownBackground = Palette.Surface;
                combo.HoverColor = Palette.SurfaceHover;
                combo.SelectedBackground = Palette.Accent;
                combo.CornerRadius = 6;
                combo.Padding = UiThickness(6, 3, 6, 3);
            }
            else if (IsType(type, "ListBox"))
            {
                ListBox& list = static_cast<ListBox&>(element);
                list.Background = Palette.Surface;
                list.Foreground = Palette.TextPrimary;
                list.BorderBrush = Palette.Border;
                list.SelectionColor = Palette.Accent;
                list.HoverColor = Palette.SurfaceHover;
                list.ThumbColor = Palette.Border;
                list.CornerRadius = 6;
            }
            else if (IsType(type, "TabControl"))
            {
                TabControl& tabs = static_cast<TabControl&>(element);
                tabs.Background = Palette.Surface;
                tabs.BorderBrush = Palette.Border;
                tabs.BorderThickness = 1;
                tabs.CornerRadius = 6;
                tabs.TabBackground = Palette.SurfaceAlt;
                tabs.SelectedTabBackground = Palette.Surface;
                tabs.TabForeground = Palette.TextPrimary;
                tabs.TabAccent = Palette.Accent;
                tabs.TabCornerRadius = 6;
                tabs.TabHoverBackground = Palette.SurfaceHover;
                // TabItem 存放在标签集合里而不是普通子树，主题要显式遍历
                for (SizeType i = 0; i < tabs.TabCount(); ++i)
                {
                    TabItem* tab = tabs.GetTab(i);
                    if (tab != nullptr) { ApplyElement(*tab); }
                }
            }
            element.ApplyThemeForeground(Palette.TextPrimary);
            element.ApplyThemeAccent(Palette.Accent);
            element.ApplyThemeSurface(Palette.SurfaceAlt, Palette.Border,
                                      Palette.SurfaceHover);
        }

        /// <summary>类型名比较。</summary>
        [[nodiscard]] static bool IsType(const char* actual,
                                          const char* expected) noexcept
        {
            if (actual == nullptr)
            {
                return false;
            }
            SizeType index = 0;
            for (; actual[index] != '\0' && expected[index] != '\0'; ++index)
            {
                if (actual[index] != expected[index])
                {
                    return false;
                }
            }
            return actual[index] == '\0' && expected[index] == '\0';
        }

        /// <summary>颜色线性混合（weight 0..255 表示向 other 的权重）。</summary>
        [[nodiscard]] static Drawing::Color Blend(const Drawing::Color& base,
                                                   const Drawing::Color& other,
                                                   UInt32 weight) noexcept
        {
            const UInt32 inverse = 255u - (weight > 255u ? 255u : weight);
            const UInt32 w = weight > 255u ? 255u : weight;
            const auto mix = [inverse, w](UInt8 a, UInt8 b) -> UInt8
            {
                return static_cast<UInt8>(
                    (static_cast<UInt32>(a) * inverse
                     + static_cast<UInt32>(b) * w)
                    / 255u);
            };
            return Drawing::Color::FromArgb(mix(base.A, other.A),
                                            mix(base.R, other.R),
                                            mix(base.G, other.G),
                                            mix(base.B, other.B));
        }
    };

    /// <summary>设计令牌：把间距/圆角/字号从魔法数字变成语义刻度。</summary>
    struct ThemeTokens final
    {
        /// <summary>最小间距。</summary>
        Int32 SpaceExtraSmall = 2;
        /// <summary>小间距。</summary>
        Int32 SpaceSmall = 4;
        /// <summary>中间距。</summary>
        Int32 SpaceMedium = 8;
        /// <summary>大间距。</summary>
        Int32 SpaceLarge = 16;
        /// <summary>最大间距。</summary>
        Int32 SpaceExtraLarge = 24;
        /// <summary>小圆角。</summary>
        Int32 RadiusSmall = 4;
        /// <summary>中圆角。</summary>
        Int32 RadiusMedium = 8;
        /// <summary>大圆角。</summary>
        Int32 RadiusLarge = 14;
        /// <summary>标题字号（FontScale）。</summary>
        Int32 FontTitle = 2;
        /// <summary>主标题字号。</summary>
        Int32 FontHero = 3;

        /// <summary>按 0..4 取间距刻度（越界钳制）。</summary>
        /// <param name="level">刻度。</param>
        /// <returns>像素值。</returns>
        [[nodiscard]] Int32 Spacing(Int32 level) const noexcept
        {
            const Int32 clamped = level < 0 ? 0 : (level > 4 ? 4 : level);
            const Int32 values[5] = {SpaceExtraSmall, SpaceSmall, SpaceMedium,
                                     SpaceLarge, SpaceExtraLarge};
            return values[clamped];
        }

        /// <summary>按 0..2 取圆角刻度（越界钳制）。</summary>
        /// <param name="level">刻度。</param>
        /// <returns>半径。</returns>
        [[nodiscard]] Int32 Radius(Int32 level) const noexcept
        {
            const Int32 clamped = level < 0 ? 0 : (level > 2 ? 2 : level);
            const Int32 values[3] = {RadiusSmall, RadiusMedium, RadiusLarge};
            return values[clamped];
        }

        /// <summary>紧凑刻度：间距/圆角更小。</summary>
        [[nodiscard]] static ThemeTokens Compact() noexcept
        {
            ThemeTokens tokens;
            tokens.SpaceExtraSmall = 1;
            tokens.SpaceSmall = 3;
            tokens.SpaceMedium = 6;
            tokens.SpaceLarge = 12;
            tokens.SpaceExtraLarge = 18;
            tokens.RadiusSmall = 3;
            tokens.RadiusMedium = 6;
            tokens.RadiusLarge = 10;
            return tokens;
        }

        /// <summary>舒适刻度：间距/圆角更大。</summary>
        [[nodiscard]] static ThemeTokens Comfortable() noexcept
        {
            ThemeTokens tokens;
            tokens.SpaceExtraSmall = 3;
            tokens.SpaceSmall = 6;
            tokens.SpaceMedium = 12;
            tokens.SpaceLarge = 20;
            tokens.SpaceExtraLarge = 32;
            tokens.RadiusSmall = 6;
            tokens.RadiusMedium = 12;
            tokens.RadiusLarge = 18;
            return tokens;
        }
    };

    /// <summary>样式选择器；空字段表示不限制。</summary>
    struct StyleSelector final
    {
        /// <summary>类型名（如 Button）。</summary>
        String Type;
        /// <summary>StyleKey。</summary>
        String Key;
        /// <summary>元素 Name。</summary>
        String Name;
        /// <summary>样式类名（对应 UiElement::AddClass）。</summary>
        String Class;

        /// <summary>是否匹配元素。</summary>
        /// <param name="element">元素。</param>
        /// <returns>全部非空条件都满足时 true。</returns>
        [[nodiscard]] bool Matches(const UiElement& element) const
        {
            if (!Type.IsEmpty() && !Equals(element.GetTypeName(), Type.View()))
            {
                return false;
            }
            if (!Key.IsEmpty() && element.StyleKey != Key)
            {
                return false;
            }
            if (!Name.IsEmpty() && element.Name != Name)
            {
                return false;
            }
            if (!Class.IsEmpty() && !element.HasClass(Class.View()))
            {
                return false;
            }
            return true;
        }

        /// <summary>特异度：Key 4、Name/Class 2、Type 1。</summary>
        /// <returns>权重。</returns>
        [[nodiscard]] Int32 Specificity() const noexcept
        {
            Int32 weight = 0;
            if (!Key.IsEmpty()) { weight += 4; }
            if (!Name.IsEmpty()) { weight += 2; }
            if (!Class.IsEmpty()) { weight += 2; }
            if (!Type.IsEmpty()) { weight += 1; }
            return weight;
        }

    private:
        /// <summary>C 字符串比较。</summary>
        [[nodiscard]] static bool Equals(const char* left,
                                         const StringView& right) noexcept
        {
            if (left == nullptr)
            {
                return false;
            }
            SizeType index = 0;
            for (; left[index] != '\0' && index < right.Length(); ++index)
            {
                if (left[index] != right[index])
                {
                    return false;
                }
            }
            return left[index] == '\0' && index == right.Length();
        }
    };

    /// <summary>样式属性的类型化值（自定义风格属性用）。</summary>
    /// <remarks>
    /// 固定的 StyleSetters 字段覆盖不了用户自己的控件属性。这里提供一个轻量 variant：
    /// 用户为自定义控件注册属性名 + setter，样式表里就能像内置字段一样写这些属性。
    /// </remarks>
    struct GuiStyleValue final
    {
        /// <summary>值类型。</summary>
        enum class Kind : UInt8
        {
            /// <summary>空（不覆盖）。</summary>
            Empty,
            /// <summary>颜色。</summary>
            Color,
            /// <summary>整数。</summary>
            Int,
            /// <summary>浮点数。</summary>
            Float,
            /// <summary>布尔。</summary>
            Bool,
            /// <summary>文本。</summary>
            Text,
            /// <summary>四边厚度。</summary>
            Thickness
        };

        /// <summary>当前类型。</summary>
        Kind Type = Kind::Empty;
        /// <summary>颜色值。</summary>
        Drawing::Color ColorValue;
        /// <summary>整数值。</summary>
        Int32 IntValue = 0;
        /// <summary>浮点值。</summary>
        Float32 FloatValue = 0.0f;
        /// <summary>布尔值。</summary>
        bool BoolValue = false;
        /// <summary>文本值。</summary>
        String TextValue;
        /// <summary>厚度值。</summary>
        UiThickness ThicknessValue;

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return Type == Kind::Empty; }
        /// <summary>是否为颜色。</summary>
        [[nodiscard]] bool IsColor() const noexcept { return Type == Kind::Color; }
        /// <summary>是否为整数。</summary>
        [[nodiscard]] bool IsInt() const noexcept { return Type == Kind::Int; }
        /// <summary>是否为浮点数。</summary>
        [[nodiscard]] bool IsFloat() const noexcept { return Type == Kind::Float; }
        /// <summary>是否为布尔。</summary>
        [[nodiscard]] bool IsBool() const noexcept { return Type == Kind::Bool; }
        /// <summary>是否为文本。</summary>
        [[nodiscard]] bool IsText() const noexcept { return Type == Kind::Text; }
        /// <summary>是否为厚度。</summary>
        [[nodiscard]] bool IsThickness() const noexcept { return Type == Kind::Thickness; }

        /// <summary>构造颜色值。</summary>
        [[nodiscard]] static GuiStyleValue FromColor(const Drawing::Color& value)
        {
            GuiStyleValue result;
            result.Type = Kind::Color;
            result.ColorValue = value;
            return result;
        }
        /// <summary>构造整数值。</summary>
        [[nodiscard]] static GuiStyleValue FromInt(Int32 value)
        {
            GuiStyleValue result;
            result.Type = Kind::Int;
            result.IntValue = value;
            return result;
        }
        /// <summary>构造浮点值。</summary>
        [[nodiscard]] static GuiStyleValue FromFloat(Float32 value)
        {
            GuiStyleValue result;
            result.Type = Kind::Float;
            result.FloatValue = value;
            return result;
        }
        /// <summary>构造布尔值。</summary>
        [[nodiscard]] static GuiStyleValue FromBool(bool value)
        {
            GuiStyleValue result;
            result.Type = Kind::Bool;
            result.BoolValue = value;
            return result;
        }
        /// <summary>构造文本值。</summary>
        [[nodiscard]] static GuiStyleValue FromText(String value)
        {
            GuiStyleValue result;
            result.Type = Kind::Text;
            result.TextValue = std::move(value);
            return result;
        }
        /// <summary>构造厚度值。</summary>
        [[nodiscard]] static GuiStyleValue FromThickness(const UiThickness& value)
        {
            GuiStyleValue result;
            result.Type = Kind::Thickness;
            result.ThicknessValue = value;
            return result;
        }
    };

    /// <summary>
    /// 样式属性注册表：把「属性名」映射到「如何写到控件上」。
    /// </summary>
    /// <remarks>
    /// 这是自定义风格的关键扩展点：用户控件只需注册一次属性名与 setter，
    /// 之后样式表、ResourceDictionary 与触发器都能按同一个名字写这个属性。
    /// 内置属性（Opacity / CornerRadius / ZIndex 等）在首次使用时自动注册。
    /// </remarks>
    class GuiStylePropertyRegistry
    {
    public:
        /// <summary>属性 setter。</summary>
        using Setter = std::function<void(UiElement&, const GuiStyleValue&)>;

        /// <summary>注册或替换一个属性。</summary>
        /// <param name="name">属性名（区分大小写）。</param>
        /// <param name="setter">写入回调。</param>
        /// <returns>成功返回 true。</returns>
        static bool Register(const String& name, Setter setter)
        {
            if (name.IsEmpty() || setter == nullptr) { return false; }
            EnsureBuiltins();
            // 「注册或替换」必须覆盖旧 setter
            properties().InsertOrAssign(name, std::move(setter));
            return true;
        }

        /// <summary>注销属性。</summary>
        /// <param name="name">属性名。</param>
        /// <returns>原本存在返回 true。</returns>
        static bool Unregister(const String& name)
        {
            EnsureBuiltins();
            return properties().Remove(name);
        }

        /// <summary>是否已注册。</summary>
        /// <param name="name">属性名。</param>
        /// <returns>已注册返回 true。</returns>
        [[nodiscard]] static bool IsRegistered(const String& name)
        {
            EnsureBuiltins();
            return properties().TryGetValue(name) != nullptr;
        }

        /// <summary>已注册属性数量（含内置）。</summary>
        [[nodiscard]] static SizeType Count()
        {
            EnsureBuiltins();
            return properties().Count();
        }

        /// <summary>把属性值写到元素上；未注册或空值忽略。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="element">目标元素。</param>
        /// <param name="value">值。</param>
        /// <returns>成功写入返回 true。</returns>
        static bool Apply(const String& name, UiElement& element, const GuiStyleValue& value)
        {
            if (name.IsEmpty() || value.IsEmpty()) { return false; }
            EnsureBuiltins();
            Setter* setter = properties().TryGetValue(name);
            if (setter == nullptr || *setter == nullptr) { return false; }
            (*setter)(element, value);
            return true;
        }

    private:
        /// <summary>注册表（函数内静态，避免跨 TU 初始化顺序问题）。</summary>
        [[nodiscard]] static Collections::Dictionary<String, Setter>& properties()
        {
            static Collections::Dictionary<String, Setter> table;
            return table;
        }

        /// <summary>注册一批内置属性。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="setter">写入回调。</param>
        static void Builtin(const char* name, Setter setter)
        {
            properties().Insert(String(name), std::move(setter));
        }

        /// <summary>首次使用时注册内置属性映射。</summary>
        static void EnsureBuiltins()
        {
            static bool ready = false;
            if (ready) { return; }
            ready = true;
            Builtin("Opacity", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsFloat()) { e.SetOpacity(v.FloatValue); }
            });
            Builtin("CornerRadius", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.CornerRadius = v.IntValue; }
            });
            Builtin("BorderThickness", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.BorderThickness = v.IntValue; }
            });
            Builtin("ZIndex", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.ZIndex = v.IntValue; }
            });
            Builtin("FocusVisualColor", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsColor()) { e.FocusVisualColor = v.ColorValue; }
            });
            Builtin("FocusVisualInset", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.FocusVisualInset = v.IntValue; }
            });
            Builtin("ShowFocusVisual", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsBool()) { e.ShowFocusVisual = v.BoolValue; }
            });
            Builtin("ClipToBounds", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsBool()) { e.ClipToBounds = v.BoolValue; }
            });
            Builtin("ShadowOffsetX", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.ShadowOffsetX = v.IntValue; }
            });
            Builtin("ShadowOffsetY", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.ShadowOffsetY = v.IntValue; }
            });
            Builtin("ShadowRadius", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.ShadowRadius = v.IntValue; }
            });
            Builtin("MinWidth", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.MinWidth = v.IntValue; e.InvalidateMeasure(); }
            });
            Builtin("MinHeight", [](UiElement& e, const GuiStyleValue& v)
            {
                if (v.IsInt()) { e.MinHeight = v.IntValue; e.InvalidateMeasure(); }
            });
        }
    };

    /// <summary>一组可选样式字段；Empty/负值表示不覆盖。</summary>
    struct StyleSetters final
    {
        /// <summary>背景。</summary>
        Drawing::Color Background = Drawing::Color::Empty;
        /// <summary>渐变顶部。</summary>
        Drawing::Color GradientTop = Drawing::Color::Empty;
        /// <summary>渐变底部。</summary>
        Drawing::Color GradientBottom = Drawing::Color::Empty;
        /// <summary>边框色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::Empty;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Empty;
        /// <summary>阴影色。</summary>
        Drawing::Color ShadowColor = Drawing::Color::Empty;
        /// <summary>按钮常态背景。</summary>
        Drawing::Color NormalBackground = Drawing::Color::Empty;
        /// <summary>按钮悬停背景。</summary>
        Drawing::Color HoverBackground = Drawing::Color::Empty;
        /// <summary>按钮按下背景。</summary>
        Drawing::Color PressedBackground = Drawing::Color::Empty;
        /// <summary>按钮边框。</summary>
        Drawing::Color ButtonBorder = Drawing::Color::Empty;
        /// <summary>滑杆轨道。</summary>
        Drawing::Color TrackColor = Drawing::Color::Empty;
        /// <summary>滑杆滑块。</summary>
        Drawing::Color ThumbColor = Drawing::Color::Empty;
        /// <summary>折线/图标描边色。</summary>
        Drawing::Color StrokeColor = Drawing::Color::Empty;
        /// <summary>柱状图柱色。</summary>
        Drawing::Color ChartBarColor = Drawing::Color::Empty;
        /// <summary>进度条填充。</summary>
        Drawing::Color FillColor = Drawing::Color::Empty;
        /// <summary>边框厚度（-1 = 不覆盖）。</summary>
        Int32 BorderThickness = -1;
        /// <summary>圆角半径（-1 = 不覆盖）。</summary>
        Int32 CornerRadius = -1;
        /// <summary>字体缩放（0 = 不覆盖）。</summary>
        Int32 FontScale = 0;
        /// <summary>是否有内边距覆盖。</summary>
        bool HasPadding = false;
        /// <summary>内边距。</summary>
        UiThickness Padding;
        /// <summary>是否有宽度覆盖。</summary>
        bool HasWidth = false;
        /// <summary>宽度。</summary>
        Int32 Width = 0;
        /// <summary>是否有高度覆盖。</summary>
        bool HasHeight = false;
        /// <summary>高度。</summary>
        Int32 Height = 0;
        /// <summary>是否有外边距覆盖。</summary>
        bool HasMargin = false;
        /// <summary>外边距。</summary>
        UiThickness Margin;
        /// <summary>是否有最小宽度覆盖。</summary>
        bool HasMinWidth = false;
        /// <summary>最小宽度。</summary>
        Int32 MinWidth = 0;
        /// <summary>是否有最小高度覆盖。</summary>
        bool HasMinHeight = false;
        /// <summary>最小高度。</summary>
        Int32 MinHeight = 0;
        /// <summary>是否有水平对齐覆盖。</summary>
        bool HasHorizontalAlignment = false;
        /// <summary>水平对齐。</summary>
        UiHorizontalAlignment HorizontalAlignment = UiHorizontalAlignment::Stretch;
        /// <summary>是否有垂直对齐覆盖。</summary>
        bool HasVerticalAlignment = false;
        /// <summary>垂直对齐。</summary>
        UiVerticalAlignment VerticalAlignment = UiVerticalAlignment::Stretch;
        /// <summary>自定义命名属性（按注册顺序应用）。</summary>
        std::vector<std::pair<String, GuiStyleValue>> CustomProperties;

        /// <summary>设置自定义样式属性（同名覆盖）。</summary>
        /// <param name="name">已注册的属性名。</param>
        /// <param name="value">属性值。</param>
        /// <returns>成功返回 true；空名或空值返回 false。</returns>
        bool SetProperty(const String& name, const GuiStyleValue& value)
        {
            if (name.IsEmpty() || value.IsEmpty()) { return false; }
            for (auto& item : CustomProperties)
            {
                if (item.first == name)
                {
                    item.second = value;
                    return false;      // 覆盖已有值，但不是新增
                }
            }
            CustomProperties.emplace_back(name, value);
            return true;
        }

        /// <summary>取自定义样式属性。</summary>
        /// <param name="name">属性名。</param>
        /// <param name="output">值。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool GetProperty(const String& name, GuiStyleValue& output) const
        {
            for (const auto& item : CustomProperties)
            {
                if (item.first == name) { output = item.second; return true; }
            }
            return false;
        }

        /// <summary>是否有某个自定义属性。</summary>
        /// <param name="name">属性名。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool HasProperty(const String& name) const noexcept
        {
            for (const auto& item : CustomProperties)
            {
                if (item.first == name) { return true; }
            }
            return false;
        }

        /// <summary>把本样式写过的字段恢复为中性默认值。</summary>
        /// <param name="element">目标元素。</param>
        /// <remarks>
        /// 换肤（暗↔亮切样式集）时，只套新样式会留下旧样式写过的字段。
        /// 这里只重置「本样式确实会写」的字段，不碰调用方自己设的颜色，
        /// 再由新主题与新样式覆盖，得到确定的外观。
        /// 自定义命名属性无法反推默认值，不在此处理。
        /// </remarks>
        void ApplyNeutral(UiElement& element) const
        {
            if (!Background.IsEmpty()) { element.Background = Drawing::Color(); }
            if (!GradientTop.IsEmpty() || !GradientBottom.IsEmpty())
            {
                element.GradientTop = Drawing::Color();
                element.GradientBottom = Drawing::Color();
            }
            if (!BorderBrush.IsEmpty()) { element.BorderBrush = Drawing::Color(); }
            if (BorderThickness >= 0) { element.BorderThickness = 1; }
            if (CornerRadius >= 0) { element.CornerRadius = 0; }
            if (!ShadowColor.IsEmpty()) { element.ShadowColor = Drawing::Color(); }
            if (HasPadding) { element.Padding = UiThickness(); }
            if (HasWidth) { element.DesiredWidth = -1; }
            if (HasHeight) { element.DesiredHeight = -1; }
            if (HasMargin) { element.Margin = UiThickness(); }
            if (HasMinWidth) { element.MinWidth = 0; }
            if (HasMinHeight) { element.MinHeight = 0; }
            if (HasHorizontalAlignment)
            {
                element.HorizontalAlignment = UiHorizontalAlignment::Stretch;
            }
            if (HasVerticalAlignment) { element.VerticalAlignment = UiVerticalAlignment::Stretch; }
            if (!Foreground.IsEmpty()) { (void)GuiColorApply::Foreground(element, Drawing::Color()); }
            if (FontScale > 0) { element.ApplyThemeFontScale(1); }
        }

        /// <summary>把显式字段写入元素。</summary>
        /// <param name="element">目标元素。</param>
        void ApplyTo(UiElement& element) const
        {
            bool layoutChanged = false;
            if (!Background.IsEmpty())
            {
                element.Background = Background;
                if (Foreground.IsEmpty())
                {
                    (void)GuiColorApply::Foreground(
                        element, GuiColorContrast::BestForeground(Background));
                }
            }
            if (!GradientTop.IsEmpty() || !GradientBottom.IsEmpty())
            {
                element.GradientTop = GradientTop;
                element.GradientBottom = GradientBottom;
            }
            if (!BorderBrush.IsEmpty()) { element.BorderBrush = BorderBrush; }
            if (BorderThickness >= 0) { element.BorderThickness = BorderThickness; }
            if (CornerRadius >= 0) { element.CornerRadius = CornerRadius; }
            if (!ShadowColor.IsEmpty())
            {
                element.ShadowColor = ShadowColor;
            }
            if (HasPadding)
            {
                element.Padding = Padding;
                layoutChanged = true;
            }
            if (HasWidth)
            {
                element.DesiredWidth = Width;
                layoutChanged = true;
            }
            if (HasHeight)
            {
                element.DesiredHeight = Height;
                layoutChanged = true;
            }
            if (HasMargin)
            {
                element.Margin = Margin;
                layoutChanged = true;
            }
            if (HasMinWidth)
            {
                element.MinWidth = MinWidth;
                layoutChanged = true;
            }
            if (HasMinHeight)
            {
                element.MinHeight = MinHeight;
                layoutChanged = true;
            }
            if (HasHorizontalAlignment)
            {
                element.HorizontalAlignment = HorizontalAlignment;
                layoutChanged = true;
            }
            if (HasVerticalAlignment)
            {
                element.VerticalAlignment = VerticalAlignment;
                layoutChanged = true;
            }
            if (!Foreground.IsEmpty())
            {
                ApplyForeground(element, Foreground);
                (void)GuiColorApply::Foreground(element, Foreground);
            }
            if (FontScale > 0)
            {
                ApplyFontScale(element, FontScale);
                element.ApplyThemeFontScale(FontScale);
            }
            if (!StrokeColor.IsEmpty() || !ChartBarColor.IsEmpty())
            {
                const Drawing::Color accent = !StrokeColor.IsEmpty()
                                                  ? StrokeColor
                                                  : ChartBarColor;
                element.ApplyThemeAccent(accent);
            }
            // 自定义命名属性最后应用：可以覆盖前面固定字段（WPF 里后写者生效）
            for (const auto& item : CustomProperties)
            {
                (void)GuiStylePropertyRegistry::Apply(item.first, element, item.second);
            }
            if (IsType(element, "Button"))
            {
                Button& button = static_cast<Button&>(element);
                if (!NormalBackground.IsEmpty())
                {
                    button.NormalBackground = NormalBackground;
                    button.Background = NormalBackground;
                }
                if (!HoverBackground.IsEmpty())
                {
                    button.HoverBackground = HoverBackground;
                }
                if (!PressedBackground.IsEmpty())
                {
                    button.PressedBackground = PressedBackground;
                }
                if (!ButtonBorder.IsEmpty())
                {
                    button.ButtonBorder = ButtonBorder;
                    button.BorderBrush = ButtonBorder;
                }
            }
            else if (IsType(element, "Slider"))
            {
                Slider& slider = static_cast<Slider&>(element);
                if (!TrackColor.IsEmpty()) { slider.TrackColor = TrackColor; }
                if (!ThumbColor.IsEmpty()) { slider.ThumbColor = ThumbColor; }
            }
            else if (IsType(element, "ProgressBar"))
            {
                ProgressBar& progress = static_cast<ProgressBar&>(element);
                if (!TrackColor.IsEmpty()) { progress.TrackColor = TrackColor; }
                if (!FillColor.IsEmpty()) { progress.Fill = FillColor; }
            }
            else if (IsType(element, "ToggleButton"))
            {
                ToggleButton& toggle = static_cast<ToggleButton&>(element);
                if (!NormalBackground.IsEmpty())
                {
                    toggle.NormalBackground = NormalBackground;
                }
                if (!HoverBackground.IsEmpty())
                {
                    toggle.HoverBackground = HoverBackground;
                }
            }
            if (layoutChanged)
            {
                element.InvalidateMeasure();
            }
        }

    private:
        /// <summary>类型名比较。</summary>
        [[nodiscard]] static bool IsType(const UiElement& element,
                                          const char* expected) noexcept
        {
            const char* actual = element.GetTypeName();
            if (actual == nullptr)
            {
                return false;
            }
            SizeType index = 0;
            for (; actual[index] != '\0' && expected[index] != '\0'; ++index)
            {
                if (actual[index] != expected[index])
                {
                    return false;
                }
            }
            return actual[index] == '\0' && expected[index] == '\0';
        }

        /// <summary>应用前景色到已知控件。</summary>
        static void ApplyForeground(UiElement& element,
                                    const Drawing::Color& color)
        {
            if (element.AsTextBlock() != nullptr)
            {
                static_cast<TextBlock&>(element).Foreground = color;
            }
            else if (element.AsButton() != nullptr)
            {
                static_cast<Button&>(element).Foreground = color;
            }
            else if (element.AsTextBox() != nullptr)
            {
                static_cast<TextBox&>(element).Foreground = color;
            }
            else if (element.AsCheckBox() != nullptr)
            {
                static_cast<CheckBox&>(element).Foreground = color;
            }
            else if (element.AsRadioButton() != nullptr)
            {
                static_cast<RadioButton&>(element).Foreground = color;
            }
            else if (IsType(element, "ToggleButton"))
            {
                static_cast<ToggleButton&>(element).Foreground = color;
            }
        }

        /// <summary>应用字体缩放。</summary>
        static void ApplyFontScale(UiElement& element, Int32 scale)
        {
            if (element.AsTextBlock() != nullptr)
            {
                static_cast<TextBlock&>(element).FontScale = scale;
            }
            else if (element.AsButton() != nullptr)
            {
                static_cast<Button&>(element).FontScale = scale;
            }
            else if (IsType(element, "ToggleButton"))
            {
                static_cast<ToggleButton&>(element).FontScale = scale;
            }
        }
    };

    /// <summary>主题预设。</summary>
    enum class GuiThemePreset : UInt8
    {
        /// <summary>经典灰阶（默认）。</summary>
        Classic,
        /// <summary>Fluent / WinUI 调色板。</summary>
        Fluent
    };

    /// <summary>主题管理器：持有当前主题，切换时通知订阅者并可重新应用到元素树。</summary>
    class ThemeController final
    {
    public:
        /// <summary>主题变化订阅令牌。</summary>
        using Token = DelegateList<void(ThemeController&)>::Token;

        /// <summary>构造：默认暗色主题。</summary>
        ThemeController() = default;

        /// <summary>以指定主题构造。</summary>
        /// <param name="theme">初始主题。</param>
        /// <param name="dark">是否视为暗色主题。</param>
        explicit ThemeController(const GuiTheme& theme, bool dark = true)
            : current(theme)
            , isDark(dark)
        {
        }

        /// <summary>当前主题。</summary>
        [[nodiscard]] const GuiTheme& Current() const noexcept { return current; }

        /// <summary>当前是否为暗色主题。</summary>
        [[nodiscard]] bool IsDarkTheme() const noexcept { return isDark; }

        /// <summary>当前预设（Classic / Fluent）。</summary>
        [[nodiscard]] GuiThemePreset Preset() const noexcept { return preset; }

        /// <summary>按预设与明暗切换主题（Fluent 用 WinUI 调色板）。</summary>
        /// <param name="value">预设。</param>
        /// <param name="dark">true 用暗色。</param>
        void SetPreset(GuiThemePreset value, bool dark)
        {
            if (preset == value && isDark == dark) { return; }
            preset = value;
            isDark = dark;
            current = value == GuiThemePreset::Fluent
                          ? (dark ? GuiTheme::FluentDark() : GuiTheme::FluentLight())
                          : (dark ? GuiTheme::Dark() : GuiTheme::Light());
            (void)handlers.Invoke(*this);
        }

        /// <summary>订阅主题变化；返回令牌可移除。</summary>
        /// <param name="handler">回调。</param>
        /// <returns>订阅令牌。</returns>
        Token AddThemeChangedHandler(const Delegate<void(ThemeController&)>& handler)
        {
            return handlers.Add(handler);
        }

        /// <summary>移除主题变化订阅。</summary>
        /// <param name="token">订阅令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveThemeChangedHandler(Token token) { return handlers.Remove(token); }

        /// <summary>替换主题并通知订阅者。</summary>
        /// <param name="theme">新主题。</param>
        /// <param name="dark">是否视为暗色主题。</param>
        void SetTheme(const GuiTheme& theme, bool dark = false)
        {
            current = theme;
            isDark = dark;
            (void)handlers.Invoke(*this);
        }

        /// <summary>切换暗色/亮色主题（相同状态不重复通知）。</summary>
        /// <param name="dark">true 使用暗色。</param>
        void SetDark(bool dark)
        {
            if (isDark == dark) { return; }
            current = preset == GuiThemePreset::Fluent
                          ? (dark ? GuiTheme::FluentDark() : GuiTheme::FluentLight())
                          : (dark ? GuiTheme::Dark() : GuiTheme::Light());
            isDark = dark;
            (void)handlers.Invoke(*this);
        }

        /// <summary>在暗色与亮色之间切换。</summary>
        void ToggleDarkLight() { SetDark(!isDark); }

        /// <summary>替换强调色并派生悬停/按下色。</summary>
        /// <param name="accent">新强调色。</param>
        void SetAccentColor(const Drawing::Color& accent)
        {
            current.Palette.Accent = accent;
            current.Palette.AccentHover = MixColor(accent, Drawing::Color::White, 48);
            current.Palette.AccentPressed = MixColor(accent, Drawing::Color::Black, 48);
            (void)handlers.Invoke(*this);
        }

        /// <summary>把当前主题应用到元素树。</summary>
        /// <param name="root">根元素。</param>
        void ApplyTo(UiElement& root) const { current.Apply(root); }

    private:
        /// <summary>颜色线性混合（weight 0..255 表示向 other 的权重）。</summary>
        [[nodiscard]] static Drawing::Color MixColor(const Drawing::Color& base,
                                                     const Drawing::Color& other,
                                                     UInt32 weight) noexcept
        {
            const UInt32 w = weight > 255u ? 255u : weight;
            const UInt32 inverse = 255u - w;
            const auto mix = [inverse, w](UInt8 a, UInt8 b) -> UInt8
            {
                return static_cast<UInt8>(
                    (static_cast<UInt32>(a) * inverse + static_cast<UInt32>(b) * w) / 255u);
            };
            return Drawing::Color::FromArgb(mix(base.A, other.A), mix(base.R, other.R),
                                            mix(base.G, other.G), mix(base.B, other.B));
        }

        /// <summary>当前主题。</summary>
        GuiTheme current = GuiTheme::Dark();
        /// <summary>当前主题是否为暗色。</summary>
        bool isDark = true;
        /// <summary>当前预设。</summary>
        GuiThemePreset preset = GuiThemePreset::Classic;
        /// <summary>主题变化订阅者。</summary>
        DelegateList<void(ThemeController&)> handlers;
    };

    /// <summary>一条样式规则。</summary>
    struct StyleRule final
    {
        /// <summary>规则名（供 BasedOn 引用；可为空）。</summary>
        String Name;
        /// <summary>基础规则名（对应 WPF 的 Style.BasedOn；可为空）。</summary>
        String BasedOn;
        /// <summary>选择器。</summary>
        StyleSelector Selector;
        /// <summary>样式字段。</summary>
        StyleSetters Setters;
    };

    /// <summary>样式表：递归匹配并应用规则。</summary>
    class StyleSheet final
    {
    public:
        /// <summary>添加规则。</summary>
        /// <param name="rule">规则。</param>
        void Add(StyleRule rule)
        {
            rules.push_back(std::move(rule));
        }

        /// <summary>清空规则。</summary>
        void Clear() noexcept { rules.clear(); }

        /// <summary>规则数量。</summary>
        /// <returns>数量。</returns>
        [[nodiscard]] SizeType RuleCount() const noexcept { return rules.size(); }

        /// <summary>递归把本样式表写过的字段恢复为中性值。</summary>
        /// <param name="root">根元素。</param>
        void ApplyNeutral(UiElement& root) const
        {
            NeutralElement(root);
            for (SizeType index = 0; index < root.ChildCount(); ++index)
            {
                NeutralTree(*root.GetChildAt(index));
            }
        }

        /// <summary>递归应用样式表。</summary>
        /// <param name="root">根元素。</param>
        void Apply(UiElement& root) const
        {
            ApplyElement(root);
            for (SizeType index = 0; index < root.ChildCount(); ++index)
            {
                Apply(*root.GetChildAt(index));
            }
        }

    private:
        /// <summary>递归恢复中性字段。</summary>
        void NeutralTree(UiElement& element) const
        {
            NeutralElement(element);
            for (SizeType index = 0; index < element.ChildCount(); ++index)
            {
                NeutralTree(*element.GetChildAt(index));
            }
        }

        /// <summary>对单个元素按特异度升序恢复匹配规则写过的字段。</summary>
        void NeutralElement(UiElement& element) const
        {
            std::vector<std::pair<Int32, SizeType>> matches;
            const SizeType rulesSize = rules.size();
            for (SizeType index = 0; index < rulesSize; ++index)
            {
                if (rules[index].Selector.Matches(element))
                {
                    matches.emplace_back(rules[index].Selector.Specificity(), index);
                }
            }
            std::sort(matches.begin(), matches.end(),
                      [](const auto& left, const auto& right)
                      {
                          if (left.first != right.first) { return left.first < right.first; }
                          return left.second < right.second;
                      });
            for (const auto& match : matches)
            {
                rules[match.second].Setters.ApplyNeutral(element);
            }
        }

        /// <summary>对单个元素按特异度升序应用匹配规则。</summary>
        void ApplyElement(UiElement& element) const
        {
            std::vector<std::pair<Int32, SizeType>> matches;
            const SizeType rulesSize = rules.size();
            for (SizeType index = 0; index < rulesSize; ++index)
            {
                if (rules[index].Selector.Matches(element))
                {
                    matches.emplace_back(rules[index].Selector.Specificity(),
                                         index);
                }
            }
            std::sort(matches.begin(), matches.end(),
                      [](const auto& left, const auto& right)
                      {
                          if (left.first != right.first)
                          {
                              return left.first < right.first;
                          }
                          return left.second < right.second;
                      });
            for (const auto& match : matches)
            {
                ApplyRuleWithBase(match.second, element, 0);
            }
        }

        /// <summary>应用一条规则：先递归应用 BasedOn 链，再写自身字段。</summary>
        /// <param name="index">规则下标。</param>
        /// <param name="element">目标元素。</param>
        /// <param name="depth">递归深度（防止 BasedOn 成环）。</param>
        void ApplyRuleWithBase(SizeType index, UiElement& element, Int32 depth) const
        {
            if (index >= rules.size() || depth > 16) { return; }
            const StyleRule& rule = rules[index];
            if (!rule.BasedOn.IsEmpty())
            {
                for (SizeType baseIndex = 0; baseIndex < rules.size(); ++baseIndex)
                {
                    if (rules[baseIndex].Name == rule.BasedOn)
                    {
                        ApplyRuleWithBase(baseIndex, element, depth + 1);
                        break;
                    }
                }
            }
            rule.Setters.ApplyTo(element);
        }

        /// <summary>规则列表。</summary>
        std::vector<StyleRule> rules;
    };
    /// <summary>亮/暗两套样式，跟随主题自动切换。</summary>
    /// <remarks>
    /// 换肤时只套新样式会留下旧样式写过的字段：这里每次切换都先按当前主题
    /// 重置默认外观，再套对应的一套 StyleSheet，保证暗→亮→暗 来回切换不残留。
    /// 根元素指针由调用方保证生命周期。
    /// </remarks>
    class ThemeStyleSet final
    {
    public:
        /// <summary>主题变化订阅令牌。</summary>
        using Token = DelegateList<void(ThemeStyleSet&, bool dark)>::Token;

        /// <summary>亮色样式表。</summary>
        StyleSheet LightStyles;
        /// <summary>暗色样式表。</summary>
        StyleSheet DarkStyles;

        /// <summary>按明暗取样式表。</summary>
        /// <param name="dark">true 取暗色。</param>
        /// <returns>样式表引用。</returns>
        [[nodiscard]] StyleSheet& For(bool dark) noexcept
        {
            return dark ? DarkStyles : LightStyles;
        }

        /// <summary>按明暗取样式表（只读）。</summary>
        [[nodiscard]] const StyleSheet& For(bool dark) const noexcept
        {
            return dark ? DarkStyles : LightStyles;
        }

        /// <summary>向指定一侧追加一条规则。</summary>
        /// <param name="dark">true 加到暗色。</param>
        /// <param name="rule">规则。</param>
        void AddRule(bool dark, StyleRule rule)
        {
            For(dark).Add(std::move(rule));
        }

        /// <summary>两套规则总数。</summary>
        [[nodiscard]] SizeType RuleCount() const noexcept
        {
            return LightStyles.RuleCount() + DarkStyles.RuleCount();
        }

        /// <summary>清空两套样式。</summary>
        void Clear() noexcept
        {
            LightStyles.Clear();
            DarkStyles.Clear();
        }

        /// <summary>应用当前主题 + 对应样式到元素树（不订阅）。</summary>
        /// <param name="controller">主题控制器。</param>
        /// <param name="root">根元素。</param>
        void Apply(const ThemeController& controller, UiElement& root) const
        {
            const bool dark = controller.IsDarkTheme();
            if (lastAppliedValid && lastAppliedDark != dark)
            {
                // 先把上一套样式写过的字段恢复中性，再套新主题与新样式
                For(lastAppliedDark).ApplyNeutral(root);
            }
            controller.Current().Apply(root);
            For(dark).Apply(root);
            lastAppliedValid = true;
            lastAppliedDark = dark;
        }

        /// <summary>订阅主题变化并立即应用一次。</summary>
        /// <param name="controller">主题控制器。</param>
        /// <param name="root">根元素（生命周期须长于订阅）。</param>
        /// <returns>订阅令牌。</returns>
        Token Bind(ThemeController& controller, UiElement& root)
        {
            Apply(controller, root);
            boundRoot = &root;
            return controller.AddThemeChangedHandler(
                [this](ThemeController& changed)
                {
                    if (boundRoot == nullptr) { return; }
                    Apply(changed, *boundRoot);
                    (void)handlers.Invoke(*this, changed.IsDarkTheme());
                });
        }

        /// <summary>订阅「样式已随主题重新应用」。</summary>
        /// <param name="handler">回调（第二参数为当前是否暗色）。</param>
        /// <returns>令牌。</returns>
        Token AddAppliedHandler(const Delegate<void(ThemeStyleSet&, bool)>& handler)
        {
            return handlers.Add(handler);
        }

        /// <summary>移除「重新应用」订阅。</summary>
        bool RemoveAppliedHandler(Token token) { return handlers.Remove(token); }

        /// <summary>解绑根元素（不解除主题订阅，只让回调不再作用于它）。</summary>
        void Unbind() noexcept { boundRoot = nullptr; }

    private:
        UiElement* boundRoot = nullptr;
        /// <summary>上次应用的明暗与是否已应用过。</summary>
        mutable bool lastAppliedDark = false;
        mutable bool lastAppliedValid = false;
        DelegateList<void(ThemeStyleSet&, bool)> handlers;
    };

}  // namespace ASL::Gui

// 主题派生、过渡动画与命名主题管理依赖本头的 GuiTheme/StyleSheet。
// 放在本头末尾：既让 Gui.h 聚合带出，也保证两个头都能独立包含。
#include "GuiThemingMore.h"

#endif  // ASL_GUI_THEMES_H
