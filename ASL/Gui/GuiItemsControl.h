#pragma once

// ============================================================================
//  ASL/Gui/GuiItemsControl.h
//  数据驱动列表：ItemsSource + ItemTemplate + 虚拟化（只实例化可见区间）
//
//  与 WPF 的对应
//  --------------------------------------------------------------------------
//  * Items            ≈ ItemsSource（这里是字符串列表，足够覆盖清单/下拉/日志）
//  * ItemTemplate     ≈ DataTemplate：按 (下标, 文本) 造一个元素
//  * ItemHeight       ≈ ItemContainerStyle 的固定行高
//  * ScrollOffset     ≈ ScrollViewer.VerticalOffset
//  * IsVirtualizing   ≈ VirtualizingStackPanel.IsVirtualizing
//
//  为什么值得单独做一层
//  --------------------------------------------------------------------------
//  既有 ListBox 把「文本列表 + 绘制」写死在一个类里，条目多了要整表遍历。
//  这里把「数据 → 容器」拆开：滚动时只保留可视区 + 上下各 2 行（overscan），
//  其余容器回收；1000 条数据只会有 ~12 个元素对象。ItemTemplate 为空时
//  直接走 RenderContext 画文本，连容器对象都不建。
//
//  键盘与鼠标
//  --------------------------------------------------------------------------
//  Click 选中行；Up/Down 移动选中并自动滚入视野；Home/End 跳到首尾。
//  选中变化通过 SelectionChanged 通知（参数为下标，-1 表示清空）。
// ============================================================================

#include "Gui.h"

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../String.h"

#include <functional>

namespace ASL::Gui
{
    /// <summary>虚拟化列表控件。</summary>
    class ItemsControl : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ItemsControl"; }

        /// <summary>列表可以获得键盘焦点（点击后 Up/Down 才生效）。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>数据项（对应 ItemsSource）。</summary>
        Collections::List<String> Items;
        /// <summary>行高（像素，≥1）。</summary>
        Int32 ItemHeight = 22;
        /// <summary>行间距。</summary>
        Int32 ItemSpacing = 0;
        /// <summary>未显式指定高度时用于测量的可见行数。</summary>
        Int32 ViewportRows = 8;
        /// <summary>是否启用虚拟化。</summary>
        bool IsVirtualizing = true;
        /// <summary>垂直滚动偏移（像素）。</summary>
        Int32 ScrollOffset = 0;
        /// <summary>当前选中下标（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>选中高亮色。</summary>
        Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>交替行底色（完全透明表示不画）。</summary>
        Drawing::Color AlternatingRowBackground = Drawing::Color::FromArgb(0x00000000u);
        /// <summary>条目模板；为空时直接绘制文本。</summary>
        std::function<UiElement*(SizeType index, const String& item)> ItemTemplate;
        /// <summary>选中变化回调。</summary>
        std::function<void(ItemsControl&, Int32)> SelectionChanged;

        /// <summary>设置条目模板（会触发重新布局）。</summary>
        /// <param name="factory">模板回调；空表示直接绘制文本。</param>
        void SetItemTemplate(std::function<UiElement*(SizeType, const String&)> factory)
        {
            ItemTemplate = std::move(factory);
            realizedCount = 0;
            realizedStart = 0;
            containers.Clear();
            realizedCount = 0;
            LayoutContainers();
            InvalidateMeasure();
        }

        /// <summary>追加一项。</summary>
        /// <param name="item">文本。</param>
        void AddItem(String item)
        {
            Items.PushBack(std::move(item));
            InvalidateMeasure();
        }

        /// <summary>清空数据与容器。</summary>
        void ClearItems()
        {
            Items.Clear();
            SelectedIndex = -1;
            ScrollOffset = 0;
            ReleaseContainers();
            InvalidateMeasure();
        }

        /// <summary>当前已实例化的条目数（可视区 + overscan；虚拟化是否生效的直接证据）。</summary>
        [[nodiscard]] SizeType RealizedCount() const noexcept { return realizedCount; }

        /// <summary>第一个已实例化的数据下标。</summary>
        [[nodiscard]] Int32 FirstRealizedIndex() const noexcept { return realizedStart; }

        /// <summary>把选中项滚入视野。</summary>
        /// <param name="index">数据下标。</param>
        void ScrollIntoView(Int32 index)
        {
            if (index < 0 || index >= static_cast<Int32>(Items.Count())) { return; }
            const Int32 rowHeight = RowHeight();
            const Int32 visible = FullRows();
            const Int32 top = index * rowHeight;
            const Int32 bottom = top + rowHeight;
            Int32 offset = ScrollOffset;
            if (top < offset) { offset = top; }
            else if (bottom > offset + visible * rowHeight) { offset = bottom - visible * rowHeight; }
            SetScrollOffset(offset);
        }

