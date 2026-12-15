#pragma once
#ifndef ASL_GUI_TRANSITIONS_H
#define ASL_GUI_TRANSITIONS_H

// ============================================================================
//  ASL/Gui/GuiTransitions.h
//  关键帧轨道与分步故事板（无定时器依赖）
//
//  背景
//  --------------------------------------------------------------------------
//  GuiAnimation.h 提供了单段补间与时钟。真实界面常需要更复杂的编排：
//    * FloatTrack / ColorTrack —— 多个关键帧（时间 + 值 + 缓动），
//      按绝对秒数取样，可选循环；
//    * Storyboard             —— 由若干步骤组成的顺序动画，每步可同时驱动
//      一个浮点数与一个颜色，支持循环与完成态；
//    * YoyoTransition         —— 自动往返（乒乓）的循环补间，用于呼吸灯、
//      脉冲强调等。
//  这些类型不接触元素，调用方把取样结果写回样式字段后重新渲染。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 关键帧按时间插入排序；同一时间多次插入时后插入者排在其后；
//  * 取样时间超出末尾时钳制到最后一个关键帧（循环模式先回绕）；
//  * 步骤时长不大于 0 时立即跳过，不会造成死循环；
//  * 所有时长单位为秒，负增量按 0 处理。
// ============================================================================

#include "GuiAnimation.h"

#include <algorithm>
#include <vector>

namespace ASL::Gui
{
    /// <summary>浮点关键帧。</summary>
    struct FloatKeyframe final
    {
        /// <summary>时间（秒）。</summary>
        double Time = 0.0;
        /// <summary>数值。</summary>
        float Value = 0.0f;
        /// <summary>进入本关键帧所用的缓动。</summary>
        GuiEasing Easing = EaseLinear;
    };

    /// <summary>浮点关键帧轨道。</summary>
    class FloatTrack final
    {
    public:
        /// <summary>关键帧（按时间升序）。</summary>
        std::vector<FloatKeyframe> Keyframes;
        /// <summary>是否循环。</summary>
        bool Loop = false;

        /// <summary>插入关键帧并保持时间升序。</summary>
        /// <param name="time">时间（秒，负值按 0）。</param>
        /// <param name="value">数值。</param>
        /// <param name="easing">缓动。</param>
        void Add(double time, float value, GuiEasing easing = EaseLinear)
        {
            FloatKeyframe keyframe;
            keyframe.Time = time > 0.0 ? time : 0.0;
            keyframe.Value = value;
            keyframe.Easing = easing != nullptr ? easing : EaseLinear;
            const auto position = std::upper_bound(
                Keyframes.begin(), Keyframes.end(), keyframe.Time,
                [](double probe, const FloatKeyframe& existing)
                { return probe < existing.Time; });
            Keyframes.insert(position, keyframe);
        }

        /// <summary>轨道时长（最后一个关键帧的时间）。</summary>
        [[nodiscard]] double Duration() const noexcept
        {
            return Keyframes.empty() ? 0.0 : Keyframes.back().Time;
        }

        /// <summary>按绝对时间取样。</summary>
        /// <param name="time">时间（秒）。</param>
        /// <returns>插值结果；空轨道返回 0。</returns>
        [[nodiscard]] float Sample(double time) const noexcept
        {
            if (Keyframes.empty())
            {
                return 0.0f;
            }
            const double duration = Duration();
            if (Loop && duration > 0.0)
            {
                time = std::fmod(time, duration);
                if (time < 0.0) { time += duration; }
            }
            if (time <= Keyframes.front().Time)
            {
                return Keyframes.front().Value;
            }
            for (SizeType index = 1; index < Keyframes.size(); ++index)
            {
                const FloatKeyframe& next = Keyframes[index];
                if (time <= next.Time)
                {
                    const FloatKeyframe& previous = Keyframes[index - 1];
                    const double span = next.Time - previous.Time;
                    if (span <= 0.0)
                    {
                        return next.Value;
                    }
                    const float progress = static_cast<float>(
                        (time - previous.Time) / span);
                    const float eased =
                        next.Easing != nullptr ? next.Easing(progress) : progress;
                    return previous.Value
                           + (next.Value - previous.Value) * eased;
                }
            }
            return Keyframes.back().Value;
        }
    };

    /// <summary>颜色关键帧。</summary>
    struct ColorKeyframe final
    {
        /// <summary>时间（秒）。</summary>
        double Time = 0.0;
        /// <summary>颜色。</summary>
        Drawing::Color Value = Drawing::Color::Transparent;
        /// <summary>进入本关键帧所用的缓动。</summary>
        GuiEasing Easing = EaseLinear;
    };

