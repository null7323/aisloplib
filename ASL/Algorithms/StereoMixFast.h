// ASL/Algorithms/StereoMixFast.h
// 立体声下混单声道
#ifndef ASL_ALGORITHMS_STEREOMIXFAST_H
#define ASL_ALGORITHMS_STEREOMIXFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把左右声道按权重合成单声道。</summary>
    /// <remarks>
    /// 交织数据按 L, R, L, R 排列，每次跨两步读取，因此一次遍历即可
    /// 完成整个缓冲区的下混；等权混合用 0.5 而不是右移，避免定点化误差。
    /// </remarks>
    class StereoMixFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StereoMixFast() = delete;
        /// <summary>按权重混合一对样本。</summary>
        /// <param name="left">左声道样本。</param>
        /// <param name="right">右声道样本。</param>
        /// <param name="leftGain">左声道权重。</param>
        /// <param name="rightGain">右声道权重。</param>
        /// <returns>混合后的单声道样本。</returns>
        [[nodiscard]] static Float32 Mix(Float32 left, Float32 right, Float32 leftGain,
                                         Float32 rightGain) noexcept
        {
            return left * leftGain + right * rightGain;
        }
        /// <summary>把交织立体声缓冲下混为单声道。</summary>
        /// <param name="destination">目标单声道缓冲，长度不小于 frames。</param>
        /// <param name="interleaved">交织立体声缓冲，长度为 frames * 2。</param>
        /// <param name="frames">采样帧数。</param>
        /// <param name="leftGain">左声道权重。</param>
        /// <param name="rightGain">右声道权重。</param>
        /// <returns>写入的帧数。</returns>
        static SizeType MixInterleaved(Float32* destination, const Float32* interleaved,
                                       SizeType frames, Float32 leftGain,
                                       Float32 rightGain) noexcept
        {
            if (destination == nullptr || interleaved == nullptr) { return 0; }
            for (SizeType index = 0; index < frames; ++index)
            {
                destination[index] = Mix(interleaved[index * 2], interleaved[index * 2 + 1],
                                         leftGain, rightGain);
            }
            return frames;
        }
        /// <summary>求等权下混后的峰值绝对值。</summary>
        /// <param name="interleaved">交织立体声缓冲，长度为 frames * 2。</param>
        /// <param name="frames">采样帧数。</param>
        /// <returns>混合结果绝对值的最大值；无数据返回 0。</returns>
        [[nodiscard]] static Float32 PeakMix(const Float32* interleaved, SizeType frames) noexcept
        {
            if (interleaved == nullptr) { return 0.0f; }
            Float32 peak = 0.0f;
            for (SizeType index = 0; index < frames; ++index)
            {
                const Float32 mixed = Mix(interleaved[index * 2], interleaved[index * 2 + 1],
                                          0.5f, 0.5f);
                const Float32 magnitude = mixed < 0.0f ? -mixed : mixed;
                if (magnitude > peak) { peak = magnitude; }
            }
            return peak;
        }
    };
}
#endif  // ASL_ALGORITHMS_STEREOMIXFAST_H
