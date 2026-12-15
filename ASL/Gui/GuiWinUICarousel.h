// ============================================================================
//  ASL/Gui/GuiWinUICarousel.h
//  Carousel —— 封面流式轮播：中间为主体项，左右各露出一个缩小的侧项。
//
//    * 居中项按 ItemWidth×ItemHeight 绘制，侧项按 SideScalePercent 缩小并变暗；
//    * 支持循环（IsLooping）或首尾钳制；点击箭头/侧项切换，滚轮与方向键可用；
//    * 项内容默认绘制居中文本，也可通过 ItemRenderer 回调自绘。
//  与 FlipView（整页翻页）、ItemsView（虚拟化网格）互补，适合图片/卡片浏览。
// ============================================================================
#ifndef ASL_GUI_WINUICAROUSEL_H
#define ASL_GUI_WINUICAROUSEL_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>封面流轮播控件。</summary>
    class Carousel final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Carousel"; }

        /// <summary>项标题。</summary>
        Collections::List<String> Items;
        /// <summary>当前居中项下标（空列表为 -1）。</summary>
        Int32 SelectedIndex = -1;
        /// <summary>居中项宽度。</summary>
        Int32 ItemWidth = 200;
        /// <summary>居中项高度。</summary>
        Int32 ItemHeight = 140;
        /// <summary>侧项缩放百分比（0..100）。</summary>
        Int32 SideScalePercent = 70;
        /// <summary>侧项中心相对居中项中心的水平偏移。</summary>
        Int32 Spacing = 90;
        /// <summary>左右箭头边长。</summary>
        Int32 ArrowSize = 24;
        /// <summary>是否循环浏览。</summary>
        bool IsLooping = true;
        /// <summary>是否显示左右箭头。</summary>
        bool ShowArrows = true;
        /// <summary>卡片底色。</summary>
        Drawing::Color ItemBackground = Drawing::Color::FromArgb(0xFFFFFFFFu);
        /// <summary>卡片边框颜色。</summary>
        Drawing::Color ItemBorder = Drawing::Color::FromArgb(0xFFD0D0D0u);
        /// <summary>文字颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFF202020u);
        /// <summary>居中项强调色（边框与箭头）。</summary>
        Drawing::Color Accent = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>选中项变化通知（参数为新的下标）。</summary>
        DelegateList<void(Carousel&, Int32)> SelectionChanged;
        /// <summary>自定义项绘制回调（参数为下标与矩形；未设置时绘制标题）。</summary>
        DelegateList<void(Carousel&, RenderContext&, Int32, const UiRect&)> ItemRenderer;

        /// <summary>把选中下标钳制到有效范围。</summary>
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

        /// <summary>选择指定项。</summary>
        /// <param name="index">目标下标（越界时钳制）。</param>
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
            InvalidateVisual();
            (void)SelectionChanged.Invoke(*this, index);
            return true;
        }

        /// <summary>下一项（循环或钳制）。</summary>
        /// <returns>发生变化返回 true。</returns>
        bool Next()
        {
            if (Items.Count() == 0) { return false; }
            const Int32 count = static_cast<Int32>(Items.Count());
            if (SelectedIndex + 1 < count) { return SetSelectedIndex(SelectedIndex + 1); }
            return IsLooping ? SetSelectedIndex(0) : false;
        }

        /// <summary>上一项（循环或钳制）。</summary>
        /// <returns>发生变化返回 true。</returns>
        bool Previous()
        {
            if (Items.Count() == 0) { return false; }
            const Int32 count = static_cast<Int32>(Items.Count());
            if (SelectedIndex > 0) { return SetSelectedIndex(SelectedIndex - 1); }
            return IsLooping ? SetSelectedIndex(count - 1) : false;
        }

        /// <summary>相对居中项的有符号偏移（循环时取最短环距）。</summary>
        /// <param name="index">项下标。</param>
        /// <returns>偏移：0 居中、±1 为左右侧项、其余隐藏。</returns>
        [[nodiscard]] Int32 RelativeOffset(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(Items.Count());
            if (count == 0 || index < 0 || index >= count || SelectedIndex < 0) { return 1000; }
            Int32 offset = index - SelectedIndex;
            if (!IsLooping) { return offset; }
            if (offset > count / 2) { offset -= count; }
            else if (offset < -(count / 2)) { offset += count; }
            return offset;
        }

        /// <summary>居中项矩形。</summary>
        /// <returns>矩形。</returns>
        [[nodiscard]] UiRect CenterRect() const noexcept
        {
            return UiRect(finalRect.X + (finalRect.Width - ItemWidth) / 2,
                          finalRect.Y + (finalRect.Height - ItemHeight) / 2,
                          ItemWidth, ItemHeight);
        }

        /// <summary>项矩形（仅居中项与相邻两项有值）。</summary>
        /// <param name="index">项下标。</param>
        /// <returns>矩形；不可见项返回空矩形。</returns>
        [[nodiscard]] UiRect ItemRect(Int32 index) const noexcept
        {
            const Int32 offset = RelativeOffset(index);
            if (offset == 0) { return CenterRect(); }
            if (offset != 1 && offset != -1) { return UiRect(); }
            const UiRect center = CenterRect();
            const Int32 scale = SideScalePercent < 10 ? 10
                                                      : (SideScalePercent > 100 ? 100
                                                                                : SideScalePercent);
            const Int32 width = ItemWidth * scale / 100;
            const Int32 height = ItemHeight * scale / 100;
            const Int32 centerX = center.X + center.Width / 2;
            const Int32 centerY = center.Y + center.Height / 2;
            return UiRect(centerX + offset * Spacing - width / 2, centerY + 10 - height / 2,
                          width, height);
        }

        /// <summary>左箭头矩形。</summary>
        /// <returns>矩形；隐藏时为空。</returns>
        [[nodiscard]] UiRect LeftArrowRect() const noexcept
        {
            if (!ShowArrows) { return UiRect(); }
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            return UiRect(finalRect.X + 8, centerY - ArrowSize / 2, ArrowSize, ArrowSize);
        }

        /// <summary>右箭头矩形。</summary>
        /// <returns>矩形；隐藏时为空。</returns>
        [[nodiscard]] UiRect RightArrowRect() const noexcept
        {
            if (!ShowArrows) { return UiRect(); }
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            return UiRect(finalRect.X + finalRect.Width - 8 - ArrowSize,
                          centerY - ArrowSize / 2, ArrowSize, ArrowSize);
        }

        /// <summary>测量：按可用空间与项尺寸决定期望尺寸。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            Int32 width = ItemWidth + Spacing * 2 + 16;
            Int32 height = ItemHeight + 40;
            if (available.Width > 0 && available.Width < width) { width = available.Width; }
            if (available.Height > 0 && available.Height < height) { height = available.Height; }
            return UiSize(width, height);
        }

        /// <summary>排列：记录矩形。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override { finalRect = rect; }

        /// <summary>渲染：侧项（变暗）→ 居中项 → 箭头。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Items.Count() == 0) { return; }
            const Int32 count = static_cast<Int32>(Items.Count());
            // 先画远侧项，再画居中项，保证层次
            for (Int32 index = 0; index < count; ++index)
            {
                const Int32 offset = RelativeOffset(index);
                if (offset == 0) { continue; }
                DrawItem(context, index, ItemRect(index), false);
            }
            DrawItem(context, SelectedIndex, ItemRect(SelectedIndex), true);
            if (!ShowArrows) { return; }
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
            const UiRect left = LeftArrowRect();
            const UiRect right = RightArrowRect();
            context.DrawText("<", left.X + (left.Width - 6) / 2,
                             left.Y + (left.Height - textHeight) / 2, Accent, 1);
            context.DrawText(">", right.X + (right.Width - 6) / 2,
                             right.Y + (right.Height - textHeight) / 2, Accent, 1);
        }

        /// <summary>命中测试：整体矩形。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中时返回自身。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            return finalRect.Contains(point) ? this : nullptr;
        }

        /// <summary>鼠标点击：箭头翻页、侧项切换、居中项不处理。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            if (ShowArrows && LeftArrowRect().Contains(args.Position))
            {
                (void)Previous();
                return true;
            }
            if (ShowArrows && RightArrowRect().Contains(args.Position))
            {
                (void)Next();
                return true;
            }
            for (Int32 index = 0; index < static_cast<Int32>(Items.Count()); ++index)
            {
                if (RelativeOffset(index) == 0) { continue; }
                if (ItemRect(index).Contains(args.Position))
                {
                    (void)SetSelectedIndex(index);
                    return true;
                }
            }
            return finalRect.Contains(args.Position);
        }

        /// <summary>滚轮：向上/左切换上一项。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled || args.Delta == 0) { return false; }
            if (args.Delta > 0) { return Previous(); }
            return Next();
        }

        /// <summary>键盘：左右/Home/End 切换。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || Items.Count() == 0) { return false; }
            switch (args.Key)
            {
                case UiKey::Left: return Previous();
                case UiKey::Right: return Next();
                case UiKey::Home: return SetSelectedIndex(0);
                case UiKey::End: return SetSelectedIndex(static_cast<Int32>(Items.Count()) - 1);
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
        /// <param name="surface">卡片底色。</param>
        /// <param name="border">卡片边框。</param>
        /// <param name="hover">强调色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            ItemBackground = surface;
            ItemBorder = border;
            Accent = hover;
        }

    private:
        /// <summary>绘制单个项（侧项附加半透明变暗）。</summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="index">项下标。</param>
        /// <param name="rect">项矩形。</param>
        /// <param name="selected">是否居中项。</param>
        void DrawItem(RenderContext& context, Int32 index, const UiRect& rect, bool selected)
        {
            if (rect.Width <= 0 || rect.Height <= 0) { return; }
            context.FillRoundedRectangle(rect, ItemBackground, 6);
            context.DrawRectangleOutline(rect, selected ? Accent : ItemBorder);
            if (!ItemRenderer.IsEmpty())
            {
                (void)ItemRenderer.Invoke(*this, context, index, rect);
            }
            else
            {
                const String& label = Items[static_cast<SizeType>(index)];
                const Int32 textWidth = static_cast<Int32>(label.Length()) * 6;
                const Int32 textHeight = GuiFontMetrics::MeasureHeight(1);
                context.DrawText(label.View(), rect.X + (rect.Width - textWidth) / 2,
                                 rect.Y + (rect.Height - textHeight) / 2,
                                 Foreground, 1);
            }
            if (!selected)
            {
                context.FillRectangle(rect, Drawing::Color::FromArgb(0x40000000u));
            }
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUICAROUSEL_H
