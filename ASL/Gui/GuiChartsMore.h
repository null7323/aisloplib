#pragma once
#ifndef ASL_GUI_CHARTS_MORE_H
#define ASL_GUI_CHARTS_MORE_H

// ============================================================================
//  ASL/Gui/GuiChartsMore.h
//  进阶图表：折线图、热力图与半圆仪表
//
//  背景
//  --------------------------------------------------------------------------
//  在 GuiCharts.h 的 Sparkline / BarChart / DonutChart 之外补充：
//    * LineChart   —— 带水平网格线、可选面积与数据点标记的折线图，
//                     适合趋势面板与监控卡片；
//    * Heatmap     —— 二维强度矩阵，低/高两色之间按“四舍五入到 16 级”
//                     插值，用于日历热力、请求分布等；
//    * GaugeChart  —— 半圆仪表，Value 取 0..1，支持刻度与说明文字。
//  三者都只依赖 RenderContext 的矩形、线条与文本绘制。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 空数据只绘制背景；值域相等按 1 处理，避免除零；
//  * 负值在热力图中按 0 处理，仪表盘 Value 自动钳制到 0..1；
//  * 尺寸不足以容纳内容时跳过绘制，不抛异常；
//  * 所有控件不持有外部数据所有权，渲染前调用方更新向量即可。
// ============================================================================

#include "Gui.h"

#include <cmath>
#include <vector>

