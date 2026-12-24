#pragma once
#ifndef ASL_GUI_INTERACTIVE_MORE_H
#define ASL_GUI_INTERACTIVE_MORE_H

// ============================================================================
//  ASL/Gui/GuiInteractiveMore.h
//  交互部件：分段选择、开关、评分与调色板取色
//
//  背景
//  --------------------------------------------------------------------------
//  在按钮/复选框/滑杆之外补齐三种常用交互控件：
//    * SegmentedControl —— 等宽分段选择器，悬停与选中高亮，点击切换并
//                          通过 DelegateList 通知；
//    * Switch           —— 开关，点击切换 IsOn，旋钮位置用进度动画过渡，
//                          调用方按固定 dt 推进；
//    * RatingControl    —— 星级评分，点击第 N 颗星设为 N，再次点击当前值
//                          可清零；悬停时预览目标星级。
//  三者都直接处理鼠标输入，不依赖子控件树。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 分段选择器等分自身宽度，空分段列表不响应输入；
//  * 开关的进度动画不超过 0..1，时长为 0 时立即到位；
//  * 评分值钳制到 0..Max，Max 为 0 时只绘制不响应；
//  * 禁用状态不处理鼠标输入，与按钮保持一致。
// ============================================================================

#include "Gui.h"

#include <cmath>
#include <vector>

