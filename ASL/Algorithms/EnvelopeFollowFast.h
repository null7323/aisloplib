// ASL/Algorithms/EnvelopeFollowFast.h
// 包络跟随
#ifndef ASL_ALGORITHMS_ENVELOPEFOLLOWFAST_H
#define ASL_ALGORITHMS_ENVELOPEFOLLOWFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>单极点包络跟随器与增益应用。</summary>
    /// <remarks>
    /// 上升用 attack 系数、下降用 release 系数，两者都被夹到 [0, 1]，
    /// 系数为 1 表示立即跟上，接近 0 表示缓慢跟随；
    /// 逐样本递推，因此块大小变化不会改变包络形状。
    /// </remarks>
    class EnvelopeFollowFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EnvelopeFollowFast() = delete;
        /// <summary>逐样本递推包络。</summary>
        /// <param name="values">输入样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="attack">上升系数，取值 0..1。</param>
        /// <param name="release">下降系数，取值 0..1。</param>
        /// <param name="envelope">输出包络数组，长度不小于 count。</param>
        /// <returns>写入的样本个数；任一指针为空返回 0。</returns>
        static SizeType AttackRelease(const Float32* values, SizeType count, Float32 attack,
                                      Float32 release, Float32* envelope) noexcept
        {
            if (values == nullptr || envelope == nullptr) { return 0; }
            const Float32 up = Clamp01(attack);
            const Float32 down = Clamp01(release);
            Float32 current = 0.0f;
            for (SizeType index = 0; index < count; ++index)
            {
                const Float32 magnitude = values[index] < 0.0f ? -values[index] : values[index];
                const Float32 coefficient = magnitude >= current ? up : down;
                current += coefficient * (magnitude - current);
                envelope[index] = current;
            }
            return count;
        }
        /// <summary>按窗口取块内峰值包络。</summary>
        /// <param name="values">输入样本数组。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="window">窗口长度，0 视为 1。</param>
        /// <param name="envelope">输出包络数组，长度不小于 count。</param>
        /// <returns>写入的样本个数；任一指针为空返回 0。</returns>
        static SizeType PeakEnvelope(const Float32* values, SizeType count, SizeType window,
                                     Float32* envelope) noexcept
        {
            if (values == nullptr || envelope == nullptr) { return 0; }
            const SizeType span = window == 0 ? 1 : window;
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType begin = index - index % span;
                const SizeType end = begin + span < count ? begin + span : count;
                Float32 peak = 0.0f;
                for (SizeType probe = begin; probe < end; ++probe)
                {
                    const Float32 magnitude = values[probe] < 0.0f ? -values[probe] : values[probe];
                    if (magnitude > peak) { peak = magnitude; }
                }
                envelope[index] = peak;
            }
            return count;
        }
        /// <summary>逐样本乘以同长度的增益数组。</summary>
        /// <param name="values">样本数组，原地改写。</param>
        /// <param name="count">样本个数。</param>
        /// <param name="gain">增益数组，长度不小于 count。</param>
        /// <returns>被改写的样本个数；任一指针为空返回 0。</returns>
        static SizeType ApplyGain(Float32* values, SizeType count, const Float32* gain) noexcept
        {
            if (values == nullptr || gain == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] *= gain[index];
            }
            return count;
        }
    private:
        static Float32 Clamp01(Float32 value) noexcept
        {
            if (value < 0.0f) { return 0.0f; }
            return value > 1.0f ? 1.0f : value;
        }
    };
}
#endif  // ASL_ALGORITHMS_ENVELOPEFOLLOWFAST_H
