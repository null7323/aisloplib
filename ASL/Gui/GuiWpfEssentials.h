#pragma once
#ifndef ASL_GUI_WPFESSENTIALS_H
#define ASL_GUI_WPFESSENTIALS_H

// ============================================================================
//  ASL/Gui/GuiWpfEssentials.h
//  WPF 默认控件里尚缺的几个基础件：Label / StatusBar / Separator。
//
//  实现约定与 GuiWidgets.h 一致：只依赖 UiElement + RenderContext；
//  可以被 Gui.h 统一带出，也可以单独包含。
// ============================================================================

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>文本标签：WPF Label 的最小实现（Content + Target + 字体缩放）。</summary>
    class Label final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Label"; }

        /// <summary>标签内容。</summary>
        String Content;
        /// <summary>助记符目标控件名（WPF Target 的字符串形式）。</summary>
        String Target;
        /// <summary>文字颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF1A1A1Au);
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;

        /// <summary>可访问性名称优先取内容。</summary>
        [[nodiscard]] String GetAutomationName() const override
        {
            return AutomationName.IsEmpty() ? Content : AutomationName;
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 scale = FontScale < 1 ? 1 : FontScale;
            return UiSize(GuiFontMetrics::MeasureWidth(Content.View(), scale) +
                              Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(scale) + Padding.Vertical());
        }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect rect = GetFinalRect();
            if (rect.Width <= 0 || rect.Height <= 0 || Content.IsEmpty()) { return; }
            const Int32 scale = FontScale < 1 ? 1 : FontScale;
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(scale);
            const Int32 textWidth = GuiFontMetrics::MeasureWidth(Content.View(), scale);
            Int32 x = rect.X + Padding.Left;
            if (HorizontalContentAlignment == UiHorizontalAlignment::Center ||
                HorizontalContentAlignment == UiHorizontalAlignment::Stretch)
            { x = rect.X + (rect.Width - textWidth) / 2; }
            else if (HorizontalContentAlignment == UiHorizontalAlignment::Right)
            { x = rect.X + rect.Width - Padding.Right - textWidth; }
            Int32 y = rect.Y + Padding.Top;
            if (VerticalContentAlignment == UiVerticalAlignment::Center ||
                VerticalContentAlignment == UiVerticalAlignment::Stretch)
            { y = rect.Y + (rect.Height - textHeight) / 2; }
            else if (VerticalContentAlignment == UiVerticalAlignment::Bottom)
            { y = rect.Y + rect.Height - Padding.Bottom - textHeight; }
            context.DrawText(Content.View(), x, y, Foreground, scale);
        }

        /// <summary>函数 <c>ApplyThemeForeground</c>：按参数完成对应操作。</summary>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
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
            BorderBrush = border;
            (void)surface;
        }
    };

    /// <summary>分栏视图：侧边面板 + 内容区（UWP/WinUI SplitView 的核心行为）。</summary>
    class SplitView final : public Panel
    {
    public:
        /// <summary>侧边位置。</summary>
        enum class PanePlacement : UInt8
        {
            /// <summary>左侧。</summary>
            Left,
            /// <summary>右侧。</summary>
            Right
        };

        /// <summary>显示模式。</summary>
        enum class DisplayMode : UInt8
        {
            /// <summary>浮层；打开时覆盖内容。</summary>
            Overlay,
            /// <summary>紧凑浮层。</summary>
            CompactOverlay,
            /// <summary>内联；打开时压缩内容。</summary>
            Inline,
            /// <summary>紧凑内联。</summary>
            CompactInline
        };

        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "SplitView"; }

        /// <summary>可聚焦（Escape 关闭侧栏）。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>Escape 折叠侧栏；侧栏折叠时 Enter 展开。</summary>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (args.Key == UiKey::Escape && IsPaneOpen)
            {
                Close();
                return true;
            }
            if (args.Key == UiKey::Enter && !IsPaneOpen)
            {
                SetIsPaneOpen(true);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>侧边是否展开（写入请用 SetIsPaneOpen 以触发通知）。</summary>
        bool IsPaneOpen = true;
        /// <summary>侧边开合变化令牌。</summary>
        using PaneOpenChangedToken = DelegateList<void(SplitView&)>::Token;
        /// <summary>侧边开合变化（双向绑定用）。</summary>
        DelegateList<void(SplitView&)> PaneOpenChanged;

        /// <summary>设置侧边开合并通知绑定。</summary>
        /// <param name="open">是否展开。</param>
        void SetIsPaneOpen(bool open)
        {
            if (IsPaneOpen == open) { return; }
            IsPaneOpen = open;
            (void)PaneOpenChanged.Invoke(*this);
        }

        /// <summary>折叠侧边。</summary>
        void Close() { SetIsPaneOpen(false); }
        /// <summary>侧边位置。</summary>
        PanePlacement PlacementSide = PanePlacement::Left;
        /// <summary>显示模式。</summary>
        DisplayMode Mode = DisplayMode::Inline;
        /// <summary>展开宽度。</summary>
        Int32 OpenPaneLength = 200;
        /// <summary>紧凑宽度。</summary>
        Int32 CompactPaneLength = 48;
        /// <summary>侧边底色。</summary>
        Drawing::Color PaneBackground = Drawing::Color::FromArgb(0xFF2D2D30u);


        /// <summary>设置侧边内容（第一个子元素；已有侧边时忽略）。</summary>
        /// <param name="pane">侧边元素（所有权转移）。</param>
        void SetPane(UiElement* pane)
        {
            if (pane == nullptr || ChildCount() > 0) { return; }
            AddChild(pane);
        }

        /// <summary>设置主内容（第二个子元素；已有内容时忽略）。</summary>
        /// <param name="content">内容元素（所有权转移）。</param>
        void SetContent(UiElement* content)
        {
            if (content == nullptr || ChildCount() > 1) { return; }
            AddChild(content);
        }

        /// <summary>侧边元素。</summary>
        [[nodiscard]] UiElement* Pane() const noexcept
        {
            return ChildCount() > 0 ? GetChildAt(0) : nullptr;
        }

        /// <summary>主内容元素。</summary>
        [[nodiscard]] UiElement* Content() const noexcept
        {
            return ChildCount() > 1 ? GetChildAt(1) : nullptr;
        }

        /// <summary>当前侧边宽度（紧凑模式下取紧凑宽度）。</summary>
        [[nodiscard]] Int32 EffectivePaneLength() const noexcept
        {
            const bool compact = (Mode == DisplayMode::CompactOverlay ||
                                  Mode == DisplayMode::CompactInline);
            if (compact) { return CompactPaneLength < 0 ? 0 : CompactPaneLength; }
            return IsPaneOpen ? (OpenPaneLength < 0 ? 0 : OpenPaneLength) : 0;
        }

        /// <summary>侧边矩形（按 finalRect 计算，不影响布局缓存）。</summary>
        [[nodiscard]] UiRect PaneRect() const noexcept
        {
            const UiRect rect = GetFinalRect();
            const Int32 width = EffectivePaneLength();
            const Int32 x = PlacementSide == PanePlacement::Left
                                ? rect.X
                                : rect.X + rect.Width - width;
            return UiRect(x, rect.Y, width, rect.Height);
        }

        /// <summary>内容区矩形。</summary>
        [[nodiscard]] UiRect ContentRect() const noexcept
        {
            const UiRect rect = GetFinalRect();
            const bool inlineMode = (Mode == DisplayMode::Inline ||
                                     Mode == DisplayMode::CompactInline);
            if (!inlineMode)
            {
                return rect;
            }
            const Int32 width = EffectivePaneLength();
            const Int32 x = PlacementSide == PanePlacement::Left
                                ? rect.X + width
                                : rect.X;
            return UiRect(x, rect.Y,
                          GuiContainersDetail::NonNegative(rect.Width - width), rect.Height);
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            UiElement* pane = Pane();
            UiElement* content = Content();
            const Int32 paneWidth = EffectivePaneLength();
            const bool inlineMode = (Mode == DisplayMode::Inline ||
                                     Mode == DisplayMode::CompactInline);
            UiSize contentDesired;
            if (content != nullptr)
            {
                const Int32 contentWidth = inlineMode
                    ? GuiContainersDetail::NonNegative(available.Width - paneWidth)
                    : available.Width;
                content->Measure(UiSize(contentWidth, available.Height));
                contentDesired = content->GetDesiredSize();
            }
            if (pane != nullptr)
            {
                pane->Measure(UiSize(paneWidth, available.Height));
            }
            return UiSize(contentDesired.Width + (inlineMode ? paneWidth : 0),
                          contentDesired.Height);
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="finalRect">输入参数 <c>finalRect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            if (UiElement* content = Content())
            {
                content->Arrange(ContentRect());
            }
            if (UiElement* pane = Pane())
            {
                pane->Arrange(PaneRect());
            }
        }

        /// <summary>分别裁剪侧边与内容后绘制（浮层模式侧边在上）。</summary>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility != UiVisibility::Visible) { return; }
            UiElement::OnRender(context);
            if (UiElement* content = Content())
            {
                const UiRect contentClip = ContentRect();
                context.PushClip(contentClip);
                content->RenderSelfAndChildren(context);
                context.PopClip();
            }
            if (UiElement* pane = Pane())
            {
                const UiRect paneClip = PaneRect();
                if (!paneClip.IsEmpty())
                {
                    context.PushClip(paneClip);
                    context.FillRectangle(paneClip, PaneBackground);
                    pane->RenderSelfAndChildren(context);
                    context.PopClip();
                }
            }
            if (IsKeyboardFocused && ShowFocusVisual)
            {
                context.DrawRectangleOutline(GetFinalRect(),
                                             Drawing::Color::FromArgb(0xFF4CC2FFu));
            }
        }

        /// <summary>函数 <c>HitTest</c>：按参数完成对应操作。</summary>
        /// <param name="point">输入参数 <c>point</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (UiElement* pane = Pane())
            {
                const UiRect paneClip = PaneRect();
                if (!paneClip.IsEmpty() && paneClip.Contains(point))
                {
                    if (UiElement* hit = pane->HitTest(point)) { return hit; }
                }
            }
            if (UiElement* content = Content())
            {
                if (ContentRect().Contains(point))
                {
                    if (UiElement* hit = content->HitTest(point)) { return hit; }
                }
            }
            return nullptr;
        }

        /// <summary>主题底色与边框。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color&) override
        {
            Background = surface;
            PaneBackground = surface;
            BorderBrush = border;
        }
    };

    /// <summary>导航视图：左侧条目列表 + 右侧当前页（WinUI NavigationView 的轻量版）。</summary>
    class NavigationView final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "NavigationView"; }

        /// <summary>可聚焦（上下键切换页面）。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>Up/Down/Home/End 切换页面，Escape 折叠，Right/Enter 展开。</summary>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (args.Key == UiKey::Up || args.Key == UiKey::Down)
            {
                if (items.IsEmpty()) { return false; }
                Int32 index = SelectedIndex < 0 ? 0 : SelectedIndex;
                const Int32 step = (args.Key == UiKey::Down) ? 1 : -1;
                for (SizeType guard = 0; guard < items.Count(); ++guard)
                {
                    index += step;
                    if (index < 0) { index = static_cast<Int32>(items.Count()) - 1; }
                    if (static_cast<SizeType>(index) >= items.Count()) { index = 0; }
                    if (items[static_cast<SizeType>(index)].Page != nullptr)
                    {
                        SetSelectedIndex(index);
                        return true;
                    }
                }
                return false;
            }
            if (args.Key == UiKey::Home || args.Key == UiKey::End)
            {
                const Int32 start = (args.Key == UiKey::Home)
                    ? 0 : static_cast<Int32>(items.Count()) - 1;
                const Int32 step = (args.Key == UiKey::Home) ? 1 : -1;
                for (SizeType guard = 0; guard < items.Count(); ++guard)
                {
                    const Int32 index = start + static_cast<Int32>(guard) * step;
                    if (index >= 0 && static_cast<SizeType>(index) < items.Count() &&
                        items[static_cast<SizeType>(index)].Page != nullptr)
                    {
                        SetSelectedIndex(index);
                        return true;
                    }
                }
                return false;
            }
            if (args.Key == UiKey::Escape && IsPaneOpen)
            {
                SetIsPaneOpen(false);
                return true;
            }
            if (args.Key == UiKey::Right && !IsPaneOpen)
            {
                SetIsPaneOpen(true);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>选择变化令牌。</summary>
        using SelectionChangedToken = DelegateList<void(NavigationView&)>::Token;

        /// <summary>条目：标题 + 页面；Page 为空时是分组标题。</summary>
        struct Item final
        {
            /// <summary>标题。</summary>
            String Header;
            /// <summary>页面（空 = 分组标题）。</summary>
            UiElement* Page = nullptr;
        };

        /// <summary>侧栏宽度。</summary>
        Int32 PaneLength = 180;
        /// <summary>折叠后的侧栏宽度。</summary>
        Int32 CollapsedPaneLength = 48;
        /// <summary>是否展开（请用 SetIsPaneOpen 写入）。</summary>
        bool IsPaneOpen = true;
        /// <summary>开合变化令牌。</summary>
        using PaneOpenChangedToken = DelegateList<void(NavigationView&)>::Token;
        /// <summary>开合变化（双向绑定用）。</summary>
        DelegateList<void(NavigationView&)> PaneOpenChanged;
        /// <summary>条目高度。</summary>
        Int32 ItemHeight = 40;
        /// <summary>当前选中下标（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>侧栏底色。</summary>
        Drawing::Color PaneBackground = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>选中条底色。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF094771u);
        /// <summary>条目前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF0F0F0u);

        /// <summary>选中变化。</summary>
        DelegateList<void(NavigationView&)> SelectionChanged;

        /// <summary>添加条目（接管页面所有权）。</summary>
        /// <param name="header">标题。</param>
        /// <param name="page">页面元素。</param>
        /// <returns>条目下标。</returns>
        Int32 AddItem(String header, UiElement* page)
        {
            if (page == nullptr) { return -1; }
            AddChild(page);
            Item item;
            item.Header = std::move(header);
            item.Page = page;
            items.PushBack(item);
            // 当前选中项如果是分组标题（无页面），改选这个新页面
            const bool selectionInvalid =
                SelectedIndex < 0 ||
                static_cast<SizeType>(SelectedIndex) >= items.Count() ||
                items[static_cast<SizeType>(SelectedIndex)].Page == nullptr;
            if (selectionInvalid)
            {
                SelectedIndex = static_cast<Int32>(items.Count()) - 1;
            }
            InvalidateMeasure();
            return static_cast<Int32>(items.Count() - 1);
        }

        /// <summary>添加分组标题（不可选中）。</summary>
        /// <param name="header">标题。</param>
        void AddHeader(String header)
        {
            Item item;
            item.Header = std::move(header);
            item.Page = nullptr;
            items.PushBack(item);
            InvalidateMeasure();
        }

        /// <summary>设置侧栏页脚（所有权转移；只能是最后一个额外子元素）。</summary>
        /// <param name="footer">页脚元素。</param>
        void SetFooter(UiElement* footer)
        {
            if (footer == nullptr || footerElement != nullptr) { return; }
            AddChild(footer);
            footerElement = footer;
            InvalidateMeasure();
        }

        /// <summary>页脚元素。</summary>
        [[nodiscard]] UiElement* Footer() const noexcept { return footerElement; }

        /// <summary>当前侧栏宽度。</summary>
        [[nodiscard]] Int32 EffectivePaneLength() const noexcept
        {
            return IsPaneOpen ? (PaneLength < 0 ? 0 : PaneLength)
                              : (CollapsedPaneLength < 0 ? 0 : CollapsedPaneLength);
        }

        /// <summary>设置侧栏开合并通知绑定。</summary>
        /// <param name="open">是否展开。</param>
        void SetIsPaneOpen(bool open)
        {
            if (IsPaneOpen == open) { return; }
            IsPaneOpen = open;
            (void)PaneOpenChanged.Invoke(*this);
        }

        /// <summary>切换侧栏开合。</summary>
        void TogglePane() { SetIsPaneOpen(!IsPaneOpen); }

        /// <summary>条目数。</summary>
        [[nodiscard]] SizeType ItemCount() const noexcept { return items.Count(); }

        /// <summary>条目。</summary>
        [[nodiscard]] const Item& ItemAt(SizeType index) const { return items[index]; }

        /// <summary>当前页面。</summary>
        [[nodiscard]] UiElement* CurrentPage() const noexcept
        {
            return (SelectedIndex >= 0 &&
                    static_cast<SizeType>(SelectedIndex) < items.Count())
                       ? items[static_cast<SizeType>(SelectedIndex)].Page
                       : nullptr;
        }

        /// <summary>选中指定条目。</summary>
        /// <param name="index">下标。</param>
        /// <returns>发生切换返回 true。</returns>
        bool SetSelectedIndex(Int32 index)
        {
            if (index < 0 || static_cast<SizeType>(index) >= items.Count() ||
                index == SelectedIndex)
            {
                return false;
            }
            SelectedIndex = index;
            (void)SelectionChanged.Invoke(*this);
            return true;
        }

        /// <summary>侧栏矩形。</summary>
        [[nodiscard]] UiRect PaneRect() const noexcept
        {
            const UiRect rect = GetFinalRect();
            return UiRect(rect.X, rect.Y, EffectivePaneLength(), rect.Height);
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 pane = EffectivePaneLength();
            const Int32 contentWidth = GuiContainersDetail::NonNegative(available.Width - pane);
            UiElement* page = CurrentPage();
            if (page != nullptr)
            {
                page->Measure(UiSize(contentWidth, available.Height));
            }
            const UiSize desired = (page != nullptr) ? page->GetDesiredSize() : UiSize();
            return UiSize(desired.Width + pane, desired.Height);
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="finalRect">输入参数 <c>finalRect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            const Int32 pane = EffectivePaneLength();
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                UiElement* page = items[index].Page;
                if (page == nullptr) { continue; }
                if (static_cast<Int32>(index) == SelectedIndex)
                {
                    page->Arrange(UiRect(finalRect.X + pane, finalRect.Y,
                                         GuiContainersDetail::NonNegative(finalRect.Width - pane),
                                         finalRect.Height));
                }
                else
                {
                    page->Arrange(UiRect(finalRect.X, finalRect.Y, 0, 0));
                }
            }
        }

        /// <summary>侧栏条矩形。</summary>
        [[nodiscard]] UiRect ItemRect(SizeType index) const noexcept
        {
            const UiRect rect = GetFinalRect();
            const Int32 height = ItemHeight > 0 ? ItemHeight : 1;
            return UiRect(rect.X, rect.Y + static_cast<Int32>(index) * height,
                          PaneLength < 0 ? 0 : PaneLength, height);
        }

        /// <summary>只渲染当前页（避免隐藏页覆盖）。</summary>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility != UiVisibility::Visible) { return; }
            UiElement::OnRender(context);
            const UiRect rect = GetFinalRect();
            const Int32 pane = EffectivePaneLength();
            UiElement* page = CurrentPage();
            if (page != nullptr && rect.Width > pane)
            {
                context.PushClip(UiRect(rect.X + pane, rect.Y,
                                        rect.Width - pane, rect.Height));
                page->RenderSelfAndChildren(context);
                context.PopClip();
            }
            // 侧栏画在内容之上
            OnRenderPaneOnly(context);
            if (IsKeyboardFocused && ShowFocusVisual)
            {
                context.DrawRectangleOutline(rect, Drawing::Color::FromArgb(0xFF4CC2FFu));
            }
        }

        /// <summary>函数 <c>OnMousePressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsPaneOpen && PaneRect().Contains(args.Position))
            {
                TogglePane();
                return true;
            }
            for (SizeType index = 0; index < items.Count(); ++index)
            {
                if (items[index].Page != nullptr && ItemRect(index).Contains(args.Position))
                {
                    SetSelectedIndex(static_cast<Int32>(index));
                    return true;
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>函数 <c>HitTest</c>：按参数完成对应操作。</summary>
        /// <param name="point">输入参数 <c>point</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (UiElement* page = CurrentPage())
            {
                if (UiElement* hit = page->HitTest(point)) { return hit; }
            }
            return GetFinalRect().Contains(point) ? this : nullptr;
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
            PaneBackground = surface;
            BorderBrush = border;
        }

        /// <summary>函数 <c>ApplyThemeAccent</c>：按参数完成对应操作。</summary>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            SelectedBackground = color;
        }

        /// <summary>函数 <c>ApplyThemeForeground</c>：按参数完成对应操作。</summary>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

    private:
        Collections::List<Item> items;
        UiElement* footerElement = nullptr;

        void OnRenderPaneOnly(RenderContext& context)
        {
            const UiRect rect = GetFinalRect();
            const Int32 pane = EffectivePaneLength();
            if (pane <= 0 || rect.Width <= 0) { return; }
            const UiRect paneRect(rect.X, rect.Y, pane, rect.Height);
            context.PushClip(paneRect);
            context.FillRectangle(paneRect, PaneBackground);
            if (!IsPaneOpen)
            {
                const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                context.DrawText(StringView("= "), paneRect.X + Padding.Left,
                                 paneRect.Y + Padding.Top, Foreground);
                context.DrawText(StringView(">"), paneRect.X + Padding.Left,
                                 paneRect.Y + Padding.Top + textHeight, Foreground);
            }
            else
            {
                for (SizeType index = 0; index < items.Count(); ++index)
                {
                    const UiRect row = ItemRect(index);
                    if (row.Y >= rect.Y + rect.Height) { break; }
                    if (static_cast<Int32>(index) == SelectedIndex &&
                        items[index].Page != nullptr)
                    {
                        context.FillRectangle(row.Intersect(paneRect), SelectedBackground);
                    }
                    const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                    context.DrawText(items[index].Header.View(), row.X + Padding.Left,
                                     row.Y + (row.Height - textHeight) / 2, Foreground);
                }
                if (UiElement* footer = Footer())
                {
                    const UiSize desired = footer->GetDesiredSize();
                    footer->Arrange(UiRect(paneRect.X,
                                           paneRect.Y + paneRect.Height - desired.Height,
                                           paneRect.Width, desired.Height));
                    footer->RenderSelfAndChildren(context);
                }
            }
            context.PopClip();
        }
    };

    /// <summary>Viewbox：把单个子元素按整数倍放大铺满自身矩形（对应 WPF Viewbox）。</summary>
    /// <remarks>
    /// 软件渲染器没有通用仿射变换；这里用 RenderContext 的缩放通道实现整数倍缩放，
    /// 文字同步按倍数栅格化，因此放大后不会发虚。小数倍率会向下取整到整数倍。
    /// </remarks>
    class Viewbox final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Viewbox"; }

        /// <summary>最小放大倍数（默认 1）。</summary>
        Int32 MinZoom = 1;
        /// <summary>最大放大倍数（默认 8）。</summary>
        Int32 MaxZoom = 8;

        /// <summary>设置唯一子元素（接管所有权；传 nullptr 清空）。</summary>
        /// <param name="content">子元素。</param>
        void SetChild(UiElement* content)
        {
            children.Clear();
            if (content != nullptr) { AddChild(content); }
            InvalidateMeasure();
        }

        /// <summary>子元素。</summary>
        [[nodiscard]] UiElement* Child() const noexcept
        {
            return ChildCount() > 0 ? GetChildAt(0) : nullptr;
        }

        /// <summary>当前生效的整数放大倍数（按 finalRect 与子元素尺寸计算）。</summary>
        [[nodiscard]] Int32 EffectiveZoom() const
        {
            const UiElement* content = Child();
            if (content == nullptr) { return 1; }
            const UiSize desired = content->GetDesiredSize();
            const Int32 width = GetFinalRect().Width - Padding.Horizontal();
            const Int32 height = GetFinalRect().Height - Padding.Vertical();
            if (desired.Width <= 0 || desired.Height <= 0) { return 1; }
            Int32 zoom = width / desired.Width;
            const Int32 vertical = height / desired.Height;
            if (vertical < zoom) { zoom = vertical; }
            if (zoom < MinZoom) { zoom = MinZoom; }
            if (zoom > MaxZoom) { zoom = MaxZoom; }
            return zoom < 1 ? 1 : zoom;
        }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            UiElement* content = Child();
            if (content == nullptr) { return UiSize(0, 0); }
            content->Measure(available);
            const UiSize desired = content->GetDesiredSize();
            return UiSize(desired.Width + Padding.Horizontal(),
                          desired.Height + Padding.Vertical());
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="finalRect">输入参数 <c>finalRect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            UiElement* content = Child();
            if (content == nullptr) { return; }
            const UiSize desired = content->GetDesiredSize();
            content->Arrange(UiRect(finalRect.X + Padding.Left, finalRect.Y + Padding.Top,
                                    desired.Width, desired.Height));
            (void)finalRect;
        }

        /// <summary>渲染自身（背景/边框）后，按缩放通道画唯一子元素。</summary>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility != UiVisibility::Visible) { return; }
            UiElement::OnRender(context);
            UiElement* content = Child();
            const UiRect rect = GetFinalRect();
            if (content == nullptr || rect.Width <= 0 || rect.Height <= 0) { return; }
            const Int32 zoom = EffectiveZoom();
            context.PushClip(rect);
            context.PushViewScale(static_cast<Float32>(zoom),
                                  rect.X + Padding.Left, rect.Y + Padding.Top);
            content->RenderSelfAndChildren(context);
            context.PopViewScale();
            context.PopClip();
        }
    };

    /// <summary>Frame：单页导航宿主（对应 WPF Frame 的核心行为）。</summary>
    class Frame final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Frame"; }

        /// <summary>导航到新页并接管其所有权（旧页保留以便回退）。</summary>
        /// <param name="page">新页面。</param>
        void Navigate(UiElement* page)
        {
            if (page == nullptr) { return; }
            AddChild(page);
            currentIndex = static_cast<Int32>(ChildCount()) - 1;
            InvalidateMeasure();
        }

        /// <summary>是否可回退。</summary>
        [[nodiscard]] bool CanGoBack() const noexcept { return currentIndex > 0; }

        /// <summary>回退一页。</summary>
        /// <returns>发生回退返回 true。</returns>
        bool GoBack()
        {
            if (!CanGoBack()) { return false; }
            --currentIndex;
            InvalidateMeasure();
            return true;
        }

        /// <summary>当前页。</summary>
        [[nodiscard]] UiElement* CurrentPage() const noexcept
        {
            return (currentIndex >= 0 && static_cast<SizeType>(currentIndex) < ChildCount())
                       ? GetChildAt(static_cast<SizeType>(currentIndex))
                       : nullptr;
        }

        /// <summary>页数。</summary>
        [[nodiscard]] SizeType PageCount() const noexcept { return ChildCount(); }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            UiElement* page = CurrentPage();
            if (page == nullptr) { return UiSize(0, 0); }
            page->Measure(UiSize(available.Width - Padding.Horizontal(),
                                 available.Height - Padding.Vertical()));
            return UiSize(page->GetDesiredSize().Width + Padding.Horizontal(),
                          page->GetDesiredSize().Height + Padding.Vertical());
        }

        /// <summary>函数 <c>ArrangeOverride</c>：按参数完成对应操作。</summary>
        /// <param name="finalRect">输入参数 <c>finalRect</c>。</param>
        /// <returns>操作结果。</returns>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            for (SizeType index = 0; index < ChildCount(); ++index)
            {
                UiElement* page = GetChildAt(index);
                if (static_cast<Int32>(index) == currentIndex)
                {
                    page->Arrange(UiRect(finalRect.X + Padding.Left,
                                         finalRect.Y + Padding.Top,
                                         GuiContainersDetail::NonNegative(
                                             finalRect.Width - Padding.Horizontal()),
                                         GuiContainersDetail::NonNegative(
                                             finalRect.Height - Padding.Vertical())));
                }
                else
                {
                    page->Arrange(UiRect(finalRect.X, finalRect.Y, 0, 0));
                }
            }
        }

        /// <summary>函数 <c>RenderSelfAndChildren</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void RenderSelfAndChildren(RenderContext& context) override
        {
            if (Visibility != UiVisibility::Visible) { return; }
            UiElement::OnRender(context);
            context.PushClip(finalRect);
            if (UiElement* page = CurrentPage()) { page->RenderSelfAndChildren(context); }
            context.PopClip();
        }

        /// <summary>函数 <c>HitTest</c>：按参数完成对应操作。</summary>
        /// <param name="point">输入参数 <c>point</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            UiElement* page = CurrentPage();
            if (page == nullptr) { return nullptr; }
            return page->HitTest(point);
        }

    private:
        Int32 currentIndex = -1;
    };

    /// <summary>超链接：WPF Hyperlink 的轻量实现（文本 + 点击回调 + 悬停下划线）。</summary>
    class Hyperlink final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Hyperlink"; }

        /// <summary>链接文本。</summary>
        String Text;
        /// <summary>链接色。</summary>
        Drawing::Color LinkColor = Drawing::Color::FromArgb(0xFF0078D4u);
        /// <summary>悬停色。</summary>
        Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFF3399FFu);
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;
        /// <summary>点击回调。</summary>
        DelegateList<void(Hyperlink&)> Navigate;

        /// <summary>构造 <c>Hyperlink</c>：按参数初始化实例。</summary>
        Hyperlink() { IsTabStop = true; }

        /// <summary>可访问性名称优先取文本。</summary>
        [[nodiscard]] String GetAutomationName() const override
        {
            return AutomationName.IsEmpty() ? Text : AutomationName;
        }

        /// <summary>可聚焦：参与 Tab 导航，回车/空格触发。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 scale = FontScale < 1 ? 1 : FontScale;
            return UiSize(GuiFontMetrics::MeasureWidth(Text.View(), scale) +
                              Padding.Horizontal(),
                          GuiFontMetrics::MeasureHeight(scale) + Padding.Vertical());
        }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect rect = GetFinalRect();
            if (rect.Width <= 0 || rect.Height <= 0 || Text.IsEmpty()) { return; }
            const Int32 scale = FontScale < 1 ? 1 : FontScale;
            const Int32 width = GuiFontMetrics::MeasureWidth(Text.View(), scale);
            const Int32 height = GuiFontMetrics::MeasureHeight(scale);
            const Int32 x = rect.X + Padding.Left;
            const Int32 y = rect.Y + Padding.Top +
                GuiContainersDetail::NonNegative(rect.Height - Padding.Vertical() - height) / 2;
            const Drawing::Color color = hovered ? HoverColor : LinkColor;
            context.DrawText(Text.View(), x, y, color, scale);
            // 下划线：悬停或聚焦时显示（WPF 默认总是下划线，这里更贴近 Fluent）
            if (hovered || IsKeyboardFocused)
            {
                context.FillRectangle(UiRect(x, y + height - 1, width, 1), color);
            }
        }

        /// <summary>函数 <c>OnMouseMove</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            hovered = GetFinalRect().Contains(args.Position);
            return UiElement::OnMouseMove(args);
        }

        /// <summary>函数 <c>OnMousePressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Button == UiMouseButton::Left && GetFinalRect().Contains(args.Position))
            {
                (void)Navigate.Invoke(*this);
                return true;
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>函数 <c>OnKeyPressed</c>：按参数完成对应操作。</summary>
        /// <param name="args">输入参数 <c>args</c>。</param>
        /// <returns>操作结果。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (args.Key == UiKey::Enter || args.Key == UiKey::Space)
            {
                (void)Navigate.Invoke(*this);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>主题强调色即链接色。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            LinkColor = color;
        }

        /// <summary>函数 <c>ApplyThemeForeground</c>：按参数完成对应操作。</summary>
        /// <param name="color">输入参数 <c>color</c>。</param>
        /// <returns>操作结果。</returns>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            HoverColor = color;
        }

    private:
        bool hovered = false;
    };

    /// <summary>分隔线：WPF Separator（横向或纵向）。</summary>
    class Separator final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Separator"; }

        /// <summary>方向。</summary>
        UiOrientation Orientation = UiOrientation::Horizontal;
        /// <summary>线宽（像素）。</summary>
        Int32 Thickness = 1;
        /// <summary>线色。</summary>
        Drawing::Color Brush = Drawing::Color::FromArgb(0xFF3F3F46u);

        /// <summary>函数 <c>MeasureOverride</c>：按参数完成对应操作。</summary>
        /// <param name="available">输入参数 <c>available</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 thickness = Thickness < 1 ? 1 : Thickness;
            return Orientation == UiOrientation::Horizontal
                       ? UiSize(available.Width, thickness)
                       : UiSize(thickness, available.Height);
        }

        /// <summary>函数 <c>OnRender</c>：按参数完成对应操作。</summary>
        /// <param name="context">输入参数 <c>context</c>。</param>
        /// <returns>操作结果。</returns>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect rect = GetFinalRect();
            const Int32 thickness = Thickness < 1 ? 1 : Thickness;
            if (Orientation == UiOrientation::Horizontal)
            {
                context.FillRectangle(UiRect(rect.X, rect.Y + (rect.Height - thickness) / 2,
                                             rect.Width, thickness),
                                      Brush);
            }
            else
            {
                context.FillRectangle(UiRect(rect.X + (rect.Width - thickness) / 2, rect.Y,
                                             thickness, rect.Height),
                                      Brush);
            }
        }

        /// <summary>函数 <c>ApplyThemeSurface</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const Drawing::Color&amp;</c>。</param>
        /// <param name="border">输入参数 <c>border</c>。</param>
        /// <param name="arg3">输入参数 <c>const Drawing::Color&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        void ApplyThemeSurface(const Drawing::Color&,
                               const Drawing::Color& border,
                               const Drawing::Color&) override
        {
            Brush = border;
        }
    };

    // ========================================================================
    //  Ui —— C++ 侧轻量构造器（减少 new + AddChild + 逐个设属性的样板）
    // ========================================================================
    namespace Ui
    {
        /// <summary>创建并初始化任意控件（所有权交给调用方/父容器）。</summary>
        template <typename T, typename... Args>
        [[nodiscard]] T* Make(Args&&... arguments)
        {
            return new T(std::forward<Args>(arguments)...);
        }

        /// <summary>创建文本块。</summary>
        /// <param name="text">文本。</param>
        /// <returns>文本块。</returns>
        [[nodiscard]] inline TextBlock* Text(String text)
        {
            auto* result = new TextBlock();
            result->Text = std::move(text);
            return result;
        }

        /// <summary>创建按钮并挂点击回调。</summary>
        /// <param name="text">按钮文本。</param>
        /// <param name="handler">点击回调。</param>
        /// <returns>按钮。</returns>
        [[nodiscard]] inline Button* Action(String text, Delegate<void(Button&)> handler)
        {
            auto* result = new Button();
            result->Text = std::move(text);
            result->AddClickHandler(handler);
            return result;
        }

        /// <summary>创建横向/纵向堆叠面板并接管传入子元素。</summary>
        /// <param name="children">子元素列表。</param>
        /// <param name="spacing">间距。</param>
        /// <param name="vertical">true = 纵向。</param>
        /// <returns>面板。</returns>
        [[nodiscard]] inline StackPanel* Stack(
            std::initializer_list<UiElement*> children, Int32 spacing = 0,
            bool vertical = true)
        {
            auto* result = new StackPanel();
            result->Orientation = vertical ? UiOrientation::Vertical
                                           : UiOrientation::Horizontal;
            result->Spacing = spacing;
            for (UiElement* child : children) { result->AddChild(child); }
            return result;
        }

        /// <summary>创建表格面板并按列数自动分配单元格。</summary>
        /// <param name="columnCount">列数（≥1）。</param>
        /// <param name="children">子元素（按行优先顺序）。</param>
        /// <param name="columnSpacing">列间距。</param>
        /// <param name="rowSpacing">行间距。</param>
        /// <returns>表格面板。</returns>
        [[nodiscard]] inline Grid* Table(Int32 columnCount,
                                         std::initializer_list<UiElement*> children,
                                         Int32 columnSpacing = 0, Int32 rowSpacing = 0)
        {
            auto* result = new Grid();
            const Int32 columns = columnCount < 1 ? 1 : columnCount;
            result->ColumnSpacing = columnSpacing;
            result->RowSpacing = rowSpacing;
            for (Int32 index = 0; index < columns; ++index)
            {
                result->AddColumn(GridLength::Star());
            }
            SizeType childIndex = 0;
            Int32 rowCount = 0;
            for (UiElement* child : children)
            {
                if (child == nullptr) { continue; }
                const SizeType row = childIndex / static_cast<SizeType>(columns);
                const SizeType column = childIndex % static_cast<SizeType>(columns);
                if (static_cast<Int32>(row) >= rowCount)
                {
                    result->AddRow(GridLength::Auto());
                    rowCount = static_cast<Int32>(row) + 1;
                }
                result->AddChild(child);
                result->SetCell(child, column, row);
                ++childIndex;
            }
            return result;
        }

        /// <summary>创建滚动面板并接管子元素。</summary>
        /// <param name="child">子元素。</param>
        /// <returns>滚动面板。</returns>
        [[nodiscard]] inline ScrollViewer* Scroll(UiElement* child)
        {
            auto* result = new ScrollViewer();
            if (child != nullptr) { result->AddChild(child); }
            return result;
        }

        /// <summary>创建侧边栏并接管侧边与内容。</summary>
        /// <param name="pane">侧边元素。</param>
        /// <param name="content">内容元素。</param>
        /// <returns>侧边栏。</returns>
        [[nodiscard]] inline SplitView* Split(UiElement* pane, UiElement* content)
        {
            auto* result = new SplitView();
            if (pane != nullptr) { result->SetPane(pane); }
            if (content != nullptr) { result->SetContent(content); }
            return result;
        }

        /// <summary>创建导航视图并批量添加页面。</summary>
        /// <param name="items">标题与页面的配对（页面所有权转移）。</param>
        /// <param name="paneLength">侧栏宽度。</param>
        /// <returns>导航视图。</returns>
        [[nodiscard]] inline NavigationView* Navigation(
            std::initializer_list<std::pair<String, UiElement*>> items,
            Int32 paneLength = 180)
        {
            auto* result = new NavigationView();
            result->PaneLength = paneLength;
            for (const auto& item : items)
            {
                result->AddItem(item.first, item.second);
            }
            return result;
        }

        /// <summary>创建带背景的边框容器并接管子元素。</summary>
        /// <param name="child">子元素。</param>
        /// <param name="background">背景色。</param>
        /// <returns>边框容器。</returns>
        [[nodiscard]] inline Border* Box(
            UiElement* child, Drawing::Color background = Drawing::Color::Empty)
        {
            auto* result = new Border();
            if (!background.IsEmpty()) { result->Background = background; }
            if (child != nullptr) { result->AddChild(child); }
            return result;
        }
    }

}  // namespace ASL::Gui

#endif  // ASL_GUI_WPFESSENTIALS_H