namespace ASL::Gui
{
    /// <summary>分段选择器。</summary>
    class SegmentedControl final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "SegmentedControl"; }

        /// <summary>分段文本。</summary>
        std::vector<String> Segments;
        /// <summary>当前选中下标（空列表时为 -1）。</summary>
        Int32 SelectedIndex = 0;
        /// <summary>常态背景。</summary>
        Drawing::Color BackgroundColor = Drawing::Color::FromArgb(0xFF2D2D30u);
        /// <summary>选中背景。</summary>
        Drawing::Color SelectedBackground = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>悬停背景。</summary>
        Drawing::Color HoverBackground = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>前景色。</summary>
        Drawing::Color Foreground = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>选中文字色。</summary>
        Drawing::Color SelectedForeground = Drawing::Color::White;
        /// <summary>边框色。</summary>
        Drawing::Color BorderColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>圆角。</summary>
        Int32 CornerRadius = 8;
        /// <summary>字体缩放。</summary>
        Int32 FontScale = 1;

        /// <summary>别名 <c>SelectionToken</c>：等价于声明中的目标类型。</summary>
        using SelectionToken = DelegateList<void(SegmentedControl&, Int32)>::Token;

        /// <summary>订阅选中变化。</summary>
        /// <param name="handler">回调（控件引用 + 新下标）。</param>
        /// <returns>移除令牌。</returns>
        SelectionToken AddSelectionHandler(
            const Delegate<void(SegmentedControl&, Int32)>& handler)
        {
            return selectionHandlers.Add(handler);
        }

        /// <summary>取消选中变化订阅。</summary>
        /// <param name="token">AddSelectionHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveSelectionHandler(SelectionToken token)
        {
            return selectionHandlers.Remove(token);
        }

        /// <summary>设置选中下标并通知（越界自动钳制）。</summary>
        /// <param name="index">下标。</param>
        void SetSelected(Int32 index)
        {
            if (Segments.empty())
            {
                SelectedIndex = -1;
                return;
            }
            Int32 clamped = index;
            if (clamped < 0) { clamped = 0; }
            if (clamped >= static_cast<Int32>(Segments.size()))
            {
                clamped = static_cast<Int32>(Segments.size()) - 1;
            }
            if (clamped == SelectedIndex)
            {
                return;
            }
            SelectedIndex = clamped;
            (void)selectionHandlers.Invoke(*this, SelectedIndex);
        }

        /// <summary>可聚焦：参与 Tab 导航，可用左右键切换分段。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>键盘：左右/上下移动分段，Home/End 到首尾。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || Segments.empty()) { return UiElement::OnKeyPressed(args); }
            if (args.Key == UiKey::Left || args.Key == UiKey::Up)
            {
                SetSelected(SelectedIndex - 1);
                return true;
            }
            if (args.Key == UiKey::Right || args.Key == UiKey::Down)
            {
                SetSelected(SelectedIndex + 1);
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                SetSelected(0);
                return true;
            }
            if (args.Key == UiKey::End)
            {
                SetSelected(static_cast<Int32>(Segments.size()) - 1);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>主题强调色（选中背景）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            SelectedBackground = color;
        }

        /// <summary>主题前景色（未选中文字）。</summary>
        void ApplyThemeForeground(const Drawing::Color& color) override
        {
            Foreground = color;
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

        /// <summary>测量：按最长分段文本与分段数估算。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (Segments.empty())
            {
                return UiSize(0, 0);
            }
            Int32 widest = 0;
            for (const String& segment : Segments)
            {
                const Int32 width =
                    GuiFontMetrics::MeasureWidth(segment.View(), FontScale);
                if (width > widest) { widest = width; }
            }
            return UiSize(widest * static_cast<Int32>(Segments.size())
                              + 10 * static_cast<Int32>(Segments.size()) + 4,
                          GuiFontMetrics::MeasureHeight(FontScale) + 10);
        }

        /// <summary>渲染背景、分段与选中/悬停高亮。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Segments.empty() || finalRect.Width <= 0 ||
                finalRect.Height <= 0)
            {
                return;
            }
            context.FillRoundedRectangle(finalRect, BackgroundColor,
                                         CornerRadius);
            if (!BorderColor.IsTransparent())
            {
                context.DrawRoundedRectangleOutline(finalRect, BorderColor,
                                                    CornerRadius, 1);
            }
            const Int32 count = static_cast<Int32>(Segments.size());
            const Int32 segmentWidth = finalRect.Width / count;
            if (segmentWidth <= 0)
            {
                return;
            }
            for (Int32 index = 0; index < count; ++index)
            {
                const UiRect cell(finalRect.X + index * segmentWidth,
                                  finalRect.Y, segmentWidth,
                                  finalRect.Height);
                Drawing::Color color = Foreground;
                if (index == SelectedIndex)
                {
                    const UiRect inner(cell.X + 2, cell.Y + 2,
                                       cell.Width - 4, cell.Height - 4);
                    context.FillRoundedRectangle(
                        inner, SelectedBackground,
                        CornerRadius > 2 ? CornerRadius - 2 : 0);
                    color = SelectedForeground;
                }
                else if (index == hoverIndex)
                {
                    const UiRect inner(cell.X + 2, cell.Y + 2,
                                       cell.Width - 4, cell.Height - 4);
                    context.FillRoundedRectangle(
                        inner, HoverBackground,
                        CornerRadius > 2 ? CornerRadius - 2 : 0);
                }
                const String& text = Segments[static_cast<SizeType>(index)];
                const Int32 textWidth =
                    GuiFontMetrics::MeasureWidth(text.View(), FontScale);
                const Int32 textHeight =
                    GuiFontMetrics::MeasureHeight(FontScale);
                context.DrawText(text.View(),
                                 cell.X + (cell.Width - textWidth) / 2,
                                 cell.Y + (cell.Height - textHeight) / 2,
                                 color, FontScale);
            }
        }

        /// <summary>移动：更新悬停分段。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            hoverIndex = IndexAt(args.Position);
            const bool handled = hoverIndex >= 0;
            return UiElement::OnMouseMove(args) || handled;
        }

        /// <summary>按下：记录待选分段。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            pressedIndex = IndexAt(args.Position);
            if (pressedIndex >= 0)
            {
                UiElement::OnMousePressed(args);
                return true;
            }
            return false;
        }

        /// <summary>释放：在同一分段内完成选择。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const Int32 pending = pressedIndex;
            pressedIndex = -1;
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                pending < 0)
            {
                return UiElement::OnMouseReleased(args);
            }
            const Int32 released = IndexAt(args.Position);
            if (released == pending)
            {
                SetSelected(pending);
                UiElement::OnMouseReleased(args);
                return true;
            }
            return false;
        }

    private:
        /// <summary>悬停分段下标。</summary>
        Int32 hoverIndex = -1;
        /// <summary>按下分段下标。</summary>
        Int32 pressedIndex = -1;
        /// <summary>选中变化回调。</summary>
        DelegateList<void(SegmentedControl&, Int32)> selectionHandlers;

        /// <summary>把坐标换算成分段下标。</summary>
        [[nodiscard]] Int32 IndexAt(const UiPoint& point) const
        {
            if (Segments.empty() || !finalRect.Contains(point))
            {
                return -1;
            }
            const Int32 count = static_cast<Int32>(Segments.size());
            const Int32 segmentWidth = finalRect.Width / count;
            if (segmentWidth <= 0)
            {
                return -1;
            }
            const Int32 index = (point.X - finalRect.X) / segmentWidth;
            return index < count ? index : count - 1;
        }
    };

    /// <summary>开关。</summary>
    class Switch final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Switch"; }

        /// <summary>开关轨道宽度。</summary>
        Int32 TrackWidth = 44;
        /// <summary>开关轨道高度。</summary>
        Int32 TrackHeight = 24;
        /// <summary>是否为开。</summary>
        bool IsOn = false;
        /// <summary>关闭轨道色。</summary>
        Drawing::Color OffColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>开启轨道色。</summary>
        Drawing::Color OnColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>旋钮颜色。</summary>
        Drawing::Color KnobColor = Drawing::Color::White;
        /// <summary>过渡时长（秒）。</summary>
        double Duration = 0.15;

        /// <summary>别名 <c>ToggleToken</c>：等价于声明中的目标类型。</summary>
        using ToggleToken = DelegateList<void(Switch&, bool)>::Token;

        /// <summary>订阅开关变化。</summary>
        /// <param name="handler">回调（控件引用 + 新状态）。</param>
        /// <returns>移除令牌。</returns>
        ToggleToken AddToggleHandler(
            const Delegate<void(Switch&, bool)>& handler)
        {
            return toggleHandlers.Add(handler);
        }

        /// <summary>取消开关变化订阅。</summary>
        /// <param name="token">AddToggleHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveToggleHandler(ToggleToken token)
        {
            return toggleHandlers.Remove(token);
        }

        /// <summary>设置开关状态。</summary>
        /// <param name="value">新状态。</param>
        /// <param name="animate">是否播放过渡；false 时直接到位。</param>
        void SetIsOn(bool value, bool animate = true)
        {
            if (IsOn == value)
            {
                return;
            }
            IsOn = value;
            if (!animate)
            {
                progress = value ? 1.0 : 0.0;
            }
            (void)toggleHandlers.Invoke(*this, IsOn);
        }

        /// <summary>主题强调色（开启轨道）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            OnColor = color;
        }

        /// <summary>可聚焦：参与 Tab 导航。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>键盘：空格/回车切换开关。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Key == UiKey::Space || args.Key == UiKey::Enter)
            {
                SetIsOn(!IsOn);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>Alt 助记符：等价于切换。</summary>
        /// <returns>已处理返回 true。</returns>
        bool OnAccessKey() override
        {
            if (!IsEnabled) { return false; }
            SetIsOn(!IsOn);
            return true;
        }

        /// <summary>主题表面色（关闭轨道使用边框色）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)surface;
            (void)hover;
            OffColor = border;
        }

        /// <summary>推进旋钮过渡。</summary>
        /// <param name="deltaSeconds">增量（秒，负值忽略）。</param>
        void Advance(double deltaSeconds) noexcept
        {
            if (deltaSeconds <= 0.0)
            {
                return;
            }
            const double target = IsOn ? 1.0 : 0.0;
            if (Duration <= 0.0)
            {
                progress = target;
                return;
            }
            const double step = deltaSeconds / Duration;
            if (progress < target)
            {
                progress += step;
                if (progress > target) { progress = target; }
            }
            else if (progress > target)
            {
                progress -= step;
                if (progress < target) { progress = target; }
            }
        }

        /// <summary>旋钮过渡进度（0..1）。</summary>
        [[nodiscard]] double Progress() const noexcept { return progress; }

        /// <summary>测量：轨道尺寸。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(TrackWidth, TrackHeight);
        }

        /// <summary>点击位置是否在轨道内。</summary>
        [[nodiscard]] UiRect TrackRect() const noexcept
        {
            Int32 width = TrackWidth;
            Int32 height = TrackHeight;
            if (width > finalRect.Width) { width = finalRect.Width; }
            if (height > finalRect.Height) { height = finalRect.Height; }
            if (width < 0) { width = 0; }
            if (height < 0) { height = 0; }
            return UiRect(finalRect.X + (finalRect.Width - width) / 2,
                          finalRect.Y + (finalRect.Height - height) / 2,
                          width, height);
        }

        /// <summary>渲染轨道与旋钮。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const UiRect track = TrackRect();
            if (track.Width <= 0 || track.Height <= 0)
            {
                return;
            }
            ColorTween tween;
            tween.From = OffColor;
            tween.To = OnColor;
            const Drawing::Color trackColor =
                tween.Sample(static_cast<float>(progress));
            const Int32 radius = track.Height / 2;
            context.FillRoundedRectangle(track, trackColor, radius);
            Int32 knobSize = track.Height - 6;
            if (knobSize < 2) { knobSize = 2; }
            const Int32 travel = track.Width - 6 - knobSize;
            const Int32 knobX = track.X + 3
                                + static_cast<Int32>(progress
                                                     * (travel > 0 ? travel : 0));
            context.FillEllipse(
                UiRect(knobX, track.Y + 3, knobSize, knobSize), KnobColor);
        }

        /// <summary>按下：记录按压。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            pressed = true;
            return true;
        }

        /// <summary>释放：在控件内切换状态。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool wasPressed = pressed;
            pressed = false;
            if (wasPressed && IsEnabled && args.Button == UiMouseButton::Left &&
                finalRect.Contains(args.Position))
            {
                SetIsOn(!IsOn);
                return true;
            }
            return wasPressed;
        }

    private:
        /// <summary>过渡进度。</summary>
        double progress = 0.0;
        /// <summary>是否处于按压。</summary>
        bool pressed = false;
        /// <summary>开关变化回调。</summary>
        DelegateList<void(Switch&, bool)> toggleHandlers;
    };

    /// <summary>星级评分。</summary>
    class RatingControl final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "RatingControl"; }

        /// <summary>当前星级（0..Max）。</summary>
        Int32 Value = 0;
        /// <summary>最大星级。</summary>
        Int32 Max = 5;
        /// <summary>再次点击当前星级时是否清零。</summary>
        bool AllowClear = true;
        /// <summary>已选星颜色。</summary>
        Drawing::Color StarColor = Drawing::Color::FromArgb(0xFFF59E0Bu);
        /// <summary>未选星颜色。</summary>
        Drawing::Color EmptyColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>悬停预览颜色。</summary>
        Drawing::Color HoverColor = Drawing::Color::FromArgb(0xFFFBBF24u);

        /// <summary>构造：默认 140×24。</summary>
        RatingControl()
        {
            DesiredWidth = 140;
            DesiredHeight = 24;
        }

        /// <summary>别名 <c>RateToken</c>：等价于声明中的目标类型。</summary>
        using RateToken = DelegateList<void(RatingControl&, Int32)>::Token;

        /// <summary>订阅评分变化。</summary>
        /// <param name="handler">回调（控件引用 + 新星级）。</param>
        /// <returns>移除令牌。</returns>
        RateToken AddRateHandler(
            const Delegate<void(RatingControl&, Int32)>& handler)
        {
            return rateHandlers.Add(handler);
        }

        /// <summary>取消评分变化订阅。</summary>
        /// <param name="token">AddRateHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveRateHandler(RateToken token)
        {
            return rateHandlers.Remove(token);
        }

        /// <summary>设置星级并通知。</summary>
        /// <param name="value">星级（自动钳制到 0..Max）。</param>
        void SetValue(Int32 value)
        {
            if (Max <= 0)
            {
                Value = 0;
                return;
            }
            Int32 clamped = value;
            if (clamped < 0) { clamped = 0; }
            if (clamped > Max) { clamped = Max; }
            if (clamped == Value)
            {
                return;
            }
            Value = clamped;
            (void)rateHandlers.Invoke(*this, Value);
        }

        /// <summary>主题强调色（已选星）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            StarColor = color;
        }

        /// <summary>可聚焦：参与 Tab 导航。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>键盘：左右/上下增减星级，Home 清零、End 满星。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled) { return false; }
            if (args.Key == UiKey::Left || args.Key == UiKey::Down)
            {
                SetValue(Value - 1);
                return true;
            }
            if (args.Key == UiKey::Right || args.Key == UiKey::Up)
            {
                SetValue(Value + 1);
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                SetValue(0);
                return true;
            }
            if (args.Key == UiKey::End)
            {
                SetValue(Max);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>主题表面色（未选星使用边框色）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)surface;
            (void)hover;
            EmptyColor = border;
        }

        /// <summary>测量：默认 140×24。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(140, 24);
        }

        /// <summary>渲染五角星。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Max <= 0 || finalRect.Width <= 0 || finalRect.Height <= 0)
            {
                return;
            }
            const Int32 cell = finalRect.Width / Max;
            if (cell <= 0)
            {
                return;
            }
            Int32 size = cell < finalRect.Height ? cell : finalRect.Height;
            size -= 4;
            if (size < 6) { size = 6; }
            const Int32 preview = hoverValue;
            for (Int32 index = 0; index < Max; ++index)
            {
                const Int32 starNumber = index + 1;
                Drawing::Color color = EmptyColor;
                if (starNumber <= Value)
                {
                    color = StarColor;
                }
                else if (preview > Value && starNumber <= preview)
                {
                    color = HoverColor;
                }
                const Int32 centerX = finalRect.X + index * cell
                                      + (cell - size) / 2 + size / 2;
                const Int32 centerY = finalRect.Y + finalRect.Height / 2;
                FillStar(context, centerX, centerY, size / 2.0, color);
            }
        }

        /// <summary>移动：更新悬停预览星级。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            hoverValue = ValueAt(args.Position);
            const bool handled = finalRect.Contains(args.Position);
            return UiElement::OnMouseMove(args) || handled;
        }

        /// <summary>按下：记录按压。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left)
            {
                return UiElement::OnMousePressed(args);
            }
            pressed = true;
            return true;
        }

        /// <summary>释放：按点击位置设置星级。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool wasPressed = pressed;
            pressed = false;
            if (wasPressed && IsEnabled && args.Button == UiMouseButton::Left &&
                finalRect.Contains(args.Position) && Max > 0)
            {
                const Int32 target = ValueAt(args.Position);
                if (AllowClear && target == Value)
                {
                    SetValue(0);
                }
                else
                {
                    SetValue(target);
                }
                return true;
            }
            return wasPressed;
        }

    private:
        /// <summary>悬停预览星级。</summary>
        Int32 hoverValue = 0;
        /// <summary>是否处于按压。</summary>
        bool pressed = false;
        /// <summary>评分变化回调。</summary>
        DelegateList<void(RatingControl&, Int32)> rateHandlers;

        /// <summary>把坐标换算成星级。</summary>
        [[nodiscard]] Int32 ValueAt(const UiPoint& point) const
        {
            if (Max <= 0 || finalRect.Width <= 0)
            {
                return 0;
            }
            const Int32 cell = finalRect.Width / Max;
            if (cell <= 0)
            {
                return 1;
            }
            Int32 value = (point.X - finalRect.X) / cell + 1;
            if (value < 1) { value = 1; }
            if (value > Max) { value = Max; }
            return value;
        }

        /// <summary>用逐像素点内判定填充五角星。</summary>
        void FillStar(RenderContext& context, Int32 centerX, Int32 centerY,
                      double outerRadius, const Drawing::Color& color) const
        {
            if (color.IsTransparent() || outerRadius < 1.0)
            {
                return;
            }
            const double pi = 3.14159265358979323846;
            const double innerRadius = outerRadius * 0.45;
            double xs[10];
            double ys[10];
            for (Int32 index = 0; index < 10; ++index)
            {
                const double angle = -pi / 2.0 + index * pi / 5.0;
                const double radius = (index % 2 == 0) ? outerRadius
                                                       : innerRadius;
                xs[index] = static_cast<double>(centerX) + std::cos(angle)
                            * radius;
                ys[index] = static_cast<double>(centerY) + std::sin(angle)
                            * radius;
            }
            const Int32 extent = static_cast<Int32>(outerRadius) + 1;
            for (Int32 y = centerY - extent; y <= centerY + extent; ++y)
            {
                for (Int32 x = centerX - extent; x <= centerX + extent; ++x)
                {
                    const double px = static_cast<double>(x) + 0.5;
                    const double py = static_cast<double>(y) + 0.5;
                    bool inside = false;
                    for (Int32 i = 0, j = 9; i < 10; j = i++)
                    {
                        const bool straddles = (ys[i] > py) != (ys[j] > py);
                        if (!straddles)
                        {
                            continue;
                        }
                        const double crossX =
                            (xs[j] - xs[i]) * (py - ys[i])
                            / (ys[j] - ys[i]) + xs[i];
                        if (px < crossX)
                        {
                            inside = !inside;
                        }
                    }
                    if (inside)
                    {
                        context.FillRectangle(UiRect(x, y, 1, 1), color);
                    }
                }
            }
        }
    };

    // ========================================================================
    //  ColorPicker —— 调色板取色器
    // ========================================================================

    /// <summary>调色板取色器：顶部预览条 + 网格色块。</summary>
    /// <remarks>
    /// 色块按 `Columns` 等宽排列；点击或方向键选择后更新 `SelectedColor`
    /// 并通过订阅通知。颜色使用 ARGB 整数比较，`SetSelectedColor` 传入
    /// 不在调色板中的颜色时 `SelectedIndex` 变为 -1，预览仍显示该颜色。
    /// </remarks>
    class ColorPicker final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "ColorPicker"; }

        /// <summary>调色板颜色。</summary>
        std::vector<Drawing::Color> Palette;
        /// <summary>每行色块数（≤0 按 1）。</summary>
        Int32 Columns = 8;
        /// <summary>色块边长。</summary>
        Int32 SwatchSize = 18;
        /// <summary>色块间距。</summary>
        Int32 Gap = 4;
        /// <summary>预览条高度（0 = 不绘制预览）。</summary>
        Int32 PreviewHeight = 24;
        /// <summary>当前选中色块下标（-1 = 自定义颜色）。</summary>
        Int32 SelectedIndex = 0;
        /// <summary>当前颜色。</summary>
        Drawing::Color SelectedColor = Drawing::Color::FromArgb(0xFF000000u);
        /// <summary>选中色块的描边色。</summary>
        Drawing::Color SelectionBorder = Drawing::Color::White;
        /// <summary>预览条描边色。</summary>
        Drawing::Color PreviewBorder = Drawing::Color::FromArgb(0xFF707070u);

        /// <summary>别名 <c>ColorToken</c>：等价于声明中的目标类型。</summary>
        using ColorToken = DelegateList<void(ColorPicker&, Drawing::Color)>::Token;

        /// <summary>构造：装入默认 24 色调色板并选中第一项。</summary>
        ColorPicker()
        {
            BuildDefaultPalette();
            SelectedColor = Palette.front();
        }

        /// <summary>订阅颜色变化。</summary>
        /// <param name="handler">回调（控件引用 + 新颜色）。</param>
        /// <returns>移除令牌。</returns>
        ColorToken AddColorHandler(
            const Delegate<void(ColorPicker&, Drawing::Color)>& handler)
        {
            return colorHandlers.Add(handler);
        }

        /// <summary>取消颜色变化订阅。</summary>
        /// <param name="token">AddColorHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveColorHandler(ColorToken token)
        {
            return colorHandlers.Remove(token);
        }

        /// <summary>按色块下标选择，并更新当前颜色。</summary>
        /// <param name="index">下标（自动钳制；空调色板忽略）。</param>
        void SetSelectedIndex(Int32 index)
        {
            const Int32 count = static_cast<Int32>(Palette.size());
            if (count <= 0) { return; }
            if (index < 0) { index = 0; }
            if (index >= count) { index = count - 1; }
            const Drawing::Color color = Palette[static_cast<SizeType>(index)];
            if (index == SelectedIndex && color.ToArgb() == SelectedColor.ToArgb())
            {
                return;
            }
            SelectedIndex = index;
            SelectedColor = color;
            (void)colorHandlers.Invoke(*this, SelectedColor);
        }

        /// <summary>直接设置颜色；若能在调色板中精确匹配则同步下标。</summary>
        /// <param name="color">新颜色。</param>
        void SetSelectedColor(Drawing::Color color)
        {
            Int32 index = -1;
            const UInt32 target = color.ToArgb();
            for (SizeType i = 0; i < Palette.size(); ++i)
            {
                if (Palette[i].ToArgb() == target)
                {
                    index = static_cast<Int32>(i);
                    break;
                }
            }
            if (index == SelectedIndex && target == SelectedColor.ToArgb()) { return; }
            SelectedIndex = index;
            SelectedColor = color;
            (void)colorHandlers.Invoke(*this, SelectedColor);
        }

        /// <summary>可聚焦：参与 Tab 导航。</summary>
        /// <returns>恒为 true。</returns>
        [[nodiscard]] bool IsFocusable() const noexcept override { return true; }

        /// <summary>主题强调色（选中描边）。</summary>
        /// <param name="color">强调色。</param>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            SelectionBorder = color;
        }

        /// <summary>主题表面色（预览描边使用边框色）。</summary>
        /// <param name="surface">表面色。</param>
        /// <param name="border">边框色。</param>
        /// <param name="hover">悬停色。</param>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)surface;
            (void)hover;
            PreviewBorder = border;
        }

        /// <summary>预览条矩形。</summary>
        /// <returns>预览区域；高度为 0 时返回空矩形。</returns>
        [[nodiscard]] UiRect GetPreviewRect() const noexcept
        {
            if (PreviewHeight <= 0) { return UiRect(0, 0, 0, 0); }
            return UiRect(finalRect.X, finalRect.Y,
                          GridWidth(), PreviewHeight);
        }

        /// <summary>色块矩形；越界返回空矩形。</summary>
        /// <param name="index">下标。</param>
        /// <returns>色块矩形。</returns>
        [[nodiscard]] UiRect GetSwatchRect(Int32 index) const noexcept
        {
            const Int32 count = static_cast<Int32>(Palette.size());
            if (index < 0 || index >= count) { return UiRect(0, 0, 0, 0); }
            const Int32 columns = Columns > 0 ? Columns : 1;
            const Int32 column = index % columns;
            const Int32 row = index / columns;
            const Int32 top = finalRect.Y + (PreviewHeight > 0 ? PreviewHeight + Gap : Gap);
            return UiRect(finalRect.X + column * (SwatchSize + Gap),
                          top + row * (SwatchSize + Gap), SwatchSize, SwatchSize);
        }

        /// <summary>测量：预览条 + 色块网格。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 columns = Columns > 0 ? Columns : 1;
            const Int32 count = static_cast<Int32>(Palette.size());
            const Int32 rows = count > 0 ? (count + columns - 1) / columns : 0;
            const Int32 width = GridWidth();
            const Int32 gridHeight = rows > 0 ? rows * (SwatchSize + Gap) - Gap : 0;
            return UiSize(width, (PreviewHeight > 0 ? PreviewHeight + Gap : Gap) +
                                     gridHeight);
        }

        /// <summary>键盘：左右/上下移动色块，Home/End 到首尾。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>已处理返回 true。</returns>
        bool OnKeyPressed(const KeyEventArgs& args) override
        {
            if (!IsEnabled || Palette.empty()) { return UiElement::OnKeyPressed(args); }
            const Int32 columns = Columns > 0 ? Columns : 1;
            if (args.Key == UiKey::Left)
            {
                SetSelectedIndex(SelectedIndex - 1);
                return true;
            }
            if (args.Key == UiKey::Right)
            {
                SetSelectedIndex(SelectedIndex + 1);
                return true;
            }
            if (args.Key == UiKey::Up)
            {
                SetSelectedIndex(SelectedIndex - columns);
                return true;
            }
            if (args.Key == UiKey::Down)
            {
                SetSelectedIndex(SelectedIndex + columns);
                return true;
            }
            if (args.Key == UiKey::Home)
            {
                SetSelectedIndex(0);
                return true;
            }
            if (args.Key == UiKey::End)
            {
                SetSelectedIndex(static_cast<Int32>(Palette.size()) - 1);
                return true;
            }
            return UiElement::OnKeyPressed(args);
        }

        /// <summary>按下：命中色块即选择。</summary>
        /// <param name="args">事件参数。</param>
        /// <returns>命中色块返回 true。</returns>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            const bool handled = UiElement::OnMousePressed(args);
            if (!IsEnabled || args.Button != UiMouseButton::Left) { return handled; }
            const Int32 index = IndexAt(args.Position);
            if (index >= 0)
            {
                SetSelectedIndex(index);
                return true;
            }
            return handled;
        }

        /// <summary>渲染预览条与色块。</summary>
        /// <param name="context">渲染上下文。</param>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (finalRect.Width <= 0 || finalRect.Height <= 0) { return; }
            const UiRect preview = GetPreviewRect();
            if (preview.Width > 0 && preview.Height > 0)
            {
                context.FillRoundedRectangle(preview, SelectedColor, 4);
                context.DrawRoundedRectangleOutline(preview, PreviewBorder, 4, 1);
            }
            for (SizeType index = 0; index < Palette.size(); ++index)
            {
                const UiRect cell = GetSwatchRect(static_cast<Int32>(index));
                if (cell.Width <= 0 || cell.Height <= 0) { continue; }
                context.FillRectangle(cell, Palette[index]);
                if (static_cast<Int32>(index) == SelectedIndex)
                {
                    context.DrawRectangleOutline(cell, SelectionBorder);
                    if (cell.Width > 2 && cell.Height > 2)
                    {
                        context.DrawRectangleOutline(
                            UiRect(cell.X + 1, cell.Y + 1, cell.Width - 2,
                                   cell.Height - 2),
                            Drawing::Color::FromArgb(0xFF202020u));
                    }
                }
            }
        }

    private:
        /// <summary>色块变化回调。</summary>
        DelegateList<void(ColorPicker&, Drawing::Color)> colorHandlers;

        /// <summary>网格总宽度。</summary>
        /// <returns>列数 × 步进 - 间距。</returns>
        [[nodiscard]] Int32 GridWidth() const noexcept
        {
            const Int32 columns = Columns > 0 ? Columns : 1;
            const Int32 width = columns * (SwatchSize + Gap) - Gap;
            return width > 0 ? width : 0;
        }

        /// <summary>把坐标换算为色块下标；未命中返回 -1。</summary>
        /// <param name="point">表面坐标。</param>
        /// <returns>下标或 -1。</returns>
        [[nodiscard]] Int32 IndexAt(const UiPoint& point) const noexcept
        {
            const SizeType PaletteSize = Palette.size();
            for (SizeType index = 0; index < PaletteSize; ++index)
            {
                if (GetSwatchRect(static_cast<Int32>(index)).Contains(point))
                {
                    return static_cast<Int32>(index);
                }
            }
            return -1;
        }

        /// <summary>装入默认 24 色。</summary>
        void BuildDefaultPalette()
        {
            static const UInt32 colors[24] = {
                0xFF000000u, 0xFF404040u, 0xFF808080u, 0xFFC0C0C0u,
                0xFFFFFFFFu, 0xFF7F0000u, 0xFFFF0000u, 0xFFFF7F7Fu,
                0xFF7F3F00u, 0xFFFF7F00u, 0xFFFFBF00u, 0xFFFFFF7Fu,
                0xFF007F00u, 0xFF00FF00u, 0xFF7FFF7Fu, 0xFF00FF7Fu,
                0xFF007F7Fu, 0xFF00FFFFu, 0xFF7FFFFFu, 0xFF007FFFu,
                0xFF00007Fu, 0xFF0000FFu, 0xFF7F7FFFu, 0xFF7F00FFu};
            Palette.clear();
            Palette.reserve(24);
            for (UInt32 color : colors)
            {
                Palette.push_back(Drawing::Color::FromArgb(color));
            }
        }
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_INTERACTIVE_MORE_H
