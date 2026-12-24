#pragma once

// ============================================================================
//  ASL/Gui/GuiControls.h
//  GUI 控件扩充（第二轮）：更多面板、列表类控件、滑动/进度、声明式加载
//
//    * Canvas      —— 绝对定位面板（子元素用 Left/Top/Width/Height 附加属性）
//    * WrapPanel   —— 换行堆叠（按可用宽度折行）
//    * DockPanel   —— 停靠面板（LastChildFill）
//    * ListBox     —— 文本条目列表（选中项 + SelectionChanged）
//    * ComboBox    —— 下拉选择（展开/收起 + 选中项渲染）
//    * Slider      —— 滑杆（最小/最大/值 + ValueChanged）
//    * ProgressBar —— 进度条（0..100）
//    * RadioButton —— 单选按钮（组名互斥）
//    * ScrollViewer —— 带滚动偏移的视口（滚轮语义入口）
//    * GuiStyle    —— 轻量样式包（前景/背景/边框/字号），按控件类型应用
//    * UiLoader    —— 从 Serialization::JsonValue 声明式构建元素树
//                     （{"type":"StackPanel","children":[...],"props":{...}}）
// ============================================================================


#include "../Serialization/Json.h"
#include "../Serialization/Json/JsonNode.h"

#include <cmath>

// Gui.h 与本文件互相依赖：Gui.h 需要本文件的控件，本文件的控件需要 Gui.h 的
// UiElement/Panel/RenderContext。`#pragma once` 不能保护"被直接当主文件编译"
// 的那个头，所以用两个宏做双向包含守卫：
//   * ASL_GUI_BASE_H        —— Gui.h 已（或正在）展开；
//   * ASL_GUI_CONTROLS_BODY —— 本文件正文已（或正在）展开。
#ifndef ASL_GUI_BASE_H
    #include "Gui.h"
#endif

#ifndef ASL_GUI_CONTROLS_BODY
#define ASL_GUI_CONTROLS_BODY 1

namespace ASL::Gui
{
    // ========================================================================
    //  Canvas —— 绝对定位面板
    // ========================================================================

    /// <summary>绝对定位面板（子元素矩形由附加属性显式指定）。</summary>
    class Canvas final : public Panel
    {
    public:
        /// <summary>设置子元素的画布矩形。</summary>
        /// <param name="child">子元素（必须已 AddChild）。</param>
        /// <param name="rect">画布内矩形。</param>
        void SetChildRect(const UiElement* child, const UiRect& rect)
        {
            for (SizeType index = 0; index < rects.Count(); ++index)
            {
                if (rects[index].Element == child)
                {
                    rects[index].Rect = rect;
                    InvalidateMeasure();
                    return;
                }
            }
            rects.PushBack(CanvasAssignment(child, rect));
            InvalidateMeasure();
        }

