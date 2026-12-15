// ============================================================================
//  ASL/Gui/GuiWinUIPivot.h
//  Pivot —— 顶部页签条 + 下方内容区的旋转视图（WinUI Pivot 的简化对应物）。
//
//    * 页签按文本宽度自适应（不小于 ItemMinWidth），总宽超出时水平滚动；
//    * 选中页签绘制强调色下划线；左右方向键/Home/End 切换，滚轮滚动页签条；
//    * 内容区通过 ContentRenderer 回调绘制，控件本身不持有内容子树。
//  与 TabView 的分工：TabView 负责可关闭/可新增的多文档标签与内容子树，
//  Pivot 只做轻量页签导航（常用于设置页、仪表盘分栏）。
// ============================================================================
#ifndef ASL_GUI_WINUIPIVOT_H
#define ASL_GUI_WINUIPIVOT_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>页签条 + 内容区的旋转视图。</summary>
    class Pivot final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Pivot"; }

        /// <summary>页签文本。</summary>
        Collections::List<String> Items;
        /// <summary>当前选中下标（无项时为 -1）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>页签条高度。</summary>
        Int32 HeaderHeight = 40;
        /// <summary>单个页签最小宽度。</summary>
        Int32 ItemMinWidth = 90;
        /// <summary>页签左右内边距。</summary>
        Int32 ItemPadding = 12;
        /// <summary>页签条水平滚动偏移。</summary>
        Int32 ScrollOffset = 0;
        /// <summary>滚轮每格滚动距离。</summary>
        Int32 WheelStep = 24;
        /// <summary>是否循环切换（首尾相接）。</summary>
        bool IsLooping = false;
        /// <summary>页签条底色。</summary>
        Drawing::Color HeaderBackground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>未选中页签文字颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF505050u);
        /// <summary>选中页签文字颜色。</summary>
        Drawing::Color SelectedForeground = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>选中指示条颜色。</summary>
        Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>选中项变化通知（参数为新的下标）。</summary>
        DelegateList<void(Pivot&, Int32)> SelectionChanged;
        /// <summary>内容区绘制回调（参数为内容矩形）。</summary>
        DelegateList<void(Pivot&, RenderContext&, const UiRect&)> ContentRenderer;

        /// <summary>构造：默认选中第 0 页（有项时由调用方补设）。</summary>
        Pivot() = default;

        /// <summary>把选中下标钳制到有效范围（无项时为 -1）。</summary>
        void NormalizeSelection() noexcept
        {
            if (Items.Count() == 0)
            {
                SelectedIndex = -1;
                return;
            }
            if (SelectedIndex < 0) { SelectedIndex = 0; }
            if (SelectedIndex >= static_cast<Int32>(Items.Count()))
            {
                SelectedIndex = static_cast<Int32>(Items.Count()) - 1;
            }
        }

        /// <summary>选择指定页签（自动可见并按需滚动）。</summary>
        /// <param name="index">页签下标。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetSelectedIndex(Int32 index)
        {
            if (Items.Count() == 0) { return false; }
            if (index < 0) { index = 0; }
            if (index >= static_cast<Int32>(Items.Count()))
            {
                index = static_cast<Int32>(Items.Count()) - 1;
            }
            if (index == SelectedIndex) { return false; }
            SelectedIndex = index;
            EnsureVisible(index);
            InvalidateVisual();
            (void)SelectionChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>单个页签宽度（按文本估算，不小于 ItemMinWidth）。</summary>
        /// <param name="index">页签下标。</param>
        /// <returns>宽度；越界返回 0。</returns>
        [[nodiscard]] Int32 ItemWidth(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Items.Count()) { return 0; }
            Int32 width = static_cast<Int32>(Items[static_cast<SizeType>(index)].Length()) * 6 +
                          ItemPadding * 2;
            if (width < ItemMinWidth) { width = ItemMinWidth; }
            return width;
        }

        /// <summary>全部页签的总宽度。</summary>
        /// <returns>总宽度。</returns>
        [[nodiscard]] Int32 HeaderContentWidth() const noexcept
        {
            Int32 total = 0;
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                total += ItemWidth(index);
            }
            return total;
        }

        /// <summary>页签条最大滚动偏移。</summary>
        /// <returns>最大偏移（不小于 0）。</returns>
        [[nodiscard]] Int32 MaxScroll() const noexcept
        {
            const Int32 total = HeaderContentWidth();
            const Int32 available = finalRect.Width;
            return total > available ? total - available : 0;
        }

        /// <summary>设置滚动偏移（自动钳制）。</summary>
        /// <param name="value">目标偏移。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetScrollOffset(Int32 value)
        {
            if (value < 0) { value = 0; }
            const Int32 maxScroll = MaxScroll();
            if (value > maxScroll) { value = maxScroll; }
            if (value == ScrollOffset) { return false; }
            ScrollOffset = value;
            InvalidateVisual();
            return true;
        }

        /// <summary>页签矩形。</summary>
        /// <param name="index">页签下标。</param>
        /// <returns>矩形；越界返回空矩形。</returns>
        [[nodiscard]] UiRect HeaderRect(Int32 index) const noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Items.Count()) { return UiRect(); }
            Int32 x = finalRect.X - ScrollOffset;
            for (Int32 i = 0; i < index; ++i) { x += ItemWidth(i); }
            return UiRect(x, finalRect.Y, ItemWidth(index), HeaderHeight);
        }

        /// <summary>当前选中页签矩形。</summary>
        /// <returns>矩形；无选中返回空矩形。</returns>
        [[nodiscard]] UiRect SelectedHeaderRect() const noexcept
        {
            return HeaderRect(SelectedIndex);
        }

        /// <summary>内容区矩形（页签条下方）。</summary>
        /// <returns>内容矩形。</returns>
        [[nodiscard]] UiRect ContentArea() const noexcept
        {
            const Int32 top = HeaderHeight < finalRect.Height ? HeaderHeight
                                                              : finalRect.Height;
            return UiRect(finalRect.X, finalRect.Y + top, finalRect.Width,
                          finalRect.Height - top);
        }

        /// <summary>确保指定页签可见（按需调整 ScrollOffset）。</summary>
        /// <param name="index">页签下标。</param>
        void EnsureVisible(Int32 index) noexcept
        {
            if (index < 0 || static_cast<SizeType>(index) >= Items.Count()) { return; }
            Int32 left = 0;
            for (Int32 i = 0; i < index; ++i) { left += ItemWidth(i); }
            const Int32 right = left + ItemWidth(index);
            if (left < ScrollOffset) { ScrollOffset = left; }
            else if (right > ScrollOffset + finalRect.Width)
            {
                ScrollOffset = right - finalRect.Width;
            }
            if (ScrollOffset < 0) { ScrollOffset = 0; }
            const Int32 maxScroll = MaxScroll();
            if (ScrollOffset > maxScroll) { ScrollOffset = maxScroll; }
        }

        /// <summary>测量：高度取页签条高度。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = available.Width > 0 ? available.Width : HeaderContentWidth();
            if (width <= 0) { width = ItemMinWidth; }
            return UiSize(width, HeaderHeight);
        }

        /// <summary>排列：记录矩形并钳制滚动偏移。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            finalRect = rect;
            const Int32 maxScroll = MaxScroll();
            if (ScrollOffset > maxScroll) { ScrollOffset = maxScroll; }
            if (ScrollOffset < 0) { ScrollOffset = 0; }
        }

        /// <summary>渲染：页签条、选中指示条与内容区回调。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect header(finalRect.X, finalRect.Y, finalRect.Width, HeaderHeight);
            context.FillRectangle(header, HeaderBackground);
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            context.PushClip(header);
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                const UiRect item = HeaderRect(index);
                if (item.X + item.Width <= finalRect.X || item.X >= finalRect.X + finalRect.Width)
                {
                    continue;
                }
                const String& label = Items[static_cast<SizeType>(index)];
                const Int32 textWidth = static_cast<Int32>(label.Length()) * 6;
                const bool selected = (index == SelectedIndex);
                context.DrawText(label.View(), item.X + (item.Width - textWidth) / 2,
                                 item.Y + (item.Height - textHeight) / 2,
                                 selected ? SelectedForeground : Foreground, 1);
                if (selected)
                {
                    context.FillRectangle(UiRect(item.X, item.Y + item.Height - 3,
                                                 item.Width, 3),
                                          IndicatorColor);
                }
            }
            context.PopClip();
            if (!ContentRenderer.IsEmpty())
            {
                (void)ContentRenderer.Invoke(*this, context, ContentArea());
            }
        }

        /// <summary>命中测试：整体矩形。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回自身。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (!finalRect.Contains(point)) { return nullptr; }
            return this;
        }

        /// <summary>鼠标点击页签。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>命中页签返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                if (HeaderRect(index).Contains(args.Position))
                {
                    (void)SetSelectedIndex(index);
                    return true;
                }
            }
            return finalRect.Contains(args.Position);
        }

        /// <summary>滚轮：水平滚动页签条。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>可滚动时返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled || args.Delta == 0) { return false; }
            const Int32 step = args.Delta > 0 ? -WheelStep : WheelStep;
            if (MaxScroll() == 0) { return false; }
            (void)SetScrollOffset(ScrollOffset + step);
            return true;
        }

        /// <summary>键盘：左右/Home/End 切换，PageUp/PageDown 滚动。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || Items.Count() == 0) { return false; }
            const Int32 count = static_cast<Int32>(Items.Count());
            switch (args.Key)
            {
                case UiKey::Left:
                    (void)SetSelectedIndex(SelectedIndex > 0 ? SelectedIndex - 1
                                                             : (IsLooping ? count - 1 : 0));
                    return true;
                case UiKey::Right:
                    (void)SetSelectedIndex(SelectedIndex + 1 < count ? SelectedIndex + 1
                                                                     : (IsLooping ? 0 : count - 1));
                    return true;
                case UiKey::Home: (void)SetSelectedIndex(0); return true;
                case UiKey::End: (void)SetSelectedIndex(count - 1); return true;
                case UiKey::PageUp: return SetScrollOffset(ScrollOffset - finalRect.Width);
                case UiKey::PageDown: return SetScrollOffset(ScrollOffset + finalRect.Width);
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
        /// <param name="surface">页签条底色。</param>
        /// <param name="border">边框颜色。</param>
        /// <param name="hover">强调色（用作选中文字/指示条）。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            HeaderBackground = surface;
            (void)border;
            SelectedForeground = hover;
            IndicatorColor = hover;
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUIPIVOT_H
