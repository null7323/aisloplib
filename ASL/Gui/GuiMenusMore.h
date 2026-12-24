#pragma once
#ifndef ASL_GUI_MENUS_MORE_H
#define ASL_GUI_MENUS_MORE_H

// ============================================================================
//  ASL/Gui/GuiMenusMore.h
//  弹出菜单：菜单项、快捷键、复选标记与分隔线
//
//  背景
//  --------------------------------------------------------------------------
//  MenuBar 提供顶层菜单，本头的 PopupMenu 提供悬浮列表：
//    * 菜单项文本 + 右对齐快捷键；
//    * Enabled 为 false 的条目灰显且不响应；
//    * Checked 条目在左侧绘制勾选线；
//    * Separator 条目绘制一条水平分隔线；
//    * 悬停高亮、点击回调、Open/Close 控制显隐。
//  菜单以左上角为锚点，尺寸由内容与 DesiredWidth 共同决定。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 关闭时测量为 0 且不绘制；菜单矩形会被自身最终矩形裁剪；
//  * 分隔线高度固定 9，不计入条目索引（索引仍按 Items 下标）；
//  * 点击分隔线或禁用项不触发回调，也不关闭菜单；
//  * 所有事件通过 DelegateList 返回条目下标。
// ============================================================================

#include "Gui.h"

#include <algorithm>
#include <vector>

namespace ASL::Gui
{
    /// <summary>弹出菜单条目。</summary>
    struct PopupMenuItem final
    {
        /// <summary>文本。</summary>
        String Text;
        /// <summary>右对齐快捷键。</summary>
        String Shortcut;
        /// <summary>是否启用。</summary>
        bool Enabled = true;
        /// <summary>是否显示勾选标记。</summary>
        bool Checked = false;
        /// <summary>是否为分隔线。</summary>
        bool Separator = false;
    };