        /// <summary>设置滚动偏移（自动夹到合法范围）。</summary>
        /// <param name="offset">像素偏移。</param>
        void SetScrollOffset(Int32 offset)
        {
            const Int32 maxOffset = MaxScrollOffset();
            const Int32 clamped = offset < 0 ? 0 : (offset > maxOffset ? maxOffset : offset);
            if (clamped == ScrollOffset) { return; }
            ScrollOffset = clamped;
            LayoutContainers();
            InvalidateMeasure();
        }

        /// <summary>内容总高度（像素）。</summary>
        [[nodiscard]] Int32 ContentHeight() const noexcept
        {
            if (Items.IsEmpty()) { return 0; }
            return static_cast<Int32>(Items.Count()) * RowHeight() - ItemSpacing;
        }

        /// <summary>最大滚动偏移。</summary>
        [[nodiscard]] Int32 MaxScrollOffset() const noexcept
        {
            const Int32 visible = FullRows() * RowHeight();
            const Int32 total = ContentHeight();
            return total > visible ? total - visible : 0;
        }

        /// <summary>选中的文本；无选中为空串。</summary>
        [[nodiscard]] String SelectedItem() const
        {
            if (SelectedIndex < 0 || SelectedIndex >= static_cast<Int32>(Items.Count()))
            {
                return String();
            }
            return Items[static_cast<SizeType>(SelectedIndex)];
        }

        /// <summary>按表面 Y 坐标反查数据下标（命中测试用）。</summary>
        /// <param name="y">表面 Y。</param>
        /// <returns>下标；不在条目区时返回 -1。</returns>
        [[nodiscard]] Int32 IndexAt(Int32 y) const noexcept
        {
            const Int32 local = y - finalRect.Y + ScrollOffset;
            if (local < 0 || local >= ContentHeight()) { return -1; }
            const Int32 rowHeight = RowHeight();
            const Int32 index = local / rowHeight;
            return index < static_cast<Int32>(Items.Count()) ? index : -1;
        }

