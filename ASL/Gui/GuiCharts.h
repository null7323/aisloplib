#pragma once
#ifndef ASL_GUI_CHARTS_H
#define ASL_GUI_CHARTS_H

// ============================================================================
//  ASL/Gui/GuiCharts.h
//  WPF 风格轻量图表控件：Sparkline / BarChart / DonutChart
//
//  背景
//  --------------------------------------------------------------------------
//  三个控件都直接使用 RenderContext 的线条、圆角矩形与圆角渐变：
//    * Sparkline  —— 折线 + 可选面积填充，自动或固定值域；
//    * BarChart    —— 等宽柱状图，支持纯色或垂直渐变与圆角；
//    * DonutChart  —— 环形分段图，中心可放总计文本。
//  数据均为 double 向量，绘制在自身矩形内并留出 4 像素安全边距。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 空数据只画背景；值域相等时按 1 处理，避免除零；
//  * 负值在柱状图/环图中按 0 处理；环图总权重为 0 时只画轨道；
//  * 尺寸不足以容纳数据时跳过绘制，不抛异常；
//  * 不持有数据所有权，调用方在渲染前更新向量即可。
// ============================================================================

#include "Gui.h"

#include <cmath>
#include <vector>

namespace ASL::Gui
{
    /// <summary>折线/面积图。</summary>
    class Sparkline final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Sparkline"; }

        /// <summary>数据点。</summary>
        std::vector<double> Values;
        /// <summary>线色。</summary>
        Drawing::Color Stroke = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>面积填充色（Transparent = 不填充）。</summary>
        Drawing::Color Fill = Drawing::Color::Transparent;
        /// <summary>线宽。</summary>
        Int32 LineThickness = 2;
        /// <summary>是否自动计算值域。</summary>
        bool AutoRange = true;
        /// <summary>固定最小值（AutoRange=false 时使用）。</summary>
        double Minimum = 0.0;
        /// <summary>固定最大值。</summary>
        double Maximum = 1.0;

        /// <summary>构造 <c>Sparkline</c>：按参数初始化实例。</summary>
        Sparkline()
        {
            DesiredWidth = 120;
            DesiredHeight = 36;
        }