namespace ASL::Gui
{
    /// <summary>带网格与标记的折线图。</summary>
    class LineChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "LineChart"; }

        /// <summary>数据点。</summary>
        std::vector<double> Values;
        /// <summary>折线颜色。</summary>
        Drawing::Color Stroke = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>面积填充色（Transparent = 不填充）。</summary>
        Drawing::Color Fill = Drawing::Color::Transparent;
        /// <summary>网格线颜色。</summary>
        Drawing::Color GridColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>数据点标记颜色。</summary>
        Drawing::Color MarkerColor = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>折线宽度。</summary>
        Int32 LineThickness = 2;
        /// <summary>标记半宽（0 = 不画标记）。</summary>
        Int32 MarkerSize = 3;
        /// <summary>水平网格分段数。</summary>
        Int32 GridDivisions = 4;
        /// <summary>是否显示网格。</summary>
        bool ShowGrid = true;
        /// <summary>是否自动计算值域。</summary>
        bool AutoRange = true;
        /// <summary>固定最小值。</summary>
        double Minimum = 0.0;
        /// <summary>固定最大值。</summary>
        double Maximum = 1.0;

        /// <summary>构造 <c>LineChart</c>：按参数初始化实例。</summary>
        LineChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 120;
        }

        /// <summary>主题强调色（折线与半透明面积）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            Stroke = color;
            Fill = Drawing::Color::FromArgb(0x33u, color.R, color.G, color.B);
        }

        /// <summary>测量：默认 240×120。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 120);
        }

        /// <summary>渲染网格、面积、折线与标记。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 inset = 8;
            const Int32 left = finalRect.X + inset;
            const Int32 top = finalRect.Y + inset;
            const Int32 width = finalRect.Width - inset * 2;
            const Int32 height = finalRect.Height - inset * 2;
            if (width < 8 || height < 8)
            {
                return;
            }
            if (ShowGrid && GridDivisions > 0 && !GridColor.IsTransparent())
            {
                for (Int32 line = 0; line <= GridDivisions; ++line)
                {
                    const Int32 y = top + height * line / GridDivisions;
                    context.DrawLine(left, y, left + width - 1, y, GridColor);
                }
            }
            if (Values.size() < 2)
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
            const double range = (maximum > minimum) ? (maximum - minimum) : 1.0;
            std::vector<UiPoint> points;
            points.reserve(Values.size());
            for (SizeType index = 0; index < Values.size(); ++index)
            {
                double fraction = (Values[index] - minimum) / range;
                if (fraction < 0.0) { fraction = 0.0; }
                if (fraction > 1.0) { fraction = 1.0; }
                const Int32 x = left + static_cast<Int32>(
                                           static_cast<double>(index)
                                           * (width - 1)
                                           / static_cast<double>(Values.size() - 1));
                const Int32 y = top + height - 1 -
                                static_cast<Int32>(fraction * (height - 1));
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
                        const double ratio =
                            (span > 0) ? static_cast<double>(step) / span : 0.0;
                        const Int32 y =
                            a.Y + static_cast<Int32>(ratio * (b.Y - a.Y));
                        context.FillRectangle(UiRect(a.X + step, y, 1, bottom - y),
                                              Fill);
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
            if (MarkerSize > 0 && !MarkerColor.IsTransparent())
            {
                const Int32 size = MarkerSize * 2 + 1;
                for (const UiPoint& point : points)
                {
                    context.FillRectangle(
                        UiRect(point.X - MarkerSize, point.Y - MarkerSize,
                               size, size),
                        MarkerColor);
                }
            }
        }
    };

    /// <summary>二维强度热力图。</summary>
    class Heatmap final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Heatmap"; }

        /// <summary>按行优先排列的单元格数据。</summary>
        std::vector<double> Values;
        /// <summary>列数（0 = 按数据量开方自动）。</summary>
        Int32 Columns = 0;
        /// <summary>行数（0 = 按列数向上取整自动）。</summary>
        Int32 Rows = 0;
        /// <summary>最小值颜色。</summary>
        Drawing::Color LowColor = Drawing::Color::FromArgb(0xFF1E3A8Au);
        /// <summary>最大值颜色。</summary>
        Drawing::Color HighColor = Drawing::Color::FromArgb(0xFFF97316u);
        /// <summary>是否自动计算值域。</summary>
        bool AutoRange = true;
        /// <summary>固定最小值。</summary>
        double Minimum = 0.0;
        /// <summary>固定最大值。</summary>
        double Maximum = 1.0;
        /// <summary>单元格间距。</summary>
        Int32 Gap = 2;
        /// <summary>单元格圆角。</summary>
        Int32 CornerRadius = 2;

        /// <summary>构造 <c>Heatmap</c>：按参数初始化实例。</summary>
        Heatmap()
        {
            DesiredWidth = 240;
            DesiredHeight = 120;
        }

        /// <summary>主题强调色作为高值颜色。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            HighColor = color;
        }

        /// <summary>测量：默认 240×120。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 120);
        }

        /// <summary>渲染单元格。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Values.empty())
            {
                return;
            }
            Int32 columns = Columns;
            if (columns <= 0)
            {
                columns = static_cast<Int32>(std::ceil(
                    std::sqrt(static_cast<double>(Values.size()))));
            }
            if (columns <= 0)
            {
                return;
            }
            Int32 rows = Rows;
            if (rows <= 0)
            {
                rows = static_cast<Int32>(
                    (Values.size() + static_cast<SizeType>(columns) - 1)
                    / static_cast<SizeType>(columns));
            }
            if (rows <= 0)
            {
                return;
            }
            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            const Int32 gap = Gap < 0 ? 0 : Gap;
            const Int32 cellWidth = (width - gap * (columns - 1)) / columns;
            const Int32 cellHeight = (height - gap * (rows - 1)) / rows;
            if (cellWidth <= 0 || cellHeight <= 0)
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
            const double range = (maximum > minimum) ? (maximum - minimum) : 1.0;
            for (SizeType index = 0; index < Values.size(); ++index)
            {
                const Int32 column = static_cast<Int32>(index) % columns;
                const Int32 row = static_cast<Int32>(index) / columns;
                if (row >= rows)
                {
                    break;
                }
                double fraction = (Values[index] - minimum) / range;
                if (fraction < 0.0) { fraction = 0.0; }
                if (fraction > 1.0) { fraction = 1.0; }
                // 量化到 16 级，避免浮点抖动导致同值不同色
                const UInt32 level = static_cast<UInt32>(fraction * 16.0 + 0.5);
                const UInt32 weight = level * 255u / 16u;
                const Int32 x = left + column * (cellWidth + gap);
                const Int32 y = top + row * (cellHeight + gap);
                context.FillRoundedRectangle(
                    UiRect(x, y, cellWidth, cellHeight),
                    Mix(LowColor, HighColor, weight),
                    CornerRadius < 0 ? 0 : CornerRadius);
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

    /// <summary>半圆仪表盘。</summary>
    class GaugeChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "GaugeChart"; }

        /// <summary>当前值（0..1，负值按 0、超过 1 按 1）。</summary>
        Float32 Value = 0.0f;
        /// <summary>轨道颜色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>指示弧颜色。</summary>
        Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>刻度颜色。</summary>
        Drawing::Color TickColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>环厚度（像素）。</summary>
        Int32 Thickness = 8;
        /// <summary>是否绘制 0/25/50/75/100 五道刻度。</summary>
        bool ShowTicks = true;
        /// <summary>底部说明文字。</summary>
        String Caption;
        /// <summary>说明文字颜色。</summary>
        Drawing::Color CaptionColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>说明文字缩放。</summary>
        Int32 CaptionScale = 1;

        /// <summary>构造 <c>GaugeChart</c>：按参数初始化实例。</summary>
        GaugeChart()
        {
            DesiredWidth = 160;
            DesiredHeight = 96;
        }

        /// <summary>主题强调色（指示弧）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            IndicatorColor = color;
        }

        /// <summary>主题前景色（说明文字）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            CaptionColor = color;
        }

        /// <summary>测量：默认 160×96。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(160, 96);
        }

        /// <summary>渲染半圆轨道、指示弧、刻度与说明文字。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 width = finalRect.Width;
            const Int32 height = finalRect.Height;
            if (width < 16 || height < 16 || Thickness <= 0)
            {
                return;
            }
            const Int32 captionHeight =
                Caption.IsEmpty() ? 0 : GuiFontMetrics::MeasureHeight(CaptionScale);
            const Int32 availableHeight = height - captionHeight;
            // 圆心放在底部中间，半径同时受宽高约束
            const Int32 centerX = finalRect.X + width / 2;
            const Int32 centerY = finalRect.Y + availableHeight - 2;
            Int32 outer = (width - 8) / 2;
            const Int32 vertical = availableHeight - 6;
            if (vertical < outer) { outer = vertical; }
            if (outer <= 0)
            {
                return;
            }
            Int32 inner = outer - Thickness;
            if (inner < 0) { inner = 0; }
            Float32 value = Value;
            if (!(value > 0.0f)) { value = 0.0f; }
            if (value > 1.0f) { value = 1.0f; }
            const double outerSquared = static_cast<double>(outer) * outer;
            const double innerSquared = static_cast<double>(inner) * inner;
            const double pi = 3.14159265358979323846;
            const Int32 top = centerY - outer;
            const Int32 bottom = centerY;
            const Int32 left = centerX - outer;
            const Int32 right = centerX + outer;
            for (Int32 y = top; y <= bottom; ++y)
            {
                const double dy = static_cast<double>(centerY - y);
                for (Int32 x = left; x <= right; ++x)
                {
                    const double dx = static_cast<double>(x - centerX);
                    const double distance = dx * dx + dy * dy;
                    if (distance > outerSquared || distance < innerSquared)
                    {
                        continue;
                    }
                    const double angle = std::atan2(dy, dx);
                    const double fraction = angle / pi;
                    const Drawing::Color color =
                        (fraction <= static_cast<double>(value))
                            ? IndicatorColor
                            : TrackColor;
                    context.FillRectangle(UiRect(x, y, 1, 1), color);
                }
            }
            if (ShowTicks && !TickColor.IsTransparent())
            {
                for (Int32 tick = 0; tick <= 4; ++tick)
                {
                    const double angle = pi * (1.0 - tick / 4.0);
                    const Int32 x0 = centerX + static_cast<Int32>(
                                                   static_cast<double>(outer)
                                                   * std::cos(angle));
                    const Int32 y0 = centerY - static_cast<Int32>(
                                                   static_cast<double>(outer)
                                                   * std::sin(angle));
                    const Int32 x1 = centerX + static_cast<Int32>(
                                                   static_cast<double>(outer + 3)
                                                   * std::cos(angle));
                    const Int32 y1 = centerY - static_cast<Int32>(
                                                   static_cast<double>(outer + 3)
                                                   * std::sin(angle));
                    context.DrawLine(x0, y0, x1, y1, TickColor);
                }
            }
            if (!Caption.IsEmpty())
            {
                const Int32 textWidth =
                    GuiFontMetrics::MeasureWidth(Caption.View(), CaptionScale);
                context.DrawText(Caption.View(),
                                 centerX - textWidth / 2,
                                 finalRect.Y + height - captionHeight,
                                 CaptionColor, CaptionScale);
            }
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_CHARTS_MORE_H
