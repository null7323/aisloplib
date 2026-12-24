#pragma once

// ============================================================================
//  ASL/Gui/GuiNavigation.h
//  导航与命令类控件（第三轮）：树、菜单、状态栏、明细列表
//
//    * TreeViewItem  —— 树节点（标题行 + 展开三角 + 子节点缩进/递归绘制）
//    * TreeView      —— 树根（可见节点平坦序列 + 键盘导航 + 顶层选中下标）
//    * MenuItem      —— 菜单项（分隔线 / 复选标记 / 子菜单开关；子项裸指针自管）
//    * MenuBar       —— 水平菜单栏（顶级项 + 自绘下拉浮层，命中判断自己做）
//    * ContextMenu   —— 右键上下文菜单（ShowAt 定位 + 阴影像素 + 点外关闭）
//    * StatusBarItem —— 状态栏分格（文本宽 + 内边距，可固定宽）
//    * StatusBar     —— 底部状态栏（水平排列、垂直居中、上边框线）
//    * ListViewColumn/ListView —— 明细表（表头 + 交替行底色 + 选中行 + 列裁剪）
//
//  布局与渲染约定沿用 Gui.h：整数像素、Measure/Arrange 两趟、整数倍位图
//  字体；浮层（MenuBar 下拉、ContextMenu）不参与父容器布局，位置由控件
//  自己按像素计算并在 OnRender/OnMousePressed 里闭环处理，避免被父级
//  裁剪或命中测试截断。
// ============================================================================

// Gui.h 已把公共依赖（Json / Collections / Memory）放在全局作用域展开，
// 这里只需包含它即可。
#ifndef ASL_GUI_BASE_H
    #include "Gui.h"
#endif


// 正文守卫：本头可能在 Gui.h 的末尾被包含一次，也可能被用户直接包含
// （此时上面的反向包含会先把 Gui.h 展开）。宏保证正文只展开一次。
#ifndef ASL_GUI_NAVIGATION_BODY
#define ASL_GUI_NAVIGATION_BODY 1

#include <algorithm>
#include <cstdlib>

namespace ASL::Gui
{
    class TreeView;

    // ========================================================================
    //  TreeViewItem —— 树节点
    // ========================================================================

    /// <summary>
    /// 树节点：一行标题文本 + 可选子节点。子节点本身也是 <c>TreeViewItem</c>，
    /// 通过 <c>AddItem</c> 加入后会成为 <c>UiElement</c> 子元素（由基类持有所有权），
    /// 排列时相对父节点右移 <c>Indent</c> 像素，绘制时递归下探。
    /// </summary>
    class TreeViewItem : public UiElement
    {
        /// <summary>字段 <c>TreeView</c>：保存所属类型的状态。</summary>
        friend class TreeView;

    public:
        /// <summary>标题行显示的文本（单行，超出宽度不换行）。</summary>
        String Text;
        /// <summary>子节点是否展开；收起时子节点照常完成布局但不绘制。</summary>
        bool IsExpanded = false;
        /// <summary>是否被选中；同一棵树中最多一个节点为 true。</summary>
        bool IsSelected = false;
        /// <summary>每一层子节点相对父节点标题左边缘的缩进像素。</summary>
        Int32 Indent = 12;
        /// <summary>标题文本与展开三角的颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>选中标题行的底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFFCCE8FFu);

        /// <summary>构造一个空节点（无子节点、未展开、未选中）。</summary>
        TreeViewItem()
        {
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>追加一个子节点（所有权移交本节点）。</summary>
        /// <param name="item">子节点；传入 nullptr 时不做任何事。</param>
        void AddItem(TreeViewItem* item)
        {
            if (item == nullptr)
            {
                return;
            }
            item->parentItem = this;
            item->PropagateOwner();
            AddChild(item);
        }

        /// <summary>子节点数量。</summary>
        /// <returns>直接子节点个数（不含更深层）。</returns>
        [[nodiscard]] SizeType ItemCount() const noexcept { return ChildCount(); }

        /// <summary>按下标取子节点。</summary>
        /// <param name="index">子节点下标。</param>
        /// <returns>子节点指针；下标越界返回 nullptr。</returns>
        [[nodiscard]] TreeViewItem* ItemAt(SizeType index) const
        {
            return (index < ChildCount()) ? static_cast<TreeViewItem*>(GetChildAt(index)) : nullptr;
        }

        /// <summary>节点深度（顶层节点为 0），沿构建树时记录的父链向上数。</summary>
        /// <returns>父节点层数。</returns>
        [[nodiscard]] Int32 Depth() const noexcept
        {
            Int32 depth = 0;
            const TreeViewItem* cursor = parentItem;
            while (cursor != nullptr)
            {
                ++depth;
                cursor = cursor->parentItem;
            }
            return depth;
        }

        /// <summary>标题行高度：字形高 + 上下各 2 像素留白。</summary>
        /// <returns>标题行像素高。</returns>
        [[nodiscard]] Int32 TitleHeight() const noexcept { return GuiFontMetrics::MeasureHeight() + 4; }

        /// <summary>测量：标题行 + 展开时全部子节点的高度；宽度取标题与最深子链的最大值。</summary>
        /// <param name="available">父级给出的可用空间。</param>
        /// <returns>内容期望尺寸（含内边距，不含外边距）。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = GuiFontMetrics::MeasureWidth(Text.View(), 1) + 14;
            Int32 height = TitleHeight();
            const Int32 childAvailableWidth =
                (available.Width > Indent) ? (available.Width - Indent) : 0;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                child->Measure(UiSize(childAvailableWidth, Unbounded));
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                const UiSize& desired = child->GetDesiredSize();
                if (desired.Width + Indent > width)
                {
                    width = desired.Width + Indent;
                }
                if (IsExpanded)
                {
                    height += desired.Height;
                }
            }
            return UiSize(width + Padding.Horizontal(), height + Padding.Vertical());
        }

