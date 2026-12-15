// ============================================================================
//  ASL/Gui/GuiWinUISwipe.h
//  SwipeControl —— 滑动操作容器：左右滑动露出操作按钮。
//
//  鼠标按下记录起点，释放时按水平位移超过阈值决定展开方向；展开后可点击
//  操作按钮（触发 ActionInvoked 并自动收起）。键盘左右/Escape/Enter 同样可用。
// ============================================================================
#ifndef ASL_GUI_WINUISWIPE_H
#define ASL_GUI_WINUISWIPE_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>滑动操作容器：左右滑动露出操作按钮。</summary>
    class SwipeControl final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "SwipeControl"; }

        /// <summary>从左侧展开的操作（右滑露出）。</summary>
        Collections::List<String> StartActions;
        /// <summary>从右侧展开的操作（左滑露出）。</summary>
        Collections::List<String> EndActions;
        /// <summary>单个操作按钮宽度。</summary>
        Int32 ActionWidth = 72;
        /// <summary>触发展开的最小水平位移。</summary>
        Int32 SwipeThreshold = 40;
        /// <summary>是否已展开。</summary>
        bool IsOpen = false;
        /// <summary>展开侧：true 为左侧操作，false 为右侧操作。</summary>
        bool OpenAtStart = true;
        /// <summary>内容底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFFFAFAFAu);
        /// <summary>左侧操作底色。</summary>
        Drawing::Color StartActionColor = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>右侧操作底色。</summary>
        Drawing::Color EndActionColor = Drawing::Color::FromArgb(0xFFC42B1Cu);
        /// <summary>操作文字颜色。</summary>
        Drawing::Color ActionForeground = Drawing::Color::White;
        /// <summary>展开状态变化（参数为是否展开）。</summary>
        DelegateList<void(SwipeControl&, bool)> OpenChanged;
        /// <summary>操作被触发（侧：0 左/1 右；下标）。</summary>
        DelegateList<void(SwipeControl&, Int32, Int32)> ActionInvoked;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>展开左侧操作。</summary>
        void Open(bool atStart)
        {
            if (StartActions.Count() == 0 && EndActions.Count() == 0) { return; }
            if (atStart && StartActions.Count() == 0) { atStart = false; }
            if (!atStart && EndActions.Count() == 0) { atStart = true; }
            if (IsOpen && OpenAtStart == atStart) { return; }
            IsOpen = true;
            OpenAtStart = atStart;
            InvalidateVisual();
            (void)OpenChanged.Invoke(*this, true);
        }

        /// <summary>收起操作区。</summary>
        void Close()
        {
            if (!IsOpen) { return; }
            IsOpen = false;
            InvalidateVisual();
            (void)OpenChanged.Invoke(*this, false);
        }

        /// <summary>左侧操作按钮矩形。</summary>
        /// <param name="index">操作下标。</param>
        /// <returns>按钮矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect StartActionRect(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= StartActions.Count())
            {
                return UiRect();
            }
            return UiRect(finalRect.X + index * ActionWidth, finalRect.Y,
                          ActionWidth, finalRect.Height);
        }

        /// <summary>右侧操作按钮矩形（从右向左排列）。</summary>
        /// <param name="index">操作下标。</param>
        /// <returns>按钮矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect EndActionRect(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(EndActions.Count());
            if (index < 0 || index >= count) { return UiRect(); }
            return UiRect(finalRect.X + finalRect.Width - (count - index) * ActionWidth,
                          finalRect.Y, ActionWidth, finalRect.Height);
        }

        /// <summary>内容区矩形（展开时让出操作区）。</summary>
        /// <returns>内容矩形。</returns>
        [[nodiscard]] UiRect ContentRect() const noexcept
        {
            if (!IsOpen) { return finalRect; }
            if (OpenAtStart)
            {
                const Int32 offset = static_cast<Int32>(StartActions.Count()) * ActionWidth;
                return UiRect(finalRect.X + offset, finalRect.Y,
                              finalRect.Width - offset, finalRect.Height);
            }
            const Int32 offset = static_cast<Int32>(EndActions.Count()) * ActionWidth;
            return UiRect(finalRect.X, finalRect.Y,
                          finalRect.Width - offset, finalRect.Height);
        }

        /// <summary>测量：沿用可用尺寸。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(available.Width > 0 ? available.Width : 240,
                          available.Height > 0 ? available.Height : 56);
        }

        /// <summary>布局：记录最终矩形。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>渲染：内容底色与展开的操作按钮。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRectangle(finalRect, Background);
            if (!IsOpen) { return; }
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            if (OpenAtStart)
            {
                for (Int32 index = 0; index < static_cast<Int32>(StartActions.Count()); ++index)
                {
                    const UiRect action = StartActionRect(index);
                    if (action.IsEmpty()) { continue; }
                    context.FillRectangle(action, StartActionColor);
                    const String& label = StartActions[static_cast<SizeType>(index)];
                    const Int32 textWidth = static_cast<Int32>(label.Length()) * 6;
                    context.DrawText(label.View(),
                                     action.X + (action.Width - textWidth) / 2,
                                     action.Y + (action.Height - textHeight) / 2,
                                     ActionForeground, 1);
                }
            }
            else
            {
                for (Int32 index = 0; index < static_cast<Int32>(EndActions.Count()); ++index)
                {
                    const UiRect action = EndActionRect(index);
                    if (action.IsEmpty()) { continue; }
                    context.FillRectangle(action, EndActionColor);
                    const String& label = EndActions[static_cast<SizeType>(index)];
                    const Int32 textWidth = static_cast<Int32>(label.Length()) * 6;
                    context.DrawText(label.View(),
                                     action.X + (action.Width - textWidth) / 2,
                                     action.Y + (action.Height - textHeight) / 2,
                                     ActionForeground, 1);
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

        /// <summary>鼠标按下：记录滑动起点或点击已展开的操作。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            if (IsOpen)
            {
                if (OpenAtStart)
                {
                    for (Int32 index = 0; index < static_cast<Int32>(StartActions.Count()); ++index)
                    {
                        if (StartActionRect(index).Contains(args.Position))
                        {
                            (void)ActionInvoked.Invoke(*this, 0, index);
                            Close();
                            return true;
                        }
                    }
                }
                else
                {
                    for (Int32 index = 0; index < static_cast<Int32>(EndActions.Count()); ++index)
                    {
                        if (EndActionRect(index).Contains(args.Position))
                        {
                            (void)ActionInvoked.Invoke(*this, 1, index);
                            Close();
                            return true;
                        }
                    }
                }
                Close();
                return true;
            }
            pressX = args.Position.X;
            dragging = true;
            return true;
        }

        /// <summary>鼠标释放：按水平位移决定展开方向。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            if (!dragging) { return UiElement::OnMouseReleased(args); }
            dragging = false;
            const Int32 delta = args.Position.X - pressX;
            if (delta >= SwipeThreshold) { Open(true); return true; }
            if (delta <= -SwipeThreshold) { Open(false); return true; }
            return true;
        }

        /// <summary>键盘：左右展开、Escape 收起、Enter 触发第一个操作。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Right: Open(true); return true;
                case UiKey::Left: Open(false); return true;
                case UiKey::Escape:
                    if (!IsOpen) { return false; }
                    Close();
                    return true;
                case UiKey::Enter:
                    if (!IsOpen) { return false; }
                    if (OpenAtStart && StartActions.Count() > 0)
                    {
                        (void)ActionInvoked.Invoke(*this, 0, 0);
                        Close();
                        return true;
                    }
                    if (!OpenAtStart && EndActions.Count() > 0)
                    {
                        (void)ActionInvoked.Invoke(*this, 1, 0);
                        Close();
                        return true;
                    }
                    return false;
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">操作文字颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            ActionForeground = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">内容底色。</param>
        /// <param name="border">左侧操作底色。</param>
        /// <param name="hover">右侧操作底色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            StartActionColor = border;
            EndActionColor = hover;
        }

    private:
        /// <summary>按下时的 X 坐标。</summary>
        Int32 pressX = 0;
        /// <summary>是否处于拖动状态。</summary>
        bool dragging = false;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUISWIPE_H