        /// <summary>主题强调色（线色 + 半透明面积）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            Stroke = color;
            Fill = Drawing::Color::FromArgb(0x33u, color.R, color.G, color.B);
        }

        /// <summary>测量：默认 120×36。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(120, 36);
        }

        /// <summary>渲染折线与可选面积。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Values.size() < 2)
            {
                return;
            }
            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            if (width < 8 || height < 8)
            {
                return;
            }
            double minimum = Minimum;
            double maximum = Maximum;
            if (AutoRange)
            {
                minimum = Values[0];
                maximum = Values[0];
                for (double value : Values)
                {
                    if (value < minimum) { minimum = value; }
                    if (value > maximum) { maximum = value; }
                }
            }
            const double range =
                (maximum > minimum) ? (maximum - minimum) : 1.0;
            std::vector<UiPoint> points;
            points.reserve(Values.size());
            for (SizeType index = 0; index < Values.size(); ++index)
            {
                const double fraction =
                    (Values[index] - minimum) / range;
                const Int32 x = left + static_cast<Int32>(
                                           static_cast<double>(index)
                                           * (width - 1)
                                           / static_cast<double>(Values.size() - 1));
                Int32 y = top + height - 1 -
                          static_cast<Int32>(fraction * (height - 1));
                if (y < top) { y = top; }
                if (y > top + height - 1) { y = top + height - 1; }
                points.push_back(UiPoint(x, y));
            }
            if (!Fill.IsTransparent())
            {
                const Int32 bottom = top + height;
                for (SizeType index = 0; index + 1 < points.size(); ++index)
                {
                    const UiPoint& a = points[index];
                    const UiPoint& b = points[index + 1];
                    const Int32 span = (b.X > a.X) ? (b.X - a.X) : 0;
                    for (Int32 step = 0; step <= span; ++step)
                    {
                        const double ratio = (span > 0)
                                                 ? static_cast<double>(step) / span
                                                 : 0.0;
                        const Int32 y = a.Y + static_cast<Int32>(
                                                   ratio * (b.Y - a.Y));
                        context.FillRectangle(
                            UiRect(a.X + step, y, 1, bottom - y), Fill);
                    }
                }
            }
            for (SizeType index = 0; index + 1 < points.size(); ++index)
            {
                for (Int32 offset = 0; offset < LineThickness; ++offset)
                {
                    context.DrawLine(points[index].X,
                                     points[index].Y + offset,
                                     points[index + 1].X,
                                     points[index + 1].Y + offset, Stroke);
                }
            }
        }
    };

    /// <summary>柱状图。</summary>
    class BarChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "BarChart"; }

        /// <summary>数据。</summary>
        std::vector<double> Values;
        /// <summary>纯色柱色（渐变未设置时使用）。</summary>
        Drawing::Color BarColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>渐变顶部（Empty = 不用渐变）。</summary>
        Drawing::Color BarTop = Drawing::Color::Empty;
        /// <summary>渐变底部。</summary>
        Drawing::Color BarBottom = Drawing::Color::Empty;
        /// <summary>柱间距。</summary>
        Int32 Gap = 6;
        /// <summary>柱圆角。</summary>
        Int32 CornerRadius = 4;

        /// <summary>构造 <c>BarChart</c>：按参数初始化实例。</summary>
        BarChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 96;
        }

        /// <summary>主题强调色（纯色柱）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            BarColor = color;
            BarTop = Drawing::Color::Empty;
            BarBottom = Drawing::Color::Empty;
        }

        /// <summary>测量：默认 240×96。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 96);
        }

        /// <summary>渲染柱状图。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Values.empty())
            {
                return;
            }
            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            if (width <= 0 || height <= 0)
            {
                return;
            }
            double maximum = 0.0;
            for (double value : Values)
            {
                if (value > maximum) { maximum = value; }
            }
            if (maximum <= 0.0)
            {
                return;
            }
            const Int32 count = static_cast<Int32>(Values.size());
            const Int32 available =
                width - Gap * (count > 1 ? count - 1 : 0);
            const Int32 barWidth = available / count;
            if (barWidth <= 0)
            {
                return;
            }
            for (Int32 index = 0; index < count; ++index)
            {
                double value = Values[static_cast<SizeType>(index)];
                if (value < 0.0) { value = 0.0; }
                Int32 barHeight = static_cast<Int32>(
                    value / maximum * static_cast<double>(height));
                if (barHeight < 1 && value > 0.0)
                {
                    barHeight = 1;
                }
                const Int32 x = left + index * (barWidth + Gap);
                const Int32 y = top + height - barHeight;
                if (!BarTop.IsEmpty() || !BarBottom.IsEmpty())
                {
                    context.FillRoundedVerticalGradient(
                        UiRect(x, y, barWidth, barHeight), BarTop,
                        BarBottom, CornerRadius);
                }
                else
                {
                    context.FillRoundedRectangle(
                        UiRect(x, y, barWidth, barHeight), BarColor,
                        CornerRadius);
                }
            }
        }
    };

    /// <summary>环形分段图。</summary>
    class DonutChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "DonutChart"; }

        /// <summary>各段权重。</summary>
        std::vector<double> Values;
        /// <summary>各段颜色（不足时循环使用默认色）。</summary>
        std::vector<Drawing::Color> Colors;
        /// <summary>轨道底色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>环厚度。</summary>
        Int32 Thickness = 14;
        /// <summary>中心文本。</summary>
        String CenterText;
        /// <summary>中心文本色。</summary>
        Drawing::Color CenterTextColor = Drawing::Color::White;
        /// <summary>中心文本缩放。</summary>
        Int32 CenterTextScale = 2;

        /// <summary>构造 <c>DonutChart</c>：按参数初始化实例。</summary>
        DonutChart()
        {
            DesiredWidth = 120;
            DesiredHeight = 120;
        }

        /// <summary>主题前景色（中心文本）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            CenterTextColor = color;
        }

        /// <summary>主题强调色（生成四档分段色）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            Colors.clear();
            Colors.push_back(color);
            Colors.push_back(Mix(color, Drawing::Color::White, 48));
            Colors.push_back(Mix(color, Drawing::Color::Black, 40));
            Colors.push_back(Mix(color, Drawing::Color::White, 96));
        }

        /// <summary>测量：默认 120×120。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(120, 120);
        }

        /// <summary>渲染环图。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 size = (finalRect.Width < finalRect.Height)
                                   ? finalRect.Width
                                   : finalRect.Height;
            if (size < 16 || Thickness <= 0)
            {
                return;
            }
            const Int32 centerX = finalRect.X + finalRect.Width / 2;
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            const Int32 outer = size / 2 - 2;
            Int32 inner = outer - Thickness;
            if (inner < 0)
            {
                inner = 0;
            }
            const double outerSquared =
                static_cast<double>(outer) * outer;
            const double innerSquared =
                static_cast<double>(inner) * inner;
            double total = 0.0;
            for (double value : Values)
            {
                if (value > 0.0) { total += value; }
            }
            const Int32 top = centerY - outer;
            const Int32 bottom = centerY + outer;
            const Int32 left = centerX - outer;
            const Int32 right = centerX + outer;
            for (Int32 y = top; y <= bottom; ++y)
            {
                const double dy = static_cast<double>(y - centerY);
                for (Int32 x = left; x <= right; ++x)
                {
                    const double dx = static_cast<double>(x - centerX);
                    const double distance = dx * dx + dy * dy;
                    if (distance > outerSquared || distance < innerSquared)
                    {
                        continue;
                    }
                    Drawing::Color color = TrackColor;
                    if (total > 0.0)
                    {
                        double angle = std::atan2(dy, dx)
                                       + 3.14159265358979323846 / 2.0;
                        if (angle < 0.0)
                        {
                            angle += 3.14159265358979323846 * 2.0;
                        }
                        const double fraction =
                            angle / (3.14159265358979323846 * 2.0);
                        double accumulated = 0.0;
                        for (SizeType index = 0; index < Values.size();
                             ++index)
                        {
                            const double value = Values[index] > 0.0
                                                     ? Values[index]
                                                     : 0.0;
                            accumulated += value / total;
                            if (fraction <= accumulated)
                            {
                                if (!Colors.empty())
                                {
                                    color = Colors[index % Colors.size()];
                                }
                                else
                                {
                                    const Drawing::Color palette[4] = {
                                        Drawing::Color::FromArgb(0xFF4F8CFFu),
                                        Drawing::Color::FromArgb(0xFF7C3AEDu),
                                        Drawing::Color::FromArgb(0xFF22C55Eu),
                                        Drawing::Color::FromArgb(0xFFF59E0Bu)};
                                    color = palette[index % 4];
                                }
                                break;
                            }
                        }
                    }
                    context.FillRectangle(UiRect(x, y, 1, 1), color);
                }
            }
            if (!CenterText.IsEmpty())
            {
                const Int32 textWidth =
                    GuiFontMetrics::MeasureWidth(CenterText.View(), CenterTextScale);
                const Int32 textHeight =
                    GuiFontMetrics::MeasureHeight(CenterTextScale);
                context.DrawText(CenterText.View(),
                                 centerX - textWidth / 2,
                                 centerY - textHeight / 2,
                                 CenterTextColor, CenterTextScale);
            }
        }

    private:
        /// <summary>颜色混合（weight 0..255 向 other）。</summary>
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
}  // namespace ASL::Gui

#endif  // ASL_GUI_CHARTS_H
