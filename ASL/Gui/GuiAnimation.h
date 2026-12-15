#pragma once
#ifndef ASL_GUI_ANIMATION_H
#define ASL_GUI_ANIMATION_H

// ============================================================================
//  ASL/Gui/GuiAnimation.h
//  WPF 风格缓动与补间工具（无定时器依赖）
//
//  背景
//  --------------------------------------------------------------------------
//  软件渲染不内置帧循环，动画由调用方按固定 dt 推进：
//    * GuiEasing    —— 线性、三次进出、回弹等缓动函数；
//    * ColorTween   —— 两个颜色之间按进度插值（ARGB 四通道）；
//    * FloatTween   —— 两个浮点数之间插值；
//    * AnimationClock —— 时长、循环、推进与进度查询。
//  这些类型不持有元素，也不修改元素；调用方把 Sample 结果写回样式字段后
//  重新 Render，即可得到与 WPF 动画相近的效果。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 进度一律钳制到 0..1；缓动函数允许在端点外过冲（如回弹）；
//  * AnimationClock 时长为 0 时立即完成；循环模式进度在 [0,1) 内回绕；
//  * 颜色插值按 0..255 四舍五入，不做 gamma 校正。
// ============================================================================

// 仅依赖颜色类型：本头不接触控件树，独立包含时无需引入整个 Gui.h，
// 也避免 GuiTransitions.h 先于本头展开时出现定义顺序问题。
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Drawing/Color.h"

#include <cmath>

namespace ASL::Gui
{
    /// <summary>缓动函数指针。</summary>
    using GuiEasing = float (*)(float);

    /// <summary>线性。</summary>
    inline float EaseLinear(float t) noexcept
    {
        return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    }

    /// <summary>三次缓入。</summary>
    inline float EaseInCubic(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        return clamped * clamped * clamped;
    }

    /// <summary>三次缓出。</summary>
    inline float EaseOutCubic(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        const float inverse = 1.0f - clamped;
        return 1.0f - inverse * inverse * inverse;
    }

    /// <summary>三次缓入缓出。</summary>
    inline float EaseInOutCubic(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        if (clamped < 0.5f)
        {
            return 4.0f * clamped * clamped * clamped;
        }
        const float inverse = -2.0f * clamped + 2.0f;
        return 1.0f - inverse * inverse * inverse / 2.0f;
    }

    /// <summary>回弹缓出（允许略微过冲）。</summary>
    inline float EaseOutBack(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        constexpr float c1 = 1.70158f;
        constexpr float c3 = c1 + 1.0f;
        const float inverse = clamped - 1.0f;
        return 1.0f + c3 * inverse * inverse * inverse
               + c1 * inverse * inverse;
    }

    /// <summary>二次缓入。</summary>
    inline float EaseInQuad(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        return clamped * clamped;
    }

    /// <summary>二次缓出。</summary>
    inline float EaseOutQuad(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        const float inverse = 1.0f - clamped;
        return 1.0f - inverse * inverse;
    }

    /// <summary>二次缓入缓出。</summary>
    inline float EaseInOutQuad(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        if (clamped < 0.5f)
        {
            return 2.0f * clamped * clamped;
        }
        const float inverse = -2.0f * clamped + 2.0f;
        return 1.0f - inverse * inverse / 2.0f;
    }

    /// <summary>正弦缓入。</summary>
    inline float EaseInSine(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        return 1.0f - std::cos(clamped * 1.57079632679f);
    }

    /// <summary>正弦缓出。</summary>
    inline float EaseOutSine(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        return std::sin(clamped * 1.57079632679f);
    }

    /// <summary>正弦缓入缓出。</summary>
    inline float EaseInOutSine(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        return -(std::cos(3.14159265359f * clamped) - 1.0f) / 2.0f;
    }

    /// <summary>指数缓入。</summary>
    inline float EaseInExpo(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        return clamped <= 0.0f ? 0.0f : std::pow(2.0f, 10.0f * clamped - 10.0f);
    }

    /// <summary>指数缓出。</summary>
    inline float EaseOutExpo(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        return clamped >= 1.0f ? 1.0f : 1.0f - std::pow(2.0f, -10.0f * clamped);
    }

