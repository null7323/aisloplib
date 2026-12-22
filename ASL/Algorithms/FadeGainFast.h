// ASL/Algorithms/FadeGainFast.h
// 就地淡入淡出
#ifndef ASL_ALGORITHMS_FADEGAINFAST_H
#define ASL_ALGORITHMS_FADEGAINFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>对缓冲区间施加线性增益斜坡。</summary>
    /// <remarks>
    /// 增益按区间内相对位置线性推进：首个样本取起始增益、末个样本取终止增益，
    /// 中间等距分布。区间为空或长度不足 2 时直接回填端点增益，不再做除法。
    /// </remarks>
    class FadeGainFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FadeGainFast() = delete;
        /// <summary>就地淡入（增益 0 → 1）。</summary>
        /// <param name="buffer">样本缓冲。</param>
        /// <param name="count">样本数。</param>
        /// <returns>被改写的样本数。</returns>
        static SizeType FadeIn(Float32* buffer, SizeType count) noexcept
        {
            return ApplyGainRamp(buffer, 0, count, 0.0f, 1.0f);
        }
        /// <summary>就地淡出（增益 1 → 0）。</summary>
        /// <param name="buffer">样本缓冲。</param>
        /// <param name="count">样本数。</param>
        /// <returns>被改写的样本数。</returns>
        static SizeType FadeOut(Float32* buffer, SizeType count) noexcept
        {
            return ApplyGainRamp(buffer, 0, count, 1.0f, 0.0f);
        }
        /// <summary>在 [begin, end) 区间内施加线性增益斜坡。</summary>
        /// <param name="buffer">样本缓冲。</param>
        /// <param name="begin">起始下标。</param>
        /// <param name="end">结束下标（不含）。</param>
        /// <param name="startGain">区间首个样本的增益。</param>
        /// <param name="endGain">区间末个样本的增益。</param>
        /// <returns>被改写的样本数。</returns>
        static SizeType ApplyGainRamp(Float32* buffer, SizeType begin, SizeType end,
                                      Float32 startGain, Float32 endGain) noexcept
        {
            if (buffer == nullptr || end <= begin) { return 0; }
            const SizeType span = end - begin;
            if (span == 1)
            {
                buffer[begin] = buffer[begin] * startGain;
                return 1;
            }
            const Float32 step = (endGain - startGain) / static_cast<Float32>(span - 1);
            for (SizeType index = 0; index < span; ++index)
            {
                const Float32 gain = startGain + step * static_cast<Float32>(index);
                buffer[begin + index] = buffer[begin + index] * gain;
            }
            return span;
        }
    };
}
#endif  // ASL_ALGORITHMS_FADEGAINFAST_H
