#pragma once
#ifndef ASL_GUI_WIDGETS_H
#define ASL_GUI_WIDGETS_H

// ============================================================================
//  ASL/Gui/GuiWidgets.h
//  WPF 风格轻量部件：矢量图标、徽章、头像、评分、标签片、分裂/下拉按钮
//
//  背景
//  --------------------------------------------------------------------------
//  这些部件只依赖 UiElement 与 RenderContext：
//    * Icon   —— 用线段/矩形绘制常用图标（勾选、箭头、加号、搜索、铃铛、
//                用户、网格、设置），支持前景色与线宽；
//    * Badge  —— 圆角标签（背景/前景/内边距/字体缩放），用于状态与计数；
//    * Avatar —— 圆形头像（首字母 + 填充色 + 文字色 + 可选描边）；
//    * Rating —— 星级评分（悬停预览、点击/键盘改值、可选清零与数值文本）；
//    * Chip   —— 可关闭标签片（选中态、关闭按钮、Clicked/Closed 回调）；
//    * IconButton     —— 图标按钮（正方形、图标着色、沿用按钮点击与键盘）；
//    * SplitButton    —— 主操作 + 右侧箭头下拉菜单；
//    * DropdownButton —— 整块按钮展开下拉，选中项作为按钮文本；
//    * TagEditor      —— 标签输入框（回车/逗号提交、退格删除、自动折行）。
//  九者都参与主题与样式表：GetTypeName 分别为 Icon/Badge/Avatar/Rating/Chip/
//  IconButton/SplitButton/DropdownButton/TagEditor。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 图标在自身矩形内留 3 像素安全边距，尺寸过小时按中心裁剪绘制；
//  * Badge 期望尺寸 = 文本尺寸 + 内边距；圆角默认 10；
//  * Avatar 以短边为直径，首字母居中；未提供文字时只画圆；
//  * Rating 的星数下限 1、星尺寸下限 6；只读时不响应鼠标与键盘；
//  * Chip 关闭后置 Collapsed 并只回调一次 Closed，Reopen 可恢复；
//  * IconButton 的 Text 不参与测量，图标前景色随禁用态变灰；
//  * 两个下拉部件的浮层自绘在按钮下方，不参与父容器布局；点击浮层外关闭。
// ============================================================================

#include "Gui.h"

#include <cmath>
#include <string>
#include <vector>

namespace ASL::Gui
{
    /// <summary>内置矢量图标种类。</summary>
    enum class GuiIconKind : UInt8
    {
        /// <summary>勾选。</summary>
        Check,
        /// <summary>右箭头。</summary>
        ChevronRight,
        /// <summary>下箭头。</summary>
        ChevronDown,
        /// <summary>上箭头。</summary>
        ChevronUp,
        /// <summary>左箭头。</summary>
        ChevronLeft,
        /// <summary>加号。</summary>
        Plus,
        /// <summary>减号。</summary>
        Minus,
        /// <summary>关闭叉。</summary>
        Close,
        /// <summary>五角星（Filled 决定空心/实心）。</summary>
        Star,
        /// <summary>信息。</summary>
        Info,
        /// <summary>警告。</summary>
        Warning,
        /// <summary>播放三角形。</summary>
        Play,
        /// <summary>暂停双竖条。</summary>
        Pause,
        /// <summary>刷新。</summary>
        Refresh,
        /// <summary>下载。</summary>
        Download,
        /// <summary>上传。</summary>
        Upload,
        /// <summary>主页。</summary>
        Home,
        /// <summary>汉堡菜单。</summary>
        Menu,
        /// <summary>搜索。</summary>
        Search,
        /// <summary>铃铛。</summary>
        Bell,
        /// <summary>用户。</summary>
        User,
        /// <summary>九宫格。</summary>
        Grid,
        /// <summary>设置（齿轮近似）。</summary>
        Settings
    };

    /// <summary>矢量图标。</summary>
    class Icon final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Icon"; }

        /// <summary>图标种类。</summary>
        GuiIconKind Kind = GuiIconKind::Check;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>线宽。</summary>
        Int32 Thickness = 2;
        /// <summary>实心绘制（目前用于 Star；其余图标忽略）。</summary>
        bool Filled = false;

        /// <summary>构造 <c>Icon</c>：按参数初始化实例。</summary>
        Icon()
        {
            DesiredWidth = 16;
            DesiredHeight = 16;
        }

