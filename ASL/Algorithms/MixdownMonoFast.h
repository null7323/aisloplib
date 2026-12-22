// ASL/Algorithms/MixdownMonoFast.h
// 多声道混合为单声道
#ifndef ASL_ALGORITHMS_MIXDOWNMONOFAST_H
#define ASL_ALGORITHMS_MIXDOWNMONOFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把交织的多声道数据混合成单声道。</summary>
    /// <remarks>
    /// 等权版本对每帧求算术平均，因此不会因为声道数增加而爆电平；
    /// 加权版本直接累加 weights[c] * sample，权重和为 1 时同样不会放大，
    /// 权重由调用方保证长度不少于 channelCount。
    /// </remarks>
    class MixdownMonoFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MixdownMonoFast() = delete;
        /// <summary>等权混合。</summary>
        /// <param name="destination">目标数组，长度不小于 frameCount。</param>
        /// <param name="sources">交织源数据。</param>
        /// <param name="frameCount">帧数。</param>
        /// <param name="channelCount">声道数，0 表示无效。</param>
        /// <returns>写入的帧数。</returns>
        static SizeType Mix(Float32* destination, const Float32* sources, SizeType frameCount,
                            SizeType channelCount) noexcept
        {
            if (destination == nullptr || sources == nullptr || channelCount == 0) { return 0; }
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                Float64 sum = 0.0;
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    sum += sources[frame * channelCount + channel];
                }
                destination[frame] = static_cast<Float32>(sum /
                                                          static_cast<Float64>(channelCount));
            }
            return frameCount;
        }
        /// <summary>按权重混合。</summary>
        /// <param name="destination">目标数组，长度不小于 frameCount。</param>
        /// <param name="sources">交织源数据。</param>
        /// <param name="frameCount">帧数。</param>
        /// <param name="channelCount">声道数。</param>
        /// <param name="weights">每声道权重，长度不小于 channelCount。</param>
        /// <returns>写入的帧数。</returns>
        static SizeType MixWeighted(Float32* destination, const Float32* sources,
                                    SizeType frameCount, SizeType channelCount,
                                    const Float32* weights) noexcept
        {
            if (destination == nullptr || sources == nullptr || weights == nullptr ||
                channelCount == 0)
            {
                return 0;
            }
            for (SizeType frame = 0; frame < frameCount; ++frame)
            {
                Float64 sum = 0.0;
                for (SizeType channel = 0; channel < channelCount; ++channel)
                {
                    sum += static_cast<Float64>(weights[channel]) *
                           sources[frame * channelCount + channel];
                }
                destination[frame] = static_cast<Float32>(sum);
            }
            return frameCount;
        }
        /// <summary>求峰值的绝对值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对值；空输入返回 0。</returns>
        [[nodiscard]] static Float32 Peak(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0.0f; }
            Float32 largest = 0.0f;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 magnitude = values[index] < 0.0f ? -values[index] : values[index];
                if (magnitude > largest) { largest = magnitude; }
            }
            return largest;
        }
    };
}
#endif  // ASL_ALGORITHMS_MIXDOWNMONOFAST_H
