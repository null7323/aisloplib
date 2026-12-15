// ============================================================================
//  ASL/Gui/GuiWinUILayout.h
//  布局补充控件：
//    * MasonryPanel            —— 瀑布流布局（按最短列放置）
//    * VirtualizingStackPanel  —— 固定行高的虚拟化纵向面板
// ============================================================================
#ifndef ASL_GUI_WINUILAYOUT_H
#define ASL_GUI_WINUILAYOUT_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>
    /// 瀑布流面板：按最短列依次放置子元素，列高由子元素期望高度决定。
    /// 列数固定或按最小列宽自动计算。
    /// </summary>
    class MasonryPanel final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "MasonryPanel"; }

        /// <summary>固定列数；0 表示按 <c>MinColumnWidth</c> 自动计算。</summary>
        Int32 Columns = 0;
        /// <summary>自动列宽下限。</summary>
        Int32 MinColumnWidth = 160;
        /// <summary>列间距。</summary>
        Int32 ColumnSpacing = 8;
        /// <summary>行间距。</summary>
        Int32 RowSpacing = 8;

        /// <summary>按可用宽度计算实际列数（至少 1）。</summary>
        /// <param name="width">可用宽度。</param>
        /// <returns>列数。</returns>
        [[nodiscard]] Int32 EffectiveColumns(Int32 width) const noexcept
        {
            if (Columns > 0) { return Columns; }
            const Int32 minimum = MinColumnWidth > 0 ? MinColumnWidth : 1;
            const Int32 spacing = ColumnSpacing > 0 ? ColumnSpacing : 0;
            const Int32 columns = (width + spacing) / (minimum + spacing);
            return columns > 0 ? columns : 1;
        }

        /// <summary>第 index 列的宽度（余数分给最后一列）。</summary>
        /// <param name="width">可用宽度。</param>
        /// <param name="index">列下标。</param>
        /// <returns>列宽。</returns>
        [[nodiscard]] Int32 ColumnWidth(Int32 width, Int32 index) const noexcept
        {
            const Int32 columns = EffectiveColumns(width);
            const Int32 spacing = ColumnSpacing > 0 ? ColumnSpacing : 0;
            const Int32 base = (width - (columns - 1) * spacing) / columns;
            if (index < columns - 1) { return base; }
            return width - (columns - 1) * (base + spacing);
        }

        /// <summary>测量：依次放入最短列，返回总高度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 width = available.Width > 0 ? available.Width
                                                    : (MinColumnWidth > 0 ? MinColumnWidth : 1);
            const Int32 columns = EffectiveColumns(width);
            Collections::List<Int32> heights;
            for (Int32 index = 0; index < columns; ++index) { heights.PushBack(0); }
            Int32 contentHeight = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed) { continue; }
                child->Measure(UiSize(ColumnWidth(width, 0), 0x7FFFFFFF));
                const UiSize& desired = child->GetDesiredSize();
                Int32 shortest = 0;
                for (Int32 column = 1; column < columns; ++column)
                {
                    if (heights[column] < heights[shortest]) { shortest = column; }
                }
                const Int32 spacing = heights[shortest] > 0 ? RowSpacing : 0;
                heights[shortest] += desired.Height + spacing;
                if (heights[shortest] > contentHeight)
                {
                    contentHeight = heights[shortest];
                }
            }
            return UiSize(width, contentHeight);
        }

        /// <summary>排列：按最短列放置子元素。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            const Int32 contentX = rect.X + Padding.Left;
            const Int32 contentY = rect.Y + Padding.Top;
            const Int32 width = rect.Width - Padding.Horizontal();
            const Int32 columns = EffectiveColumns(width);
            Collections::List<Int32> heights;
            for (Int32 index = 0; index < columns; ++index) { heights.PushBack(0); }
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed) { continue; }
                Int32 shortest = 0;
                for (Int32 column = 1; column < columns; ++column)
                {
                    if (heights[column] < heights[shortest]) { shortest = column; }
                }
                const Int32 spacing = heights[shortest] > 0 ? RowSpacing : 0;
                const Int32 x = contentX + shortest * (ColumnWidth(width, 0) + ColumnSpacing);
                const Int32 y = contentY + heights[shortest] + spacing;
                Int32 childWidth = ColumnWidth(width, shortest);
                if (childWidth < 0) { childWidth = 0; }
                const Int32 childHeight = child->GetDesiredSize().Height;
                child->Arrange(UiRect(x, y, childWidth, childHeight));
                heights[shortest] += childHeight + spacing;
            }
        }
    };

    /// <summary>
    /// 固定行高的虚拟化纵向面板：只排列视口内的子元素，其余子元素收到空矩形。
    /// 支持滚轮与程序化滚动，适合长列表。
    /// </summary>
    class VirtualizingStackPanel final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "VirtualizingStackPanel"; }

        /// <summary>每行高度。</summary>
        Int32 ItemHeight = 28;
        /// <summary>当前滚动偏移（像素）。</summary>
        Int32 ScrollOffset = 0;
        /// <summary>滚轮每 120 增量滚动的像素。</summary>
        Int32 WheelStep = 60;

        /// <summary>内容总高度。</summary>
        /// <returns>子元素数 × 行高。</returns>
        [[nodiscard]] Int32 ExtentHeight() const noexcept
        {
            const Int32 height = ItemHeight > 0 ? ItemHeight : 1;
            return static_cast<Int32>(children.Count()) * height;
        }

        /// <summary>最大滚动偏移。</summary>
        /// <returns>内容高度超视口的部分；无溢出为 0。</returns>
        [[nodiscard]] Int32 MaxScroll() const noexcept
        {
            const Int32 overflow = ExtentHeight() - finalRect.Height;
            return overflow > 0 ? overflow : 0;
        }

        /// <summary>当前视口内的首个子元素下标。</summary>
        /// <returns>首下标。</returns>
        [[nodiscard]] Int32 FirstVisibleIndex() const noexcept
        {
            const Int32 height = ItemHeight > 0 ? ItemHeight : 1;
            return ScrollOffset / height;
        }

        /// <summary>设置滚动偏移（自动钳制）。</summary>
        /// <param name="offset">目标偏移。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetScrollOffset(Int32 offset)
        {
            if (offset < 0) { offset = 0; }
            const Int32 limit = MaxScroll();
            if (offset > limit) { offset = limit; }
            if (offset == ScrollOffset) { return false; }
            ScrollOffset = offset;
            InvalidateMeasure();
            return true;
        }

        /// <summary>滚动到指定子元素。</summary>
        /// <param name="index">子元素下标。</param>
        void ScrollToIndex(Int32 index)
        {
            if (index < 0 || static_cast<SizeType>(index) >= children.Count()) { return; }
            const Int32 height = ItemHeight > 0 ? ItemHeight : 1;
            const Int32 top = index * height;
            if (top < ScrollOffset) { (void)SetScrollOffset(top); }
            else if (top + height > ScrollOffset + finalRect.Height)
            {
                (void)SetScrollOffset(top + height - finalRect.Height);
            }
        }

        /// <summary>测量：只测量视口内的子元素。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>视口尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 height = ItemHeight > 0 ? ItemHeight : 1;
            const Int32 viewport = available.Height > 0 ? available.Height
                                                        : ExtentHeight();
            const Int32 viewStart = ScrollOffset;
            const Int32 viewEnd = ScrollOffset + viewport;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed) { continue; }
                const Int32 position = static_cast<Int32>(index);
                const Int32 top = position * height;
                if (top + height <= viewStart || top >= viewEnd)
                {
                    child->Measure(UiSize(0, 0));
                    continue;
                }
                child->Measure(UiSize(available.Width, height));
            }
            return UiSize(available.Width, viewport);
        }

        /// <summary>排列：只排列视口内的子元素。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            const Int32 height = ItemHeight > 0 ? ItemHeight : 1;
            (void)SetScrollOffset(ScrollOffset);
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                const Int32 position = static_cast<Int32>(index);
                const Int32 top = position * height - ScrollOffset;
                if (top + height <= 0 || top >= rect.Height)
                {
                    child->Arrange(UiRect(rect.X, rect.Y, 0, 0));
                    continue;
                }
                const Int32 y = rect.Y + top;
                child->Arrange(UiRect(rect.X + Padding.Left, y,
                                      rect.Width - Padding.Horizontal(), height));
            }
        }

        /// <summary>滚轮滚动。</summary>
        /// <param name="args">滚轮事件参数。</param>
        /// <returns>偏移变化返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            const Int32 step = args.Delta > 0 ? -WheelStep : WheelStep;
            return SetScrollOffset(ScrollOffset + step) || UiElement::OnMouseWheel(args);
        }

        /// <summary>键盘：上下键滚动一行、PageUp/PageDown 滚动一页、Home/End 到端点。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            const Int32 height = ItemHeight > 0 ? ItemHeight : 1;
            switch (args.Key)
            {
                case UiKey::Up: return SetScrollOffset(ScrollOffset - height);
                case UiKey::Down: return SetScrollOffset(ScrollOffset + height);
                case UiKey::PageUp: return SetScrollOffset(ScrollOffset - finalRect.Height);
                case UiKey::PageDown: return SetScrollOffset(ScrollOffset + finalRect.Height);
                case UiKey::Home: return SetScrollOffset(0);
                case UiKey::End: return SetScrollOffset(MaxScroll());
                default: return UiElement::OnKeyPressed(args);
            }
        }
    };
    /// <summary>
    /// 虚拟化网格视图：固定单元格大小，按列数排布，只渲染可视行。
    /// 支持选中、鼠标点击、方向键/Page/Home/End 与滚轮。
    /// </summary>
    class ItemsView final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ItemsView"; }

        /// <summary>条目总数。</summary>
        Int32 ItemCount = 0;
        /// <summary>单元格宽度。</summary>
        Int32 ItemWidth = 120;
        /// <summary>单元格高度。</summary>
        Int32 ItemHeight = 80;
        /// <summary>列间距。</summary>
        Int32 ColumnSpacing = 8;
        /// <summary>行间距。</summary>
        Int32 RowSpacing = 8;
        /// <summary>垂直滚动偏移。</summary>
        Int32 ScrollOffset = 0;
        /// <summary>滚轮每 120 增量滚动的像素。</summary>
        Int32 WheelStep = 60;
        /// <summary>当前选中下标（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>视图底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFF1E1E1Eu);
        /// <summary>选中单元格底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF094771u);
        /// <summary>单元格绘制回调：context / 下标 / 单元格矩形。</summary>
        Delegate<void(RenderContext&, Int32, const UiRect&)> ItemTemplate;
        /// <summary>单元格点击（参数为下标）。</summary>
        DelegateList<void(ItemsView&, Int32)> ItemInvoked;
        /// <summary>选中变化（参数为下标）。</summary>
        DelegateList<void(ItemsView&, Int32)> SelectionChanged;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>当前列数（至少 1）。</summary>
        /// <returns>列数。</returns>
        [[nodiscard]] Int32 Columns() const noexcept
        {
            const Int32 cell = ItemWidth > 0 ? ItemWidth : 1;
            const Int32 spacing = ColumnSpacing > 0 ? ColumnSpacing : 0;
            const Int32 columns = (finalRect.Width + spacing) / (cell + spacing);
            return columns > 0 ? columns : 1;
        }

        /// <summary>行数。</summary>
        /// <returns>行数。</returns>
        [[nodiscard]] Int32 RowCount() const noexcept
        {
            if (ItemCount <= 0) { return 0; }
            const Int32 columns = Columns();
            return (ItemCount + columns - 1) / columns;
        }

        /// <summary>内容总高度。</summary>
        /// <returns>行数 × 行高与间距。</returns>
        [[nodiscard]] Int32 ContentHeight() const noexcept
        {
            const Int32 rows = RowCount();
            if (rows <= 0) { return 0; }
            const Int32 height = ItemHeight > 0 ? ItemHeight : 1;
            const Int32 spacing = RowSpacing > 0 ? RowSpacing : 0;
            return rows * height + (rows - 1) * spacing;
        }

        /// <summary>最大滚动偏移。</summary>
        /// <returns>内容高度超视口的部分；无溢出为 0。</returns>
        [[nodiscard]] Int32 MaxScroll() const noexcept
        {
            const Int32 overflow = ContentHeight() - finalRect.Height;
            return overflow > 0 ? overflow : 0;
        }

        /// <summary>设置滚动偏移（自动钳制）。</summary>
        /// <param name="offset">目标偏移。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetScrollOffset(Int32 offset)
        {
            if (offset < 0) { offset = 0; }
            const Int32 limit = MaxScroll();
            if (offset > limit) { offset = limit; }
            if (offset == ScrollOffset) { return false; }
            ScrollOffset = offset;
            InvalidateVisual();
            return true;
        }

        /// <summary>滚动到指定条目。</summary>
        /// <param name="index">条目下标。</param>
        void ScrollToItem(Int32 index)
        {
            if (index < 0 || index >= ItemCount) { return; }
            const Int32 row = index / Columns();
            const Int32 height = (ItemHeight > 0 ? ItemHeight : 1) +
                                 (RowSpacing > 0 ? RowSpacing : 0);
            const Int32 top = row * height;
            if (top < ScrollOffset) { (void)SetScrollOffset(top); }
            else if (top + ItemHeight > ScrollOffset + finalRect.Height)
            {
                (void)SetScrollOffset(top + ItemHeight - finalRect.Height);
            }
        }

        /// <summary>选中指定条目。</summary>
        /// <param name="index">条目下标；-1 表示清空选择。</param>
        /// <returns>选中发生变化返回 true。</returns>
        bool SetSelectedIndex(Int32 index)
        {
            if (index < -1 || index >= ItemCount || index == SelectedIndex)
            {
                return false;
            }
            SelectedIndex = index;
            if (index >= 0) { ScrollToItem(index); }
            InvalidateVisual();
            (void)SelectionChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>条目矩形（含滚动偏移）。</summary>
        /// <param name="index">条目下标。</param>
        /// <returns>单元格矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ItemRect(Int32 index) const noexcept
        {
            if (index < 0 || index >= ItemCount) { return UiRect(); }
            const Int32 columns = Columns();
            const Int32 row = index / columns;
            const Int32 column = index % columns;
            const Int32 x = finalRect.X + column * (ItemWidth + ColumnSpacing);
            const Int32 y = finalRect.Y + row * (ItemHeight + RowSpacing) - ScrollOffset;
            return UiRect(x, y, ItemWidth, ItemHeight);
        }

        /// <summary>测量：视口高度（内容高度不足时取内容高度）。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 width = available.Width > 0 ? available.Width : ItemWidth;
            const Int32 content = ContentHeight();
            const Int32 height = available.Height > 0 ? available.Height : content;
            return UiSize(width, height);
        }

        /// <summary>布局：记录最终矩形并钳制滚动。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            (void)SetScrollOffset(ScrollOffset);
        }

        /// <summary>渲染：底色、选中单元格与可视条目。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRectangle(finalRect, Background);
            if (ItemCount <= 0) { return; }
            const Int32 rowStride = (ItemHeight > 0 ? ItemHeight : 1) +
                                    (RowSpacing > 0 ? RowSpacing : 0);
            const Int32 firstRow = ScrollOffset / rowStride;
            const Int32 lastRow = (ScrollOffset + finalRect.Height) / rowStride + 1;
            const Int32 columns = Columns();
            for (Int32 row = firstRow; row <= lastRow; ++row)
            {
                for (Int32 column = 0; column < columns; ++column)
                {
                    const Int32 index = row * columns + column;
                    if (index < 0 || index >= ItemCount) { continue; }
                    const UiRect cell = ItemRect(index);
                    const UiRect visible = cell.Intersect(finalRect);
                    if (visible.IsEmpty()) { continue; }
                    if (index == SelectedIndex)
                    {
                        context.FillRectangle(visible, SelectedBackground);
                    }
                    if (ItemTemplate != nullptr)
                    {
                        context.PushClip(visible);
                        ItemTemplate(context, index, cell);
                        context.PopClip();
                    }
                }
            }
        }

        /// <summary>命中测试。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回自身。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            return finalRect.Contains(point) ? this : nullptr;
        }

        /// <summary>鼠标点击：选中并触发条目回调。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>命中条目返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            for (Int32 index = 0; index < ItemCount; ++index)
            {
                if (ItemRect(index).Contains(args.Position))
                {
                    (void)SetSelectedIndex(index);
                    (void)ItemInvoked.Invoke(*this, index);
                    return true;
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>滚轮：改变垂直偏移。</summary>
        /// <param name="args">滚轮事件参数。</param>
        /// <returns>偏移变化返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            const Int32 step = args.Delta > 0 ? -WheelStep : WheelStep;
            return SetScrollOffset(ScrollOffset + step) || UiElement::OnMouseWheel(args);
        }

        /// <summary>键盘：方向键按行列移动选中项，Page/Home/End 跳转。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || ItemCount <= 0) { return false; }
            const Int32 columns = Columns();
            Int32 target = SelectedIndex < 0 ? 0 : SelectedIndex;
            switch (args.Key)
            {
                case UiKey::Left: target -= 1; break;
                case UiKey::Right: target += 1; break;
                case UiKey::Up: target -= columns; break;
                case UiKey::Down: target += columns; break;
                case UiKey::PageUp: target -= columns * (finalRect.Height / (ItemHeight + 1)); break;
                case UiKey::PageDown: target += columns * (finalRect.Height / (ItemHeight + 1)); break;
                case UiKey::Home: target = 0; break;
                case UiKey::End: target = ItemCount - 1; break;
                default: return UiElement::OnKeyPressed(args);
            }
            if (target < 0) { target = 0; }
            if (target >= ItemCount) { target = ItemCount - 1; }
            return SetSelectedIndex(target);
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUILAYOUT_H
