#pragma once
#ifndef ASL_GUI_PROGRESS_MORE_H
#define ASL_GUI_PROGRESS_MORE_H

// ============================================================================
//  ASL/Gui/GuiProgressMore.h
//  加载与流程指示：骨架屏、旋转指示器与步骤条
//
//  背景
//  --------------------------------------------------------------------------
//  补齐加载态与流程态部件：
//    * Skeleton     —— 多行骨架占位条，带移动高光，用 Advance(dt) 推进；
//    * BusySpinner  —— 四分之三圆弧旋转指示器，按角度推进；
//    * StepIndicator—— 横向步骤条，完成/当前/待办三态，点击切换并通知。
//  三者都不依赖定时器，适合由调用方的帧循环驱动。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 骨架最后一行按 60% 宽度绘制；高光在行矩形内裁剪；
//  * 旋转指示器轨道色透明时只画指示弧；
//  * 步骤条等分自身宽度，空步骤列表不绘制、不响应输入；
//  * 所有进度值/角度均由调用方推进，控件本身不读取系统时间。
// ============================================================================

#include "Gui.h"

#include <cmath>
#include <string>
#include <vector>

namespace ASL::Gui
{
    /// <summary>多行骨架占位。</summary>
    class Skeleton final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "Skeleton"; }

        /// <summary>行数。</summary>
        Int32 Lines = 3;
        /// <summary>行高。</summary>
        Int32 LineHeight = 10;
        /// <summary>行间距。</summary>
        Int32 Gap = 8;
        /// <summary>行圆角。</summary>
        Int32 CornerRadius = 4;
        /// <summary>底色。</summary>
        Drawing::Color BaseColor = Drawing::Color::FromArgb(0xFF2D2D30u);
        /// <summary>高光色。</summary>
        Drawing::Color HighlightColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>高光移动速度（周期数/秒）。</summary>
        double Speed = 0.4;

        /// <summary>主题表面色（底色）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)border;
            BaseColor = surface;
            HighlightColor = hover;
        }

        /// <summary>当前高光相位（0..1）。</summary>
        [[nodiscard]] double Phase() const noexcept { return phase; }

        /// <summary>重置高光相位。</summary>
        void Reset() noexcept { phase = 0.0; }

        /// <summary>推进高光。</summary>
        /// <param name="deltaSeconds">增量（秒，负值忽略）。</param>
        void Advance(double deltaSeconds) noexcept
        {
            if (deltaSeconds <= 0.0 || Speed <= 0.0)
            {
                return;
            }
            phase += deltaSeconds * Speed;
            phase -= std::floor(phase);
        }

        /// <summary>测量：默认 240 宽，高度由行数与行高决定。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            const Int32 lines = Lines > 0 ? Lines : 0;
            const Int32 height = lines * LineHeight
                                 + (lines > 0 ? (lines - 1) * Gap : 0);
            return UiSize(240 + Padding.Horizontal(),
                          height + Padding.Vertical());
        }

        /// <summary>渲染骨架条与高光。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Lines <= 0 || LineHeight <= 0)
            {
                return;
            }
            const Int32 left = finalRect.X + Padding.Left;
            const Int32 top = finalRect.Y + Padding.Top;
            const Int32 width = finalRect.Width - Padding.Horizontal();
            if (width <= 0)
            {
                return;
            }
            const Int32 bandWidth = width / 3 > 24 ? width / 3 : 24;
            const Int32 bandX = left - bandWidth
                                + static_cast<Int32>(phase * (width + bandWidth));
            for (Int32 index = 0; index < Lines; ++index)
            {
                const Int32 lineWidth =
                    (index + 1 == Lines) ? width * 3 / 5 : width;
                const UiRect line(left, top + index * (LineHeight + Gap),
                                  lineWidth, LineHeight);
                context.FillRoundedRectangle(line, BaseColor, CornerRadius);
                const Int32 start = line.X > bandX ? line.X : bandX;
                const Int32 end = (line.X + line.Width) < (bandX + bandWidth)
                                      ? (line.X + line.Width)
                                      : (bandX + bandWidth);
                if (start < end)
                {
                    context.FillRectangle(
                        UiRect(start, line.Y, end - start, line.Height),
                        HighlightColor);
                }
            }
        }

    private:
        /// <summary>高光相位（0..1）。</summary>
        double phase = 0.0;
    };

    /// <summary>旋转加载指示器。</summary>
    class BusySpinner final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "BusySpinner"; }

        /// <summary>环厚。</summary>
        Int32 Thickness = 3;
        /// <summary>指示弧颜色。</summary>
        Drawing::Color IndicatorColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>轨道颜色（Transparent = 不绘制）。</summary>
        Drawing::Color TrackColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>旋转速度（度/秒）。</summary>
        double SpeedDegrees = 360.0;

        /// <summary>构造 <c>BusySpinner</c>：按参数初始化实例。</summary>
        BusySpinner()
        {
            DesiredWidth = 24;
            DesiredHeight = 24;
        }

        /// <summary>主题强调色。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            IndicatorColor = color;
        }

        /// <summary>当前角度（度，0..360）。</summary>
        [[nodiscard]] double AngleDegrees() const noexcept { return angle; }

        /// <summary>推进旋转。</summary>
        /// <param name="deltaSeconds">增量（秒，负值忽略）。</param>
        void Advance(double deltaSeconds) noexcept
        {
            if (deltaSeconds <= 0.0 || SpeedDegrees == 0.0)
            {
                return;
            }
            angle += deltaSeconds * SpeedDegrees;
            angle = std::fmod(angle, 360.0);
            if (angle < 0.0) { angle += 360.0; }
        }

        /// <summary>测量：默认 24×24。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            return UiSize(24, 24);
        }

        /// <summary>逐像素绘制圆弧。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            const Int32 size = finalRect.Width < finalRect.Height
                                   ? finalRect.Width
                                   : finalRect.Height;
            if (size < 8 || Thickness <= 0)
            {
                return;
            }
            const Int32 centerX = finalRect.X + finalRect.Width / 2;
            const Int32 centerY = finalRect.Y + finalRect.Height / 2;
            const Int32 outer = size / 2 - 1;
            Int32 inner = outer - Thickness;
            if (inner < 0) { inner = 0; }
            const double outerSquared = static_cast<double>(outer) * outer;
            const double innerSquared = static_cast<double>(inner) * inner;
            for (Int32 y = centerY - outer; y <= centerY + outer; ++y)
            {
                const double dy = static_cast<double>(y - centerY);
                for (Int32 x = centerX - outer; x <= centerX + outer; ++x)
                {
                    const double dx = static_cast<double>(x - centerX);
                    const double distance = dx * dx + dy * dy;
                    if (distance > outerSquared || distance < innerSquared)
                    {
                        continue;
                    }
                    double degrees = std::atan2(dy, dx) * 180.0
                                     / 3.14159265358979323846;
                    if (degrees < 0.0) { degrees += 360.0; }
                    double relative = degrees - angle;
                    relative = std::fmod(relative, 360.0);
                    if (relative < 0.0) { relative += 360.0; }
                    const Drawing::Color color =
                        relative < 270.0 ? IndicatorColor : TrackColor;
                    context.FillRectangle(UiRect(x, y, 1, 1), color);
                }
            }
        }

    private:
        /// <summary>当前角度（度）。</summary>
        double angle = 0.0;
    };

    /// <summary>横向步骤条。</summary>
    class StepIndicator final : public UiElement
    {
    public:
        /// <summary>类型名。</summary>
        [[nodiscard]] const char* GetTypeName() const noexcept override { return "StepIndicator"; }

        /// <summary>步骤标签。</summary>
        std::vector<String> Steps;
        /// <summary>当前步骤下标（0 起）。</summary>
        Int32 CurrentStep = 0;
        /// <summary>圆半径。</summary>
        Int32 Radius = 8;
        /// <summary>已完成/当前步骤颜色。</summary>
        Drawing::Color CompletedColor = Drawing::Color::FromArgb(0xFF4F8CFFu);
        /// <summary>待办步骤颜色。</summary>
        Drawing::Color PendingColor = Drawing::Color::FromArgb(0xFF3E3E42u);
        /// <summary>连接线颜色。</summary>
        Drawing::Color ConnectorColor = Drawing::Color::FromArgb(0xFF3F3F46u);
        /// <summary>普通标签颜色。</summary>
        Drawing::Color LabelColor = Drawing::Color::FromArgb(0xFFB0B0B0u);
        /// <summary>当前标签颜色。</summary>
        Drawing::Color CurrentLabelColor = Drawing::Color::FromArgb(0xFFF5F5F5u);
        /// <summary>步骤序号/标签缩放。</summary>
        Int32 FontScale = 1;

        /// <summary>别名 <c>StepToken</c>：等价于声明中的目标类型。</summary>
        using StepToken = DelegateList<void(StepIndicator&, Int32)>::Token;

        /// <summary>订阅步骤变化。</summary>
        /// <param name="handler">回调（控件引用 + 新下标）。</param>
        /// <returns>移除令牌。</returns>
        StepToken AddStepHandler(
            const Delegate<void(StepIndicator&, Int32)>& handler)
        {
            return stepHandlers.Add(handler);
        }

        /// <summary>取消步骤变化订阅。</summary>
        /// <param name="token">AddStepHandler 返回的令牌。</param>
        /// <returns>移除成功返回 true。</returns>
        bool RemoveStepHandler(StepToken token)
        {
            return stepHandlers.Remove(token);
        }

        /// <summary>追加步骤。</summary>
        /// <param name="label">标签。</param>
        void AddStep(const String& label)
        {
            Steps.push_back(label);
            InvalidateMeasure();
        }

        /// <summary>清空步骤。</summary>
        void Clear()
        {
            Steps.clear();
            CurrentStep = 0;
            InvalidateMeasure();
        }

        /// <summary>设置当前步骤并通知（越界钳制）。</summary>
        /// <param name="index">下标。</param>
        void SetCurrentStep(Int32 index)
        {
            if (Steps.empty())
            {
                CurrentStep = 0;
                return;
            }
            Int32 clamped = index;
            if (clamped < 0) { clamped = 0; }
            if (clamped >= static_cast<Int32>(Steps.size()))
            {
                clamped = static_cast<Int32>(Steps.size()) - 1;
            }
            if (clamped == CurrentStep)
            {
                return;
            }
            CurrentStep = clamped;
            (void)stepHandlers.Invoke(*this, CurrentStep);
        }

        /// <summary>主题强调色（完成/当前）。</summary>
        void ApplyThemeAccent(const Drawing::Color& color) override
        {
            CompletedColor = color;
        }

        /// <summary>主题表面色（待办/连接线）。</summary>
        void ApplyThemeSurface(const Drawing::Color& surface,
                               const Drawing::Color& border,
                               const Drawing::Color& hover) override
        {
            (void)surface;
            (void)hover;
            PendingColor = border;
            ConnectorColor = border;
        }

        /// <summary>测量：宽度取步骤数 × 最小格宽，高度由圆与标签决定。</summary>
        /// <param name="available">可用空间。</param>
        /// <returns>期望尺寸。</returns>
        [[nodiscard]] UiSize MeasureOverride(const UiSize& available) override
        {
            (void)available;
            if (Steps.empty())
            {
                return UiSize(0, 0);
            }
            const Int32 height = Radius * 2 + GuiFontMetrics::MeasureHeight(FontScale)
                                 + 12;
            return UiSize(static_cast<Int32>(Steps.size()) * 96, height);
        }

        /// <summary>渲染连接线、圆与标签。</summary>
        void OnRender(RenderContext& context) override
        {
            UiElement::OnRender(context);
            if (Steps.empty() || finalRect.Width <= 0)
            {
                return;
            }
            const Int32 count = static_cast<Int32>(Steps.size());
            const Int32 cell = finalRect.Width / count;
            if (cell <= 0)
            {
                return;
            }
            const Int32 centerY = finalRect.Y + 2 + Radius;
            const Int32 radius = Radius < 2 ? 2 : Radius;
            for (Int32 index = 0; index + 1 < count; ++index)
            {
                const Int32 fromX = finalRect.X + index * cell + cell / 2
                                    + radius;
                const Int32 toX = finalRect.X + (index + 1) * cell + cell / 2
                                  - radius;
                if (fromX < toX)
                {
                    context.FillRectangle(
                        UiRect(fromX, centerY, toX - fromX, 1),
                        ConnectorColor);
                }
            }
            const Int32 textHeight = GuiFontMetrics::MeasureHeight(FontScale);
            for (Int32 index = 0; index < count; ++index)
            {
                const Int32 centerX = finalRect.X + index * cell + cell / 2;
                const bool done = index <= CurrentStep;
                const Drawing::Color fill = done ? CompletedColor
                                                 : PendingColor;
                context.FillEllipse(
                    UiRect(centerX - radius, centerY - radius, radius * 2,
                           radius * 2),
                    fill);
                const std::string number = std::to_string(index + 1);
                const StringView numberView(number.c_str());
                const Int32 numberWidth =
                    GuiFontMetrics::MeasureWidth(numberView, FontScale);
                context.DrawText(numberView, centerX - numberWidth / 2,
                                 centerY - textHeight / 2,
                                 Drawing::Color::White, FontScale);
                const String& label = Steps[static_cast<SizeType>(index)];
                const Int32 labelWidth =
                    GuiFontMetrics::MeasureWidth(label.View(), FontScale);
                context.DrawText(label.View(), centerX - labelWidth / 2,
                                 centerY + radius + 4,
                                 index == CurrentStep ? CurrentLabelColor
                                                      : LabelColor,
                                 FontScale);
            }
        }

        /// <summary>移动：无需悬停态，保留基类行为。</summary>
        bool OnMouseMove(const MouseMoveEventArgs& args) override
        {
            return UiElement::OnMouseMove(args) ||
                   (finalRect.Contains(args.Position) && !Steps.empty());
        }

        /// <summary>按下：记录按键。</summary>
        bool OnMousePressed(const MouseButtonEventArgs& args) override
        {
            if (!IsEnabled || args.Button != UiMouseButton::Left ||
                Steps.empty() || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMousePressed(args);
            }
            pressed = true;
            return true;
        }

        /// <summary>释放：按点击的格子切步骤。</summary>
        bool OnMouseReleased(const MouseButtonEventArgs& args) override
        {
            const bool wasPressed = pressed;
            pressed = false;
            if (!wasPressed || args.Button != UiMouseButton::Left ||
                Steps.empty() || !finalRect.Contains(args.Position))
            {
                return UiElement::OnMouseReleased(args);
            }
            const Int32 count = static_cast<Int32>(Steps.size());
            const Int32 cell = finalRect.Width / count;
            if (cell <= 0)
            {
                return false;
            }
            Int32 index = (args.Position.X - finalRect.X) / cell;
            if (index < 0) { index = 0; }
            if (index >= count) { index = count - 1; }
            SetCurrentStep(index);
            return true;
        }

    private:
        /// <summary>是否处于按压。</summary>
        bool pressed = false;
        /// <summary>步骤变化回调。</summary>
        DelegateList<void(StepIndicator&, Int32)> stepHandlers;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_PROGRESS_MORE_H