    /// <summary>指数缓入缓出。</summary>
    inline float EaseInOutExpo(float t) noexcept
    {
        const float clamped = EaseLinear(t);
        if (clamped <= 0.0f) { return 0.0f; }
        if (clamped >= 1.0f) { return 1.0f; }
        if (clamped < 0.5f)
        {
            return std::pow(2.0f, 20.0f * clamped - 10.0f) / 2.0f;
        }
        return (2.0f - std::pow(2.0f, -20.0f * clamped + 10.0f)) / 2.0f;
    }

    /// <summary>弹跳缓出。</summary>
    inline float EaseOutBounce(float t) noexcept
    {
        const float x = EaseLinear(t);
        constexpr float n1 = 7.5625f;
        constexpr float d1 = 2.75f;
        if (x < 1.0f / d1)
        {
            return n1 * x * x;
        }
        if (x < 2.0f / d1)
        {
            const float y = x - 1.5f / d1;
            return n1 * y * y + 0.75f;
        }
        if (x < 2.5f / d1)
        {
            const float y = x - 2.25f / d1;
            return n1 * y * y + 0.9375f;
        }
        const float y = x - 2.625f / d1;
        return n1 * y * y + 0.984375f;
    }

    /// <summary>弹跳缓入。</summary>
    inline float EaseInBounce(float t) noexcept
    {
        return 1.0f - EaseOutBounce(1.0f - EaseLinear(t));
    }

    /// <summary>弹性缓出。</summary>
    inline float EaseOutElastic(float t) noexcept
    {
        const float x = EaseLinear(t);
        if (x <= 0.0f) { return 0.0f; }
        if (x >= 1.0f) { return 1.0f; }
        constexpr float c4 = 2.09439510239f;   // 2π/3
        return std::pow(2.0f, -10.0f * x) * std::sin((x * 10.0f - 0.75f) * c4) + 1.0f;
    }

    /// <summary>弹性缓入。</summary>
    inline float EaseInElastic(float t) noexcept
    {
        return 1.0f - EaseOutElastic(1.0f - EaseLinear(t));
    }

    /// <summary>回弹缓入缓出。</summary>
    inline float EaseInOutBack(float t) noexcept
    {
        const float x = EaseLinear(t);
        constexpr float c1 = 1.70158f;
        constexpr float c2 = c1 * 1.525f;
        if (x < 0.5f)
        {
            const float y = 2.0f * x;
            return (y * y * ((c2 + 1.0f) * y - c2)) / 2.0f;
        }
        const float y = 2.0f * x - 2.0f;
        return (y * y * ((c2 + 1.0f) * y + c2) + 2.0f) / 2.0f;
    }

    /// <summary>颜色补间。</summary>
    struct ColorTween final
    {
        /// <summary>起始色。</summary>
        Drawing::Color From = Drawing::Color::Transparent;
        /// <summary>结束色。</summary>
        Drawing::Color To = Drawing::Color::Transparent;

        /// <summary>按进度取样（0..1，自动钳制）。</summary>
        /// <param name="progress">进度。</param>
        /// <returns>插值颜色。</returns>
        [[nodiscard]] Drawing::Color Sample(float progress) const noexcept
        {
            float t = progress < 0.0f ? 0.0f : (progress > 1.0f ? 1.0f : progress);
            const auto mix = [t](UInt8 a, UInt8 b) -> UInt8
            {
                return static_cast<UInt8>(
                    static_cast<float>(a)
                    + (static_cast<float>(b) - static_cast<float>(a)) * t
                    + 0.5f);
            };
            return Drawing::Color::FromArgb(mix(From.A, To.A),
                                            mix(From.R, To.R),
                                            mix(From.G, To.G),
                                            mix(From.B, To.B));
        }
    };

    /// <summary>浮点补间。</summary>
    struct FloatTween final
    {
        /// <summary>起始值。</summary>
        float From = 0.0f;
        /// <summary>结束值。</summary>
        float To = 0.0f;

        /// <summary>按进度取样（0..1，自动钳制）。</summary>
        /// <param name="progress">进度。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] float Sample(float progress) const noexcept
        {
            const float t = progress < 0.0f ? 0.0f
                                            : (progress > 1.0f ? 1.0f
                                                               : progress);
            return From + (To - From) * t;
        }
    };

    /// <summary>浮点关键帧。</summary>
    struct FloatKeyFrame final
    {
        /// <summary>时间点（0..1）。</summary>
        float Time = 0.0f;
        /// <summary>该时间点的值。</summary>
        float Value = 0.0f;
        /// <summary>从上一帧到本帧的缓动。</summary>
        GuiEasing Easing = EaseLinear;
    };

