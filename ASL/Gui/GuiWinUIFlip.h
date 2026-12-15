// ============================================================================
//  ASL/Gui/GuiWinUIFlip.h
//  WinUI 视图切换类控件：
//    * FlipView      —— 轮播视图（上一页/下一页、圆点、循环）
//    * ViewSwitcher  —— 视图切换条（返回按钮 + 可选视图）
//
//  两个控件都自绘、无子元素树；颜色字段可被 ApplyTheme* 覆写。
// ============================================================================
#ifndef ASL_GUI_WINUIFLIP_H
#define ASL_GUI_WINUIFLIP_H

#include "Gui.h"

namespace ASL::Gui
{
    // ========================================================================
    //  FlipView
    // ========================================================================
    /// <summary>
    /// 轮播视图：显示当前项文本，左右导航按钮与底部圆点可切页。
    /// 支持循环、鼠标点击、左右方向键、Home/End 与滚轮。
    /// </summary>
    class FlipView final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "FlipView"; }

        /// <summary>每页的标题文本（按顺序排列）。</summary>
        Collections::List<String> Items;
        /// <summary>当前页下标（空列表为 -1）。</summary>
        Int32 SelectedIndex = 0;
        /// <summary>是否首尾循环。</summary>
        bool IsLooping = true;
        /// <summary>是否显示左右导航按钮。</summary>
        bool ShowNavigation = true;
        /// <summary>导航按钮宽度。</summary>
        Int32 NavigationWidth = 32;
        /// <summary>圆点直径。</summary>
        Int32 DotSize = 6;
        /// <summary>圆点间距。</summary>
        Int32 DotSpacing = 6;
        /// <summary>页面内容最小高度。</summary>
        Int32 ContentMinimumHeight = 120;
        /// <summary>页面底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFFFAFAFAu);
        /// <summary>标题文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>导航箭头与当前圆点颜色。</summary>
        Drawing::Color AccentColor = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>未选中圆点颜色。</summary>
        Drawing::Color DotColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>选中页变化（参数为新下标）。</summary>
        DelegateList<void(FlipView&, Int32)> SelectedIndexChanged;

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

        /// <summary>切换到指定页。</summary>
        /// <param name="index">页下标；循环时越界环绕，否则钳制。</param>
        /// <returns>选中发生变化返回 true。</returns>
        bool GoTo(Int32 index)
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count <= 0) { return false; }
            if (index < 0)
            {
                index = IsLooping ? count - 1 : 0;
            }
            if (index >= count)
            {
                index = IsLooping ? 0 : count - 1;
            }
            if (index == SelectedIndex) { return false; }
            SelectedIndex = index;
            InvalidateVisual();
            (void)SelectedIndexChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>下一页（循环或停在末页）。</summary>
        void Next() { (void)GoTo(SelectedIndex + 1); }
        /// <summary>上一页（循环或停在首页）。</summary>
        void Previous() { (void)GoTo(SelectedIndex - 1); }

        /// <summary>内容区矩形（左右让出导航按钮）。</summary>
        /// <returns>内容区矩形。</returns>
        [[nodiscard]] UiRect ContentRect() const noexcept
        {
            const Int32 inset = ShowNavigation ? NavigationWidth : 0;
            const Int32 width = finalRect.Width - inset * 2;
            return UiRect(finalRect.X + inset, finalRect.Y,
                          width > 0 ? width : 0, finalRect.Height);
        }

        /// <summary>上一页按钮矩形。</summary>
        /// <returns>按钮矩形；不显示导航时为空。</returns>
        [[nodiscard]] UiRect PreviousButtonRect() const noexcept
        {
            if (!ShowNavigation) { return UiRect(); }
            return UiRect(finalRect.X, finalRect.Y, NavigationWidth, finalRect.Height);
        }

        /// <summary>下一页按钮矩形。</summary>
        /// <returns>按钮矩形；不显示导航时为空。</returns>
        [[nodiscard]] UiRect NextButtonRect() const noexcept
        {
            if (!ShowNavigation) { return UiRect(); }
            return UiRect(finalRect.X + finalRect.Width - NavigationWidth,
                          finalRect.Y, NavigationWidth, finalRect.Height);
        }

        /// <summary>第 index 个圆点矩形（底部居中排列）。</summary>
        /// <param name="index">圆点下标。</param>
        /// <returns>圆点矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect DotRect(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count <= 0 || index < 0 || index >= count) { return UiRect(); }
            const Int32 step = DotSize + (DotSpacing > 0 ? DotSpacing : 0);
            const Int32 total = count * DotSize + (count - 1) * (DotSpacing > 0 ? DotSpacing : 0);
            const Int32 left = finalRect.X + (finalRect.Width - total) / 2;
            const Int32 top = finalRect.Y + finalRect.Height - DotSize - 8;
            return UiRect(left + index * step, top, DotSize, DotSize);
        }

        /// <summary>测量：未给尺寸时使用 320×200 的默认画布。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            const Int32 width = available.Width > 0 ? available.Width : 320;
            Int32 height = available.Height > 0 ? available.Height : 200;
            const Int32 minimum = ContentMinimumHeight + DotSize + 16;
            if (height < minimum) { height = minimum; }
            return UiSize(width, height);
        }

        /// <summary>布局：记录最终矩形并钳制选中页。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            NormalizeSelection();
        }

        /// <summary>渲染：底色、标题、导航箭头与圆点。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRectangle(finalRect, Background);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            if (SelectedIndex >= 0 &&
                static_cast<SizeType>(SelectedIndex) < Items.Count())
            {
                const String& title = Items[static_cast<SizeType>(SelectedIndex)];
                const Int32 textWidth = static_cast<Int32>(title.Length()) * 6;
                const UiRect content = ContentRect();
                context.DrawText(title.View(),
                                 content.X + (content.Width - textWidth) / 2,
                                 content.Y + (content.Height - textHeight) / 2,
                                 Foreground, 1);
            }
            if (ShowNavigation)
            {
                DrawChevron(context, PreviousButtonRect(), true, AccentColor);
                DrawChevron(context, NextButtonRect(), false, AccentColor);
            }
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect dot = DotRect(index);
                if (dot.IsEmpty()) { continue; }
                context.FillEllipse(dot, index == SelectedIndex ? AccentColor : DotColor);
            }
        }

        /// <summary>鼠标点击：导航按钮、圆点或内容区左右半区切页。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            if (PreviousButtonRect().Contains(args.Position))
            {
                Previous();
                return true;
            }
            if (NextButtonRect().Contains(args.Position))
            {
                Next();
                return true;
            }
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                if (DotRect(index).Contains(args.Position))
                {
                    (void)GoTo(index);
                    return true;
                }
            }
            return UiElement::OnMousePressed(args);
        }

        /// <summary>键盘：左右切页、Home/End 到首尾、Space 下一页。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Left: Previous(); return true;
                case UiKey::Right:
                case UiKey::Space: Next(); return true;
                case UiKey::Home: return GoTo(0);
                case UiKey::End:
                    return GoTo(static_cast<Int32>(Items.Count()) - 1);
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>滚轮：向上上一页、向下一页。</summary>
        /// <param name="args">滚轮事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Delta > 0) { Previous(); } else { Next(); }
            return true;
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">标题文字颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">页面底色。</param>
        /// <param name="border">未选中圆点颜色。</param>
        /// <param name="hover">导航箭头/当前圆点颜色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            DotColor = border;
            AccentColor = hover;
        }

    private:
        /// <summary>在矩形内绘制左右箭头。</summary>
        static void DrawChevron(RenderContext& context, const UiRect& rect, bool left,
                                const Drawing::Color& color)
        {
            if (rect.IsEmpty()) { return; }
            const Int32 centerX = rect.X + rect.Width / 2;
            const Int32 centerY = rect.Y + rect.Height / 2;
            const Int32 direction = left ? -1 : 1;
            context.DrawLine(centerX - 3 * direction, centerY - 5,
                             centerX + 2 * direction, centerY, color);
            context.DrawLine(centerX + 2 * direction, centerY,
                             centerX - 3 * direction, centerY + 5, color);
        }
    };

    // ========================================================================
    //  ViewSwitcher
    // ========================================================================
    /// <summary>
    /// 视图切换条：可选的返回按钮 + 等宽视图项；选中项带高亮与下划线。
    /// 支持鼠标点击、左右方向键、Home/End、Backspace 触发返回。
    /// </summary>
    class ViewSwitcher final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ViewSwitcher"; }

        /// <summary>视图标题（按顺序排列）。</summary>
        Collections::List<String> Items;
        /// <summary>当前视图下标（空列表为 -1）。</summary>
        Int32 SelectedIndex = 0;
        /// <summary>是否显示左侧返回按钮。</summary>
        bool IsBackButtonVisible = true;
        /// <summary>返回按钮是否可用。</summary>
        bool IsBackButtonEnabled = true;
        /// <summary>返回按钮宽度。</summary>
        Int32 BackButtonWidth = 32;
        /// <summary>选择条高度。</summary>
        Int32 BarHeight = 36;
        /// <summary>单个视图项最小宽度。</summary>
        Int32 MinItemWidth = 96;
        /// <summary>底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFFF3F3F3u);
        /// <summary>普通文字色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF606060u);
        /// <summary>选中文字色。</summary>
        Drawing::Color SelectedForeground = Drawing::Color::Black;
        /// <summary>选中项下划线颜色。</summary>
        Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>选中项变化（参数为新下标）。</summary>
        DelegateList<void(ViewSwitcher&, Int32)> SelectedIndexChanged;
        /// <summary>点击返回按钮或按 Backspace。</summary>
        DelegateList<void(ViewSwitcher&)> BackRequested;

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

        /// <summary>切换视图。</summary>
        /// <param name="index">视图下标；越界时钳制。</param>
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

        /// <summary>触发返回请求。</summary>
        void RequestBack()
        {
            if (!IsBackButtonEnabled) { return; }
            (void)BackRequested.Invoke(*this);
        }

        /// <summary>返回按钮矩形。</summary>
        /// <returns>按钮矩形；不可见时为空。</returns>
        [[nodiscard]] UiRect BackButtonRect() const noexcept
        {
            if (!IsBackButtonVisible) { return UiRect(); }
            return UiRect(finalRect.X, finalRect.Y, BackButtonWidth, finalRect.Height);
        }

        /// <summary>第 index 个视图项矩形（返回按钮右侧等宽排列）。</summary>
        /// <param name="index">视图下标。</param>
        /// <returns>视图项矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect ItemRect(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count <= 0 || index < 0 || index >= count) { return UiRect(); }
            const Int32 left = finalRect.X + (IsBackButtonVisible ? BackButtonWidth : 0);
            const Int32 available = finalRect.X + finalRect.Width - left;
            const Int32 baseWidth = available / count;
            const Int32 x = left + index * baseWidth;
            const Int32 width = index == count - 1 ? finalRect.X + finalRect.Width - x
                                                   : baseWidth;
            return UiRect(x, finalRect.Y, width, finalRect.Height);
        }

        /// <summary>选中项底部指示条矩形。</summary>
        /// <returns>指示条矩形；无选中项时为空。</returns>
        [[nodiscard]] UiRect IndicatorRect() const noexcept
        {
            const UiRect item = ItemRect(SelectedIndex);
            if (item.IsEmpty()) { return UiRect(); }
            return UiRect(item.X + 10, item.Y + item.Height - 3, item.Width - 20, 2);
        }

        /// <summary>测量：返回按钮 + 视图项最小宽度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 count = Items.Count() == 0 ? 1 : static_cast<Int32>(Items.Count());
            const Int32 width = (IsBackButtonVisible ? BackButtonWidth : 0) +
                                count * MinItemWidth;
            return UiSize(width, BarHeight);
        }

        /// <summary>布局：记录最终矩形并钳制选中项。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            NormalizeSelection();
        }

        /// <summary>渲染：底色、返回箭头、视图文字与选中下划线。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRectangle(finalRect, Background);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            const UiRect back = BackButtonRect();
            if (!back.IsEmpty())
            {
                const Int32 centerX = back.X + back.Width / 2;
                const Int32 centerY = back.Y + back.Height / 2;
                const Drawing::Color color = IsBackButtonEnabled
                                                 ? SelectedForeground
                                                 : Drawing::Color::FromArgb(0xFFB0B0B0u);
                context.DrawLine(centerX + 3, centerY - 5, centerX - 2, centerY, color);
                context.DrawLine(centerX - 2, centerY, centerX + 3, centerY + 5, color);
            }
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect item = ItemRect(index);
                if (item.IsEmpty()) { continue; }
                const bool selected = index == SelectedIndex;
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

        /// <summary>鼠标点击：返回按钮或视图项。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            if (BackButtonRect().Contains(args.Position))
            {
                RequestBack();
                return true;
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

        /// <summary>键盘：左右切换、Home/End、Backspace 返回。</summary>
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
                case UiKey::Backspace:
                    if (!IsBackButtonEnabled) { return false; }
                    RequestBack();
                    return true;
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">普通与选中文字颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
            SelectedForeground = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">底色。</param>
        /// <param name="border">下划线颜色。</param>
        /// <param name="hover">选中文字颜色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            IndicatorColor = border;
            SelectedForeground = hover;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUIFLIP_H