    /// <summary>颜色关键帧轨道。</summary>
    class ColorTrack final
    {
    public:
        /// <summary>关键帧（按时间升序）。</summary>
        std::vector<ColorKeyframe> Keyframes;
        /// <summary>是否循环。</summary>
        bool Loop = false;

        /// <summary>插入关键帧并保持时间升序。</summary>
        /// <param name="time">时间（秒，负值按 0）。</param>
        /// <param name="value">颜色。</param>
        /// <param name="easing">缓动。</param>
        void Add(double time, const Drawing::Color& value,
                 GuiEasing easing = EaseLinear)
        {
            ColorKeyframe keyframe;
            keyframe.Time = time > 0.0 ? time : 0.0;
            keyframe.Value = value;
            keyframe.Easing = easing != nullptr ? easing : EaseLinear;
            const auto position = std::upper_bound(
                Keyframes.begin(), Keyframes.end(), keyframe.Time,
                [](double probe, const ColorKeyframe& existing)
                { return probe < existing.Time; });
            Keyframes.insert(position, keyframe);
        }

        /// <summary>轨道时长。</summary>
        [[nodiscard]] double Duration() const noexcept
        {
            return Keyframes.empty() ? 0.0 : Keyframes.back().Time;
        }

        /// <summary>按绝对时间取样。</summary>
        /// <param name="time">时间（秒）。</param>
        /// <returns>插值颜色；空轨道返回透明。</returns>
        [[nodiscard]] Drawing::Color Sample(double time) const noexcept
        {
            if (Keyframes.empty())
            {
                return Drawing::Color::Transparent;
            }
            const double duration = Duration();
            if (Loop && duration > 0.0)
            {
                time = std::fmod(time, duration);
                if (time < 0.0) { time += duration; }
            }
            if (time <= Keyframes.front().Time)
            {
                return Keyframes.front().Value;
            }
            for (SizeType index = 1; index < Keyframes.size(); ++index)
            {
                const ColorKeyframe& next = Keyframes[index];
                if (time <= next.Time)
                {
                    const ColorKeyframe& previous = Keyframes[index - 1];
                    const double span = next.Time - previous.Time;
                    if (span <= 0.0)
                    {
                        return next.Value;
                    }
                    const float progress = static_cast<float>(
                        (time - previous.Time) / span);
                    const float eased =
                        next.Easing != nullptr ? next.Easing(progress) : progress;
                    ColorTween tween;
                    tween.From = previous.Value;
                    tween.To = next.Value;
                    return tween.Sample(eased);
                }
            }
            return Keyframes.back().Value;
        }
    };

    /// <summary>故事板步骤：一段时长内同时驱动一个数值与一个颜色。</summary>
    struct StoryboardStep final
    {
        /// <summary>时长（秒）。</summary>
        double Duration = 0.25;
        /// <summary>缓动。</summary>
        GuiEasing Easing = EaseLinear;
        /// <summary>数值补间。</summary>
        FloatTween Numbers;
        /// <summary>颜色补间。</summary>
        ColorTween Colors;
        /// <summary>是否取样颜色（false 时 SampleColor 返回 To 以外的透明色）。</summary>
        bool AnimateColor = false;
    };

    /// <summary>顺序故事板。</summary>
    class Storyboard final
    {
    public:
        /// <summary>步骤列表。</summary>
        std::vector<StoryboardStep> Steps;
        /// <summary>是否循环。</summary>
        bool Loop = false;

        /// <summary>重置到第一步起点。</summary>
        void Reset() noexcept
        {
            currentStep = 0;
            elapsed = 0.0;
            finished = false;
        }

        /// <summary>推进时间。</summary>
        /// <param name="deltaSeconds">增量（秒，负值按 0）。</param>
        void Advance(double deltaSeconds) noexcept
        {
            if (deltaSeconds <= 0.0 || finished || Steps.empty())
            {
                return;
            }
            elapsed += deltaSeconds;
            SizeType guard = 0;
            while (!finished)
            {
                const double duration = Steps[currentStep].Duration;
                if (duration <= 0.0)
                {
                    if (!MoveNext())
                    {
                        break;
                    }
                    if (++guard > Steps.size() + 1)
                    {
                        break;
                    }
                    continue;
                }
                if (elapsed < duration)
                {
                    break;
                }
                elapsed -= duration;
                if (!MoveNext())
                {
                    elapsed = duration;
                    break;
                }
                if (++guard > Steps.size() * 2 + 4)
                {
                    break;
                }
            }
        }

