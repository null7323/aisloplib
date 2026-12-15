// ============================================================================
//  ASL/Gui/GuiWinUIRefresh.h
//  RefreshContainer —— 下拉刷新容器（WinUI RefreshContainer 的软件渲染对应物）。
//
//    * 内容顶部向下拖动超过 PullThreshold 后松开即进入刷新状态；
//    * 刷新中内容整体下移让出指示条，调用 EndRefresh 收起；
//    * 指示条绘制进度（拖动比例）与「下拉刷新 / 刷新中」提示文本；
//    * 键盘 Ctrl+R 也可发起刷新；滚轮不参与。
// ============================================================================
#ifndef ASL_GUI_WINUIREFRESH_H
#define ASL_GUI_WINUIREFRESH_H

#include "Gui.h"

namespace ASL::Gui
{
    /// <summary>下拉刷新容器。</summary>
    class RefreshContainer final : public Panel
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "RefreshContainer"; }

        /// <summary>触发刷新所需的下拉距离（像素）。</summary>
        Int32 PullThreshold = 64;
        /// <summary>刷新中指示条高度（像素）。</summary>
        Int32 IndicatorHeight = 40;
        /// <summary>拖动阶段的最大下拉距离（像素）。</summary>
        Int32 MaxPullDistance = 120;
        /// <summary>当前下拉距离（像素，0 表示未下拉）。</summary>
        Int32 PullDistance = 0;
        /// <summary>是否正在刷新。</summary>
        bool IsRefreshing = false;
        /// <summary>指示条底色。</summary>
        Drawing::Color IndicatorBackground = Drawing::Color::FromArgb(0xFFF3F3F3u);
        /// <summary>指示条文字颜色。</summary>
        Drawing::Color IndicatorForeground = Drawing::Color::FromArgb(0xFF404040u);
        /// <summary>进度条颜色。</summary>
        Drawing::Color ProgressColor = Drawing::Color::FromArgb(0xFF0067C0u);
        /// <summary>用户请求刷新（进入刷新状态后触发）。</summary>
        DelegateList<void(RefreshContainer&)> RefreshRequested;
        /// <summary>刷新状态变化（参数为新状态）。</summary>
        DelegateList<void(RefreshContainer&, bool)> RefreshingChanged;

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

        /// <summary>进入刷新状态；已在刷新中返回 false。</summary>
        /// <returns>状态发生变化返回 true。</returns>
        bool BeginRefresh()
        {
            if (IsRefreshing) { return false; }
            IsRefreshing = true;
            PullDistance = 0;
            InvalidateMeasure();
            (void)RefreshingChanged.Invoke(*this, true);
            (void)RefreshRequested.Invoke(*this);
            return true;
        }

        /// <summary>结束刷新状态；未在刷新返回 false。</summary>
        /// <returns>状态发生变化返回 true。</returns>
        bool EndRefresh()
        {
            if (!IsRefreshing) { return false; }
            IsRefreshing = false;
            PullDistance = 0;
            InvalidateMeasure();
            (void)RefreshingChanged.Invoke(*this, false);
            return true;
        }

        /// <summary>当前内容相对视口的下移量。</summary>
        /// <returns>下移像素。</returns>
        [[nodiscard]] Int32 ContentShift() const noexcept
        {
            if (IsRefreshing) { return IndicatorHeight; }
            if (PullDistance < 0) { return 0; }
            return PullDistance > MaxPullDistance ? MaxPullDistance : PullDistance;
        }

        /// <summary>内容矩形（已按刷新状态下移）。</summary>
        /// <returns>内容矩形。</returns>
        [[nodiscard]] UiRect ContentRect() const noexcept
        {
            const Int32 shift = ContentShift();
            return UiRect(finalRect.X, finalRect.Y + shift, finalRect.Width,
                          finalRect.Height - shift);
        }

        /// <summary>指示条矩形（无下移时为空矩形）。</summary>
        /// <returns>指示条矩形。</returns>
        [[nodiscard]] UiRect IndicatorRect() const noexcept
        {
            const Int32 shift = ContentShift();
            if (shift <= 0) { return UiRect(); }
            return UiRect(finalRect.X, finalRect.Y, finalRect.Width, shift);
        }

        /// <summary>拖动进度（0..1；刷新中为 1）。</summary>
        /// <returns>进度比例。</returns>
        [[nodiscard]] Float32 PullProgress() const noexcept
        {
            if (IsRefreshing) { return 1.0f; }
            if (PullThreshold <= 0) { return 1.0f; }
            Float32 progress = static_cast<Float32>(ContentShift()) /
                               static_cast<Float32>(PullThreshold);
            if (progress < 0.0f) { progress = 0.0f; }
            if (progress > 1.0f) { progress = 1.0f; }
            return progress;
        }

        /// <summary>测量：内容按可用空间测量。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            if (ChildCount() == 0) { return UiSize(0, 0); }
            UiElement* child = GetChildAt(0);
            child->Measure(available);
            return child->GetDesiredSize();
        }

        /// <summary>排列：内容按当前下移量放置。</summary>
        /// <param name="rect">最终矩形。</param>
        void ArrangeOverride(const UiRect& rect) override
        {
            if (ChildCount() == 0) { return; }
            const UiRect content = ContentRect();
            const UiSize& desired = GetChildAt(0)->GetDesiredSize();
            const Int32 width = desired.Width > content.Width ? desired.Width : content.Width;
            const Int32 height = desired.Height > content.Height ? desired.Height
                                                                 : content.Height;
            GetChildAt(0)->Arrange(UiRect(content.X, content.Y, width, height));
            (void)rect;
        }

        /// <summary>渲染：基类背景 + 指示条与进度。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect indicator = IndicatorRect();
            if (indicator.Width <= 0 || indicator.Height <= 0) { return; }
            context.FillRectangle(indicator, IndicatorBackground);
            const Int32 padding = 12;
            const Int32 trackWidth = indicator.Width - padding * 2;
            if (trackWidth > 0)
            {
                const Int32 trackY = indicator.Y + indicator.Height - 8;
                const Int32 trackHeight = 3;
                context.FillRectangle(UiRect(indicator.X + padding, trackY, trackWidth,
                                             trackHeight),
                                      Drawing::Color::FromArgb(0xFFD0D0D0u));
                Int32 filled = static_cast<Int32>(
                    static_cast<Float32>(trackWidth) * PullProgress() + 0.5f);
                if (filled > trackWidth) { filled = trackWidth; }
                if (filled > 0)
                {
                    context.FillRectangle(UiRect(indicator.X + padding, trackY, filled,
                                                 trackHeight),
                                          ProgressColor);
                }
            }
            const char* label = IsRefreshing ? "刷新中..." : "下拉刷新";
            const Int32 labelHeight = GuiFontMetrics::MeasureHeight(1);
            context.DrawText(label, indicator.X + padding,
                             indicator.Y + (indicator.Height - labelHeight) / 2 - 2,
                             IndicatorForeground, 1);
        }

        /// <summary>鼠标按下：记录起点，不阻止内容点击。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>始终交给基类决定。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            pressY = args.Position.Y;
            dragging = false;
            return UiElement::OnMousePressed(args);
        }

        /// <summary>鼠标移动：下拉超过 8 像素后进入拖动。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>拖动中返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            if (IsRefreshing || !IsEnabled) { return false; }
            const Int32 delta = args.Position.Y - pressY;
            if (!dragging && delta > 8) { dragging = true; }
            if (!dragging) { return false; }
            Int32 distance = delta > 0 ? delta : 0;
            if (distance > MaxPullDistance) { distance = MaxPullDistance; }
            if (distance == PullDistance) { return true; }
            PullDistance = distance;
            InvalidateMeasure();
            return true;
        }

        /// <summary>鼠标释放：超过阈值进入刷新，否则回弹。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>处理了拖动返回 true。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            (void)args;
            if (!dragging) { return false; }
            dragging = false;
            if (!IsRefreshing && PullDistance >= PullThreshold) { (void)BeginRefresh(); }
            else if (!IsRefreshing && PullDistance != 0)
            {
                PullDistance = 0;
                InvalidateMeasure();
            }
            return true;
        }

        /// <summary>键盘：Ctrl+R 发起刷新。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const bool control = HasModifier(args.Modifiers, GuiModifierKeys::Control);
            if (control && (args.Character == 'r' || args.Character == 'R'))
            {
                return BeginRefresh();
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>主题前景色。</summary>
        /// <param name="color">文字颜色。</param>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            IndicatorForeground = color;
        }

        /// <summary>主题表面色。</summary>
        /// <param name="surface">表面颜色。</param>
        /// <param name="border">边框颜色（用作进度底色）。</param>
        /// <param name="hover">强调色（用作进度色）。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            IndicatorBackground = surface;
            (void)border;
            ProgressColor = hover;
        }

    private:
        /// <summary>按下时的 Y 坐标。</summary>
        Int32 pressY = 0;
        /// <summary>是否已进入拖动。</summary>
        bool dragging = false;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_WINUIREFRESH_H