        /// <summary>测量：取所有子矩形的包围盒。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>包围盒尺寸（至少为可用尺寸）。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 maxX = 0;
            Int32 maxY = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const UiRect* rect = FindRect(children[index].Get());
                if (rect == nullptr)
                {
                    continue;
                }
                children[index]->Measure(UiSize(rect->Width, rect->Height));
                if (rect->X + rect->Width > maxX)
                {
                    maxX = rect->X + rect->Width;
                }
                if (rect->Y + rect->Height > maxY)
                {
                    maxY = rect->Y + rect->Height;
                }
            }
            return UiSize(maxX > available.Width ? maxX : available.Width,
                          maxY > available.Height ? maxY : available.Height);
        }

        /// <summary>排列：按附加属性矩形放置。</summary>
        /// <param name="finalRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const UiRect* rect = FindRect(children[index].Get());
                if (rect == nullptr)
                {
                    children[index]->Arrange(UiRect(finalRect.X, finalRect.Y, 0, 0));
                    continue;
                }
                children[index]->Arrange(UiRect(finalRect.X + rect->X, finalRect.Y + rect->Y,
                                                rect->Width, rect->Height));
            }
        }

    private:
        /// <summary>画布分配记录。</summary>
        struct CanvasAssignment
        {
            /// <summary>子元素。</summary>
            const UiElement* Element;
            /// <summary>矩形。</summary>
            UiRect Rect;
        };

        /// <summary>查子元素的画布矩形。</summary>
        /// <param name="child">子元素。</param>
        /// <returns>矩形指针；未设置返回 nullptr。</returns>
        [[nodiscard]] const UiRect* FindRect(const UiElement* child) const
        {
            for (SizeType index = 0; index < rects.Count(); ++index)
            {
                if (rects[index].Element == child)
                {
                    return &rects[index].Rect;
                }
            }
            return nullptr;
        }

        /// <summary>保存 <c>rects</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<CanvasAssignment> rects;
    };

    // ========================================================================
    //  WrapPanel —— 换行堆叠
    // ========================================================================

    /// <summary>按可用宽度折行的面板（水平方向）。</summary>
    class WrapPanel final : public Panel
    {
    public:
        /// <summary>条目间距。</summary>
        Int32 Spacing = 4;
        /// <summary>固定单元格宽（0 = 用子元素自身宽度）。</summary>
        Int32 ItemWidth = 0;
        /// <summary>固定单元格高（0 = 用子元素自身高度）。</summary>
        Int32 ItemHeight = 0;

        /// <summary>测量：模拟折行得到总高。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 lineWidth = available.Width - Padding.Horizontal();
            Int32 cursorX = 0;
            Int32 rowHeight = 0;
            Int32 totalHeight = Padding.Vertical();
            Int32 maxRowWidth = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const UiSize cellAvailable(ItemWidth > 0 ? ItemWidth : available.Width,
                                           ItemHeight > 0 ? ItemHeight : available.Height);
                children[index]->Measure(cellAvailable);
                const UiSize raw = children[index]->GetDesiredSize();
                const UiSize desired(ItemWidth > 0 ? ItemWidth : raw.Width,
                                     ItemHeight > 0 ? ItemHeight : raw.Height);
                if (cursorX > 0 && cursorX + desired.Width > lineWidth && lineWidth > 0)
                {
                    totalHeight += rowHeight + Spacing;
                    if (cursorX - Spacing > maxRowWidth)
                    {
                        maxRowWidth = cursorX - Spacing;
                    }
                    cursorX = 0;
                    rowHeight = 0;
                }
                cursorX += desired.Width + (cursorX > 0 ? Spacing : 0);
                if (desired.Height > rowHeight)
                {
                    rowHeight = desired.Height;
                }
            }
            totalHeight += rowHeight;
            if (cursorX > maxRowWidth)
            {
                maxRowWidth = cursorX;
            }
            return UiSize(maxRowWidth + Padding.Horizontal(), totalHeight);
        }

        /// <summary>排列：按测量时的折行布局放置。</summary>
        /// <param name="finalRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            const Int32 lineWidth = finalRect.Width - Padding.Horizontal();
            Int32 cursorX = finalRect.X + Padding.Left;
            Int32 cursorY = finalRect.Y + Padding.Top;
            Int32 rowHeight = 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                const UiSize raw = children[index]->GetDesiredSize();
                const UiSize desired(ItemWidth > 0 ? ItemWidth : raw.Width,
                                     ItemHeight > 0 ? ItemHeight : raw.Height);
                if (cursorX > finalRect.X + Padding.Left &&
                    cursorX + desired.Width > finalRect.X + Padding.Left + lineWidth &&
                    lineWidth > 0)
                {
                    cursorX = finalRect.X + Padding.Left;
                    cursorY += rowHeight + Spacing;
                    rowHeight = 0;
                }
                children[index]->Arrange(UiRect(cursorX, cursorY, desired.Width, desired.Height));
                cursorX += desired.Width + Spacing;
                if (desired.Height > rowHeight)
                {
                    rowHeight = desired.Height;
                }
            }
        }
    };

    // ========================================================================
    //  DockPanel —— 停靠面板
    // ========================================================================

    /// <summary>停靠方向。</summary>
    enum class UiDock : UInt8
    {
        /// <summary>靠左。</summary>
        Left,
        /// <summary>靠上。</summary>
        Top,
        /// <summary>靠右。</summary>
        Right,
        /// <summary>靠下。</summary>
        Bottom
    };

    /// <summary>停靠面板（按子元素顺序占据边缘，最后的填充剩余）。</summary>
    class DockPanel final : public Panel
    {
    public:
        /// <summary>最后一个子元素是否填充剩余空间。</summary>
        bool LastChildFill = true;

        /// <summary>设置子元素停靠边。</summary>
        /// <param name="child">子元素。</param>
        /// <param name="dock">停靠方向。</param>
        void SetDock(const UiElement* child, UiDock dock)
        {
            for (SizeType index = 0; index < docks.Count(); ++index)
            {
                if (docks[index].Element == child)
                {
                    docks[index].Dock = dock;
                    return;
                }
            }
            docks.PushBack(DockAssignment(child, dock));
        }

        /// <summary>测量：求和停靠子元素在主轴上的需求。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = Padding.Horizontal();
            Int32 height = Padding.Vertical();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                children[index]->Measure(available);
                const UiSize& desired = children[index]->GetDesiredSize();
                const UiDock dock = DockOf(children[index].Get(), index);
                if (dock == UiDock::Left || dock == UiDock::Right)
                {
                    width += desired.Width;
                }
                else
                {
                    height += desired.Height;
                    if (desired.Width > width)
                    {
                        width = desired.Width;
                    }
                }
            }
            return UiSize(width, height);
        }

        /// <summary>排列：按停靠方向切分剩余矩形。</summary>
        /// <param name="finalRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            UiRect remaining = finalRect;
            const SizeType count = children.Count();
            for (SizeType index = 0; index < count; ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                const UiDock dock = DockOf(child, index);
                const bool isLast = (index == count - 1);
                const UiSize& desired = child->GetDesiredSize();
                if (isLast && LastChildFill)
                {
                    child->Arrange(remaining);
                    continue;
                }
                UiRect slot = remaining;
                if (dock == UiDock::Left)
                {
                    slot.Width = desired.Width;
                    remaining.X += desired.Width;
                    remaining.Width -= desired.Width;
                }
                else if (dock == UiDock::Right)
                {
                    slot.X = remaining.X + remaining.Width - desired.Width;
                    slot.Width = desired.Width;
                    remaining.Width -= desired.Width;
                }
                else if (dock == UiDock::Top)
                {
                    slot.Height = desired.Height;
                    remaining.Y += desired.Height;
                    remaining.Height -= desired.Height;
                }
                else
                {
                    slot.Y = remaining.Y + remaining.Height - desired.Height;
                    slot.Height = desired.Height;
                    remaining.Height -= desired.Height;
                }
                child->Arrange(slot);
            }
        }

    private:
        /// <summary>停靠分配记录。</summary>
        struct DockAssignment
        {
            /// <summary>子元素。</summary>
            const UiElement* Element;
            /// <summary>停靠方向。</summary>
            UiDock Dock;
        };

        /// <summary>查子元素停靠方向。</summary>
        /// <param name="child">子元素。</param>
        /// <param name="index">子元素下标（缺省 Dock）。</param>
        /// <returns>停靠方向。</returns>
        [[nodiscard]] UiDock DockOf(const UiElement* child, SizeType index) const
        {
            for (SizeType i = 0; i < docks.Count(); ++i)
            {
                if (docks[i].Element == child)
                {
                    return docks[i].Dock;
                }
            }
            return (index == children.Count() - 1) ? UiDock::Top : UiDock::Left;
        }

        /// <summary>保存 <c>docks</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<DockAssignment> docks;
    };

    // ========================================================================
    //  ListBox —— 文本条目列表
    // ========================================================================

    /// <summary>文本列表（选中项 + 选择事件）。</summary>
    class ListBox final : public UiElement
    {
    public:
        /// <summary>选择模式（对应 WPF SelectionMode 的简化）。</summary>
        enum class SelectionModeType : UInt8
        {
            /// <summary>单选。</summary>
            Single,
            /// <summary>点击切换多项，不做范围选择。</summary>
            Multiple,
            /// <summary>Shift 范围、Ctrl 切换的多选。</summary>
            Extended
        };

        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ListBox"; }
        /// <summary>条目文本列表。</summary>
        Collections::List<String> Items;
        /// <summary>当前活动（最后选中）下标（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>选择模式。</summary>
        SelectionModeType SelectionMode = SelectionModeType::Single;
        /// <summary>可见行数（决定期望高度）。</summary>
        Int32 VisibleRows = 5;
        /// <summary>垂直滚动偏移（像素）。</summary>
        Int32 ScrollOffsetY = 0;
        /// <summary>是否显示垂直滚动条。</summary>
        bool ShowScrollBar = true;
        /// <summary>滚动条宽度（像素）。</summary>
        Int32 ScrollBarWidth = 6;
        /// <summary>当前悬停行（-1 = 无）。</summary>
        Int32 HoverIndex = -1;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>禁用行文本色。</summary>
        Drawing::Color DisabledForeground = Drawing::Color::FromArgb(0xFFA0A0A0u);
        /// <summary>禁用行下标集合（不参与选择、键盘导航与范围选择）。</summary>
        Collections::List<Int32> DisabledIndices;
        /// <summary>选中高亮色。</summary>
        Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>悬停行底色。</summary>
        Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFFEDEDEDu);
        /// <summary>滚动条轨道色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0x33202020u);
        /// <summary>滚动条滑块色。</summary>
        Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF808080u);
        /// <summary>选中变化回调（参数 = 新的活动下标，-1 = 清空）。</summary>
        std::function<void(ListBox&, Int32)> SelectionChanged;

        /// <summary>可聚焦：参与 Tab 导航与键盘选择。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>选中项文本（活动项）；无选中返回空串。</summary>
        /// <returns>选中项文本。</returns>
        [[nodiscard]] String SelectedItem() const
        {
            return (SelectedIndex >= 0 && static_cast<SizeType>(SelectedIndex) < Items.Count())
                       ? Items[static_cast<SizeType>(SelectedIndex)]
                       : String();
        }

        /// <summary>指定行是否在选中集合内。</summary>
        /// <param name="index">行下标。</param>
        /// <returns>已选中返回 true。</returns>
        [[nodiscard]] bool IsSelected(Int32 index) const noexcept
        {
            const SizeType selectionCount = selection.Count();
            for (SizeType position = 0; position < selectionCount; ++position)
            {
                if (selection[position] == index) { return true; }
            }
            return false;
        }

        /// <summary>选中集合大小。</summary>
        [[nodiscard]] SizeType SelectedCount() const noexcept { return selection.Count(); }

        /// <summary>指定行是否可用（未列入禁用集合）。</summary>
        /// <param name="index">行下标。</param>
        /// <returns>可用返回 true。</returns>
        [[nodiscard]] bool IsItemEnabled(Int32 index) const noexcept
        {
            const SizeType DisabledIndicesCount = DisabledIndices.Count();
            for (SizeType position = 0; position < DisabledIndicesCount; ++position)
            {
                if (DisabledIndices[position] == index) { return false; }
            }
            return true;
        }

        /// <summary>启用/禁用一行；禁用时若该行已选中会先移出选中集合。</summary>
        /// <param name="index">行下标。</param>
        /// <param name="enabled">是否可用。</param>
        void SetItemEnabled(Int32 index, bool enabled)
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (index < 0 || index >= count) { return; }
            if (enabled)
            {
                for (SizeType position = 0; position < DisabledIndices.Count(); ++position)
                {
                    if (DisabledIndices[position] != index) { continue; }
                    DisabledIndices.RemoveAt(static_cast<Int32>(position));
                    break;
                }
                return;
            }
            if (!IsItemEnabled(index)) { return; }
            DisabledIndices.PushBack(index);
            for (SizeType position = 0; position < selection.Count(); ++position)
            {
                if (selection[position] != index) { continue; }
                selection.RemoveAt(static_cast<Int32>(position));
                if (SelectedIndex == index)
                {
                    SelectedIndex = selection.IsEmpty() ? -1 : selection[0];
                }
                NotifySelection();
                break;
            }
        }

        /// <summary>按位置取选中行下标（越界返回 -1）。</summary>
        /// <param name="position">集合位置。</param>
        /// <returns>行下标。</returns>
        [[nodiscard]] Int32 SelectedIndexAt(SizeType position) const noexcept
        {
            return position < selection.Count() ? selection[position] : -1;
        }

        /// <summary>清空选中集合并通知。</summary>
        void ClearSelection()
        {
            if (selection.Count() == 0 && SelectedIndex < 0) { return; }
            selection.Clear();
            SelectedIndex = -1;
            anchorIndex = -1;
            NotifySelection();
        }

        /// <summary>只选中一行（清空其它）；相同状态不重复通知。</summary>
        /// <param name="index">行下标；越界等价于清空。</param>
        void SelectOnly(Int32 index)
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (index < 0 || index >= count)
            {
                ClearSelection();
                return;
            }
            if (!IsItemEnabled(index)) { return; }
            anchorIndex = index;
            if (selection.Count() == 1 && selection[0] == index && SelectedIndex == index)
            {
                return;
            }
            selection.Clear();
            selection.PushBack(index);
            SelectedIndex = index;
            NotifySelection();
        }

        /// <summary>切换一行的选中状态（Multiple/Extended 用）。</summary>
        /// <param name="index">行下标。</param>
        void Toggle(Int32 index)
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (index < 0 || index >= count) { return; }
            if (!IsItemEnabled(index)) { return; }
            for (SizeType position = 0; position < selection.Count(); ++position)
            {
                if (selection[position] != index) { continue; }
                selection.RemoveAt(static_cast<Int32>(position));
                if (SelectedIndex == index)
                {
                    SelectedIndex = selection.Count() > 0 ? selection.Back() : -1;
                }
                anchorIndex = index;
                NotifySelection();
                return;
            }
            selection.PushBack(index);
            SelectedIndex = index;
            anchorIndex = index;
            NotifySelection();
        }

        /// <summary>选中 [from, to] 范围（Extended 的 Shift 选择）。</summary>
        /// <param name="from">锚点行。</param>
        /// <param name="to">活动行（SelectedIndex 落在这一端）。</param>
        void SelectRange(Int32 from, Int32 to)
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count == 0) { return; }
            if (from < 0) { from = 0; }
            if (from >= count) { from = count - 1; }
            if (to < 0) { to = 0; }
            if (to >= count) { to = count - 1; }
            if (!IsItemEnabled(to)) { return; }
            const Int32 start = from < to ? from : to;
            const Int32 end = from < to ? to : from;
            selection.Clear();
            for (Int32 index = start; index <= end; ++index)
            {
                if (IsItemEnabled(index)) { selection.PushBack(index); }
            }
            SelectedIndex = to;
            if (anchorIndex < 0) { anchorIndex = from; }
            NotifySelection();
        }

        /// <summary>全选（Extended 的 Ctrl+A）。</summary>
        void SelectAll()
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count == 0) { return; }
            selection.Clear();
            for (Int32 index = 0; index < count; ++index)
            {
                if (IsItemEnabled(index)) { selection.PushBack(index); }
            }
            SelectedIndex = selection.IsEmpty() ? -1 : selection[selection.Count() - 1];
            anchorIndex = selection.IsEmpty() ? -1 : selection[0];
            NotifySelection();
        }

        /// <summary>测量：可见行数 × 行高。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            Int32 maxWidth = 0;
            for (SizeType index = 0; index < Items.Count(); ++index)
            {
                const Int32 width = GuiFontMetrics::MeasureWidth(Items[index].View(), 1);
                if (width > maxWidth)
                {
                    maxWidth = width;
                }
            }
            const Int32 rows = (VisibleRows < 1) ? 1 : VisibleRows;
            return UiSize(maxWidth + Padding.Horizontal() + 8,
                          rows * GuiFont::LineHeight + Padding.Vertical());
        }

        /// <summary>最大垂直滚动偏移。</summary>
        [[nodiscard]] Int32 MaxOffsetY() const noexcept
        {
            const Int32 content = static_cast<Int32>(Items.Count()) * GuiFont::LineHeight +
                                  Padding.Vertical();
            return content > finalRect.Height ? content - finalRect.Height : 0;
        }

        /// <summary>是否有可见滚动条。</summary>
        [[nodiscard]] bool HasScrollBar() const noexcept
        {
            return ShowScrollBar && MaxOffsetY() > 0 && finalRect.Width > 0;
        }

        /// <summary>滚动到指定偏移（自动钳制）。</summary>
        /// <param name="offset">目标像素偏移。</param>
        void ScrollTo(Int32 offset) noexcept
        {
            const Int32 maximum = MaxOffsetY();
            ScrollOffsetY = offset < 0 ? 0 : (offset > maximum ? maximum : offset);
        }

        /// <summary>按行滚动（负数向上）。</summary>
        /// <param name="rows">行数。</param>
        void ScrollBy(Int32 rows) { ScrollTo(ScrollOffsetY + rows * GuiFont::LineHeight); }

        /// <summary>让指定行进入可视区。</summary>
        /// <param name="index">行下标。</param>
        void EnsureVisible(Int32 index)
        {
            if (index < 0) { return; }
            const Int32 viewport = finalRect.Height - Padding.Vertical();
            if (viewport <= 0) { return; }
            const Int32 top = index * GuiFont::LineHeight;
            if (top < ScrollOffsetY)
            {
                ScrollTo(top);
            }
            else if (top + GuiFont::LineHeight > ScrollOffsetY + viewport)
            {
                ScrollTo(top + GuiFont::LineHeight - viewport);
            }
        }

        /// <summary>滚动条滑块矩形（表面坐标）；无滚动条时为空矩形。</summary>
        [[nodiscard]] UiRect GetThumbRect() const noexcept
        {
            if (!HasScrollBar()) { return UiRect(); }
            const Int32 barWidth = ScrollBarWidth < finalRect.Width ? ScrollBarWidth
                                                                   : finalRect.Width;
            if (barWidth <= 2) { return UiRect(); }
            Int32 thumbHeight = finalRect.Height * finalRect.Height /
                                (MaxOffsetY() + finalRect.Height);
            if (thumbHeight < 18) { thumbHeight = 18; }
            if (thumbHeight > finalRect.Height) { thumbHeight = finalRect.Height; }
            const Int32 travel = finalRect.Height - thumbHeight;
            const Int32 maximum = MaxOffsetY();
            const Int32 thumbY = finalRect.Y + (maximum > 0 ? travel * ScrollOffsetY / maximum : 0);
            return UiRect(finalRect.X + finalRect.Width - barWidth + 1, thumbY,
                          barWidth - 2, thumbHeight);
        }

        /// <summary>鼠标按下：按模式选择/切换/范围选择行。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            const Int32 row = RowAt(args.Position.Y);
            if (row >= 0 && static_cast<SizeType>(row) < Items.Count())
            {
                if (!IsItemEnabled(row)) { return true; }
                const bool shift = HasModifier(args.Modifiers, GuiModifierKeys::Shift);
                const bool control = HasModifier(args.Modifiers, GuiModifierKeys::Control);
                if (SelectionMode == SelectionModeType::Single)
                {
                    SelectOnly(row);
                }
                else if (SelectionMode == SelectionModeType::Multiple)
                {
                    Toggle(row);
                }
                else if (shift)
                {
                    SelectRange(anchorIndex >= 0 ? anchorIndex : row, row);
                }
                else if (control)
                {
                    Toggle(row);
                }
                else
                {
                    SelectOnly(row);
                }
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>鼠标移动：更新悬停行。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseMove(args);
            HoverIndex = finalRect.Contains(args.Position) ? RowAt(args.Position.Y) : -1;
            return handled || HoverIndex >= 0;
        }

        /// <summary>滚轮：每次 3 行。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>有滚动空间返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (MaxOffsetY() <= 0) { return false; }
            ScrollBy(args.Delta > 0 ? -3 : 3);
            return true;
        }

        /// <summary>键盘：上下/翻页/Home/End 移动，Shift 范围，Ctrl+A 全选，空格切换。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count == 0) { return UiElement::OnKeyPressed(args); }
            const bool shift = HasModifier(args.Modifiers, GuiModifierKeys::Shift);
            const bool control = HasModifier(args.Modifiers, GuiModifierKeys::Control);
            if (control && (args.Character == 'a' || args.Character == 'A'))
            {
                SelectAll();
                return true;
            }
            Int32 next = SelectedIndex;
            if (args.Key == UiKey::Down)
            {
                next = SelectedIndex < 0 ? 0 : SelectedIndex + 1;
            }
            else if (args.Key == UiKey::Up)
            {
                next = SelectedIndex < 0 ? 0 : SelectedIndex - 1;
            }
            else if (args.Key == UiKey::PageDown)
            {
                next = (SelectedIndex < 0 ? 0 : SelectedIndex) + VisibleRows;
            }
            else if (args.Key == UiKey::PageUp)
            {
                next = (SelectedIndex < 0 ? 0 : SelectedIndex) - VisibleRows;
            }
            else if (args.Key == UiKey::Home)
            {
                next = 0;
            }
            else if (args.Key == UiKey::End)
            {
                next = count - 1;
            }
            else if (args.Key == UiKey::Space)
            {
                if (SelectionMode == SelectionModeType::Multiple ||
                    SelectionMode == SelectionModeType::Extended)
                {
                    Toggle(SelectedIndex < 0 ? 0 : SelectedIndex);
                }
                else
                {
                    SelectOnly(SelectedIndex < 0 ? 0 : SelectedIndex);
                }
                return true;
            }
            else if (args.Key == UiKey::Escape && SelectionMode != SelectionModeType::Single)
            {
                ClearSelection();
                return true;
            }
            else
            {
                return UiElement::OnKeyPressed(args);
            }
            if (next < 0) { next = 0; }
            if (next >= count) { next = count - 1; }
            // 跳过禁用行：沿移动方向继续探测，到边界仍无可用行则不改变选中
            if (!IsItemEnabled(next))
            {
                // 方向：Up/PageUp 与 End 向后探测，其余向前
                const bool forward = args.Key != UiKey::Up && args.Key != UiKey::PageUp &&
                                     args.Key != UiKey::End;
                Int32 probe = next;
                while (probe >= 0 && probe < count && !IsItemEnabled(probe))
                {
                    probe += forward ? 1 : -1;
                }
                if (probe < 0 || probe >= count)
                {
                    return true;
                }
                next = probe;
            }
            if (shift && SelectionMode == SelectionModeType::Extended)
            {
                const Int32 base = anchorIndex >= 0 ? anchorIndex
                                                   : (SelectedIndex >= 0 ? SelectedIndex : next);
                SelectRange(base, next);
            }
            else
            {
                SelectOnly(next);
            }
            EnsureVisible(next);
            return true;
        }

        /// <summary>渲染：行文本 + 悬停/选中高亮 + 滚动条。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 lineHeight = GuiFont::LineHeight;
            const Int32 viewportTop = finalRect.Y + Padding.Top;
            const Int32 viewportHeight = finalRect.Height - Padding.Vertical();
            if (viewportHeight > 0)
            {
                context.PushClip(UiRect(finalRect.X + Padding.Left, viewportTop,
                                        finalRect.Width - Padding.Horizontal(),
                                        viewportHeight));
                for (SizeType index = 0; index < Items.Count(); ++index)
                {
                    const Int32 rowTop = viewportTop +
                                         static_cast<Int32>(index) * lineHeight - ScrollOffsetY;
                    if (rowTop + lineHeight <= viewportTop) { continue; }
                    if (rowTop >= viewportTop + viewportHeight) { break; }
                    const Int32 rowIndex = static_cast<Int32>(index);
                    if (!IsSelected(rowIndex) && rowIndex == HoverIndex)
                    {
                        context.FillRectangle(
                            UiRect(finalRect.X + Padding.Left, rowTop,
                                   finalRect.Width - Padding.Horizontal(), lineHeight),
                            HoverColor);
                    }
                    if (IsSelected(rowIndex))
                    {
                        context.FillRectangle(
                            UiRect(finalRect.X + Padding.Left, rowTop,
                                   finalRect.Width - Padding.Horizontal(), lineHeight),
                            SelectionColor);
                    }
                    context.DrawText(Items[index].View(), finalRect.X + Padding.Left + 4, rowTop,
                                     IsItemEnabled(rowIndex) ? Foreground : DisabledForeground);
                }
                context.PopClip();
            }
            if (HasScrollBar())
            {
                const Int32 barWidth = ScrollBarWidth < finalRect.Width ? ScrollBarWidth
                                                                       : finalRect.Width;
                context.FillRectangle(
                    UiRect(finalRect.X + finalRect.Width - barWidth, finalRect.Y,
                           barWidth, finalRect.Height),
                    TrackColor);
                const UiRect thumb = GetThumbRect();
                if (thumb.Width > 0 && thumb.Height > 0)
                {
                    context.FillRoundedRectangle(thumb, ThumbColor, 2);
                }
            }
        }

    private:
        /// <summary>按表面 Y 坐标求行号（含滚动偏移）；越界返回 -1。</summary>
        [[nodiscard]] Int32 RowAt(Int32 surfaceY) const noexcept
        {
            const Int32 local = surfaceY - finalRect.Y - Padding.Top + ScrollOffsetY;
            if (local < 0) { return -1; }
            return local / GuiFont::LineHeight;
        }

        /// <summary>触发选中变化通知。</summary>
        void NotifySelection()
        {
            if (SelectionChanged != nullptr)
            {
                SelectionChanged(*this, SelectedIndex);
            }
        }

        /// <summary>选中集合（保持插入顺序）。</summary>
        Collections::List<Int32> selection;
        /// <summary>Shift 范围选择的锚点行。</summary>
        Int32 anchorIndex = -1;
    };

    // ========================================================================
    //  ComboBox —— 下拉选择
    // ========================================================================

    /// <summary>下拉选择框（展开时叠加列表；渲染需在兄弟元素之后——
    /// 这里靠"展开时最后添加/置顶"由上层保证，或简单覆盖）。</summary>
    class ComboBox final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ComboBox"; }
        /// <summary>条目文本列表。</summary>
        Collections::List<String> Items;
        /// <summary>当前选中下标（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>下拉列表是否展开。</summary>
        bool IsDropDownOpen = false;
        /// <summary>是否允许直接输入文本（可编辑下拉框）。</summary>
        bool IsEditable = false;
        /// <summary>编辑态文本；非编辑态不参与渲染。</summary>
        String EditText;
        /// <summary>编辑态是否只读（仍可移动光标与选择）。</summary>
        bool IsReadOnly = false;
        /// <summary>当前是否持有键盘焦点。</summary>
        bool HasFocus = false;
        /// <summary>非编辑态 type-ahead 累积的前缀。</summary>
        String TypeAheadBuffer;
        /// <summary>下拉列表高度（像素）。</summary>
        Int32 DropDownHeight = 70;
        /// <summary>下拉列表最大高度（0 = 不限制）。</summary>
        Int32 MaxDropDownHeight = 0;
        /// <summary>下拉列表宽度（0 = 与控件同宽）。</summary>
        Int32 DropDownWidth = 0;
        /// <summary>下拉列表滚动偏移（像素）。</summary>
        Int32 DropDownScrollOffsetY = 0;
        /// <summary>下拉项悬停下标（-1 = 无）。</summary>
        Int32 HoverIndex = -1;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>下拉背景色。</summary>
        Drawing::Color DropDownBackground = Drawing::Color::White;
        /// <summary>下拉项悬停底色。</summary>
        Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFFEDEDEDu);
        /// <summary>下拉项选中底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>选中变化回调。</summary>
        std::function<void(ComboBox&, Int32)> SelectionChanged;
        /// <summary>编辑文本提交回调（Enter 或失焦提交时触发）。</summary>
        std::function<void(ComboBox&, const String&)> TextSubmitted;

        /// <summary>构造：下拉层可溢出控件矩形，避免被自身裁剪。</summary>
        ComboBox()
        {
            ClipToBounds = false;
        }

        /// <summary>选中项文本；无选中返回空串。</summary>
        /// <returns>选中项文本。</returns>
        [[nodiscard]] String SelectedItem() const
        {
            return (SelectedIndex >= 0 && static_cast<SizeType>(SelectedIndex) < Items.Count())
                       ? Items[static_cast<SizeType>(SelectedIndex)]
                       : String();
        }

        /// <summary>可聚焦：参与 Tab 导航。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>设置选中下标（钳制到 [-1, Count-1]）并按需通知。</summary>
        /// <param name="index">新下标。</param>
        /// <param name="notify">是否触发 SelectionChanged。</param>
        void SetSelectedIndex(Int32 index, bool notify = true)
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (index < -1) { index = -1; }
            if (index >= count) { index = count - 1; }
            if (SelectedIndex == index) { return; }
            SelectedIndex = index;
            if (IsEditable)
            {
                EditText = SelectedItem();
                editCaret = EditText.Length();
            }
            if (IsDropDownOpen)
            {
                EnsureDropDownVisible(index);
            }
            if (notify && SelectionChanged != nullptr)
            {
                SelectionChanged(*this, SelectedIndex);
            }
        }

        /// <summary>进入编辑态并把当前选中项装入编辑文本。</summary>
        void BeginEdit()
        {
            IsEditable = true;
            EditText = SelectedItem();
            editCaret = EditText.Length();
            InvalidateMeasure();
        }

        /// <summary>编辑光标位置。</summary>
        /// <returns>0..EditText.Length()。</returns>
        [[nodiscard]] SizeType CaretIndex() const noexcept { return editCaret; }

        /// <summary>设置编辑光标（越界钳制）。</summary>
        /// <param name="index">新位置。</param>
        void SetCaretIndex(SizeType index) noexcept
        {
            editCaret = index > EditText.Length() ? EditText.Length() : index;
        }

        /// <summary>直接设置编辑文本（不触发提交回调）。</summary>
        /// <param name="text">新文本。</param>
        void SetEditText(const String& text)
        {
            EditText = text;
            editCaret = EditText.Length();
            InvalidateMeasure();
        }

        /// <summary>提交编辑文本：精确匹配条目则选中，否则清空选中并通知。</summary>
        void CommitEditText()
        {
            const String entered = EditText;
            Int32 match = -1;
            for (SizeType i = 0; i < Items.Count(); ++i)
            {
                if (Items[i] == entered)
                {
                    match = static_cast<Int32>(i);
                    break;
                }
            }
            SetSelectedIndex(match);
            EditText = (match >= 0) ? Items[static_cast<SizeType>(match)] : entered;
            editCaret = EditText.Length();
            IsDropDownOpen = false;
            if (TextSubmitted != nullptr) { TextSubmitted(*this, EditText); }
        }

        /// <summary>焦点变化：同步 <c>HasFocus</c>。</summary>
        /// <param name="focused">是否聚焦。</param>
        void OnFocusChanged(bool focused) override { HasFocus = focused; }

        /// <summary>从当前选中项之后（循环）查找以 prefix 开头的条目并选中。</summary>
        /// <param name="prefix">前缀（ASCII 大小写不敏感）。</param>
        /// <returns>找到返回 true。</returns>
        bool SelectByPrefix(const String& prefix)
        {
            if (prefix.IsEmpty() || Items.Count() == 0) { return false; }
            const Int32 count = static_cast<Int32>(Items.Count());
            for (Int32 offset = 1; offset <= count; ++offset)
            {
                Int32 index = SelectedIndex + offset;
                index %= count;
                if (index < 0) { index += count; }
                if (StartsWithIgnoreCase(Items[static_cast<SizeType>(index)], prefix))
                {
                    SetSelectedIndex(index);
                    return true;
                }
            }
            // 当前项自身也匹配时保持不动
            if (SelectedIndex >= 0 &&
                StartsWithIgnoreCase(Items[static_cast<SizeType>(SelectedIndex)],
                                     prefix))
            {
                return true;
            }
            return false;
        }

        /// <summary>下拉列表矩形（表面坐标）。</summary>
        /// <returns>展开后的浮层矩形。</returns>
        [[nodiscard]] UiRect GetDropDownRect() const noexcept
        {
            Int32 height = DropDownHeight > 0 ? DropDownHeight : GuiFont::LineHeight;
            if (MaxDropDownHeight > 0 && height > MaxDropDownHeight)
            {
                height = MaxDropDownHeight;
            }
            const Int32 width = DropDownWidth > 0 ? DropDownWidth : finalRect.Width;
            return UiRect(finalRect.X, finalRect.Y + finalRect.Height, width, height);
        }

        /// <summary>下拉列表最大滚动偏移。</summary>
        /// <returns>内容高于浮层时的像素差。</returns>
        [[nodiscard]] Int32 MaxDropDownScroll() const noexcept
        {
            const Int32 content = static_cast<Int32>(Items.Count()) * GuiFont::LineHeight;
            const Int32 height = GetDropDownRect().Height;
            return content > height ? content - height : 0;
        }

        /// <summary>命中测试：展开时浮层区域归本控件。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>目标元素。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (IsDropDownOpen && GetDropDownRect().Contains(point))
            {
                return this;
            }
            return UiElement::HitTest(point);
        }

        /// <summary>鼠标移动：展开时更新悬停下标。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseMove(args);
            if (!IsDropDownOpen)
            {
                HoverIndex = -1;
                return handled;
            }
            const UiRect drop = GetDropDownRect();
            HoverIndex = drop.Contains(args.Position) ? RowAt(args.Position) : -1;
            return handled || HoverIndex >= 0;
        }

        /// <summary>滚轮：展开时按 3 行滚动下拉列表；收起时不消费。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>滚动了列表返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsDropDownOpen) { return false; }
            const Int32 maximum = MaxDropDownScroll();
            if (maximum <= 0) { return false; }
            DropDownScrollOffsetY += (args.Delta > 0 ? -3 : 3) * GuiFont::LineHeight;
            if (DropDownScrollOffsetY < 0) { DropDownScrollOffsetY = 0; }
            if (DropDownScrollOffsetY > maximum) { DropDownScrollOffsetY = maximum; }
            return true;
        }

        /// <summary>键盘：编辑态输入文本，非编辑态上下选择；回车/空格展开收起。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (IsEditable)
            {
                if (args.Key == UiKey::Left)
                {
                    if (editCaret > 0) { --editCaret; }
                    return true;
                }
                if (args.Key == UiKey::Right)
                {
                    if (editCaret < EditText.Length()) { ++editCaret; }
                    return true;
                }
                if (args.Key == UiKey::Home) { editCaret = 0; return true; }
                if (args.Key == UiKey::End)
                {
                    editCaret = EditText.Length();
                    return true;
                }
                if (!IsReadOnly && args.Key == UiKey::Backspace)
                {
                    if (editCaret > 0)
                    {
                        String next;
                        next.Append(EditText.View().SubView(0, editCaret - 1));
                        next.Append(EditText.View().SubView(editCaret,
                                                            EditText.Length() - editCaret));
                        EditText = std::move(next);
                        --editCaret;
                        InvalidateMeasure();
                    }
                    return true;
                }
                if (!IsReadOnly && args.Key == UiKey::Delete)
                {
                    if (editCaret < EditText.Length())
                    {
                        String next;
                        next.Append(EditText.View().SubView(0, editCaret));
                        next.Append(EditText.View().SubView(
                            editCaret + 1, EditText.Length() - editCaret - 1));
                        EditText = std::move(next);
                        InvalidateMeasure();
                    }
                    return true;
                }
                if (!IsReadOnly && args.Character >= 0x20 && args.Character <= 0x7E)
                {
                    String next;
                    next.Append(EditText.View().SubView(0, editCaret));
                    next.Append(args.Character);
                    next.Append(EditText.View().SubView(editCaret,
                                                        EditText.Length() - editCaret));
                    EditText = std::move(next);
                    ++editCaret;
                    InvalidateMeasure();
                    return true;
                }
                if (args.Key == UiKey::Enter)
                {
                    if (IsDropDownOpen && HoverIndex >= 0 &&
                        static_cast<SizeType>(HoverIndex) < Items.Count())
                    {
                        SetSelectedIndex(HoverIndex);
                        IsDropDownOpen = false;
                        HoverIndex = -1;
                        return true;
                    }
                    CommitEditText();
                    return true;
                }
                if (args.Key == UiKey::Escape)
                {
                    if (IsDropDownOpen)
                    {
                        IsDropDownOpen = false;
                        return true;
                    }
                    return false;
                }
                if (args.Key == UiKey::Down)
                {
                    IsDropDownOpen = true;
                    if (Items.Count() > 0)
                    {
                        SetSelectedIndex(SelectedIndex < 0 ? 0 : SelectedIndex + 1);
                    }
                    return true;
                }
                if (args.Key == UiKey::Up)
                {
                    IsDropDownOpen = true;
                    if (Items.Count() > 0)
                    {
                        SetSelectedIndex(SelectedIndex <= 0 ? 0 : SelectedIndex - 1);
                    }
                    return true;
                }
                return UiElement::OnKeyPressed(args);
            }
            if (Items.Count() == 0) { return UiElement::OnKeyPressed(args); }
            if (args.Key == UiKey::None && args.Character >= 0x20 &&
                args.Character <= 0x7E)
            {
                String candidate = TypeAheadBuffer;
                candidate.Append(args.Character);
                if (!SelectByPrefix(candidate))
                {
                    candidate = String();
                    candidate.Append(args.Character);
                    if (!SelectByPrefix(candidate)) { candidate = String(); }
                }
                TypeAheadBuffer = candidate;
                return true;
            }
            if (args.Key == UiKey::Backspace && !TypeAheadBuffer.IsEmpty())
            {
                String trimmed;
                trimmed.Append(TypeAheadBuffer.View().SubView(
                    0, TypeAheadBuffer.Length() - 1));
                TypeAheadBuffer = trimmed;
                if (!TypeAheadBuffer.IsEmpty()) { (void)SelectByPrefix(TypeAheadBuffer); }
                return true;
            }
            if (args.Key != UiKey::None) { TypeAheadBuffer.Clear(); }
            if (args.Key == UiKey::Down)
            {
                SetSelectedIndex(SelectedIndex < 0 ? 0 : SelectedIndex + 1);
                return true;
            }
            if (args.Key == UiKey::Up)
            {
                SetSelectedIndex(SelectedIndex <= 0 ? 0 : SelectedIndex - 1);
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                SetSelectedIndex(0);
                return true;
            }
            if (args.Key == UiKey::End)
            {
                SetSelectedIndex(static_cast<Int32>(Items.Count()) - 1);
                return true;
            }
            if (args.Key == UiKey::Enter || args.Key == UiKey::Space)
            {
                IsDropDownOpen = !IsDropDownOpen;
                return true;
            }
            if (args.Key == UiKey::Escape && IsDropDownOpen)
            {
                IsDropDownOpen = false;
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>测量：收起态为单行 + 下拉箭头。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const StringView sample = IsEditable ? EditText.View() : SelectedItem().View();
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(sample, 1);
            return UiSize((textWidth > 50 ? textWidth : 50) + 14 + Padding.Horizontal(),
                          GuiFont::LineHeight + Padding.Vertical());
        }

        /// <summary>点击：展开/收起，展开时点条目选择。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (IsEditable && !IsDropDownOpen && finalRect.Contains(args.Position) &&
                args.Position.X < finalRect.X + finalRect.Width - 14)
            {
                editCaret = IndexFromX(args.Position.X);
                return true;
            }
            if (!IsDropDownOpen)
            {
                if (!finalRect.Contains(args.Position))
                {
                    return UiElement::OnMousePressed(args);
                }
                IsDropDownOpen = true;
                DropDownScrollOffsetY = 0;
                HoverIndex = -1;
                return true;
            }
            const Int32 row = RowAt(args.Position);
            IsDropDownOpen = false;
            HoverIndex = -1;
            if (row >= 0 && static_cast<SizeType>(row) < Items.Count())
            {
                SetSelectedIndex(row);
            }
            return true;
        }

        /// <summary>渲染：收起态文本 + 箭头；展开态叠加可滚动列表。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textX = finalRect.X + Padding.Left;
            const Int32 textY = finalRect.Y + Padding.Top;
            const Int32 textAreaWidth = finalRect.Width - Padding.Horizontal() - 14;
            if (textAreaWidth > 0)
            {
                context.PushClip(UiRect(textX, finalRect.Y, textAreaWidth,
                                        finalRect.Height));
                context.DrawText(IsEditable ? EditText.View() : SelectedItem().View(),
                                 textX, textY, Foreground);
                if (IsEditable && HasFocus)
                {
                    const Int32 caretX = textX + GuiFontMetrics::MeasureWidth(
                                                      EditText.View().SubView(0, editCaret), 1);
                    context.FillRectangle(
                        UiRect(caretX, textY, 1, GuiFontMetrics::GlyphHeight()),
                        Foreground);
                }
                context.PopClip();
            }
            // 箭头 ▼（简化为小三角两笔）
            const Int32 arrowX = finalRect.X + finalRect.Width - 10;
            const Int32 arrowY = finalRect.Y + finalRect.Height / 2 - 1;
            context.FillRectangle(UiRect(arrowX, arrowY, 6, 1), Foreground);
            context.FillRectangle(UiRect(arrowX + 1, arrowY + 1, 4, 1), Foreground);
            context.FillRectangle(UiRect(arrowX + 2, arrowY + 2, 2, 1), Foreground);
            if (!IsDropDownOpen) { return; }

            const UiRect drop = GetDropDownRect();
            context.FillRectangle(drop, DropDownBackground);
            context.DrawRectangleOutline(drop, Drawing::Color::Black);
            context.PushClip(drop);
            const Int32 lineHeight = GuiFont::LineHeight;
            for (SizeType index = 0; index < Items.Count(); ++index)
            {
                const Int32 rowY = drop.Y + static_cast<Int32>(index) * lineHeight -
                                   DropDownScrollOffsetY;
                if (rowY + lineHeight <= drop.Y) { continue; }
                if (rowY >= drop.Y + drop.Height) { break; }
                const Int32 rowIndex = static_cast<Int32>(index);
                if (rowIndex == SelectedIndex)
                {
                    context.FillRectangle(UiRect(drop.X, rowY, drop.Width, lineHeight),
                                          SelectedBackground);
                }
                else if (rowIndex == HoverIndex)
                {
                    context.FillRectangle(UiRect(drop.X, rowY, drop.Width, lineHeight),
                                          HoverColor);
                }
                context.DrawText(Items[index].View(), drop.X + 4, rowY, Foreground);
            }
            context.PopClip();

            const Int32 maximum = MaxDropDownScroll();
            if (maximum > 0 && drop.Width > 8)
            {
                const Int32 barWidth = 6;
                const Int32 trackX = drop.X + drop.Width - barWidth;
                context.FillRectangle(UiRect(trackX, drop.Y, barWidth, drop.Height),
                                      Drawing::Color::FromArgb(0x33202020u));
                Int32 thumbHeight = drop.Height * drop.Height /
                                    (static_cast<Int32>(Items.Count()) * lineHeight);
                if (thumbHeight < 16) { thumbHeight = 16; }
                if (thumbHeight > drop.Height) { thumbHeight = drop.Height; }
                const Int32 travel = drop.Height - thumbHeight;
                const Int32 thumbY = drop.Y + travel * DropDownScrollOffsetY / maximum;
                context.FillRoundedRectangle(
                    UiRect(trackX + 1, thumbY, barWidth - 2, thumbHeight),
                    Drawing::Color::FromArgb(0xFF808080u), 2);
            }
        }

    private:
        /// <summary>编辑光标位置。</summary>
        SizeType editCaret = 0;

        /// <summary>ASCII 大小写不敏感前缀比较。</summary>
        /// <param name="text">条目文本。</param>
        /// <param name="prefix">输入前缀。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool StartsWithIgnoreCase(const String& text,
                                                       const String& prefix) noexcept
        {
            if (prefix.Length() > text.Length()) { return false; }
            const SizeType prefixLength = prefix.Length();
            for (SizeType index = 0; index < prefixLength; ++index)
            {
                char left = text[index];
                char right = prefix[index];
                if (left >= 'A' && left <= 'Z') { left = static_cast<char>(left + 32); }
                if (right >= 'A' && right <= 'Z') { right = static_cast<char>(right + 32); }
                if (left != right) { return false; }
            }
            return true;
        }

        /// <summary>把表面 X 坐标映射到编辑文本的字符边界。</summary>
        /// <param name="x">表面 X。</param>
        /// <returns>插入点下标。</returns>
        [[nodiscard]] SizeType IndexFromX(Int32 x) const
        {
            const Int32 textX = finalRect.X + Padding.Left;
            if (x <= textX) { return 0; }
            SizeType best = 0;
            Int32 bestDistance = x - textX;
            for (SizeType index = 1; index <= EditText.Length(); ++index)
            {
                const Int32 boundary = textX + GuiFontMetrics::MeasureWidth(
                                                    EditText.View().SubView(0, index), 1);
                const Int32 distance = boundary > x ? boundary - x : x - boundary;
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = index;
                }
            }
            return best;
        }

        /// <summary>把表面 Y 坐标映射到下拉行号（含滚动偏移）；越界返回 -1。</summary>
        [[nodiscard]] Int32 RowAt(const UiPoint& position) const noexcept
        {
            const UiRect drop = GetDropDownRect();
            const Int32 local = position.Y - drop.Y + DropDownScrollOffsetY;
            if (local < 0 || position.X < drop.X || position.X >= drop.X + drop.Width)
            {
                return -1;
            }
            const Int32 row = local / GuiFont::LineHeight;
            return (row >= 0 && static_cast<SizeType>(row) < Items.Count()) ? row : -1;
        }

        /// <summary>让指定行进入下拉可视区。</summary>
        /// <param name="index">行下标。</param>
        void EnsureDropDownVisible(Int32 index)
        {
            if (index < 0) { return; }
            const Int32 height = GetDropDownRect().Height;
            if (height <= 0) { return; }
            const Int32 top = index * GuiFont::LineHeight;
            if (top < DropDownScrollOffsetY)
            {
                DropDownScrollOffsetY = top;
            }
            else if (top + GuiFont::LineHeight > DropDownScrollOffsetY + height)
            {
                DropDownScrollOffsetY = top + GuiFont::LineHeight - height;
            }
            const Int32 maximum = MaxDropDownScroll();
            if (DropDownScrollOffsetY < 0) { DropDownScrollOffsetY = 0; }
            if (DropDownScrollOffsetY > maximum) { DropDownScrollOffsetY = maximum; }
        }
    };

    // ========================================================================
    //  Slider —— 滑杆
    // ========================================================================

    /// <summary>水平滑杆。</summary>
    class Slider final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Slider"; }

        /// <summary>最小值。</summary>
        double Minimum = 0.0;
        /// <summary>最大值。</summary>
        double Maximum = 100.0;
        /// <summary>当前值。</summary>
        double Value = 0.0;
        /// <summary>方向键步长。</summary>
        double SmallChange = 1.0;
        /// <summary>PageUp/PageDown 步长。</summary>
        double LargeChange = 10.0;
        /// <summary>方向（水平 / 垂直）。</summary>
        enum class OrientationType : UInt8
        {
            /// <summary>水平：左小右大。</summary>
            Horizontal,
            /// <summary>垂直：下小上大。</summary>
            Vertical
        };
        /// <summary>滑块方向。</summary>
        OrientationType Orientation = OrientationType::Horizontal;
        /// <summary>是否显示刻度。</summary>
        bool ShowTicks = false;
        /// <summary>刻度间隔（≤0 时不绘制刻度，也不吸附）。</summary>
        double TickFrequency = 10.0;
        /// <summary>是否把值吸附到最近的刻度。</summary>
        bool IsSnapToTickEnabled = false;
        /// <summary>刻度线长度（像素）。</summary>
        Int32 TickLength = 4;
        /// <summary>刻度线颜色。</summary>
        Drawing::Color TickColor = Drawing::Color::FromArgb(0xFF606060u);
        /// <summary>轨道颜色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF909090u);
        /// <summary>滑块颜色。</summary>
        Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF0078D7u);
        /// <summary>值变化回调。</summary>
        std::function<void(Slider&, double)> ValueChanged;

        /// <summary>提供 <c>Slider</c> 相关的功能；具体语义见实现。</summary>
        Slider()
        {
            DesiredHeight = 24;
        }

        /// <summary>测量：固定高、填充宽。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return Orientation == OrientationType::Vertical ? UiSize(24, 80)
                                                            : UiSize(80, 24);
        }

        /// <summary>可聚焦：参与 Tab 导航。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>设置当前值（钳制到 [Minimum, Maximum]）并在变化时通知。</summary>
        /// <param name="value">新值。</param>
        void SetValue(double value)
        {
            double clamped = value < Minimum ? Minimum : (value > Maximum ? Maximum : value);
            if (IsSnapToTickEnabled)
            {
                clamped = SnapToTick(clamped);
            }
            if (clamped == Value) { return; }
            Value = clamped;
            if (ValueChanged != nullptr)
            {
                ValueChanged(*this, Value);
            }
        }

        /// <summary>键盘：方向键小步、PageUp/PageDown 大步、Home/End 到端点。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Left:
                case UiKey::Down:
                    SetValue(Value - SmallChange);
                    return true;
                case UiKey::Right:
                case UiKey::Up:
                    SetValue(Value + SmallChange);
                    return true;
                case UiKey::PageDown:
                    SetValue(Value - LargeChange);
                    return true;
                case UiKey::PageUp:
                    SetValue(Value + LargeChange);
                    return true;
                case UiKey::Home:
                    SetValue(Minimum);
                    return true;
                case UiKey::End:
                    SetValue(Maximum);
                    return true;
                default:
                    return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>滚轮：按 <c>SmallChange</c> 调整。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            SetValue(args.Delta > 0 ? Value + SmallChange : Value - SmallChange);
            return true;
        }

        /// <summary>按下/拖动：按坐标更新值（方向感知）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            UpdateFromPosition(args.Position);
            return true;
        }

        /// <summary>拖动（按下期间）。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            UpdateFromPosition(args.Position);
            return true;
        }

        /// <summary>渲染：轨道 + 刻度 + 滑块。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            constexpr Int32 thumbSize = 8;
            if (Orientation == OrientationType::Vertical)
            {
                const Int32 trackX = finalRect.X + finalRect.Width / 2 - 1;
                context.FillRectangle(UiRect(trackX, finalRect.Y + 4, 2, finalRect.Height - 8),
                                      TrackColor);
                if (ShowTicks) { DrawTicks(context); }
                context.FillRectangle(UiRect(finalRect.X + 4, ThumbPosition(),
                                             finalRect.Width - 8, thumbSize),
                                      ThumbColor);
            }
            else
            {
                const Int32 trackY = finalRect.Y + finalRect.Height / 2 - 1;
                context.FillRectangle(UiRect(finalRect.X + 4, trackY, finalRect.Width - 8, 2),
                                      TrackColor);
                if (ShowTicks) { DrawTicks(context); }
                context.FillRectangle(UiRect(ThumbPosition(), finalRect.Y + 4,
                                             thumbSize, finalRect.Height - 8),
                                      ThumbColor);
            }
        }

    private:
        /// <summary>把值吸附到最近的刻度（相对 Minimum）。</summary>
        [[nodiscard]] double SnapToTick(double value) const
        {
            if (TickFrequency <= 0.0) { return value; }
            const double steps = (value - Minimum) / TickFrequency;
            const double rounded = steps < 0.0 ? 0.0 : (steps + 0.5);
            double snapped = Minimum + static_cast<double>(static_cast<Int64>(rounded)) *
                                          TickFrequency;
            if (snapped < Minimum) { snapped = Minimum; }
            if (snapped > Maximum) { snapped = Maximum; }
            return snapped;
        }

        /// <summary>当前值对应的滑块左上角坐标（水平为 X，垂直为 Y）。</summary>
        [[nodiscard]] Int32 ThumbPosition() const noexcept
        {
            const double range = Maximum - Minimum;
            double fraction = range > 0.0 ? (Value - Minimum) / range : 0.0;
            if (fraction < 0.0) { fraction = 0.0; }
            if (fraction > 1.0) { fraction = 1.0; }
            if (Orientation == OrientationType::Vertical)
            {
                const Int32 travel = finalRect.Height - 12;
                return finalRect.Y + finalRect.Height - 8 -
                       static_cast<Int32>(fraction * static_cast<double>(travel));
            }
            return finalRect.X + 4 +
                   static_cast<Int32>(fraction * static_cast<double>(finalRect.Width - 12));
        }

        /// <summary>绘制刻度线（最多 1000 条，防止极端间隔造成长循环）。</summary>
        void DrawTicks(RenderContext& context) const
        {
            if (TickFrequency <= 0.0 || TickLength <= 0) { return; }
            const double range = Maximum - Minimum;
            if (range <= 0.0) { return; }
            Int32 count = static_cast<Int32>(range / TickFrequency) + 1;
            if (count > 1000) { count = 1000; }
            if (Orientation == OrientationType::Vertical)
            {
                const Int32 x = finalRect.X + finalRect.Width / 2 + 2;
                const Int32 travel = finalRect.Height - 12;
                for (Int32 index = 0; index < count; ++index)
                {
                    const double value = Minimum + index * TickFrequency;
                    if (value > Maximum) { break; }
                    const double fraction = (value - Minimum) / range;
                    const Int32 y = finalRect.Y + finalRect.Height - 8 -
                                    static_cast<Int32>(fraction * static_cast<double>(travel));
                    context.FillRectangle(UiRect(x, y, TickLength, 1), TickColor);
                }
            }
            else
            {
                const Int32 y = finalRect.Y + finalRect.Height / 2 + 2;
                for (Int32 index = 0; index < count; ++index)
                {
                    const double value = Minimum + index * TickFrequency;
                    if (value > Maximum) { break; }
                    const double fraction = (value - Minimum) / range;
                    const Int32 x = finalRect.X + 4 + static_cast<Int32>(
                        fraction * static_cast<double>(finalRect.Width - 12));
                    context.FillRectangle(UiRect(x, y, 1, TickLength), TickColor);
                }
            }
        }

        /// <summary>按表面坐标更新值（方向感知，端点处钳制）。</summary>
        /// <param name="position">表面坐标。</param>
        void UpdateFromPosition(const UiPoint& position)
        {
            const double range = Maximum - Minimum;
            if (range <= 0.0) { return; }
            if (Orientation == OrientationType::Vertical)
            {
                if (finalRect.Height <= 12) { return; }
                double fraction = 1.0 - static_cast<double>(position.Y - finalRect.Y - 4) /
                                            static_cast<double>(finalRect.Height - 12);
                if (fraction < 0.0) { fraction = 0.0; }
                if (fraction > 1.0) { fraction = 1.0; }
                SetValue(Minimum + fraction * range);
                return;
            }
            if (finalRect.Width <= 12) { return; }
            double fraction = static_cast<double>(position.X - finalRect.X - 4) /
                              static_cast<double>(finalRect.Width - 12);
            if (fraction < 0.0) { fraction = 0.0; }
            if (fraction > 1.0) { fraction = 1.0; }
            SetValue(Minimum + fraction * range);
        }
    };

    // ========================================================================
    //  ProgressBar —— 进度条
    // ========================================================================

    /// <summary>水平进度条（0..100）。</summary>
    class ProgressBar final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ProgressBar"; }

        /// <summary>当前进度（默认 0..100）。</summary>
        double Value = 0.0;
        /// <summary>进度下界。</summary>
        double Minimum = 0.0;
        /// <summary>进度上界。</summary>
        double Maximum = 100.0;
        /// <summary>是否处于不确定态（按 Phase 滑动的固定长度块）。</summary>
        bool IsIndeterminate = false;
        /// <summary>不确定态/条纹动画周期（毫秒）。</summary>
        Int32 IndeterminatePeriodMs = 1200;
        /// <summary>是否显示移动条纹。</summary>
        bool ShowStripes = false;
        /// <summary>条纹颜色。</summary>
        Drawing::Color StripeColor = Drawing::Color::FromArgb(0xFF6FB1FFu);
        /// <summary>方向。</summary>
        enum class OrientationType : UInt8
        {
            /// <summary>水平（左到右）。</summary>
            Horizontal,
            /// <summary>垂直（下到上）。</summary>
            Vertical
        };
        /// <summary>进度条方向。</summary>
        OrientationType Orientation = OrientationType::Horizontal;
        /// <summary>动画相位（0..1；由 Advance 推进，调用方也可直接写）。</summary>
        double Phase = 0.0;
        /// <summary>轨道底色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFFE6E6E6u);
        /// <summary>填充色。</summary>
        Drawing::Color Fill = Drawing::Color::FromArgb(0xFF0078D7u);

        /// <summary>提供 <c>ProgressBar</c> 相关的功能；具体语义见实现。</summary>
        ProgressBar()
        {
            DesiredHeight = 16;
        }

        /// <summary>推进动画相位（仅不确定态或条纹可见时有效）。</summary>
        /// <param name="elapsedMs">距上一帧的毫秒数（≤0 忽略）。</param>
        void Advance(Int32 elapsedMs)
        {
            if (elapsedMs <= 0) { return; }
            const Int32 period = IndeterminatePeriodMs > 0 ? IndeterminatePeriodMs : 1200;
            Phase += static_cast<double>(elapsedMs) / static_cast<double>(period);
            if (Phase >= 1.0)
            {
                Phase -= static_cast<double>(static_cast<Int64>(Phase));
            }
            if (Phase < 0.0) { Phase = 0.0; }
        }

        /// <summary>测量：水平 100×16，垂直 16×100。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return Orientation == OrientationType::Vertical ? UiSize(16, 100)
                                                            : UiSize(100, 16);
        }

        /// <summary>渲染：轨道 + 按比例填充（或不确定态滑块）+ 可选条纹。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect trackRect(finalRect.X + 2, finalRect.Y + 2,
                                   finalRect.Width - 4, finalRect.Height - 4);
            if (trackRect.Width <= 0 || trackRect.Height <= 0) { return; }
            if (CornerRadius > 0)
            {
                context.FillRoundedRectangle(trackRect, TrackColor, CornerRadius);
            }
            else
            {
                context.FillRectangle(trackRect, TrackColor);
            }

            double start = 0.0;
            double length = Fraction();
            if (IsIndeterminate)
            {
                start = Phase * 1.3 - 0.3;
                length = 0.3;
                if (start < 0.0)
                {
                    length += start;   // 左端裁剪
                    start = 0.0;
                }
                if (start > 1.0) { start = 1.0; }
                if (start + length > 1.0) { length = 1.0 - start; }
            }
            if (length <= 0.0) { return; }

            UiRect fillRect;
            if (Orientation == OrientationType::Vertical)
            {
                const Int32 fillHeight = static_cast<Int32>(length * trackRect.Height);
                if (fillHeight <= 0) { return; }
                fillRect = UiRect(trackRect.X, trackRect.Y + trackRect.Height - fillHeight,
                                  trackRect.Width, fillHeight);
            }
            else
            {
                const Int32 fillWidth = static_cast<Int32>(length * trackRect.Width);
                if (fillWidth <= 0) { return; }
                fillRect = UiRect(trackRect.X + static_cast<Int32>(start * trackRect.Width),
                                  trackRect.Y, fillWidth, trackRect.Height);
            }
            if (CornerRadius > 0)
            {
                context.FillRoundedRectangle(fillRect, Fill, CornerRadius);
            }
            else
            {
                context.FillRectangle(fillRect, Fill);
                if (ShowStripes) { DrawStripes(context, fillRect); }
            }
        }

    private:
        /// <summary>当前进度比例（钳制到 0..1）。</summary>
        [[nodiscard]] double Fraction() const noexcept
        {
            if (Maximum <= Minimum) { return 0.0; }
            double fraction = (Value - Minimum) / (Maximum - Minimum);
            if (fraction < 0.0) { fraction = 0.0; }
            if (fraction > 1.0) { fraction = 1.0; }
            return fraction;
        }

        /// <summary>在填充区内绘制随 Phase 移动的竖向条纹。</summary>
        void DrawStripes(RenderContext& context, const UiRect& fillRect) const
        {
            const Int32 offset = static_cast<Int32>(Phase * 14.0);
            for (Int32 x = fillRect.X; x < fillRect.X + fillRect.Width; ++x)
            {
                if (((x - fillRect.X + offset) % 14) < 7)
                {
                    context.FillRectangle(UiRect(x, fillRect.Y, 1, fillRect.Height),
                                          StripeColor);
                }
            }
        }
    };

    // ========================================================================
    //  RadioButton —— 组内互斥
    // ========================================================================

    /// <summary>单选按钮（同组名互斥；组注册表在静态存储里）。</summary>
    class RadioButton final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "RadioButton"; }
        /// <summary>标签文本。</summary>
        String Text;
        /// <summary>组名（同组互斥；空 = 不参与互斥）。</summary>
        String GroupName;
        /// <summary>是否选中。</summary>
        bool IsChecked = false;
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;

        /// <summary>选中变化回调。</summary>
        std::function<void(RadioButton&, bool)> CheckedChanged;

        /// <summary>提供 <c>RadioButton</c> 相关的功能；具体语义见实现。</summary>
        RadioButton()
        {
            DesiredHeight = 18;
        }

        /// <summary>可访问性名称：优先显式名称，其次标签文本。</summary>
        [[nodiscard]] String GetAutomationName() const override
        {
            return AutomationName.IsEmpty() ? Text : AutomationName;
        }

        /// <summary>可聚焦：参与 Tab 导航。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>选中本项并清除同父同组其它项；已选中时不重复通知。</summary>
        void Select()
        {
            if (!IsEnabled || IsChecked) { return; }
            ClearGroupSelection();
            IsChecked = true;
            if (CheckedChanged != nullptr)
            {
                CheckedChanged(*this, true);
            }
        }

        /// <summary>键盘：空格/回车选中；方向键在同组兄弟间循环移动选择。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Key == UiKey::Space || args.Key == UiKey::Enter)
            {
                Select();
                return true;
            }
            if (args.Key == UiKey::Left || args.Key == UiKey::Up)
            {
                return MoveSelection(-1);
            }
            if (args.Key == UiKey::Right || args.Key == UiKey::Down)
            {
                return MoveSelection(1);
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>Alt 助记符：等价于选中。</summary>
        /// <returns>已处理返回 true。</returns>
        bool OnAccessKey() override
        {
            if (!IsEnabled) { return false; }
            Select();
            return true;
        }

        /// <summary>点击选中并清除同组其它选中。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left)
            {
                return false;
            }
            Select();
            return true;
        }

        /// <summary>类型查询（供同组互斥遍历）。</summary>
        /// <returns>this。</returns>
        [[nodiscard]] UiElement* AsRadioButton() noexcept override { return this; }

        /// <summary>测量。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(BoxSize + 4 + GuiFontMetrics::MeasureWidth(Text.View(), 1) + Padding.Horizontal(),
                          (BoxSize > GuiFontMetrics::MeasureHeight() ? BoxSize : GuiFontMetrics::MeasureHeight()) +
                              Padding.Vertical());
        }

        /// <summary>渲染：圆点选框（方框内画圆点近似）+ 标签。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 boxY = finalRect.Y + Padding.Top +
                               (finalRect.Height - Padding.Vertical() - BoxSize) / 2;
            const UiRect box(finalRect.X + Padding.Left, boxY, BoxSize, BoxSize);
            context.FillRectangle(box, Drawing::Color::White);
            context.DrawRectangleOutline(box, Drawing::Color::Black);
            if (IsChecked)
            {
                const UiRect dot(box.X + 4, box.Y + 4, BoxSize - 8, BoxSize - 8);
                context.FillRectangle(dot, Drawing::Color::FromArgb(0xFF0078D7u));
            }
            if (!Text.IsEmpty())
            {
                context.DrawText(Text.View(), box.X + BoxSize + 4,
                                 box.Y + (BoxSize - GuiFontMetrics::GlyphHeight()) / 2, Foreground);
            }
        }

        /// <summary>类型查询基类虚函数（UiElement 上声明，这里覆写）。</summary>
        /// <returns>this。</returns>
        [[nodiscard]] RadioButton* AsRadioButtonBase() noexcept { return this; }

    private:
        /// <summary>清除同父同组其它项的选中态并通知。</summary>
        void ClearGroupSelection()
        {
            if (GetParent() == nullptr || GroupName.IsEmpty()) { return; }
            for (SizeType index = 0; index < GetParent()->ChildCount(); ++index)
            {
                RadioButton* sibling = static_cast<RadioButton*>(
                    GetParent()->GetChildAt(index)->AsRadioButton());
                if (sibling != nullptr && sibling != this && sibling->GroupName == GroupName &&
                    sibling->IsChecked)
                {
                    sibling->IsChecked = false;
                    if (sibling->CheckedChanged != nullptr)
                    {
                        sibling->CheckedChanged(*sibling, false);
                    }
                }
            }
        }

        /// <summary>按方向在同父同组兄弟间循环移动选择；空组返回 false。</summary>
        /// <param name="direction">+1 向后，-1 向前。</param>
        /// <returns>移动并选中返回 true。</returns>
        bool MoveSelection(Int32 direction)
        {
            if (GetParent() == nullptr || GroupName.IsEmpty()) { return false; }
            const Int32 count = static_cast<Int32>(GetParent()->ChildCount());
            if (count <= 1) { return false; }
            Int32 current = -1;
            Int32 checkedIndex = -1;
            for (Int32 index = 0; index < count; ++index)
            {
                RadioButton* sibling = static_cast<RadioButton*>(
                    GetParent()->GetChildAt(static_cast<SizeType>(index))->AsRadioButton());
                if (sibling == nullptr) { continue; }
                if (sibling == this) { current = index; }
                if (sibling->GroupName == GroupName && sibling->IsChecked) { checkedIndex = index; }
            }
            if (current < 0) { return false; }
            // 有选中项时以选中项为基准（焦点可能停在未选中的项上）
            if (checkedIndex >= 0) { current = checkedIndex; }
            for (Int32 step = 1; step <= count; ++step)
            {
                Int32 candidate = (current + direction * step) % count;
                if (candidate < 0) { candidate += count; }
                RadioButton* sibling = static_cast<RadioButton*>(
                    GetParent()->GetChildAt(static_cast<SizeType>(candidate))->AsRadioButton());
                if (sibling == nullptr || !sibling->IsEnabled ||
                    sibling->GroupName != GroupName || sibling->IsChecked)
                {
                    continue;
                }
                sibling->Select();
                return sibling->IsChecked;
            }
            return false;
        }

        /// <summary>选框边长。</summary>
        static constexpr Int32 BoxSize = 14;
    };

    // ========================================================================
    //  ScrollViewer —— 带滚动偏移的视口
    // ========================================================================

    /// <summary>带滚动的视口（单子元素；滚动偏移裁剪内容）。</summary>
    class ScrollViewer final : public UiElement
    {
    public:
        /// <summary>垂直滚动偏移。</summary>
        Int32 ScrollOffsetY = 0;
        /// <summary>水平滚动偏移。</summary>
        Int32 ScrollOffsetX = 0;
        /// <summary>内容期望高度（测量后可知是否需要滚动）。</summary>
        Int32 ContentHeight = 0;
        /// <summary>内容期望宽度（测量后可知是否需要横向滚动）。</summary>
        Int32 ContentWidth = 0;
        /// <summary>是否启用横向滚动（默认关闭，保持既有纵向行为）。</summary>
        bool CanScrollHorizontally = false;
        /// <summary>是否显示垂直滚动条。</summary>
        bool ShowScrollBar = true;
        /// <summary>是否显示水平滚动条。</summary>
        bool ShowHorizontalScrollBar = true;
        /// <summary>滚动条宽度（像素）。</summary>
        Int32 ScrollBarWidth = 8;
        /// <summary>滚动条轨道颜色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0x88202020u);
        /// <summary>滚动条滑块颜色。</summary>
        Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF808080u);

        /// <summary>可聚焦：支持方向键与翻页键滚动。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>键盘滚动：上下/PageUp/PageDown/Home/End 纵向，左右横向。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Up:
                    ScrollUp(3);
                    return true;
                case UiKey::Down:
                    ScrollDown(3);
                    return true;
                case UiKey::PageUp:
                    ScrollTo(ScrollOffsetY - finalRect.Height);
                    return true;
                case UiKey::PageDown:
                    ScrollTo(ScrollOffsetY + finalRect.Height);
                    return true;
                case UiKey::Home:
                    ScrollTo(0);
                    return true;
                case UiKey::End:
                    ScrollTo(MaxOffset());
                    return true;
                case UiKey::Left:
                    if (CanScrollHorizontally)
                    {
                        ScrollLeft(GuiFont::Advance * 6);
                        return true;
                    }
                    break;
                case UiKey::Right:
                    if (CanScrollHorizontally)
                    {
                        ScrollRight(GuiFont::Advance * 6);
                        return true;
                    }
                    break;
                default:
                    break;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>测量：给子元素视口宽度，取其期望高度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>视口尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 height = available.Height;
            if (ChildCount() > 0)
            {
                UiElement* child = GetChildAt(0);
                const UiSize constraint = CanScrollHorizontally
                    ? UiSize(1000000, 1000000)
                    : UiSize(available.Width - Padding.Horizontal(), 1000000);
                child->Measure(constraint);
                ContentWidth = child->GetDesiredSize().Width + Padding.Horizontal();
                ContentHeight = child->GetDesiredSize().Height + Padding.Vertical();
                if (ContentHeight < available.Height)
                {
                    height = ContentHeight;
                }
            }
            return UiSize(available.Width, height);
        }

        /// <summary>排列：子元素在虚拟宽高内排列（最终矩形带负偏移由渲染裁剪）。</summary>
        /// <param name="finalRect">最终矩形。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            if (ChildCount() == 0)
            {
                return;
            }
            const Int32 innerX = finalRect.X + Padding.Left - ScrollOffsetX;
            const Int32 innerY = finalRect.Y + Padding.Top - ScrollOffsetY;
            const Int32 viewportWidth = finalRect.Width - Padding.Horizontal();
            const Int32 arrangeWidth =
                CanScrollHorizontally && ContentWidth > viewportWidth ? ContentWidth : viewportWidth;
            GetChildAt(0)->Arrange(UiRect(innerX, innerY, arrangeWidth, ContentHeight));
        }

        /// <summary>渲染：裁剪到视口后再画子树，最后叠加滚动条。</summary>
        /// <param name="context">渲染上下文。</param>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            context.PushClip(finalRect);
            UiElement::OnRender(context);
            if (ChildCount() > 0)
            {
                GetChildAt(0)->RenderSelfAndChildren(context);
            }
            if (HasScrollBar())
            {
                const Int32 barWidth = ScrollBarWidth < finalRect.Width
                                           ? ScrollBarWidth
                                           : finalRect.Width;
                const Int32 trackX = finalRect.X + finalRect.Width - barWidth;
                context.FillRectangle(
                    UiRect(trackX, finalRect.Y, barWidth, finalRect.Height), TrackColor);
                const UiRect thumb = GetThumbRect();
                if (thumb.Width > 0 && thumb.Height > 0)
                {
                    context.FillRoundedRectangle(thumb, ThumbColor, 3);
                }
            }
            if (HasHorizontalScrollBar())
            {
                const Int32 barHeight = ScrollBarWidth < finalRect.Height
                                            ? ScrollBarWidth
                                            : finalRect.Height;
                const Int32 trackY = finalRect.Y + finalRect.Height - barHeight;
                const Int32 trackWidth = HasScrollBar() && ScrollBarWidth < finalRect.Width
                                             ? finalRect.Width - ScrollBarWidth
                                             : finalRect.Width;
                context.FillRectangle(
                    UiRect(finalRect.X, trackY, trackWidth, barHeight), TrackColor);
                const UiRect thumb = GetHorizontalThumbRect();
                if (thumb.Width > 0 && thumb.Height > 0)
                {
                    context.FillRoundedRectangle(thumb, ThumbColor, 3);
                }
            }
            context.PopClip();
        }

        /// <summary>最大滚动偏移（内容不超出视口时为 0）。</summary>
        [[nodiscard]] Int32 MaxOffset() const noexcept
        {
            return ContentHeight > finalRect.Height ? ContentHeight - finalRect.Height : 0;
        }

        /// <summary>是否有可见滚动条（显示开关 + 内容溢出）。</summary>
        [[nodiscard]] bool HasScrollBar() const noexcept
        {
            return ShowScrollBar && MaxOffset() > 0 && finalRect.Width > 0;
        }

        /// <summary>滚动到指定偏移（自动钳制到 0..MaxOffset）。</summary>
        /// <param name="offset">目标偏移。</param>
        void ScrollTo(Int32 offset) noexcept
        {
            const Int32 maximum = MaxOffset();
            ScrollOffsetY = offset < 0 ? 0 : (offset > maximum ? maximum : offset);
        }

        /// <summary>最大水平滚动偏移（内容不超出视口时为 0）。</summary>
        [[nodiscard]] Int32 MaxOffsetX() const noexcept
        {
            return ContentWidth > finalRect.Width ? ContentWidth - finalRect.Width : 0;
        }

        /// <summary>是否有可见水平滚动条（开关 + 内容溢出）。</summary>
        [[nodiscard]] bool HasHorizontalScrollBar() const noexcept
        {
            return CanScrollHorizontally && ShowHorizontalScrollBar && MaxOffsetX() > 0 &&
                   finalRect.Height > 0;
        }

        /// <summary>横向滚动到指定偏移（自动钳制到 0..MaxOffsetX）。</summary>
        /// <param name="offset">目标偏移。</param>
        void ScrollToX(Int32 offset) noexcept
        {
            const Int32 maximum = MaxOffsetX();
            ScrollOffsetX = offset < 0 ? 0 : (offset > maximum ? maximum : offset);
        }

        /// <summary>水平滚动条滑块矩形（表面坐标）；无滚动条时为空矩形。</summary>
        [[nodiscard]] UiRect GetHorizontalThumbRect() const noexcept
        {
            if (!HasHorizontalScrollBar()) { return UiRect(); }
            const Int32 barHeight = ScrollBarWidth < finalRect.Height
                                        ? ScrollBarWidth
                                        : finalRect.Height;
            if (barHeight <= 2) { return UiRect(); }
            Int32 thumbWidth = finalRect.Width * finalRect.Width / ContentWidth;
            if (thumbWidth < 20) { thumbWidth = 20; }
            if (thumbWidth > finalRect.Width) { thumbWidth = finalRect.Width; }
            const Int32 travel = finalRect.Width - thumbWidth;
            const Int32 maximum = MaxOffsetX();
            const Int32 thumbX = finalRect.X +
                                 (maximum > 0 ? travel * ScrollOffsetX / maximum : 0);
            return UiRect(thumbX, finalRect.Y + finalRect.Height - barHeight + 1,
                          thumbWidth, barHeight - 2);
        }

        /// <summary>滑块矩形（表面坐标）；无滚动条时为空矩形。</summary>
        [[nodiscard]] UiRect GetThumbRect() const noexcept
        {
            if (!HasScrollBar()) { return UiRect(); }
            const Int32 barWidth = ScrollBarWidth < finalRect.Width
                                       ? ScrollBarWidth
                                       : finalRect.Width;
            if (barWidth <= 2) { return UiRect(); }
            Int32 thumbHeight = finalRect.Height * finalRect.Height / ContentHeight;
            if (thumbHeight < 20) { thumbHeight = 20; }
            if (thumbHeight > finalRect.Height) { thumbHeight = finalRect.Height; }
            const Int32 travel = finalRect.Height - thumbHeight;
            const Int32 maximum = MaxOffset();
            const Int32 thumbY = finalRect.Y + (maximum > 0
                                                    ? travel * ScrollOffsetY / maximum
                                                    : 0);
            return UiRect(finalRect.X + finalRect.Width - barWidth + 1, thumbY,
                          barWidth - 2, thumbHeight);
        }

        /// <summary>命中测试：滚动条区域优先命中自身，便于拖拽。</summary>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (HasScrollBar() && finalRect.Contains(point))
            {
                const Int32 barWidth = ScrollBarWidth < finalRect.Width
                                           ? ScrollBarWidth
                                           : finalRect.Width;
                if (point.X >= finalRect.X + finalRect.Width - barWidth)
                {
                    return this;
                }
            }
            if (HasHorizontalScrollBar() && finalRect.Contains(point))
            {
                const Int32 barHeight = ScrollBarWidth < finalRect.Height
                                            ? ScrollBarWidth
                                            : finalRect.Height;
                if (point.Y >= finalRect.Y + finalRect.Height - barHeight)
                {
                    return this;
                }
            }
            return UiElement::HitTest(point);
        }

        /// <summary>滚轮：默认纵向 3 行/格；Shift 或仅横向溢出时横向滚动。</summary>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            const bool shift = HasModifier(args.Modifiers, GuiModifierKeys::Shift);
            if ((shift || MaxOffset() <= 0) && MaxOffsetX() > 0)
            {
                const Int32 step = GuiFont::Advance * 6;
                if (args.Delta > 0) { ScrollLeft(step); }
                else { ScrollRight(step); }
                return true;
            }
            if (MaxOffset() <= 0) { return false; }
            if (args.Delta > 0) { ScrollUp(3); }
            else { ScrollDown(3); }
            return true;
        }

        /// <summary>按下：滑块进入拖拽；轨道按页滚动。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left) { return false; }
            const UiRect thumb = GetThumbRect();
            if (thumb.Width > 0 && thumb.Contains(args.Position))
            {
                draggingThumb = true;
                dragStartY = args.Position.Y;
                dragStartOffset = ScrollOffsetY;
                return true;
            }
            const UiRect horizontalThumb = GetHorizontalThumbRect();
            if (horizontalThumb.Width > 0 && horizontalThumb.Contains(args.Position))
            {
                draggingHorizontalThumb = true;
                dragStartX = args.Position.X;
                dragStartOffsetX = ScrollOffsetX;
                return true;
            }
            const bool inHorizontalBar = HasHorizontalScrollBar() &&
                args.Position.Y >= finalRect.Y + finalRect.Height -
                                        (ScrollBarWidth < finalRect.Height
                                             ? ScrollBarWidth
                                             : finalRect.Height);
            if (HasScrollBar() && finalRect.Contains(args.Position) && !inHorizontalBar)
            {
                const Int32 page = finalRect.Height / (GuiFont::LineHeight > 0
                                                           ? GuiFont::LineHeight
                                                           : 1);
                if (args.Position.Y < thumb.Y) { ScrollUp(page); }
                else { ScrollDown(page); }
                return true;
            }
            if (inHorizontalBar)
            {
                if (args.Position.X < horizontalThumb.X) { ScrollLeft(finalRect.Width); }
                else { ScrollRight(finalRect.Width); }
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>移动：拖拽滑块时按比例更新偏移。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            if (draggingThumb)
            {
                const UiRect thumb = GetThumbRect();
                const Int32 travel = finalRect.Height - thumb.Height;
                const Int32 maximum = MaxOffset();
                if (travel > 0 && maximum > 0)
                {
                    const Int32 deltaY = args.Position.Y - dragStartY;
                    ScrollTo(dragStartOffset + deltaY * maximum / travel);
                }
                return true;
            }
            if (draggingHorizontalThumb)
            {
                const UiRect thumb = GetHorizontalThumbRect();
                const Int32 travel = finalRect.Width - thumb.Width;
                const Int32 maximum = MaxOffsetX();
                if (travel > 0 && maximum > 0)
                {
                    const Int32 deltaX = args.Position.X - dragStartX;
                    ScrollToX(dragStartOffsetX + deltaX * maximum / travel);
                }
                return true;
            }
            return UiElement::OnMouseMove(args);
        }

        /// <summary>释放：结束滑块拖拽。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            if (draggingThumb || draggingHorizontalThumb)
            {
                draggingThumb = false;
                draggingHorizontalThumb = false;
                return true;
            }
            return UiElement::OnMouseReleased(args);
        }

        /// <summary>滚轮语义：向上滚（offset 减少）。</summary>
        /// <param name="delta">行数。</param>
        void ScrollUp(Int32 delta = 3)
        {
            ScrollOffsetY -= delta * GuiFont::LineHeight;
            if (ScrollOffsetY < 0)
            {
                ScrollOffsetY = 0;
            }
        }

        /// <summary>滚轮语义：向下滚（offset 增加，钳制到内容高）。</summary>
        /// <param name="delta">行数。</param>
        void ScrollDown(Int32 delta = 3)
        {
            const Int32 maxOffset =
                (ContentHeight > finalRect.Height) ? (ContentHeight - finalRect.Height) : 0;
            ScrollOffsetY += delta * GuiFont::LineHeight;
            if (ScrollOffsetY > maxOffset)
            {
                ScrollOffsetY = maxOffset;
            }
        }

        /// <summary>横向滚动：向左（offset 减少，按像素）。</summary>
        /// <param name="pixels">像素数。</param>
        void ScrollLeft(Int32 pixels) { ScrollToX(ScrollOffsetX - pixels); }

        /// <summary>横向滚动：向右（offset 增加，按像素）。</summary>
        /// <param name="pixels">像素数。</param>
        void ScrollRight(Int32 pixels) { ScrollToX(ScrollOffsetX + pixels); }

    private:
        bool draggingThumb = false;
        bool draggingHorizontalThumb = false;
        Int32 dragStartY = 0;
        Int32 dragStartOffset = 0;
        Int32 dragStartX = 0;
        Int32 dragStartOffsetX = 0;
    };

    // ========================================================================
    //  RadioButton 的基类虚查询声明需要在 UiElement 上补充
    //  （Gui.h 的 UiElement 已有 AsTextBox；这里用 C++ 覆写解析即可）
    // ========================================================================

    // ========================================================================
    //  UiStyle —— 轻量样式包
    // ========================================================================

    /// <summary>控件样式（可选值语义：IsEmpty = 不覆盖）。</summary>
    struct UiStyle
    {
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::Empty;
        /// <summary>背景色。</summary>
        Drawing::Color Background = Drawing::Color::Empty;
        /// <summary>边框色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::Empty;
        /// <summary>边框厚度（-1 = 不覆盖）。</summary>
        Int32 BorderThickness = -1;
        /// <summary>字体缩放（0 = 不覆盖）。</summary>
        Int32 FontScale = 0;

        /// <summary>是否为空样式。</summary>
        /// <returns>全部未覆盖时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Foreground.IsEmpty() && Background.IsEmpty() &&
                   BorderBrush.IsEmpty() && BorderThickness < 0 && FontScale == 0;
        }

        /// <summary>应用到 TextBlock。</summary>
        /// <param name="target">目标。</param>
        void ApplyTo(TextBlock& target) const
        {
            if (!Foreground.IsEmpty())
            {
                target.Foreground = Foreground;
            }
            if (!Background.IsEmpty())
            {
                target.Background = Background;
            }
            if (FontScale > 0)
            {
                target.FontScale = FontScale;
            }
        }

        /// <summary>应用到 Button。</summary>
        /// <param name="target">目标。</param>
        void ApplyTo(Button& target) const
        {
            if (!Foreground.IsEmpty())
            {
                target.Foreground = Foreground;
            }
            if (!BorderBrush.IsEmpty())
            {
                target.BorderBrush = BorderBrush;
            }
            if (BorderThickness >= 0)
            {
                target.BorderThickness = BorderThickness;
            }
            if (FontScale > 0)
            {
                target.FontScale = FontScale;
            }
        }
    };

    // ========================================================================
    //  UiLoader —— JSON 声明式构建（Electron 风格的 markup-lite）
    // ========================================================================

    /// <summary>从 JSON 声明构建元素树。</summary>
    class UiLoader final
    {
    public:
        /// <summary>支持的元素类型名。</summary>
        /// <param name="typeName">类型名。</param>
        /// <returns>能否构建。</returns>
        [[nodiscard]] static bool IsSupported(const StringView& typeName)
        {
            return typeName == "StackPanel" || typeName == "TextBlock" ||
                   typeName == "Button" || typeName == "Border" ||
                   typeName == "CheckBox" || typeName == "TextBox";
        }

        /// <summary>从 JSON 构建元素树。</summary>
        /// <param name="spec">
        /// 形如 {"type":"StackPanel","props":{...},"children":[ {...}, ... ]}
        /// props 支持：text、width、height、margin（[l,t,r,b]）、padding、
        /// background、foreground、spacing、orientation。
        /// </param>
        /// <param name="output">输出根元素（所有权移交）。</param>
        /// <returns>构建成功时 true。</returns>
        [[nodiscard]] static bool TryLoad(const Serialization::JsonValue& spec,
                                          Memory::UniquePointer<UiElement>& output)
        {
            if (!spec.IsObject())
            {
                return false;
            }
            const String typeName = spec.Get("type").AsString();
            Memory::UniquePointer<UiElement> element(
                CreateElement(typeName.View()));
            if (element == nullptr)
            {
                return false;
            }
            ApplyProps(*element, spec.Get("props"));
            const Serialization::JsonValue children = spec.Get("children");
            if (children.IsArray())
            {
                for (SizeType index = 0; index < children.Count(); ++index)
                {
                    Memory::UniquePointer<UiElement> child;
                    if (!TryLoad(children[index], child))
                    {
                        return false;
                    }
                    element->AddChild(child.Release());
                }
            }
            output.Reset(element.Release());
            return true;
        }

        /// <summary>从 JSON 文本构建。</summary>
        /// <param name="jsonText">JSON 文本。</param>
        /// <param name="output">输出根元素。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryLoadText(const StringView& jsonText,
                                              Memory::UniquePointer<UiElement>& output)
        {
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(String(jsonText), parsed))
            {
                return false;
            }
            return TryLoad(parsed, output);
        }

    private:
        /// <summary>按类型名创建元素。</summary>
        /// <param name="typeName">类型名。</param>
        /// <returns>元素指针；未知类型返回 nullptr。</returns>
        [[nodiscard]] static UiElement* CreateElement(const StringView& typeName)
        {
            if (typeName == "StackPanel")
            {
                return new StackPanel();
            }
            if (typeName == "TextBlock")
            {
                return new TextBlock();
            }
            if (typeName == "Button")
            {
                return new Button();
            }
            if (typeName == "Border")
            {
                return new Border();
            }
            if (typeName == "CheckBox")
            {
                return new CheckBox();
            }
            if (typeName == "TextBox")
            {
                return new TextBox();
            }
            return nullptr;
        }

        /// <summary>把 props 对象应用到元素。</summary>
        /// <param name="element">目标元素。</param>
        /// <param name="props">属性对象（可为 null）。</param>
        static void ApplyProps(UiElement& element, const Serialization::JsonValue& props)
        {
            if (!props.IsObject())
            {
                return;
            }
            if (props.Contains("text"))
            {
                if (auto* textBlock = static_cast<TextBlock*>(element.AsTextBlock()))
                {
                    textBlock->Text = props.Get("text").AsString();
                }
                else if (auto* button = static_cast<Button*>(element.AsButton()))
                {
                    button->Text = props.Get("text").AsString();
                }
                else if (auto* checkBox = static_cast<CheckBox*>(element.AsCheckBox()))
                {
                    checkBox->Text = props.Get("text").AsString();
                }
                else if (auto* textBox = static_cast<TextBox*>(element.AsTextBox()))
                {
                    textBox->Text = props.Get("text").AsString();
                }
            }
            if (props.Contains("width") && props.Get("width").IsNumber())
            {
                element.DesiredWidth = static_cast<Int32>(props.Get("width").AsInteger());
            }
            if (props.Contains("height") && props.Get("height").IsNumber())
            {
                element.DesiredHeight = static_cast<Int32>(props.Get("height").AsInteger());
            }
            const Serialization::JsonValue margin = props.Get("margin");
            if (margin.IsArray() && margin.Count() == 4)
            {
                element.Margin = UiThickness(static_cast<Int32>(margin[0].AsInteger()),
                                             static_cast<Int32>(margin[1].AsInteger()),
                                             static_cast<Int32>(margin[2].AsInteger()),
                                             static_cast<Int32>(margin[3].AsInteger()));
            }
            if (props.Contains("background"))
            {
                element.Background = ParseColor(props.Get("background").AsString());
            }
        }

        /// <summary>解析 "#RRGGBB" / "#AARRGGBB" 颜色。</summary>
        /// <param name="text">颜色文本。</param>
        /// <returns>颜色；解析失败返回 Empty。</returns>
        [[nodiscard]] static Drawing::Color ParseColor(const String& text)
        {
            if (text.Length() != 7 && text.Length() != 9)
            {
                return Drawing::Color::Empty;
            }
            if (text[0] != '#')
            {
                return Drawing::Color::Empty;
            }
            const auto nibble = [](char c) -> int {
                if (c >= '0' && c <= '9') { return c - '0'; }
                if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
                if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
                return -1;
            };
            const SizeType start = (text.Length() == 9) ? 1 : 3;
            const auto pair = [&](SizeType index) -> int {
                const int high = nibble(text[index]);
                const int low = nibble(text[index + 1]);
                if (high < 0 || low < 0)
                {
                    return -1;
                }
                return high * 16 + low;
            };
            const int r = pair(start);
            const int g = pair(start + 2);
            const int b = pair(start + 4);
            if (r < 0 || g < 0 || b < 0)
            {
                return Drawing::Color::Empty;
            }
            const int a = (text.Length() == 9) ? pair(1) : 255;
            return Drawing::Color::FromArgb(a, r, g, b);
        }
    };

}  // namespace ASL::Gui

#endif  // ASL_GUI_CONTROLS_BODY