        /// <summary>当前步骤下标（空故事板为 0）。</summary>
        [[nodiscard]] SizeType CurrentStepIndex() const noexcept { return currentStep; }

        /// <summary>当前步骤进度（0..1）。</summary>
        [[nodiscard]] float Progress() const noexcept
        {
            if (Steps.empty())
            {
                return 1.0f;
            }
            const double duration = Steps[currentStep].Duration;
            if (duration <= 0.0)
            {
                return 1.0f;
            }
            double ratio = elapsed / duration;
            if (ratio < 0.0) { ratio = 0.0; }
            if (ratio > 1.0) { ratio = 1.0; }
            return static_cast<float>(ratio);
        }

        /// <summary>是否全部完成（循环模式永不完成）。</summary>
        [[nodiscard]] bool Finished() const noexcept { return finished; }

        /// <summary>取样当前步骤的数值。</summary>
        /// <returns>缓动后的数值。</returns>
        [[nodiscard]] float SampleNumber() const noexcept
        {
            if (Steps.empty())
            {
                return 0.0f;
            }
            const StoryboardStep& step = Steps[currentStep];
            const float eased = EasedProgress(step);
            return step.Numbers.Sample(eased);
        }

        /// <summary>取样当前步骤的颜色。</summary>
        /// <returns>缓动后的颜色；步骤未启用颜色时返回透明。</returns>
        [[nodiscard]] Drawing::Color SampleColor() const noexcept
        {
            if (Steps.empty())
            {
                return Drawing::Color::Transparent;
            }
            const StoryboardStep& step = Steps[currentStep];
            if (!step.AnimateColor)
            {
                return Drawing::Color::Transparent;
            }
            return step.Colors.Sample(EasedProgress(step));
        }

    private:
        /// <summary>当前步骤下标。</summary>
        SizeType currentStep = 0;
        /// <summary>当前步骤已累计时间。</summary>
        double elapsed = 0.0;
        /// <summary>是否完成。</summary>
        bool finished = false;

        /// <summary>缓动后的进度。</summary>
        [[nodiscard]] float EasedProgress(const StoryboardStep& step) const noexcept
        {
            const float progress = Progress();
            return step.Easing != nullptr ? step.Easing(progress) : progress;
        }

        /// <summary>进入下一步；返回 false 表示故事板已结束。</summary>
        bool MoveNext() noexcept
        {
            if (currentStep + 1 < Steps.size())
            {
                ++currentStep;
                return true;
            }
            if (Loop && !Steps.empty())
            {
                currentStep = 0;
                return true;
            }
            finished = true;
            return false;
        }
    };

    /// <summary>自动往返的补间。</summary>
    class YoyoTransition final
    {
    public:
        /// <summary>补间。</summary>
        FloatTween Tween;
        /// <summary>单程时长（秒）。</summary>
        double Duration = 0.5;
        /// <summary>是否从终点方向开始。</summary>
        bool StartReversed = false;

        /// <summary>重置。</summary>
        void Reset() noexcept
        {
            elapsed = 0.0;
        }

        /// <summary>推进时间（在 2×Duration 处回绕）。</summary>
        /// <param name="deltaSeconds">增量（秒，负值按 0）。</param>
        void Advance(double deltaSeconds) noexcept
        {
            if (deltaSeconds <= 0.0 || Duration <= 0.0)
            {
                return;
            }
            elapsed += deltaSeconds;
            const double period = Duration * 2.0;
            while (elapsed >= period)
            {
                elapsed -= period;
            }
        }

        /// <summary>三角波进度（0..1，自动往返）。</summary>
        [[nodiscard]] float Progress() const noexcept
        {
            if (Duration <= 0.0)
            {
                return 1.0f;
            }
            double ratio = elapsed / Duration;
            if (ratio > 1.0)
            {
                ratio = 2.0 - ratio;
            }
            if (ratio < 0.0) { ratio = 0.0; }
            if (ratio > 1.0) { ratio = 1.0; }
            const float progress = static_cast<float>(ratio);
            return StartReversed ? 1.0f - progress : progress;
        }

        /// <summary>取样补间。</summary>
        /// <returns>往返插值结果。</returns>
        [[nodiscard]] float Sample() const noexcept
        {
            return Tween.Sample(Progress());
        }

    private:
        /// <summary>累计时间。</summary>
        double elapsed = 0.0;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_TRANSITIONS_H