    /// <summary>弹出菜单。</summary>
    class PopupMenu final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "PopupMenu"; }

        /// <summary>条目。</summary>
        std::vector<PopupMenuItem> Items;
        /// <summary>是否打开。</summary>
        bool IsOpen = false;
        /// <summary>条目高度。</summary>
        Int32 ItemHeight = 28;
        /// <summary>分隔线高度。</summary>
        Int32 SeparatorHeight = 9;
        /// <summary>最小宽度。</summary>
        Int32 MinWidth = 140;
        /// <summary>背景色。</summary>
        Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF252526u);
        /// <summary>边框色。</summary>
        Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>悬停背景。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>文本色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>禁用文本色。</summary>
        Drawing::Color DisabledColor = Drawing::Color::FromArgb(0xFF707070u);
        /// <summary>快捷键颜色。</summary>
        Drawing::Color ShortcutColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>勾选标记颜色。</summary>
        Drawing::Color CheckColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>分隔线颜色。</summary>
        Drawing::Color SeparatorColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>阴影颜色。</summary>
        Drawing::Color ShadowColor = Drawing::Color::FromArgb(0x80000000u);
        /// <summary>圆角。</summary>
        Int32 CornerRadius = 8;

        /// <summary>构造：内边距 6。</summary>
        PopupMenu()
        {
            Padding = UiThickness(6);
        }

        /// <summary>别名 <c>ClickToken</c>：等价于声明中的目标类型。</summary>
        using ClickToken = DelegateList<void(PopupMenu&, Int32)>::Token;

        /// <summary>订阅条目点击。</summary>
        /// <param name="handler">回调（控件引用 + 条目下标）。</param>
        /// <returns>移除令牌。</returns>
        ClickToken AddClickHandler(
            const Delegate<void(PopupMenu&, Int32)>& handler)
        {
            return clickHandlers.Add(handler);
        }

        /// <summary>取消条目点击订阅。</summary>
        /// <param name="token">AddClickHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveClickHandler(ClickToken token)
        {
            return clickHandlers.Remove(token);
        }

        /// <summary>打开菜单并清空悬停。</summary>
        void Open()
        {
            IsOpen = true;
            hoverIndex = -1;
            InvalidateMeasure();
        }

        /// <summary>关闭菜单。</summary>
        void Close()
        {
            if (!IsOpen)
            {
                return;
            }
            IsOpen = false;
            hoverIndex = -1;
            InvalidateMeasure();
        }

        /// <summary>主题强调色（勾选标记）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            CheckColor = color;
        }

        /// <summary>主题表面色（背景/边框/悬停）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            BackgroundColor = surface;
            BorderColor = border;
            HoverBackground = hover;
        }

        /// <summary>主题前景色（文本）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
        }

        /// <summary>测量：内容宽度或最小宽度，高度按条目累加。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (!IsOpen)
            {
                return UiSize(0, 0);
            }
            Int32 width = MinWidth;
            for (const PopupMenuItem& item : Items)
            {
                if (item.Separator) { continue; }
                Int32 itemWidth = 22 + Padding.Left + Padding.Right
                                  + GuiFontMetrics::MeasureWidth(item.Text.View(), 1);
                if (!item.Shortcut.IsEmpty())
                {
                    itemWidth += 20 + GuiFontMetrics::MeasureWidth(item.Shortcut.View(), 1);
                }
                if (itemWidth > width) { width = itemWidth; }
            }
            return UiSize(width, ContentHeight() + Padding.Top + Padding.Bottom);
        }

        /// <summary>渲染菜单背景、条目、快捷键、勾选与分隔线。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (!IsOpen || finalRect.Width <= 0 || finalRect.Height <= 0)
            {
                return;
            }
            const UiRect menu = MenuRect();
            if (menu.Width <= 0 || menu.Height <= 0)
            {
                return;
            }
            if (!ShadowColor.IsTransparent())
            {
                context.FillSoftShadow(menu, ShadowColor, CornerRadius, 2, 4,
                                       4);
            }
            context.FillRoundedRectangle(menu, BackgroundColor, CornerRadius);
            if (!BorderColor.IsTransparent())
            {
                context.DrawRoundedRectangleOutline(menu, BorderColor,
                                                    CornerRadius, 1);
            }
            Int32 y = menu.Y + Padding.Top;
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            for (SizeType index = 0; index < Items.size(); ++index)
            {
                const PopupMenuItem& item = Items[index];
                if (item.Separator)
                {
                    const Int32 lineY = y + SeparatorHeight / 2;
                    context.FillRectangle(
                        UiRect(menu.X + 8, lineY, menu.Width - 16, 1),
                        SeparatorColor);
                    y += SeparatorHeight;
                    continue;
                }
                const UiRect row(menu.X + 2, y, menu.Width - 4, ItemHeight);
                if (static_cast<Int32>(index) == hoverIndex && item.Enabled)
                {
                    context.FillRoundedRectangle(
                        UiRect(row.X, row.Y + 1, row.Width, row.Height - 2),
                        HoverBackground, 5);
                }
                if (item.Checked)
                {
                    const Int32 checkX = menu.X + 9;
                    const Int32 checkY = y + ItemHeight / 2;
                    context.DrawLine(checkX, checkY, checkX + 3, checkY + 3,
                                     CheckColor);
                    context.DrawLine(checkX + 3, checkY + 3, checkX + 9,
                                     checkY - 4, CheckColor);
                }
                const Drawing::Color textColor =
                    item.Enabled ? Foreground : DisabledColor;
                context.DrawText(item.Text.View(),
                                 menu.X + Padding.Left + 16,
                                 y + (ItemHeight - textHeight) / 2, textColor, 1);
                if (!item.Shortcut.IsEmpty())
                {
                    const Int32 shortcutWidth =
                        GuiFontMetrics::MeasureWidth(item.Shortcut.View(), 1);
                    context.DrawText(
                        item.Shortcut.View(),
                        menu.X + menu.Width - Padding.Right - shortcutWidth,
                        y + (ItemHeight - textHeight) / 2,
                        item.Enabled ? ShortcutColor : DisabledColor, 1);
                }
                y += ItemHeight;
            }
        }

        /// <summary>移动：更新悬停条目。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            if (!IsOpen)
            {
                return UiElement::OnMouseMove(args);
            }
            hoverIndex = IndexAt(args.Position);
            return UiElement::OnMouseMove(args) || hoverIndex >= 0;
        }

        /// <summary>按下：记录可点击条目。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsOpen || !IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            const Int32 index = IndexAt(args.Position);
            if (index < 0 || !IsClickable(index))
            {
                return false;
            }
            pressedIndex = index;
            return true;
        }

        /// <summary>释放：同一条目内完成点击并关闭。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const Int32 pending = pressedIndex;
            pressedIndex = -1;
            if (pending < 0 || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMouseReleased(args);
            }
            if (IndexAt(args.Position) == pending && IsClickable(pending))
            {
                Close();
                (void)clickHandlers.Invoke(*this, pending);
                return true;
            }
            return false;
        }

    private:
        /// <summary>悬停下标。</summary>
        Int32 hoverIndex = -1;
        /// <summary>按下下标。</summary>
        Int32 pressedIndex = -1;
        /// <summary>点击回调。</summary>
        DelegateList<void(PopupMenu&, Int32)> clickHandlers;

        /// <summary>内容高度（不含内边距）。</summary>
        [[nodiscard]] Int32 ContentHeight() const noexcept
        {
            Int32 height = 0;
            for (const PopupMenuItem& item : Items)
            {
                height += item.Separator ? SeparatorHeight : ItemHeight;
            }
            return height;
        }

        /// <summary>菜单矩形（左上角锚定，受最终矩形裁剪）。</summary>
        [[nodiscard]] UiRect MenuRect() const noexcept
        {
            Int32 width = DesiredWidth > 0 ? DesiredWidth : MinWidth;
            const UiSize measured = MeasureContentWidth();
            if (measured.Width > width) { width = measured.Width; }
            Int32 height = ContentHeight() + Padding.Top + Padding.Bottom;
            if (width > finalRect.Width) { width = finalRect.Width; }
            if (height > finalRect.Height) { height = finalRect.Height; }
            return UiRect(finalRect.X, finalRect.Y, width, height);
        }

        /// <summary>内容所需宽度。</summary>
        [[nodiscard]] UiSize MeasureContentWidth() const noexcept
        {
            Int32 width = 0;
            for (const PopupMenuItem& item : Items)
            {
                if (item.Separator) { continue; }
                Int32 itemWidth = Padding.Left + Padding.Right + 22
                                  + GuiFontMetrics::MeasureWidth(item.Text.View(), 1);
                if (!item.Shortcut.IsEmpty())
                {
                    itemWidth += 20
                                 + GuiFontMetrics::MeasureWidth(item.Shortcut.View(), 1);
                }
                if (itemWidth > width) { width = itemWidth; }
            }
            return UiSize(width, 0);
        }

        /// <summary>把坐标换算成条目下标。</summary>
        [[nodiscard]] Int32 IndexAt(const UiPoint& point) const
        {
            const UiRect menu = MenuRect();
            if (!menu.Contains(point))
            {
                return -1;
            }
            Int32 y = menu.Y + Padding.Top;
            const SizeType ItemsSize = Items.size();
            for (SizeType index = 0; index < ItemsSize; ++index)
            {
                const PopupMenuItem& item = Items[index];
                const Int32 slot = item.Separator ? SeparatorHeight
                                                   : ItemHeight;
                if (point.Y >= y && point.Y < y + slot)
                {
                    return static_cast<Int32>(index);
                }
                y += slot;
            }
            return -1;
        }

        /// <summary>条目是否可点击。</summary>
        [[nodiscard]] bool IsClickable(Int32 index) const
        {
            if (index < 0 || index >= static_cast<Int32>(Items.size()))
            {
                return false;
            }
            const PopupMenuItem& item = Items[static_cast<SizeType>(index)];
            return !item.Separator && item.Enabled;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_MENUS_MORE_H
