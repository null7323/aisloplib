// ============================================================================
//  ASL/Gui/GuiWinUIParallax.h
//  ParallaxView —— 按滚动偏移以固定比例平移内容的分层视差容器。
//
//  与 WinUI 的 ParallaxView 对应：内容相对视口以 ParallaxFactor 的比例
//  反向平移，产生"背景移动慢、前景移动快"的纵深感。差异：本实现不绑定
//  外部 ScrollViewer，而是由调用方（或 XAML 的 ScrollOffset 属性）直接
//  写入滚动偏移。
// ============================================================================
#ifndef ASL_GUI_WINUIPARALLAX_H
#define ASL_GUI_WINUIPARALLAX_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>视差容器：按滚动偏移比例平移内容，形成分层滚动效果。</summary>
    /// <remarks>继承 Panel 以便直接承载内容子元素，并支持 XAML 子元素语法。</remarks>
    class ParallaxView final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ParallaxView"; }

        /// <summary>当前滚动偏移（像素，>= 0）。</summary>
        Int32 ScrollOffset = 0;
        /// <summary>视差比例（0 = 不动，1 = 与滚动同步；构造钳制到 0..1）。</summary>
        Float32 ParallaxFactor = 0.35f;
        /// <summary>最大视差位移（像素，限制内容被平移的距离）。</summary>
        Int32 MaxOffset = 160;
        /// <summary>滚轮每格调整的滚动偏移。</summary>
        Int32 WheelStep = 40;
        /// <summary>true = 水平视差（内容左右平移），false = 垂直视差。</summary>
        bool IsHorizontal = false;
        /// <summary>滚动偏移变化通知（参数为新的偏移）。</summary>
        DelegateList<void(ParallaxView&, Int32)> OffsetChanged;

        /// <summary>设置内容（替换已有子元素，所有权转移）。</summary>
        /// <param name="content">内容元素；nullptr 表示清空。</param>
        void SetContent(UiElement* content)
        {
            while (ChildCount() > 0)
            {
                UiElement* removed = RemoveChildAt(ChildCount() - 1);
                delete removed;
            }
            AddChild(content);
        }

        /// <summary>取内容元素。</summary>
        /// <returns>内容指针；无内容返回 nullptr。</returns>
        [[nodiscard]] UiElement* Content() noexcept
        {
            return ChildCount() > 0 ? GetChildAt(0) : nullptr;
        }

        /// <summary>当前视差位移（负值 = 内容向滚动反方向平移，已按 MaxOffset 钳制）。</summary>
        /// <returns>位移像素。</returns>
        [[nodiscard]] Int32 ParallaxOffset() const noexcept
        {
            Float32 raw = static_cast<Float32>(ScrollOffset) * ParallaxFactor;
            Int32 value = static_cast<Int32>(raw + 0.5f);
            if (value > MaxOffset) { value = MaxOffset; }
            if (value < 0) { value = 0; }
            return -value;
        }

        /// <summary>设置滚动偏移（负值按 0 处理），并触发重排与通知。</summary>
        /// <param name="value">新的偏移。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetScrollOffset(Int32 value)
        {
            if (value < 0) { value = 0; }
            if (ScrollOffset == value) { return false; }
            ScrollOffset = value;
            InvalidateMeasure();
            (void)OffsetChanged.Invoke(*this, value);
            return true;
        }

        /// <summary>设置视差比例（钳制到 0..1）。</summary>
        /// <param name="value">比例。</param>
        /// <returns>发生变化返回 true。</returns>
        bool SetParallaxFactor(Float32 value)
        {
            if (value < 0.0f) { value = 0.0f; }
            if (value > 1.0f) { value = 1.0f; }
            if (ParallaxFactor == value) { return false; }
            ParallaxFactor = value;
            InvalidateMeasure();
            return true;
        }

        /// <summary>测量：内容按可用空间测量，容器取其期望尺寸。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            if (ChildCount() == 0) { return UiSize(0, 0); }
            UiElement* child = GetChildAt(0);
            child->Measure(available);
            return child->GetDesiredSize();
        }

        /// <summary>排列：内容在视口矩形基础上按视差位移平移。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            if (ChildCount() == 0) { return; }
            UiElement* child = GetChildAt(0);
            const UiSize& desired = child->GetDesiredSize();
            Int32 width = rect.Width > 0 ? rect.Width : desired.Width;
            Int32 height = rect.Height > 0 ? rect.Height : desired.Height;
            if (desired.Width > width) { width = desired.Width; }
            if (desired.Height > height) { height = desired.Height; }
            Int32 dx = 0;
            Int32 dy = 0;
            const Int32 shift = ParallaxOffset();
            if (IsHorizontal)
            {
                // 只有内容宽于视口时才平移，否则会露出空白
                if (width > rect.Width) { dx = shift; }
            }
            else if (height > rect.Height)
            {
                dy = shift;
            }
            child->Arrange(UiRect(rect.X + dx, rect.Y + dy, width, height));
        }

        /// <summary>渲染：基类绘制背景/边框，子元素由基类递归绘制。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
        }

        /// <summary>命中测试：把坐标反平移后交给内容。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>命中的元素。</returns>
        [[nodiscard]] UiElement* HitTest(const UiPoint& point) override
        {
            if (!finalRect.Contains(point) || ChildCount() == 0) { return nullptr; }
            Int32 dx = 0;
            Int32 dy = 0;
            const Int32 shift = ParallaxOffset();
            if (IsHorizontal) { dx = shift; }
            else { dy = shift; }
            return GetChildAt(0)->HitTest(UiPoint(point.X - dx, point.Y - dy));
        }

        /// <summary>滚轮：向上滚动内容（偏移减小）。</summary>
        /// <param name="args">滚轮参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled || args.Delta == 0) { return false; }
            const Int32 step = args.Delta > 0 ? -WheelStep : WheelStep;
            (void)SetScrollOffset(ScrollOffset + step);
            // 到边界也返回 true：滚轮已被本控件消费，不再冒泡给外层滚动容器
            return true;
        }

        /// <summary>键盘：方向键/Page/Home/End 调整滚动偏移。</summary>
        /// <param name="args">键盘参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Up: return SetScrollOffset(ScrollOffset - WheelStep);
                case UiKey::Down: return SetScrollOffset(ScrollOffset + WheelStep);
                case UiKey::PageUp: return SetScrollOffset(ScrollOffset - WheelStep * 4);
                case UiKey::PageDown: return SetScrollOffset(ScrollOffset + WheelStep * 4);
                case UiKey::Home: return SetScrollOffset(0);
                case UiKey::End: return SetScrollOffset(MaxOffset);
                default: return UiElement::OnKeyPressed(args);
            }
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUIPARALLAX_H