    /// <summary>颜色关键帧。</summary>
    struct ColorKeyFrame final
    {
        /// <summary>时间点（0..1）。</summary>
        float Time = 0.0f;
        /// <summary>该时间点的颜色。</summary>
        Drawing::Color Value = Drawing::Color::Transparent;
        /// <summary>从上一帧到本帧的缓动。</summary>
        GuiEasing Easing = EaseLinear;
    };

    /// <summary>浮点关键帧轨道（WPF DoubleAnimationUsingKeyFrames 的简化版）。</summary>
    class FloatKeyFrameTrack final
    {
    public:
        /// <summary>关键帧（按时间升序）。</summary>
        Collections::List<FloatKeyFrame> Frames;

        /// <summary>插入关键帧并保持时间升序（同一时间后插入者排在后面）。</summary>
        /// <param name="time">时间点（负值按 0）。</param>
        /// <param name="value">值。</param>
        /// <param name="easing">进入本帧的缓动。</param>
        void AddFrame(float time, float value, GuiEasing easing = EaseLinear)
        {
            FloatKeyFrame frame;
            frame.Time = time < 0.0f ? 0.0f : time;
            frame.Value = value;
            frame.Easing = easing != nullptr ? easing : EaseLinear;
            SizeType index = 0;
            while (index < Frames.Count() && Frames[index].Time <= frame.Time)
            {
                ++index;
            }
            Frames.Insert(static_cast<Int32>(index), frame);
        }

        /// <summary>清空关键帧。</summary>
        void Clear() noexcept { Frames.Clear(); }

        /// <summary>关键帧数量。</summary>
        [[nodiscard]] SizeType FrameCount() const noexcept { return Frames.Count(); }

        /// <summary>按进度取样；无帧时返回 0，两端之外取端点值。</summary>
        /// <param name="progress">进度。</param>
        /// <returns>插值结果。</returns>
        [[nodiscard]] float Sample(float progress) const noexcept
        {
            if (Frames.IsEmpty()) { return 0.0f; }
            const float t = progress < 0.0f ? 0.0f : (progress > 1.0f ? 1.0f : progress);
            if (t <= Frames[0].Time) { return Frames[0].Value; }
            const SizeType last = Frames.Count() - 1;
            if (t >= Frames[last].Time) { return Frames[last].Value; }
            for (SizeType index = 0; index < last; ++index)
            {
                const FloatKeyFrame& from = Frames[index];
                const FloatKeyFrame& to = Frames[index + 1];
                if (t < from.Time || t > to.Time) { continue; }
                const float span = to.Time - from.Time;
                if (span <= 0.0f) { return to.Value; }
                const float local = (t - from.Time) / span;
                const float eased = to.Easing != nullptr ? to.Easing(local) : local;
                return from.Value + (to.Value - from.Value) * eased;
            }
            return Frames[last].Value;
        }
    };

    /// <summary>颜色关键帧轨道。</summary>
    class ColorKeyFrameTrack final
    {
    public:
        /// <summary>关键帧（按时间升序）。</summary>
        Collections::List<ColorKeyFrame> Frames;

        /// <summary>插入关键帧并保持时间升序。</summary>
        /// <param name="time">时间点（负值按 0）。</param>
        /// <param name="value">颜色。</param>
        /// <param name="easing">进入本帧的缓动。</param>
        void AddFrame(float time, const Drawing::Color& value,
                      GuiEasing easing = EaseLinear)
        {
            ColorKeyFrame frame;
            frame.Time = time < 0.0f ? 0.0f : time;
            frame.Value = value;
            frame.Easing = easing != nullptr ? easing : EaseLinear;
            SizeType index = 0;
            while (index < Frames.Count() && Frames[index].Time <= frame.Time)
            {
                ++index;
            }
            Frames.Insert(static_cast<Int32>(index), frame);
        }

        /// <summary>清空关键帧。</summary>
        void Clear() noexcept { Frames.Clear(); }

        /// <summary>关键帧数量。</summary>
        [[nodiscard]] SizeType FrameCount() const noexcept { return Frames.Count(); }