        /// <summary>排列：标题行占据顶部，展开时子节点依次排在下方并右移 <c>Indent</c>。</summary>
        /// <param name="rect">本节点的最终矩形（绝对坐标）。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            const Int32 contentX = rect.X + Padding.Left;
            const Int32 contentY = rect.Y + Padding.Top;
            const Int32 contentWidth = rect.Width - Padding.Horizontal();
            Int32 cursor = contentY + TitleHeight();
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                const Int32 childWidth = (contentWidth > Indent) ? (contentWidth - Indent) : 0;
                // 收起时给子节点零高矩形：既不出图，也不会被命中测试选中
                const Int32 childHeight = IsExpanded ? child->GetDesiredSize().Height : 0;
                child->Arrange(UiRect(contentX + Indent, cursor, childWidth, childHeight));
                if (IsExpanded)
                {
                    cursor += childHeight;
                }
            }
        }

        /// <summary>
        /// 绘制标题行与（展开时的）子树。选中态先铺底色，有子节点时左侧画 8×8
        /// 展开三角，随后画文本，最后按显示顺序递归绘制子节点。
        /// </summary>
        /// <param name="context">渲染上下文（裁剪已由基类压入本节点矩形）。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect titleRect(finalRect.X, finalRect.Y, finalRect.Width, TitleHeight());
            if (IsSelected)
            {
                context.FillRectangle(titleRect, SelectedBackground);
            }
            if (!children.IsEmpty())
            {
                DrawExpansionGlyph(context, finalRect.X + 2,
                                   finalRect.Y + (TitleHeight() - GlyphBox) / 2);
            }
            context.DrawText(Text.View(), finalRect.X + 14, finalRect.Y + 2, Foreground);
            if (IsExpanded)
            {
                for (SizeType index = 0; index < children.Count(); ++index)
                {
                    children[index]->RenderSelfAndChildren(context);
                }
            }
        }

        /// <summary>
        /// 覆盖基类的子树遍历：节点的子项是否绘制取决于 <c>IsExpanded</c>，
        /// 因此这里只负责「裁剪 + 绘制自身」，递归下探交给 <c>OnRender</c>。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility == UiVisibility::Collapsed)
            {
                return;
            }
            context.PushClip(finalRect);
            if (Visibility == UiVisibility::Visible)
            {
                OnRender(context);
            }
            context.PopClip();
        }

        /// <summary>
        /// 按下：标题行内选中自己；点在左侧三角区或连续两次按下同一节点时切换展开。
        /// 点击子节点区域由子节点自己的命中优先处理（子节点在树的更内层）。
        /// </summary>
        /// <param name="args">鼠标事件参数（表面坐标）。</param>
        /// <returns>命中标题行时返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            const Int32 titleBottom = finalRect.Y + TitleHeight();
            if (args.Position.Y < finalRect.Y || args.Position.Y >= titleBottom)
            {
                return UiElement::OnMousePressed(args);
            }
            const bool onGlyph = !children.IsEmpty() && args.Position.X < finalRect.X + 14;
            const bool doubleClick = IsRepeatedPress(this) && !children.IsEmpty();
            // 由所属树按修饰键决定单选 / 区间 / 切换；未入树时退回本地单选
            SelectSelf(args.Modifiers);
            if (onGlyph || doubleClick)
            {
                ToggleExpanded();
            }
            return true;
        }

        /// <summary>切换展开状态；没有子节点时保持原状。</summary>
        void ToggleExpanded()
        {
            if (children.IsEmpty())
            {
                return;
            }
            IsExpanded = !IsExpanded;
            InvalidateMeasure();
        }

        /// <summary>
        /// 把自己设为同级唯一选中项，并通知所属 <c>TreeView</c> 更新选中记录。
        /// 带修饰键时由树决定区间 / 切换语义。
        /// </summary>
        /// <param name="modifiers">点击时的 Ctrl/Shift 组合。</param>
        void SelectSelf(GuiModifierKeys modifiers = GuiModifierKeys::None);

    private:
        /// <summary>展开三角占据的方形边长。</summary>
        static constexpr Int32 GlyphBox = 8;
        /// <summary>测量子节点时代表「不限高度」的哨兵值。</summary>
        static constexpr Int32 Unbounded = 2147483647;

        /// <summary>把所属 <c>TreeView</c> 指针向下传播到整棵子树。</summary>
        void PropagateOwner()
        {
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                TreeViewItem* child = static_cast<TreeViewItem*>(children[index].Get());
                child->Owner = Owner;
                child->PropagateOwner();
            }
        }

        /// <summary>在标题行左侧画出方向随展开状态变化的实心三角。</summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="x">三角区左边缘。</param>
        /// <param name="y">三角区上边缘。</param>
        void DrawExpansionGlyph(RenderContext& context, Int32 x, Int32 y) const
        {
            if (IsExpanded)
            {
                for (Int32 row = 0; row < 4; ++row)
                {
                    const Int32 width = GlyphBox - row * 2;
                    context.FillRectangle(UiRect(x + row, y + 2 + row, width, 1), Foreground);
                }
                return;
            }
            for (Int32 row = 0; row < GlyphBox; ++row)
            {
                const Int32 steps = (row < 4) ? row : (GlyphBox - 1 - row);
                context.FillRectangle(UiRect(x, y + row, steps + 1, 1), Foreground);
            }
        }

        /// <summary>判断本次按下是否紧接在「同一节点」的上一次按下之后（双击近似）。</summary>
        /// <param name="item">本次按下的节点。</param>
        /// <returns>连续按下同一节点时返回 true。</returns>
        [[nodiscard]] static bool IsRepeatedPress(const TreeViewItem* item) noexcept
        {
            ++pressSequence;
            const bool repeated =
                (lastPressItem == item) && (lastPressSequence + 1 == pressSequence);
            lastPressItem = item;
            lastPressSequence = pressSequence;
            return repeated;
        }

        /// <summary>父节点（由 <c>AddItem</c> 维护；顶层节点为 nullptr）。</summary>
        TreeViewItem* parentItem = nullptr;
        /// <summary>所属树（由 <c>TreeView::AddItem</c> 向下传播；游离节点为 nullptr）。</summary>
        TreeView* Owner = nullptr;
        /// <summary>全局按下序号，用于识别连续两次按下。</summary>
        inline static Int32 pressSequence = 0;
        /// <summary>上一次按下被记录时的序号。</summary>
        inline static Int32 lastPressSequence = -1;
        /// <summary>上一次按下的节点。</summary>
        inline static const TreeViewItem* lastPressItem = nullptr;
    };

    // ========================================================================
    //  TreeView —— 树根容器
    // ========================================================================

    /// <summary>
    /// 树控件根：维护顶层节点顺序、当前选中记录与键盘导航。顶层节点同时是
    /// <c>UiElement</c> 子元素（所有权在基类 <c>children</c> 中），类内的
    /// <c>items</c> 只是同序的非拥有索引，便于按顶层下标访问。
    /// </summary>
    class TreeView : public UiElement
    {
        friend class TreeViewItem;

    public:
        /// <summary>选中节点所在的顶层下标（-1 = 无选中）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>当前选中节点；只读语义，选中变化由控件内部维护。</summary>
        TreeViewItem* SelectedItem = nullptr;
        /// <summary>选中变化回调（参数 = 本树与被选中的节点）。</summary>
        Delegate<void(TreeView&, TreeViewItem*)> SelectionChanged;
        /// <summary>垂直滚动偏移（像素）。</summary>
        Int32 ScrollOffsetY = 0;
        /// <summary>是否显示垂直滚动条。</summary>
        bool ShowScrollBar = true;
        /// <summary>滚动条宽度（像素）。</summary>
        Int32 ScrollBarWidth = 6;
        /// <summary>滚动条轨道色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0x33202020u);
        /// <summary>滚动条滑块色。</summary>
        Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF808080u);
        /// <summary>键盘 type-ahead 累积的前缀（非空表示正在输入）。</summary>
        String TypeAheadBuffer;
        /// <summary>
        /// 是否允许 Ctrl/Shift 多选；默认 false 时行为与单选完全一致
        /// （第 447 批的既有语义）。
        /// </summary>
        bool AllowMultiSelect = false;

        /// <summary>可聚焦：参与 Tab 导航与键盘选择。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>构造一棵白底、带灰色边框的空树。</summary>
        TreeView()
        {
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF909090u);
            HorizontalAlignment = UiHorizontalAlignment::Stretch;
            VerticalAlignment = UiVerticalAlignment::Stretch;
        }

        /// <summary>追加一个顶层节点（所有权移交本控件），并把它接入所属树关系。</summary>
        /// <param name="item">顶层节点；传入 nullptr 时忽略。</param>
        void AddItem(TreeViewItem* item)
        {
            if (item == nullptr)
            {
                return;
            }
            item->parentItem = nullptr;
            item->Owner = this;
            item->PropagateOwner();
            items.PushBack(item);
            AddChild(item);
        }

        /// <summary>移除顶层节点，并同步 items 索引表与当前选中项。</summary>
        /// <param name="index">子元素下标。</param>
        /// <returns>交还调用方的节点指针；越界返回 nullptr。</returns>
        /// <remarks>
        /// items 是与 children 平行的裸指针表；基类单独移除会留下悬垂索引，
        /// 后续 ItemAt / FlattenVisible / 渲染都会解引用已释放对象。
        /// </remarks>
        UiElement* RemoveChildAt(SizeType index) override
        {
            UiElement* released = UiElement::RemoveChildAt(index);
            if (released == nullptr)
            {
                return nullptr;
            }
            if (index < items.Count())
            {
                items.RemoveAt(static_cast<Int32>(index));
            }
            if (SelectedItem == released)
            {
                SelectedItem = nullptr;
                SelectedIndex = -1;
            }
            // 多选集合里可能包含被移除子树内的节点：逐个摘除并清标记
            for (Int32 i = static_cast<Int32>(selectedItems.Count()) - 1; i >= 0; --i)
            {
                TreeViewItem* selected = selectedItems[static_cast<SizeType>(i)];
                bool inside = false;
                for (TreeViewItem* cursor = selected; cursor != nullptr;
                     cursor = cursor->parentItem)
                {
                    if (cursor == released) { inside = true; break; }
                }
                if (!inside) { continue; }
                selected->IsSelected = false;
                selectedItems.RemoveAt(i);
            }
            if (anchorItem != nullptr)
            {
                for (TreeViewItem* cursor = anchorItem; cursor != nullptr;
                     cursor = cursor->parentItem)
                {
                    if (cursor == released) { anchorItem = nullptr; break; }
                }
            }
            InvalidateMeasure();
            return released;
        }

        /// <summary>顶层节点数量。</summary>
        /// <returns>顶层节点个数。</returns>
        [[nodiscard]] SizeType ItemCount() const noexcept { return items.Count(); }

        /// <summary>按下标取顶层节点。</summary>
        /// <param name="index">顶层下标。</param>
        /// <returns>节点指针；下标越界返回 nullptr。</returns>
        [[nodiscard]] TreeViewItem* ItemAt(SizeType index) const
        {
            return (index < items.Count()) ? items[index] : nullptr;
        }

        /// <summary>多选集合中的节点数量（单选模式下为 0 或 1）。</summary>
        /// <returns>被标记选中的节点数。</returns>
        [[nodiscard]] SizeType SelectedCount() const noexcept { return selectedItems.Count(); }

        /// <summary>按选中顺序取多选集合中的节点。</summary>
        /// <param name="index">下标。</param>
        /// <returns>节点指针；越界返回 nullptr。</returns>
        [[nodiscard]] TreeViewItem* SelectedItemAt(SizeType index) const
        {
            return index < selectedItems.Count() ? selectedItems[index] : nullptr;
        }

        /// <summary>指定节点是否在选中集合中。</summary>
        /// <param name="item">节点。</param>
        /// <returns>在集合中返回 true。</returns>
        [[nodiscard]] bool IsItemSelected(const TreeViewItem* item) const noexcept
        {
            const SizeType selectedItemsCount = selectedItems.Count();
            for (SizeType index = 0; index < selectedItemsCount; ++index)
            {
                if (selectedItems[index] == item) { return true; }
            }
            return false;
        }

        /// <summary>清除全部选中标记与多选集合。</summary>
        void ClearSelection()
        {
            for (SizeType index = 0; index < selectedItems.Count(); ++index)
            {
                selectedItems[index]->IsSelected = false;
            }
            selectedItems.Clear();
            if (SelectedItem != nullptr) { SelectedItem->IsSelected = false; }
            SelectedItem = nullptr;
            SelectedIndex = -1;
            anchorItem = nullptr;
            if (SelectionChanged != nullptr) { SelectionChanged(*this, nullptr); }
        }

        /// <summary>
        /// 按修饰键选择节点：无修饰键为单选，Shift 为区间选择，
        /// Ctrl 为切换单个节点的选中状态（仅在 <c>AllowMultiSelect</c> 时生效）。
        /// </summary>
        /// <param name="item">目标节点。</param>
        /// <param name="modifiers">Ctrl/Shift/Alt 组合。</param>
        void SelectItem(TreeViewItem* item,
                        GuiModifierKeys modifiers = GuiModifierKeys::None)
        {
            ApplySelection(item, modifiers);
        }

        /// <summary>
        /// 按显示顺序把当前可见节点拍平：节点自身在前，展开时紧随其子节点。
        /// 收起节点只出现在序列里自己的位置，其子节点不进入序列。
        /// </summary>
        /// <returns>可见节点指针序列（非拥有）。</returns>
        [[nodiscard]] Collections::List<TreeViewItem*> FlattenVisible() const
        {
            Collections::List<TreeViewItem*> output;
            const SizeType itemsCount = items.Count();
            for (SizeType index = 0; index < itemsCount; ++index)
            {
                CollectVisible(items[index], output);
            }
            return output;
        }

        /// <summary>当前可见节点数（折叠子节点不计）。</summary>
        /// <returns>可见节点个数。</returns>
        [[nodiscard]] SizeType VisibleCount() const { return FlattenVisible().Count(); }

        /// <summary>展开全部含子节点的节点。</summary>
        void ExpandAll()
        {
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                SetExpandedRecursive(items[index], true);
            }
            InvalidateMeasure();
        }

        /// <summary>折叠全部节点。</summary>
        void CollapseAll()
        {
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                SetExpandedRecursive(items[index], false);
            }
            InvalidateMeasure();
        }

        /// <summary>展开目标节点的所有祖先（自身是否含子节点不影响）。</summary>
        /// <param name="item">目标节点。</param>
        void ExpandTo(TreeViewItem* item)
        {
            if (item == nullptr) { return; }
            for (TreeViewItem* cursor = item->parentItem; cursor != nullptr;
                 cursor = cursor->parentItem)
            {
                cursor->IsExpanded = true;
            }
            InvalidateMeasure();
        }

        /// <summary>按标题深度优先查找节点（含折叠子树）。</summary>
        /// <param name="text">标题文本（精确匹配）。</param>
        /// <returns>节点指针；未找到为 nullptr。</returns>
        [[nodiscard]] TreeViewItem* FindByText(const String& text) const
        {
            const SizeType itemsCount = items.Count();
            for (SizeType index = 0; index < itemsCount; ++index)
            {
                TreeViewItem* found = FindByTextRecursive(items[index], text);
                if (found != nullptr) { return found; }
            }
            return nullptr;
        }

        /// <summary>节点在当前可见序列中的下标。</summary>
        /// <param name="item">节点。</param>
        /// <returns>可见下标；不可见或不在树中返回 -1。</returns>
        [[nodiscard]] Int32 VisibleIndexOf(const TreeViewItem* item) const
        {
            const Collections::List<TreeViewItem*> visible = FlattenVisible();
            for (SizeType index = 0; index < visible.Count(); ++index)
            {
                if (visible[index] == item) { return static_cast<Int32>(index); }
            }
            return -1;
        }

        /// <summary>最大垂直滚动偏移。</summary>
        [[nodiscard]] Int32 MaxOffset() const noexcept
        {
            return contentHeight > finalRect.Height ? contentHeight - finalRect.Height : 0;
        }

        /// <summary>是否有可见滚动条。</summary>
        [[nodiscard]] bool HasScrollBar() const noexcept
        {
            return ShowScrollBar && MaxOffset() > 0 && finalRect.Width > 0;
        }

        /// <summary>滚动到指定偏移（自动钳制）。</summary>
        /// <param name="offset">目标像素偏移。</param>
        void ScrollTo(Int32 offset) noexcept
        {
            const Int32 maximum = MaxOffset();
            ScrollOffsetY = offset < 0 ? 0 : (offset > maximum ? maximum : offset);
        }

        /// <summary>按行滚动（负数向上）。</summary>
        /// <param name="rows">行数。</param>
        void ScrollBy(Int32 rows) { ScrollTo(ScrollOffsetY + rows * GuiFont::LineHeight); }

        /// <summary>滚动条滑块矩形（表面坐标）；无滚动条时为空。</summary>
        [[nodiscard]] UiRect GetThumbRect() const noexcept
        {
            if (!HasScrollBar()) { return UiRect(); }
            const Int32 barWidth = ScrollBarWidth < finalRect.Width ? ScrollBarWidth
                                                                   : finalRect.Width;
            if (barWidth <= 2) { return UiRect(); }
            Int32 thumbHeight = finalRect.Height * finalRect.Height / contentHeight;
            if (thumbHeight < 18) { thumbHeight = 18; }
            if (thumbHeight > finalRect.Height) { thumbHeight = finalRect.Height; }
            const Int32 travel = finalRect.Height - thumbHeight;
            const Int32 maximum = MaxOffset();
            const Int32 thumbY = finalRect.Y + (maximum > 0 ? travel * ScrollOffsetY / maximum : 0);
            return UiRect(finalRect.X + finalRect.Width - barWidth + 1, thumbY,
                          barWidth - 2, thumbHeight);
        }

        /// <summary>从当前选中项开始（含自身，循环）查找标题以 prefix 开头的可见节点。</summary>
        /// <param name="prefix">前缀（ASCII 大小写不敏感）。</param>
        /// <returns>找到并选中返回 true。</returns>
        bool FindByPrefix(const String& prefix)
        {
            if (prefix.IsEmpty()) { return false; }
            Collections::List<TreeViewItem*> visible = FlattenVisible();
            if (visible.IsEmpty()) { return false; }
            SizeType start = 0;
            for (SizeType index = 0; index < visible.Count(); ++index)
            {
                if (visible[index] == SelectedItem)
                {
                    start = index;
                    break;
                }
            }
            for (SizeType offset = 0; offset < visible.Count(); ++offset)
            {
                TreeViewItem* item = visible[(start + offset) % visible.Count()];
                if (StartsWithIgnoreCase(item->Text, prefix))
                {
                    SetSelectedItem(item);
                    return true;
                }
            }
            return false;
        }

        /// <summary>滚轮：每次 3 行；无余量时不消费。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>滚动了树返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (MaxOffset() <= 0) { return false; }
            ScrollBy(args.Delta > 0 ? -3 : 3);
            return true;
        }

        /// <summary>渲染：背景与树内容（由子节点绘制），最后叠加滚动条。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (!HasScrollBar()) { return; }
            const Int32 barWidth = ScrollBarWidth < finalRect.Width ? ScrollBarWidth
                                                                   : finalRect.Width;
            context.FillRectangle(
                UiRect(finalRect.X + finalRect.Width - barWidth, finalRect.Y, barWidth,
                       finalRect.Height),
                TrackColor);
            const UiRect thumb = GetThumbRect();
            if (thumb.Width > 0 && thumb.Height > 0)
            {
                context.FillRoundedRectangle(thumb, ThumbColor, 2);
            }
        }

        /// <summary>测量：取所有顶层节点期望宽的最大值，高度为各顶层节点之和。</summary>
        /// <param name="available">父级给出的可用空间。</param>
        /// <returns>内容期望尺寸（含内边距）。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 childWidth =
                (available.Width > Padding.Horizontal()) ? (available.Width - Padding.Horizontal())
                                                         : 0;
            Int32 width = 0;
            Int32 height = 0;
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                items[index]->Measure(UiSize(childWidth, available.Height));
                if (items[index]->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                const UiSize& desired = items[index]->GetDesiredSize();
                if (desired.Width > width)
                {
                    width = desired.Width;
                }
                height += desired.Height;
            }
            contentHeight = height + Padding.Vertical();
            return UiSize(width + Padding.Horizontal(), contentHeight);
        }

        /// <summary>排列：顶层节点自上而下堆叠（带滚动偏移），宽度取父级内容宽。</summary>
        /// <param name="rect">本控件的最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            const Int32 contentX = rect.X + Padding.Left;
            const bool barVisible = ShowScrollBar && contentHeight > rect.Height;
            const Int32 barWidth = barVisible ? ScrollBarWidth : 0;
            const Int32 contentWidth = rect.Width - Padding.Horizontal() - barWidth;
            Int32 cursor = rect.Y + Padding.Top - ScrollOffsetY;
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                TreeViewItem* item = items[index];
                if (item->Visibility == UiVisibility::Collapsed)
                {
                    item->Arrange(UiRect(contentX, cursor, 0, 0));
                    continue;
                }
                const Int32 itemHeight = item->GetDesiredSize().Height;
                item->Arrange(UiRect(contentX, cursor, contentWidth, itemHeight));
                cursor += itemHeight;
            }
        }

        /// <summary>
        /// 键盘导航：Up/Down 在可见节点序列中移动，Left 折叠或跳到父节点，
        /// Right 展开或进入第一个子节点，Home/End 跳到序列首尾，
        /// Enter/Space 切换当前节点展开。
        /// </summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>键位被本控件消费时返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            Collections::List<TreeViewItem*> visible = FlattenVisible();
            if (visible.IsEmpty())
            {
                return UiElement::OnKeyPressed(args);
            }
            const SizeType count = visible.Count();
            Int32 current = -1;
            for (SizeType index = 0; index < count; ++index)
            {
                if (visible[index] == SelectedItem)
                {
                    current = static_cast<Int32>(index);
                    break;
                }
            }
            // type-ahead：可打印字符累积前缀；Backspace 缩短前缀
            if (args.Key == UiKey::None && args.Character >= 0x20 &&
                args.Character <= 0x7E)
            {
                String candidate = TypeAheadBuffer;
                candidate.Append(args.Character);
                if (!FindByPrefix(candidate))
                {
                    candidate = String();
                    candidate.Append(args.Character);
                    if (!FindByPrefix(candidate)) { candidate = String(); }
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
                if (!TypeAheadBuffer.IsEmpty()) { (void)FindByPrefix(TypeAheadBuffer); }
                return true;
            }
            if (args.Key != UiKey::None) { TypeAheadBuffer.Clear(); }
            switch (args.Key)
            {
            case UiKey::Up:
                ApplySelection(visible[(current <= 0) ? 0 : static_cast<SizeType>(current - 1)],
                               args.Modifiers);
                return true;
            case UiKey::Down:
                ApplySelection(visible[(current < 0)
                                           ? 0
                                           : (((current + 1) < static_cast<Int32>(count))
                                                  ? static_cast<SizeType>(current + 1)
                                                  : static_cast<SizeType>(current))],
                               args.Modifiers);
                return true;
            case UiKey::Home:
                ApplySelection(visible[0], args.Modifiers);
                return true;
            case UiKey::End:
                ApplySelection(visible[count - 1], args.Modifiers);
                return true;
            case UiKey::Left:
                if (SelectedItem == nullptr)
                {
                    SetSelectedItem(visible[0]);
                }
                else if (SelectedItem->IsExpanded)
                {
                    SelectedItem->ToggleExpanded();
                }
                else if (SelectedItem->parentItem != nullptr)
                {
                    SetSelectedItem(SelectedItem->parentItem);
                }
                return true;
            case UiKey::Right:
                if (SelectedItem == nullptr)
                {
                    SetSelectedItem(visible[0]);
                }
                else if (!SelectedItem->children.IsEmpty() && !SelectedItem->IsExpanded)
                {
                    SelectedItem->ToggleExpanded();
                    InvalidateMeasure();
                }
                else if (!SelectedItem->children.IsEmpty())
                {
                    SetSelectedItem(
                        static_cast<TreeViewItem*>(SelectedItem->GetChildAt(0)));
                }
                return true;
            case UiKey::Enter:
            case UiKey::Space:
                if (SelectedItem != nullptr)
                {
                    SelectedItem->ToggleExpanded();
                }
                return true;
            default:
                break;
            }
            return UiElement::OnKeyPressed(args);
        }

    private:
        /// <summary>ASCII 大小写不敏感前缀比较。</summary>
        /// <param name="text">标题。</param>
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

        /// <summary>把节点加入显示序列，展开时递归其子节点。</summary>
        /// <param name="item">当前节点。</param>
        /// <param name="output">输出序列。</param>
        static void CollectVisible(TreeViewItem* item, Collections::List<TreeViewItem*>& output)
        {
            if (item == nullptr || item->Visibility == UiVisibility::Collapsed)
            {
                return;
            }
            output.PushBack(item);
            if (!item->IsExpanded)
            {
                return;
            }
            for (SizeType index = 0; index < item->ItemCount(); ++index)
            {
                CollectVisible(item->ItemAt(index), output);
            }
        }

        /// <summary>递归设置整棵子树的展开状态（仅作用于有子节点的节点）。</summary>
        /// <param name="item">子树根。</param>
        /// <param name="expanded">是否展开。</param>
        static void SetExpandedRecursive(TreeViewItem* item, bool expanded)
        {
            if (item == nullptr) { return; }
            if (item->ItemCount() != 0) { item->IsExpanded = expanded; }
            for (SizeType index = 0; index < item->ItemCount(); ++index)
            {
                SetExpandedRecursive(item->ItemAt(index), expanded);
            }
        }

        /// <summary>递归按标题查找（不依赖展开状态）。</summary>
        /// <param name="item">子树根。</param>
        /// <param name="text">标题。</param>
        /// <returns>命中节点；未找到为 nullptr。</returns>
        static TreeViewItem* FindByTextRecursive(TreeViewItem* item, const String& text)
        {
            if (item == nullptr) { return nullptr; }
            if (item->Text == text) { return item; }
            for (SizeType index = 0; index < item->ItemCount(); ++index)
            {
                TreeViewItem* found = FindByTextRecursive(item->ItemAt(index), text);
                if (found != nullptr) { return found; }
            }
            return nullptr;
        }

        /// <summary>取节点所在的顶层下标。</summary>
        /// <param name="item">任意层级的节点。</param>
        /// <returns>顶层下标；不在本树中时返回 -1。</returns>
        [[nodiscard]] Int32 TopLevelIndexOf(const TreeViewItem* item) const
        {
            const TreeViewItem* top = item;
            while (top != nullptr && top->parentItem != nullptr)
            {
                top = top->parentItem;
            }
            const SizeType itemsCount = items.Count();
            for (SizeType index = 0; index < itemsCount; ++index)
            {
                if (items[index] == top)
                {
                    return static_cast<Int32>(index);
                }
            }
            return -1;
        }

        /// <summary>让节点标题行进入视口（必要时滚动）。</summary>
        /// <param name="item">目标节点。</param>
        void EnsureVisible(TreeViewItem* item)
        {
            if (item == nullptr || finalRect.Height <= 0) { return; }
            const UiRect rect = item->GetFinalRect();
            const Int32 titleHeight = item->TitleHeight();
            const Int32 viewTop = finalRect.Y + Padding.Top;
            const Int32 viewBottom = finalRect.Y + finalRect.Height - Padding.Bottom;
            if (rect.Y < viewTop)
            {
                ScrollTo(ScrollOffsetY + rect.Y - viewTop);
            }
            else if (rect.Y + titleHeight > viewBottom)
            {
                ScrollTo(ScrollOffsetY + rect.Y + titleHeight - viewBottom);
            }
        }

        /// <summary>切换选中节点：清旧标记、置新标记、刷新顶层下标并触发回调。</summary>
        /// <param name="item">新的选中节点（不得为 nullptr）。</param>
        void SetSelectedItem(TreeViewItem* item)
        {
            if (item == nullptr)
            {
                return;
            }
            // 单选会替换整个多选集合：先把集合内其它节点的标记清掉
            for (SizeType index = 0; index < selectedItems.Count(); ++index)
            {
                if (selectedItems[index] != item) { selectedItems[index]->IsSelected = false; }
            }
            if (item != SelectedItem)
            {
                if (SelectedItem != nullptr)
                {
                    SelectedItem->IsSelected = false;
                }
                item->IsSelected = true;
                SelectedItem = item;
                SelectedIndex = TopLevelIndexOf(item);
                EnsureVisible(item);
                if (SelectionChanged != nullptr)
                {
                    SelectionChanged(*this, SelectedItem);
                }
            }
            // 单选语义下多选集合恒为「至多一项」，与 SelectedItem 保持同步
            selectedItems.Clear();
            selectedItems.PushBack(item);
            anchorItem = item;
        }

        /// <summary>供节点在点击选中后回写选中记录（<c>TreeViewItem</c> 的友元入口）。</summary>
        /// <param name="item">被点击选中的节点。</param>
        void NotifyItemSelected(TreeViewItem* item) { SetSelectedItem(item); }

        /// <summary>供节点在点击后按修饰键回写选中状态。</summary>
        /// <param name="item">被点击的节点。</param>
        /// <param name="modifiers">点击时的 Ctrl/Shift 组合。</param>
        void NotifyItemSelected(TreeViewItem* item, GuiModifierKeys modifiers)
        {
            ApplySelection(item, modifiers);
        }

        /// <summary>按修饰键分派单选 / 区间 / 切换。</summary>
        /// <param name="item">目标节点。</param>
        /// <param name="modifiers">修饰键组合。</param>
        void ApplySelection(TreeViewItem* item, GuiModifierKeys modifiers)
        {
            if (item == nullptr) { return; }
            if (!AllowMultiSelect || modifiers == GuiModifierKeys::None)
            {
                SetSelectedItem(item);
                return;
            }
            if (HasModifier(modifiers, GuiModifierKeys::Shift)) { SelectRange(item); return; }
            if (HasModifier(modifiers, GuiModifierKeys::Control)) { ToggleItem(item); return; }
            SetSelectedItem(item);
        }

        /// <summary>清空旧集合后把锚点到目标之间的可见节点全部选中。</summary>
        /// <param name="item">区间终点。</param>
        void SelectRange(TreeViewItem* item)
        {
            Collections::List<TreeViewItem*> visible = FlattenVisible();
            const TreeViewItem* anchor = anchorItem != nullptr ? anchorItem : SelectedItem;
            Int32 anchorIndex = -1;
            Int32 targetIndex = -1;
            for (SizeType index = 0; index < visible.Count(); ++index)
            {
                if (visible[index] == anchor) { anchorIndex = static_cast<Int32>(index); }
                if (visible[index] == item) { targetIndex = static_cast<Int32>(index); }
            }
            if (anchorIndex < 0 || targetIndex < 0)
            {
                SetSelectedItem(item);
                return;
            }
            for (SizeType index = 0; index < selectedItems.Count(); ++index)
            {
                selectedItems[index]->IsSelected = false;
            }
            selectedItems.Clear();
            const Int32 first = anchorIndex < targetIndex ? anchorIndex : targetIndex;
            const Int32 last = anchorIndex < targetIndex ? targetIndex : anchorIndex;
            for (Int32 index = first; index <= last; ++index)
            {
                TreeViewItem* entry = visible[static_cast<SizeType>(index)];
                entry->IsSelected = true;
                selectedItems.PushBack(entry);
            }
            SelectedItem = item;
            SelectedIndex = TopLevelIndexOf(item);
            EnsureVisible(item);
            if (SelectionChanged != nullptr) { SelectionChanged(*this, item); }
        }

        /// <summary>切换单个节点的选中状态（Ctrl 点击）。</summary>
        /// <param name="item">目标节点。</param>
        void ToggleItem(TreeViewItem* item)
        {
            if (item->IsSelected)
            {
                item->IsSelected = false;
                for (SizeType index = 0; index < selectedItems.Count(); ++index)
                {
                    if (selectedItems[index] != item) { continue; }
                    selectedItems.RemoveAt(static_cast<Int32>(index));
                    break;
                }
                if (SelectedItem == item)
                {
                    SelectedItem = selectedItems.IsEmpty()
                                       ? nullptr
                                       : selectedItems[selectedItems.Count() - 1];
                    SelectedIndex = SelectedItem != nullptr
                                        ? TopLevelIndexOf(SelectedItem)
                                        : -1;
                }
            }
            else
            {
                item->IsSelected = true;
                selectedItems.PushBack(item);
                SelectedItem = item;
                SelectedIndex = TopLevelIndexOf(item);
                anchorItem = item;
                EnsureVisible(item);
            }
            if (SelectionChanged != nullptr) { SelectionChanged(*this, SelectedItem); }
        }

        /// <summary>顶层节点的非拥有索引（顺序与 <c>children</c> 一致）。</summary>
        Collections::List<TreeViewItem*> items;
        /// <summary>多选集合（单选模式下也同步为 0 或 1 项）。</summary>
        Collections::List<TreeViewItem*> selectedItems;
        /// <summary>Shift 区间选择的锚点。</summary>
        TreeViewItem* anchorItem = nullptr;
        /// <summary>最近一次测量得到的内容总高。</summary>
        Int32 contentHeight = 0;
    };

    // ========================================================================
    //  TreeViewItem 的跨类实现（需要 TreeView 完整定义）
    // ========================================================================

    /// <summary>清除同一父节点下其它节点的选中标记，然后标记自己并上报所属树。</summary>
    inline void TreeViewItem::SelectSelf(GuiModifierKeys modifiers)
    {
        if (Owner != nullptr)
        {
            // 树完整定义在此处已可见：由树统一处理 Ctrl/Shift 多选
            Owner->NotifyItemSelected(this, modifiers);
            return;
        }
        UiElement* siblings = nullptr;
        if (parentItem != nullptr)
        {
            // 父节点是 TreeViewItem：其子元素只可能由 AddItem 加入，故都是 TreeViewItem
            siblings = parentItem;
        }
        else if (Owner != nullptr)
        {
            // 顶层节点：父节点是 TreeView，其子元素同样只由 AddItem 加入
            siblings = GetParent();
        }
        if (siblings != nullptr)
        {
            for (SizeType index = 0; index < siblings->ChildCount(); ++index)
            {
                UiElement* sibling = siblings->GetChildAt(index);
                if (sibling == this)
                {
                    continue;
                }
                static_cast<TreeViewItem*>(sibling)->IsSelected = false;
            }
        }
        IsSelected = true;
        if (Owner != nullptr)
        {
            Owner->NotifyItemSelected(this);
        }
    }

    // ========================================================================
    //  MenuItem —— 菜单项
    // ========================================================================

    /// <summary>
    /// 菜单项：可作菜单栏顶级项、下拉项或上下文菜单项。子菜单放在独立的
    /// <c>Children</c> 列表里（不进入 <c>UiElement</c> 子元素树），因为这些
    /// 项由浮层自绘、不参与父容器布局；析构时由本类逐个释放。
    /// </summary>
    class MenuItem : public UiElement
    {
    public:
        /// <summary>菜单项文本（分隔线时忽略）。</summary>
        String Text;
        /// <summary>是否为分隔线（只画一条横线，不响应点击动作）。</summary>
        bool IsSeparator = false;
        /// <summary>是否在左侧显示勾选标记（配合 <c>IsChecked</c>）。</summary>
        bool IsCheckable = false;
        /// <summary>勾选标记是否点亮。</summary>
        bool IsChecked = false;
        /// <summary>键盘导航高亮（由所在菜单维护）。</summary>
        bool IsHighlighted = false;
        /// <summary>高亮底色。</summary>
        Drawing::Color HighlightColor = Drawing::Color::FromArgb(0xFFD6E6F5u);
        /// <summary>子菜单是否处于展开状态（由所在容器或本项点击切换）。</summary>
        bool IsSubmenuOpen = false;
        /// <summary>作为下拉项时的行高（像素）。</summary>
        Int32 ItemHeight = 18;
        /// <summary>命令回调；无子项的菜单项被点击时触发。</summary>
        Delegate<void(MenuItem&)> Clicked;
        /// <summary>子菜单项（裸指针，本类拥有所有权）。</summary>
        Collections::List<MenuItem*> Children;
        /// <summary>文本与勾选标记的颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>分隔线颜色。</summary>
        Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0xFFC0C0C0u);

        /// <summary>构造一个普通（非分隔、非复选、无子项）菜单项。</summary>
        MenuItem()
        {
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>析构：释放 <c>Children</c> 中的全部子菜单项（递归）。</summary>
        ~MenuItem() override
        {
            for (SizeType index = 0; index < Children.Count(); ++index)
            {
                delete Children[index];
            }
            Children.Clear();
        }

        /// <summary>复制构造被禁用：菜单项持有裸指针子项，浅拷贝会造成重复释放。</summary>
        MenuItem(const MenuItem&) = delete;

        /// <summary>复制赋值被禁用：理由同复制构造。</summary>
        MenuItem& operator=(const MenuItem&) = delete;

        /// <summary>追加子菜单项（所有权移交本项）。</summary>
        /// <param name="item">子菜单项；传入 nullptr 时忽略。</param>
        void AddItem(MenuItem* item)
        {
            if (item == nullptr)
            {
                return;
            }
            Children.PushBack(item);
        }

        /// <summary>子菜单项数量。</summary>
        /// <returns>直接子项个数。</returns>
        [[nodiscard]] SizeType ItemCount() const noexcept { return Children.Count(); }

        /// <summary>按下标取子菜单项。</summary>
        /// <param name="index">子项下标。</param>
        /// <returns>子项指针；越界返回 nullptr。</returns>
        [[nodiscard]] MenuItem* ItemAt(SizeType index) const
        {
            return (index < Children.Count()) ? Children[index] : nullptr;
        }

        /// <summary>是否包含子菜单项（决定是否画右向箭头并切换子菜单）。</summary>
        /// <returns>有子项时返回 true。</returns>
        [[nodiscard]] bool HasChildren() const noexcept { return !Children.IsEmpty(); }

        /// <summary>触发命令回调；未订阅时什么也不做。</summary>
        void Invoke()
        {
            if (Clicked != nullptr)
            {
                Clicked(*this);
            }
        }

        /// <summary>下拉项宽度：左侧 16 像素勾选区 + 文本 + 右侧 10 像素箭头区 + 左右内边距。</summary>
        /// <returns>该菜单项作为下拉项时需要的像素宽度。</returns>
        [[nodiscard]] Int32 MeasureWidth() const noexcept
        {
            return Padding.Horizontal() + 16 + GuiFontMetrics::MeasureWidth(Text.View(), 1) + 10;
        }

        /// <summary>测量：宽度按下拉项规则计算，高度取 <c>ItemHeight</c>。</summary>
        /// <param name="available">父级给出的可用空间（本控件不看它）。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(MeasureWidth(), ItemHeight);
        }

        /// <summary>
        /// 在给定矩形内绘制菜单项内容：分隔线只画横线；普通项按需画勾选标记、
        /// 文本，以及有子项时右侧的右向三角。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="bounds">该项占据的矩形（浮层内绝对坐标）。</param>
        void RenderItem(RenderContext& context, const UiRect& bounds) const
        {
            if (IsSeparator)
            {
                const Int32 lineWidth = (bounds.Width > 8) ? (bounds.Width - 8) : 0;
                if (lineWidth > 0)
                {
                    context.FillHorizontalLine(bounds.X + 4, bounds.Y + bounds.Height / 2,
                                               lineWidth, SeparatorColor);
                }
                return;
            }
            if (IsHighlighted)
            {
                context.FillRectangle(bounds, HighlightColor);
            }
            if (IsCheckable && IsChecked)
            {
                const Int32 checkX = bounds.X + Padding.Left + 2;
                const Int32 checkY = bounds.Y + bounds.Height / 2;
                context.DrawLine(checkX, checkY, checkX + 2, checkY + 3, Foreground);
                context.DrawLine(checkX + 2, checkY + 3, checkX + 7, checkY - 4, Foreground);
            }
            const Int32 textX = bounds.X + Padding.Left + 16;
            const Int32 textY = bounds.Y + (bounds.Height - GuiFontMetrics::MeasureHeight()) / 2;
            context.DrawText(Text.View(), textX, textY, Foreground);
            if (!Children.IsEmpty())
            {
                const Int32 arrowX = bounds.X + bounds.Width - Padding.Right - 8;
                const Int32 arrowY = bounds.Y + (bounds.Height - 8) / 2;
                for (Int32 row = 0; row < 8; ++row)
                {
                    const Int32 steps = (row < 4) ? row : (7 - row);
                    context.FillRectangle(UiRect(arrowX, arrowY + row, steps + 1, 1), Foreground);
                }
            }
        }

        /// <summary>渲染：基类背景/边框 + 按自身矩形绘制菜单项内容。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            RenderItem(context, finalRect);
        }

        /// <summary>按下：分隔线吞掉事件；有子项时切换子菜单，否则触发命令回调。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>左键按下时返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (IsSeparator)
            {
                return true;
            }
            if (!Children.IsEmpty())
            {
                IsSubmenuOpen = !IsSubmenuOpen;
                return true;
            }
            Invoke();
            return true;
        }
    };

    // ========================================================================
    //  MenuBar —— 水平菜单栏
    // ========================================================================

    /// <summary>
    /// 水平菜单栏：顶级项按文本宽 + 左右内边距依次排列；展开时在栏体下方
    /// 自绘一块下拉浮层（不进入子元素布局，避免被父容器裁剪），下拉项的
    /// 命中判断由本控件在 <c>OnMousePressed</c> 里按行计算完成。
    /// </summary>
    class MenuBar : public UiElement
    {
    public:
        /// <summary>当前展开的顶级项下标（-1 = 没有展开）。</summary>
        Int32 OpenIndex = -1;
        /// <summary>键盘导航的顶级高亮（-1 = 无）。</summary>
        Int32 HighlightedIndex = -1;
        /// <summary>展开菜单中键盘高亮的下拉项（-1 = 无）。</summary>
        Int32 DropHighlight = -1;
        /// <summary>顶级项左右各留的内边距（像素）。</summary>
        Int32 ItemPaddingX = 10;
        /// <summary>顶级项与下拉项文本的颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>展开状态下顶级项的底色。</summary>
        Drawing::Color HighlightBackground = Drawing::Color::FromArgb(0xFFCCE8FFu);
        /// <summary>下拉浮层的底色。</summary>
        Drawing::Color DropDownBackground = Drawing::Color::White;
        /// <summary>下拉浮层的边框色。</summary>
        Drawing::Color DropDownBorder = Drawing::Color::FromArgb(0xFF707070u);

        /// <summary>构造一个浅灰底、带 1 像素边框的空菜单栏。</summary>
        MenuBar()
        {
            Background = Drawing::Color::FromArgb(0xFFF0F0F0u);
            BorderBrush = Drawing::Color::FromArgb(0xFF909090u);
            HorizontalAlignment = UiHorizontalAlignment::Stretch;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>析构：释放全部顶级菜单项（其子菜单由 <c>MenuItem</c> 自行释放）。</summary>
        ~MenuBar() override
        {
            for (SizeType index = 0; index < menus.Count(); ++index)
            {
                delete menus[index];
            }
            menus.Clear();
        }

        /// <summary>复制构造被禁用：菜单栏持有裸指针顶级项。</summary>
        MenuBar(const MenuBar&) = delete;

        /// <summary>复制赋值被禁用：理由同复制构造。</summary>
        MenuBar& operator=(const MenuBar&) = delete;

        /// <summary>追加一个顶级菜单（所有权移交本控件）。</summary>
        /// <param name="menu">顶级菜单项；传入 nullptr 时忽略。</param>
        void AddMenu(MenuItem* menu)
        {
            if (menu == nullptr)
            {
                return;
            }
            menus.PushBack(menu);
            InvalidateMeasure();
        }

        /// <summary>顶级菜单数量。</summary>
        /// <returns>顶级项个数。</returns>
        [[nodiscard]] SizeType MenuCount() const noexcept { return menus.Count(); }

        /// <summary>按下标取顶级菜单。</summary>
        /// <param name="index">顶级下标。</param>
        /// <returns>菜单项指针；越界返回 nullptr。</returns>
        [[nodiscard]] MenuItem* MenuAt(SizeType index) const
        {
            return (index < menus.Count()) ? menus[index] : nullptr;
        }

        /// <summary>是否有顶级菜单处于展开状态。</summary>
        /// <returns>OpenIndex 指向有效顶级项时返回 true。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return OpenIndex >= 0 && static_cast<SizeType>(OpenIndex) < menus.Count();
        }

        /// <summary>可聚焦：参与 Tab 导航，并支持方向键/回车/Esc。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>展开指定顶级菜单并清除旧菜单的下拉高亮。</summary>
        /// <param name="index">顶级下标；越界等价于关闭。</param>
        void OpenMenu(Int32 index)
        {
            if (index < 0 || static_cast<SizeType>(index) >= menus.Count())
            {
                Close();
                return;
            }
            ClearDropHighlights();
            OpenIndex = index;
            DropHighlight = -1;
        }

        /// <summary>收起展开菜单并清除下拉高亮。</summary>
        void Close()
        {
            ClearDropHighlights();
            OpenIndex = -1;
            DropHighlight = -1;
        }

        /// <summary>设置展开菜单中的高亮项（分隔线按无高亮处理）。</summary>
        /// <param name="index">下拉项下标。</param>
        void SetDropHighlight(Int32 index)
        {
            if (!IsOpen()) { DropHighlight = -1; return; }
            MenuItem* menu = menus[static_cast<SizeType>(OpenIndex)];
            if (index < 0 || static_cast<SizeType>(index) >= menu->ItemCount() ||
                menu->ItemAt(static_cast<SizeType>(index))->IsSeparator)
            {
                index = -1;
            }
            DropHighlight = index;
            for (SizeType position = 0; position < menu->ItemCount(); ++position)
            {
                menu->ItemAt(position)->IsHighlighted =
                    (static_cast<Int32>(position) == index);
            }
        }

        /// <summary>键盘导航：左右切换顶级，上下移动下拉高亮，回车激活，Esc 收起。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const Int32 count = static_cast<Int32>(menus.Count());
            if (count <= 0) { return UiElement::OnKeyPressed(args); }
            if (args.Key == UiKey::Left || args.Key == UiKey::Right)
            {
                const Int32 step = (args.Key == UiKey::Left) ? -1 : 1;
                if (HighlightedIndex < 0)
                {
                    HighlightedIndex = (step > 0) ? 0 : count - 1;
                }
                else
                {
                    HighlightedIndex = (HighlightedIndex + step) % count;
                    if (HighlightedIndex < 0) { HighlightedIndex += count; }
                }
                if (IsOpen())
                {
                    OpenMenu(HighlightedIndex);
                    HighlightFirstDrop();
                }
                return true;
            }
            if (args.Key == UiKey::Down)
            {
                if (!IsOpen())
                {
                    if (HighlightedIndex < 0) { HighlightedIndex = 0; }
                    OpenMenu(HighlightedIndex);
                    HighlightFirstDrop();
                }
                else
                {
                    MoveDropHighlight(1);
                }
                return true;
            }
            if (args.Key == UiKey::Up)
            {
                if (IsOpen()) { MoveDropHighlight(-1); }
                return true;
            }
            if (args.Key == UiKey::Enter || args.Key == UiKey::Space)
            {
                if (!IsOpen())
                {
                    if (HighlightedIndex < 0) { HighlightedIndex = 0; }
                    OpenMenu(HighlightedIndex);
                    HighlightFirstDrop();
                }
                else
                {
                    MenuItem* menu = menus[static_cast<SizeType>(OpenIndex)];
                    MenuItem* item = (DropHighlight >= 0 &&
                                      static_cast<SizeType>(DropHighlight) < menu->ItemCount())
                                         ? menu->ItemAt(static_cast<SizeType>(DropHighlight))
                                         : nullptr;
                    Close();
                    if (item != nullptr) { item->Invoke(); }
                }
                return true;
            }
            if (args.Key == UiKey::Escape && IsOpen())
            {
                Close();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>当前下拉浮层的矩形（表面坐标）；未展开时返回空矩形。</summary>
        /// <returns>浮层矩形。</returns>
        [[nodiscard]] UiRect GetDropDownRect() const
        {
            if (!IsOpen())
            {
                return UiRect();
            }
            const MenuItem* menu = menus[static_cast<SizeType>(OpenIndex)];
            Int32 width = 0;
            Int32 height = 0;
            for (SizeType index = 0; index < menu->ItemCount(); ++index)
            {
                const MenuItem* item = menu->ItemAt(index);
                const Int32 itemWidth = item->IsSeparator ? SeparatorWidth : item->MeasureWidth();
                if (itemWidth > width)
                {
                    width = itemWidth;
                }
                height += RowHeightOf(item);
            }
            const UiRect top = TopItemRect(static_cast<SizeType>(OpenIndex));
            return UiRect(top.X, top.Y + top.Height, width, height);
        }

        /// <summary>测量：宽度为各顶级项宽度之和，高度为单行栏高。</summary>
        /// <param name="available">父级给出的可用空间（本控件不看它）。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            Int32 width = Padding.Horizontal();
            for (SizeType index = 0; index < menus.Count(); ++index)
            {
                width += GuiFontMetrics::MeasureWidth(menus[index]->Text.View(), 1) + ItemPaddingX * 2;
            }
            return UiSize(width, BarHeight() + Padding.Vertical());
        }

        /// <summary>排列：顶级项自绘，没有子元素需要分配矩形。</summary>
        /// <param name="rect">本控件的最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { (void)rect; }

        /// <summary>
        /// 渲染：先画顶级项（展开项带高亮底色），再按需画下拉浮层——浮层内逐行
        /// 绘制子项，行高与命中判断使用同一套 <c>RowHeightOf</c> 规则。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            for (SizeType index = 0; index < menus.Count(); ++index)
            {
                const UiRect top = TopItemRect(index);
                if ((IsOpen() && static_cast<Int32>(index) == OpenIndex) ||
                    (IsKeyboardFocused && static_cast<Int32>(index) == HighlightedIndex))
                {
                    context.FillRectangle(top, HighlightBackground);
                }
                const Int32 textX = top.X + ItemPaddingX;
                const Int32 textY = top.Y + (top.Height - GuiFontMetrics::MeasureHeight()) / 2;
                context.DrawText(menus[index]->Text.View(), textX, textY, Foreground);
            }
            if (!IsOpen())
            {
                return;
            }
            const MenuItem* menu = menus[static_cast<SizeType>(OpenIndex)];
            const UiRect drop = GetDropDownRect();
            context.FillRectangle(drop, DropDownBackground);
            context.DrawRectangleOutline(drop, DropDownBorder);
            Int32 cursor = drop.Y;
            for (SizeType index = 0; index < menu->ItemCount(); ++index)
            {
                const MenuItem* item = menu->ItemAt(index);
                const Int32 rowHeight = RowHeightOf(item);
                const UiRect row(drop.X, cursor, drop.Width, rowHeight);
                item->RenderItem(context, row);
                cursor += rowHeight;
            }
        }

        /// <summary>
        /// 覆盖基类遍历：下拉浮层伸到栏体下方，因此把裁剪区放宽为「栏体 ∪ 浮层」，
        /// 否则浮层会被自身矩形裁掉；顶级项与浮层都在 <c>OnRender</c> 中绘制完成。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility == UiVisibility::Collapsed)
            {
                return;
            }
            UiRect clipRect = finalRect;
            if (IsOpen())
            {
                const UiRect drop = GetDropDownRect();
                const Int32 left = (drop.X < clipRect.X) ? drop.X : clipRect.X;
                const Int32 top = (drop.Y < clipRect.Y) ? drop.Y : clipRect.Y;
                const Int32 right = ((drop.X + drop.Width) > (clipRect.X + clipRect.Width))
                                        ? (drop.X + drop.Width)
                                        : (clipRect.X + clipRect.Width);
                const Int32 bottom = ((drop.Y + drop.Height) > (clipRect.Y + clipRect.Height))
                                         ? (drop.Y + drop.Height)
                                         : (clipRect.Y + clipRect.Height);
                clipRect = UiRect(left, top, right - left, bottom - top);
            }
            context.PushClip(clipRect);
            if (Visibility == UiVisibility::Visible)
            {
                OnRender(context);
            }
            context.PopClip();
        }

        /// <summary>
        /// 命中测试：栏体内自然命中；展开时浮层覆盖的区域也算命中，这样点击
        /// 落在栏体下方的下拉项上仍能进入本控件的 <c>OnMousePressed</c>。
        /// </summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回本控件，否则返回 nullptr。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (Visibility != UiVisibility::Visible || !IsHitTestVisible)
            {
                return nullptr;
            }
            if (finalRect.Contains(point) || (IsOpen() && GetDropDownRect().Contains(point)))
            {
                return this;
            }
            return nullptr;
        }

        /// <summary>
        /// 按下：先判下拉浮层（项行 → 触发命令或切换子菜单并收起浮层），
        /// 再判顶级项（同一项二次点击收起，换项则切换展开），最后处理栏外点击。
        /// </summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>点击落在栏体或浮层内时返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (IsOpen())
            {
                const UiRect drop = GetDropDownRect();
                if (drop.Contains(args.Position))
                {
                    MenuItem* menu = menus[static_cast<SizeType>(OpenIndex)];
                    Int32 cursor = drop.Y;
                    for (SizeType index = 0; index < menu->ItemCount(); ++index)
                    {
                        MenuItem* item = menu->ItemAt(index);
                        const Int32 rowHeight = RowHeightOf(item);
                        if (args.Position.Y >= cursor && args.Position.Y < cursor + rowHeight)
                        {
                            if (item->IsSeparator)
                            {
                                Close();
                                return true;
                            }
                            if (item->HasChildren())
                            {
                                item->IsSubmenuOpen = !item->IsSubmenuOpen;
                                return true;
                            }
                            Close();
                            item->Invoke();
                            return true;
                        }
                        cursor += rowHeight;
                    }
                    Close();
                    return true;
                }
            }
            for (SizeType index = 0; index < menus.Count(); ++index)
            {
                if (!TopItemRect(index).Contains(args.Position))
                {
                    continue;
                }
                const Int32 target = static_cast<Int32>(index);
                if (OpenIndex == target)
                {
                    Close();
                }
                else
                {
                    OpenMenu(target);
                }
                return true;
            }
            if (IsOpen())
            {
                Close();
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

    private:
        /// <summary>下拉浮层里分隔线使用的固定宽度。</summary>
        static constexpr Int32 SeparatorWidth = 90;
        /// <summary>下拉浮层里分隔线行的固定高度。</summary>
        static constexpr Int32 SeparatorHeight = 7;

        /// <summary>栏体高度（字形高 + 上下各 3 像素留白）。</summary>
        /// <returns>菜单栏单行高度。</returns>
        [[nodiscard]] Int32 BarHeight() const noexcept { return GuiFontMetrics::MeasureHeight() + 6; }

        /// <summary>下拉项行高：分隔线更矮，其余取菜单项自身行高。</summary>
        /// <param name="item">下拉项。</param>
        /// <returns>该项在浮层中占用的像素高度。</returns>
        [[nodiscard]] static Int32 RowHeightOf(const MenuItem* item) noexcept
        {
            return (item->IsSeparator ? SeparatorHeight : item->ItemHeight);
        }

        /// <summary>清除当前展开菜单的下拉高亮。</summary>
        void ClearDropHighlights()
        {
            if (OpenIndex < 0 || static_cast<SizeType>(OpenIndex) >= menus.Count())
            {
                return;
            }
            MenuItem* menu = menus[static_cast<SizeType>(OpenIndex)];
            for (SizeType index = 0; index < menu->ItemCount(); ++index)
            {
                menu->ItemAt(index)->IsHighlighted = false;
            }
            DropHighlight = -1;
        }

        /// <summary>高亮展开菜单中的第一个可选下拉项。</summary>
        void HighlightFirstDrop()
        {
            if (!IsOpen()) { return; }
            MenuItem* menu = menus[static_cast<SizeType>(OpenIndex)];
            for (SizeType index = 0; index < menu->ItemCount(); ++index)
            {
                if (!menu->ItemAt(index)->IsSeparator)
                {
                    SetDropHighlight(static_cast<Int32>(index));
                    return;
                }
            }
            SetDropHighlight(-1);
        }

        /// <summary>按步长循环移动下拉高亮（跳过分隔线）。</summary>
        /// <param name="step">+1 向后，-1 向前。</param>
        void MoveDropHighlight(Int32 step)
        {
            if (!IsOpen()) { return; }
            MenuItem* menu = menus[static_cast<SizeType>(OpenIndex)];
            const Int32 count = static_cast<Int32>(menu->ItemCount());
            if (count <= 0) { return; }
            Int32 start = DropHighlight;
            if (start < 0) { start = (step > 0) ? -1 : 0; }
            for (Int32 attempt = 1; attempt <= count; ++attempt)
            {
                Int32 candidate = (start + step * attempt) % count;
                if (candidate < 0) { candidate += count; }
                if (!menu->ItemAt(static_cast<SizeType>(candidate))->IsSeparator)
                {
                    SetDropHighlight(candidate);
                    return;
                }
            }
        }

        /// <summary>计算某个顶级项在栏体内的矩形（按累计文本宽 + 内边距定位）。</summary>
        /// <param name="index">顶级下标。</param>
        /// <returns>顶级项矩形；越界时宽度为 0。</returns>
        [[nodiscard]] UiRect TopItemRect(SizeType index) const
        {
            Int32 x = finalRect.X + Padding.Left;
            for (SizeType cursor = 0; cursor < index && cursor < menus.Count(); ++cursor)
            {
                x += GuiFontMetrics::MeasureWidth(menus[cursor]->Text.View(), 1) + ItemPaddingX * 2;
            }
            const Int32 width =
                (index < menus.Count())
                    ? (GuiFontMetrics::MeasureWidth(menus[index]->Text.View(), 1) + ItemPaddingX * 2)
                    : 0;
            return UiRect(x, finalRect.Y + Padding.Top, width, BarHeight());
        }

        /// <summary>顶级菜单项（裸指针，本控件拥有所有权）。</summary>
        Collections::List<MenuItem*> menus;
    };

    // ========================================================================
    //  ContextMenu —— 上下文菜单
    // ========================================================================

    /// <summary>
    /// 上下文菜单浮层：<c>ShowAt</c> 决定出现位置并直接写好自身最终矩形；
    /// 展开时在右侧与下方各多画 2 像素阴影，点击面板外即关闭。因为它是浮层
    /// 而非布局元素，建议作为根元素或独立元素使用，不要交给父容器排列。
    /// </summary>
    class ContextMenu : public UiElement
    {
    public:
        /// <summary>每个菜单项的行高（像素）。</summary>
        Int32 ItemHeight = 18;
        /// <summary>键盘导航当前高亮项（-1 = 无）。</summary>
        Int32 HighlightIndex = -1;
        /// <summary>关闭回调（内部调用 <c>Close</c> 时触发，参数为本菜单）。</summary>
        Delegate<void(ContextMenu&)> Closed;
        /// <summary>面板阴影颜色（右侧与下方各铺 2 像素）。</summary>
        Drawing::Color ShadowColor = Drawing::Color::FromArgb(0xFF404040u);

        /// <summary>构造一个白底、灰边、未展开的上下文菜单。</summary>
        ContextMenu()
        {
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF707070u);
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>析构：释放全部菜单项（子菜单由 <c>MenuItem</c> 递归释放）。</summary>
        ~ContextMenu() override
        {
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                delete items[index];
            }
            items.Clear();
        }

        /// <summary>复制构造被禁用：上下文菜单持有裸指针菜单项。</summary>
        ContextMenu(const ContextMenu&) = delete;

        /// <summary>复制赋值被禁用：理由同复制构造。</summary>
        ContextMenu& operator=(const ContextMenu&) = delete;

        /// <summary>追加一个菜单项（所有权移交本控件），并同步其行高。</summary>
        /// <param name="item">菜单项；传入 nullptr 时忽略。</param>
        void AddItem(MenuItem* item)
        {
            if (item == nullptr)
            {
                return;
            }
            item->ItemHeight = ItemHeight;
            items.PushBack(item);
        }

        /// <summary>菜单项数量。</summary>
        /// <returns>直接菜单项个数。</returns>
        [[nodiscard]] SizeType ItemCount() const noexcept { return items.Count(); }

        /// <summary>按下标取菜单项。</summary>
        /// <param name="index">菜单项下标。</param>
        /// <returns>菜单项指针；越界返回 nullptr。</returns>
        [[nodiscard]] MenuItem* ItemAt(SizeType index) const
        {
            return (index < items.Count()) ? items[index] : nullptr;
        }

        /// <summary>在指定表面坐标展开菜单：面板左上角对齐该点，尺寸按项计算。</summary>
        /// <param name="position">展开位置（表面坐标）。</param>
        void ShowAt(const UiPoint& position)
        {
            isOpen = true;
            finalRect = ComputePanelRect(position);
            layoutDirty = false;
            HighlightFirst();
        }

        /// <summary>可聚焦：展开后可用方向键/回车选择，Esc 关闭。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>设置高亮项（分隔线与越界按“无高亮”处理）。</summary>
        /// <param name="index">菜单项下标。</param>
        void SetHighlight(Int32 index)
        {
            if (index < 0 || static_cast<SizeType>(index) >= items.Count() ||
                items[static_cast<SizeType>(index)]->IsSeparator)
            {
                index = -1;
            }
            HighlightIndex = index;
            for (SizeType position = 0; position < items.Count(); ++position)
            {
                items[position]->IsHighlighted = (static_cast<Int32>(position) == index);
            }
        }

        /// <summary>键盘：上下/Home/End 移动高亮，回车/空格激活，Esc 关闭。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!isOpen || !IsEnabled) { return false; }
            if (args.Key == UiKey::Up)
            {
                MoveHighlight(-1);
                return true;
            }
            if (args.Key == UiKey::Down)
            {
                MoveHighlight(1);
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                HighlightFirst();
                return true;
            }
            if (args.Key == UiKey::End)
            {
                HighlightLast();
                return true;
            }
            if (args.Key == UiKey::Enter || args.Key == UiKey::Space)
            {
                MenuItem* item = (HighlightIndex >= 0 &&
                                  static_cast<SizeType>(HighlightIndex) < items.Count())
                                     ? items[static_cast<SizeType>(HighlightIndex)]
                                     : nullptr;
                Close();
                if (item != nullptr)
                {
                    item->Invoke();
                }
                return true;
            }
            if (args.Key == UiKey::Escape)
            {
                Close();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>收起菜单；已收起时不做任何事，也不重复触发 <c>Closed</c>。</summary>
        void Close()
        {
            if (!isOpen)
            {
                return;
            }
            isOpen = false;
            SetHighlight(-1);
            if (Closed != nullptr)
            {
                Closed(*this);
            }
        }

        /// <summary>菜单是否处于展开状态。</summary>
        /// <returns>展开时返回 true。</returns>
        [[nodiscard]] bool IsOpen() const noexcept { return isOpen; }

        /// <summary>当前面板矩形（表面坐标）；未展开时为最后一次展开时的矩形。</summary>
        /// <returns>面板矩形。</returns>
        [[nodiscard]] UiRect GetPanelRect() const noexcept { return finalRect; }

        /// <summary>测量：宽度取最宽项，高度为各项行高之和。</summary>
        /// <param name="available">父级给出的可用空间（本控件不看它）。</param>
        /// <returns>面板内容尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const UiRect panel = ComputePanelRect(UiPoint(0, 0));
            return UiSize(panel.Width, panel.Height);
        }

        /// <summary>绘制阴影 + 面板 + 全部菜单项；未展开时完全不出图。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            Int32 cursor = finalRect.Y;
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                const MenuItem* item = items[index];
                const Int32 rowHeight = RowHeightOf(item);
                item->RenderItem(context, UiRect(finalRect.X, cursor, finalRect.Width, rowHeight));
                cursor += rowHeight;
            }
        }

        /// <summary>
        /// 覆盖基类遍历：未展开时不出图；展开时把裁剪区放宽到含阴影的范围，
        /// 先铺阴影再走正常的面板绘制，避免 2 像素阴影被自身矩形裁掉。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (!isOpen || Visibility == UiVisibility::Collapsed)
            {
                return;
            }
            const UiRect clipRect(finalRect.X, finalRect.Y, finalRect.Width + ShadowSize,
                                  finalRect.Height + ShadowSize);
            context.PushClip(clipRect);
            if (Visibility == UiVisibility::Visible)
            {
                const UiRect shadow(finalRect.X + ShadowSize, finalRect.Y + ShadowSize,
                                    finalRect.Width, finalRect.Height);
                context.FillRectangle(shadow, ShadowColor);
                OnRender(context);
            }
            context.PopClip();
        }

        /// <summary>
        /// 按下：面板外关闭并放行事件；面板内命中项则先收起再触发命令，
        /// 落在内边距/分隔线等非项区域只吞掉事件。
        /// </summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>点在面板内返回 true；点在面板外返回 false。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!isOpen)
            {
                return false;
            }
            if (!finalRect.Contains(args.Position))
            {
                Close();
                return false;
            }
            Int32 cursor = finalRect.Y;
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                MenuItem* item = items[index];
                const Int32 rowHeight = RowHeightOf(item);
                if (args.Position.Y >= cursor && args.Position.Y < cursor + rowHeight)
                {
                    if (item->IsSeparator)
                    {
                        return true;
                    }
                    Close();
                    item->Invoke();
                    return true;
                }
                cursor += rowHeight;
            }
            return true;
        }

    private:
        /// <summary>阴影宽度（右侧与下方各 2 像素）。</summary>
        static constexpr Int32 ShadowSize = 2;
        /// <summary>面板最小宽度，避免只有单字菜单时过窄。</summary>
        static constexpr Int32 MinPanelWidth = 60;
        /// <summary>面板里分隔线行的固定高度。</summary>
        static constexpr Int32 SeparatorHeight = 7;

        /// <summary>计算面板矩形：宽度取最宽项（不低于最小宽度），高度为各项之和。</summary>
        /// <param name="position">面板左上角位置。</param>
        /// <returns>面板矩形。</returns>
        [[nodiscard]] UiRect ComputePanelRect(const UiPoint& position) const
        {
            Int32 width = MinPanelWidth;
            Int32 height = 0;
            const SizeType itemsCount = items.Count();
            for (SizeType index = 0; index < itemsCount; ++index)
            {
                const MenuItem* item = items[index];
                if (!item->IsSeparator && item->MeasureWidth() > width)
                {
                    width = item->MeasureWidth();
                }
                height += RowHeightOf(item);
            }
            return UiRect(position.X, position.Y, width, height);
        }

        /// <summary>行高：分隔线更矮，其余取面板的 <c>ItemHeight</c>。</summary>
        /// <param name="item">菜单项。</param>
        /// <returns>该项占用的像素高度。</returns>
        [[nodiscard]] Int32 RowHeightOf(const MenuItem* item) const noexcept
        {
            return (item->IsSeparator ? SeparatorHeight : ItemHeight);
        }

        /// <summary>按步长循环移动高亮（跳过分隔线）。</summary>
        /// <param name="step">+1 向后，-1 向前。</param>
        void MoveHighlight(Int32 step)
        {
            const Int32 count = static_cast<Int32>(items.Count());
            if (count <= 0) { return; }
            Int32 start = HighlightIndex;
            if (start < 0) { start = (step > 0) ? -1 : 0; }
            for (Int32 attempt = 1; attempt <= count; ++attempt)
            {
                Int32 candidate = (start + step * attempt) % count;
                if (candidate < 0) { candidate += count; }
                if (!items[static_cast<SizeType>(candidate)]->IsSeparator)
                {
                    SetHighlight(candidate);
                    return;
                }
            }
        }

        /// <summary>高亮第一个可选菜单项。</summary>
        void HighlightFirst()
        {
            for (SizeType position = 0; position < items.Count(); ++position)
            {
                if (!items[position]->IsSeparator)
                {
                    SetHighlight(static_cast<Int32>(position));
                    return;
                }
            }
            SetHighlight(-1);
        }

        /// <summary>高亮最后一个可选菜单项。</summary>
        void HighlightLast()
        {
            for (SizeType position = items.Count(); position > 0; --position)
            {
                if (!items[position - 1]->IsSeparator)
                {
                    SetHighlight(static_cast<Int32>(position - 1));
                    return;
                }
            }
            SetHighlight(-1);
        }

        /// <summary>菜单项（裸指针，本控件拥有所有权）。</summary>
        Collections::List<MenuItem*> items;
        /// <summary>是否处于展开状态。</summary>
        bool isOpen = false;
    };

    // ========================================================================
    //  StatusBarItem —— 状态栏分格
    // ========================================================================

    /// <summary>状态栏中的一个分格：一段文本，可自动测宽或固定宽度。</summary>
    class StatusBarItem : public UiElement
    {
    public:
        /// <summary>分格文本。</summary>
        String Text;
        /// <summary>固定宽度（像素）；-1 表示按文本宽 + 内边距自动计算。</summary>
        Int32 Width = -1;
        /// <summary>文本颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);

        /// <summary>构造一个左右各 4 像素内边距、默认自动宽度的分格。</summary>
        StatusBarItem()
        {
            Padding = UiThickness(4, 0, 4, 0);
            HorizontalAlignment = UiHorizontalAlignment::Left;
            VerticalAlignment = UiVerticalAlignment::Center;
        }

        /// <summary>测量：固定宽优先，否则文本宽 + 左右内边距；高度按字形高。</summary>
        /// <param name="available">父级给出的可用空间（本控件不看它）。</param>
        /// <returns>内容期望尺寸。</returns>
        /// <summary>主题前景色。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 width = (Width >= 0)
                                    ? Width
                                    : (GuiFontMetrics::MeasureWidth(Text.View(), 1) + Padding.Horizontal());
            return UiSize(width, GuiFontMetrics::MeasureHeight() + Padding.Vertical());
        }

        /// <summary>渲染：在分格矩形内垂直居中绘制文本。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textY =
                finalRect.Y + (finalRect.Height - GuiFontMetrics::MeasureHeight()) / 2;
            context.DrawText(Text.View(), finalRect.X + Padding.Left, textY, Foreground);
        }
    };

    // ========================================================================
    //  StatusBar —— 状态栏
    // ========================================================================

    /// <summary>
    /// 底部状态栏：分格从左到右排列、垂直居中，右端保留 4 像素内边距；
    /// 自身画浅色背景与一条上边框线。分格是真正的 <c>UiElement</c> 子元素，
    /// 由基类负责绘制与释放。
    /// </summary>
    class StatusBar : public UiElement
    {
    public:
        /// <summary>相邻分格之间的水平间距（像素）。</summary>
        Int32 ItemSpacing = 12;
        /// <summary>状态栏总高度（像素）。</summary>
        Int32 Height = 16;
        /// <summary>上边框线颜色。</summary>
        Drawing::Color TopLineColor = Drawing::Color::FromArgb(0xFF909090u);

        /// <summary>构造一个浅灰底、贴底对齐的状态栏。</summary>
        StatusBar()
        {
            Background = Drawing::Color::FromArgb(0xFFF0F0F0u);
            BorderThickness = 0;
            HorizontalAlignment = UiHorizontalAlignment::Stretch;
            VerticalAlignment = UiVerticalAlignment::Bottom;
        }

        /// <summary>追加一个分格（所有权移交本控件）。</summary>
        /// <param name="item">分格；传入 nullptr 时忽略。</param>
        void AddItem(StatusBarItem* item) { AddChild(item); }

        /// <summary>分格数量。</summary>
        /// <returns>子元素个数。</returns>
        [[nodiscard]] SizeType ItemCount() const noexcept { return ChildCount(); }

        /// <summary>按下标取分格。</summary>
        /// <param name="index">分格下标。</param>
        /// <returns>分格指针；越界返回 nullptr。</returns>
        [[nodiscard]] StatusBarItem* ItemAt(SizeType index) const
        {
            return (index < ChildCount()) ? static_cast<StatusBarItem*>(GetChildAt(index)) : nullptr;
        }

        /// <summary>测量：分格宽度之和（含间距）+ 内边距 + 右端 4 像素；高度取 <c>Height</c>。</summary>
        /// <param name="available">父级给出的可用空间。</param>
        /// <returns>内容期望尺寸。</returns>
        /// <summary>主题表面色（底色与分隔线）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color&) override
        {
            Background = surface;
            BorderBrush = border;
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = Padding.Horizontal() + RightInset;
            bool first = true;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    continue;
                }
                child->Measure(UiSize(available.Width, Height));
                width += child->GetDesiredSize().Width + (first ? 0 : ItemSpacing);
                first = false;
            }
            return UiSize(width, Height);
        }

        /// <summary>排列：分格自左向右依次放置并垂直居中，最右一格不越过右端 4 像素内边距。</summary>
        /// <param name="rect">本控件的最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            const Int32 limit = rect.X + rect.Width - Padding.Right - RightInset;
            Int32 cursor = rect.X + Padding.Left;
            for (SizeType index = 0; index < children.Count(); ++index)
            {
                UiElement* child = children[index].Get();
                if (child->Visibility == UiVisibility::Collapsed)
                {
                    child->Arrange(UiRect(cursor, rect.Y, 0, 0));
                    continue;
                }
                const UiSize& desired = child->GetDesiredSize();
                const Int32 itemWidth = desired.Width;
                const Int32 itemHeight = (desired.Height < rect.Height) ? desired.Height : rect.Height;
                const Int32 itemY = rect.Y + (rect.Height - itemHeight) / 2;
                child->Arrange(UiRect(cursor, itemY, itemWidth, itemHeight));
                cursor += itemWidth + ItemSpacing;
                if (cursor > limit)
                {
                    cursor = limit;
                }
            }
        }

        /// <summary>渲染：背景 + 顶部一条 1 像素横线（分格由基类随后绘制）。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (finalRect.Width > 0 && finalRect.Height > 0)
            {
                context.FillHorizontalLine(finalRect.X, finalRect.Y, finalRect.Width, TopLineColor);
            }
        }

    private:
        /// <summary>右端保留的额外内边距（与 <c>Padding.Right</c> 叠加）。</summary>
        static constexpr Int32 RightInset = 4;
    };

    // ========================================================================
    //  ListViewColumn / ListView —— 明细表
    // ========================================================================

    /// <summary>明细表的一列定义：表头文本与固定列宽。</summary>
    struct ListViewColumn
    {
        /// <summary>表头文本。</summary>
        String Header;
        /// <summary>列宽（像素）。</summary>
        Int32 Width = 80;
    };

    /// <summary>
    /// 明细表：固定列表头 + 等行高的数据行。行数据是字符串网格（每行按列数
    /// 取单元格），渲染时按列宽裁剪并在超宽时补 "..."；选中行整行高亮，偶数
    /// 数据行使用交替底色。控件不创建子元素，全部内容自绘。支持键盘导航：
    /// 上下移动、Home/End、PageUp/PageDown 与 Esc 清除选中。
    /// </summary>
    class ListView : public UiElement
    {
    public:
        /// <summary>行数据：外层为行，内层为单元格文本（长度可小于列数）。</summary>
        Collections::List<Collections::List<String>> rows;
        /// <summary>当前选中行下标（-1 = 无选中）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>数据行高度（像素）。</summary>
        Int32 RowHeight = 16;
        /// <summary>表头高度（像素）。</summary>
        Int32 HeaderHeight = 18;
        /// <summary>选中行变化回调（参数 = 本控件与新下标，-1 = 取消选中）。</summary>
        Delegate<void(ListView&, Int32)> SelectionChanged;
        /// <summary>表头点击回调（参数 = 本控件与被点击的列下标）。</summary>
        Delegate<void(ListView&, Int32)> HeaderClicked;
        /// <summary>单元格与表头文本颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>表头背景色。</summary>
        Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFE8E8E8u);
        /// <summary>奇数数据行的交替底色。</summary>
        Drawing::Color AlternateRowBackground = Drawing::Color::FromArgb(0xFFF7F7F7u);
        /// <summary>选中行的高亮底色。</summary>
        Drawing::Color SelectionColor = Drawing::Color::FromArgb(0xFFCCE8FFu);
        /// <summary>列分隔线与表头下边线的颜色。</summary>
        Drawing::Color GridLineColor = Drawing::Color::FromArgb(0xFFC8C8C8u);
        /// <summary>当前排序列（-1 = 未排序）。</summary>
        Int32 SortColumn = -1;
        /// <summary>当前排序方向（true = 升序）。</summary>
        bool SortAscending = true;

        /// <summary>构造一个白底、灰边、无列无行的明细表。</summary>
        ListView()
        {
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF909090u);
            HorizontalAlignment = UiHorizontalAlignment::Stretch;
            VerticalAlignment = UiVerticalAlignment::Top;
        }

        /// <summary>追加一列（列宽决定该列所有单元格的可用宽度）。</summary>
        /// <param name="column">列定义（拷贝保存）。</param>
        void AddColumn(const ListViewColumn& column)
        {
            columns.PushBack(column);
            InvalidateMeasure();
        }

        /// <summary>追加一行数据（单元格按列顺序对应）。</summary>
        /// <param name="cells">该行的单元格文本（拷贝保存）。</param>
        void AddRow(const Collections::List<String>& cells)
        {
            rows.PushBack(cells);
            InvalidateMeasure();
        }

        /// <summary>列数。</summary>
        /// <returns>已添加的列定义个数。</returns>
        [[nodiscard]] SizeType ColumnCount() const noexcept { return columns.Count(); }

        /// <summary>行数。</summary>
        /// <returns>已添加的数据行个数。</returns>
        [[nodiscard]] SizeType RowCount() const noexcept { return rows.Count(); }

        /// <summary>按下标取列定义。</summary>
        /// <param name="index">列下标。</param>
        /// <returns>列定义指针；越界返回 nullptr。</returns>
        [[nodiscard]] const ListViewColumn* ColumnAt(SizeType index) const
        {
            return (index < columns.Count()) ? &columns[index] : nullptr;
        }

        /// <summary>按列排序（数值优先，其次字典序）；无效列取消排序状态。</summary>
        /// <param name="column">列下标；负数表示取消排序。</param>
        /// <param name="ascending">是否升序。</param>
        void SortByColumn(Int32 column, bool ascending)
        {
            if (column < 0 || static_cast<SizeType>(column) >= columns.Count())
            {
                SortColumn = -1;
                SortAscending = true;
                return;
            }
            SortColumn = column;
            SortAscending = ascending;
            const SizeType key = static_cast<SizeType>(column);
            std::stable_sort(rows.begin(), rows.end(),
                             [key, ascending](const Collections::List<String>& a,
                                              const Collections::List<String>& b)
                             {
                                 const String left = CellAt(a, key);
                                 const String right = CellAt(b, key);
                                 return ascending ? CellLess(left, right)
                                                  : CellLess(right, left);
                             });
            SelectedIndex = -1;
            InvalidateVisual();
        }

        /// <summary>取一行中指定列的单元格（缺失为空串）。</summary>
        /// <param name="cells">行。</param>
        /// <param name="column">列下标。</param>
        /// <returns>单元格文本。</returns>
        [[nodiscard]] static String CellAt(const Collections::List<String>& cells,
                                           SizeType column)
        {
            return column < cells.Count() ? cells[column] : String();
        }

        /// <summary>单元格比较：两侧都是数值时按数值，否则按字典序。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>左值更小返回 true。</returns>
        [[nodiscard]] static bool CellLess(const String& left, const String& right)
        {
            Float64 leftNumber = 0.0;
            Float64 rightNumber = 0.0;
            if (TryParseNumber(left, leftNumber) && TryParseNumber(right, rightNumber))
            {
                return leftNumber < rightNumber;
            }
            return left < right;
        }

        /// <summary>整串解析为浮点数（前后不允许残留字符）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool TryParseNumber(const String& text, Float64& value)
        {
            if (text.IsEmpty()) { return false; }
            char* end = nullptr;
            const Float64 parsed = std::strtod(text.CStr(), &end);
            if (end != text.CStr() + text.Length()) { return false; }
            value = parsed;
            return true;
        }

        /// <summary>可聚焦：参与 Tab 导航与方向键选择。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>一页可显示的数据行数（按当前高度与表头计算，至少 1）。</summary>
        /// <returns>PageUp/PageDown 的步长。</returns>
        [[nodiscard]] Int32 PageRows() const noexcept
        {
            const Int32 viewport = finalRect.Height - HeaderHeight - Padding.Vertical();
            const Int32 rowHeight = (RowHeight > 0) ? RowHeight : 1;
            const Int32 page = viewport / rowHeight;
            return page > 1 ? page : 1;
        }

        /// <summary>选中指定行（越界钳制；无数据行时清除选中）。</summary>
        /// <param name="index">行下标。</param>
        /// <returns>选中发生变化返回 true；同一行重复选中不回调。</returns>
        bool SelectRow(Int32 index)
        {
            if (rows.Count() == 0) { return ClearSelection(); }
            Int32 target = index;
            if (target < 0) { target = 0; }
            if (static_cast<SizeType>(target) >= rows.Count())
            {
                target = static_cast<Int32>(rows.Count()) - 1;
            }
            if (target == SelectedIndex) { return false; }
            SelectedIndex = target;
            InvalidateVisual();
            if (SelectionChanged != nullptr) { SelectionChanged(*this, target); }
            return true;
        }

        /// <summary>清除选中（-1）；已有选中时回调一次。</summary>
        /// <returns>选中发生变化返回 true。</returns>
        bool ClearSelection()
        {
            if (SelectedIndex == -1) { return false; }
            SelectedIndex = -1;
            InvalidateVisual();
            if (SelectionChanged != nullptr) { SelectionChanged(*this, -1); }
            return true;
        }

        /// <summary>
        /// 键盘：上下移动、Home/End 首末行、PageUp/PageDown 翻页、Esc 清除选中。
        /// 未选中时按下键选第一行、按上键选最后一行。
        /// </summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const Int32 last = static_cast<Int32>(rows.Count()) - 1;
            switch (args.Key)
            {
                case UiKey::Down:
                    if (rows.Count() == 0) { return true; }
                    (void)SelectRow(SelectedIndex < 0 ? 0 : SelectedIndex + 1);
                    return true;
                case UiKey::Up:
                    if (rows.Count() == 0) { return true; }
                    (void)SelectRow(SelectedIndex < 0 ? last : SelectedIndex - 1);
                    return true;
                case UiKey::Home:
                    if (rows.Count() == 0) { return true; }
                    (void)SelectRow(0);
                    return true;
                case UiKey::End:
                    if (rows.Count() == 0) { return true; }
                    (void)SelectRow(last);
                    return true;
                case UiKey::PageDown:
                    if (rows.Count() == 0) { return true; }
                    (void)SelectRow(SelectedIndex < 0 ? 0
                                                      : SelectedIndex + PageRows());
                    return true;
                case UiKey::PageUp:
                    if (rows.Count() == 0) { return true; }
                    (void)SelectRow(SelectedIndex < 0 ? 0
                                                      : SelectedIndex - PageRows());
                    return true;
                case UiKey::Escape:
                    (void)ClearSelection();
                    return true;
                default:
                    return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>测量：宽度为各列宽之和，高度为表头 + 全部数据行。</summary>
        /// <param name="available">父级给出的可用空间（本控件只看宽度上限）。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            Int32 width = 0;
            for (SizeType index = 0; index < columns.Count(); ++index)
            {
                width += columns[index].Width;
            }
            const Int32 height =
                HeaderHeight + static_cast<Int32>(rows.Count()) * RowHeight;
            return UiSize(width + Padding.Horizontal(), height + Padding.Vertical());
        }

        /// <summary>排列：全部内容自绘，没有子元素需要分配矩形。</summary>
        /// <param name="rect">本控件的最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { (void)rect; }

        /// <summary>
        /// 渲染：表头（背景 + 竖分隔线 + 文本）、数据行（交替底色 / 选中高亮 +
        /// 按列裁剪的文本），最后补一条表头下边线与各列竖线。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 left = finalRect.X + Padding.Left;
            const Int32 top = finalRect.Y + Padding.Top;
            Int32 totalWidth = 0;
            for (SizeType index = 0; index < columns.Count(); ++index)
            {
                totalWidth += columns[index].Width;
            }
            if (totalWidth <= 0)
            {
                return;
            }
            const UiRect header(left, top, totalWidth, HeaderHeight);
            context.FillRectangle(header, HeaderBackground);
            Int32 columnX = left;
            for (SizeType index = 0; index < columns.Count(); ++index)
            {
                const ListViewColumn& column = columns[index];
                context.DrawText(FitText(column.Header, column.Width - 8).View(), columnX + 4,
                                 top + (HeaderHeight - GuiFontMetrics::MeasureHeight()) / 2, Foreground);
                if (static_cast<Int32>(index) == SortColumn)
                {
                    const Int32 arrowX = columnX + column.Width - 8;
                    const Int32 arrowY = top + HeaderHeight / 2;
                    UiPoint points[3];
                    if (SortAscending)
                    {
                        points[0] = UiPoint(arrowX - 3, arrowY + 2);
                        points[1] = UiPoint(arrowX + 3, arrowY + 2);
                        points[2] = UiPoint(arrowX, arrowY - 3);
                    }
                    else
                    {
                        points[0] = UiPoint(arrowX - 3, arrowY - 2);
                        points[1] = UiPoint(arrowX + 3, arrowY - 2);
                        points[2] = UiPoint(arrowX, arrowY + 3);
                    }
                    context.FillPolygon(points, 3, Foreground);
                }
                if (index + 1 < columns.Count())
                {
                    context.FillRectangle(UiRect(columnX + column.Width - 1, top, 1, HeaderHeight),
                                          GridLineColor);
                }
                columnX += column.Width;
            }
            context.FillHorizontalLine(left, top + HeaderHeight - 1, totalWidth, GridLineColor);
            const Int32 rowsTop = top + HeaderHeight;
            for (SizeType rowIndex = 0; rowIndex < rows.Count(); ++rowIndex)
            {
                const UiRect rowRect(left, rowsTop + static_cast<Int32>(rowIndex) * RowHeight,
                                     totalWidth, RowHeight);
                if (static_cast<Int32>(rowIndex) == SelectedIndex)
                {
                    context.FillRectangle(rowRect, SelectionColor);
                }
                else if (rowIndex % 2 == 1)
                {
                    context.FillRectangle(rowRect, AlternateRowBackground);
                }
                const Collections::List<String>& cells = rows[rowIndex];
                Int32 cellX = left;
                const Int32 textY = rowRect.Y + (RowHeight - GuiFontMetrics::MeasureHeight()) / 2;
                for (SizeType columnIndex = 0; columnIndex < columns.Count(); ++columnIndex)
                {
                    const Int32 columnWidth = columns[columnIndex].Width;
                    if (columnIndex < cells.Count())
                    {
                        context.DrawText(FitText(cells[columnIndex], columnWidth - 8).View(),
                                         cellX + 4, textY, Foreground);
                    }
                    if (columnIndex + 1 < columns.Count())
                    {
                        context.FillRectangle(UiRect(cellX + columnWidth - 1, rowRect.Y, 1, RowHeight),
                                              GridLineColor);
                    }
                    cellX += columnWidth;
                }
            }
        }

        /// <summary>
        /// 按下：点表头按列触发 <c>HeaderClicked</c>；点数据行选中该行并触发
        /// <c>SelectionChanged</c>；点行区之外则取消选中。
        /// </summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>左键按下时返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            const Int32 left = finalRect.X + Padding.Left;
            const Int32 top = finalRect.Y + Padding.Top;
            if (args.Position.Y >= top && args.Position.Y < top + HeaderHeight)
            {
                Int32 columnX = left;
                for (SizeType index = 0; index < columns.Count(); ++index)
                {
                    if (args.Position.X >= columnX &&
                        args.Position.X < columnX + columns[index].Width)
                    {
                        const Int32 column = static_cast<Int32>(index);
                        if (HeaderClicked != nullptr)
                        {
                            HeaderClicked(*this, column);
                        }
                        const bool ascending =
                            (SortColumn == column) ? !SortAscending : true;
                        SortByColumn(column, ascending);
                        return true;
                    }
                    columnX += columns[index].Width;
                }
                return true;
            }
            const Int32 rowsTop = top + HeaderHeight;
            const Int32 rowHeight = (RowHeight > 0) ? RowHeight : 1;
            const Int32 row = (args.Position.Y - rowsTop) / rowHeight;
            if (row >= 0 && static_cast<SizeType>(row) < rows.Count())
            {
                (void)SelectRow(row);
                return true;
            }
            (void)ClearSelection();
            return true;
        }

    private:
        /// <summary>把文本裁剪到给定像素宽度：超宽时保留前缀并补 "..."。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="maxWidth">可用宽度（像素）。</param>
        /// <returns>可完整绘制的文本。</returns>
        [[nodiscard]] static String FitText(const String& text, Int32 maxWidth)
        {
            if (maxWidth <= 0)
            {
                return String();
            }
            if (GuiFontMetrics::MeasureWidth(text.View(), 1) <= maxWidth)
            {
                return text;
            }
            const Int32 ellipsisWidth = GuiFontMetrics::MeasureWidth(StringView("..."), 1);
            Int32 characters = (maxWidth - ellipsisWidth) / GuiFont::Advance;
            if (characters < 0)
            {
                characters = 0;
            }
            String result;
            result.Append(text.View().SubView(0, static_cast<SizeType>(characters)));
            result.Append(StringView("..."));
            return result;
        }

        /// <summary>列定义（顺序即显示顺序）。</summary>
        Collections::List<ListViewColumn> columns;
    };

}  // namespace ASL::Gui

#endif  // ASL_GUI_NAVIGATION_BODY