        /// <summary>主题前景色。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>测量：固定 16×16 + 内边距。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(16 + Padding.Horizontal(), 16 + Padding.Vertical());
        }

        /// <summary>渲染图标。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            RenderGlyph(context, finalRect);
        }

        /// <summary>在指定矩形内绘制图标（供其它部件复用，不依赖元素树）。</summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="rect">目标矩形。</param>
        void RenderGlyph(RenderContext& context, const UiRect& rect) const
        {
            const Int32 size = (rect.Width < rect.Height)
                                   ? rect.Width
                                   : rect.Height;
            if (size < 6)
            {
                return;
            }
            const Int32 left = rect.X + (rect.Width - size) / 2;
            const Int32 top = rect.Y + (rect.Height - size) / 2;
            const Int32 unit = size / 16 > 0 ? size / 16 : 1;
            auto line = [&](Int32 x0, Int32 y0, Int32 x1, Int32 y1)
            {
                const Int32 px0 = left + x0 * unit;
                const Int32 py0 = top + y0 * unit;
                const Int32 px1 = left + x1 * unit;
                const Int32 py1 = top + y1 * unit;
                for (Int32 offset = 0; offset < Thickness; ++offset)
                {
                    context.DrawLine(px0 + offset, py0, px1 + offset, py1,
                                     Foreground);
                    context.DrawLine(px0, py0 + offset, px1, py1 + offset,
                                     Foreground);
                }
            };
            switch (Kind)
            {
                case GuiIconKind::Check:
                    line(3, 8, 6, 11);
                    line(6, 11, 13, 4);
                    break;
                case GuiIconKind::ChevronRight:
                    line(6, 4, 11, 8);
                    line(11, 8, 6, 12);
                    break;
                case GuiIconKind::ChevronDown:
                    line(4, 6, 8, 10);
                    line(8, 10, 12, 6);
                    break;
                case GuiIconKind::ChevronUp:
                    line(4, 10, 8, 6);
                    line(8, 6, 12, 10);
                    break;
                case GuiIconKind::ChevronLeft:
                    line(10, 4, 6, 8);
                    line(6, 8, 10, 12);
                    break;
                case GuiIconKind::Plus:
                    line(8, 3, 8, 13);
                    line(3, 8, 13, 8);
                    break;
                case GuiIconKind::Minus:
                    line(3, 8, 13, 8);
                    break;
                case GuiIconKind::Close:
                    line(4, 4, 12, 12);
                    line(12, 4, 4, 12);
                    break;
                case GuiIconKind::Star:
                {
                    UiPoint points[10];
                    for (Int32 index = 0; index < 10; ++index)
                    {
                        const double radius = (index % 2 == 0) ? 6.0 : 2.6;
                        const double angle = -3.14159265358979 / 2.0 +
                                             index * 3.14159265358979 / 5.0;
                        points[index] = UiPoint(
                            left + 8 * unit +
                                static_cast<Int32>(radius * unit * std::cos(angle)),
                            top + 8 * unit +
                                static_cast<Int32>(radius * unit * std::sin(angle)));
                    }
                    if (Filled)
                    {
                        context.FillPolygon(points, 10, Foreground);
                    }
                    else
                    {
                        for (Int32 index = 0; index < 10; ++index)
                        {
                            const UiPoint& from = points[index];
                            const UiPoint& to = points[(index + 1) % 10];
                            context.DrawLine(from.X, from.Y, to.X, to.Y, Foreground);
                        }
                    }
                    break;
                }
                case GuiIconKind::Info:
                    DrawCircle(context, left + 8 * unit, top + 8 * unit,
                               6 * unit, Foreground, 1);
                    context.FillRectangle(
                        UiRect(left + 7 * unit, top + 4 * unit, 2 * unit, 2 * unit),
                        Foreground);
                    line(8, 7, 8, 12);
                    break;
                case GuiIconKind::Warning:
                    line(8, 3, 3, 13);
                    line(3, 13, 13, 13);
                    line(13, 13, 8, 3);
                    line(8, 6, 8, 10);
                    context.FillRectangle(
                        UiRect(left + 7 * unit, top + 11 * unit, 2 * unit, 2 * unit),
                        Foreground);
                    break;
                case GuiIconKind::Play:
                {
                    UiPoint points[3] = {UiPoint(left + 5 * unit, top + 3 * unit),
                                         UiPoint(left + 13 * unit, top + 8 * unit),
                                         UiPoint(left + 5 * unit, top + 13 * unit)};
                    context.FillPolygon(points, 3, Foreground);
                    break;
                }
                case GuiIconKind::Pause:
                    context.FillRectangle(
                        UiRect(left + 5 * unit, top + 3 * unit, 3 * unit, 10 * unit),
                        Foreground);
                    context.FillRectangle(
                        UiRect(left + 10 * unit, top + 3 * unit, 3 * unit, 10 * unit),
                        Foreground);
                    break;
                case GuiIconKind::Refresh:
                    DrawCircle(context, left + 8 * unit, top + 8 * unit,
                               5 * unit, Foreground, 1);
                    line(13, 4, 13, 8);
                    line(13, 4, 9, 4);
                    break;
                case GuiIconKind::Download:
                    line(8, 3, 8, 11);
                    line(8, 11, 5, 8);
                    line(8, 11, 11, 8);
                    line(4, 13, 12, 13);
                    break;
                case GuiIconKind::Upload:
                    line(8, 12, 8, 4);
                    line(8, 4, 5, 7);
                    line(8, 4, 11, 7);
                    line(4, 2, 12, 2);
                    break;
                case GuiIconKind::Home:
                    line(3, 8, 8, 3);
                    line(8, 3, 13, 8);
                    line(5, 8, 5, 13);
                    line(11, 8, 11, 13);
                    line(5, 13, 11, 13);
                    break;
                case GuiIconKind::Menu:
                    line(3, 5, 13, 5);
                    line(3, 8, 13, 8);
                    line(3, 11, 13, 11);
                    break;
                case GuiIconKind::Search:
                    DrawCircle(context, left + 7 * unit, top + 7 * unit,
                               4 * unit, Foreground, Thickness);
                    line(10, 10, 14, 14);
                    break;
                case GuiIconKind::Bell:
                    line(4, 11, 12, 11);
                    line(5, 11, 5, 7);
                    line(11, 11, 11, 7);
                    line(5, 7, 8, 4);
                    line(8, 4, 11, 7);
                    line(7, 13, 9, 13);
                    break;
                case GuiIconKind::User:
                    DrawCircle(context, left + 8 * unit, top + 6 * unit,
                               3 * unit, Foreground, Thickness);
                    line(3, 13, 5, 10);
                    line(5, 10, 11, 10);
                    line(11, 10, 13, 13);
                    break;
                case GuiIconKind::Grid:
                {
                    const Int32 cell = 4 * unit;
                    for (Int32 row = 0; row < 2; ++row)
                    {
                        for (Int32 column = 0; column < 2; ++column)
                        {
                            context.FillRectangle(
                                UiRect(left + (3 + column * 6) * unit,
                                       top + (3 + row * 6) * unit, cell, cell),
                                Foreground);
                        }
                    }
                    break;
                }
                case GuiIconKind::Settings:
                {
                    DrawCircle(context, left + 8 * unit, top + 8 * unit,
                               5 * unit, Foreground, 1);
                    for (Int32 spoke = 0; spoke < 8; ++spoke)
                    {
                        const double angle =
                            static_cast<double>(spoke) * 3.14159265358979 / 4.0;
                        const Int32 x0 = left + 8 * unit +
                                         static_cast<Int32>(5 * unit * std::cos(angle));
                        const Int32 y0 = top + 8 * unit +
                                         static_cast<Int32>(5 * unit * std::sin(angle));
                        const Int32 x1 = left + 8 * unit +
                                         static_cast<Int32>(7 * unit * std::cos(angle));
                        const Int32 y1 = top + 8 * unit +
                                         static_cast<Int32>(7 * unit * std::sin(angle));
                        context.DrawLine(x0, y0, x1, y1, Foreground);
                    }
                    break;
                }
                default:
                    break;
            }
        }

    private:
        /// <summary>画圆环（32 段折线近似）。</summary>
        static void DrawCircle(RenderContext& context, Int32 centerX,
                               Int32 centerY, Int32 radius,
                               const Drawing::Color& color, Int32 thickness)
        {
            if (radius <= 0)
            {
                return;
            }
            Int32 previousX = centerX + radius;
            Int32 previousY = centerY;
            for (Int32 step = 1; step <= 32; ++step)
            {
                const double angle =
                    static_cast<double>(step) * 3.14159265358979 * 2.0 / 32.0;
                const Int32 x = centerX +
                                static_cast<Int32>(radius * std::cos(angle));
                const Int32 y = centerY +
                                static_cast<Int32>(radius * std::sin(angle));
                for (Int32 offset = 0; offset < thickness; ++offset)
                {
                    context.DrawLine(previousX, previousY + offset, x,
                                     y + offset, color);
                }
                previousX = x;
                previousY = y;
            }
        }
    };

    /// <summary>图标按钮：用矢量图标代替文本的按钮，保留点击/水波纹/键盘激活。</summary>
    class IconButton final : public Button
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override
        {
            return "IconButton";
        }

        /// <summary>图标种类。</summary>
        GuiIconKind Kind = GuiIconKind::Settings;
        /// <summary>图标前景色。</summary>
        Drawing::Color IconForeground = Drawing::Color::Black;
        /// <summary>图标线宽。</summary>
        Int32 IconThickness = 2;
        /// <summary>实心绘制（目前只影响 Star）。</summary>
        bool IconFilled = false;
        /// <summary>方形边长下限（含内边距）。</summary>
        Int32 BoxSize = 32;

        /// <summary>构造 <c>IconButton</c>：按参数初始化实例。</summary>
        IconButton()
        {
            Text = String();
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>主题前景色同时作用于图标。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
            IconForeground = color;
        }

        /// <summary>测量：正方形（边长不小于 16）。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 side = BoxSize < 16 ? 16 : BoxSize;
            return UiSize(side + Padding.Horizontal(), side + Padding.Vertical());
        }

        /// <summary>渲染：背景 + 水波纹 + 居中图标（禁用时与文本按钮同色）。</summary>
        void OnRender(RenderContext& context) override
        {
            Button::OnRender(context);
            Icon glyph;
            glyph.Kind = Kind;
            glyph.Thickness = IconThickness;
            glyph.Filled = IconFilled;
            glyph.Foreground = IsEnabled
                ? IconForeground : Drawing::Color::FromArgb(0xFF8A8A8Au);
            glyph.RenderGlyph(context, finalRect);
        }
    };

    /// <summary>圆角徽章。</summary>
    class Badge final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Badge"; }

        /// <summary>文本。</summary>
        String Text;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::White;
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;

        /// <summary>构造 <c>Badge</c>：按参数初始化实例。</summary>
        Badge()
        {
            Padding = UiThickness(8, 4, 8, 4);
            CornerRadius = 10;
            Background = Drawing::Color::FromArgb(0xFF4F8CFFu);
            BorderThickness = 0;
        }

        /// <summary>设置文本并使布局失效。</summary>
        void SetText(String text)
        {
            if (Text == text)
            {
                return;
            }
            Text = std::move(text);
            InvalidateMeasure();
        }

        /// <summary>主题前景色。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>主题强调色：背景用强调色，文字保持白色。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            Background = color;
            Foreground = Drawing::Color::White;
        }

        /// <summary>主题字体缩放。</summary>
        void ApplyThemeFontScale(Int32 scale) override
        {
            if (scale > 0)
            {
                FontScale = scale;
                InvalidateMeasure();
            }
        }

        /// <summary>测量：文本 + 内边距。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(GuiFontMetrics::MeasureWidth(Text.View(), FontScale)
                              + Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(FontScale)
                              + Padding.Vertical());
        }

        /// <summary>渲染：圆角底色 + 居中文本。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textWidth =
                GuiFontMetrics::MeasureWidth(Text.View(), FontScale);
            const Int32 textHeight =
                GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 x = finalRect.X +
                            (finalRect.Width - textWidth) / 2;
            const Int32 y = finalRect.Y +
                            (finalRect.Height - textHeight) / 2;
            context.DrawText(Text.View(), x, y, Foreground, FontScale);
        }
    };

    /// <summary>圆形头像。</summary>
    class Avatar final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Avatar"; }

        /// <summary>首字母或短文本。</summary>
        String Initials;
        /// <summary>圆的填充色。</summary>
        Drawing::Color Fill = Drawing::Color::FromArgb(0xFF6D28D9u);
        /// <summary>文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::White;
        /// <summary>描边色（Transparent = 无）。</summary>
        Drawing::Color Ring = Drawing::Color::Transparent;
        /// <summary>描边厚度。</summary>
        Int32 RingThickness = 2;

        /// <summary>构造 <c>Avatar</c>：按参数初始化实例。</summary>
        Avatar()
        {
            DesiredWidth = 40;
            DesiredHeight = 40;
        }

        /// <summary>主题强调色（圆形填充）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            Fill = color;
        }

        /// <summary>测量：固定 40×40。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(40, 40);
        }

        /// <summary>渲染：圆底 + 居中首字母。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 size = (finalRect.Width < finalRect.Height)
                                   ? finalRect.Width
                                   : finalRect.Height;
            if (size <= 0)
            {
                return;
            }
            const Int32 left = finalRect.X + (finalRect.Width - size) / 2;
            const Int32 top = finalRect.Y + (finalRect.Height - size) / 2;
            context.FillRoundedRectangle(UiRect(left, top, size, size), Fill,
                                         size / 2);
            if (!Ring.IsTransparent() && RingThickness > 0)
            {
                context.DrawRoundedRectangleOutline(
                    UiRect(left, top, size, size), Ring, size / 2,
                    RingThickness);
            }
            if (!Initials.IsEmpty())
            {
                const Int32 textWidth =
                    GuiFontMetrics::MeasureWidth(Initials.View(), 1);
                const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                context.DrawText(Initials.View(),
                                 left + (size - textWidth) / 2,
                                 top + (size - textHeight) / 2, Foreground, 1);
            }
        }
    };
    /// <summary>星级评分（悬停预览、点击与键盘改值）。</summary>
    class Rating final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Rating"; }

        /// <summary>星数（下限 1）。</summary>
        Int32 MaxValue = 5;
        /// <summary>当前值（0..MaxValue；0 表示未评分）。</summary>
        Int32 Value = 0;
        /// <summary>悬停预览值（-1 = 无悬停）；不放持久状态由鼠标移动维护。</summary>
        Int32 HoverValue = -1;
        /// <summary>只读：不响应鼠标与键盘，只展示 Value。</summary>
        bool IsReadOnly = false;
        /// <summary>允许点击当前值清零（评分控件的常见语义）。</summary>
        bool AllowClear = true;
        /// <summary>是否在星星右侧绘制 "value/max" 文本。</summary>
        bool ShowValueText = false;
        /// <summary>单颗星的边长（下限 6）。</summary>
        Int32 StarSize = 18;
        /// <summary>星间距（像素）。</summary>
        Int32 Spacing = 2;
        /// <summary>已点亮星色。</summary>
        Drawing::Color FilledColor = Drawing::Color::FromArgb(0xFFF6B73Cu);
        /// <summary>悬停预览色。</summary>
        Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFFFFD166u);
        /// <summary>未点亮星色。</summary>
        Drawing::Color EmptyColor = Drawing::Color::FromArgb(0xFFD9D9D9u);
        /// <summary>数值文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>值变化回调（参数 = 新值）。</summary>
        std::function<void(Rating&, Int32)> ValueChanged;

        /// <summary>构造：默认高度跟随星尺寸，按左上角对齐（不被父容器拉伸）。</summary>
        Rating()
        {
            DesiredHeight = StarSize;
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>可聚焦：只读时不参与 Tab 导航。</summary>
        /// <returns>可编辑返回 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return !IsReadOnly; }

        /// <summary>主题强调色（点亮星与悬停色）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            FilledColor = color;
            HoverValue = -1;
        }

        /// <summary>主题前景色（数值文本）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>设置当前值：钳制到 [0, MaxValue] 并在变化时回调。</summary>
        /// <param name="value">新值。</param>
        void SetValue(Int32 value)
        {
            if (value < 0) { value = 0; }
            if (value > MaxValue) { value = MaxValue; }
            if (value == Value) { return; }
            Value = value;
            InvalidateVisual();
            if (ValueChanged != nullptr)
            {
                ValueChanged(*this, Value);
            }
        }

        /// <summary>设置星数：小于 1 按 1 处理，收窄时同步钳制当前值。</summary>
        /// <param name="maximum">星数。</param>
        void SetMaxValue(Int32 maximum)
        {
            if (maximum < 1) { maximum = 1; }
            if (maximum == MaxValue) { return; }
            MaxValue = maximum;
            InvalidateMeasure();
            if (Value > MaxValue)
            {
                SetValue(MaxValue);
            }
        }

        /// <summary>数值文本（"value/max"）。</summary>
        /// <returns>文本。</returns>
        [[nodiscard]] String ValueText() const
        {
            char buffer[48] = {};
            std::snprintf(buffer, sizeof(buffer), "%d/%d", Value, MaxValue);
            return String(buffer);
        }

        /// <summary>计算第 index 颗星的矩形（表面坐标）；越界返回空矩形。</summary>
        /// <param name="index">星下标（0 起）。</param>
        /// <returns>星矩形。</returns>
        [[nodiscard]] UiRect GetStarRect(Int32 index) const noexcept
        {
            if (index < 0 || index >= MaxValue) { return UiRect(); }
            const Int32 star = EffectiveStarSize();
            const Int32 step = star + (Spacing > 0 ? Spacing : 0);
            return UiRect(finalRect.X + Padding.Left + index * step,
                          finalRect.Y + Padding.Top, star, star);
        }

        /// <summary>横坐标映射到评分值（左侧外为 0，右侧外为 MaxValue）。</summary>
        /// <param name="x">表面 X 坐标。</param>
        /// <returns>1..MaxValue 或 0。</returns>
        [[nodiscard]] Int32 ValueAt(Int32 x) const noexcept
        {
            const Int32 star = EffectiveStarSize();
            const Int32 startX = finalRect.X + Padding.Left;
            if (x < startX) { return 0; }
            const Int32 step = star + (Spacing > 0 ? Spacing : 0);
            const Int32 index = (x - startX) / step + 1;
            return index > MaxValue ? MaxValue : index;
        }

        /// <summary>测量：星带宽度（可选数值文本）+ 内边距。</summary>
        /// <param name="available">可用空间（未使用）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 star = EffectiveStarSize();
            Int32 width = MaxValue * star + (MaxValue - 1) * (Spacing > 0 ? Spacing : 0);
            Int32 height = star;
            if (ShowValueText)
            {
                width += 6 + GuiFontMetrics::MeasureWidth(ValueText().View(), 1);
                const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                if (textHeight > height) { height = textHeight; }
            }
            return UiSize(width + Padding.Horizontal(), height + Padding.Vertical());
        }

        /// <summary>鼠标移动：更新悬停预览值。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>指针在本控件内时返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseMove(args);
            const bool inside = IsEnabled && finalRect.Contains(args.Position);
            const Int32 hover = (inside && !IsReadOnly) ? ValueAt(args.Position.X) : -1;
            if (hover != HoverValue)
            {
                HoverValue = hover;
                InvalidateVisual();
            }
            return handled || inside;
        }

        /// <summary>鼠标按下：按点击位置设值；点当前值且在 AllowClear 时清零。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || IsReadOnly || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            const Int32 target = ValueAt(args.Position.X);
            SetValue(AllowClear && target == Value ? 0 : target);
            return true;
        }

        /// <summary>键盘：左右/上下 ±1，Home/End 到两端，空格/回车在两端切换。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || IsReadOnly) { return false; }
            Int32 next = Value;
            if (args.Key == UiKey::Right || args.Key == UiKey::Up)
            {
                ++next;
            }
            else if (args.Key == UiKey::Left || args.Key == UiKey::Down)
            {
                --next;
            }
            else if (args.Key == UiKey::Home)
            {
                next = 0;
            }
            else if (args.Key == UiKey::End)
            {
                next = MaxValue;
            }
            else if (args.Key == UiKey::Space || args.Key == UiKey::Enter)
            {
                SetValue(AllowClear && Value == MaxValue ? 0 : MaxValue);
                return true;
            }
            else
            {
                return UiElement::OnKeyPressed(args);
            }
            SetValue(next);
            return true;
        }

        /// <summary>渲染：逐颗星（点亮/悬停/空心）+ 可选数值文本。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const bool previewing = !IsReadOnly && HoverValue >= 0;
            const Int32 active = previewing ? HoverValue : Value;
            for (Int32 index = 0; index < MaxValue; ++index)
            {
                const UiRect rect = GetStarRect(index);
                if (rect.Width <= 0 || rect.Height <= 0) { continue; }
                const bool lit = index < active;
                const Drawing::Color color = lit
                                                 ? (previewing ? HoverColor : FilledColor)
                                                 : EmptyColor;
                FillStar(context, rect, color);
            }
            if (ShowValueText)
            {
                const Int32 star = EffectiveStarSize();
                const Int32 textX = finalRect.X + Padding.Left + MaxValue * star +
                                    (MaxValue - 1) * (Spacing > 0 ? Spacing : 0) + 6;
                const Int32 textY = finalRect.Y + Padding.Top +
                                    (star - GuiFontMetrics::MeasureHeight(1)) / 2;
                context.DrawText(ValueText().View(), textX, textY, Foreground, 1);
            }
        }

    private:
        /// <summary>实际星边长（下限 6）。</summary>
        /// <returns>边长。</returns>
        [[nodiscard]] Int32 EffectiveStarSize() const noexcept
        {
            return StarSize < 6 ? 6 : StarSize;
        }

        /// <summary>在矩形内画一颗五角星（外接圆取短边）。</summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="rect">目标矩形。</param>
        /// <param name="color">填充色。</param>
        static void FillStar(RenderContext& context, const UiRect& rect,
                             const Drawing::Color& color)
        {
            const Float64 pi = 3.14159265358979323846;
            const Float64 centerX = rect.X + rect.Width / 2.0;
            const Float64 centerY = rect.Y + rect.Height / 2.0;
            const Float64 outer = (rect.Width < rect.Height ? rect.Width : rect.Height) / 2.0;
            const Float64 inner = outer * 0.42;
            UiPoint points[10];
            for (Int32 index = 0; index < 10; ++index)
            {
                const Float64 radius = (index % 2 == 0) ? outer : inner;
                const Float64 angle = -pi / 2.0 + index * pi / 5.0;
                points[index] = UiPoint(
                    static_cast<Int32>(std::lround(centerX + std::cos(angle) * radius)),
                    static_cast<Int32>(std::lround(centerY + std::sin(angle) * radius)));
            }
            context.FillPolygon(points, 10, color);
        }
    };

    /// <summary>可关闭的标签片（选中态 + 关闭按钮 + 点击/关闭回调）。</summary>
    class Chip final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Chip"; }

        /// <summary>文本。</summary>
        String Text;
        /// <summary>是否处于选中态（用 SelectedBackground 绘制）。</summary>
        bool IsSelected = false;
        /// <summary>是否显示右侧关闭叉。</summary>
        bool ShowCloseButton = true;
        /// <summary>是否已被关闭（关闭后置 Collapsed）。</summary>
        bool IsClosed = false;
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::White;
        /// <summary>常态背景。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>悬停背景。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF6FA2FFu);
        /// <summary>选中背景。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF2F6FE0u);
        /// <summary>边框色（Transparent = 无）。</summary>
        Drawing::Color BorderColor = Drawing::Color::Transparent;
        /// <summary>关闭叉尺寸（下限 6）。</summary>
        Int32 CloseSize = 8;
        /// <summary>点击（非关闭区域）回调。</summary>
        std::function<void(Chip&)> Clicked;
        /// <summary>关闭回调（只触发一次）。</summary>
        std::function<void(Chip&)> Closed;

        /// <summary>构造：默认内边距与圆角。</summary>
        Chip()
        {
            Padding = UiThickness(8, 3, 6, 3);
            CornerRadius = 9;
            BorderThickness = 0;
        }

        /// <summary>可聚焦：参与 Tab 导航，可用回车/空格点击。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>主题强调色（背景）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            Background = color;
        }

        /// <summary>主题前景色（文本）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>设置文本并使布局失效。</summary>
        /// <param name="text">新文本。</param>
        void SetText(String text)
        {
            if (Text == text) { return; }
            Text = std::move(text);
            InvalidateMeasure();
        }

        /// <summary>关闭：置 Collapsed 并回调一次；已关闭时重复调用无副作用。</summary>
        void Close()
        {
            if (IsClosed) { return; }
            IsClosed = true;
            SetVisibility(UiVisibility::Collapsed);
            if (Closed != nullptr)
            {
                Closed(*this);
            }
        }

        /// <summary>重新打开（恢复可见并允许再次关闭回调）。</summary>
        void Reopen()
        {
            if (!IsClosed) { return; }
            IsClosed = false;
            SetVisibility(UiVisibility::Visible);
        }

        /// <summary>关闭按钮矩形（表面坐标）；不显示关闭按钮时为空矩形。</summary>
        /// <returns>叉形命中区域。</returns>
        [[nodiscard]] UiRect GetCloseRect() const noexcept
        {
            if (!ShowCloseButton)
            {
                return UiRect();
            }
            const Int32 size = CloseSize < 6 ? 6 : CloseSize;
            return UiRect(finalRect.X + finalRect.Width - Padding.Right - size,
                          finalRect.Y + (finalRect.Height - size) / 2, size, size);
        }

        /// <summary>测量：文本 + 内边距 +（可选）关闭叉占位。</summary>
        /// <param name="available">可用空间（未使用）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 close = ShowCloseButton ? (CloseSize < 6 ? 6 : CloseSize) + 4 : 0;
            Int32 height = GuiFontMetrics::MeasureHeight(FontScale) + Padding.Vertical();
            const Int32 minimum = (CloseSize < 6 ? 6 : CloseSize) + 4;
            if (ShowCloseButton && height < minimum)
            {
                height = minimum;
            }
            return UiSize(GuiFontMetrics::MeasureWidth(Text.View(), FontScale)
                              + Padding.Horizontal() + close,
                          height);
        }

        /// <summary>鼠标移动：更新悬停底色。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>指针在本控件内时返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseMove(args);
            const bool inside = IsEnabled && Visibility == UiVisibility::Visible &&
                                finalRect.Contains(args.Position);
            if (inside != isMouseOver)
            {
                isMouseOver = inside;
                InvalidateVisual();
            }
            return handled || inside;
        }

        /// <summary>鼠标按下：关闭叉上关闭，其余区域触发 Clicked。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            if (args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            const UiRect close = GetCloseRect();
            if (close.Width > 0 && close.Contains(args.Position))
            {
                Close();
                return true;
            }
            if (Clicked != nullptr)
            {
                Clicked(*this);
            }
            return true;
        }

        /// <summary>键盘：回车/空格点击，Delete/Backspace 关闭。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Key == UiKey::Enter || args.Key == UiKey::Space)
            {
                if (Clicked != nullptr)
                {
                    Clicked(*this);
                }
                return true;
            }
            if (args.Key == UiKey::Delete || args.Key == UiKey::Backspace)
            {
                Close();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>渲染：圆角底色 + 边框 + 文本 + 关闭叉。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Drawing::Color fill = IsSelected
                                            ? SelectedBackground
                                            : (isMouseOver ? HoverBackground : Background);
            if (!fill.IsTransparent())
            {
                context.FillRoundedRectangle(finalRect, fill, CornerRadius);
            }
            if (BorderThickness > 0 && !BorderColor.IsTransparent())
            {
                context.DrawRoundedRectangleOutline(finalRect, BorderColor, CornerRadius,
                                                   BorderThickness);
            }
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            context.DrawText(Text.View(), finalRect.X + Padding.Left,
                             finalRect.Y + (finalRect.Height - textHeight) / 2,
                             Foreground, FontScale);
            const UiRect close = GetCloseRect();
            if (close.Width > 0 && close.Height > 0)
            {
                const Int32 inset = close.Width / 4;
                const Int32 left = close.X + inset;
                const Int32 top = close.Y + inset;
                const Int32 right = close.X + close.Width - inset;
                const Int32 bottom = close.Y + close.Height - inset;
                context.DrawLine(left, top, right, bottom, Foreground);
                context.DrawLine(right, top, left, bottom, Foreground);
            }
        }

    private:
        /// <summary>悬停态。</summary>
        bool isMouseOver = false;
    };
    /// <summary>分裂按钮：左侧主操作 + 右侧箭头展开下拉菜单。</summary>
    class SplitButton final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "SplitButton"; }

        /// <summary>主区域文本。</summary>
        String Text;
        /// <summary>下拉条目。</summary>
        Collections::List<String> Items;
        /// <summary>当前选中条目（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>下拉是否展开。</summary>
        bool IsDropDownOpen = false;
        /// <summary>右侧箭头区宽度。</summary>
        Int32 ArrowWidth = 22;
        /// <summary>下拉条目行高。</summary>
        Int32 ItemHeight = 22;
        /// <summary>下拉宽度（0 = 跟随按钮宽度）。</summary>
        Int32 DropDownWidth = 160;
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;

        /// <summary>常态底色。</summary>
        Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>悬停底色。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF6FA2FFu);
        /// <summary>按下底色。</summary>
        Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFF2F6FE0u);
        /// <summary>文本与箭头色。</summary>
        Drawing::Color Foreground = Drawing::Color::White;
        /// <summary>主区域与箭头之间的分隔线色。</summary>
        Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0x66FFFFFFu);
        /// <summary>下拉底色。</summary>
        Drawing::Color DropDownBackground = Drawing::Color::White;
        /// <summary>下拉文本色。</summary>
        Drawing::Color DropDownForeground = Drawing::Color::Black;
        /// <summary>下拉边框色。</summary>
        Drawing::Color DropDownBorder = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>下拉选中行底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFFCCE8FFu);

        /// <summary>主区域点击回调。</summary>
        std::function<void(SplitButton&)> Clicked;
        /// <summary>下拉选中回调（参数 = 条目下标）。</summary>
        std::function<void(SplitButton&, Int32)> SelectionChanged;

        /// <summary>构造：默认内边距与圆角。</summary>
        SplitButton()
        {
            Padding = UiThickness(10, 4, 10, 4);
            CornerRadius = 4;
            BorderThickness = 1;
            BorderBrush = Drawing::Color::FromArgb(0xFF2F6FE0u);
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
            // 下拉浮层画在按钮矩形之外，不能被自身裁剪掉。
            ClipToBounds = false;
        }

        /// <summary>可聚焦：参与 Tab 导航与键盘展开。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>设置主文本并使布局失效。</summary>
        /// <param name="text">新文本。</param>
        void SetText(String text)
        {
            if (Text == text) { return; }
            Text = std::move(text);
            InvalidateMeasure();
        }

        /// <summary>右侧箭头区矩形（表面坐标）。</summary>
        /// <returns>箭头命中区。</returns>
        [[nodiscard]] UiRect GetArrowRect() const noexcept
        {
            const Int32 width = ArrowWidth < 8 ? 8 : ArrowWidth;
            return UiRect(finalRect.X + finalRect.Width - width, finalRect.Y, width,
                          finalRect.Height);
        }

        /// <summary>下拉浮层矩形（按钮下方；未展开或没有条目时为空）。</summary>
        /// <returns>浮层矩形。</returns>
        [[nodiscard]] UiRect GetDropDownRect() const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (!IsDropDownOpen || count <= 0) { return UiRect(); }
            const Int32 width = DropDownWidth > 0 ? DropDownWidth : finalRect.Width;
            const Int32 rowHeight = ItemHeight < 8 ? 8 : ItemHeight;
            return UiRect(finalRect.X, finalRect.Y + finalRect.Height + 2, width,
                          count * rowHeight + 4);
        }

        /// <summary>第 index 个下拉条目的矩形；越界为空。</summary>
        /// <param name="index">条目下标。</param>
        /// <returns>条目矩形。</returns>
        [[nodiscard]] UiRect GetItemRect(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (index < 0 || index >= count) { return UiRect(); }
            const UiRect area = GetDropDownRect();
            if (area.Width <= 0) { return UiRect(); }
            const Int32 rowHeight = ItemHeight < 8 ? 8 : ItemHeight;
            return UiRect(area.X + 2, area.Y + 2 + index * rowHeight, area.Width - 4,
                          rowHeight);
        }

        /// <summary>选中一个条目并回调。</summary>
        /// <param name="index">条目下标。</param>
        void Select(Int32 index)
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (index < 0 || index >= count) { return; }
            SelectedIndex = index;
            InvalidateVisual();
            if (SelectionChanged != nullptr)
            {
                SelectionChanged(*this, index);
            }
        }

        /// <summary>测量：文本 + 箭头 + 内边距，最小高度 26。</summary>
        /// <param name="available">可用空间（未使用）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), FontScale);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 width = textWidth + Padding.Horizontal() +
                                (ArrowWidth < 8 ? 8 : ArrowWidth) + 8;
            Int32 height = textHeight + Padding.Vertical() + 10;
            if (height < 26) { height = 26; }
            return UiSize(width, height);
        }

        /// <summary>鼠标移动：更新悬停态。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>指针在按钮或浮层内时返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseMove(args);
            const bool inside = IsEnabled && finalRect.Contains(args.Position);
            if (inside != isMouseOver)
            {
                isMouseOver = inside;
                InvalidateVisual();
            }
            return handled || inside || GetDropDownRect().Contains(args.Position);
        }

        /// <summary>按下：条目选中 / 箭头展开 / 主区域点击 / 点外关闭。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const bool wasOpen = IsDropDownOpen;
            if (IsDropDownOpen && args.Button == UiMouseButton::Left)
            {
                const Int32 count = static_cast<Int32>(Items.Count());
                for (Int32 index = 0; index < count; ++index)
                {
                    if (!GetItemRect(index).Contains(args.Position)) { continue; }
                    Select(index);
                    IsDropDownOpen = false;
                    InvalidateVisual();
                    return true;
                }
                if (GetDropDownRect().Contains(args.Position))
                {
                    return true;
                }
                IsDropDownOpen = false;
                InvalidateVisual();
            }
            if (!finalRect.Contains(args.Position) || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (GetArrowRect().Contains(args.Position))
            {
                IsDropDownOpen = !wasOpen;
                InvalidateVisual();
                return true;
            }
            isPressed = true;
            if (Clicked != nullptr)
            {
                Clicked(*this);
            }
            return true;
        }

        /// <summary>释放：结束按下态。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>按下过返回 true。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool wasPressed = isPressed;
            isPressed = false;
            InvalidateVisual();
            const bool handled = UiElement::OnMouseReleased(args);
            return wasPressed || handled;
        }

        /// <summary>键盘：上下展开/移动，回车选中，Esc 关闭。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const Int32 count = static_cast<Int32>(Items.Count());
            if (args.Key == UiKey::Escape && IsDropDownOpen)
            {
                IsDropDownOpen = false;
                InvalidateVisual();
                return true;
            }
            if (args.Key == UiKey::Down || args.Key == UiKey::Up)
            {
                if (count == 0) { return false; }
                if (!IsDropDownOpen)
                {
                    IsDropDownOpen = true;
                    if (SelectedIndex < 0) { SelectedIndex = 0; }
                }
                else if (args.Key == UiKey::Down)
                {
                    if (SelectedIndex + 1 < count) { ++SelectedIndex; }
                }
                else if (SelectedIndex > 0)
                {
                    --SelectedIndex;
                }
                InvalidateVisual();
                return true;
            }
            if (args.Key == UiKey::Enter || args.Key == UiKey::Space)
            {
                if (IsDropDownOpen && SelectedIndex >= 0)
                {
                    const Int32 chosen = SelectedIndex;
                    IsDropDownOpen = false;
                    Select(chosen);
                    InvalidateVisual();
                }
                else if (Clicked != nullptr)
                {
                    Clicked(*this);
                }
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>渲染：按钮底色 + 文本 + 分隔线 + 箭头 + 可选下拉浮层。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Drawing::Color fill = isPressed
                                            ? PressedBackground
                                            : (isMouseOver ? HoverBackground : NormalBackground);
            context.FillRoundedRectangle(finalRect, fill, CornerRadius);
            if (BorderThickness > 0 && !BorderBrush.IsTransparent())
            {
                context.DrawRoundedRectangleOutline(finalRect, BorderBrush, CornerRadius,
                                                   BorderThickness);
            }
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            context.DrawText(Text.View(), finalRect.X + Padding.Left,
                             finalRect.Y + (finalRect.Height - textHeight) / 2,
                             Foreground, FontScale);

            const UiRect arrow = GetArrowRect();
            context.DrawLine(arrow.X, finalRect.Y + 4, arrow.X,
                             finalRect.Y + finalRect.Height - 4, SeparatorColor);
            DrawArrow(context, arrow, !IsDropDownOpen, Foreground);

            const UiRect area = GetDropDownRect();
            if (area.Width <= 0 || area.Height <= 0) { return; }
            context.FillRoundedRectangle(area, DropDownBackground, 3);
            context.DrawRoundedRectangleOutline(area, DropDownBorder, 3, 1);
            const Int32 rowTextHeight = GuiFontMetrics::MeasureHeight(1);
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect row = GetItemRect(index);
                if (row.Width <= 0) { continue; }
                if (index == SelectedIndex)
                {
                    context.FillRectangle(row, SelectedBackground);
                }
                context.DrawText(Items[static_cast<SizeType>(index)].View(), row.X + 6,
                                 row.Y + (row.Height - rowTextHeight) / 2,
                                 DropDownForeground, 1);
            }
        }

    private:
        /// <summary>画一个下拉箭头（向下/向上）。</summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="area">箭头区。</param>
        /// <param name="down">true = 向下。</param>
        /// <param name="color">颜色。</param>
        static void DrawArrow(RenderContext& context, const UiRect& area, bool down,
                              const Drawing::Color& color)
        {
            const Int32 centerX = area.X + area.Width / 2;
            const Int32 centerY = area.Y + area.Height / 2;
            const Int32 half = 4;
            UiPoint points[3];
            if (down)
            {
                points[0] = UiPoint(centerX - half, centerY - 2);
                points[1] = UiPoint(centerX + half, centerY - 2);
                points[2] = UiPoint(centerX, centerY + 3);
            }
            else
            {
                points[0] = UiPoint(centerX - half, centerY + 2);
                points[1] = UiPoint(centerX + half, centerY + 2);
                points[2] = UiPoint(centerX, centerY - 3);
            }
            context.FillPolygon(points, 3, color);
        }

        /// <summary>悬停态。</summary>
        bool isMouseOver = false;
        /// <summary>主区域按下态。</summary>
        bool isPressed = false;
    };

    /// <summary>下拉按钮：整块按钮展开下拉，选中项显示为按钮文本。</summary>
    class DropdownButton final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "DropdownButton"; }

        /// <summary>未选中任何条目时显示的文本。</summary>
        String Text;
        /// <summary>下拉条目。</summary>
        Collections::List<String> Items;
        /// <summary>当前选中条目（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>下拉是否展开。</summary>
        bool IsDropDownOpen = false;
        /// <summary>右侧箭头区宽度。</summary>
        Int32 ArrowWidth = 22;
        /// <summary>下拉条目行高。</summary>
        Int32 ItemHeight = 22;
        /// <summary>下拉宽度（0 = 跟随按钮宽度）。</summary>
        Int32 DropDownWidth = 160;
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;

        /// <summary>常态底色。</summary>
        Drawing::Color NormalBackground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>悬停底色。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFFE8E8E8u);
        /// <summary>文本与箭头色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>下拉底色。</summary>
        Drawing::Color DropDownBackground = Drawing::Color::White;
        /// <summary>下拉文本色。</summary>
        Drawing::Color DropDownForeground = Drawing::Color::Black;
        /// <summary>下拉边框色。</summary>
        Drawing::Color DropDownBorder = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>下拉选中行底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFFCCE8FFu);

        /// <summary>下拉选中回调（参数 = 条目下标）。</summary>
        std::function<void(DropdownButton&, Int32)> SelectionChanged;

        /// <summary>构造：默认内边距与圆角。</summary>
        DropdownButton()
        {
            Padding = UiThickness(10, 4, 10, 4);
            CornerRadius = 4;
            BorderThickness = 1;
            BorderBrush = Drawing::Color::FromArgb(0xFFB0B0B0u);
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
            // 下拉浮层画在按钮矩形之外，不能被自身裁剪掉。
            ClipToBounds = false;
        }

        /// <summary>可聚焦：参与 Tab 导航与键盘展开。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>当前显示文本：优先选中条目，否则 Text。</summary>
        /// <returns>显示文本。</returns>
        [[nodiscard]] String DisplayText() const
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            return (SelectedIndex >= 0 && SelectedIndex < count)
                       ? Items[static_cast<SizeType>(SelectedIndex)]
                       : Text;
        }

        /// <summary>右侧箭头区矩形（表面坐标）。</summary>
        /// <returns>箭头命中区。</returns>
        [[nodiscard]] UiRect GetArrowRect() const noexcept
        {
            const Int32 width = ArrowWidth < 8 ? 8 : ArrowWidth;
            return UiRect(finalRect.X + finalRect.Width - width, finalRect.Y, width,
                          finalRect.Height);
        }

        /// <summary>下拉浮层矩形（按钮下方；未展开或没有条目时为空）。</summary>
        /// <returns>浮层矩形。</returns>
        [[nodiscard]] UiRect GetDropDownRect() const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (!IsDropDownOpen || count <= 0) { return UiRect(); }
            const Int32 width = DropDownWidth > 0 ? DropDownWidth : finalRect.Width;
            const Int32 rowHeight = ItemHeight < 8 ? 8 : ItemHeight;
            return UiRect(finalRect.X, finalRect.Y + finalRect.Height + 2, width,
                          count * rowHeight + 4);
        }

        /// <summary>第 index 个下拉条目的矩形；越界为空。</summary>
        /// <param name="index">条目下标。</param>
        /// <returns>条目矩形。</returns>
        [[nodiscard]] UiRect GetItemRect(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (index < 0 || index >= count) { return UiRect(); }
            const UiRect area = GetDropDownRect();
            if (area.Width <= 0) { return UiRect(); }
            const Int32 rowHeight = ItemHeight < 8 ? 8 : ItemHeight;
            return UiRect(area.X + 2, area.Y + 2 + index * rowHeight, area.Width - 4,
                          rowHeight);
        }

        /// <summary>选中一个条目并回调。</summary>
        /// <param name="index">条目下标。</param>
        void Select(Int32 index)
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (index < 0 || index >= count) { return; }
            SelectedIndex = index;
            InvalidateVisual();
            if (SelectionChanged != nullptr)
            {
                SelectionChanged(*this, index);
            }
        }

        /// <summary>测量：显示文本 + 箭头 + 内边距，最小高度 26。</summary>
        /// <param name="available">可用空间（未使用）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const String label = DisplayText();
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(label.View(), FontScale);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 width = textWidth + Padding.Horizontal() +
                                (ArrowWidth < 8 ? 8 : ArrowWidth) + 8;
            Int32 height = textHeight + Padding.Vertical() + 10;
            if (height < 26) { height = 26; }
            return UiSize(width, height);
        }

        /// <summary>鼠标移动：更新悬停态。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>指针在按钮或浮层内时返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseMove(args);
            const bool inside = IsEnabled && finalRect.Contains(args.Position);
            if (inside != isMouseOver)
            {
                isMouseOver = inside;
                InvalidateVisual();
            }
            return handled || inside || GetDropDownRect().Contains(args.Position);
        }

        /// <summary>按下：条目选中 / 按钮切换展开 / 点外关闭。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const bool wasOpen = IsDropDownOpen;
            if (IsDropDownOpen && args.Button == UiMouseButton::Left)
            {
                const Int32 count = static_cast<Int32>(Items.Count());
                for (Int32 index = 0; index < count; ++index)
                {
                    if (!GetItemRect(index).Contains(args.Position)) { continue; }
                    Select(index);
                    IsDropDownOpen = false;
                    InvalidateVisual();
                    return true;
                }
                if (GetDropDownRect().Contains(args.Position))
                {
                    return true;
                }
                IsDropDownOpen = false;
                InvalidateVisual();
            }
            if (!finalRect.Contains(args.Position) || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            IsDropDownOpen = !wasOpen;
            InvalidateVisual();
            return true;
        }

        /// <summary>键盘：上下展开/移动，回车选中，Esc 关闭。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const Int32 count = static_cast<Int32>(Items.Count());
            if (args.Key == UiKey::Escape && IsDropDownOpen)
            {
                IsDropDownOpen = false;
                InvalidateVisual();
                return true;
            }
            if (args.Key == UiKey::Down || args.Key == UiKey::Up)
            {
                if (count == 0) { return false; }
                if (!IsDropDownOpen)
                {
                    IsDropDownOpen = true;
                    if (SelectedIndex < 0) { SelectedIndex = 0; }
                }
                else if (args.Key == UiKey::Down)
                {
                    if (SelectedIndex + 1 < count) { ++SelectedIndex; }
                }
                else if (SelectedIndex > 0)
                {
                    --SelectedIndex;
                }
                InvalidateVisual();
                return true;
            }
            if (args.Key == UiKey::Enter || args.Key == UiKey::Space)
            {
                if (IsDropDownOpen && SelectedIndex >= 0)
                {
                    const Int32 chosen = SelectedIndex;
                    IsDropDownOpen = false;
                    Select(chosen);
                    InvalidateVisual();
                }
                else
                {
                    IsDropDownOpen = true;
                    InvalidateVisual();
                }
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>渲染：按钮底色 + 显示文本 + 箭头 + 可选下拉浮层。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRoundedRectangle(finalRect,
                                         isMouseOver ? HoverBackground : NormalBackground,
                                         CornerRadius);
            if (BorderThickness > 0 && !BorderBrush.IsTransparent())
            {
                context.DrawRoundedRectangleOutline(finalRect, BorderBrush, CornerRadius,
                                                   BorderThickness);
            }
            const String label = DisplayText();
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            context.DrawText(label.View(), finalRect.X + Padding.Left,
                             finalRect.Y + (finalRect.Height - textHeight) / 2,
                             Foreground, FontScale);

            const UiRect arrow = GetArrowRect();
            const Int32 centerX = arrow.X + arrow.Width / 2;
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            UiPoint points[3];
            if (!IsDropDownOpen)
            {
                points[0] = UiPoint(centerX - 4, centerY - 2);
                points[1] = UiPoint(centerX + 4, centerY - 2);
                points[2] = UiPoint(centerX, centerY + 3);
            }
            else
            {
                points[0] = UiPoint(centerX - 4, centerY + 2);
                points[1] = UiPoint(centerX + 4, centerY + 2);
                points[2] = UiPoint(centerX, centerY - 3);
            }
            context.FillPolygon(points, 3, Foreground);

            const UiRect area = GetDropDownRect();
            if (area.Width <= 0 || area.Height <= 0) { return; }
            context.FillRoundedRectangle(area, DropDownBackground, 3);
            context.DrawRoundedRectangleOutline(area, DropDownBorder, 3, 1);
            const Int32 rowTextHeight = GuiFontMetrics::MeasureHeight(1);
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect row = GetItemRect(index);
                if (row.Width <= 0) { continue; }
                if (index == SelectedIndex)
                {
                    context.FillRectangle(row, SelectedBackground);
                }
                context.DrawText(Items[static_cast<SizeType>(index)].View(), row.X + 6,
                                 row.Y + (row.Height - rowTextHeight) / 2,
                                 DropDownForeground, 1);
            }
        }

    private:
        /// <summary>悬停态。</summary>
        bool isMouseOver = false;
    };
    /// <summary>标签输入框：已确认标签 + 末尾输入区，自动换行。</summary>
    class TagEditor final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TagEditor"; }

        /// <summary>已确认的标签（顺序即显示顺序）。</summary>
        Collections::List<String> Tags;
        /// <summary>当前输入缓冲。</summary>
        String Text;
        /// <summary>输入区占位文本。</summary>
        String Placeholder = String("Add tag...");
        /// <summary>最大标签数（0 = 不限）。</summary>
        Int32 MaxTags = 0;
        /// <summary>标签行高。</summary>
        Int32 TagHeight = 20;
        /// <summary>标签间距与行距。</summary>
        Int32 Spacing = 4;
        /// <summary>只读：忽略键盘与删除。</summary>
        bool IsReadOnly = false;

        /// <summary>背景色。</summary>
        Drawing::Color BackgroundColor = Drawing::Color::White;
        /// <summary>边框色。</summary>
        Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>输入文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>占位文本色。</summary>
        Drawing::Color PlaceholderColor = Drawing::Color::FromArgb(0xFF909090u);
        /// <summary>标签底色。</summary>
        Drawing::Color TagBackground = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>标签文本与关闭叉色。</summary>
        Drawing::Color TagForeground = Drawing::Color::White;

        /// <summary>标签集合变化回调。</summary>
        std::function<void(TagEditor&)> TagsChanged;

        /// <summary>构造：默认内边距与圆角。</summary>
        TagEditor()
        {
            Padding = UiThickness(6, 5, 6, 5);
            CornerRadius = 4;
            BorderThickness = 1;
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
            ClipToBounds = false;
        }

        /// <summary>可聚焦：参与 Tab 导航。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>追加一个标签（裁剪空白；空串/重复/超上限返回 false）。</summary>
        /// <param name="tag">标签文本。</param>
        /// <returns>已加入返回 true。</returns>
        bool AddTag(String tag)
        {
            tag = tag.Trim();
            if (tag.IsEmpty()) { return false; }
            if (MaxTags > 0 && Tags.Count() >= static_cast<SizeType>(MaxTags))
            {
                return false;
            }
            for (const String& existing : Tags)
            {
                if (existing == tag) { return false; }
            }
            Tags.PushBack(tag);
            InvalidateMeasure();
            InvalidateVisual();
            NotifyChanged();
            return true;
        }

        /// <summary>删除指定标签。</summary>
        /// <param name="index">标签下标。</param>
        /// <returns>删除成功返回 true。</returns>
        bool RemoveTag(Int32 index)
        {
            if (index < 0 || static_cast<SizeType>(index) >= Tags.Count()) { return false; }
            Tags.RemoveAt(index);
            InvalidateMeasure();
            InvalidateVisual();
            NotifyChanged();
            return true;
        }

        /// <summary>清空全部标签。</summary>
        void ClearTags()
        {
            if (Tags.IsEmpty()) { return; }
            Tags.Clear();
            InvalidateMeasure();
            InvalidateVisual();
            NotifyChanged();
        }

        /// <summary>是否已包含某个标签。</summary>
        /// <param name="tag">标签文本。</param>
        /// <returns>包含返回 true。</returns>
        [[nodiscard]] bool Contains(const String& tag) const
        {
            for (const String& existing : Tags)
            {
                if (existing == tag) { return true; }
            }
            return false;
        }

        /// <summary>提交当前输入（裁剪后加入并清空缓冲）。</summary>
        void CommitInput()
        {
            const String tag = Text.Trim();
            Text = String();
            InvalidateMeasure();
            if (tag.IsEmpty()) { return; }
            AddTag(tag);
        }

        /// <summary>第 index 个标签的矩形（表面坐标）。</summary>
        /// <param name="index">标签下标。</param>
        /// <returns>标签矩形；越界为空。</returns>
        [[nodiscard]] UiRect GetTagRect(Int32 index) const
        {
            const LayoutResult layout = ComputeLayout(finalRect.X, finalRect.Y,
                                                      finalRect.Width);
            if (index < 0 || static_cast<SizeType>(index) >= layout.TagRects.size())
            {
                return UiRect();
            }
            return layout.TagRects[static_cast<SizeType>(index)];
        }

        /// <summary>第 index 个标签的关闭叉命中区。</summary>
        /// <param name="index">标签下标。</param>
        /// <returns>关闭区；越界为空。</returns>
        [[nodiscard]] UiRect GetTagCloseRect(Int32 index) const
        {
            const UiRect tag = GetTagRect(index);
            if (tag.Width <= 14) { return UiRect(); }
            return UiRect(tag.X + tag.Width - 14, tag.Y + 2, 12, tag.Height - 4);
        }

        /// <summary>输入区矩形。</summary>
        /// <returns>输入区。</returns>
        [[nodiscard]] UiRect GetInputRect() const
        {
            return ComputeLayout(finalRect.X, finalRect.Y, finalRect.Width).InputRect;
        }

        /// <summary>测量：按可用宽度模拟折行，得出总高。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 width = available.Width > 0 ? available.Width : 220;
            const LayoutResult layout = ComputeLayout(0, 0, width);
            return UiSize(width, layout.Height);
        }

        /// <summary>鼠标按下：点击标签关闭叉删除，其余区域只消费事件。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Button != UiMouseButton::Left || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            if (!IsReadOnly)
            {
                for (Int32 index = 0; index < static_cast<Int32>(Tags.Count()); ++index)
                {
                    if (!GetTagCloseRect(index).Contains(args.Position)) { continue; }
                    RemoveTag(index);
                    return true;
                }
            }
            return true;
        }

        /// <summary>键盘：字符追加、退格删除、回车/逗号提交、Esc 清空缓冲。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || IsReadOnly) { return false; }
            if (args.Key == UiKey::Backspace)
            {
                if (!Text.IsEmpty())
                {
                    Text = Text.SubString(0, Text.Length() - 1);
                    InvalidateMeasure();
                }
                else if (!Tags.IsEmpty())
                {
                    RemoveTag(static_cast<Int32>(Tags.Count() - 1));
                }
                return true;
            }
            if (args.Key == UiKey::Enter)
            {
                CommitInput();
                return true;
            }
            if (args.Key == UiKey::Escape)
            {
                if (Text.IsEmpty()) { return false; }
                Text = String();
                InvalidateMeasure();
                return true;
            }
            if (args.Character == ',')
            {
                CommitInput();
                return true;
            }
            if (args.Character >= 32 && args.Character < 127)
            {
                Text.Append(args.Character);
                InvalidateMeasure();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>渲染：边框 + 标签（含关闭叉）+ 输入区文本/占位。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRoundedRectangle(finalRect, BackgroundColor, CornerRadius);
            if (BorderThickness > 0 && !BorderColor.IsTransparent())
            {
                context.DrawRoundedRectangleOutline(finalRect, BorderColor, CornerRadius,
                                                   BorderThickness);
            }
            const LayoutResult layout = ComputeLayout(finalRect.X, finalRect.Y,
                                                      finalRect.Width);
            const Int32 tagTextHeight = GuiFontMetrics::MeasureHeight(1);
            for (SizeType index = 0; index < layout.TagRects.size(); ++index)
            {
                const UiRect& tag = layout.TagRects[index];
                context.FillRoundedRectangle(tag, TagBackground, 4);
                const String& label = Tags[index];
                context.DrawText(label.View(), tag.X + 6,
                                 tag.Y + (tag.Height - tagTextHeight) / 2,
                                 TagForeground, 1);
                const Int32 x0 = tag.X + tag.Width - 11;
                const Int32 y0 = tag.Y + (tag.Height - 7) / 2;
                context.DrawLine(x0, y0, x0 + 7, y0 + 7, TagForeground);
                context.DrawLine(x0 + 7, y0, x0, y0 + 7, TagForeground);
            }
            const UiRect input = layout.InputRect;
            if (input.Width > 0)
            {
                const bool empty = Text.IsEmpty();
                const String& label = empty ? Placeholder : Text;
                const Drawing::Color color = empty ? PlaceholderColor : Foreground;
                context.DrawText(label.View(), input.X + 2,
                                 input.Y + (input.Height - tagTextHeight) / 2, color, 1);
            }
        }

    private:
        /// <summary>一次布局结果。</summary>
        struct LayoutResult final
        {
            /// <summary>各标签矩形。</summary>
            std::vector<UiRect> TagRects;
            /// <summary>输入区矩形。</summary>
            UiRect InputRect;
            /// <summary>总高度。</summary>
            Int32 Height = 0;
        };

        /// <summary>按给定宽度模拟折行布局。</summary>
        /// <param name="originX">原点 X。</param>
        /// <param name="originY">原点 Y。</param>
        /// <param name="width">可用宽度。</param>
        /// <returns>布局结果。</returns>
        [[nodiscard]] LayoutResult ComputeLayout(Int32 originX, Int32 originY,
                                                 Int32 width) const
        {
            LayoutResult layout;
            const Int32 spacing = Spacing > 0 ? Spacing : 0;
            const Int32 tagHeight = TagHeight < 12 ? 12 : TagHeight;
            const Int32 left = originX + Padding.Left;
            const Int32 right = originX + width - Padding.Right;
            Int32 cursorX = left;
            Int32 rowTop = originY + Padding.Top;
            for (const String& tag : Tags)
            {
                const Int32 tagWidth =
                    GuiFontMetrics::MeasureWidth(tag.View(), 1) + 24;
                if (cursorX > left && right > left && cursorX + tagWidth > right)
                {
                    cursorX = left;
                    rowTop += tagHeight + spacing;
                }
                layout.TagRects.push_back(
                    UiRect(cursorX, rowTop, tagWidth, tagHeight));
                cursorX += tagWidth + spacing;
            }
            const Int32 minimumInput = 60;
            if (cursorX > left && right > left && cursorX + minimumInput > right)
            {
                cursorX = left;
                rowTop += tagHeight + spacing;
            }
            const Int32 inputWidth = right > cursorX ? right - cursorX
                                                     : minimumInput;
            layout.InputRect = UiRect(cursorX, rowTop, inputWidth, tagHeight);
            layout.Height = rowTop + tagHeight + Padding.Bottom - originY;
            return layout;
        }

        /// <summary>触发标签集合变化回调。</summary>
        void NotifyChanged()
        {
            if (TagsChanged != nullptr)
            {
                TagsChanged(*this);
            }
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WIDGETS_H