        /// <summary>按进度取样；无帧时返回透明。</summary>
        /// <param name="progress">进度。</param>
        /// <returns>插值颜色。</returns>
        [[nodiscard]] Drawing::Color Sample(float progress) const noexcept
        {
            if (Frames.IsEmpty()) { return Drawing::Color::Transparent; }
            const float t = progress < 0.0f ? 0.0f : (progress > 1.0f ? 1.0f : progress);
            if (t <= Frames[0].Time) { return Frames[0].Value; }
            const SizeType last = Frames.Count() - 1;
            if (t >= Frames[last].Time) { return Frames[last].Value; }
            for (SizeType index = 0; index < last; ++index)
            {
                const ColorKeyFrame& from = Frames[index];
                const ColorKeyFrame& to = Frames[index + 1];
                if (t < from.Time || t > to.Time) { continue; }
                const float span = to.Time - from.Time;
                if (span <= 0.0f) { return to.Value; }
                const float local = (t - from.Time) / span;
                const float eased = to.Easing != nullptr ? to.Easing(local) : local;
                ColorTween tween;
                tween.From = from.Value;
                tween.To = to.Value;
                return tween.Sample(eased);
            }
            return Frames[last].Value;
        }
    };

    /// <summary>动画时钟。</summary>
    class AnimationClock final
    {
    public:
        /// <summary>时长（秒）。</summary>
        double Duration = 0.25;
        /// <summary>是否循环。</summary>
        bool Loop = false;
        /// <summary>自动反向：一次时长内进度先 0→1 再 1→0（对应 WPF AutoReverse）。</summary>
        bool AutoReverse = false;
        /// <summary>循环次数上限；≤0 表示无限（仅 Loop=true 时有效）。</summary>
        Int32 LoopCount = 0;

        /// <summary>构造。</summary>
        /// <param name="duration">时长（秒）。</param>
        /// <param name="loop">是否循环。</param>
        explicit AnimationClock(double duration = 0.25,
                                bool loop = false) noexcept
            : Duration(duration < 0.0 ? 0.0 : duration)
            , Loop(loop)
        {}

        /// <summary>重置到 0。</summary>
        void Reset() noexcept
        {
            elapsed = 0.0;
            completedLoops = 0;
            finished = false;
        }

        /// <summary>推进时间。</summary>
        /// <param name="deltaSeconds">增量（秒，负值按 0）。</param>
        void Advance(double deltaSeconds) noexcept
        {
            if (deltaSeconds <= 0.0 || Finished())
            {
                return;
            }
            elapsed += deltaSeconds;
            if (Duration <= 0.0)
            {
                elapsed = 0.0;
                finished = true;
                return;
            }
            if (!Loop)
            {
                if (elapsed >= Duration)
                {
                    elapsed = Duration;
                    finished = true;
                }
                return;
            }
            while (elapsed >= Duration)
            {
                elapsed -= Duration;
                ++completedLoops;
                if (LoopCount > 0 && completedLoops >= LoopCount)
                {
                    elapsed = Duration;
                    finished = true;
                    return;
                }
            }
        }

        /// <summary>当前进度（0..1；AutoReverse 时先正向再反向）。</summary>
        [[nodiscard]] float Progress() const noexcept
        {
            if (Duration <= 0.0)
            {
                return 1.0f;
            }
            float linear = static_cast<float>(elapsed / Duration);
            if (AutoReverse)
            {
                linear = linear <= 0.5f ? linear * 2.0f : (1.0f - linear) * 2.0f;
            }
            return linear < 0.0f ? 0.0f : (linear > 1.0f ? 1.0f : linear);
        }

        /// <summary>是否已结束（循环模式只有达到 LoopCount 才结束）。</summary>
        [[nodiscard]] bool Finished() const noexcept
        {
            if (finished || Duration <= 0.0) { return true; }
            return Loop && LoopCount > 0 && completedLoops >= LoopCount;
        }

        /// <summary>用缓动函数取样进度。</summary>
        /// <param name="easing">缓动函数。</param>
        /// <returns>缓动后的进度。</returns>
        [[nodiscard]] float Sample(GuiEasing easing) const noexcept
        {
            return easing != nullptr ? easing(Progress()) : Progress();
        }

    private:
        /// <summary>已累计时间。</summary>
        double elapsed = 0.0;
        /// <summary>已完成的循环次数（LoopCount 判定用）。</summary>
        Int32 completedLoops = 0;
        /// <summary>非循环模式是否已完成。</summary>
        bool finished = false;
    };
}  // namespace ASL::Gui

#endif  // ASL_GUI_ANIMATION_H
