#pragma once
#ifndef ASL_GUI_CHARTS_EXTRA_H
#define ASL_GUI_CHARTS_EXTRA_H

// ============================================================================
//  ASL/Gui/GuiChartsExtra.h
//  转化、分布与金融图表：漏斗图、矩形树图、子弹图、雷达图、气泡图、K 线图、
//  箱线图、甘特图、帕累托图、桑基图、流图、极区图
//
//  背景
//  --------------------------------------------------------------------------
//    * FunnelChart  —— 自上而下逐级收窄的转化漏斗，阶段颜色可指定；
//    * Treemap      —— 按权重递归二分面积的矩形树图，横/纵交替切分；
//    * BulletChart  —— 目标与实际对比：三段区间底、值条与目标竖线；
//    * RadarChart   —— 多轴数据 + 网格环 + 轴标签；
//    * BubbleChart  —— X/Y 坐标 + 尺寸权重，半径按权重线性映射；
//    * CandlestickChart —— 开高低收蜡烛，阳线/阴线着色并绘制影线。
//  所有图表都以自身矩形为绘图区，直接使用 RenderContext。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 负值按 0 处理；权重总和为 0 时按等权重切分；
//  * 漏斗最大值取自数据或显式 Maximum；矩形树图保留输入顺序配色；
//  * 雷达图轴数小于 3、气泡图/ K 线无数据时安全返回；
//  * 尺寸不足时跳过绘制；所有数据由调用方持有，控件只读。
// ============================================================================