        /// <summary>测量：宽度取最长条目，高度取可见行数或显式高度。</summary>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = 0;
            for (SizeType i = 0; i < Items.Count(); ++i)
            {
                const Int32 measured = GuiFontMetrics::MeasureWidth(Items[i].View());
                if (measured > width) { width = measured; }
            }
            width += 8;
            const Int32 rows = ViewportRows < 1 ? 1 : ViewportRows;
            Int32 height = rows * RowHeight();
            const Int32 content = ContentHeight();
            if (content > 0 && content < height) { height = content; }
            if (available.Width > 0 && width > available.Width) { width = available.Width; }
            return UiSize(width, height);
        }

        /// <summary>排列：重建可视区容器并摆位。</summary>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            (void)finalRect;
            LayoutContainers();
        }

        /// <summary>渲染：选中/交替底色 + 文本或模板子元素。</summary>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility != UiVisibility::Visible || finalRect.Width <= 0 ||
                finalRect.Height <= 0)
            {
                return;
            }
            if (Background.A != 0) { context.FillRectangle(finalRect, Background); }
            if (BorderBrush.A != 0) { context.DrawRectangleOutline(finalRect, BorderBrush); }

            context.PushClip(finalRect);
            const Int32 rowHeight = RowHeight();
            const Int32 first = realizedStart;
            // 用逻辑窗口（realizedCount）而不是容器数量：没有 ItemTemplate 时
            // 只有逻辑窗口、没有容器对象，按容器数量遍历会一行都画不出来。
            const Int32 last = first + static_cast<Int32>(realizedCount);
            for (Int32 index = first; index < last && index < static_cast<Int32>(Items.Count());
                 ++index)
            {
                const Int32 top = finalRect.Y + index * rowHeight - ScrollOffset;
                if (top + ItemHeight <= finalRect.Y ||
                    top >= finalRect.Y + finalRect.Height)
                {
                    continue;
                }
                const UiRect row(finalRect.X, top, finalRect.Width, ItemHeight);
                if (index == SelectedIndex)
                {
                    context.FillRectangle(row, SelectionColor);
                }
                else if (AlternatingRowBackground.A != 0 && (index % 2) == 1)
                {
                    context.FillRectangle(row, AlternatingRowBackground);
                }

                const SizeType containerIndex = static_cast<SizeType>(index - first);
                if (containerIndex < containers.Count() && containers[containerIndex] != nullptr)
                {
                    containers[containerIndex]->RenderSelfAndChildren(context);
                }
                else
                {
                    const Int32 textY = top + (ItemHeight - GuiFontMetrics::GlyphHeight()) / 2;
                    context.DrawText(Items[static_cast<SizeType>(index)].View(), row.X + 4, textY,
                                     Foreground);
                }
            }
            context.PopClip();
        }

        /// <summary>鼠标按下：选中命中行。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            const Int32 index = IndexAt(args.Position.Y);
            if (index >= 0) { SetSelectedIndex(index); }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：Up/Down/Home/End/PageUp/PageDown。</summary>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count > 0)
            {
                Int32 next = SelectedIndex;
                switch (args.Key)
                {
                case UiKey::Up: next = next <= 0 ? 0 : next - 1; break;
                case UiKey::Down: next = next < 0 ? 0 : (next + 1 < count ? next + 1 : count - 1); break;
                case UiKey::Home: next = 0; break;
                case UiKey::End: next = count - 1; break;
                case UiKey::PageUp:
                    next = next - VisibleRowCount() < 0 ? 0 : next - VisibleRowCount();
                    break;
                case UiKey::PageDown:
                    next = next + VisibleRowCount() > count - 1 ? count - 1
                                                                : next + VisibleRowCount();
                    break;
                case UiKey::Space:
                case UiKey::Enter:
                    if (next >= 0) { ScrollIntoView(next); }
                    return true;
                default:
                    return UiElement::OnKeyPressed(args);
                }
                SetSelectedIndex(next);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>设置选中并通知。</summary>
        /// <param name="index">下标；越界按 -1 处理。</param>
        void SetSelectedIndex(Int32 index)
        {
            if (index >= static_cast<Int32>(Items.Count())) { index = -1; }
            if (index < 0) { index = -1; }
            if (index == SelectedIndex) { return; }
            SelectedIndex = index;
            if (index >= 0) { ScrollIntoView(index); }
            if (SelectionChanged) { SelectionChanged(*this, index); }
            LayoutContainers();
            InvalidateMeasure();
        }

    private:
        /// <summary>行步进（行高 + 间距，至少 1）。</summary>
        [[nodiscard]] Int32 RowHeight() const noexcept
        {
            const Int32 step = ItemHeight + ItemSpacing;
            return step > 0 ? step : 1;
        }

        /// <summary>完整可见的行数（滚动计算用；不含被切掉的那一行）。</summary>
        [[nodiscard]] Int32 FullRows() const noexcept
        {
            if (finalRect.Height > 0) { return finalRect.Height / RowHeight(); }
            return ViewportRows < 1 ? 1 : ViewportRows;
        }

        /// <summary>可视行数（绘制窗口用，含部分可见的一行）。</summary>
        [[nodiscard]] Int32 VisibleRowCount() const noexcept
        {
            if (finalRect.Height > 0) { return finalRect.Height / RowHeight() + 1; }
            return ViewportRows < 1 ? 1 : ViewportRows;
        }

        /// <summary>重建可视区容器并摆位（布局趟与滚动/选中都会走这里）。</summary>
        void LayoutContainers()
        {
            EnsureContainers();
            if (finalRect.Width <= 0) { return; }
            for (SizeType i = 0; i < containers.Count(); ++i)
            {
                const Int32 index = realizedStart + static_cast<Int32>(i);
                if (index >= static_cast<Int32>(Items.Count())) { break; }
                const Int32 top = finalRect.Y + index * RowHeight() - ScrollOffset;
                containers[i]->Arrange(UiRect(finalRect.X, top, finalRect.Width, ItemHeight));
            }
        }

        /// <summary>释放全部容器。</summary>
        void ReleaseContainers() noexcept
        {
            containers.Clear();
            realizedStart = 0;
            realizedCount = 0;
        }

        /// <summary>按可视区重建容器（虚拟化时只建可见行 + overscan）。</summary>
        void EnsureContainers()
        {
            const Int32 total = static_cast<Int32>(Items.Count());
            if (total == 0)
            {
                ReleaseContainers();
                realizedCount = 0;
                return;
            }
            const Int32 rowHeight = RowHeight();
            const Int32 overscan = 2;
            Int32 start = IsVirtualizing ? (ScrollOffset / rowHeight) - overscan : 0;
            if (start < 0) { start = 0; }
            Int32 end = total;
            if (IsVirtualizing)
            {
                const Int32 visibleRows = finalRect.Height > 0 ? finalRect.Height / rowHeight + 2
                                                              : ViewportRows;
                end = start + visibleRows + overscan * 2;
                if (end > total) { end = total; }
            }

            realizedCount = static_cast<SizeType>(end - start);
            if (ItemTemplate == nullptr)
            {
                if (!containers.IsEmpty()) { containers.Clear(); }
                realizedStart = start;
                return;
            }

            // 窗口没变就复用已有容器，避免每帧重造元素
            if (start == realizedStart &&
                static_cast<Int32>(containers.Count()) == end - start)
            {
                return;
            }

            containers.Clear();
            realizedStart = start;
            for (Int32 index = start; index < end; ++index)
            {
                UiElement* element = ItemTemplate(static_cast<SizeType>(index),
                                                  Items[static_cast<SizeType>(index)]);
                containers.PushBack(Memory::UniquePointer<UiElement>(element));
            }
        }

        Collections::List<Memory::UniquePointer<UiElement>> containers;
        Int32 realizedStart = 0;
        SizeType realizedCount = 0;
    };
}  // namespace ASL::Gui
