#pragma once
#ifndef ASL_GUI_CHARTS_ADVANCED_H
#define ASL_GUI_CHARTS_ADVANCED_H

// ============================================================================
//  ASL/Gui/GuiChartsAdvanced.h
//  进阶数据图表：散点图、堆叠柱状图与瀑布图
//
//  背景
//  --------------------------------------------------------------------------
//  在折线/柱状/环图之外补齐三类分析型图表：
//    * ScatterPlot   —— 二维散点，带水平/垂直网格，自动或固定双轴值域；
//    * StackedBarChart —— 多系列堆叠柱，按组求和归一化，颜色可循环；
//    * WaterfallChart  —— 增量瀑布图，正负增量分段着色，可附起始/总计柱
//                         与连接线。
//  三者均直接使用 RenderContext 的矩形与线条绘制。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 空数据只画背景；值域相等按 1 处理，避免除零；
//  * 负值在堆叠图中按 0 处理；瀑布图允许负增量，但柱体从零基线展开；
//  * 尺寸不足时跳过绘制；所有数据由调用方持有，控件只读。
// ============================================================================

#include "Gui.h"

#include <algorithm>
#include <vector>

namespace ASL::Gui
{
    /// <summary>散点。</summary>
    struct ScatterPoint final
    {
        /// <summary>横轴值。</summary>
        double X = 0.0;
        /// <summary>纵轴值。</summary>
        double Y = 0.0;
    };

    /// <summary>二维散点图。</summary>
    class ScatterPlot final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ScatterPlot"; }

        /// <summary>数据点。</summary>
        std::vector<ScatterPoint> Points;
        /// <summary>点颜色。</summary>
        Drawing::Color PointColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>点半宽（0 = 不绘制）。</summary>
        Int32 PointSize = 2;
        /// <summary>网格颜色。</summary>
        Drawing::Color GridColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>是否显示网格。</summary>
        bool ShowGrid = true;
        /// <summary>网格分段数（横纵相同）。</summary>
        Int32 GridDivisions = 4;
        /// <summary>是否自动计算双轴值域。</summary>
        bool AutoRange = true;
        /// <summary>固定横轴最小值。</summary>
        double MinX = 0.0;
        /// <summary>固定横轴最大值。</summary>
        double MaxX = 1.0;
        /// <summary>固定纵轴最小值。</summary>
        double MinY = 0.0;
        /// <summary>固定纵轴最大值。</summary>
        double MaxY = 1.0;

        /// <summary>构造 <c>ScatterPlot</c>：按参数初始化实例。</summary>
        ScatterPlot()
        {
            DesiredWidth = 240;
            DesiredHeight = 160;
        }

