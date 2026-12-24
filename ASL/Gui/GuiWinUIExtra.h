// ============================================================================
//  ASL/Gui/GuiWinUIExtra.h
//
//  WinUI 常用但本库此前缺失的控件：
//    * PipsPager        —— 分页圆点指示器（可点击 / 键盘切换 / 环绕）
//    * TwoPaneView      —— 双窗格自适应布局（宽/高/窄三种模式）
//    * DropDownButton   —— 带下拉菜单的按钮（选中项回填 Text）
//    * ItemsRepeater    —— 虚拟化列表（只渲染可视行，键盘/滚轮导航）
//    * TeachingTip      —— 指向目标矩形的教学提示浮层（点外部关闭）
//
//  约定：所有控件自绘、无子元素树（TeachingTip 也无子元素），避免额外布局层；
//  颜色字段与既有控件一致，主题可通过 ApplyTheme* 覆写。
// ============================================================================
#ifndef ASL_GUI_WINUIEXTRA_H
#define ASL_GUI_WINUIEXTRA_H

#include "Gui.h"

#include <cmath>
#include <cstdio>

namespace ASL::Gui
{
    // ========================================================================
    //  PipsPager
    // ========================================================================
    /// <summary>分页圆点：显示当前位置并支持点击/键盘切换。</summary>
    class PipsPager final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "PipsPager"; }

        /// <summary>方向。</summary>
        enum class PagerOrientation : UInt8
        {
            /// <summary>水平排列。</summary>
            Horizontal,
            /// <summary>垂直排列。</summary>
            Vertical
        };

        /// <summary>总页数。</summary>
        Int32 NumberOfPages = 5;
        /// <summary>当前页（0 基）。</summary>
        Int32 SelectedPageIndex = 0;
        /// <summary>排列方向。</summary>
        PagerOrientation Orientation = PagerOrientation::Horizontal;
        /// <summary>圆点直径。</summary>
        Int32 PipSize = 8;
        /// <summary>圆点间距。</summary>
        Int32 PipSpacing = 6;
        /// <summary>是否首尾环绕。</summary>
        bool WrapAround = true;
        /// <summary>普通圆点色。</summary>
        Drawing::Color PipColor = Drawing::Color::FromArgb(0x66FFFFFFu);
        /// <summary>选中圆点色。</summary>
        Drawing::Color SelectedPipColor = Drawing::Color::FromArgb(0xFF4CC2FFu);
        /// <summary>选中页变化（参数为新下标）。</summary>
        DelegateList<void(PipsPager&, Int32)> SelectedIndexChanged;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>设置当前页（越界忽略）。</summary>
        /// <param name="index">页下标。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetSelectedPage(Int32 index)
        {
            if (NumberOfPages <= 0) { return false; }
            if (index < 0) { index = WrapAround ? NumberOfPages - 1 : 0; }
            if (index >= NumberOfPages) { index = WrapAround ? 0 : NumberOfPages - 1; }
            if (index == SelectedPageIndex) { return false; }
            SelectedPageIndex = index;
            (void)SelectedIndexChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>前进/后退一页。</summary>
        /// <param name="step">步长（正负）。</param>
        void Step(Int32 step) { (void)SetSelectedPage(SelectedPageIndex + step); }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 pages = NumberOfPages < 1 ? 1 : NumberOfPages;
            const Int32 extent = pages * PipSize +
                                 (pages - 1) * (PipSpacing < 0 ? 0 : PipSpacing);
            return Orientation == PagerOrientation::Horizontal
                       ? UiSize(extent, PipSize)
                       : UiSize(PipSize, extent);
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>单个圆点矩形。</summary>
        [[nodiscard]] UiRect PipRect(Int32 index) const noexcept
        {
            const Int32 step = PipSize + (PipSpacing < 0 ? 0 : PipSpacing);
            if (Orientation == PagerOrientation::Horizontal)
            {
                return UiRect(finalRect.X + index * step, finalRect.Y, PipSize, PipSize);
            }
            return UiRect(finalRect.X, finalRect.Y + index * step, PipSize, PipSize);
        }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            for (Int32 index = 0; index < NumberOfPages; ++index)
            {
                const UiRect pip = PipRect(index);
                context.FillRoundedRectangle(pip, index == SelectedPageIndex
                                                       ? SelectedPipColor
                                                       : PipColor,
                                             PipSize / 2);
            }
        }

        /// <summary>函数 <c>OnMousePressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left) { return UiElement::OnMousePressed(args); }
            for (Int32 index = 0; index < NumberOfPages; ++index)
            {
                const UiRect pip = PipRect(index);
                // 命中半径放宽到整个 step，避免小圆点难点击
                const UiRect hit(pip.X - PipSpacing / 2, pip.Y - PipSpacing / 2,
                                 pip.Width + PipSpacing, pip.Height + PipSpacing);
                if (hit.Contains(args.Position))
                {
                    (void)SetSelectedPage(index);
                    return true;
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>函数 <c>OnKeyPressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            const bool forward = Orientation == PagerOrientation::Horizontal
                                     ? args.Key == UiKey::Right
                                     : args.Key == UiKey::Down;
            const bool backward = Orientation == PagerOrientation::Horizontal
                                      ? args.Key == UiKey::Left
                                      : args.Key == UiKey::Up;
            if (forward) { Step(1); return true; }
            if (backward) { Step(-1); return true; }
            if (args.Key == UiKey::Home) { return SetSelectedPage(0); }
            if (args.Key == UiKey::End) { return SetSelectedPage(NumberOfPages - 1); }
            return UiElement::OnKeyPressed(args);
        }
    };

    // ========================================================================
    //  TwoPaneView
    // ========================================================================
    /// <summary>双窗格视图：按可用空间在 Wide/Tall/Narrow 间自适应。</summary>
    class TwoPaneView final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TwoPaneView"; }

        /// <summary>视图模式。</summary>
        enum class ViewMode : UInt8
        {
            /// <summary>宽屏：左右并排。</summary>
            Wide,
            /// <summary>高屏：上下排列。</summary>
            Tall,
            /// <summary>窄屏：只显示优先窗格。</summary>
            Narrow
        };

        /// <summary>优先窗格。</summary>
        enum class PanePriority : UInt8
        {
            /// <summary>Pane1。</summary>
            Pane1,
            /// <summary>Pane2。</summary>
            Pane2
        };

        /// <summary>是否按尺寸自动选择模式。</summary>
        bool UseAutomaticMode = true;
        /// <summary>强制模式（UseAutomaticMode = false 时生效）。</summary>
        ViewMode Mode = ViewMode::Wide;
        /// <summary>窄屏显示的优先窗格。</summary>
        PanePriority Priority = PanePriority::Pane1;
        /// <summary>进入 Wide 模式的最小宽度。</summary>
        Int32 MinWideModeWidth = 641;
        /// <summary>进入 Tall 模式的最小高度。</summary>
        Int32 MinTallModeHeight = 641;
        /// <summary>Wide 模式下 Pane1 宽度（0 = 与 Pane2 平分）。</summary>
        Int32 Pane1Length = 320;
        /// <summary>Wide 模式窗格间距。</summary>
        Int32 ColumnSpacing = 0;
        /// <summary>Tall 模式窗格间距。</summary>
        Int32 RowSpacing = 0;
        /// <summary>当前实际模式。</summary>
        ViewMode EffectiveMode = ViewMode::Wide;

        /// <summary>设置 Pane1（首个未占用槽位）。</summary>
        void SetPane1(UiElement* pane)
        {
            if (pane == nullptr || ChildCount() > 0) { return; }
            AddChild(pane);
        }

        /// <summary>设置 Pane2（第二个槽位）。</summary>
        void SetPane2(UiElement* pane)
        {
            if (pane == nullptr || ChildCount() > 1) { return; }
            AddChild(pane);
        }

        /// <summary>Pane1。</summary>
        [[nodiscard]] UiElement* Pane1() const noexcept
        {
            return ChildCount() > 0 ? GetChildAt(0) : nullptr;
        }

        /// <summary>Pane2。</summary>
        [[nodiscard]] UiElement* Pane2() const noexcept
        {
            return ChildCount() > 1 ? GetChildAt(1) : nullptr;
        }

        /// <summary>按可用尺寸更新模式。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>实际模式。</returns>
        ViewMode UpdateMode(const UiSize& available)
        {
            if (!UseAutomaticMode) { EffectiveMode = Mode; return EffectiveMode; }
            if (available.Width >= MinWideModeWidth && available.Width >= available.Height)
            {
                EffectiveMode = ViewMode::Wide;
            }
            else if (available.Height >= MinTallModeHeight && available.Height > available.Width)
            {
                EffectiveMode = ViewMode::Tall;
            }
            else
            {
                EffectiveMode = ViewMode::Narrow;
            }
            return EffectiveMode;
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const ViewMode mode = UpdateMode(available);
            UiElement* first = Pane1();
            UiElement* second = Pane2();
            Int32 width = 0;
            Int32 height = 0;
            if (mode == ViewMode::Wide)
            {
                const Int32 pane1 = Pane1Length > 0 && Pane1Length < available.Width
                                        ? Pane1Length
                                        : available.Width / 2;
                const Int32 pane2 = (available.Width - pane1 - ColumnSpacing) > 0
                                        ? available.Width - pane1 - ColumnSpacing
                                        : 0;
                if (first != nullptr) { first->Measure(UiSize(pane1, available.Height)); }
                if (second != nullptr) { second->Measure(UiSize(pane2, available.Height)); }
                width = pane1 + ColumnSpacing + pane2;
                height = available.Height;
            }
            else if (mode == ViewMode::Tall)
            {
                const Int32 half = available.Height / 2;
                if (first != nullptr) { first->Measure(UiSize(available.Width, half)); }
                if (second != nullptr)
                {
                    second->Measure(UiSize(available.Width,
                                           available.Height - half - RowSpacing));
                }
                width = available.Width;
                height = available.Height;
            }
            else
            {
                UiElement* visible = Priority == PanePriority::Pane1 ? first : second;
                if (visible != nullptr) { visible->Measure(available); }
                width = available.Width;
                height = available.Height;
            }
            return UiSize(width, height);
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="box">分配到的矩形。</param>
        void ArrangeOverride(const UiRect& box) override
        {
            finalRect = box;
            const ViewMode mode = UpdateMode(UiSize(box.Width, box.Height));
            UiElement* first = Pane1();
            UiElement* second = Pane2();
            if (mode == ViewMode::Wide)
            {
                const Int32 pane1 = Pane1Length > 0 && Pane1Length < box.Width
                                        ? Pane1Length
                                        : box.Width / 2;
                const Int32 pane2 = box.Width - pane1 - ColumnSpacing;
                if (first != nullptr)
                {
                    first->Arrange(UiRect(box.X, box.Y, pane1, box.Height));
                }
                if (second != nullptr)
                {
                    second->Arrange(UiRect(box.X + pane1 + ColumnSpacing, box.Y,
                                           pane2 > 0 ? pane2 : 0, box.Height));
                }
            }
            else if (mode == ViewMode::Tall)
            {
                const Int32 half = box.Height / 2;
                if (first != nullptr)
                {
                    first->Arrange(UiRect(box.X, box.Y, box.Width, half));
                }
                if (second != nullptr)
                {
                    second->Arrange(UiRect(box.X, box.Y + half + RowSpacing,
                                           box.Width,
                                           box.Height - half - RowSpacing));
                }
            }
            else
            {
                UiElement* visible = Priority == PanePriority::Pane1 ? first : second;
                UiElement* hidden = Priority == PanePriority::Pane1 ? second : first;
                if (hidden != nullptr) { hidden->Arrange(UiRect(box.X, box.Y, 0, 0)); }
                if (visible != nullptr) { visible->Arrange(box); }
            }
        }

        /// <summary>函数 <c>RenderSelfAndChildren</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility != UiVisibility::Visible) { return; }
            UiElement::OnRender(context);
            const bool narrow = UpdateMode(UiSize(finalRect.Width, finalRect.Height)) ==
                                ViewMode::Narrow;
            UiElement* first = Pane1();
            UiElement* second = Pane2();
            if (!narrow)
            {
                if (first != nullptr) { first->RenderSelfAndChildren(context); }
                if (second != nullptr) { second->RenderSelfAndChildren(context); }
            }
            else
            {
                UiElement* visible = Priority == PanePriority::Pane1 ? first : second;
                if (visible != nullptr) { visible->RenderSelfAndChildren(context); }
            }
        }

        /// <summary>函数 <c>HitTest</c>：按参数完成对应操作。</summary>
        /// <param name="point">输入参数 <c>point</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            const bool narrow = UpdateMode(UiSize(finalRect.Width, finalRect.Height)) ==
                                ViewMode::Narrow;
            UiElement* first = Pane1();
            UiElement* second = Pane2();
            if (narrow)
            {
                UiElement* visible = Priority == PanePriority::Pane1 ? first : second;
                return visible != nullptr ? visible->HitTest(point) : nullptr;
            }
            if (first != nullptr)
            {
                if (UiElement* hit = first->HitTest(point)) { return hit; }
            }
            if (second != nullptr)
            {
                if (UiElement* hit = second->HitTest(point)) { return hit; }
            }
            return nullptr;
        }
    };

    // ========================================================================
    //  DropDownButton
    // ========================================================================
    /// <summary>带下拉菜单的按钮：整块点击展开，选中项回填到 Text。</summary>
    class DropDownButton final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "DropDownButton"; }

        /// <summary>按钮文本。</summary>
        String Text;
        /// <summary>菜单条目。</summary>
        Collections::List<String> Items;
        /// <summary>选中条目（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>菜单是否展开。</summary>
        bool IsOpen = false;
        /// <summary>箭头区宽度。</summary>
        Int32 ArrowWidth = 22;
        /// <summary>条目行高。</summary>
        Int32 ItemHeight = 24;
        /// <summary>菜单最小宽度（0 = 跟随按钮）。</summary>
        Int32 MenuMinWidth = 140;
        /// <summary>圆角。</summary>
        Int32 CornerRadius = 4;
        /// <summary>常态/悬停/按下底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFF2D2D30u);
        /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
        /// <param name="xFF3E3E42u">输入参数 <c>xFF3E3E42u</c>。</param>
        /// <returns>操作结果。</returns>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
        /// <param name="xFF007ACC">输入参数 <c>xFF007ACC</c>。</param>
        /// <returns>操作结果。</returns>
        Drawing::Color PressedBackground = Drawing::Color::FromArgb(0xFF007ACC);
        /// <summary>菜单底色与边框。</summary>
        Drawing::Color MenuBackground = Drawing::Color::FromArgb(0xFF1E1E1Eu);
        /// <summary>函数 <c>FromArgb</c>：按参数完成对应操作。</summary>
        /// <param name="xFF3F3F46u">输入参数 <c>xFF3F3F46u</c>。</param>
        /// <returns>操作结果。</returns>
        Drawing::Color MenuBorder = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u);
        /// <summary>条目悬停底色。</summary>
        Drawing::Color ItemHoverBackground = Drawing::Color::FromArgb(0xFF094771u);

        /// <summary>主区域点击。</summary>
        DelegateList<void(DropDownButton&)> Click;
        /// <summary>选中条目变化（参数为下标）。</summary>
        DelegateList<void(DropDownButton&, Int32)> ItemInvoked;
        /// <summary>展开状态变化。</summary>
        DelegateList<void(DropDownButton&)> OpenChanged;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>菜单区域（按钮下方）。</summary>
        [[nodiscard]] UiRect MenuRect() const noexcept
        {
            if (Items.IsEmpty()) { return UiRect(); }
            const Int32 width = MenuMinWidth > finalRect.Width ? MenuMinWidth : finalRect.Width;
            return UiRect(finalRect.X, finalRect.Y + finalRect.Height + 2, width,
                          ItemHeight * static_cast<Int32>(Items.Count()) + 4);
        }

        /// <summary>条目矩形。</summary>
        [[nodiscard]] UiRect ItemRect(Int32 index) const noexcept
        {
            const UiRect menu = MenuRect();
            return UiRect(menu.X, menu.Y + 2 + index * ItemHeight, menu.Width, ItemHeight);
        }

        /// <summary>设置展开状态。</summary>
        void SetOpen(bool open)
        {
            if (IsOpen == open) { return; }
            IsOpen = open;
            (void)OpenChanged.Invoke(*this);
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Text.View(), 1);
            return UiSize(textWidth + Padding.Horizontal() + ArrowWidth, ItemHeight);
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>箭头区矩形。</summary>
        [[nodiscard]] UiRect ArrowRect() const noexcept
        {
            return UiRect(finalRect.X + finalRect.Width - ArrowWidth, finalRect.Y,
                          ArrowWidth, finalRect.Height);
        }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Drawing::Color fill = isPressed ? PressedBackground
                                        : (isMouseOver ? HoverBackground : Background);
            context.FillRoundedRectangle(finalRect, fill, CornerRadius);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            context.DrawText(Text.View(), finalRect.X + Padding.Left,
                             finalRect.Y + (finalRect.Height - textHeight) / 2, Foreground, 1);
            const UiRect arrow = ArrowRect();
            context.DrawLine(arrow.X, finalRect.Y + 4, arrow.X,
                             finalRect.Y + finalRect.Height - 4, MenuBorder);
            context.DrawText(StringView("v"), arrow.X + (arrow.Width - 6) / 2,
                             finalRect.Y + (finalRect.Height - textHeight) / 2, Foreground, 1);
            if (!IsOpen || Items.IsEmpty()) { return; }
            const UiRect menu = MenuRect();
            context.FillRoundedRectangle(menu, MenuBackground, 4);
            context.DrawRoundedRectangleOutline(menu, MenuBorder, 4, 1);
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect row = ItemRect(index);
                if (IsMouseOver && row.Contains(lastMousePosition))
                {
                    context.FillRectangle(row, ItemHoverBackground);
                }
                context.DrawText(Items[static_cast<SizeType>(index)].View(), row.X + 8,
                                 row.Y + (row.Height - textHeight) / 2, Foreground, 1);
            }
        }

        /// <summary>函数 <c>OnMouseMove</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            lastMousePosition = args.Position;
            isMouseOver = finalRect.Contains(args.Position) ||
                          (IsOpen && MenuRect().Contains(args.Position));
            return UiElement::OnMouseMove(args);
        }

        /// <summary>函数 <c>OnMousePressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left) { return UiElement::OnMousePressed(args); }
            isPressed = true;
            if (IsOpen)
            {
                for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
                {
                    if (ItemRect(index).Contains(args.Position))
                    {
                        SelectedIndex = index;
                        Text = Items[static_cast<SizeType>(index)];
                        SetOpen(false);
                        (void)ItemInvoked.Invoke(*this, index);
                        return true;
                    }
                }
            }
            if (finalRect.Contains(args.Position))
            {
                if (!Items.IsEmpty())
                {
                    SetOpen(!IsOpen);
                }
                else
                {
                    (void)Click.Invoke(*this);
                }
                return true;
            }
            if (IsOpen && !MenuRect().Contains(args.Position)) { SetOpen(false); }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>函数 <c>OnMouseReleased</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseReleased(args);
            if (args.Button == UiMouseButton::Left) { isPressed = false; }
            return handled;
        }

        /// <summary>函数 <c>OnKeyPressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (args.Key == UiKey::Down || args.Key == UiKey::Up)
            {
                if (!Items.IsEmpty())
                {
                    if (!IsOpen) { SetOpen(true); }
                    const Int32 step = args.Key == UiKey::Down ? 1 : -1;
                    Int32 index = SelectedIndex + step;
                    if (index < 0) { index = static_cast<Int32>(Items.Count()) - 1; }
                    if (index >= static_cast<Int32>(Items.Count())) { index = 0; }
                    SelectedIndex = index;
                    Text = Items[static_cast<SizeType>(index)];
                    (void)ItemInvoked.Invoke(*this, index);
                }
                return true;
            }
            if (args.Key == UiKey::Escape) { SetOpen(false); return true; }
            if (args.Key == UiKey::Enter || args.Key == UiKey::Space)
            {
                if (!Items.IsEmpty()) { SetOpen(!IsOpen); } else { (void)Click.Invoke(*this); }
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>函数 <c>ApplyThemeSurface</c>：按参数完成对应操作。</summary>
        /// <param name="surface">输入参数 <c>surface</c>。</param>
        /// <param name="border">输入参数 <c>border</c>。</param>
        /// <param name="arg3">输入参数 <c>const Drawing::Color&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color&) override
        {
            Background = surface;
            MenuBorder = border;
            BorderBrush = border;
        }

    private:
        UiPoint lastMousePosition;
        bool isMouseOver = false;
        bool isPressed = false;
    };

    // ========================================================================
    //  ItemsRepeater
    // ========================================================================
    /// <summary>虚拟化列表：只渲染可视行，适合大列表。</summary>
    class ItemsRepeater final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ItemsRepeater"; }

        /// <summary>条目总数。</summary>
        Int32 ItemCount = 0;
        /// <summary>条目高度。</summary>
        Int32 ItemHeight = 24;
        /// <summary>条目间距。</summary>
        Int32 ItemSpacing = 0;
        /// <summary>当前选中下标（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>滚动偏移（像素）。</summary>
        Int32 ScrollOffset = 0;
        /// <summary>滚轮每 120 增量滚动的像素。</summary>
        Int32 WheelStep = 60;
        /// <summary>列表底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFF1E1E1Eu);
        /// <summary>选中行底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF094771u);
        /// <summary>可视化回调：context / 下标 / 行矩形。</summary>
        Delegate<void(RenderContext&, Int32, const UiRect&)> ItemTemplate;
        /// <summary>条目点击。</summary>
        DelegateList<void(ItemsRepeater&, Int32)> ItemInvoked;
        /// <summary>选中下标变化。</summary>
        DelegateList<void(ItemsRepeater&, Int32)> SelectionChanged;
        /// <summary>滚动（参数为新偏移）。</summary>
        DelegateList<void(ItemsRepeater&, Int32)> Scrolled;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>行距（含间距）。</summary>
        [[nodiscard]] Int32 RowStride() const noexcept
        {
            return (ItemHeight > 0 ? ItemHeight : 1) + (ItemSpacing > 0 ? ItemSpacing : 0);
        }

        /// <summary>内容总高度。</summary>
        [[nodiscard]] Int32 ContentHeight() const noexcept
        {
            if (ItemCount <= 0) { return 0; }
            return ItemCount * RowStride() - (ItemSpacing > 0 ? ItemSpacing : 0);
        }

        /// <summary>首个可见行。</summary>
        [[nodiscard]] Int32 FirstVisibleIndex() const noexcept
        {
            const Int32 stride = RowStride();
            return stride > 0 ? ScrollOffset / stride : 0;
        }

        /// <summary>最大滚动偏移。</summary>
        [[nodiscard]] Int32 MaxScroll() const noexcept
        {
            const Int32 overflow = ContentHeight() - finalRect.Height;
            return overflow > 0 ? overflow : 0;
        }

        /// <summary>滚动到指定偏移（自动钳制）。</summary>
        /// <returns>发生变化返回 true。</returns>
        bool SetScrollOffset(Int32 offset)
        {
            if (offset < 0) { offset = 0; }
            const Int32 limit = MaxScroll();
            if (offset > limit) { offset = limit; }
            if (offset == ScrollOffset) { return false; }
            ScrollOffset = offset;
            (void)Scrolled.Invoke(*this, offset);
            return true;
        }

        /// <summary>滚动到指定条目。</summary>
        void ScrollToItem(Int32 index)
        {
            if (index < 0 || index >= ItemCount) { return; }
            const Int32 top = index * RowStride();
            if (top < ScrollOffset) { (void)SetScrollOffset(top); }
            else if (top + ItemHeight > ScrollOffset + finalRect.Height)
            {
                (void)SetScrollOffset(top + ItemHeight - finalRect.Height);
            }
        }

        /// <summary>设置选中行并滚动到可见。</summary>
        /// <returns>发生变化返回 true。</returns>
        bool SetSelectedIndex(Int32 index)
        {
            if (index < -1 || index >= ItemCount || index == SelectedIndex) { return false; }
            SelectedIndex = index;
            if (index >= 0) { ScrollToItem(index); }
            (void)SelectionChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(available.Width, ContentHeight());
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            (void)SetScrollOffset(ScrollOffset);
        }

        /// <summary>条目矩形（含滚动偏移）。</summary>
        [[nodiscard]] UiRect ItemRect(Int32 index) const noexcept
        {
            return UiRect(finalRect.X, finalRect.Y + index * RowStride() - ScrollOffset,
                          finalRect.Width, ItemHeight);
        }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRectangle(finalRect, Background);
            if (ItemCount <= 0) { return; }
            const Int32 stride = RowStride();
            Int32 first = ScrollOffset / stride;
            if (first < 0) { first = 0; }
            Int32 last = (ScrollOffset + finalRect.Height) / stride + 1;
            if (last > ItemCount) { last = ItemCount; }
            for (Int32 index = first; index < last; ++index)
            {
                const UiRect row = ItemRect(index);
                const UiRect visible = row.Intersect(finalRect);
                if (visible.IsEmpty()) { continue; }
                if (index == SelectedIndex)
                {
                    context.FillRectangle(visible, SelectedBackground);
                }
                if (ItemTemplate != nullptr)
                {
                    context.PushClip(visible);
                    ItemTemplate(context, index, row);
                    context.PopClip();
                }
            }
        }

        /// <summary>函数 <c>HitTest</c>：按参数完成对应操作。</summary>
        /// <param name="point">输入参数 <c>point</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            return finalRect.Contains(point) ? this : nullptr;
        }

        /// <summary>函数 <c>OnMouseWheel</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            const Int32 scroll = ScrollOffset - (args.Delta / 120) * WheelStep;
            return SetScrollOffset(scroll) || UiElement::OnMouseWheel(args);
        }

        /// <summary>函数 <c>OnMousePressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        /// <summary>按下时设定选区锚点。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            const Int32 index = (args.Position.Y - finalRect.Y + ScrollOffset) / RowStride();
            if (index >= 0 && index < ItemCount)
            {
                (void)SetSelectedIndex(index);
                (void)ItemInvoked.Invoke(*this, index);
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>函数 <c>OnKeyPressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (args.Key == UiKey::Down)
            {
                (void)SetSelectedIndex(SelectedIndex + 1 < ItemCount ? SelectedIndex + 1
                                                                     : SelectedIndex);
                return true;
            }
            if (args.Key == UiKey::Up)
            {
                (void)SetSelectedIndex(SelectedIndex > 0 ? SelectedIndex - 1 : 0);
                return true;
            }
            if (args.Key == UiKey::Home) { (void)SetSelectedIndex(0); return true; }
            if (args.Key == UiKey::End) { (void)SetSelectedIndex(ItemCount - 1); return true; }
            if (args.Key == UiKey::PageDown || args.Key == UiKey::PageUp)
            {
                const Int32 page = finalRect.Height / RowStride();
                const Int32 step = args.Key == UiKey::PageDown ? page : -page;
                const Int32 next = SelectedIndex + (step == 0 ? 1 : step);
                (void)SetSelectedIndex(next < 0 ? 0 : (next >= ItemCount ? ItemCount - 1 : next));
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }
    };

    // ========================================================================
    //  TeachingTip
    // ========================================================================
    /// <summary>指向目标矩形的教学提示；点外部或关闭按钮关闭。</summary>
    class TeachingTip final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TeachingTip"; }

        /// <summary>相对目标的位置。</summary>
        enum class TipPlacement : UInt8
        {
            /// <summary>目标上方。</summary>
            Top,
            /// <summary>目标下方。</summary>
            Bottom,
            /// <summary>目标左侧。</summary>
            Left,
            /// <summary>目标右侧。</summary>
            Right
        };

        /// <summary>标题。</summary>
        String Title;
        /// <summary>副标题/正文。</summary>
        String Subtitle;
        /// <summary>是否显示。</summary>
        bool IsOpen = false;
        /// <summary>指向的目标矩形（表面坐标）。</summary>
        UiRect Target;
        /// <summary>摆放方向。</summary>
        TipPlacement Placement = TipPlacement::Bottom;
        /// <summary>提示宽度。</summary>
        Int32 TipWidth = 260;
        /// <summary>提示高度（0 = 按内容估算）。</summary>
        Int32 TipHeight = 0;
        /// <summary>与目标的间距。</summary>
        Int32 Gap = 8;
        /// <summary>圆角。</summary>
        Int32 CornerRadius = 6;
        /// <summary>底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>边框色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>标题/正文色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u);
        /// <summary>关闭按钮色。</summary>
        Drawing::Color CloseColor = Drawing::Color::FromArgb(0xFF9A9A9Au);
        /// <summary>展示/关闭通知（参数为是否打开）。</summary>
        DelegateList<void(TeachingTip&, bool)> OpenChanged;
        /// <summary>点击关闭按钮（LightDismiss 为 false）。</summary>
        DelegateList<void(TeachingTip&)> Closed;

        /// <summary>打开提示。</summary>
        void Open() { SetOpen(true); }
        /// <summary>关闭提示。</summary>
        /// <param name="lightDismiss">是否由点外部触发。</param>
        void Close(bool lightDismiss = false)
        {
            if (!IsOpen) { return; }
            IsOpen = false;
            (void)OpenChanged.Invoke(*this, false);
            if (!lightDismiss) { (void)Closed.Invoke(*this); }
        }

        /// <summary>设置打开状态。</summary>
        void SetOpen(bool open)
        {
            if (IsOpen == open) { return; }
            if (open)
            {
                IsOpen = true;
                (void)OpenChanged.Invoke(*this, true);
            }
            else
            {
                Close();
            }
        }

        /// <summary>提示矩形（按目标与方向计算）。</summary>
        [[nodiscard]] UiRect TipRect() const noexcept
        {
            const Int32 height = TipHeight > 0 ? TipHeight : EstimateHeight();
            Int32 x = Target.X;
            Int32 y = Target.Y;
            if (Placement == TipPlacement::Top)
            {
                x = Target.X + (Target.Width - TipWidth) / 2;
                y = Target.Y - height - Gap;
            }
            else if (Placement == TipPlacement::Bottom)
            {
                x = Target.X + (Target.Width - TipWidth) / 2;
                y = Target.Y + Target.Height + Gap;
            }
            else if (Placement == TipPlacement::Left)
            {
                x = Target.X - TipWidth - Gap;
                y = Target.Y + (Target.Height - height) / 2;
            }
            else
            {
                x = Target.X + Target.Width + Gap;
                y = Target.Y + (Target.Height - height) / 2;
            }
            return UiRect(x, y, TipWidth, height);
        }

        /// <summary>关闭按钮矩形。</summary>
        [[nodiscard]] UiRect CloseButtonRect() const noexcept
        {
            const UiRect tip = TipRect();
            return UiRect(tip.X + tip.Width - 24, tip.Y + 6, 18, 18);
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(TipWidth, EstimateHeight());
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="rect">输入参数 <c>rect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (!IsOpen) { return; }
            const UiRect tip = TipRect();
            context.FillRoundedRectangle(tip, Background, CornerRadius);
            context.DrawRoundedRectangleOutline(tip, BorderBrush, CornerRadius, 1);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            Int32 y = tip.Y + 10;
            if (!Title.IsEmpty())
            {
                context.DrawText(Title.View(), tip.X + 12, y, Foreground, 1);
                y += textHeight + 6;
            }
            if (!Subtitle.IsEmpty())
            {
                const Int32 wrapWidth = tip.Width - 24;
                context.DrawText(Subtitle.View(), tip.X + 12, y, Foreground, 1);
                (void)wrapWidth;
            }
            const UiRect close = CloseButtonRect();
            context.DrawText(StringView("x"), close.X + 5, close.Y + 2, CloseColor, 1);
        }

        /// <summary>函数 <c>HitTest</c>：按参数完成对应操作。</summary>
        /// <param name="point">输入参数 <c>point</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (!IsOpen) { return nullptr; }
            return TipRect().Contains(point) ? this : nullptr;
        }

        /// <summary>函数 <c>OnMousePressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsOpen) { return UiElement::OnMousePressed(args); }
            if (args.Button != UiMouseButton::Left) { return UiElement::OnMousePressed(args); }
            if (CloseButtonRect().Contains(args.Position))
            {
                Close();
                return true;
            }
            if (!TipRect().Contains(args.Position))
            {
                Close(true);   // 轻关闭：点击外部
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>函数 <c>OnKeyPressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (IsOpen && args.Key == UiKey::Escape)
            {
                Close();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>函数 <c>ApplyThemeSurface</c>：按参数完成对应操作。</summary>
        /// <param name="surface">输入参数 <c>surface</c>。</param>
        /// <param name="border">输入参数 <c>border</c>。</param>
        /// <param name="arg3">输入参数 <c>const Drawing::Color&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color&) override
        {
            Background = surface;
            BorderBrush = border;
        }

    private:
        [[nodiscard]] Int32 EstimateHeight() const noexcept
        {
            Int32 height = 16;
            if (!Title.IsEmpty()) { height += GuiFontMetrics::MeasureHeight(1) + 6; }
            if (!Subtitle.IsEmpty()) { height += GuiFontMetrics::MeasureHeight(1); }
            return height < 40 ? 40 : height;
        }
    };
    // ========================================================================
    //  InfoBadge / NumberBox
    // ========================================================================

    /// <summary>
    /// 信息徽标：在图标或入口旁显示未读数。`Value` 为负时显示为圆点，
    /// 超过 `MaxDisplayValue` 时显示 `99+` 形式。
    /// </summary>
    class InfoBadge final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "InfoBadge"; }

        /// <summary>数值；负数表示无数字的圆点。</summary>
        Int32 Value = -1;
        /// <summary>徽标底色。</summary>
        Drawing::Color BadgeColor = Drawing::Color::FromArgb(0xFFE81123u);
        /// <summary>数字颜色。</summary>
        Drawing::Color TextColor = Drawing::Color::White;
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>圆点直径，也是徽标高度。</summary>
        Int32 DotSize = 8;
        /// <summary>数字显示上限；超过时显示 “上限+”。</summary>
        Int32 MaxDisplayValue = 99;

        /// <summary>构造：默认显示圆点（Value = -1）。</summary>
        InfoBadge() { VerticalAlignment = UiVerticalAlignment::Top; }

        /// <summary>排列：记录最终矩形（无子元素）。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>设置数值并使布局失效。</summary>
        /// <param name="value">新数值；负数表示圆点。</param>
        void SetValue(Int32 value)
        {
            if (Value == value) { return; }
            Value = value;
            InvalidateMeasure();
            InvalidateVisual();
        }

        /// <summary>当前显示文本（圆点模式为空串）。</summary>
        /// <returns>显示文本。</returns>
        [[nodiscard]] String DisplayText() const
        {
            if (Value < 0) { return String(); }
            const Int32 shown = Value > MaxDisplayValue ? MaxDisplayValue : Value;
            char buffer[24] = {};
            std::snprintf(buffer, sizeof(buffer), "%d%s", shown,
                          Value > MaxDisplayValue ? "+" : "");
            return String(buffer);
        }

        /// <summary>测量：圆点为正方形，数字徽标按文本宽度加内边距。</summary>
        /// <param name="available">可用空间（忽略）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 height = DotSize < 6 ? 6 : DotSize;
            if (Value < 0) { return UiSize(height, height); }
            const Int32 textWidth =
                GuiFontMetrics::MeasureWidth(DisplayText().View(), FontScale);
            const Int32 width = textWidth + 6;
            return UiSize(width < height ? height : width, height);
        }

        /// <summary>渲染：圆角底色 + 居中数字。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect body(finalRect.X, finalRect.Y,
                              finalRect.Width < DotSize ? DotSize : finalRect.Width,
                              finalRect.Height < DotSize ? DotSize : finalRect.Height);
            const Int32 radius = body.Height / 2;
            context.FillRoundedRectangle(body, BadgeColor, radius);
            if (Value < 0) { return; }
            const String text = DisplayText();
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(text.View(), FontScale);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            context.DrawText(text.View(), body.X + (body.Width - textWidth) / 2,
                             body.Y + (body.Height - textHeight) / 2, TextColor,
                             FontScale);
        }
    };

    /// <summary>
    /// 数字输入框：值钳制在 [Minimum, Maximum]，支持步进按钮、方向键、
    /// PageUp/PageDown、Home/End、鼠标滚轮与可选环绕。
    /// </summary>
    class NumberBox final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "NumberBox"; }

        /// <summary>当前值（始终位于区间内）。</summary>
        Float64 Value = 0.0;
        /// <summary>允许的最小值。</summary>
        Float64 Minimum = 0.0;
        /// <summary>允许的最大值。</summary>
        Float64 Maximum = 100.0;
        /// <summary>单步增量（方向键/按钮）。</summary>
        Float64 Step = 1.0;
        /// <summary>小数位数（0..9）。</summary>
        Int32 DecimalPlaces = 0;
        /// <summary>数值后缀，例如 “ kg”“%”。</summary>
        String Suffix;
        /// <summary>越界步进时是否环绕。</summary>
        bool IsWrap = true;
        /// <summary>是否显示右侧上下按钮。</summary>
        bool ButtonsVisible = true;
        /// <summary>文字颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::Black;
        /// <summary>按钮箭头颜色。</summary>
        Drawing::Color ArrowColor = Drawing::Color::FromArgb(0xFF404040u);
        /// <summary>按钮悬停底色。</summary>
        Drawing::Color ButtonHoverBackground = Drawing::Color::FromArgb(0x22000000u);

        /// <summary>按钮列宽。</summary>
        Int32 ButtonWidth = 18;

        /// <summary>构造：区间 [0,100]、步长 1、整数显示。</summary>
        NumberBox()
        {
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFF909090u);
            BorderThickness = 1;
            CornerRadius = 4;
            Padding = UiThickness(6, 3, 6, 3);
        }

        /// <summary>可聚焦：参与 Tab 导航与键盘调值。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>排列：记录最终矩形（无子元素）。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>主题前景色同时作用于文字与箭头。</summary>
        /// <param name="color">前景色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
            ArrowColor = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">底色。</param>
        /// <param name="border">边框色。</param>
        /// <param name="hover">悬停底色（用于按钮区）。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            BorderBrush = border;
            ButtonHoverBackground = hover;
        }

        /// <summary>把外部值钳制到区间并写入。</summary>
        /// <param name="value">新值。</param>
        /// <returns>数值发生变化返回 true。</returns>
        bool SetValue(Float64 value)
        {
            const Float64 clamped = Clamp(value);
            if (clamped == Value) { return false; }
            Value = clamped;
            InvalidateVisual();
            return true;
        }

        /// <summary>按步长调整数值（可选环绕）。</summary>
        /// <param name="count">步数，可为负。</param>
        /// <returns>数值发生变化返回 true。</returns>
        bool StepBy(Int32 count)
        {
            const Float64 step = Step == 0.0 ? 1.0 : Step;
            const Float64 range = Maximum - Minimum;
            Float64 next = Value + step * static_cast<Float64>(count);
            if (range > 0.0 && IsWrap)
            {
                next = Minimum + std::fmod(next - Minimum, range);
                if (next < Minimum) { next += range; }
            }
            else
            {
                next = Clamp(next);
            }
            if (DecimalPlaces > 0 && DecimalPlaces <= 9)
            {
                const Float64 scale = std::pow(10.0, DecimalPlaces);
                next = std::round(next * scale) / scale;
            }
            return SetValue(next);
        }

        /// <summary>当前显示文本：固定小数位 + 后缀。</summary>
        /// <returns>显示文本。</returns>
        [[nodiscard]] String FormatText() const
        {
            const Int32 places = DecimalPlaces < 0 ? 0 : (DecimalPlaces > 9 ? 9 : DecimalPlaces);
            char buffer[64] = {};
            std::snprintf(buffer, sizeof(buffer), "%.*f", places, Value);
            String text(buffer);
            if (!Suffix.IsEmpty()) { text.Append(Suffix.View()); }
            return text;
        }

        /// <summary>内容区（去掉按钮列与内边距）。</summary>
        /// <returns>文本区域。</returns>
        [[nodiscard]] UiRect ContentRect() const noexcept
        {
            const Int32 button = ButtonsVisible ? ButtonWidth : 0;
            const Int32 width = finalRect.Width - Padding.Horizontal() - button;
            return UiRect(finalRect.X + Padding.Left, finalRect.Y + Padding.Top,
                          width > 0 ? width : 0,
                          finalRect.Height - Padding.Vertical());
        }

        /// <summary>加号按钮矩形（右列上半）。</summary>
        /// <returns>按钮矩形。</returns>
        [[nodiscard]] UiRect UpButtonRect() const noexcept
        {
            if (!ButtonsVisible) { return UiRect(); }
            const Int32 height = finalRect.Height / 2;
            return UiRect(finalRect.X + finalRect.Width - ButtonWidth,
                          finalRect.Y, ButtonWidth, height);
        }

        /// <summary>减号按钮矩形（右列下半）。</summary>
        /// <returns>按钮矩形。</returns>
        [[nodiscard]] UiRect DownButtonRect() const noexcept
        {
            if (!ButtonsVisible) { return UiRect(); }
            const Int32 height = finalRect.Height - finalRect.Height / 2;
            return UiRect(finalRect.X + finalRect.Width - ButtonWidth,
                          finalRect.Y + finalRect.Height / 2, ButtonWidth, height);
        }

        /// <summary>测量：最宽文本 + 按钮列 + 内边距。</summary>
        /// <param name="available">可用空间（忽略）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 textWidth =
                GuiFontMetrics::MeasureWidth(FormatText().View(), 1);
            const Int32 button = ButtonsVisible ? ButtonWidth : 0;
            const Int32 width = textWidth + button + Padding.Horizontal() + 12;
            const Int32 height = GuiFontMetrics::MeasureHeight(1) + 6 +
                                 Padding.Vertical();
            return UiSize(width < 80 ? 80 : width, height < 24 ? 24 : height);
        }

        /// <summary>渲染：底色、文本、分隔线与上下箭头。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect content = ContentRect();
            if (content.Width <= 0) { return; }
            const String text = FormatText();
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            context.DrawText(text.View(), content.X,
                             content.Y + (content.Height - textHeight) / 2,
                             Foreground, 1);
            if (!ButtonsVisible) { return; }
            const UiRect up = UpButtonRect();
            const UiRect down = DownButtonRect();
            if (up.Width <= 0 || down.Width <= 0) { return; }
            context.FillRectangle(UiRect(up.X, up.Y, 1, up.Height + down.Height),
                                  BorderBrush);
            DrawArrow(context, up, true, ArrowColor);
            DrawArrow(context, down, false, ArrowColor);
        }

        /// <summary>按下：命中上下按钮时步进。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>命中按钮返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (UpButtonRect().Contains(args.Position))
            {
                (void)StepBy(1);
                return true;
            }
            if (DownButtonRect().Contains(args.Position))
            {
                (void)StepBy(-1);
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：上下键单步、PageUp/PageDown 十步、Home/End 到端点。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Up: (void)StepBy(1); return true;
                case UiKey::Down: (void)StepBy(-1); return true;
                case UiKey::PageUp: (void)StepBy(10); return true;
                case UiKey::PageDown: (void)StepBy(-10); return true;
                case UiKey::Home: return SetValue(Minimum);
                case UiKey::End: return SetValue(Maximum);
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>滚轮：向上加一步、向下减一步。</summary>
        /// <param name="args">滚轮事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            (void)StepBy(args.Delta > 0 ? 1 : -1);
            return true;
        }

    private:
        /// <summary>把数值钳制到区间（区间反向时交换端点）。</summary>
        [[nodiscard]] Float64 Clamp(Float64 value) const noexcept
        {
            const Float64 lower = Minimum < Maximum ? Minimum : Maximum;
            const Float64 upper = Minimum < Maximum ? Maximum : Minimum;
            if (value < lower) { return lower; }
            if (value > upper) { return upper; }
            return value;
        }

        /// <summary>在按钮矩形内画一个上下三角。</summary>
        static void DrawArrow(RenderContext& context, const UiRect& rect, bool up,
                              const Drawing::Color& color)
        {
            const Int32 centerX = rect.X + rect.Width / 2;
            const Int32 centerY = rect.Y + rect.Height / 2;
            UiPoint points[3];
            if (up)
            {
                points[0] = UiPoint(centerX - 3, centerY + 2);
                points[1] = UiPoint(centerX + 3, centerY + 2);
                points[2] = UiPoint(centerX, centerY - 2);
            }
            else
            {
                points[0] = UiPoint(centerX - 3, centerY - 2);
                points[1] = UiPoint(centerX + 3, centerY - 2);
                points[2] = UiPoint(centerX, centerY + 2);
            }
            context.FillPolygon(points, 3, color);
        }
    };
    /// <summary>
    /// 标签视图：可关闭标签条 + 内容区（内容由调用方在同一区域自绘）。
    /// 支持点击选中、关闭按钮、加号按钮与键盘左右/Home/End/Delete 操作。
    /// </summary>
    class TabView final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "TabView"; }

        /// <summary>标签文本（按顺序排列）。</summary>
        Collections::List<String> Items;
        /// <summary>当前选中标签下标；空列表为 -1。</summary>
        Int32 SelectedIndex = 0;
        /// <summary>是否显示每个标签的关闭按钮。</summary>
        bool IsClosable = true;
        /// <summary>是否显示末尾的加号按钮。</summary>
        bool IsAddable = true;
        /// <summary>标签条高度。</summary>
        Int32 TabHeight = 28;
        /// <summary>单个标签最小宽度。</summary>
        Int32 TabMinWidth = 80;
        /// <summary>单个标签最大宽度。</summary>
        Int32 TabMaxWidth = 180;
        /// <summary>加号按钮宽度。</summary>
        Int32 AddButtonWidth = 28;
        /// <summary>内容区最小高度（仅影响测量）。</summary>
        Int32 ContentMinimumHeight = 80;

        /// <summary>普通标签背景。</summary>
        Drawing::Color TabBackground = Drawing::Color::FromArgb(0xFFF3F3F3u);
        /// <summary>选中标签背景。</summary>
        Drawing::Color SelectedTabBackground = Drawing::Color::White;
        /// <summary>普通标签文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF606060u);
        /// <summary>选中标签文字色。</summary>
        Drawing::Color SelectedForeground = Drawing::Color::Black;
        /// <summary>标签条底边与分隔线颜色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u);

        /// <summary>选中标签变化。</summary>
        DelegateList<void(TabView&, Int32)> SelectedIndexChanged;
        /// <summary>标签被关闭（参数为关闭前下标）。</summary>
        DelegateList<void(TabView&, Int32)> TabClosed;
        /// <summary>点击加号。</summary>
        DelegateList<void(TabView&)> AddRequested;

        /// <summary>构造：白底、圆角 6、浅灰标签条。</summary>
        TabView()
        {
            Background = Drawing::Color::White;
            BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u);
            BorderThickness = 1;
            CornerRadius = 6;
        }

        /// <summary>可聚焦：参与 Tab 导航与左右键切换。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>主题前景色同时作用于普通/选中标签文字。</summary>
        /// <param name="color">前景色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
            SelectedForeground = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">内容区底色。</param>
        /// <param name="border">边框与分隔线色。</param>
        /// <param name="hover">标签条底色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            BorderBrush = border;
            TabBackground = hover;
        }

        /// <summary>把选中下标钳制到合法范围（空列表为 -1）。</summary>
        void NormalizeSelection() noexcept
        {
            if (Items.Count() == 0)
            {
                SelectedIndex = -1;
                return;
            }
            if (SelectedIndex < 0) { SelectedIndex = 0; }
            if (static_cast<SizeType>(SelectedIndex) >= Items.Count())
            {
                SelectedIndex = static_cast<Int32>(Items.Count()) - 1;
            }
        }

        /// <summary>选中指定标签。</summary>
        /// <param name="index">标签下标。</param>
        /// <returns>选中发生变化返回 true。</returns>
        bool SelectTab(Int32 index)
        {
            if (Items.Count() == 0) { return false; }
            if (index < 0) { index = 0; }
            if (static_cast<SizeType>(index) >= Items.Count())
            {
                index = static_cast<Int32>(Items.Count()) - 1;
            }
            if (index == SelectedIndex) { return false; }
            SelectedIndex = index;
            InvalidateVisual();
            (void)SelectedIndexChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>追加标签并返回其下标（空列表时自动选中）。</summary>
        /// <param name="title">标签文本。</param>
        /// <returns>新标签下标。</returns>
        Int32 AddTab(String title)
        {
            Items.PushBack(std::move(title));
            const Int32 index = static_cast<Int32>(Items.Count()) - 1;
            if (SelectedIndex < 0) { SelectedIndex = index; }
            InvalidateMeasure();
            InvalidateVisual();
            return index;
        }

        /// <summary>关闭指定标签并调整选中项。</summary>
        /// <param name="index">标签下标。</param>
        /// <returns>关闭成功返回 true。</returns>
        bool CloseTab(Int32 index)
        {
            if (index < 0 || static_cast<SizeType>(index) >= Items.Count())
            {
                return false;
            }
            Items.RemoveAt(index);
            if (static_cast<SizeType>(index) < static_cast<SizeType>(SelectedIndex))
            {
                --SelectedIndex;
            }
            else if (index == SelectedIndex)
            {
                SelectedIndex = index;
            }
            NormalizeSelection();
            InvalidateMeasure();
            InvalidateVisual();
            (void)TabClosed.Invoke(*this, index);
            return true;
        }

        /// <summary>单标签宽度：文字 + 内边距（可含关闭按钮），钳制到上下限。</summary>
        /// <param name="index">标签下标。</param>
        /// <returns>像素宽度。</returns>
        [[nodiscard]] Int32 TabWidth(Int32 index) const
        {
            if (index < 0 || static_cast<SizeType>(index) >= Items.Count()) { return 0; }
            const Int32 textWidth =
                GuiFontMetrics::MeasureWidth(Items[static_cast<SizeType>(index)].View(), 1);
            Int32 width = textWidth + (IsClosable ? 34 : 20);
            if (width < TabMinWidth) { width = TabMinWidth; }
            if (width > TabMaxWidth) { width = TabMaxWidth; }
            return width;
        }

        /// <summary>标签矩形（表面坐标）。</summary>
        /// <param name="index">标签下标。</param>
        /// <returns>标签矩形；越界为空。</returns>
        [[nodiscard]] UiRect TabRect(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Items.Count())
            {
                return UiRect();
            }
            Int32 x = finalRect.X;
            for (Int32 i = 0; i < index; ++i) { x += TabWidth(i); }
            return UiRect(x, finalRect.Y, TabWidth(index), TabHeight);
        }

        /// <summary>关闭按钮矩形（标签右侧的方形区域）。</summary>
        /// <param name="index">标签下标。</param>
        /// <returns>按钮矩形；不可关闭或越界时为空。</returns>
        [[nodiscard]] UiRect CloseButtonRect(Int32 index) const noexcept
        {
            if (!IsClosable) { return UiRect(); }
            const UiRect tab = TabRect(index);
            if (tab.Width <= 0) { return UiRect(); }
            const Int32 side = TabHeight - 12;
            return UiRect(tab.X + tab.Width - side - 8,
                          tab.Y + (TabHeight - side) / 2, side, side);
        }

        /// <summary>加号按钮矩形。</summary>
        /// <returns>按钮矩形；不可添加时为空。</returns>
        [[nodiscard]] UiRect AddButtonRect() const noexcept
        {
            if (!IsAddable) { return UiRect(); }
            Int32 x = finalRect.X;
            for (Int32 i = 0; i < static_cast<Int32>(Items.Count()); ++i)
            {
                x += TabWidth(i);
            }
            return UiRect(x, finalRect.Y, AddButtonWidth, TabHeight);
        }

        /// <summary>内容区矩形（标签条下方）。</summary>
        /// <returns>内容区。</returns>
        [[nodiscard]] UiRect ContentRect() const noexcept
        {
            const Int32 top = finalRect.Y + TabHeight;
            const Int32 height = finalRect.Height - TabHeight;
            return UiRect(finalRect.X, top, finalRect.Width,
                          height > 0 ? height : 0);
        }

        /// <summary>测量：标签总宽 + 加号；高度为标签条 + 内容最小高度。</summary>
        /// <param name="available">可用空间（忽略）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            NormalizeSelection();
            Int32 width = IsAddable ? AddButtonWidth : 0;
            for (Int32 i = 0; i < static_cast<Int32>(Items.Count()); ++i)
            {
                width += TabWidth(i);
            }
            if (width < 120) { width = 120; }
            const Int32 height = TabHeight +
                                 (ContentMinimumHeight > 0 ? ContentMinimumHeight : 0);
            return UiSize(width, height);
        }

        /// <summary>排列：记录最终矩形（内容由调用方绘制）。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>渲染：内容区、标签条、关闭叉与加号。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            NormalizeSelection();
            const UiRect strip(finalRect.X, finalRect.Y, finalRect.Width, TabHeight);
            context.FillRectangle(strip, TabBackground);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            for (Int32 i = 0; i < static_cast<Int32>(Items.Count()); ++i)
            {
                const UiRect tab = TabRect(i);
                const bool selected = i == SelectedIndex;
                context.FillRectangle(tab, selected ? SelectedTabBackground
                                                    : TabBackground);
                const String& title = Items[static_cast<SizeType>(i)];
                context.DrawText(title.View(), tab.X + 10,
                                 tab.Y + (TabHeight - textHeight) / 2,
                                 selected ? SelectedForeground : Foreground, 1);
                if (i + 1 < static_cast<Int32>(Items.Count()))
                {
                    context.FillRectangle(UiRect(tab.X + tab.Width - 1, tab.Y + 4, 1,
                                                 TabHeight - 8),
                                          BorderBrush);
                }
                if (IsClosable)
                {
                    const UiRect close = CloseButtonRect(i);
                    if (close.Width > 0)
                    {
                        const Drawing::Color color = selected ? SelectedForeground
                                                              : Foreground;
                        context.DrawLine(close.X + 3, close.Y + 3,
                                         close.X + close.Width - 3,
                                         close.Y + close.Height - 3, color);
                        context.DrawLine(close.X + close.Width - 3, close.Y + 3,
                                         close.X + 3, close.Y + close.Height - 3,
                                         color);
                    }
                }
            }
            if (IsAddable)
            {
                const UiRect add = AddButtonRect();
                const Int32 centerX = add.X + add.Width / 2;
                const Int32 centerY = add.Y + add.Height / 2;
                context.DrawLine(centerX - 4, centerY, centerX + 4, centerY, Foreground);
                context.DrawLine(centerX, centerY - 4, centerX, centerY + 4, Foreground);
            }
            context.FillHorizontalLine(finalRect.X, finalRect.Y + TabHeight - 1,
                                       finalRect.Width, BorderBrush);
        }

        /// <summary>按下：关闭按钮 → 关闭；标签 → 选中；加号 → 请求新增。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>命中标签条返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            for (Int32 i = 0; i < static_cast<Int32>(Items.Count()); ++i)
            {
                const UiRect close = CloseButtonRect(i);
                if (close.Width > 0 && close.Contains(args.Position))
                {
                    (void)CloseTab(i);
                    return true;
                }
                if (TabRect(i).Contains(args.Position))
                {
                    (void)SelectTab(i);
                    return true;
                }
            }
            if (AddButtonRect().Contains(args.Position))
            {
                (void)AddRequested.Invoke(*this);
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：左右/Home/End 切换、Delete 关闭当前、Insert 请求新增。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Left: return SelectTab(SelectedIndex - 1);
                case UiKey::Right: return SelectTab(SelectedIndex + 1);
                case UiKey::Home: return SelectTab(0);
                case UiKey::End:
                    return SelectTab(static_cast<Int32>(Items.Count()) - 1);
                case UiKey::Delete:
                    return IsClosable && CloseTab(SelectedIndex);
                case UiKey::Insert:
                    if (!IsAddable) { return false; }
                    (void)AddRequested.Invoke(*this);
                    return true;
                default:
                    return UiElement::OnKeyPressed(args);
            }
        }
    };
    /// <summary>命令栏条目：标签 + 是否可用。</summary>
    struct CommandBarItem final
    {
        /// <summary>显示文本。</summary>
        String Label;
        /// <summary>是否可用；禁用项被点击时不会触发回调。</summary>
        bool IsEnabled = true;
    };

    /// <summary>
    /// 命令栏：一排主要命令 + 右侧溢出按钮，溢出项通过下拉菜单呈现。
    /// 支持鼠标点击、左右键切换焦点、Enter/Space 执行、Esc 关闭菜单。
    /// </summary>
    class CommandBar final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "CommandBar"; }

        /// <summary>主要命令（直接显示在栏上）。</summary>
        Collections::List<CommandBarItem> PrimaryItems;
        /// <summary>溢出命令（显示在下拉菜单中）。</summary>
        Collections::List<CommandBarItem> SecondaryItems;
        /// <summary>条目高度，也是命令栏高度。</summary>
        Int32 ItemHeight = 32;
        /// <summary>主要条目的左右内边距。</summary>
        Int32 ItemPadding = 12;
        /// <summary>溢出按钮宽度。</summary>
        Int32 OverflowWidth = 32;
        /// <summary>溢出菜单是否展开。</summary>
        bool IsOverflowOpen = false;
        /// <summary>键盘焦点下标：0..PrimaryItems.Count()，最后一个为溢出按钮。</summary>
        Int32 FocusIndex = 0;
        /// <summary>溢出菜单中的高亮项（-1 表示无）。</summary>
        Int32 MenuIndex = -1;

        /// <summary>命令栏底色。</summary>
        Drawing::Color BarBackground = Drawing::Color::FromArgb(0xFFF3F3F3u);
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>禁用项前景色。</summary>
        Drawing::Color DisabledForeground = Drawing::Color::FromArgb(0xFFA0A0A0u);
        /// <summary>悬停底色。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0x22000000u);
        /// <summary>边框与菜单分隔线颜色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u);
        /// <summary>菜单底色。</summary>
        Drawing::Color MenuBackground = Drawing::Color::White;
        /// <summary>菜单项最小宽度。</summary>
        Int32 MenuMinWidth = 140;

        /// <summary>条目被执行（参数为条目与全局下标：主要项 0..N-1，溢出项 N+i）。</summary>
        DelegateList<void(CommandBar&, const CommandBarItem&, Int32)> ItemInvoked;

        /// <summary>构造：浅灰栏底、圆角 4。</summary>
        CommandBar()
        {
            Background = BarBackground;
            BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u);
            BorderThickness = 1;
            CornerRadius = 4;
        }

        /// <summary>可聚焦：参与 Tab 导航与键盘执行。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>主题前景色。</summary>
        /// <param name="color">前景色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override { Foreground = color; }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">底色。</param>
        /// <param name="border">边框色。</param>
        /// <param name="hover">悬停底色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            BarBackground = surface;
            Background = surface;
            BorderBrush = border;
            HoverBackground = hover;
        }

        /// <summary>主要条目宽度（文本 + 内边距）。</summary>
        /// <param name="index">主要条目下标。</param>
        /// <returns>像素宽度。</returns>
        [[nodiscard]] Int32 PrimaryWidth(Int32 index) const
        {
            if (index < 0 || static_cast<SizeType>(index) >= PrimaryItems.Count())
            {
                return 0;
            }
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(
                PrimaryItems[static_cast<SizeType>(index)].Label.View(), 1);
            return textWidth + ItemPadding * 2;
        }

        /// <summary>主要条目矩形。</summary>
        /// <param name="index">主要条目下标。</param>
        /// <returns>条目矩形；越界为空。</returns>
        [[nodiscard]] UiRect PrimaryRect(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= PrimaryItems.Count())
            {
                return UiRect();
            }
            Int32 x = finalRect.X;
            for (Int32 i = 0; i < index; ++i) { x += PrimaryWidth(i); }
            return UiRect(x, finalRect.Y, PrimaryWidth(index), ItemHeight);
        }

        /// <summary>溢出按钮矩形（栏右端）。</summary>
        /// <returns>按钮矩形。</returns>
        [[nodiscard]] UiRect OverflowRect() const noexcept
        {
            return UiRect(finalRect.X + finalRect.Width - OverflowWidth,
                          finalRect.Y, OverflowWidth, ItemHeight);
        }

        /// <summary>溢出菜单矩形。</summary>
        /// <returns>菜单矩形；无溢出项时高度为 0。</returns>
        [[nodiscard]] UiRect MenuRect() const noexcept
        {
            Int32 width = MenuMinWidth;
            for (const CommandBarItem& item : SecondaryItems)
            {
                const Int32 textWidth = GuiFontMetrics::MeasureWidth(item.Label.View(), 1);
                if (textWidth + 24 > width) { width = textWidth + 24; }
            }
            const Int32 height = ItemHeight * static_cast<Int32>(SecondaryItems.Count());
            return UiRect(finalRect.X + finalRect.Width - width,
                          finalRect.Y + ItemHeight, width, height);
        }

        /// <summary>溢出菜单项矩形。</summary>
        /// <param name="index">菜单项下标。</param>
        /// <returns>条目矩形；越界为空。</returns>
        [[nodiscard]] UiRect MenuItemRect(Int32 index) const noexcept
        {
            const UiRect menu = MenuRect();
            if (index < 0 || static_cast<SizeType>(index) >= SecondaryItems.Count())
            {
                return UiRect();
            }
            return UiRect(menu.X, menu.Y + index * ItemHeight, menu.Width, ItemHeight);
        }

        /// <summary>测量：主要条目总宽 + 溢出按钮，高度为条目高度。</summary>
        /// <param name="available">可用空间（忽略）。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            Int32 width = OverflowWidth;
            for (Int32 i = 0; i < static_cast<Int32>(PrimaryItems.Count()); ++i)
            {
                width += PrimaryWidth(i);
            }
            return UiSize(width < 80 ? 80 : width, ItemHeight);
        }

        /// <summary>排列：记录最终矩形（菜单自绘为浮层）。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            ClipToBounds = false;   // 菜单绘制在栏外
        }

        /// <summary>执行指定全局下标的命令（禁用项返回 false）。</summary>
        /// <param name="index">0..主要项数-1 为主要项，其后为溢出项。</param>
        /// <returns>命令被执行返回 true。</returns>
        bool Invoke(Int32 index)
        {
            const Int32 primaryCount = static_cast<Int32>(PrimaryItems.Count());
            const CommandBarItem* item = nullptr;
            if (index >= 0 && index < primaryCount)
            {
                item = &PrimaryItems[static_cast<SizeType>(index)];
            }
            else if (index >= primaryCount &&
                     static_cast<SizeType>(index - primaryCount) < SecondaryItems.Count())
            {
                item = &SecondaryItems[static_cast<SizeType>(index - primaryCount)];
            }
            if (item == nullptr || !item->IsEnabled) { return false; }
            (void)ItemInvoked.Invoke(*this, *item, index);
            return true;
        }

        /// <summary>渲染：栏底、主要条目、溢出按钮与可选的菜单。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRectangle(UiRect(finalRect.X, finalRect.Y, finalRect.Width,
                                         ItemHeight), BarBackground);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            for (Int32 i = 0; i < static_cast<Int32>(PrimaryItems.Count()); ++i)
            {
                const UiRect rect = PrimaryRect(i);
                const CommandBarItem& item = PrimaryItems[static_cast<SizeType>(i)];
                if (i == FocusIndex) { context.FillRectangle(rect, HoverBackground); }
                const Int32 textWidth = GuiFontMetrics::MeasureWidth(item.Label.View(), 1);
                context.DrawText(item.Label.View(),
                                 rect.X + (rect.Width - textWidth) / 2,
                                 rect.Y + (ItemHeight - textHeight) / 2,
                                 item.IsEnabled ? Foreground : DisabledForeground, 1);
            }
            const UiRect overflow = OverflowRect();
            if (FocusIndex == static_cast<Int32>(PrimaryItems.Count()))
            {
                context.FillRectangle(overflow, HoverBackground);
            }
            const Int32 dotsY = overflow.Y + ItemHeight / 2;
            const Int32 dotsX = overflow.X + overflow.Width / 2;
            for (Int32 dot = -1; dot <= 1; ++dot)
            {
                context.FillRectangle(UiRect(dotsX + dot * 5 - 1, dotsY - 1, 2, 2),
                                      Foreground);
            }
            if (!IsOverflowOpen || SecondaryItems.Count() == 0) { return; }
            const UiRect menu = MenuRect();
            context.FillRectangle(menu, MenuBackground);
            context.DrawRectangleOutline(menu, BorderBrush);
            for (Int32 i = 0; i < static_cast<Int32>(SecondaryItems.Count()); ++i)
            {
                const UiRect itemRect = MenuItemRect(i);
                if (i == MenuIndex) { context.FillRectangle(itemRect, HoverBackground); }
                const CommandBarItem& item = SecondaryItems[static_cast<SizeType>(i)];
                context.DrawText(item.Label.View(), itemRect.X + 12,
                                 itemRect.Y + (ItemHeight - textHeight) / 2,
                                 item.IsEnabled ? Foreground : DisabledForeground, 1);
            }
        }

        /// <summary>按下：菜单项/溢出按钮/主要条目。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>命中命令栏返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (IsOverflowOpen)
            {
                for (Int32 i = 0; i < static_cast<Int32>(SecondaryItems.Count()); ++i)
                {
                    if (MenuItemRect(i).Contains(args.Position))
                    {
                        IsOverflowOpen = false;
                        MenuIndex = -1;
                        (void)Invoke(static_cast<Int32>(PrimaryItems.Count()) + i);
                        InvalidateVisual();
                        return true;
                    }
                }
            }
            if (OverflowRect().Contains(args.Position))
            {
                if (SecondaryItems.Count() > 0)
                {
                    IsOverflowOpen = !IsOverflowOpen;
                    MenuIndex = IsOverflowOpen ? 0 : -1;
                    InvalidateVisual();
                }
                return true;
            }
            for (Int32 i = 0; i < static_cast<Int32>(PrimaryItems.Count()); ++i)
            {
                if (PrimaryRect(i).Contains(args.Position))
                {
                    FocusIndex = i;
                    (void)Invoke(i);
                    return true;
                }
            }
            if (IsOverflowOpen)
            {
                IsOverflowOpen = false;
                MenuIndex = -1;
                InvalidateVisual();
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：左右切换焦点、Enter/Space 执行、上下选择菜单、Esc 关闭。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const Int32 focusMax = static_cast<Int32>(PrimaryItems.Count());
            switch (args.Key)
            {
                case UiKey::Left:
                    if (FocusIndex > 0) { --FocusIndex; InvalidateVisual(); }
                    return true;
                case UiKey::Right:
                    if (FocusIndex < focusMax) { ++FocusIndex; InvalidateVisual(); }
                    return true;
                case UiKey::Enter:
                case UiKey::Space:
                    if (IsOverflowOpen && SecondaryItems.Count() > 0)
                    {
                        const Int32 menuIndex = MenuIndex < 0 ? 0 : MenuIndex;
                        IsOverflowOpen = false;
                        MenuIndex = -1;
                        InvalidateVisual();
                        return Invoke(static_cast<Int32>(PrimaryItems.Count()) +
                                      menuIndex);
                    }
                    if (FocusIndex >= static_cast<Int32>(PrimaryItems.Count()) &&
                        SecondaryItems.Count() > 0)
                    {
                        IsOverflowOpen = true;
                        MenuIndex = 0;
                        InvalidateVisual();
                        return true;
                    }
                    return Invoke(FocusIndex);
                case UiKey::Down:
                    if (IsOverflowOpen && SecondaryItems.Count() > 0)
                    {
                        MenuIndex = (MenuIndex + 1) %
                                    static_cast<Int32>(SecondaryItems.Count());
                        InvalidateVisual();
                        return true;
                    }
                    return false;
                case UiKey::Up:
                    if (IsOverflowOpen && SecondaryItems.Count() > 0)
                    {
                        const Int32 count = static_cast<Int32>(SecondaryItems.Count());
                        MenuIndex = (MenuIndex - 1 + count) % count;
                        InvalidateVisual();
                        return true;
                    }
                    return false;
                case UiKey::Escape:
                    if (!IsOverflowOpen) { return false; }
                    IsOverflowOpen = false;
                    MenuIndex = -1;
                    InvalidateVisual();
                    return true;
                default:
                    return UiElement::OnKeyPressed(args);
            }
        }
    };
    // ========================================================================
    //  SelectorBar
    // ========================================================================
    /// <summary>
    /// 选择条：等宽分段选择器，选中项带圆角高亮与底部指示条。
    /// 支持鼠标点击、左右方向键、Home/End 与 Enter/Space。
    /// </summary>
    class SelectorBar final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "SelectorBar"; }

        /// <summary>分段文本（按顺序排列）。</summary>
        Collections::List<String> Items;
        /// <summary>当前选中下标（空列表为 -1）。</summary>
        Int32 SelectedIndex = 0;
        /// <summary>选择条高度。</summary>
        Int32 BarHeight = 32;
        /// <summary>单个分段的最小宽度（用于测量）。</summary>
        Int32 MinItemWidth = 72;
        /// <summary>高亮块圆角。</summary>
        Int32 CornerRadius = 4;
        /// <summary>底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFFF3F3F3u);
        /// <summary>选中分段底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::White;
        /// <summary>普通分段文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF606060u);
        /// <summary>选中分段文字色。</summary>
        Drawing::Color SelectedForeground = Drawing::Color::Black;
        /// <summary>选中项底部指示条颜色。</summary>
        Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>选中项变化（参数为新下标）。</summary>
        DelegateList<void(SelectorBar&, Int32)> SelectedIndexChanged;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>把选中下标钳制到合法范围（空列表为 -1）。</summary>
        void NormalizeSelection() noexcept
        {
            if (Items.Count() == 0) { SelectedIndex = -1; return; }
            if (SelectedIndex < 0) { SelectedIndex = 0; }
            if (static_cast<SizeType>(SelectedIndex) >= Items.Count())
            {
                SelectedIndex = static_cast<Int32>(Items.Count()) - 1;
            }
        }

        /// <summary>选中指定分段。</summary>
        /// <param name="index">分段下标；越界时钳制到首尾。</param>
        /// <returns>选中发生变化返回 true。</returns>
        bool Select(Int32 index)
        {
            if (Items.Count() == 0) { return false; }
            if (index < 0) { index = 0; }
            if (static_cast<SizeType>(index) >= Items.Count())
            {
                index = static_cast<Int32>(Items.Count()) - 1;
            }
            if (index == SelectedIndex) { return false; }
            SelectedIndex = index;
            InvalidateVisual();
            (void)SelectedIndexChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>单个分段矩形（等分宽度，最后一个吸收余数）。</summary>
        /// <param name="index">分段下标。</param>
        /// <returns>分段矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ItemRect(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count <= 0 || index < 0 || index >= count) { return UiRect(); }
            const Int32 baseWidth = finalRect.Width / count;
            const Int32 x = finalRect.X + index * baseWidth;
            const Int32 width = index == count - 1
                                    ? finalRect.X + finalRect.Width - x
                                    : baseWidth;
            return UiRect(x, finalRect.Y, width, finalRect.Height);
        }

        /// <summary>选中项底部指示条矩形。</summary>
        /// <returns>指示条矩形；无选中项时为空矩形。</returns>
        [[nodiscard]] UiRect IndicatorRect() const noexcept
        {
            const UiRect item = ItemRect(SelectedIndex);
            if (item.IsEmpty()) { return UiRect(); }
            return UiRect(item.X + 8, item.Y + item.Height - 3,
                          item.Width - 16, 2);
        }

        /// <summary>测量：按分段数与最小宽度得到期望宽度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 count = Items.Count() == 0 ? 1 : static_cast<Int32>(Items.Count());
            return UiSize(count * MinItemWidth, BarHeight);
        }

        /// <summary>布局：记录最终矩形并钳制选中项。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            NormalizeSelection();
        }

        /// <summary>渲染：底色、选中高亮、文字与指示条。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRoundedRectangle(finalRect, Background, CornerRadius);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect item = ItemRect(index);
                if (item.IsEmpty()) { continue; }
                const bool selected = index == SelectedIndex;
                if (selected)
                {
                    context.FillRoundedRectangle(
                        UiRect(item.X + 2, item.Y + 2, item.Width - 4, item.Height - 4),
                        SelectedBackground, CornerRadius);
                }
                const String& label = Items[static_cast<SizeType>(index)];
                const Int32 textWidth = static_cast<Int32>(label.Length()) * 6;
                context.DrawText(label.View(), item.X + (item.Width - textWidth) / 2,
                                 item.Y + (item.Height - textHeight) / 2,
                                 selected ? SelectedForeground : Foreground, 1);
            }
            const UiRect indicator = IndicatorRect();
            if (!indicator.IsEmpty())
            {
                context.FillRoundedRectangle(indicator, IndicatorColor,
                                             indicator.Height / 2);
            }
        }

        /// <summary>鼠标点击：命中分段即选中。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>命中分段返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                if (ItemRect(index).Contains(args.Position))
                {
                    (void)Select(index);
                    return true;
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：左右切换、Home/End 到端点。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Left: return Select(SelectedIndex - 1);
                case UiKey::Right: return Select(SelectedIndex + 1);
                case UiKey::Home: return Select(0);
                case UiKey::End:
                    return Select(static_cast<Int32>(Items.Count()) - 1);
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>主题前景色同时作用于普通/选中文字。</summary>
        /// <param name="color">前景色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
            SelectedForeground = color;
        }

        /// <summary>主题表面色：底色、选中块与边框。</summary>
        /// <param name="surface">底色。</param>
        /// <param name="border">边框/指示条色。</param>
        /// <param name="hover">选中块底色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            IndicatorColor = border;
            SelectedBackground = hover;
        }
    };

    // ========================================================================
    //  RadioButtons
    // ========================================================================
    /// <summary>
    /// 单选按钮组：垂直排列的选项列表，同一时刻最多一个选中。
    /// 支持鼠标点击、上下方向键、Home/End 与 Space。
    /// </summary>
    class RadioButtons final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "RadioButtons"; }

        /// <summary>选项文本（按顺序排列）。</summary>
        Collections::List<String> Items;
        /// <summary>当前选中下标（-1 = 未选中）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>单行高度。</summary>
        Int32 ItemHeight = 28;
        /// <summary>行间距。</summary>
        Int32 Spacing = 4;
        /// <summary>圆形指示器直径。</summary>
        Int32 IndicatorSize = 14;
        /// <summary>文字与指示器之间的间距。</summary>
        Int32 TextGap = 8;
        /// <summary>底色（未选中圆环内部用它填充）。</summary>
        Drawing::Color Background = Drawing::Color::White;
        /// <summary>普通文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF303030u);
        /// <summary>选中文字色。</summary>
        Drawing::Color SelectedForeground = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>圆环与选中圆点颜色。</summary>
        Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>未选中圆环颜色。</summary>
        Drawing::Color UnselectedIndicatorColor = Drawing::Color::FromArgb(0xFF8A8A8Au);
        /// <summary>选中项变化（参数为新下标，-1 表示清空）。</summary>
        DelegateList<void(RadioButtons&, Int32)> SelectionChanged;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>选中指定选项。</summary>
        /// <param name="index">选项下标；-1 表示清空选择。</param>
        /// <returns>选中发生变化返回 true。</returns>
        bool Select(Int32 index)
        {
            if (index < -1) { return false; }
            if (index >= 0 && static_cast<SizeType>(index) >= Items.Count())
            {
                return false;
            }
            if (index == SelectedIndex) { return false; }
            SelectedIndex = index;
            InvalidateVisual();
            (void)SelectionChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>追加一个选项并返回其下标。</summary>
        /// <param name="label">选项文本。</param>
        /// <returns>新选项下标。</returns>
        Int32 AddItem(String label)
        {
            Items.PushBack(std::move(label));
            InvalidateMeasure();
            InvalidateVisual();
            return static_cast<Int32>(Items.Count()) - 1;
        }

        /// <summary>选项矩形（含指示器与文字区域）。</summary>
        /// <param name="index">选项下标。</param>
        /// <returns>选项矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ItemRect(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count <= 0 || index < 0 || index >= count) { return UiRect(); }
            const Int32 stride = ItemHeight + (Spacing > 0 ? Spacing : 0);
            return UiRect(finalRect.X, finalRect.Y + index * stride,
                          finalRect.Width, ItemHeight);
        }

        /// <summary>圆形指示器矩形。</summary>
        /// <param name="index">选项下标。</param>
        /// <returns>指示器矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect IndicatorRect(Int32 index) const noexcept
        {
            const UiRect item = ItemRect(index);
            if (item.IsEmpty()) { return UiRect(); }
            const Int32 top = item.Y + (item.Height - IndicatorSize) / 2;
            return UiRect(item.X + 2, top, IndicatorSize, IndicatorSize);
        }

        /// <summary>测量：按选项数与行高计算期望高度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            Int32 height = 0;
            if (count > 0)
            {
                height = count * ItemHeight + (count - 1) * (Spacing > 0 ? Spacing : 0);
            }
            return UiSize(available.Width, height);
        }

        /// <summary>布局：记录最终矩形。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>渲染：圆环、选中圆点与文字。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect item = ItemRect(index);
                if (item.IsEmpty()) { continue; }
                const bool selected = index == SelectedIndex;
                const UiRect ring = IndicatorRect(index);
                context.FillEllipse(ring, selected ? IndicatorColor
                                                   : UnselectedIndicatorColor);
                const UiRect inner(ring.X + 2, ring.Y + 2,
                                   ring.Width - 4, ring.Height - 4);
                context.FillEllipse(inner, Background);
                if (selected)
                {
                    const UiRect dot(ring.X + ring.Width / 2 - 3,
                                     ring.Y + ring.Height / 2 - 3, 6, 6);
                    context.FillEllipse(dot, IndicatorColor);
                }
                const String& label = Items[static_cast<SizeType>(index)];
                context.DrawText(label.View(), ring.X + ring.Width + TextGap,
                                 item.Y + (item.Height - textHeight) / 2,
                                 selected ? SelectedForeground : Foreground, 1);
            }
        }

        /// <summary>鼠标点击：命中选项即选中。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>命中选项返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                if (ItemRect(index).Contains(args.Position))
                {
                    (void)Select(index);
                    return true;
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：上下切换、Home/End 到端点、Space 选中当前项。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Up: return Select(SelectedIndex <= 0 ? 0 : SelectedIndex - 1);
                case UiKey::Down:
                    return Select(SelectedIndex + 1 < static_cast<Int32>(Items.Count())
                                      ? SelectedIndex + 1
                                      : static_cast<Int32>(Items.Count()) - 1);
                case UiKey::Home: return Select(0);
                case UiKey::End:
                    return Select(static_cast<Int32>(Items.Count()) - 1);
                case UiKey::Space:
                    return SelectedIndex < 0 && Items.Count() > 0
                               ? Select(0)
                               : false;
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">文字与选中指示器颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
            SelectedForeground = color;
            IndicatorColor = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">圆环内部底色。</param>
        /// <param name="border">未选中圆环颜色。</param>
        /// <param name="hover">选中文字颜色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            UnselectedIndicatorColor = border;
            SelectedForeground = hover;
        }
    };

    // ========================================================================
    //  AnnotatedScrollBar
    // ========================================================================
    /// <summary>
    /// 带注释的垂直滚动条：轨道、滑块与若干注释刻度（例如搜索结果或错误位置）。
    /// 支持点击轨道跳转、滚轮、上下方向键、PageUp/PageDown 与 Home/End。
    /// </summary>
    class AnnotatedScrollBar final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "AnnotatedScrollBar"; }

        /// <summary>最小值。</summary>
        Int32 Minimum = 0;
        /// <summary>最大值（小于 Minimum 时按交换后的区间处理）。</summary>
        Int32 Maximum = 100;
        /// <summary>当前值。</summary>
        Int32 Value = 0;
        /// <summary>键盘/滚轮的小步长。</summary>
        Int32 SmallChange = 1;
        /// <summary>PageUp/PageDown 的大步长。</summary>
        Int32 LargeChange = 10;
        /// <summary>轨道宽度。</summary>
        Int32 TrackWidth = 12;
        /// <summary>滑块高度。</summary>
        Int32 ThumbHeight = 24;
        /// <summary>注释刻度宽度。</summary>
        Int32 AnnotationWidth = 4;
        /// <summary>轨道底色。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFFE5E5E5u);
        /// <summary>滑块颜色。</summary>
        Drawing::Color ThumbColor = Drawing::Color::FromArgb(0xFF8A8A8Au);
        /// <summary>注释刻度颜色。</summary>
        Drawing::Color AnnotationColor = Drawing::Color::FromArgb(0xFFE81123u);
        /// <summary>注释值列表（应位于 [Minimum, Maximum] 内）。</summary>
        Collections::List<Int32> Annotations;
        /// <summary>值变化（参数为新值）。</summary>
        DelegateList<void(AnnotatedScrollBar&, Int32)> ValueChanged;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>添加注释值并刷新。</summary>
        /// <param name="value">注释对应的值。</param>
        void AddAnnotation(Int32 value)
        {
            Annotations.PushBack(value);
            InvalidateVisual();
        }

        /// <summary>设置当前值（自动钳制到区间）。</summary>
        /// <param name="value">目标值。</param>
        /// <returns>值发生变化返回 true。</returns>
        bool SetValue(Int32 value)
        {
            const Int32 lower = Minimum < Maximum ? Minimum : Maximum;
            const Int32 upper = Minimum < Maximum ? Maximum : Minimum;
            if (value < lower) { value = lower; }
            if (value > upper) { value = upper; }
            if (value == Value) { return false; }
            Value = value;
            InvalidateVisual();
            (void)ValueChanged.Invoke(*this, value);
            return true;
        }

        /// <summary>按步长调整当前值。</summary>
        /// <param name="delta">增量（可正可负）。</param>
        /// <returns>值发生变化返回 true。</returns>
        bool StepBy(Int32 delta) { return SetValue(Value + delta); }

        /// <summary>轨道矩形（在最终矩形中水平居中）。</summary>
        /// <returns>轨道矩形。</returns>
        [[nodiscard]] UiRect TrackRect() const noexcept
        {
            const Int32 width = TrackWidth > 0 ? TrackWidth : 1;
            return UiRect(finalRect.X + (finalRect.Width - width) / 2, finalRect.Y,
                          width, finalRect.Height);
        }

        /// <summary>值到轨道像素的映射（0 在顶部）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>轨道内的 Y 坐标。</returns>
        [[nodiscard]] Int32 ValueToY(Int32 value) const noexcept
        {
            const UiRect track = TrackRect();
            const Int32 lower = Minimum < Maximum ? Minimum : Maximum;
            const Int32 upper = Minimum < Maximum ? Maximum : Minimum;
            if (upper == lower || track.Height <= 0) { return track.Y; }
            if (value < lower) { value = lower; }
            if (value > upper) { value = upper; }
            const Int32 span = upper - lower;
            return track.Y + static_cast<Int32>(
                                 (static_cast<Int64>(value - lower) * track.Height) / span);
        }

        /// <summary>滑块矩形。</summary>
        /// <returns>滑块矩形。</returns>
        [[nodiscard]] UiRect ThumbRect() const noexcept
        {
            const UiRect track = TrackRect();
            const Int32 height = ThumbHeight > track.Height ? track.Height : ThumbHeight;
            Int32 y = ValueToY(Value) - height / 2;
            if (y < track.Y) { y = track.Y; }
            if (y + height > track.Y + track.Height)
            {
                y = track.Y + track.Height - height;
            }
            return UiRect(track.X, y, track.Width, height);
        }

        /// <summary>第 index 个注释的刻度矩形。</summary>
        /// <param name="index">注释下标。</param>
        /// <returns>刻度矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect AnnotationRect(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Annotations.Count())
            {
                return UiRect();
            }
            const UiRect track = TrackRect();
            const Int32 width = AnnotationWidth > 0 ? AnnotationWidth : 1;
            const Int32 y = ValueToY(Annotations[static_cast<SizeType>(index)]);
            return UiRect(track.X - width, y, track.Width + width * 2, 2);
        }

        /// <summary>测量：固定轨道宽度，高度取可用高度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 width = (TrackWidth > 0 ? TrackWidth : 1) + 8;
            const Int32 height = available.Height > 0 ? available.Height : 120;
            return UiSize(width, height);
        }

        /// <summary>布局：记录最终矩形并钳制当前值。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            (void)SetValue(Value);
        }

        /// <summary>渲染：轨道、注释刻度与滑块。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect track = TrackRect();
            context.FillRoundedRectangle(track, TrackColor, track.Width / 2);
            for (Int32 index = 0; index < static_cast<Int32>(Annotations.Count()); ++index)
            {
                const UiRect tick = AnnotationRect(index);
                if (!tick.IsEmpty()) { context.FillRectangle(tick, AnnotationColor); }
            }
            const UiRect thumb = ThumbRect();
            context.FillRoundedRectangle(thumb, ThumbColor, thumb.Width / 2);
        }

        /// <summary>鼠标点击：按点击位置换算值（点击滑块时保持不变）。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>命中轨道返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            if (ThumbRect().Contains(args.Position)) { return true; }
            const UiRect track = TrackRect();
            if (!track.Contains(args.Position)) { return UiElement::OnMousePressed(args); }
            const Int32 lower = Minimum < Maximum ? Minimum : Maximum;
            const Int32 upper = Minimum < Maximum ? Maximum : Minimum;
            if (upper == lower || track.Height <= 0) { return true; }
            const Int32 offset = args.Position.Y - track.Y;
            const Int32 value = lower + static_cast<Int32>(
                                            (static_cast<Int64>(offset) * (upper - lower)) /
                                            track.Height);
            (void)SetValue(value);
            return true;
        }

        /// <summary>键盘：上下小步、PageUp/PageDown 大步、Home/End 到端点。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Up: return StepBy(SmallChange);
                case UiKey::Down: return StepBy(-SmallChange);
                case UiKey::PageUp: return StepBy(LargeChange);
                case UiKey::PageDown: return StepBy(-LargeChange);
                case UiKey::Home: return SetValue(Minimum < Maximum ? Minimum : Maximum);
                case UiKey::End: return SetValue(Minimum < Maximum ? Maximum : Minimum);
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>滚轮：向上增大、向下减小。</summary>
        /// <param name="args">滚轮事件参数。</param>
        /// <returns>值发生变化返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            return StepBy(args.Delta > 0 ? SmallChange : -SmallChange);
        }

        /// <summary>主题前景色：作用于滑块。</summary>
        /// <param name="color">滑块颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            ThumbColor = color;
        }

        /// <summary>主题表面色：轨道与注释。</summary>
        /// <param name="surface">轨道颜色。</param>
        /// <param name="border">滑轨边框色（未使用）。</param>
        /// <param name="hover">悬停色（未使用）。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            TrackColor = surface;
            (void)border;
            (void)hover;
        }
    };

    // ========================================================================
    //  SelectableTextBlock
    // ========================================================================
    /// <summary>只读文本块；支持鼠标拖选、键盘复制与选区高亮。</summary>
    class SelectableTextBlock final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override
        {
            return "SelectableTextBlock";
        }

        /// <summary>文本内容。</summary>
        String Text;
        /// <summary>选区起点（字符下标，含）。</summary>
        SizeType SelectionStart = 0;
        /// <summary>选区长度（字符数）。</summary>
        SizeType SelectionLength = 0;
        /// <summary>选区底色。</summary>
        Drawing::Color SelectionBackground = Drawing::Color::FromArgb(0x50007ACCu);
        /// <summary>文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u);
        /// <summary>字号缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>请求复制选中文本（参数为文本）。</summary>
        DelegateList<void(SelectableTextBlock&, const String&)> CopyRequested;

        /// <summary>可聚焦（Ctrl+C 复制）。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>当前选中的文本。</summary>
        [[nodiscard]] String SelectedText() const noexcept
        {
            if (SelectionLength == 0 || SelectionStart >= Text.Length()) { return String(); }
            const SizeType length = SelectionLength < Text.Length() - SelectionStart
                                        ? SelectionLength
                                        : Text.Length() - SelectionStart;
            return String(Text.Data() + SelectionStart, length);
        }

        /// <summary>清空选区。</summary>
        void ClearSelection() noexcept { SelectionStart = 0; SelectionLength = 0; }

        /// <summary>全选。</summary>
        void SelectAll() noexcept
        {
            SelectionStart = 0;
            SelectionLength = Text.Length();
        }

        /// <summary>期望尺寸为文本度量（受可用宽度限制）。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 width = GuiFontMetrics::MeasureWidth(Text.View(), FontScale);
            const Int32 height = GuiFontMetrics::MeasureHeight(FontScale);
            return UiSize(width < available.Width ? width : available.Width, height);
        }

        /// <summary>保存最终矩形。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>字符下标对应的像素 X。</summary>
        /// <param name="index">字符下标。</param>
        /// <returns>相对控件左边的像素 X。</returns>
        [[nodiscard]] Int32 CharOffsetX(SizeType index) const noexcept
        {
            if (index == 0 || Text.IsEmpty()) { return 0; }
            const SizeType count = index < Text.Length() ? index : Text.Length();
            Int32 offset = 0;
            for (SizeType position = 0; position < count; ++position)
            {
                offset += GuiFontMetrics::MeasureWidth(
                    StringView(Text.Data() + position, 1), FontScale);
            }
            return offset;
        }

        /// <summary>像素 X 对应的字符下标。</summary>
        /// <param name="x">相对控件左边的像素 X。</param>
        /// <returns>字符下标。</returns>
        [[nodiscard]] SizeType IndexAtX(Int32 x) const noexcept
        {
            if (x <= 0 || Text.IsEmpty()) { return 0; }
            // 单次线性扫描：CharOffsetX 每次重新测前缀是 O(n^2)，这里只测当前字符
            Int32 offset = 0;
            const SizeType TextLength = Text.Length();
            for (SizeType index = 0; index < TextLength; ++index)
            {
                offset += GuiFontMetrics::MeasureWidth(
                    StringView(Text.Data() + index, 1), FontScale);
                if (offset > x) { return index; }
            }
            return Text.Length();
        }

        /// <summary>渲染文本与选区。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            const Int32 y = finalRect.Y + (finalRect.Height - textHeight) / 2;
            if (SelectionLength > 0 && SelectionStart < Text.Length())
            {
                const SizeType end = SelectionStart + SelectionLength < Text.Length()
                                         ? SelectionStart + SelectionLength
                                         : Text.Length();
                const Int32 x0 = finalRect.X + CharOffsetX(SelectionStart);
                const Int32 x1 = finalRect.X + CharOffsetX(end);
                context.FillRectangle(UiRect(x0, y, x1 - x0, textHeight),
                                      SelectionBackground);
            }
            context.DrawText(Text.View(), finalRect.X, y, Foreground, FontScale);
        }

        /// <summary>按下时设定选区锚点。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            anchorIndex = IndexAtX(args.Position.X - finalRect.X);
            SelectionStart = anchorIndex;
            SelectionLength = 0;
            selecting = true;
            return true;
        }

        /// <summary>拖动时更新选区。</summary>
        /// <param name="args">鼠标移动参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            if (!selecting) { return UiElement::OnMouseMove(args); }
            const SizeType current = IndexAtX(args.Position.X - finalRect.X);
            const SizeType low = current < anchorIndex ? current : anchorIndex;
            const SizeType high = current > anchorIndex ? current : anchorIndex;
            SelectionStart = low;
            SelectionLength = high - low;
            return true;
        }

        /// <summary>释放左键结束拖选。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>处理过选区返回 true。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool handled = UiElement::OnMouseReleased(args);
            const bool wasSelecting = selecting;
            selecting = false;
            return wasSelecting || handled;
        }

        /// <summary>Ctrl+C 复制选区、Escape 清空选区。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            const bool control = HasModifier(args.Modifiers, GuiModifierKeys::Control);
            if (control && args.Key == UiKey::Home)
            {
                SelectionStart = 0;
                SelectionLength = Text.Length();
                return true;
            }
            if (control && args.Key == UiKey::End)
            {
                SelectionStart = 0;
                SelectionLength = Text.Length();
                return true;
            }
            if (control && (args.Character == 'c' || args.Character == 'C') &&
                !SelectedText().IsEmpty())
            {
                (void)CopyRequested.Invoke(*this, SelectedText());
                return true;
            }
            if (args.Key == UiKey::Escape)
            {
                ClearSelection();
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

    private:
        SizeType anchorIndex = 0;
        bool selecting = false;
    };


    // ========================================================================
    //  ContentDialog
    // ========================================================================
    /// <summary>模态内容对话框：遮罩 + 标题 + 内容 + 三个标准按钮。</summary>
    class ContentDialog final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override
        {
            return "ContentDialog";
        }

        /// <summary>对话框关闭方式。</summary>
        enum class DialogResult : UInt8
        {
            /// <summary>尚未关闭。</summary>
            None,
            /// <summary>主按钮。</summary>
            Primary,
            /// <summary>次按钮。</summary>
            Secondary,
            /// <summary>关闭按钮/Escape。</summary>
            Close
        };

        /// <summary>标题。</summary>
        String Title;
        /// <summary>主按钮文本（空 = 不显示）。</summary>
        String PrimaryButtonText = String("确定");
        /// <summary>次按钮文本（空 = 不显示）。</summary>
        String SecondaryButtonText = String("取消");
        /// <summary>关闭按钮文本（空 = 不显示）。</summary>
        String CloseButtonText;
        /// <summary>是否显示。</summary>
        bool IsOpen = false;
        /// <summary>对话框宽度（0 = 400）。</summary>
        Int32 DialogWidth = 400;
        /// <summary>最小高度。</summary>
        Int32 MinDialogHeight = 140;
        /// <summary>按钮高度。</summary>
        Int32 ButtonHeight = 32;
        /// <summary>遮罩颜色。</summary>
        Drawing::Color DimBrush = Drawing::Color::FromArgb(0x99000000u);
        /// <summary>面板底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>面板边框色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u);
        /// <summary>主按钮底色。</summary>
        Drawing::Color PrimaryButtonBackground = Drawing::Color::FromArgb(0xFF0078D4u);
        /// <summary>最近一次结果。</summary>
        DialogResult Result = DialogResult::None;
        /// <summary>关闭通知（参数为结果）。</summary>
        DelegateList<void(ContentDialog&, DialogResult)> Closed;
        /// <summary>主按钮点击。</summary>
        DelegateList<void(ContentDialog&)> PrimaryButtonClick;
        /// <summary>次按钮点击。</summary>
        DelegateList<void(ContentDialog&)> SecondaryButtonClick;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>设置内容元素（接管所有权）。</summary>
        /// <param name="content">内容。</param>
        void SetContent(UiElement* content)
        {
            if (content == nullptr || ChildCount() > 0) { return; }
            AddChild(content);
            InvalidateMeasure();
        }

        /// <summary>内容元素。</summary>
        [[nodiscard]] UiElement* Content() const noexcept
        {
            return ChildCount() > 0 ? GetChildAt(0) : nullptr;
        }

        /// <summary>显示对话框。</summary>
        void Show()
        {
            if (IsOpen) { return; }
            Result = DialogResult::None;
            IsOpen = true;
            focusedButton = 0;
            Arrange(GetFinalRect());
        }

        /// <summary>按结果关闭。</summary>
        /// <param name="result">关闭方式。</param>
        void Hide(DialogResult result)
        {
            if (!IsOpen) { return; }
            Result = result;
            IsOpen = false;
            (void)Closed.Invoke(*this, result);
        }

        /// <summary>对话框面板矩形。</summary>
        [[nodiscard]] UiRect PanelRect() const noexcept
        {
            const UiRect rect = GetFinalRect();
            const Int32 width = DialogWidth > 0 && DialogWidth < rect.Width
                                    ? DialogWidth
                                    : (rect.Width > 40 ? rect.Width - 40 : rect.Width);
            const Int32 height = MinDialogHeight > 0 ? MinDialogHeight : 1;
            const Int32 x = rect.X + (rect.Width - width) / 2;
            const Int32 y = rect.Y + (rect.Height - height) / 2;
            return UiRect(x, y, width, height);
        }

        /// <summary>可见按钮矩形（按下标 0..ButtonCount()-1 的排列顺序）。</summary>
        /// <param name="index">可见按钮下标（非主/次/关闭的语义下标）。</param>
        /// <returns>矩形；越界或没有按钮时宽高为 0。</returns>
        [[nodiscard]] UiRect ButtonRect(Int32 index) const noexcept
        {
            const UiRect panel = PanelRect();
            const Int32 count = ButtonCount();
            if (count <= 0 || index < 0 || index >= count) { return UiRect(); }
            const Int32 buttonWidth = panel.Width / (count + 1);
            const Int32 height = ButtonHeight > 0 ? ButtonHeight : 1;
            const Int32 y = panel.Y + panel.Height - height - 10;
            return UiRect(panel.X + panel.Width - (index + 1) * (buttonWidth + 8) + 4,
                          y, buttonWidth, height);
        }

        /// <summary>对话框铺满表面。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            return UiSize(available.Width, available.Height);
        }

        /// <summary>排列内容与按钮区域。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            if (!IsOpen || Content() == nullptr) { return; }
            const UiRect panel = PanelRect();
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            const Int32 top = panel.Y + 12 + textHeight + 8;
            const Int32 bottom = panel.Y + panel.Height - ButtonHeight - 18;
            Content()->Arrange(UiRect(panel.X + 12, top, panel.Width - 24,
                                      bottom > top ? bottom - top : 0));
        }

        /// <summary>渲染遮罩、面板、标题、内容与按钮。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            if (!IsOpen || Visibility != UiVisibility::Visible) { return; }
            context.FillRectangle(GetFinalRect(), DimBrush);
            const UiRect panel = PanelRect();
            context.FillRoundedRectangle(panel, Background, 8);
            context.DrawRoundedRectangleOutline(panel, BorderBrush, 8, 1);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            context.DrawText(Title.View(), panel.X + 12, panel.Y + 12, Foreground, 1);
            if (UiElement* content = Content())
            {
                context.PushClip(panel);
                content->RenderSelfAndChildren(context);
                context.PopClip();
            }
            DrawButton(context, VisibleSlot(0), PrimaryButtonText, PrimaryButtonBackground);
            DrawButton(context, VisibleSlot(1), SecondaryButtonText, Background);
            DrawButton(context, VisibleSlot(2), CloseButtonText, Background);
        }

        /// <summary>打开时吞掉整个表面的命中（模态）。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中元素。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            return IsOpen && GetFinalRect().Contains(point) ? this : nullptr;
        }

        /// <summary>点击按钮关闭或吞掉面板外点击。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>始终消费事件。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsOpen || args.Button != UiMouseButton::Left) { return IsOpen; }
            for (Int32 slot = 0; slot < ButtonCount(); ++slot)
            {
                if (!ButtonRect(slot).Contains(args.Position)) { continue; }
                Activate(KindAtSlot(slot));
                return true;
            }
            return true;   // 模态：吞掉面板外部点击
        }

        /// <summary>Enter 主按钮、Escape 关闭、Tab 切换焦点按钮。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsOpen) { return false; }
            if (args.Key == UiKey::Enter)
            {
                if (ButtonCount() > 0) { Activate(KindAtSlot(0)); }
                return true;
            }
            if (args.Key == UiKey::Escape)
            {
                Hide(DialogResult::Close);
                return true;
            }
            if (args.Key == UiKey::Tab)
            {
                const int count = ButtonCount();
                if (count > 0)
                {
                    focusedButton = (focusedButton + 1) % count;
                }
                return true;
            }
            return true;
        }

        /// <summary>触发指定语义按钮；该按钮隐藏时回退到首个可见按钮。</summary>
        /// <param name="index">语义下标（0=主、1=次、2=关闭）。</param>
        void Activate(Int32 index)
        {
            const Int32 kind = VisibleSlot(index) < 0
                                   ? KindAtSlot(0)
                                   : index;
            if (kind < 0) { return; }
            if (kind == 0)
            {
                (void)PrimaryButtonClick.Invoke(*this);
                Hide(DialogResult::Primary);
            }
            else if (kind == 1)
            {
                (void)SecondaryButtonClick.Invoke(*this);
                Hide(DialogResult::Secondary);
            }
            else
            {
                Hide(DialogResult::Close);
            }
        }

    private:
        /// <summary>语义按钮在可见序列中的下标（-1 = 隐藏）。</summary>
        [[nodiscard]] Int32 VisibleSlot(Int32 kind) const noexcept
        {
            if (kind == 0) { return PrimaryButtonText.IsEmpty() ? -1 : 0; }
            if (kind == 1)
            {
                return SecondaryButtonText.IsEmpty()
                           ? -1
                           : (PrimaryButtonText.IsEmpty() ? 0 : 1);
            }
            if (kind == 2)
            {
                if (CloseButtonText.IsEmpty()) { return -1; }
                return ButtonCount() - 1;
            }
            return -1;
        }

        /// <summary>可见槽位对应的语义下标。</summary>
        [[nodiscard]] Int32 KindAtSlot(Int32 slot) const noexcept
        {
            if (slot < 0 || slot >= ButtonCount()) { return -1; }
            if (!PrimaryButtonText.IsEmpty())
            {
                if (slot == 0) { return 0; }
                --slot;
            }
            if (!SecondaryButtonText.IsEmpty())
            {
                if (slot == 0) { return 1; }
                --slot;
            }
            return 2;
        }

        [[nodiscard]] Int32 ButtonCount() const noexcept
        {
            Int32 count = 0;
            if (!PrimaryButtonText.IsEmpty()) { ++count; }
            if (!SecondaryButtonText.IsEmpty()) { ++count; }
            if (!CloseButtonText.IsEmpty()) { ++count; }
            return count;
        }

        void DrawButton(RenderContext& context, Int32 index,
                        const String& text, const Drawing::Color& fill)
        {
            const UiRect rect = ButtonRect(index);
            if (rect.IsEmpty() || text.IsEmpty()) { return; }
            context.FillRoundedRectangle(rect, fill, 4);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            context.DrawText(text.View(), rect.X + 8,
                             rect.Y + (rect.Height - textHeight) / 2, Foreground, 1);
            if (index == focusedButton)
            {
                context.DrawRoundedRectangleOutline(rect, Foreground, 4, 1);
            }
        }

        Int32 focusedButton = 0;
    };

}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUIEXTRA_H
