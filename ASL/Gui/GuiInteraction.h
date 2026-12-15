#pragma once

// ============================================================================
//  ASL/Gui/GuiInteraction.h
//  GUI 交互控件扩充：滚动条、分隔条、浮动提示、环形进度
//
//    * ScrollBar    —— 带箭头的滚动条（拖拽滑块 / 点击轨道翻页）
//    * Splitter     —— 分隔条（拖拽产生像素增量，供上层调整相邻区域）
//    * ToolTip      —— 延迟弹出的浮动提示（悬停计时由调用方每帧驱动）
//    * ProgressRing —— 环形进度（确定态按比例画弧，不确定态画旋转弧段）
//
//  设计说明
//  --------------------------------------------------------------------------
//  1. 本文件的控件都不参与子树布局：它们要么是叶子（ScrollBar / Splitter /
//     ProgressRing），要么是自定位浮层（ToolTip 在 ArrangeOverride 里改写
//     finalRect），因此不需要额外的布局协议。
//  2. 交互状态（拖拽、悬停）全部保存在控件内部，输入入口仍是 UiElement 的
//     OnMousePressed / OnMouseMoved / OnMouseReleased 虚函数；返回值 true
//     表示事件已消费并停止冒泡，与 Gui.h 中的既有控件一致。
//  3. 所有几何换算都基于整数像素的 finalRect，与 GuiPrimitives.h 的软件
//     光栅器配套；除 <cmath> 外不引入其它依赖。
// ============================================================================

// Gui.h 已把公共依赖（Json / Collections / Memory）放在全局作用域展开，
// 这里只需包含它即可。
#ifndef ASL_GUI_BASE_H
    #include "Gui.h"
#endif


#include <cmath>

// 正文守卫：本头可能在 Gui.h 的末尾被包含一次，也可能被用户直接包含
// （此时上面的反向包含会先把 Gui.h 展开）。宏保证正文只展开一次。
#ifndef ASL_GUI_INTERACTION_BODY
#define ASL_GUI_INTERACTION_BODY 1

namespace ASL::Gui
{
    // ========================================================================
    //  ScrollBar —— 滚动条
    // ========================================================================

    /// <summary>
    /// 单轴滚动条：值域为 <c>[Minimum, Maximum]</c> 的滚动偏移，视口长度由
    /// <c>ViewportSize</c> 给出。滑块长度与位置按“内容总长 : 视口长度”的比例
    /// 换算，两端各留出一段箭头区（点击箭头区与点击轨道一样按页翻动）。
    /// </summary>
    class ScrollBar final : public UiElement
    {
    public:
        /// <summary>滚动轴方向：Vertical 为竖向条（上下滚动），Horizontal 为横向条。</summary>
        UiOrientation Orientation = UiOrientation::Vertical;
        /// <summary>值域下界，通常为 0。</summary>
        Int32 Minimum = 0;
        /// <summary>值域上界，代表内容总长度（像素或逻辑单位，与 ViewportSize 同量纲）。</summary>
        Int32 Maximum = 100;
        /// <summary>当前滚动偏移，写入时请走 <c>SetValue</c> 以保持钳制与通知一致。</summary>
        Int32 Value = 0;
        /// <summary>视口长度（与 Maximum 同量纲），决定滑块占比与翻页步长。</summary>
        Int32 ViewportSize = 20;
        /// <summary>条的粗细（竖向条的宽度 / 横向条的高度），也是箭头区的上限。</summary>
        Int32 Thickness = 12;
        /// <summary>滑块的最小长度，内容极长时仍保证滑块可被抓住。</summary>
        Int32 MinimumThumbSize = 8;
        /// <summary>方向键/滚轮步长。</summary>
        Int32 SmallChange = 1;
        /// <summary>值实际发生变化时触发（重复写入同一个值不会触发）。</summary>
        Delegate<void(ScrollBar&)> ValueChanged;

        /// <summary>构造：给出浅灰底色，使滚动条在深色内容上可见。</summary>
        ScrollBar()
        {
            Background = Drawing::Color::FromArgb(0xFFE9E9E9u);
        }

        /// <summary>
        /// 写入滚动偏移。上界按“内容总长减去视口长度”计算，滚动到末尾时
        /// 最后一行（列）仍留在视口内；当 <c>Maximum</c> 不超过
        /// <c>ViewportSize</c> 时没有可滚动余量，直接钳到
        /// <c>[Minimum, Maximum]</c>。仅当结果与当前值不同时才触发
        /// <c>ValueChanged</c>，避免拖拽时对同一像素反复通知。
        /// </summary>
        /// <param name="newValue">期望写入的滚动偏移。</param>
        void SetValue(Int32 newValue)
        {
            const Int32 low = Minimum;
            Int32 high = (Maximum > ViewportSize) ? (Maximum - ViewportSize) : Maximum;
            if (high < low)
            {
                high = low;
            }
            Int32 clamped = newValue;
            if (clamped < low)
            {
                clamped = low;
            }
            if (clamped > high)
            {
                clamped = high;
            }
            if (clamped == Value)
            {
                return;
            }
            Value = clamped;
            if (ValueChanged != nullptr)
            {
                ValueChanged(*this);
            }
        }