        /// <summary>主题强调色（点）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            PointColor = color;
        }

        /// <summary>测量：默认 240×160。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 160);
        }

        /// <summary>渲染网格与散点。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 left = finalRect.X + 8;
            const Int32 top = finalRect.Y + 8;
            const Int32 width = finalRect.Width - 16;
            const Int32 height = finalRect.Height - 16;
            if (width < 8 || height < 8)
            {
                return;
            }
            if (ShowGrid && GridDivisions > 0 && !GridColor.IsTransparent())
            {
                for (Int32 line = 0; line <= GridDivisions; ++line)
                {
                    const Int32 y = top + height * line / GridDivisions;
                    const Int32 x = left + width * line / GridDivisions;
                    context.DrawLine(left, y, left + width - 1, y, GridColor);
                    context.DrawLine(x, top, x, top + height - 1, GridColor);
                }
            }
            if (Points.empty() || PointSize < 0)
            {
                return;
            }
            double minX = MinX;
            double maxX = MaxX;
            double minY = MinY;
            double maxY = MaxY;
            if (AutoRange)
            {
                minX = Points[0].X;
                maxX = Points[0].X;
                minY = Points[0].Y;
                maxY = Points[0].Y;
                for (const ScatterPoint& point : Points)
                {
                    if (point.X < minX) { minX = point.X; }
                    if (point.X > maxX) { maxX = point.X; }
                    if (point.Y < minY) { minY = point.Y; }
                    if (point.Y > maxY) { maxY = point.Y; }
                }
            }
            const double rangeX = (maxX > minX) ? (maxX - minX) : 1.0;
            const double rangeY = (maxY > minY) ? (maxY - minY) : 1.0;
            const Int32 size = PointSize * 2 + 1;
            for (const ScatterPoint& point : Points)
            {
                double fractionX = (point.X - minX) / rangeX;
                double fractionY = (point.Y - minY) / rangeY;
                if (fractionX < 0.0) { fractionX = 0.0; }
                if (fractionX > 1.0) { fractionX = 1.0; }
                if (fractionY < 0.0) { fractionY = 0.0; }
                if (fractionY > 1.0) { fractionY = 1.0; }
                const Int32 x = left + static_cast<Int32>(
                                           fractionX * (width - 1));
                const Int32 y = top + height - 1 - static_cast<Int32>(
                                                   fractionY * (height - 1));
                context.FillRectangle(
                    UiRect(x - PointSize, y - PointSize, size, size),
                    PointColor);
            }
        }
    };

    /// <summary>堆叠柱状图。</summary>
    class StackedBarChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "StackedBarChart"; }

        /// <summary>系列数据：Series[系列][分组]，不足的末尾按 0 处理。</summary>
        std::vector<std::vector<double>> Series;
        /// <summary>系列颜色（不足时循环默认调色板）。</summary>
        std::vector<Drawing::Color> Colors;
        /// <summary>组间距。</summary>
        Int32 Gap = 6;
        /// <summary>柱圆角。</summary>
        Int32 CornerRadius = 3;

        /// <summary>构造 <c>StackedBarChart</c>：按参数初始化实例。</summary>
        StackedBarChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 140;
        }

        /// <summary>主题强调色（单系列或第一系列）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            if (Colors.empty())
            {
                Colors.push_back(color);
            }
            else
            {
                Colors[0] = color;
            }
        }

        /// <summary>测量：默认 240×140。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 140);
        }

        /// <summary>渲染堆叠柱。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Series.empty())
            {
                return;
            }
            SizeType groups = 0;
            for (const std::vector<double>& values : Series)
            {
                if (values.size() > groups) { groups = values.size(); }
            }
            if (groups == 0)
            {
                return;
            }
            double maximum = 0.0;
            for (SizeType group = 0; group < groups; ++group)
            {
                double total = 0.0;
                for (const std::vector<double>& values : Series)
                {
                    if (group < values.size() && values[group] > 0.0)
                    {
                        total += values[group];
                    }
                }
                if (total > maximum) { maximum = total; }
            }
            if (maximum <= 0.0)
            {
                return;
            }
            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            const Int32 groupCount = static_cast<Int32>(groups);
            const Int32 gap = Gap < 0 ? 0 : Gap;
            const Int32 barWidth =
                (width - gap * (groupCount > 1 ? groupCount - 1 : 0))
                / groupCount;
            if (barWidth <= 0 || height <= 0)
            {
                return;
            }
            for (Int32 group = 0; group < groupCount; ++group)
            {
                const Int32 x = left + group * (barWidth + gap);
                Int32 cursorY = top + height;
                for (SizeType series = 0; series < Series.size(); ++series)
                {
                    const std::vector<double>& values = Series[series];
                    if (static_cast<SizeType>(group) >= values.size())
                    {
                        continue;
                    }
                    double value = values[static_cast<SizeType>(group)];
                    if (value <= 0.0) { continue; }
                    Int32 barHeight = static_cast<Int32>(
                        value / maximum * static_cast<double>(height));
                    if (barHeight < 1)
                    {
                        barHeight = 1;
                    }
                    cursorY -= barHeight;
                    if (cursorY < top) { cursorY = top; }
                    context.FillRoundedRectangle(
                        UiRect(x, cursorY, barWidth, barHeight),
                        SeriesColor(series), CornerRadius);
                }
            }
        }

    private:
        /// <summary>取系列颜色；不足时循环内置调色板。</summary>
        [[nodiscard]] Drawing::Color SeriesColor(SizeType index) const
        {
            if (!Colors.empty())
            {
                return Colors[index % Colors.size()];
            }
            const Drawing::Color palette[4] = {
                Drawing::Color::FromArgb(0xFF4F8CFFu),
                Drawing::Color::FromArgb(0xFF7C3AEDu),
                Drawing::Color::FromArgb(0xFF22C55Eu),
                Drawing::Color::FromArgb(0xFFF59E0Bu)};
            return palette[index % 4];
        }
    };

    /// <summary>瀑布图中的一段。</summary>
    struct WaterfallBar final
    {
        /// <summary>柱体底部值。</summary>
        double From = 0.0;
        /// <summary>柱体顶部值。</summary>
        double To = 0.0;
        /// <summary>是否为总计柱。</summary>
        bool IsTotal = false;
    };

    /// <summary>增量瀑布图。</summary>
    class WaterfallChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "WaterfallChart"; }

        /// <summary>增量序列。</summary>
        std::vector<double> Deltas;
        /// <summary>起始值（非 0 时绘制起始柱）。</summary>
        double Start = 0.0;
        /// <summary>是否附加总计柱。</summary>
        bool ShowTotal = true;
        /// <summary>正向增量颜色。</summary>
        Drawing::Color PositiveColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        /// <summary>负向增量颜色。</summary>
        Drawing::Color NegativeColor = Drawing::Color::FromArgb(0xFFEF4444u);
        /// <summary>起始/总计柱颜色。</summary>
        Drawing::Color TotalColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>相邻柱之间的连接线颜色。</summary>
        Drawing::Color ConnectorColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>柱间距。</summary>
        Int32 Gap = 4;
        /// <summary>柱圆角。</summary>
        Int32 CornerRadius = 2;

        /// <summary>构造 <c>WaterfallChart</c>：按参数初始化实例。</summary>
        WaterfallChart()
        {
            DesiredWidth = 260;
            DesiredHeight = 140;
        }

        /// <summary>主题强调色（总计柱）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            TotalColor = color;
        }

        /// <summary>测量：默认 260×140。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(260, 140);
        }

        /// <summary>渲染瀑布柱、连接线与总计柱。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const std::vector<WaterfallBar> bars = BuildBars();
            if (bars.empty())
            {
                return;
            }
            double minimum = 0.0;
            double maximum = 0.0;
            for (const WaterfallBar& bar : bars)
            {
                const double low = bar.From < bar.To ? bar.From : bar.To;
                const double high = bar.From > bar.To ? bar.From : bar.To;
                if (low < minimum) { minimum = low; }
                if (high > maximum) { maximum = high; }
            }
            if (maximum <= minimum)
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
            const Int32 count = static_cast<Int32>(bars.size());
            const Int32 gap = Gap < 0 ? 0 : Gap;
            const Int32 barWidth =
                (width - gap * (count > 1 ? count - 1 : 0)) / count;
            if (barWidth <= 0)
            {
                return;
            }
            const double range = maximum - minimum;
            const auto toY = [&](double value) -> Int32
            {
                return top + height - 1 -
                       static_cast<Int32>((value - minimum) / range
                                          * (height - 1));
            };
            for (Int32 index = 0; index < count; ++index)
            {
                const WaterfallBar& bar = bars[static_cast<SizeType>(index)];
                const Int32 x = left + index * (barWidth + gap);
                const Int32 y0 = toY(bar.From);
                const Int32 y1 = toY(bar.To);
                const Int32 barTop = y0 < y1 ? y0 : y1;
                Int32 barHeight = (y0 < y1 ? y1 - y0 : y0 - y1) + 1;
                if (barHeight < 1) { barHeight = 1; }
                Drawing::Color color = TotalColor;
                if (!bar.IsTotal)
                {
                    color = bar.To >= bar.From ? PositiveColor : NegativeColor;
                }
                context.FillRoundedRectangle(
                    UiRect(x, barTop, barWidth, barHeight), color,
                    CornerRadius);
                if (index + 1 < count)
                {
                    const WaterfallBar& next =
                        bars[static_cast<SizeType>(index + 1)];
                    context.DrawLine(x + barWidth, toY(bar.To),
                                     x + barWidth + gap, toY(next.From),
                                     ConnectorColor);
                }
            }
        }

    private:
        /// <summary>展开增量得到柱体序列。</summary>
        [[nodiscard]] std::vector<WaterfallBar> BuildBars() const
        {
            std::vector<WaterfallBar> bars;
            if (Deltas.empty())
            {
                return bars;
            }
            if (Start != 0.0)
            {
                WaterfallBar start;
                start.From = 0.0;
                start.To = Start;
                start.IsTotal = true;
                bars.push_back(start);
            }
            double current = Start;
            for (double delta : Deltas)
            {
                WaterfallBar bar;
                bar.From = current;
                current += delta;
                bar.To = current;
                bars.push_back(bar);
            }
            if (ShowTotal)
            {
                WaterfallBar total;
                total.From = 0.0;
                total.To = current;
                total.IsTotal = true;
                bars.push_back(total);
            }
            return bars;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_CHARTS_ADVANCED_H