#include "Gui.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Gui
{
    /// <summary>转化漏斗。</summary>
    class FunnelChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "FunnelChart"; }

        /// <summary>各阶段数值。</summary>
        std::vector<double> Values;
        /// <summary>阶段颜色（不足时循环默认调色板）。</summary>
        std::vector<Drawing::Color> Colors;
        /// <summary>阶段间距。</summary>
        Int32 Gap = 4;
        /// <summary>阶段圆角。</summary>
        Int32 CornerRadius = 3;
        /// <summary>是否绘制阶段数值文本。</summary>
        bool ShowLabels = false;
        /// <summary>标签颜色。</summary>
        Drawing::Color LabelColor = Drawing::Color::White;
        /// <summary>是否自动取最大值。</summary>
        bool AutoScale = true;
        /// <summary>固定最大值（AutoScale=false 时使用）。</summary>
        double Maximum = 100.0;

        /// <summary>构造 <c>FunnelChart</c>：按参数初始化实例。</summary>
        FunnelChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 160;
        }

        /// <summary>主题强调色（第一段或单色）。</summary>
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

        /// <summary>测量：默认 240×160。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 160);
        }

        /// <summary>渲染居中收窄的阶段条。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Values.empty())
            {
                return;
            }
            double maximum = Maximum;
            if (AutoScale)
            {
                maximum = 0.0;
                for (double value : Values)
                {
                    if (value > maximum) { maximum = value; }
                }
            }
            if (maximum <= 0.0)
            {
                return;
            }
            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            const Int32 count = static_cast<Int32>(Values.size());
            const Int32 gap = Gap < 0 ? 0 : Gap;
            const Int32 stageHeight =
                (height - gap * (count > 1 ? count - 1 : 0)) / count;
            if (width <= 0 || stageHeight <= 0)
            {
                return;
            }
            for (Int32 index = 0; index < count; ++index)
            {
                double value = Values[static_cast<SizeType>(index)];
                if (value < 0.0) { value = 0.0; }
                Int32 barWidth = static_cast<Int32>(
                    value / maximum * static_cast<double>(width));
                if (barWidth < 2 && value > 0.0) { barWidth = 2; }
                const Int32 x = left + (width - barWidth) / 2;
                const Int32 y = top + index * (stageHeight + gap);
                context.FillRoundedRectangle(
                    UiRect(x, y, barWidth, stageHeight), SeriesColor(index),
                    CornerRadius);
                if (ShowLabels && barWidth > 24)
                {
                    const std::string text =
                        std::to_string(static_cast<Int32>(value));
                    const StringView textView(text.c_str());
                    const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                    const Int32 textWidth =
                        GuiFontMetrics::MeasureWidth(textView, 1);
                    if (textWidth < barWidth - 8)
                    {
                        context.DrawText(textView,
                                         x + (barWidth - textWidth) / 2,
                                         y + (stageHeight - textHeight) / 2,
                                         LabelColor, 1);
                    }
                }
            }
        }

    private:
        /// <summary>取阶段颜色；不足时循环默认调色板。</summary>
        [[nodiscard]] Drawing::Color SeriesColor(Int32 index) const
        {
            if (!Colors.empty())
            {
                return Colors[static_cast<SizeType>(index)
                              % Colors.size()];
            }
            const Drawing::Color palette[4] = {
                Drawing::Color::FromArgb(0xFF4F8CFFu),
                Drawing::Color::FromArgb(0xFF7C3AEDu),
                Drawing::Color::FromArgb(0xFF22C55Eu),
                Drawing::Color::FromArgb(0xFFF59E0Bu)};
            return palette[index % 4];
        }
    };

    /// <summary>矩形树图。</summary>
    class Treemap final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Treemap"; }

        /// <summary>各矩形权重。</summary>
        std::vector<double> Values;
        /// <summary>矩形颜色（不足时循环默认调色板）。</summary>
        std::vector<Drawing::Color> Colors;
        /// <summary>矩形间距。</summary>
        Int32 Gap = 2;
        /// <summary>矩形圆角。</summary>
        Int32 CornerRadius = 2;
        /// <summary>标签（数量与 Values 对齐，空串表示不绘制）。</summary>
        std::vector<String> Labels;
        /// <summary>标签颜色。</summary>
        Drawing::Color LabelColor = Drawing::Color::White;

        /// <summary>构造 <c>Treemap</c>：按参数初始化实例。</summary>
        Treemap()
        {
            DesiredWidth = 240;
            DesiredHeight = 160;
        }

        /// <summary>主题强调色（第一个矩形）。</summary>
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

        /// <summary>测量：默认 240×160。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 160);
        }

        /// <summary>按权重递归切分并绘制矩形。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Values.empty())
            {
                return;
            }
            std::vector<Cell> cells;
            cells.reserve(Values.size());
            Layout(0, Values.size(),
                   UiRect(finalRect.X, finalRect.Y, finalRect.Width,
                          finalRect.Height),
                   true, cells);
            for (const Cell& cell : cells)
            {
                UiRect rect = cell.Rect;
                const Int32 gap = Gap < 0 ? 0 : Gap;
                if (gap > 0)
                {
                    const Int32 inset = gap / 2;
                    rect = UiRect(rect.X + inset, rect.Y + inset,
                                  rect.Width - gap, rect.Height - gap);
                }
                if (rect.Width <= 0 || rect.Height <= 0)
                {
                    continue;
                }
                context.FillRoundedRectangle(rect,
                                             SeriesColor(cell.Index),
                                             CornerRadius);
                if (cell.Index < Labels.size() &&
                    !Labels[cell.Index].IsEmpty())
                {
                    const Int32 textWidth = GuiFontMetrics::MeasureWidth(
                        Labels[cell.Index].View(), 1);
                    const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                    if (textWidth + 6 < rect.Width &&
                        textHeight + 4 < rect.Height)
                    {
                        context.DrawText(
                            Labels[cell.Index].View(),
                            rect.X + (rect.Width - textWidth) / 2,
                            rect.Y + (rect.Height - textHeight) / 2,
                            LabelColor, 1);
                    }
                }
            }
        }

    private:
        /// <summary>已布局矩形。</summary>
        struct Cell final
        {
            /// <summary>输入下标。</summary>
            SizeType Index = 0;
            /// <summary>矩形。</summary>
            UiRect Rect;
        };

        /// <summary>取矩形颜色。</summary>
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

        /// <summary>权重（负值按 0；全零时按 1）。</summary>
        [[nodiscard]] double Weight(SizeType index) const noexcept
        {
            const double value = Values[index];
            return value > 0.0 ? value : 0.0;
        }

        /// <summary>切片递归布局。</summary>
        void Layout(SizeType begin, SizeType end, const UiRect& rect,
                    bool vertical, std::vector<Cell>& cells) const
        {
            if (begin >= end || rect.Width <= 0 || rect.Height <= 0)
            {
                return;
            }
            if (end - begin == 1)
            {
                Cell cell;
                cell.Index = begin;
                cell.Rect = rect;
                cells.push_back(cell);
                return;
            }
            double total = 0.0;
            bool anyPositive = false;
            for (SizeType index = begin; index < end; ++index)
            {
                const double weight = Weight(index);
                total += weight;
                if (weight > 0.0) { anyPositive = true; }
            }
            if (!anyPositive)
            {
                total = static_cast<double>(end - begin);
            }
            const auto weightAt = [&](SizeType index) -> double
            {
                const double weight = Weight(index);
                return anyPositive ? weight : 1.0;
            };
            double accumulated = 0.0;
            SizeType split = begin + 1;
            for (SizeType index = begin; index + 1 < end; ++index)
            {
                accumulated += weightAt(index);
                split = index + 1;
                if (accumulated >= total * 0.5)
                {
                    break;
                }
            }
            double firstWeight = 0.0;
            for (SizeType index = begin; index < split; ++index)
            {
                firstWeight += weightAt(index);
            }
            if (split <= begin) { split = begin + 1; }
            if (split >= end) { split = end - 1; }
            double fraction = total > 0.0 ? firstWeight / total : 0.5;
            if (fraction < 0.05) { fraction = 0.05; }
            if (fraction > 0.95) { fraction = 0.95; }
            if (vertical)
            {
                const Int32 firstWidth =
                    static_cast<Int32>(rect.Width * fraction + 0.5);
                Layout(begin, split,
                       UiRect(rect.X, rect.Y, firstWidth, rect.Height),
                       false, cells);
                Layout(split, end,
                       UiRect(rect.X + firstWidth, rect.Y,
                              rect.Width - firstWidth, rect.Height),
                       false, cells);
            }
            else
            {
                const Int32 firstHeight =
                    static_cast<Int32>(rect.Height * fraction + 0.5);
                Layout(begin, split,
                       UiRect(rect.X, rect.Y, rect.Width, firstHeight),
                       true, cells);
                Layout(split, end,
                       UiRect(rect.X, rect.Y + firstHeight, rect.Width,
                              rect.Height - firstHeight),
                       true, cells);
            }
        }
    };

    /// <summary>子弹图（目标与实际）。</summary>
    class BulletChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "BulletChart"; }

        /// <summary>实际值。</summary>
        double Value = 0.0;
        /// <summary>目标值。</summary>
        double Target = 0.0;
        /// <summary>区间上限（升序）；为空时使用 MaxValue。</summary>
        std::vector<double> Ranges;
        /// <summary>固定最大值（Ranges 为空时使用）。</summary>
        double MaxValue = 100.0;
        /// <summary>区间颜色（不足时循环默认三色）。</summary>
        std::vector<Drawing::Color> BandColors;
        /// <summary>值条颜色。</summary>
        Drawing::Color ValueColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>目标线颜色。</summary>
        Drawing::Color TargetColor = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>值条与背景圆角。</summary>
        Int32 CornerRadius = 2;

        /// <summary>构造 <c>BulletChart</c>：按参数初始化实例。</summary>
        BulletChart()
        {
            DesiredWidth = 200;
            DesiredHeight = 48;
        }

        /// <summary>主题强调色（值条）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            ValueColor = color;
        }

        /// <summary>测量：默认 200×48。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(200, 48);
        }

        /// <summary>渲染区间底、值条与目标线。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            if (width <= 0 || height <= 0)
            {
                return;
            }
            double maximum = Ranges.empty() ? MaxValue : Ranges.back();
            if (maximum <= 0.0)
            {
                return;
            }
            double previous = 0.0;
            const Int32 bandCount = Ranges.empty()
                                        ? 1
                                        : static_cast<Int32>(Ranges.size());
            for (Int32 band = 0; band < bandCount; ++band)
            {
                const double limit = Ranges.empty() ? maximum
                                                     : Ranges[static_cast<SizeType>(band)];
                double fraction = limit / maximum;
                if (fraction > 1.0) { fraction = 1.0; }
                const Int32 startX = left + static_cast<Int32>(
                                                 previous / maximum * width);
                const Int32 endX = left + static_cast<Int32>(fraction * width);
                if (endX > startX)
                {
                    context.FillRectangle(
                        UiRect(startX, top, endX - startX, height),
                        BandColor(band));
                }
                previous = limit;
            }
            const Int32 barHeight = height < 14 ? height : 12;
            const Int32 barY = top + (height - barHeight) / 2;
            double valueFraction = Value / maximum;
            if (valueFraction < 0.0) { valueFraction = 0.0; }
            if (valueFraction > 1.0) { valueFraction = 1.0; }
            const Int32 valueWidth =
                static_cast<Int32>(valueFraction * width);
            if (valueWidth > 0)
            {
                context.FillRoundedRectangle(
                    UiRect(left, barY, valueWidth, barHeight), ValueColor,
                    CornerRadius);
            }
            double targetFraction = Target / maximum;
            if (targetFraction < 0.0) { targetFraction = 0.0; }
            if (targetFraction > 1.0) { targetFraction = 1.0; }
            const Int32 targetX = left + static_cast<Int32>(
                                               targetFraction * width);
            if (targetX >= left && targetX < left + width)
            {
                context.FillRectangle(
                    UiRect(targetX, top, 2, height), TargetColor);
            }
        }

    private:
        /// <summary>取区间颜色。</summary>
        [[nodiscard]] Drawing::Color BandColor(Int32 index) const
        {
            if (!BandColors.empty())
            {
                return BandColors[static_cast<SizeType>(index)
                                  % BandColors.size()];
            }
            const Drawing::Color palette[3] = {
                Drawing::Color::FromArgb(0xFF3E3E42u),
                Drawing::Color::FromArgb(0xFF4A4A50u),
                Drawing::Color::FromArgb(0xFF55555Cu)};
            return palette[index % 3];
        }
    };
    /// <summary>雷达图（多轴数据与网格环）。</summary>
    class RadarChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "RadarChart"; }

        /// <summary>各轴数值。</summary>
        std::vector<double> Values;
        /// <summary>各轴标签（不足时留空）。</summary>
        std::vector<String> Labels;
        /// <summary>网格环数（≥1）。</summary>
        Int32 Rings = 4;
        /// <summary>是否按数据自动取最大值。</summary>
        bool AutoScale = true;
        /// <summary>固定最大值（AutoScale=false 时使用）。</summary>
        double Maximum = 100.0;
        /// <summary>网格与轴线颜色。</summary>
        Drawing::Color GridColor = Drawing::Color::FromArgb(0xFF3A3A40u);
        /// <summary>数据多边形填充色（建议半透明）。</summary>
        Drawing::Color FillColor = Drawing::Color::FromArgb(0x664F8CFFu);
        /// <summary>数据多边形描边色。</summary>
        Drawing::Color StrokeColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>标签颜色。</summary>
        Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFD0D0D0u);

        /// <summary>构造 <c>RadarChart</c>：按参数初始化实例。</summary>
        RadarChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 200;
        }

        /// <summary>测量：默认 240×200。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 200);
        }

        /// <summary>渲染网格、数据多边形与轴标签。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 count = static_cast<Int32>(Values.size());
            if (count < 3 || finalRect.Width <= 40 || finalRect.Height <= 40)
            {
                return;
            }
            double maximum = Maximum;
            if (AutoScale)
            {
                maximum = 0.0;
                for (double value : Values)
                {
                    if (value > maximum) { maximum = value; }
                }
            }
            if (maximum <= 0.0) { return; }

            const Int32 margin = 22;
            const Int32 centerX = finalRect.X + finalRect.Width / 2;
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            const Int32 radius = (finalRect.Width < finalRect.Height ? finalRect.Width
                                                                     : finalRect.Height) / 2 - margin;
            if (radius <= 4) { return; }
            const Int32 rings = Rings < 1 ? 1 : Rings;
            constexpr float TwoPi = 6.28318530717958647692f;

            for (Int32 ring = 1; ring <= rings; ++ring)
            {
                const float scale = static_cast<float>(ring) / static_cast<float>(rings);
                for (Int32 axis = 0; axis < count; ++axis)
                {
                    const Int32 next = (axis + 1) % count;
                    const auto pointAt = [&](Int32 index) -> UiPoint
                    {
                        const float angle = -1.57079632679489661923f +
                                            TwoPi * static_cast<float>(index) /
                                                static_cast<float>(count);
                        return UiPoint(
                            centerX + static_cast<Int32>(std::cos(angle) * radius * scale),
                            centerY + static_cast<Int32>(std::sin(angle) * radius * scale));
                    };
                    const UiPoint from = pointAt(axis);
                    const UiPoint to = pointAt(next);
                    context.DrawLine(from.X, from.Y, to.X, to.Y, GridColor);
                }
            }
            for (Int32 axis = 0; axis < count; ++axis)
            {
                const float angle = -1.57079632679489661923f +
                                    TwoPi * static_cast<float>(axis) /
                                        static_cast<float>(count);
                const UiPoint outer(
                    centerX + static_cast<Int32>(std::cos(angle) * radius),
                    centerY + static_cast<Int32>(std::sin(angle) * radius));
                context.DrawLine(centerX, centerY, outer.X, outer.Y, GridColor);
            }

            std::vector<UiPoint> points(static_cast<SizeType>(count));
            for (Int32 axis = 0; axis < count; ++axis)
            {
                double value = Values[static_cast<SizeType>(axis)];
                if (value < 0.0) { value = 0.0; }
                const float fraction = static_cast<float>(value / maximum);
                const float angle = -1.57079632679489661923f +
                                    TwoPi * static_cast<float>(axis) /
                                        static_cast<float>(count);
                points[static_cast<SizeType>(axis)] = UiPoint(
                    centerX + static_cast<Int32>(std::cos(angle) * radius * fraction),
                    centerY + static_cast<Int32>(std::sin(angle) * radius * fraction));
            }
            context.FillPolygon(points.data(), points.size(), FillColor);
            for (Int32 axis = 0; axis < count; ++axis)
            {
                const UiPoint& from = points[static_cast<SizeType>(axis)];
                const UiPoint& to = points[static_cast<SizeType>((axis + 1) % count)];
                context.DrawLineAA(from.X, from.Y, to.X, to.Y, StrokeColor);
            }

            for (SizeType index = 0; index < Labels.size() && index < static_cast<SizeType>(count);
                 ++index)
            {
                if (Labels[index].IsEmpty()) { continue; }
                const float angle = -1.57079632679489661923f +
                                    TwoPi * static_cast<float>(index) /
                                        static_cast<float>(count);
                const Int32 labelRadius = radius + 12;
                const Int32 textWidth = GuiFontMetrics::MeasureWidth(Labels[index].View());
                const Int32 x = centerX + static_cast<Int32>(std::cos(angle) * labelRadius) -
                                textWidth / 2;
                const Int32 y = centerY + static_cast<Int32>(std::sin(angle) * labelRadius) -
                                GuiFontMetrics::MeasureHeight() / 2;
                context.DrawText(Labels[index].View(), x, y, LabelColor);
            }
        }
    };

    /// <summary>气泡图（X/Y 坐标 + 尺寸权重）。</summary>
    class BubbleChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "BubbleChart"; }

        /// <summary>各点 X。</summary>
        std::vector<double> Xs;
        /// <summary>各点 Y。</summary>
        std::vector<double> Ys;
        /// <summary>各点权重（决定气泡半径）。</summary>
        std::vector<double> Sizes;
        /// <summary>是否按数据自动计算坐标范围。</summary>
        bool AutoScale = true;
        /// <summary>固定 X 范围。</summary>
        double MinX = 0.0;
        /// <summary>固定 X 最大值。</summary>
        double MaxX = 1.0;
        /// <summary>固定 Y 范围。</summary>
        double MinY = 0.0;
        /// <summary>固定 Y 最大值。</summary>
        double MaxY = 1.0;
        /// <summary>最小气泡半径。</summary>
        Int32 MinRadius = 3;
        /// <summary>最大气泡半径。</summary>
        Int32 MaxRadius = 18;
        /// <summary>绘图区内边距。</summary>
        Int32 PaddingPixels = 10;
        /// <summary>气泡填充色（建议半透明）。</summary>
        Drawing::Color FillColor = Drawing::Color::FromArgb(0x804F8CFFu);

        /// <summary>构造 <c>BubbleChart</c>：按参数初始化实例。</summary>
        BubbleChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 180;
        }

        /// <summary>测量：默认 240×180。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 180);
        }

        /// <summary>渲染气泡。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const SizeType count =
                Xs.size() < Ys.size() ? Xs.size() : Ys.size();
            if (count == 0 || finalRect.Width <= 20 || finalRect.Height <= 20) { return; }
            const Int32 padding = PaddingPixels < 0 ? 0 : PaddingPixels;
            const Int32 plotWidth = finalRect.Width - padding * 2;
            const Int32 plotHeight = finalRect.Height - padding * 2;
            if (plotWidth <= 0 || plotHeight <= 0) { return; }

            double lowX = MinX;
            double highX = MaxX;
            double lowY = MinY;
            double highY = MaxY;
            if (AutoScale)
            {
                lowX = Xs[0];
                highX = Xs[0];
                lowY = Ys[0];
                highY = Ys[0];
                for (SizeType index = 0; index < count; ++index)
                {
                    if (Xs[index] < lowX) { lowX = Xs[index]; }
                    if (Xs[index] > highX) { highX = Xs[index]; }
                    if (Ys[index] < lowY) { lowY = Ys[index]; }
                    if (Ys[index] > highY) { highY = Ys[index]; }
                }
            }
            if (highX - lowX <= 0.0) { highX = lowX + 1.0; }
            if (highY - lowY <= 0.0) { highY = lowY + 1.0; }
            double maxSize = 0.0;
            for (SizeType index = 0; index < Sizes.size() && index < count; ++index)
            {
                if (Sizes[index] > maxSize) { maxSize = Sizes[index]; }
            }
            const Int32 minRadius = MinRadius < 1 ? 1 : MinRadius;
            const Int32 maxRadius = MaxRadius < minRadius ? minRadius : MaxRadius;

            for (SizeType index = 0; index < count; ++index)
            {
                double fx = (Xs[index] - lowX) / (highX - lowX);
                double fy = (Ys[index] - lowY) / (highY - lowY);
                fx = fx < 0.0 ? 0.0 : (fx > 1.0 ? 1.0 : fx);
                fy = fy < 0.0 ? 0.0 : (fy > 1.0 ? 1.0 : fy);
                double sizeFraction = 0.0;
                if (index < Sizes.size() && maxSize > 0.0)
                {
                    sizeFraction = Sizes[index] / maxSize;
                    sizeFraction = sizeFraction < 0.0 ? 0.0
                                                      : (sizeFraction > 1.0 ? 1.0 : sizeFraction);
                }
                const Int32 radius = minRadius + static_cast<Int32>(
                    sizeFraction * static_cast<double>(maxRadius - minRadius));
                const Int32 centerX = finalRect.X + padding +
                                      static_cast<Int32>(fx * plotWidth);
                const Int32 centerY = finalRect.Y + padding +
                                      static_cast<Int32>((1.0 - fy) * plotHeight);
                context.FillEllipseAA(UiRect(centerX - radius, centerY - radius,
                                             radius * 2, radius * 2), FillColor);
            }
        }
    };

    /// <summary>K 线（开高低收）数据点。</summary>
    struct Candlestick final
    {
        /// <summary>开盘。</summary>
        double Open = 0.0;
        /// <summary>最高。</summary>
        double High = 0.0;
        /// <summary>最低。</summary>
        double Low = 0.0;
        /// <summary>收盘。</summary>
        double Close = 0.0;
    };

    /// <summary>K 线图（蜡烛：影线 + 实体）。</summary>
    class CandlestickChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "CandlestickChart"; }

        /// <summary>蜡烛数据。</summary>
        std::vector<Candlestick> Candles;
        /// <summary>是否按数据自动计算值范围。</summary>
        bool AutoScale = true;
        /// <summary>固定最小值。</summary>
        double MinValue = 0.0;
        /// <summary>固定最大值。</summary>
        double MaxValue = 1.0;
        /// <summary>阳线颜色（收 ≥ 开）。</summary>
        Drawing::Color UpColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        /// <summary>阴线颜色（收 &lt; 开）。</summary>
        Drawing::Color DownColor = Drawing::Color::FromArgb(0xFFEF4444u);
        /// <summary>影线颜色。</summary>
        Drawing::Color WickColor = Drawing::Color::FromArgb(0xFF9CA3AFu);
        /// <summary>蜡烛间距。</summary>
        Int32 Gap = 4;
        /// <summary>实体宽度占柱槽位的百分比（0..100）。</summary>
        Int32 BodyPercent = 70;

        /// <summary>构造 <c>CandlestickChart</c>：按参数初始化实例。</summary>
        CandlestickChart()
        {
            DesiredWidth = 260;
            DesiredHeight = 160;
        }

        /// <summary>测量：默认 260×160。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(260, 160);
        }

        /// <summary>渲染影线与实体。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 count = static_cast<Int32>(Candles.size());
            if (count <= 0 || finalRect.Width <= 8 || finalRect.Height <= 8) { return; }

            double low = MinValue;
            double high = MaxValue;
            if (AutoScale)
            {
                low = Candles[0].Low;
                high = Candles[0].High;
                for (const Candlestick& candle : Candles)
                {
                    if (candle.Low < low) { low = candle.Low; }
                    if (candle.High > high) { high = candle.High; }
                }
            }
            if (high - low <= 0.0) { high = low + 1.0; }
            const Int32 top = finalRect.Y + 4;
            const Int32 bottom = finalRect.Y + finalRect.Height - 4;
            const Int32 usableHeight = bottom - top;
            if (usableHeight <= 0) { return; }
            const auto mapY = [&](double value) -> Int32
            {
                double fraction = (value - low) / (high - low);
                fraction = fraction < 0.0 ? 0.0 : (fraction > 1.0 ? 1.0 : fraction);
                return bottom - static_cast<Int32>(fraction * usableHeight);
            };

            const Int32 gap = Gap < 0 ? 0 : Gap;
            const Int32 slotWidth = (finalRect.Width - gap * (count - 1)) / count;
            if (slotWidth <= 0) { return; }
            Int32 bodyPercent = BodyPercent < 10 ? 10 : (BodyPercent > 100 ? 100 : BodyPercent);
            Int32 bodyWidth = slotWidth * bodyPercent / 100;
            if (bodyWidth < 1) { bodyWidth = 1; }
            for (Int32 index = 0; index < count; ++index)
            {
                const Candlestick& candle = Candles[static_cast<SizeType>(index)];
                const Int32 slotX = finalRect.X + index * (slotWidth + gap);
                const Int32 centerX = slotX + slotWidth / 2;
                const Int32 highY = mapY(candle.High);
                const Int32 lowY = mapY(candle.Low);
                context.FillRectangle(UiRect(centerX - 1, highY, 2, lowY - highY + 1),
                                      WickColor);
                const Int32 openY = mapY(candle.Open);
                const Int32 closeY = mapY(candle.Close);
                const Int32 bodyTop = openY < closeY ? openY : closeY;
                Int32 bodyBottom = openY < closeY ? closeY : openY;
                if (bodyBottom == bodyTop) { bodyBottom = bodyTop + 1; }
                const Drawing::Color color =
                    candle.Close >= candle.Open ? UpColor : DownColor;
                context.FillRectangle(
                    UiRect(centerX - bodyWidth / 2, bodyTop, bodyWidth,
                           bodyBottom - bodyTop), color);
            }
        }
    };

    // ========================================================================
    //  BoxPlotChart —— 箱线图
    // ========================================================================

    /// <summary>箱线图数据：下须、四分位、中位数、上须。</summary>
    struct BoxPlotDatum final
    {
        /// <summary>下须。</summary>
        double Minimum = 0.0;
        /// <summary>第一四分位。</summary>
        double Q1 = 0.0;
        /// <summary>中位数。</summary>
        double Median = 0.0;
        /// <summary>第三四分位。</summary>
        double Q3 = 0.0;
        /// <summary>上须。</summary>
        double Maximum = 0.0;
        /// <summary>箱体颜色（Empty = 使用 DefaultFill）。</summary>
        Drawing::Color Color = Drawing::Color::Empty;
    };

    /// <summary>箱线图：须线 + 四分位箱体 + 中位数线。</summary>
    class BoxPlotChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "BoxPlotChart"; }

        /// <summary>箱体数据。</summary>
        std::vector<BoxPlotDatum> Boxes;
        /// <summary>须线与中位数颜色。</summary>
        Drawing::Color LineColor = Drawing::Color::FromArgb(0xFF404040u);
        /// <summary>默认箱体填充色。</summary>
        Drawing::Color DefaultFill = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>箱体间距。</summary>
        Int32 Gap = 8;
        /// <summary>是否根据数据自动确定纵轴范围。</summary>
        bool AutoScale = true;
        /// <summary>固定纵轴下界（AutoScale=false 时使用）。</summary>
        double AxisMinimum = 0.0;
        /// <summary>固定纵轴上界（AutoScale=false 时使用）。</summary>
        double AxisMaximum = 100.0;

        /// <summary>构造 <c>BoxPlotChart</c>：按参数初始化实例。</summary>
        BoxPlotChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 160;
        }

        /// <summary>主题强调色（默认箱体填充）。</summary>
        /// <param name="color">强调色。</param>
        void ApplyThemeAccent(const Drawing::Color& color) override { DefaultFill = color; }

        /// <summary>测量：默认 240×160。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 160);
        }

        /// <summary>渲染箱线图。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Boxes.empty()) { return; }
            double low = AxisMinimum;
            double high = AxisMaximum;
            if (AutoScale)
            {
                low = Boxes[0].Minimum;
                high = Boxes[0].Maximum;
                for (const BoxPlotDatum& box : Boxes)
                {
                    low = std::min(low, std::min(box.Minimum, box.Q1));
                    high = std::max(high, std::max(box.Maximum, box.Q3));
                }
            }
            if (high <= low) { high = low + 1.0; }
            const Int32 left = finalRect.X + 6;
            const Int32 top = finalRect.Y + 6;
            const Int32 width = finalRect.Width - 12;
            const Int32 height = finalRect.Height - 12;
            if (width <= 8 || height <= 8) { return; }
            const Int32 count = static_cast<Int32>(Boxes.size());
            const Int32 gap = Gap < 0 ? 0 : Gap;
            const Int32 slotWidth = (width - gap * (count > 1 ? count - 1 : 0)) / count;
            if (slotWidth <= 0) { return; }
            const auto mapY = [&](double value) -> Int32
            {
                double fraction = (value - low) / (high - low);
                fraction = fraction < 0.0 ? 0.0 : (fraction > 1.0 ? 1.0 : fraction);
                return top + height - static_cast<Int32>(fraction * height);
            };
            for (Int32 index = 0; index < count; ++index)
            {
                const BoxPlotDatum& box = Boxes[static_cast<SizeType>(index)];
                const Int32 slotX = left + index * (slotWidth + gap);
                const Int32 centerX = slotX + slotWidth / 2;
                Int32 boxWidth = slotWidth / 2;
                if (boxWidth < 4) { boxWidth = 4; }
                if (boxWidth > 28) { boxWidth = 28; }
                const Int32 maxY = mapY(box.Maximum);
                const Int32 minY = mapY(box.Minimum);
                const Int32 q3Y = mapY(box.Q3);
                const Int32 q1Y = mapY(box.Q1);
                context.FillRectangle(UiRect(centerX, maxY, 1, minY - maxY + 1), LineColor);
                const Int32 capWidth = boxWidth < 9 ? boxWidth : 9;
                context.FillRectangle(
                    UiRect(centerX - capWidth / 2, maxY, capWidth, 1), LineColor);
                context.FillRectangle(
                    UiRect(centerX - capWidth / 2, minY, capWidth, 1), LineColor);
                const Int32 boxTop = q3Y < q1Y ? q3Y : q1Y;
                Int32 boxBottom = q3Y < q1Y ? q1Y : q3Y;
                if (boxBottom == boxTop) { boxBottom = boxTop + 1; }
                const Drawing::Color fill = box.Color.IsEmpty() ? DefaultFill : box.Color;
                context.FillRectangle(
                    UiRect(centerX - boxWidth / 2, boxTop, boxWidth, boxBottom - boxTop),
                    fill);
                const Int32 medianY = mapY(box.Median);
                context.FillRectangle(
                    UiRect(centerX - boxWidth / 2, medianY, boxWidth, 2), LineColor);
            }
        }
    };

    // ========================================================================
    //  GanttChart —— 甘特图
    // ========================================================================

    /// <summary>甘特任务：名称、开始时间与持续时长。</summary>
    struct GanttTask final
    {
        /// <summary>任务名称（当前版本不绘制，供宿主使用）。</summary>
        String Name;
        /// <summary>开始时间。</summary>
        double Start = 0.0;
        /// <summary>持续时长（负值按 0）。</summary>
        double Duration = 0.0;
        /// <summary>条形颜色（Empty = 使用 DefaultFill）。</summary>
        Drawing::Color Color = Drawing::Color::Empty;
    };

    /// <summary>甘特图：每行一条时间条，背景为整条时间轴。</summary>
    class GanttChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "GanttChart"; }

        /// <summary>任务列表。</summary>
        std::vector<GanttTask> Tasks;
        /// <summary>行高。</summary>
        Int32 RowHeight = 14;
        /// <summary>行间距。</summary>
        Int32 RowGap = 4;
        /// <summary>是否根据任务自动确定时间跨度。</summary>
        bool AutoScale = true;
        /// <summary>固定时间跨度（AutoScale=false 时使用）。</summary>
        double Maximum = 100.0;
        /// <summary>时间轴底色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFFE6E6E6u);
        /// <summary>默认条形颜色。</summary>
        Drawing::Color DefaultFill = Drawing::Color::FromArgb(0xFF4F8CFFu);

        /// <summary>构造 <c>GanttChart</c>：按参数初始化实例。</summary>
        GanttChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 120;
        }

        /// <summary>主题强调色（默认条形填充）。</summary>
        /// <param name="color">强调色。</param>
        void ApplyThemeAccent(const Drawing::Color& color) override { DefaultFill = color; }

        /// <summary>测量：高度按任务数计算。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 count = static_cast<Int32>(Tasks.size());
            const Int32 rowHeight = RowHeight > 0 ? RowHeight : 1;
            const Int32 gap = RowGap > 0 ? RowGap : 0;
            const Int32 height = 8 + count * rowHeight + (count > 0 ? (count - 1) * gap : 0);
            return UiSize(240, height > 8 ? height : 8);
        }

        /// <summary>渲染任务条。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Tasks.empty()) { return; }
            double span = Maximum;
            if (AutoScale)
            {
                span = 0.0;
                for (const GanttTask& task : Tasks)
                {
                    const double end = task.Start + (task.Duration > 0.0 ? task.Duration : 0.0);
                    if (end > span) { span = end; }
                }
            }
            if (span <= 0.0) { return; }
            const Int32 left = finalRect.X + 6;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 12;
            const Int32 rowHeight = RowHeight > 0 ? RowHeight : 1;
            const Int32 gap = RowGap > 0 ? RowGap : 0;
            if (width <= 0) { return; }
            for (SizeType index = 0; index < Tasks.size(); ++index)
            {
                const GanttTask& task = Tasks[index];
                const Int32 rowY = top + static_cast<Int32>(index) * (rowHeight + gap);
                if (rowY + rowHeight > finalRect.Y + finalRect.Height) { break; }
                context.FillRectangle(UiRect(left, rowY, width, rowHeight), TrackColor);
                double start = task.Start < 0.0 ? 0.0 : task.Start;
                double duration = task.Duration > 0.0 ? task.Duration : 0.0;
                if (start > span) { start = span; }
                if (start + duration > span) { duration = span - start; }
                Int32 barX = left + static_cast<Int32>(start / span * width);
                Int32 barWidth = static_cast<Int32>(duration / span * width);
                if (barWidth < 1) { barWidth = 1; }
                const Drawing::Color fill =
                    task.Color.IsEmpty() ? DefaultFill : task.Color;
                context.FillRectangle(UiRect(barX, rowY, barWidth, rowHeight), fill);
            }
        }
    };

    // ========================================================================
    //  ParetoChart —— 帕累托图
    // ========================================================================

    /// <summary>帕累托图：降序柱 + 累计百分比折线。</summary>
    class ParetoChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ParetoChart"; }

        /// <summary>数值（按输入顺序绘制，不自动排序）。</summary>
        std::vector<double> Values;
        /// <summary>柱颜色（不足时循环默认调色板）。</summary>
        std::vector<Drawing::Color> Colors;
        /// <summary>累计折线颜色。</summary>
        Drawing::Color LineColor = Drawing::Color::FromArgb(0xFFD97706u);
        /// <summary>默认柱颜色。</summary>
        Drawing::Color DefaultBar = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>柱间距。</summary>
        Int32 Gap = 2;

        /// <summary>构造 <c>ParetoChart</c>：按参数初始化实例。</summary>
        ParetoChart()
        {
            DesiredWidth = 240;
            DesiredHeight = 160;
        }

        /// <summary>主题强调色（默认柱颜色）。</summary>
        /// <param name="color">强调色。</param>
        void ApplyThemeAccent(const Drawing::Color& color) override { DefaultBar = color; }

        /// <summary>测量：默认 240×160。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(240, 160);
        }

        /// <summary>渲染柱与累计折线。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Values.empty()) { return; }
            double maximum = 0.0;
            double total = 0.0;
            for (double value : Values)
            {
                const double positive = value > 0.0 ? value : 0.0;
                maximum = std::max(maximum, positive);
                total += positive;
            }
            if (maximum <= 0.0 || total <= 0.0) { return; }
            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            const Int32 count = static_cast<Int32>(Values.size());
            const Int32 gap = Gap < 0 ? 0 : Gap;
            const Int32 slotWidth = (width - gap * (count > 1 ? count - 1 : 0)) / count;
            if (slotWidth <= 0 || height <= 0) { return; }
            const Int32 bottom = top + height;
            double cumulative = 0.0;
            Int32 previousX = 0;
            Int32 previousY = 0;
            for (Int32 index = 0; index < count; ++index)
            {
                const double value = Values[static_cast<SizeType>(index)] > 0.0
                                         ? Values[static_cast<SizeType>(index)]
                                         : 0.0;
                const Int32 barX = left + index * (slotWidth + gap);
                Int32 barHeight = static_cast<Int32>(value / maximum * height);
                if (barHeight < 0) { barHeight = 0; }
                if (value > 0.0 && barHeight < 1) { barHeight = 1; }
                Drawing::Color color = DefaultBar;
                if (!Colors.empty())
                {
                    color = Colors[static_cast<SizeType>(index) % Colors.size()];
                }
                if (barHeight > 0)
                {
                    context.FillRectangle(
                        UiRect(barX, bottom - barHeight, slotWidth, barHeight), color);
                }
                cumulative += value;
                const Int32 pointX = barX + slotWidth / 2;
                const Int32 pointY = top + static_cast<Int32>(
                    (1.0 - cumulative / total) * static_cast<double>(height));
                if (index > 0)
                {
                    context.DrawLine(previousX, previousY, pointX, pointY, LineColor);
                }
                context.FillRectangle(UiRect(pointX, pointY, 2, 2), LineColor);
                previousX = pointX;
                previousY = pointY;
            }
        }
    };

    // ========================================================================
    //  SankeyChart —— 桑基图
    // ========================================================================

    /// <summary>桑基图连边。</summary>
    struct SankeyLink
    {
        /// <summary>源节点下标。</summary>
        Int32 Source = 0;
        /// <summary>目标节点下标。</summary>
        Int32 Target = 0;
        /// <summary>流量（负值按 0）。</summary>
        double Value = 0.0;
        /// <summary>连边颜色；A 为 0 时按源节点颜色并统一使用半透明。</summary>
        Drawing::Color Color = Drawing::Color::FromArgb(0x00000000u);
    };

    /// <summary>桑基图：节点按层排列，连边宽度与流量成正比。</summary>
    /// <remarks>
    /// 节点值取「流入之和 / 流出之和」的较大者；同层节点自上而下按输入顺序
    /// 堆叠，连边在源节点与目标节点内依次累加，绘制为平滑的带状多边形。
    /// </remarks>
    class SankeyChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "SankeyChart"; }

        /// <summary>节点标签。</summary>
        std::vector<String> Nodes;
        /// <summary>每个节点所在层（与 Nodes 一一对应，负值按 0）。</summary>
        std::vector<Int32> Layers;
        /// <summary>连边。</summary>
        std::vector<SankeyLink> Links;
        /// <summary>节点颜色（不足时循环）；为空则统一使用 DefaultNode。</summary>
        std::vector<Drawing::Color> Colors;
        /// <summary>默认节点颜色。</summary>
        Drawing::Color DefaultNode = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>标签颜色。</summary>
        Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>节点宽度。</summary>
        Int32 NodeWidth = 10;
        /// <summary>同层节点间距。</summary>
        Int32 NodeGap = 6;
        /// <summary>是否在节点右侧绘制标签。</summary>
        bool ShowLabels = false;

        /// <summary>构造 <c>SankeyChart</c>：按参数初始化实例。</summary>
        SankeyChart()
        {
            DesiredWidth = 280;
            DesiredHeight = 180;
        }

        /// <summary>主题强调色（默认节点颜色）。</summary>
        /// <param name="color">强调色。</param>
        void ApplyThemeAccent(const Drawing::Color& color) override { DefaultNode = color; }

        /// <summary>主题前景色（标签）。</summary>
        /// <param name="color">前景色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override { LabelColor = color; }

        /// <summary>测量：默认 280×180。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(280, 180);
        }

        /// <summary>渲染节点与带状连边。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 nodeCount = static_cast<Int32>(Nodes.size());
            if (nodeCount <= 0) { return; }
            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            if (width <= NodeWidth || height <= 0) { return; }

            // 层号与每层节点列表
            Int32 layerCount = 0;
            for (Int32 index = 0; index < nodeCount; ++index)
            {
                const Int32 layer = index < static_cast<Int32>(Layers.size())
                                        ? std::max(0, Layers[static_cast<SizeType>(index)])
                                        : 0;
                layerCount = std::max(layerCount, layer + 1);
            }
            if (layerCount <= 0) { return; }
            std::vector<std::vector<Int32>> layerNodes(static_cast<SizeType>(layerCount));
            for (Int32 index = 0; index < nodeCount; ++index)
            {
                const Int32 layer = index < static_cast<Int32>(Layers.size())
                                        ? std::max(0, Layers[static_cast<SizeType>(index)])
                                        : 0;
                layerNodes[static_cast<SizeType>(layer)].push_back(index);
            }

            // 节点流量：流入/流出取大者
            std::vector<double> inFlow(static_cast<SizeType>(nodeCount), 0.0);
            std::vector<double> outFlow(static_cast<SizeType>(nodeCount), 0.0);
            for (const SankeyLink& link : Links)
            {
                if (link.Value <= 0.0) { continue; }
                if (link.Source < 0 || link.Source >= nodeCount) { continue; }
                if (link.Target < 0 || link.Target >= nodeCount) { continue; }
                outFlow[static_cast<SizeType>(link.Source)] += link.Value;
                inFlow[static_cast<SizeType>(link.Target)] += link.Value;
            }
            std::vector<double> nodeValue(static_cast<SizeType>(nodeCount), 0.0);
            for (Int32 index = 0; index < nodeCount; ++index)
            {
                nodeValue[static_cast<SizeType>(index)] =
                    std::max(inFlow[static_cast<SizeType>(index)],
                             outFlow[static_cast<SizeType>(index)]);
            }

            // 每层总流量与自适应高度，计算节点矩形
            std::vector<double> layerTotal(static_cast<SizeType>(layerCount), 0.0);
            for (Int32 layer = 0; layer < layerCount; ++layer)
            {
                for (Int32 index : layerNodes[static_cast<SizeType>(layer)])
                {
                    layerTotal[static_cast<SizeType>(layer)] +=
                        nodeValue[static_cast<SizeType>(index)];
                }
            }
            std::vector<UiRect> nodeRects(static_cast<SizeType>(nodeCount),
                                          UiRect(0, 0, 0, 0));
            std::vector<double> layerContent(static_cast<SizeType>(layerCount), 0.0);
            for (Int32 layer = 0; layer < layerCount; ++layer)
            {
                const double total = layerTotal[static_cast<SizeType>(layer)];
                if (total <= 0.0) { continue; }
                const Int32 count = static_cast<Int32>(
                    layerNodes[static_cast<SizeType>(layer)].size());
                const Int32 content = height - NodeGap * (count > 0 ? count - 1 : 0);
                if (content <= 0) { continue; }
                layerContent[static_cast<SizeType>(layer)] =
                    static_cast<double>(content);
                const Int32 x = layerCount > 1
                                    ? left + layer * (width - NodeWidth) / (layerCount - 1)
                                    : left;
                Int32 y = top;
                for (Int32 index : layerNodes[static_cast<SizeType>(layer)])
                {
                    Int32 nodeHeight = static_cast<Int32>(
                        std::lround(nodeValue[static_cast<SizeType>(index)] / total *
                                    static_cast<double>(content)));
                    if (nodeHeight < 0) { nodeHeight = 0; }
                    nodeRects[static_cast<SizeType>(index)] =
                        UiRect(x, y, NodeWidth, nodeHeight);
                    y += nodeHeight + NodeGap;
                }
            }

            // 连边：按源/目标节点内的已用高度依次堆叠
            std::vector<double> outUsed(static_cast<SizeType>(nodeCount), 0.0);
            std::vector<double> inUsed(static_cast<SizeType>(nodeCount), 0.0);
            for (const SankeyLink& link : Links)
            {
                if (link.Value <= 0.0) { continue; }
                if (link.Source < 0 || link.Source >= nodeCount) { continue; }
                if (link.Target < 0 || link.Target >= nodeCount) { continue; }
                const Int32 sourceLayer = std::max(
                    0, link.Source < static_cast<Int32>(Layers.size())
                           ? Layers[static_cast<SizeType>(link.Source)]
                           : 0);
                const Int32 targetLayer = std::max(
                    0, link.Target < static_cast<Int32>(Layers.size())
                           ? Layers[static_cast<SizeType>(link.Target)]
                           : 0);
                const double sourceTotal = layerTotal[static_cast<SizeType>(sourceLayer)];
                const double targetTotal = layerTotal[static_cast<SizeType>(targetLayer)];
                const UiRect& sourceRect = nodeRects[static_cast<SizeType>(link.Source)];
                const UiRect& targetRect = nodeRects[static_cast<SizeType>(link.Target)];
                if (sourceTotal <= 0.0 || targetTotal <= 0.0) { continue; }
                if (sourceRect.Width <= 0 || targetRect.Width <= 0) { continue; }

                const double sourceContent = layerContent[static_cast<SizeType>(sourceLayer)];
                const double targetContent = layerContent[static_cast<SizeType>(targetLayer)];
                Int32 thickness = static_cast<Int32>(
                    std::lround(link.Value / sourceTotal * sourceContent));
                if (thickness < 1) { thickness = 1; }
                const Int32 sourceY = sourceRect.Y + static_cast<Int32>(std::lround(
                    outUsed[static_cast<SizeType>(link.Source)] / sourceTotal *
                    sourceContent));
                const Int32 targetY = targetRect.Y + static_cast<Int32>(std::lround(
                    inUsed[static_cast<SizeType>(link.Target)] / targetTotal *
                    targetContent));
                outUsed[static_cast<SizeType>(link.Source)] += link.Value;
                inUsed[static_cast<SizeType>(link.Target)] += link.Value;

                // 显式颜色原样使用；未指定时取源节点配色并统一使用半透明
                Drawing::Color flow = link.Color;
                if (flow.A == 0)
                {
                    flow = Colors.empty()
                               ? DefaultNode
                               : Colors[static_cast<SizeType>(link.Source) % Colors.size()];
                    flow.A = 0xB0;
                }
                const Int32 sourceX = sourceRect.X + sourceRect.Width;
                const Int32 targetX = targetRect.X;
                if (targetX <= sourceX) { continue; }

                constexpr Int32 steps = 12;
                std::vector<UiPoint> band;
                band.resize(static_cast<SizeType>((steps + 1) * 2));
                for (Int32 step = 0; step <= steps; ++step)
                {
                    const double t = static_cast<double>(step) / static_cast<double>(steps);
                    const double eased = t * t * (3.0 - 2.0 * t);
                    const Int32 x = sourceX + static_cast<Int32>(std::lround(
                        (targetX - sourceX) * t));
                    const Int32 yTop = sourceY + static_cast<Int32>(std::lround(
                        (targetY - sourceY) * eased));
                    const Int32 yBottom = sourceY + thickness + static_cast<Int32>(
                        std::lround((targetY - sourceY) * eased));
                    band[static_cast<SizeType>(step)] = UiPoint(x, yTop);
                    band[static_cast<SizeType>((steps + 1) + (steps - step))] =
                        UiPoint(x, yBottom);
                }
                context.FillPolygon(band.data(), band.size(), flow);
            }

            // 节点与标签
            for (Int32 index = 0; index < nodeCount; ++index)
            {
                const UiRect& rect = nodeRects[static_cast<SizeType>(index)];
                if (rect.Width <= 0 || rect.Height <= 0) { continue; }
                const Drawing::Color color =
                    Colors.empty() ? DefaultNode
                                   : Colors[static_cast<SizeType>(index) % Colors.size()];
                context.FillRoundedRectangle(rect, color, 2);
                if (ShowLabels && !Nodes[static_cast<SizeType>(index)].IsEmpty())
                {
                    context.DrawText(Nodes[static_cast<SizeType>(index)].View(),
                                     rect.X + rect.Width + 4,
                                     rect.Y + rect.Height / 2 - 5,
                                     LabelColor, 1);
                }
            }
        }
    };

    // ========================================================================
    //  StreamGraph —— 流图
    // ========================================================================

    /// <summary>流图：多序列以中心线为基线堆叠的平滑面积图。</summary>
    class StreamGraph final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "StreamGraph"; }

        /// <summary>序列数据（每个序列含相同或不同长度的采样值）。</summary>
        std::vector<std::vector<double>> Series;
        /// <summary>序列颜色（不足时循环默认调色板）。</summary>
        std::vector<Drawing::Color> Colors;

        /// <summary>构造 <c>StreamGraph</c>：按参数初始化实例。</summary>
        StreamGraph()
        {
            DesiredWidth = 260;
            DesiredHeight = 160;
        }

        /// <summary>测量：默认 260×160。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(260, 160);
        }

        /// <summary>渲染各序列的堆叠带。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Series.empty()) { return; }
            Int32 count = 0;
            for (const std::vector<double>& series : Series)
            {
                count = std::max(count, static_cast<Int32>(series.size()));
            }
            if (count <= 0) { return; }

            const Int32 left = finalRect.X + 4;
            const Int32 top = finalRect.Y + 4;
            const Int32 width = finalRect.Width - 8;
            const Int32 height = finalRect.Height - 8;
            if (width <= 0 || height <= 0) { return; }

            // 每个采样点的总流量与最大值
            std::vector<double> totals(static_cast<SizeType>(count), 0.0);
            for (const std::vector<double>& series : Series)
            {
                for (Int32 index = 0; index < count; ++index)
                {
                    const double value =
                        index < static_cast<Int32>(series.size())
                            ? std::max(0.0, series[static_cast<SizeType>(index)])
                            : 0.0;
                    totals[static_cast<SizeType>(index)] += value;
                }
            }
            double maximum = 0.0;
            for (double total : totals)
            {
                maximum = std::max(maximum, total);
            }
            if (maximum <= 0.0) { return; }

            const double centerY = static_cast<double>(top) + static_cast<double>(height) / 2.0;
            const double scale = static_cast<double>(height) / maximum;
            // prior 记录前面所有序列在每个采样点上的累计值，保证堆叠从下往上衔接
            std::vector<double> prior(static_cast<SizeType>(count), 0.0);
            for (SizeType seriesIndex = 0; seriesIndex < Series.size(); ++seriesIndex)
            {
                const std::vector<double>& series = Series[seriesIndex];
                Drawing::Color color = seriesIndex < Colors.size()
                                           ? Colors[seriesIndex]
                                           : DefaultColor(static_cast<Int32>(seriesIndex));
                std::vector<UiPoint> band;
                band.resize(static_cast<SizeType>(count * 2));
                for (Int32 index = 0; index < count; ++index)
                {
                    const double value =
                        index < static_cast<Int32>(series.size())
                            ? std::max(0.0, series[static_cast<SizeType>(index)])
                            : 0.0;
                    const double total = totals[static_cast<SizeType>(index)];
                    const double before = prior[static_cast<SizeType>(index)];
                    const double after = before + value;
                    const Int32 x = count > 1
                                        ? left + index * (width - 1) / (count - 1)
                                        : left + width / 2;
                    const Int32 yTop = static_cast<Int32>(std::lround(
                        centerY - (total / 2.0 - before) * scale));
                    const Int32 yBottom = static_cast<Int32>(std::lround(
                        centerY - (total / 2.0 - after) * scale));
                    band[static_cast<SizeType>(index)] = UiPoint(x, yTop);
                    band[static_cast<SizeType>(count * 2 - 1 - index)] =
                        UiPoint(x, yBottom);
                }
                context.FillPolygon(band.data(), band.size(), color);
                for (Int32 index = 0; index < count; ++index)
                {
                    prior[static_cast<SizeType>(index)] +=
                        index < static_cast<Int32>(series.size())
                            ? std::max(0.0, series[static_cast<SizeType>(index)])
                            : 0.0;
                }
            }
        }

    private:
        /// <summary>默认调色板。</summary>
        /// <param name="index">序列下标。</param>
        /// <returns>颜色。</returns>
        [[nodiscard]] static Drawing::Color DefaultColor(Int32 index) noexcept
        {
            const Drawing::Color palette[5] = {
                Drawing::Color::FromArgb(0xFF4F8CFFu), Drawing::Color::FromArgb(0xFF22C55Eu),
                Drawing::Color::FromArgb(0xFFF59E0Bu), Drawing::Color::FromArgb(0xFFEF4444u),
                Drawing::Color::FromArgb(0xFFA855F7u)};
            return palette[static_cast<SizeType>(index % 5)];
        }
    };

    // ========================================================================
    //  PolarAreaChart —— 极区图
    // ========================================================================

    /// <summary>极区图：等角度扇区，用半径表达数值（南丁格尔玫瑰图）。</summary>
    class PolarAreaChart final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "PolarAreaChart"; }

        /// <summary>扇区数值（负值按 0，不绘制）。</summary>
        std::vector<double> Values;
        /// <summary>扇区颜色（不足时循环默认调色板）。</summary>
        std::vector<Drawing::Color> Colors;
        /// <summary>起始角度（度，0 = 正右方，顺时针增长）。</summary>
        double StartAngle = -90.0;
        /// <summary>扇区间隔角度（度，≥0）。</summary>
        Int32 GapDegrees = 2;

        /// <summary>构造 <c>PolarAreaChart</c>：按参数初始化实例。</summary>
        PolarAreaChart()
        {
            DesiredWidth = 160;
            DesiredHeight = 160;
        }

        /// <summary>测量：默认 160×160。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(160, 160);
        }

        /// <summary>渲染扇区。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 count = static_cast<Int32>(Values.size());
            if (count <= 0) { return; }
            const double maxRadius = static_cast<double>(
                std::max(0, std::min(finalRect.Width, finalRect.Height) / 2 - 2));
            if (maxRadius <= 0.0) { return; }
            double maximum = 0.0;
            for (double value : Values)
            {
                maximum = std::max(maximum, value > 0.0 ? value : 0.0);
            }
            if (maximum <= 0.0) { return; }

            const double centerX = static_cast<double>(finalRect.X) +
                                   static_cast<double>(finalRect.Width) / 2.0;
            const double centerY = static_cast<double>(finalRect.Y) +
                                   static_cast<double>(finalRect.Height) / 2.0;
            const double slice = 360.0 / static_cast<double>(count);
            const double gap = std::max(0, GapDegrees);
            constexpr double pi = 3.14159265358979323846;
            for (Int32 index = 0; index < count; ++index)
            {
                const double value = Values[static_cast<SizeType>(index)];
                if (value <= 0.0) { continue; }
                const double begin = StartAngle + slice * static_cast<double>(index) + gap / 2.0;
                const double end = begin + slice - gap;
                if (end <= begin) { continue; }
                const double radius = maxRadius * (value / maximum);
                const Int32 steps = std::max(3, static_cast<Int32>(end - begin) / 6);
                std::vector<UiPoint> sector;
                sector.resize(static_cast<SizeType>(steps + 2));
                sector[0] = UiPoint(static_cast<Int32>(std::lround(centerX)),
                                    static_cast<Int32>(std::lround(centerY)));
                for (Int32 step = 0; step <= steps; ++step)
                {
                    const double t = static_cast<double>(step) / static_cast<double>(steps);
                    const double angle = (begin + (end - begin) * t) * pi / 180.0;
                    sector[static_cast<SizeType>(step + 1)] = UiPoint(
                        static_cast<Int32>(std::lround(centerX + radius * std::cos(angle))),
                        static_cast<Int32>(std::lround(centerY + radius * std::sin(angle))));
                }
                const Drawing::Color color =
                    index < static_cast<Int32>(Colors.size())
                        ? Colors[static_cast<SizeType>(index)]
                        : DefaultColor(index);
                context.FillPolygon(sector.data(), sector.size(), color);
            }
        }

    private:
        /// <summary>默认调色板。</summary>
        /// <param name="index">扇区下标。</param>
        /// <returns>颜色。</returns>
        [[nodiscard]] static Drawing::Color DefaultColor(Int32 index) noexcept
        {
            const Drawing::Color palette[5] = {
                Drawing::Color::FromArgb(0xFF4F8CFFu), Drawing::Color::FromArgb(0xFF22C55Eu),
                Drawing::Color::FromArgb(0xFFF59E0Bu), Drawing::Color::FromArgb(0xFFEF4444u),
                Drawing::Color::FromArgb(0xFFA855F7u)};
            return palette[static_cast<SizeType>(index % 5)];
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_CHARTS_EXTRA_H
