// ============================================================================
//  ASL/Gui/GuiWinUIToggleSplit.h
//  ToggleSplitButton —— 左侧可切换按下状态、右侧展开菜单的分裂按钮。
// ============================================================================
#ifndef ASL_GUI_WINUITOGGLESPLIT_H
#define ASL_GUI_WINUITOGGLESPLIT_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>切换式分裂按钮：主体切换 IsChecked，右侧箭头展开命令菜单。</summary>
    class ToggleSplitButton final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ToggleSplitButton"; }

        /// <summary>按钮文本。</summary>
        String Text;
        /// <summary>是否处于按下/选中状态。</summary>
        bool IsChecked = false;
        /// <summary>菜单是否展开。</summary>
        bool IsOpen = false;
        /// <summary>菜单项文本。</summary>
        Collections::List<String> Items;
        /// <summary>当前菜单项下标（-1 = 无）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>按钮高度。</summary>
        Int32 ButtonHeight = 32;
        /// <summary>右侧箭头宽度。</summary>
        Int32 SplitWidth = 28;
        /// <summary>菜单最小宽度。</summary>
        Int32 MenuMinWidth = 120;
        /// <summary>菜单项高度。</summary>
        Int32 MenuItemHeight = 28;
        /// <summary>常态底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFFFAFAFAu);
        /// <summary>按下状态底色。</summary>
        Drawing::Color CheckedBackground = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>文字颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>按下状态文字颜色。</summary>
        Drawing::Color CheckedForeground = Drawing::Color::White;
        /// <summary>边框/分隔线颜色。</summary>
        Drawing::Color BorderBrush = Drawing::Color::FromArgb(0xFFD0D0D0u);
        /// <summary>菜单底色。</summary>
        Drawing::Color MenuBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>按下状态变化。</summary>
        DelegateList<void(ToggleSplitButton&, bool)> CheckedChanged;
        /// <summary>菜单项被点击（参数为下标）。</summary>
        DelegateList<void(ToggleSplitButton&, Int32)> ItemInvoked;

        /// <summary>可聚焦。</summary>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>构造：关闭裁剪，让展开菜单可绘制到本体之外。</summary>
        ToggleSplitButton() { ClipToBounds = false; }

        /// <summary>设置按下状态并触发回调。</summary>
        /// <param name="checked">目标状态。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetChecked(bool checked)
        {
            if (IsChecked == checked) { return false; }
            IsChecked = checked;
            InvalidateVisual();
            (void)CheckedChanged.Invoke(*this, checked);
            return true;
        }

        /// <summary>切换按下状态。</summary>
        void Toggle() { (void)SetChecked(!IsChecked); }

        /// <summary>主体按钮矩形（左侧）。</summary>
        /// <returns>主体矩形。</returns>
        [[nodiscard]] UiRect MainRect() const noexcept
        {
            return UiRect(finalRect.X, finalRect.Y, finalRect.Width - SplitWidth,
                          finalRect.Height);
        }

        /// <summary>右侧箭头矩形。</summary>
        /// <returns>箭头矩形。</returns>
        [[nodiscard]] UiRect SplitRect() const noexcept
        {
            return UiRect(finalRect.X + finalRect.Width - SplitWidth, finalRect.Y,
                          SplitWidth, finalRect.Height);
        }

        /// <summary>菜单矩形（按钮下方）。</summary>
        /// <returns>菜单矩形。</returns>
        [[nodiscard]] UiRect MenuRect() const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            const Int32 height = count > 0 ? count * MenuItemHeight : MenuItemHeight;
            const Int32 width = finalRect.Width > MenuMinWidth ? finalRect.Width
                                                               : MenuMinWidth;
            return UiRect(finalRect.X, finalRect.Y + finalRect.Height, width, height);
        }

        /// <summary>第 index 个菜单项矩形。</summary>
        /// <param name="index">菜单项下标。</param>
        /// <returns>菜单项矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect MenuItemRect(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Items.Count())
            {
                return UiRect();
            }
            const UiRect menu = MenuRect();
            return UiRect(menu.X, menu.Y + index * MenuItemHeight, menu.Width,
                          MenuItemHeight);
        }

        /// <summary>测量：按文本宽度与固定高度估算。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            Int32 width = static_cast<Int32>(Text.Length()) * 6 + 40 + SplitWidth;
            if (width < 96) { width = 96; }
            return UiSize(width, ButtonHeight);
        }

        /// <summary>布局：记录最终矩形。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>渲染：主体、箭头、分隔线与菜单。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            context.FillRectangle(finalRect, IsChecked ? CheckedBackground : Background);
            context.DrawRectangleOutline(finalRect, BorderBrush);
            const UiRect split = SplitRect();
            context.FillRectangle(UiRect(split.X, split.Y, 1, split.Height), BorderBrush);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            const Int32 textWidth = static_cast<Int32>(Text.Length()) * 6;
            const UiRect main = MainRect();
            context.DrawText(Text.View(), main.X + (main.Width - textWidth) / 2,
                             main.Y + (main.Height - textHeight) / 2,
                             IsChecked ? CheckedForeground : Foreground, 1);
            const Int32 centerX = split.X + split.Width / 2;
            const Int32 centerY = split.Y + split.Height / 2;
            context.DrawLine(centerX - 4, centerY - 2, centerX, centerY + 2,
                             IsChecked ? CheckedForeground : Foreground);
            context.DrawLine(centerX, centerY + 2, centerX + 4, centerY - 2,
                             IsChecked ? CheckedForeground : Foreground);
            if (!IsOpen) { return; }
            const UiRect menu = MenuRect();
            context.FillRectangle(menu, MenuBackground);
            context.DrawRectangleOutline(menu, BorderBrush);
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect item = MenuItemRect(index);
                if (index == SelectedIndex)
                {
                    context.FillRectangle(item, Drawing::Color::FromArgb(0x110067C0u));
                }
                const String& label = Items[static_cast<SizeType>(index)];
                context.DrawText(label.View(), item.X + 10,
                                 item.Y + (item.Height - textHeight) / 2,
                                 Foreground, 1);
            }
        }

        /// <summary>命中测试：本体或展开的菜单。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回自身。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (finalRect.Contains(point)) { return this; }
            if (IsOpen && MenuRect().Contains(point)) { return this; }
            return nullptr;
        }

        /// <summary>鼠标点击：主体切换、箭头展开、菜单项触发。</summary>
        /// <param name="args">鼠标事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (IsOpen)
            {
                for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
                {
                    if (MenuItemRect(index).Contains(args.Position))
                    {
                        SelectedIndex = index;
                        IsOpen = false;
                        InvalidateVisual();
                        (void)ItemInvoked.Invoke(*this, index);
                        return true;
                    }
                }
                if (!finalRect.Contains(args.Position))
                {
                    IsOpen = false;
                    InvalidateVisual();
                    return true;
                }
            }
            if (!finalRect.Contains(args.Position)) { return false; }
            if (SplitRect().Contains(args.Position))
            {
                IsOpen = !IsOpen;
                InvalidateVisual();
                return true;
            }
            Toggle();
            return true;
        }

        /// <summary>键盘：Space/Enter 切换、Down/Up 菜单、Escape 关闭。</summary>
        /// <param name="args">键盘事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Space:
                case UiKey::Enter:
                    if (IsOpen && SelectedIndex >= 0)
                    {
                        IsOpen = false;
                        InvalidateVisual();
                        (void)ItemInvoked.Invoke(*this, SelectedIndex);
                        return true;
                    }
                    Toggle();
                    return true;
                case UiKey::Down:
                    if (Items.Count() == 0) { return false; }
                    IsOpen = true;
                    SelectedIndex = SelectedIndex + 1 < static_cast<Int32>(Items.Count())
                                        ? SelectedIndex + 1
                                        : 0;
                    InvalidateVisual();
                    return true;
                case UiKey::Up:
                    if (Items.Count() == 0) { return false; }
                    IsOpen = true;
                    SelectedIndex = SelectedIndex > 0
                                        ? SelectedIndex - 1
                                        : static_cast<Int32>(Items.Count()) - 1;
                    InvalidateVisual();
                    return true;
                case UiKey::Escape:
                    if (!IsOpen) { return false; }
                    IsOpen = false;
                    InvalidateVisual();
                    return true;
                default: return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">文字颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">常态底色。</param>
        /// <param name="border">边框颜色。</param>
        /// <param name="hover">按下状态底色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            Background = surface;
            BorderBrush = border;
            CheckedBackground = hover;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUITOGGLESPLIT_H
