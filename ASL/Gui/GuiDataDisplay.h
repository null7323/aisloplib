#pragma once
#ifndef ASL_GUI_DATA_DISPLAY_H
#define ASL_GUI_DATA_DISPLAY_H

// ============================================================================
//  ASL/Gui/GuiDataDisplay.h
//  仪表盘数据展示部件：统计卡、时间线、图例与描述列表
//
//  背景
//  --------------------------------------------------------------------------
//  仪表盘常需要比基础控件更高层的只读展示部件：
//    * StatCard  —— 标题 / 大号数值 / 涨跌标记 / 迷你趋势线，一张卡片
//                   内完成关键指标展示；
//    * Timeline  —— 竖直时间线，事件圆点、标题、详情与右对齐时间；
//    * Legend    —— 水平或竖直图例，色块 + 文本，供图表配套使用；
//    * DescriptionList —— 名称/值两列明细（标签列宽可固定或自动）。
//  四者都直接使用 GuiFont 与 RenderContext，不依赖子控件树，便于在
//  Grid/StackPanel 中当作单个元素摆放。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 文本按整数倍字体缩放绘制，超出自身矩形时由 RenderContext 裁剪；
//  * StatCard 的趋势数据不足两点时不绘制趋势线；
//  * Timeline 的事件高度固定，圆点纵向居中于每个事件槽；
//  * Legend 为空时期望尺寸为 0，渲染不产生像素；
//  * DescriptionList 的标签列宽为 0 时按最长标签 + 12 自动计算。
// ============================================================================

#include "Gui.h"

#include <algorithm>
#include <vector>