        /// <summary>可聚焦：参与 Tab 导航，可用方向键/翻页键滚动。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>键盘滚动：方向键小步、PageUp/PageDown 一页、Home/End 到端点。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Up:
                case UiKey::Left:
                    SetValue(Value - SmallChange);
                    return true;
                case UiKey::Down:
                case UiKey::Right:
                    SetValue(Value + SmallChange);
                    return true;
                case UiKey::PageUp:
                    SetValue(Value - ViewportSize);
                    return true;
                case UiKey::PageDown:
                    SetValue(Value + ViewportSize);
                    return true;
                case UiKey::Home:
                    SetValue(Minimum);
                    return true;
                case UiKey::End:
                    SetValue(Maximum);
                    return true;
                default:
                    return UiElement::OnKeyPressed(args);
            }
        }

        /// <summary>滚轮：每次 3 个步长；没有滚动余量时不消费。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>滚动了滚动条返回 true。</returns>
        bool OnMouseWheel(const MouseWheelEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            const Int32 high = (Maximum > ViewportSize) ? (Maximum - ViewportSize) : Minimum;
            if (high <= Minimum) { return false; }
            SetValue(Value + (args.Delta > 0 ? -3 : 3) * SmallChange);
            return true;
        }

        /// <summary>
        /// 滑块沿轴方向的长度：等于滚动轨道长度乘以“视口 / 内容”的占比，
        /// 再夹到 <c>[MinimumThumbSize, 轨道长度]</c>。最终矩形为空（宽或高
        /// 不大于 0）时返回 0，调用方可据此跳过渲染。
        /// </summary>
        /// <returns>滑块长度像素。</returns>
        [[nodiscard]] Int32 ThumbSize() const noexcept
        {
            if (finalRect.IsEmpty())
            {
                return 0;
            }
            const Int32 span = TrackSpan();
            if (span <= 0)
            {
                return 0;
            }
            const Int32 content = Maximum - Minimum;
            const Int32 viewport = (ViewportSize > 0) ? ViewportSize : 0;
            if (content <= 0)
            {
                // 没有内容跨度：滑块占满整条轨道，视觉上表示“无处可滚”
                return span;
            }
            const Int32 basis = (content > viewport) ? content : viewport;
            Int32 size = span * viewport / basis;
            if (size < MinimumThumbSize)
            {
                size = MinimumThumbSize;
            }
            if (size > span)
            {
                size = span;
            }
            return size;
        }

        /// <summary>
        /// 滑块起点的绝对坐标（竖向取 Y、横向取 X）。按当前
        /// <c>Value</c> 在可移动距离上线性插值，可移动距离为零或值域退化时
        /// 落在轨道起点。最终矩形为空时返回 0。
        /// </summary>
        /// <returns>滑块起点坐标（表面绝对像素）。</returns>
        [[nodiscard]] Int32 ThumbPosition() const noexcept
        {
            if (finalRect.IsEmpty())
            {
                return 0;
            }
            const Int32 span = TrackSpan();
            const Int32 size = ThumbSize();
            const Int32 movable = span - size;
            if (movable <= 0)
            {
                return TrackOrigin();
            }
            const Int32 scrollable = MaxScrollable();
            if (scrollable <= 0)
            {
                return TrackOrigin();
            }
            Int32 offset = Value - Minimum;
            if (offset < 0)
            {
                offset = 0;
            }
            if (offset > scrollable)
            {
                offset = scrollable;
            }
            return TrackOrigin() + movable * offset / scrollable;
        }

        /// <summary>
        /// 测量：沿轴方向取 4 倍粗细作为默认长度（竖向条 12×48），横轴方向
        /// 取 <c>Thickness</c>，让它在 StackPanel 中无需显式尺寸也有合理外观。
        /// </summary>
        /// <param name="available">父级给出的可用空间，本控件不依赖它。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 thickness = (Thickness > 0) ? Thickness : 1;
            return (Orientation == UiOrientation::Vertical)
                       ? UiSize(thickness, thickness * 4)
                       : UiSize(thickness * 4, thickness);
        }

        /// <summary>
        /// 按下：落在滑块上则进入拖拽并记住“抓取点到滑块起点”的偏移，
        /// 落在轨道或箭头区的空白处则按一个视口长度向前 / 向后翻页。
        /// </summary>
        /// <param name="args">按下事件参数（表面坐标）。</param>
        /// <returns>左键按下时恒为 true（消费事件以取得拖拽捕获）。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            const bool vertical = IsVertical();
            const UiRect thumb = ThumbRect();
            const Int32 axis = vertical ? args.Position.Y : args.Position.X;
            if (!thumb.IsEmpty() && thumb.Contains(args.Position))
            {
                isDragging = true;
                grabOffset = axis - (vertical ? thumb.Y : thumb.X);
                isMouseOver = true;
                return true;
            }
            const Int32 thumbStart = vertical ? thumb.Y : thumb.X;
            if (axis < thumbStart)
            {
                SetValue(Value - ViewportSize);
            }
            else
            {
                SetValue(Value + ViewportSize);
            }
            return true;
        }

        /// <summary>
        /// 移动：拖拽期间把指针位置换算回滚动偏移（按轨道可移动距离等比映射
        /// 到可滚动值域），非拖拽时只更新悬停态以便渲染时提亮滑块。
        /// </summary>
        /// <param name="args">移动事件参数（表面坐标）。</param>
        /// <returns>拖拽中返回 true，否则交回基类做回调派发。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            isMouseOver = isDragging || finalRect.Contains(args.Position);
            if (isDragging)
            {
                UpdateValueFromAxis(IsVertical() ? args.Position.Y : args.Position.X);
                return true;
            }
            return UiElement::OnMouseMove(args);
        }

        /// <summary>释放：结束拖拽；未处于拖拽时按基类语义派发回调。</summary>
        /// <param name="args">释放事件参数。</param>
        /// <returns>结束了一次拖拽时返回 true。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            if (isDragging)
            {
                isDragging = false;
                return true;
            }
            return UiElement::OnMouseReleased(args);
        }

        /// <summary>
        /// 渲染：先由基类画背景与边框，再叠轨道、滑块与两端箭头。
        /// 滑块在悬停时提亮一档、拖拽时再提亮一档，作为按下反馈。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (finalRect.IsEmpty())
            {
                return;
            }
            const Int32 span = TrackSpan();
            if (span <= 0)
            {
                return;
            }
            const bool vertical = IsVertical();
            const UiRect track =
                vertical ? UiRect(finalRect.X + 1, TrackOrigin(),
                                  (finalRect.Width > 2) ? finalRect.Width - 2 : 1, span)
                         : UiRect(TrackOrigin(), finalRect.Y + 1, span,
                                  (finalRect.Height > 2) ? finalRect.Height - 2 : 1);
            context.FillRoundedRectangle(track, TrackFill, 2);
            const Drawing::Color thumbFill =
                isDragging ? ThumbDragFill : (isMouseOver ? ThumbHoverFill : ThumbFill);
            context.FillRoundedRectangle(ThumbRect(), thumbFill, 2);
            DrawArrows(context, vertical);
        }

    private:
        /// <summary>是否竖向滚动条。</summary>
        /// <returns>竖向时 true。</returns>
        [[nodiscard]] bool IsVertical() const noexcept
        {
            return Orientation == UiOrientation::Vertical;
        }

        /// <summary>整条控件沿轴方向的长度（含两端箭头区）。</summary>
        /// <returns>像素长度，控件未排列时为 0。</returns>
        [[nodiscard]] Int32 TrackTotal() const noexcept
        {
            const Int32 total = IsVertical() ? finalRect.Height : finalRect.Width;
            return (total > 0) ? total : 0;
        }

        /// <summary>
        /// 单端箭头区长度：取 <c>Thickness</c> 与总长四分之一的较小值，
        /// 保证极短的滚动条上箭头区不至于吃掉整条轨道。
        /// </summary>
        /// <returns>箭头区像素长度。</returns>
        [[nodiscard]] Int32 ArrowZone() const noexcept
        {
            const Int32 total = TrackTotal();
            const Int32 quarter = total / 4;
            const Int32 thickness = (Thickness > 0) ? Thickness : 0;
            return (thickness < quarter) ? thickness : quarter;
        }

        /// <summary>滚动轨道（箭头区之间那一段）的起始绝对坐标。</summary>
        /// <returns>竖向为 Y、横向为 X。</returns>
        [[nodiscard]] Int32 TrackOrigin() const noexcept
        {
            const Int32 origin = IsVertical() ? finalRect.Y : finalRect.X;
            return origin + ArrowZone();
        }

        /// <summary>滚动轨道长度：总长减去两端箭头区，最小为 0。</summary>
        /// <returns>像素长度。</returns>
        [[nodiscard]] Int32 TrackSpan() const noexcept
        {
            const Int32 span = TrackTotal() - 2 * ArrowZone();
            return (span > 0) ? span : 0;
        }

        /// <summary>
        /// 可滚动值域跨度（<c>Maximum - ViewportSize - Minimum</c>，下限 0）。
        /// 用于把滑块像素位置线性映射回 <c>Value</c>。
        /// </summary>
        /// <returns>可滚动跨度。</returns>
        [[nodiscard]] Int32 MaxScrollable() const noexcept
        {
            const Int32 span = Maximum - ViewportSize - Minimum;
            return (span > 0) ? span : 0;
        }

        /// <summary>滑块矩形（沿轴方向由 <c>ThumbPosition</c> 与 <c>ThumbSize</c> 决定）。</summary>
        /// <returns>滑块矩形；尺寸不足时为空矩形。</returns>
        [[nodiscard]] UiRect ThumbRect() const noexcept
        {
            const Int32 size = ThumbSize();
            if (size <= 0)
            {
                return UiRect();
            }
            const Int32 start = ThumbPosition();
            return IsVertical() ? UiRect(finalRect.X, start, finalRect.Width, size)
                                : UiRect(start, finalRect.Y, size, finalRect.Height);
        }

        /// <summary>
        /// 按指针沿轴坐标更新 <c>Value</c>：先减去抓取偏移得到滑块期望起点，
        /// 再把该起点在可移动距离上的位置等比映射到可滚动值域。轨道可移动
        /// 距离为零（滑块占满）时不产生任何修改，同时规避除零。
        /// </summary>
        /// <param name="axis">指针沿轴坐标（竖向 Y、横向 X）。</param>
        void UpdateValueFromAxis(Int32 axis)
        {
            const Int32 movable = TrackSpan() - ThumbSize();
            const Int32 scrollable = MaxScrollable();
            if (movable <= 0 || scrollable <= 0)
            {
                return;
            }
            Int32 offset = (axis - grabOffset) - TrackOrigin();
            if (offset < 0)
            {
                offset = 0;
            }
            if (offset > movable)
            {
                offset = movable;
            }
            SetValue(Minimum + offset * scrollable / movable);
        }

        /// <summary>
        /// 画两端箭头：每端用两条短线段拼成“V”形（竖向条指上下、横向条
        /// 指左右），长度随箭头区收缩，箭头区过小时直接跳过。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="vertical">true 画上下箭头，false 画左右箭头。</param>
        void DrawArrows(RenderContext& context, bool vertical) const
        {
            const Int32 zone = ArrowZone();
            if (zone < 6)
            {
                return;
            }
            if (vertical)
            {
                const Int32 centerX = finalRect.X + finalRect.Width / 2;
                const Int32 nearY = finalRect.Y + zone / 2;
                context.DrawLine(centerX - 3, nearY + 2, centerX, nearY - 1, ArrowColor);
                context.DrawLine(centerX, nearY - 1, centerX + 3, nearY + 2, ArrowColor);
                const Int32 farY = finalRect.Y + finalRect.Height - zone / 2;
                context.DrawLine(centerX - 3, farY - 2, centerX, farY + 1, ArrowColor);
                context.DrawLine(centerX, farY + 1, centerX + 3, farY - 2, ArrowColor);
            }
            else
            {
                const Int32 centerY = finalRect.Y + finalRect.Height / 2;
                const Int32 nearX = finalRect.X + zone / 2;
                context.DrawLine(nearX + 2, centerY - 3, nearX - 1, centerY, ArrowColor);
                context.DrawLine(nearX - 1, centerY, nearX + 2, centerY + 3, ArrowColor);
                const Int32 farX = finalRect.X + finalRect.Width - zone / 2;
                context.DrawLine(farX - 2, centerY - 3, farX + 1, centerY, ArrowColor);
                context.DrawLine(farX + 1, centerY, farX - 2, centerY + 3, ArrowColor);
            }
        }

        /// <summary>轨道底色。</summary>
        static constexpr Drawing::Color TrackFill = Drawing::Color::FromArgb(0xFFDCDCDCu);
        /// <summary>滑块常态色。</summary>
        static constexpr Drawing::Color ThumbFill = Drawing::Color::FromArgb(0xFFB4B4B4u);
        /// <summary>滑块悬停色。</summary>
        static constexpr Drawing::Color ThumbHoverFill = Drawing::Color::FromArgb(0xFF9A9A9Au);
        /// <summary>滑块拖拽色。</summary>
        static constexpr Drawing::Color ThumbDragFill = Drawing::Color::FromArgb(0xFF7A7A7Au);
        /// <summary>箭头颜色。</summary>
        static constexpr Drawing::Color ArrowColor = Drawing::Color::FromArgb(0xFF5A5A5Au);

        /// <summary>是否正在拖拽滑块。</summary>
        bool isDragging = false;
        /// <summary>指针是否落在控件上（拖拽期间恒为 true）。</summary>
        bool isMouseOver = false;
        /// <summary>按下点相对滑块起点的像素偏移，拖拽时保持滑块不“跳动”。</summary>
        Int32 grabOffset = 0;
    };

    // ========================================================================
    //  Splitter —— 分隔条
    // ========================================================================

    /// <summary>
    /// 分隔条：只负责把拖拽换算成像素增量并回调，具体如何调整两侧区域由
    /// 上层订阅 <c>Dragged</c> 决定。累计位移可用 <c>Minimum</c> /
    /// <c>Maximum</c> 限制，超出后不再发出增量（<c>Maximum</c> 为 0 表示不限）。
    /// </summary>
    class Splitter final : public UiElement
    {
    public:
        /// <summary>
        /// 方向：Vertical 表示竖条、拖动改变左右宽度（增量取 X 位移）；
        /// Horizontal 表示横条、拖动改变上下高度（增量取 Y 位移）。
        /// </summary>
        UiOrientation Orientation = UiOrientation::Vertical;
        /// <summary>条的粗细（竖条的宽 / 横条的高）。</summary>
        Int32 Thickness = 6;
        /// <summary>允许的最小累计位移；仅在设置了正的 <c>Maximum</c> 时参与钳制。</summary>
        Int32 Minimum = 0;
        /// <summary>允许的最大累计位移，0 表示不限制。</summary>
        Int32 Maximum = 0;
        /// <summary>方向键步长。</summary>
        Int32 SmallChange = 1;
        /// <summary>PageUp/PageDown 步长。</summary>
        Int32 LargeChange = 10;
        /// <summary>拖拽回调，第二个参数是相对上一次移动事件的像素位移。</summary>
        Delegate<void(Splitter&, Int32)> Dragged;

        /// <summary>可聚焦：参与 Tab 导航，可用方向键/翻页键调整。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>一次拖拽是否仍在进行中。</summary>
        /// <returns>按下后到释放前为 true。</returns>
        [[nodiscard]] bool IsDragging() const noexcept
        {
            return isDragging;
        }

        /// <summary>
        /// 复位交互状态：结束拖拽、清空累计位移与上次指针坐标。上层在重建
        /// 布局或取消拖拽（例如按 Esc）时调用，可避免下一次拖拽沿用旧基线。
        /// </summary>
        void Reset() noexcept
        {
            isDragging = false;
            accumulated = 0;
            lastAxis = 0;
        }

        /// <summary>
        /// 测量：横轴取 8 倍粗细作为默认长度（竖条 6×48），保证放进
        /// StackPanel 时不指定尺寸也有可抓取区域。
        /// </summary>
        /// <param name="available">父级给出的可用空间，本控件不依赖它。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 thickness = (Thickness > 0) ? Thickness : 1;
            return (Orientation == UiOrientation::Vertical)
                       ? UiSize(thickness, thickness * 8)
                       : UiSize(thickness * 8, thickness);
        }

        /// <summary>按下：记录起始轴坐标并进入拖拽（只看左键与自身矩形内）。</summary>
        /// <param name="args">按下事件参数。</param>
        /// <returns>成功进入拖拽时 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (args.Button != UiMouseButton::Left || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            isDragging = true;
            accumulated = 0;
            lastAxis = IsVertical() ? args.Position.X : args.Position.Y;
            return true;
        }

        /// <summary>
        /// 移动：拖拽中计算与上次位置的差值，按 <c>Minimum</c> / <c>Maximum</c>
        /// 截断后触发 <c>Dragged</c>；非拖拽时只更新悬停态。
        /// </summary>
        /// <param name="args">移动事件参数。</param>
        /// <returns>拖拽中返回 true。</returns>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            isMouseOver = isDragging || finalRect.Contains(args.Position);
            if (!isDragging)
            {
                return UiElement::OnMouseMove(args);
            }
            const Int32 axis = IsVertical() ? args.Position.X : args.Position.Y;
            Int32 delta = axis - lastAxis;
            lastAxis = axis;
            Adjust(delta);
            return true;
        }

        /// <summary>释放：结束拖拽；未拖拽时交回基类派发回调。</summary>
        /// <param name="args">释放事件参数。</param>
        /// <returns>结束了一次拖拽时 true。</returns>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            if (isDragging)
            {
                isDragging = false;
                return true;
            }
            return UiElement::OnMouseReleased(args);
        }

        /// <summary>键盘调整：方向键小步、PageUp/PageDown 大步、Home/End 到端点。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            switch (args.Key)
            {
                case UiKey::Left:
                case UiKey::Up:
                    Adjust(-SmallChange);
                    return true;
                case UiKey::Right:
                case UiKey::Down:
                    Adjust(SmallChange);
                    return true;
                case UiKey::PageUp:
                    Adjust(LargeChange);
                    return true;
                case UiKey::PageDown:
                    Adjust(-LargeChange);
                    return true;
                case UiKey::Home:
                    Adjust(Minimum - accumulated);
                    return true;
                case UiKey::End:
                    if (Maximum > 0)
                    {
                        Adjust(Maximum - accumulated);
                        return true;
                    }
                    break;
                default:
                    break;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>
        /// 渲染：竖条用竖向渐变条加两条竖线构成“抓手”，横条用平色条加两条
        /// 横线；悬停或拖拽时抓手改用高亮色，提示可以拖动。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (finalRect.IsEmpty())
            {
                return;
            }
            const bool hot = isDragging || isMouseOver;
            if (Orientation == UiOrientation::Vertical)
            {
                context.FillVerticalGradient(finalRect, hot ? HotTopColor : ColdTopColor,
                                             hot ? HotBottomColor : ColdBottomColor);
                const Int32 centerX = finalRect.X + finalRect.Width / 2;
                const Int32 centerY = finalRect.Y + finalRect.Height / 2;
                const Int32 half = (finalRect.Height / 4 > 4) ? finalRect.Height / 4 : 4;
                context.DrawLine(centerX - 2, centerY - half, centerX - 2, centerY + half,
                                 hot ? HotGripColor : ColdGripColor);
                context.DrawLine(centerX + 1, centerY - half, centerX + 1, centerY + half,
                                 hot ? HotGripColor : ColdGripColor);
            }
            else
            {
                context.FillRectangle(finalRect, hot ? HotTopColor : ColdTopColor);
                const Int32 centerX = finalRect.X + finalRect.Width / 2;
                const Int32 centerY = finalRect.Y + finalRect.Height / 2;
                const Int32 half = (finalRect.Width / 4 > 4) ? finalRect.Width / 4 : 4;
                context.DrawLine(centerX - half, centerY - 2, centerX + half, centerY - 2,
                                 hot ? HotGripColor : ColdGripColor);
                context.DrawLine(centerX - half, centerY + 1, centerX + half, centerY + 1,
                                 hot ? HotGripColor : ColdGripColor);
            }
        }

    private:
        /// <summary>应用一次位移：按剩余范围钳制并触发一次 Dragged。</summary>
        /// <param name="delta">期望位移。</param>
        void Adjust(Int32 delta)
        {
            if (delta == 0) { return; }
            if (Maximum > 0 && Maximum > Minimum)
            {
                const Int32 remainingBack = Minimum - accumulated;
                const Int32 remainingForward = Maximum - accumulated;
                if (delta < remainingBack) { delta = remainingBack; }
                if (delta > remainingForward) { delta = remainingForward; }
            }
            if (delta == 0) { return; }
            accumulated += delta;
            if (Dragged != nullptr)
            {
                Dragged(*this, delta);
            }
        }

        /// <summary>是否竖条（左右分割）。</summary>
        /// <returns>竖向时 true。</returns>
        [[nodiscard]] bool IsVertical() const noexcept
        {
            return Orientation == UiOrientation::Vertical;
        }

        /// <summary>常态渐变顶端色。</summary>
        static constexpr Drawing::Color ColdTopColor = Drawing::Color::FromArgb(0xFF4A4A4Au);
        /// <summary>常态渐变底端色。</summary>
        static constexpr Drawing::Color ColdBottomColor = Drawing::Color::FromArgb(0xFF262626u);
        /// <summary>高亮渐变顶端色。</summary>
        static constexpr Drawing::Color HotTopColor = Drawing::Color::FromArgb(0xFF5C8AC4u);
        /// <summary>高亮渐变底端色。</summary>
        static constexpr Drawing::Color HotBottomColor = Drawing::Color::FromArgb(0xFF2F5C90u);
        /// <summary>常态抓手线色。</summary>
        static constexpr Drawing::Color ColdGripColor = Drawing::Color::FromArgb(0xFF8E8E8Eu);
        /// <summary>高亮抓手线色。</summary>
        static constexpr Drawing::Color HotGripColor = Drawing::Color::FromArgb(0xFFFFFFFFu);

        /// <summary>是否处于拖拽。</summary>
        bool isDragging = false;
        /// <summary>指针是否落在控件上（拖拽期间恒为 true）。</summary>
        bool isMouseOver = false;
        /// <summary>上一次移动事件沿轴方向的坐标。</summary>
        Int32 lastAxis = 0;
        /// <summary>本次拖拽累计位移，用于 <c>Minimum</c> / <c>Maximum</c> 钳制。</summary>
        Int32 accumulated = 0;
    };

    // ========================================================================
    //  ToolTip —— 浮动提示
    // ========================================================================

    /// <summary>
    /// 延迟弹出的浮动提示。悬停计时、显隐时机都由调用方每帧调用
    /// <c>Advance</c> 驱动：连续悬停累计到 <c>ShowDelayMs</c> 后打开，
    /// 指针离开则立刻关闭并把计时归零。
    /// </summary>
    class ToolTip final : public UiElement
    {
    public:
        /// <summary>提示文本（单行；超出 <c>MaxWidth</c> 时截断并补省略号）。</summary>
        String Text;
        /// <summary>悬停多少毫秒后才弹出，0 表示下一帧立即弹出。</summary>
        int ShowDelayMs = 500;
        /// <summary>弹窗最大宽度（含内边距与边框），超出按字符截断。</summary>
        Int32 MaxWidth = 200;
        /// <summary>弹窗底色。</summary>
        Drawing::Color Background = Drawing::Color::FromArgb(0xFF2D2D30u);
        /// <summary>文字颜色。</summary>
        Drawing::Color Foreground = Drawing::Color::White;
        /// <summary>
        /// 指针当前是否停留在被提示元素上。<c>Advance</c> 用它区分“继续计时”
        /// 与“应当关闭”；若上层已有自己的悬停判断，请在每帧驱动前写入。
        /// </summary>
        bool IsHovered = true;

        /// <summary>弹窗相对锚点的方位。</summary>
        enum class PlacementMode : UInt8
        {
            /// <summary>锚点下方居中（放不下时翻到上方）。</summary>
            Bottom,
            /// <summary>锚点上方居中（放不下时翻到下方）。</summary>
            Top,
            /// <summary>锚点右侧垂直居中（越界时翻到左侧）。</summary>
            Right,
            /// <summary>锚点左侧垂直居中（越界时翻到右侧）。</summary>
            Left
        };
        /// <summary>方位。</summary>
        PlacementMode Placement = PlacementMode::Bottom;
        /// <summary>水平偏移（像素）。</summary>
        Int32 OffsetX = 0;
        /// <summary>垂直偏移（像素）。</summary>
        Int32 OffsetY = 0;
        /// <summary>是否跟随鼠标（使用 <see cref="MousePosition"/> 而非锚点矩形）。</summary>
        bool FollowMouse = false;
        /// <summary>最近一次鼠标位置（FollowMouse 模式使用）。</summary>
        UiPoint MousePosition;
        /// <summary>文本缩放倍数（≥1）。</summary>
        Int32 FontScale = 1;

        /// <summary>记录鼠标位置（跟随模式下决定弹窗位置）。</summary>
        /// <param name="position">表面坐标。</param>
        void SetMousePosition(const UiPoint& position) noexcept { MousePosition = position; }

        /// <summary>构造：设默认内边距与边框，使弹窗有 1 像素描边。</summary>
        ToolTip()
        {
            Padding = UiThickness(6, 4, 6, 4);
            BorderThickness = 1;
            BorderBrush = Drawing::Color::FromArgb(0xFF55555Au);
        }

        /// <summary>弹窗是否处于展开状态。</summary>
        /// <returns>已 Show 且未 Hide 时为 true。</returns>
        [[nodiscard]] bool IsOpen() const noexcept
        {
            return isOpen;
        }

        /// <summary>立即打开弹窗并把悬停计时清零，供“已悬停足够久”之后的显式打开使用。</summary>
        void Show() noexcept
        {
            isOpen = true;
            hoverElapsedMs = 0;
        }

        /// <summary>
        /// 立即关闭弹窗并清零悬停计时。清零是必要的：否则指针仍停在目标上时
        /// 下一帧会因累计时间已达标而立刻重新弹出。
        /// </summary>
        void Hide() noexcept
        {
            isOpen = false;
            hoverElapsedMs = 0;
        }

        /// <summary>
        /// 推进悬停计时：未悬停则关闭并归零；已打开则保持；否则累计毫秒数，
        /// 达到 <c>ShowDelayMs</c> 时打开。只维护状态，不产生任何绘制。
        /// </summary>
        /// <param name="elapsedMs">距上一帧的毫秒数（不大于 0 时忽略）。</param>
        void Advance(Int32 elapsedMs)
        {
            if (elapsedMs <= 0)
            {
                return;
            }
            if (!IsHovered)
            {
                Hide();
                return;
            }
            if (isOpen)
            {
                return;
            }
            hoverElapsedMs += elapsedMs;
            if (hoverElapsedMs >= ShowDelayMs)
            {
                Show();
            }
        }

        /// <summary>
        /// 记录被悬停元素的矩形（表面绝对坐标）。弹窗默认贴在锚点下方居中，
        /// 放不下时翻到锚点上方；锚点宽高为 0 时按“无锚点”处理。
        /// </summary>
        /// <param name="rect">锚点矩形。</param>
        void SetAnchor(const UiRect& rect) noexcept
        {
            anchor = rect;
        }

        /// <summary>
        /// 测量：文本宽 + 内边距 + 双侧边框，宽度不超过 <c>MaxWidth</c>；
        /// 高度固定为单行字高加内边距与边框。
        /// </summary>
        /// <param name="available">父级给出的可用空间，本控件不依赖它。</param>
        /// <returns>弹窗期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 scale = FontScale < 1 ? 1 : FontScale;
            const Int32 chrome = Padding.Horizontal() + BorderThickness * 2 + 2;
            Int32 width = GuiFontMetrics::MeasureWidth(Text.View(), scale) + chrome;
            const Int32 limit = (MaxWidth > 0) ? MaxWidth : width;
            if (width > limit)
            {
                width = limit;
            }
            return UiSize(width, GuiFontMetrics::MeasureHeight(scale) + Padding.Vertical() +
                                     BorderThickness * 2);
        }

        /// <summary>
        /// 排列：忽略父级给出的矩形，按锚点重新计算弹窗矩形并写回
        /// <c>finalRect</c>，这样渲染裁剪与命中测试都落在弹窗自身范围内。
        /// </summary>
        /// <param name="finalRect">父级建议的矩形（被本控件覆盖）。</param>
        void ArrangeOverride(const UiRect& finalRect) override
        {
            (void)finalRect;
            const UiSize box = MeasureOverride(UiSize(0, 0));
            const UiRect target = FollowMouse
                                      ? UiRect(MousePosition.X, MousePosition.Y, 0, 0)
                                      : anchor;
            Int32 x = 0;
            Int32 y = 0;
            if (FollowMouse)
            {
                x = target.X + OffsetX;
                y = target.Y + OffsetY;
            }
            else
            {
                switch (Placement)
                {
                    case PlacementMode::Bottom:
                        x = target.X + (target.Width - box.Width) / 2 + OffsetX;
                        y = target.Y + target.Height + OffsetY;
                        break;
                    case PlacementMode::Top:
                        x = target.X + (target.Width - box.Width) / 2 + OffsetX;
                        y = target.Y - box.Height - OffsetY;
                        break;
                    case PlacementMode::Right:
                        x = target.X + target.Width + OffsetX;
                        y = target.Y + (target.Height - box.Height) / 2 + OffsetY;
                        break;
                    case PlacementMode::Left:
                        x = target.X - box.Width - OffsetX;
                        y = target.Y + (target.Height - box.Height) / 2 + OffsetY;
                        break;
                }
            }
            const UiElement* owner = GetParent();
            const UiRect ownerRect = (owner != nullptr) ? owner->GetFinalRect() : UiRect();
            if (!ownerRect.IsEmpty())
            {
                // 越界翻转：优先换到锚点另一侧，再夹回父矩形。
                if (!FollowMouse)
                {
                    const Int32 bottomEdge = ownerRect.Y + ownerRect.Height;
                    const Int32 rightEdge = ownerRect.X + ownerRect.Width;
                    switch (Placement)
                    {
                        case PlacementMode::Bottom:
                            if (y + box.Height > bottomEdge)
                            {
                                y = target.Y - box.Height - OffsetY;
                            }
                            break;
                        case PlacementMode::Top:
                            if (y < ownerRect.Y)
                            {
                                y = target.Y + target.Height + OffsetY;
                            }
                            break;
                        case PlacementMode::Right:
                            if (x + box.Width > rightEdge)
                            {
                                x = target.X - box.Width - OffsetX;
                            }
                            break;
                        case PlacementMode::Left:
                            if (x < ownerRect.X)
                            {
                                x = target.X + target.Width + OffsetX;
                            }
                            break;
                    }
                }
                if (y + box.Height > ownerRect.Y + ownerRect.Height)
                {
                    y = ownerRect.Y + ownerRect.Height - box.Height;
                }
                if (y < ownerRect.Y) { y = ownerRect.Y; }
                if (x + box.Width > ownerRect.X + ownerRect.Width)
                {
                    x = ownerRect.X + ownerRect.Width - box.Width;
                }
                if (x < ownerRect.X) { x = ownerRect.X; }
            }
            this->finalRect = UiRect(x, y, box.Width, box.Height);
        }

        /// <summary>
        /// 渲染：未打开时直接返回；打开时画圆角底色、1 像素描边与单行文本。
        /// 圆角与描边由本类整体绘制而不调用基类实现——基类是方形填充，
        /// 会把圆角之外的角像素一起涂满，破坏浮层的圆角外观。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            if (!isOpen || finalRect.IsEmpty())
            {
                return;
            }
            const Int32 radius = 4;
            context.FillRoundedRectangle(finalRect, Background, radius);
            if (BorderThickness > 0 && !BorderBrush.IsTransparent())
            {
                context.DrawRectangleOutline(finalRect, BorderBrush);
            }
            const Int32 textX = finalRect.X + BorderThickness + Padding.Left;
            const Int32 textY = finalRect.Y + BorderThickness + Padding.Top;
            const Int32 maxTextWidth =
                finalRect.Width - Padding.Horizontal() - BorderThickness * 2;
            context.DrawText(ElidedText(maxTextWidth).View(), textX, textY, Foreground,
                             FontScale < 1 ? 1 : FontScale);
        }

    private:
        /// <summary>
        /// 按最大宽度截断文本：宽度超出时逐字符回退，直到剩余前缀加
        /// “...” 能放进给定宽度；宽度足够时原样返回。
        /// </summary>
        /// <param name="maxTextWidth">文本可用宽度像素。</param>
        /// <returns>可直接绘制的文本（可能以省略号结尾）。</returns>
        [[nodiscard]] String ElidedText(Int32 maxTextWidth) const
        {
            if (maxTextWidth <= 0)
            {
                return String();
            }
            const Int32 scale = FontScale < 1 ? 1 : FontScale;
            if (GuiFontMetrics::MeasureWidth(Text.View(), scale) <= maxTextWidth)
            {
                return Text;
            }
            const Int32 ellipsisWidth =
                GuiFontMetrics::MeasureWidth(StringView("..."), scale);
            SizeType keep = Text.Length();
            while (keep > 0 &&
                   GuiFontMetrics::MeasureWidth(Text.View().SubView(0, keep), scale) +
                           ellipsisWidth >
                       maxTextWidth)
            {
                --keep;
            }
            String result;
            result.Append(Text.View().SubView(0, keep));
            result.Append(StringView("..."));
            return result;
        }

        /// <summary>弹窗是否展开。</summary>
        bool isOpen = false;
        /// <summary>本次悬停已累计的毫秒数。</summary>
        Int32 hoverElapsedMs = 0;
        /// <summary>被悬停元素的矩形，决定弹窗位置。</summary>
        UiRect anchor;
    };

    // ========================================================================
    //  ProgressRing —— 环形进度
    // ========================================================================

    /// <summary>
    /// 环形进度指示器。确定态按 <c>Value</c> 比例画指示弧（从 12 点方向
    /// 顺时针）；不确定态（<c>Value</c> 为负）画一段 90 度的弧，由
    /// <c>Advance</c> 推进旋转角度。
    /// </summary>
    class ProgressRing final : public UiElement
    {
    public:
        /// <summary>
        /// 进度比例（0 到 1）。负值表示“不确定”，此时改为绘制一段随
        /// <c>Advance</c> 旋转的弧。
        /// </summary>
        Float32 Value = 0.0f;
        /// <summary>环的线宽（由外向内叠画的同心线段数量）。</summary>
        Int32 Thickness = 3;
        /// <summary>整圈轨道色；设为透明则不画轨道，只画指示弧。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF3A3A3Au);
        /// <summary>指示弧颜色。</summary>
        Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF3FA9F5u);
        /// <summary>环半径；0 表示按控件短边一半减去线宽自动推算。</summary>
        Int32 Radius = 0;

        /// <summary>不确定态弧段的当前旋转角度（度，0 到 360）。</summary>
        /// <returns>旋转角度。</returns>
        [[nodiscard]] Float32 RotationDegrees() const noexcept
        {
            return rotationDegrees;
        }

        /// <summary>
        /// 推进不确定态的旋转角度（每毫秒 0.36 度，约 1 秒一圈），并对 360
        /// 度取模。确定态下调用不会影响画面，但保留角度可避免状态切换时跳变。
        /// </summary>
        /// <param name="elapsedMs">距上一帧的毫秒数（不大于 0 时忽略）。</param>
        void Advance(Int32 elapsedMs)
        {
            if (elapsedMs <= 0)
            {
                return;
            }
            rotationDegrees += static_cast<Float32>(elapsedMs) * 0.36f;
            if (rotationDegrees >= 360.0f || rotationDegrees < 0.0f)
            {
                rotationDegrees = std::fmod(rotationDegrees, 360.0f);
                if (rotationDegrees < 0.0f)
                {
                    rotationDegrees += 360.0f;
                }
            }
        }

        /// <summary>测量：默认 32×32，足以容纳常见图标尺寸的环。</summary>
        /// <param name="available">父级给出的可用空间，本控件不依赖它。</param>
        /// <returns>内容期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(32, 32);
        }

        /// <summary>
        /// 渲染：先由基类画背景，再叠整圈轨道（若轨道色不透明）与指示弧。
        /// 弧按 6 度一段用线段连接，线宽通过叠画同心半径实现。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (finalRect.IsEmpty())
            {
                return;
            }
            const Int32 centerX = finalRect.X + finalRect.Width / 2;
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            Int32 radius = Radius;
            if (radius <= 0)
            {
                const Int32 shorter = (finalRect.Width < finalRect.Height) ? finalRect.Width
                                                                          : finalRect.Height;
                radius = shorter / 2 - Thickness;
            }
            if (radius <= 0)
            {
                return;
            }
            const Int32 lineWidth = (Thickness > 0) ? Thickness : 1;
            if (!TrackColor.IsTransparent())
            {
                DrawArc(context, centerX, centerY, radius, lineWidth, 0.0, 360.0, TrackColor);
            }
            if (Value < 0.0f)
            {
                DrawArc(context, centerX, centerY, radius, lineWidth,
                        static_cast<double>(rotationDegrees), 90.0, IndicatorColor);
                return;
            }
            Float32 ratio = Value;
            if (ratio > 1.0f)
            {
                ratio = 1.0f;
            }
            const double sweep = static_cast<double>(ratio) * 360.0;
            if (sweep <= 0.0)
            {
                return;
            }
            // 从 12 点方向（-90 度）开始顺时针扫过，符合进度环的阅读习惯
            DrawArc(context, centerX, centerY, radius, lineWidth, -90.0, sweep, IndicatorColor);
        }

    private:
        /// <summary>
        /// 画一段圆弧：把扫过角度切成不超过 6 度的折线段，逐段用
        /// <c>DrawLine</c> 连接；线宽用由外向内逐像素缩小半径的方式叠画，
        /// 与软件的整像素风格保持一致（不做抗锯齿）。
        /// </summary>
        /// <param name="context">渲染上下文。</param>
        /// <param name="centerX">圆心 X。</param>
        /// <param name="centerY">圆心 Y。</param>
        /// <param name="radius">外圈半径。</param>
        /// <param name="lineWidth">线宽像素（不小于 1）。</param>
        /// <param name="startDegrees">起始角度（0 = 3 点方向，顺时针为正）。</param>
        /// <param name="sweepDegrees">扫过角度。</param>
        /// <param name="color">线条颜色。</param>
        void DrawArc(RenderContext& context, Int32 centerX, Int32 centerY, Int32 radius,
                     Int32 lineWidth, double startDegrees, double sweepDegrees,
                     const Drawing::Color& color) const
        {
            if (sweepDegrees <= 0.0 || radius <= 0)
            {
                return;
            }
            Int32 steps = static_cast<Int32>(sweepDegrees / 6.0);
            if (steps < 1)
            {
                steps = 1;
            }
            for (Int32 ring = 0; ring < lineWidth; ++ring)
            {
                const Int32 ringRadius = radius - ring;
                if (ringRadius <= 0)
                {
                    break;
                }
                for (Int32 step = 0; step < steps; ++step)
                {
                    const double angleA =
                        (startDegrees + sweepDegrees * step / steps) * DegreesToRadians;
                    const double angleB =
                        (startDegrees + sweepDegrees * (step + 1) / steps) * DegreesToRadians;
                    const Int32 x0 = centerX + static_cast<Int32>(
                                                   std::lround(std::cos(angleA) * ringRadius));
                    const Int32 y0 = centerY + static_cast<Int32>(
                                                   std::lround(std::sin(angleA) * ringRadius));
                    const Int32 x1 = centerX + static_cast<Int32>(
                                                   std::lround(std::cos(angleB) * ringRadius));
                    const Int32 y1 = centerY + static_cast<Int32>(
                                                   std::lround(std::sin(angleB) * ringRadius));
                    context.DrawLine(x0, y0, x1, y1, color);
                }
            }
        }

        /// <summary>角度转弧度的换算常数。</summary>
        static constexpr double DegreesToRadians = 3.14159265358979323846 / 180.0;

        /// <summary>不确定态弧段的旋转角度（度）。</summary>
        Float32 rotationDegrees = 0.0f;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_INTERACTION_BODY