namespace ASL::Gui
{
    /// <summary>关键指标统计卡。</summary>
    class StatCard final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "StatCard"; }

        /// <summary>标题。</summary>
        String Title;
        /// <summary>主数值文本。</summary>
        String Value;
        /// <summary>涨跌文本（空 = 不绘制）。</summary>
        String Delta;
        /// <summary>涨跌是否为正向（决定使用正向色还是负向色）。</summary>
        bool DeltaPositive = true;
        /// <summary>标题颜色。</summary>
        Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>数值颜色。</summary>
        Drawing::Color ValueColor = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>正向涨跌颜色。</summary>
        Drawing::Color PositiveColor = Drawing::Color::FromArgb(0xFF22C55Eu);
        /// <summary>负向涨跌颜色。</summary>
        Drawing::Color NegativeColor = Drawing::Color::FromArgb(0xFFEF4444u);
        /// <summary>标题缩放。</summary>
        Int32 TitleScale = 1;
        /// <summary>数值缩放。</summary>
        Int32 ValueScale = 3;
        /// <summary>涨跌缩放。</summary>
        Int32 DeltaScale = 1;
        /// <summary>趋势数据（少于两点不绘制）。</summary>
        std::vector<double> Trend;
        /// <summary>趋势线颜色。</summary>
        Drawing::Color TrendColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>趋势区高度（0 = 不绘制趋势）。</summary>
        Int32 TrendHeight = 24;

        /// <summary>构造：默认 180×96，内边距 12。</summary>
        StatCard()
        {
            DesiredWidth = 180;
            DesiredHeight = 96;
            Padding = UiThickness(12);
        }

        /// <summary>主题强调色（趋势线）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            TrendColor = color;
        }

        /// <summary>主题前景色（数值与标题）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            ValueColor = color;
        }

        /// <summary>测量：默认 180×96。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(180, 96);
        }

        /// <summary>渲染标题、数值、涨跌与趋势线。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 contentX = finalRect.X + Padding.Left;
            const Int32 contentY = finalRect.Y + Padding.Top;
            const Int32 contentWidth = finalRect.Width - Padding.Horizontal();
            const Int32 contentHeight = finalRect.Height - Padding.Vertical();
            if (contentWidth <= 0 || contentHeight <= 0)
            {
                return;
            }
            Int32 cursorY = contentY;
            if (!Title.IsEmpty())
            {
                context.DrawText(Title.View(), contentX, cursorY, TitleColor,
                                 TitleScale);
                cursorY += GuiFontMetrics::MeasureHeight(TitleScale) + 4;
            }
            if (!Value.IsEmpty())
            {
                context.DrawText(Value.View(), contentX, cursorY, ValueColor,
                                 ValueScale);
                cursorY += GuiFontMetrics::MeasureHeight(ValueScale) + 2;
            }
            if (!Delta.IsEmpty())
            {
                const Int32 deltaWidth =
                    GuiFontMetrics::MeasureWidth(Delta.View(), DeltaScale);
                const Int32 deltaHeight = GuiFontMetrics::MeasureHeight(DeltaScale);
                context.DrawText(Delta.View(),
                                 contentX + contentWidth - deltaWidth,
                                 contentY + (GuiFontMetrics::MeasureHeight(TitleScale)
                                             - deltaHeight) / 2,
                                 DeltaPositive ? PositiveColor : NegativeColor,
                                 DeltaScale);
            }
            if (TrendHeight > 0 && Trend.size() >= 2)
            {
                Int32 bottom = contentY + contentHeight;
                Int32 top = bottom - TrendHeight;
                if (top < cursorY + 2)
                {
                    top = cursorY + 2;
                }
                if (bottom - top >= 4)
                {
                    DrawTrend(context, contentX, top, contentWidth,
                              bottom - top);
                }
            }
        }

    private:
        /// <summary>在指定区域内绘制折线趋势。</summary>
        void DrawTrend(RenderContext& context, Int32 left, Int32 top,
                       Int32 width, Int32 height) const
        {
            double minimum = Trend[0];
            double maximum = Trend[0];
            for (double value : Trend)
            {
                if (value < minimum) { minimum = value; }
                if (value > maximum) { maximum = value; }
            }
            const double range = (maximum > minimum) ? (maximum - minimum) : 1.0;
            const SizeType count = Trend.size();
            for (SizeType index = 0; index + 1 < count; ++index)
            {
                const Int32 x0 = left + static_cast<Int32>(
                                            static_cast<double>(index)
                                            * (width - 1)
                                            / static_cast<double>(count - 1));
                const Int32 x1 = left + static_cast<Int32>(
                                            static_cast<double>(index + 1)
                                            * (width - 1)
                                            / static_cast<double>(count - 1));
                const Int32 y0 = top + height - 1 - static_cast<Int32>(
                                     (Trend[index] - minimum) / range
                                     * (height - 1));
                const Int32 y1 = top + height - 1 - static_cast<Int32>(
                                     (Trend[index + 1] - minimum) / range
                                     * (height - 1));
                context.DrawLine(x0, y0, x1, y1, TrendColor);
            }
        }
    };

    /// <summary>时间线事件。</summary>
    struct TimelineItem final
    {
        /// <summary>标题。</summary>
        String Title;
        /// <summary>详情（空 = 不绘制）。</summary>
        String Detail;
        /// <summary>右侧时间文本（空 = 不绘制）。</summary>
        String Time;
        /// <summary>圆点颜色（Empty = 使用主题强调色）。</summary>
        Drawing::Color DotColor = Drawing::Color::Empty;
    };

    /// <summary>竖直时间线。</summary>
    class Timeline final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Timeline"; }

        /// <summary>事件列表。</summary>
        std::vector<TimelineItem> Items;
        /// <summary>每个事件的纵向高度。</summary>
        Int32 ItemHeight = 46;
        /// <summary>圆点半径。</summary>
        Int32 DotRadius = 5;
        /// <summary>连接线颜色。</summary>
        Drawing::Color LineColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>标题颜色。</summary>
        Drawing::Color TitleColor = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>详情颜色。</summary>
        Drawing::Color DetailColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>时间颜色。</summary>
        Drawing::Color TimeColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>标题缩放。</summary>
        Int32 TitleScale = 1;
        /// <summary>详情缩放。</summary>
        Int32 DetailScale = 1;

        /// <summary>主题强调色（未显式指定颜色的圆点）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            defaultDotColor = color;
        }

        /// <summary>主题前景色（标题）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            TitleColor = color;
        }

        /// <summary>主题表面色（连接线使用边框色）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)surface;
            (void)hover;
            LineColor = border;
        }

        /// <summary>追加一个事件；未指定颜色时使用主题强调色。</summary>
        /// <param name="title">标题。</param>
        /// <param name="detail">详情。</param>
        /// <param name="time">右侧时间。</param>
        /// <param name="dotColor">圆点颜色；Empty 表示使用默认强调色。</param>
        void AddItem(const String& title, const String& detail = String(),
                     const String& time = String(),
                     const Drawing::Color& dotColor = Drawing::Color::Empty)
        {
            TimelineItem item;
            item.Title = title;
            item.Detail = detail;
            item.Time = time;
            item.DotColor = dotColor;
            Items.push_back(std::move(item));
            InvalidateMeasure();
        }

        /// <summary>清空事件。</summary>
        void Clear()
        {
            Items.clear();
            InvalidateMeasure();
        }

        /// <summary>测量：高度由事件数决定，宽度取默认 260 或可用宽度。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 height =
                static_cast<Int32>(Items.size()) * ItemHeight + 4;
            Int32 width = 260;
            if (available.Width > 0 && available.Width < width)
            {
                width = available.Width;
            }
            return UiSize(width, height);
        }

        /// <summary>渲染连接线、圆点、标题、详情与时间。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Items.empty() || ItemHeight <= 0)
            {
                return;
            }
            const Int32 railX = finalRect.X + 8 + DotRadius;
            const Int32 textX = railX + DotRadius + 8;
            const Int32 right = finalRect.X + finalRect.Width - 6;
            // 先画相邻圆点之间的连接线，再画圆点，避免连接线覆盖圆点中心色。
            for (SizeType index = 1; index < Items.size(); ++index)
            {
                const Int32 previousY = finalRect.Y + 12 +
                                        static_cast<Int32>(index - 1)
                                        * ItemHeight;
                const Int32 centerY = finalRect.Y + 12 +
                                      static_cast<Int32>(index) * ItemHeight;
                context.DrawLine(railX, previousY, railX, centerY, LineColor);
            }
            for (SizeType index = 0; index < Items.size(); ++index)
            {
                const TimelineItem& item = Items[index];
                const Int32 centerY = finalRect.Y + 12 +
                                      static_cast<Int32>(index) * ItemHeight;
                const Int32 radius = DotRadius < 1 ? 1 : DotRadius;
                context.FillEllipse(
                    UiRect(railX - radius, centerY - radius, radius * 2,
                           radius * 2),
                    item.DotColor.IsEmpty() ? defaultDotColor : item.DotColor);
                const Int32 titleHeight = GuiFontMetrics::MeasureHeight(TitleScale);
                const Int32 titleY = centerY - titleHeight - 2;
                if (!item.Title.IsEmpty())
                {
                    context.DrawText(item.Title.View(), textX, titleY,
                                     TitleColor, TitleScale);
                }
                if (!item.Detail.IsEmpty())
                {
                    context.DrawText(item.Detail.View(), textX,
                                     titleY + titleHeight + 2, DetailColor,
                                     DetailScale);
                }
                if (!item.Time.IsEmpty())
                {
                    const Int32 timeWidth =
                        GuiFontMetrics::MeasureWidth(item.Time.View(), 1);
                    context.DrawText(item.Time.View(), right - timeWidth,
                                     centerY - 4, TimeColor, 1);
                }
            }
        }

    private:
        /// <summary>默认圆点颜色（主题强调色）。</summary>
        Drawing::Color defaultDotColor =
            Drawing::Color::FromArgb(0xFF4F8CFFu);
    };

    /// <summary>图例条目。</summary>
    struct LegendItem final
    {
        /// <summary>标签。</summary>
        String Label;
        /// <summary>色块颜色。</summary>
        Drawing::Color Color = Drawing::Color::Transparent;
    };

    /// <summary>水平或竖直图例。</summary>
    class Legend final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Legend"; }

        /// <summary>条目。</summary>
        std::vector<LegendItem> Items;
        /// <summary>排列方向。</summary>
        UiOrientation Orientation = UiOrientation::Horizontal;
        /// <summary>条目间距。</summary>
        Int32 Spacing = 12;
        /// <summary>色块宽度。</summary>
        Int32 MarkerWidth = 10;
        /// <summary>色块高度。</summary>
        Int32 MarkerHeight = 10;
        /// <summary>色块圆角。</summary>
        Int32 MarkerRadius = 3;
        /// <summary>标签缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>标签颜色。</summary>
        Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFB0B0B0u);

        /// <summary>主题前景色（标签）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            LabelColor = color;
        }

        /// <summary>追加条目。</summary>
        /// <param name="label">标签。</param>
        /// <param name="color">色块颜色。</param>
        void Add(const String& label, const Drawing::Color& color)
        {
            LegendItem item;
            item.Label = label;
            item.Color = color;
            Items.push_back(std::move(item));
            InvalidateMeasure();
        }

        /// <summary>清空条目。</summary>
        void Clear()
        {
            Items.clear();
            InvalidateMeasure();
        }

        /// <summary>测量：水平按内容累加，竖直按行堆叠。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (Items.empty())
            {
                return UiSize(0, 0);
            }
            const Int32 lineHeight = std::max(MarkerHeight,
                                              GuiFontMetrics::MeasureHeight(FontScale));
            if (Orientation == UiOrientation::Horizontal)
            {
                Int32 width = 0;
                for (SizeType index = 0; index < Items.size(); ++index)
                {
                    width += MarkerWidth + 6
                             + GuiFontMetrics::MeasureWidth(Items[index].Label.View(),
                                                     FontScale);
                    if (index + 1 < Items.size())
                    {
                        width += Spacing;
                    }
                }
                return UiSize(width, lineHeight);
            }
            Int32 width = 0;
            for (const LegendItem& item : Items)
            {
                const Int32 itemWidth =
                    MarkerWidth + 6 + GuiFontMetrics::MeasureWidth(item.Label.View(),
                                                            FontScale);
                if (itemWidth > width) { width = itemWidth; }
            }
            const Int32 height = static_cast<Int32>(Items.size()) * lineHeight
                                 + Spacing * (static_cast<Int32>(Items.size()) - 1);
            return UiSize(width, height);
        }

        /// <summary>渲染色块与标签。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Items.empty())
            {
                return;
            }
            const Int32 lineHeight = std::max(MarkerHeight,
                                              GuiFontMetrics::MeasureHeight(FontScale));
            Int32 cursorX = finalRect.X;
            Int32 cursorY = finalRect.Y;
            const Int32 textOffset = (MarkerHeight
                                      - GuiFontMetrics::MeasureHeight(FontScale)) / 2;
            for (const LegendItem& item : Items)
            {
                context.FillRoundedRectangle(
                    UiRect(cursorX, cursorY, MarkerWidth, MarkerHeight),
                    item.Color, MarkerRadius);
                context.DrawText(item.Label.View(),
                                 cursorX + MarkerWidth + 6,
                                 cursorY + (textOffset > 0 ? textOffset : 0),
                                 LabelColor, FontScale);
                if (Orientation == UiOrientation::Horizontal)
                {
                    cursorX += MarkerWidth + 6
                               + GuiFontMetrics::MeasureWidth(item.Label.View(),
                                                       FontScale)
                               + Spacing;
                }
                else
                {
                    cursorY += lineHeight + Spacing;
                }
            }
        }
    };
    /// <summary>名称/值两列明细列表。</summary>
    class DescriptionList final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "DescriptionList"; }

        /// <summary>一行明细。</summary>
        struct Item final
        {
            /// <summary>名称（左列）。</summary>
            String Label;
            /// <summary>值（右列）。</summary>
            String Value;
        };

        /// <summary>明细行。</summary>
        Collections::List<Item> Items;
        /// <summary>标签列宽（0 = 按最长标签 + 12 自动）。</summary>
        Int32 LabelWidth = 0;
        /// <summary>行高。</summary>
        Int32 RowHeight = 22;
        /// <summary>行间距。</summary>
        Int32 RowSpacing = 0;
        /// <summary>是否绘制行间分隔线。</summary>
        bool ShowSeparators = false;
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>标签颜色。</summary>
        Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFF808080u);
        /// <summary>值颜色。</summary>
        Drawing::Color ValueColor = Drawing::Color::Black;
        /// <summary>分隔线颜色。</summary>
        Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0xFFE0E0E0u);

        /// <summary>构造：默认内边距 8。</summary>
        DescriptionList()
        {
            Padding = UiThickness(8);
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>追加一行。</summary>
        /// <param name="label">名称。</param>
        /// <param name="value">值。</param>
        void AddItem(String label, String value)
        {
            Items.PushBack(Item{std::move(label), std::move(value)});
            InvalidateMeasure();
            InvalidateVisual();
        }

        /// <summary>清空全部行。</summary>
        void Clear()
        {
            if (Items.IsEmpty()) { return; }
            Items.Clear();
            InvalidateMeasure();
            InvalidateVisual();
        }

        /// <summary>行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] SizeType ItemCount() const noexcept { return Items.Count(); }

        /// <summary>按标签查找首个匹配行。</summary>
        /// <param name="label">标签文本。</param>
        /// <returns>行下标；不存在返回 -1。</returns>
        [[nodiscard]] Int32 IndexOf(const String& label) const
        {
            const SizeType ItemsCount = Items.Count();
            for (SizeType index = 0; index < ItemsCount; ++index)
            {
                if (Items[index].Label == label)
                {
                    return static_cast<Int32>(index);
                }
            }
            return -1;
        }

        /// <summary>按标签读值（只取首个匹配行）。</summary>
        /// <param name="label">标签文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] bool TryGetValue(const String& label, String& value) const
        {
            const Int32 index = IndexOf(label);
            if (index < 0) { return false; }
            value = Items[static_cast<SizeType>(index)].Value;
            return true;
        }

        /// <summary>按标签改值（只改首个匹配行；值相同不重绘）。</summary>
        /// <param name="label">标签文本。</param>
        /// <param name="value">新值。</param>
        /// <returns>找到并写入返回 true。</returns>
        bool SetValue(const String& label, const String& value)
        {
            const Int32 index = IndexOf(label);
            if (index < 0) { return false; }
            Item& item = Items[static_cast<SizeType>(index)];
            if (item.Value == value) { return true; }
            item.Value = value;
            InvalidateMeasure();
            InvalidateVisual();
            return true;
        }

        /// <summary>按标签删除首个匹配行。</summary>
        /// <param name="label">标签文本。</param>
        /// <returns>删除成功返回 true。</returns>
        bool RemoveItem(const String& label)
        {
            const Int32 index = IndexOf(label);
            if (index < 0) { return false; }
            Items.RemoveAt(index);
            InvalidateMeasure();
            InvalidateVisual();
            return true;
        }

        /// <summary>第 index 行的矩形（表面坐标）。</summary>
        /// <param name="index">行下标。</param>
        /// <returns>行矩形；越界为空。</returns>
        [[nodiscard]] UiRect GetRowRect(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Items.Count())
            {
                return UiRect();
            }
            const Int32 rowHeight = RowHeight < 8 ? 8 : RowHeight;
            const Int32 spacing = RowSpacing > 0 ? RowSpacing : 0;
            return UiRect(finalRect.X + Padding.Left,
                          finalRect.Y + Padding.Top + index * (rowHeight + spacing),
                          finalRect.Width - Padding.Horizontal(), rowHeight);
        }

        /// <summary>实际标签列宽（固定值或自动值）。</summary>
        /// <returns>标签列宽。</returns>
        [[nodiscard]] Int32 EffectiveLabelWidth() const
        {
            if (LabelWidth > 0) { return LabelWidth; }
            Int32 maximum = 0;
            for (const Item& item : Items)
            {
                const Int32 width = GuiFontMetrics::MeasureWidth(item.Label.View(), FontScale);
                if (width > maximum) { maximum = width; }
            }
            return maximum + 12;
        }

        /// <summary>测量：标签列 + 最宽值 + 内边距。</summary>
        /// <param name="available">可用空间（未使用）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 labelWidth = EffectiveLabelWidth();
            Int32 maximumValue = 0;
            for (const Item& item : Items)
            {
                const Int32 width = GuiFontMetrics::MeasureWidth(item.Value.View(), FontScale);
                if (width > maximumValue) { maximumValue = width; }
            }
            const Int32 rowHeight = RowHeight < 8 ? 8 : RowHeight;
            const Int32 spacing = RowSpacing > 0 ? RowSpacing : 0;
            const SizeType count = Items.Count();
            const Int32 height = count == 0
                                     ? Padding.Vertical()
                                     : Padding.Vertical() +
                                           static_cast<Int32>(count) * rowHeight +
                                           static_cast<Int32>(count - 1) * spacing;
            return UiSize(labelWidth + maximumValue + Padding.Horizontal(), height);
        }

        /// <summary>渲染：标签列 + 值列 + 可选分隔线。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 labelWidth = EffectiveLabelWidth();
            for (SizeType index = 0; index < Items.Count(); ++index)
            {
                const UiRect row = GetRowRect(static_cast<Int32>(index));
                if (row.Width <= 0) { continue; }
                const Int32 textY = row.Y + (row.Height - textHeight) / 2;
                context.DrawText(Items[index].Label.View(), row.X, textY, LabelColor,
                                 FontScale);
                context.DrawText(Items[index].Value.View(), row.X + labelWidth, textY,
                                 ValueColor, FontScale);
                if (ShowSeparators && index + 1 < Items.Count())
                {
                    const Int32 lineY = row.Y + row.Height + (RowSpacing > 0 ? RowSpacing / 2 : 0);
                    context.DrawLine(row.X, lineY, row.X + row.Width, lineY, SeparatorColor);
                }
            }
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_DATA_DISPLAY_H
