// ASL/Algorithms/PcgNextFast.h
// PCG32 伪随机推进
#ifndef ASL_ALGORITHMS_PCGNEXTFAST_H
#define ASL_ALGORITHMS_PCGNEXTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>PCG32 伪随机数发生器（状态与增量都由调用方持有）。</summary>
    /// <remarks>
    /// 状态推进用一次 64 位乘加（LCG），输出阶段把高位异或后右移再按高位旋转，
    /// 因此低质量的低位不会直接暴露；增量为偶数时会被强制成奇数，
    /// 这是该发生器流可分辨的必要条件。
    /// </remarks>
    class PcgNextFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PcgNextFast() = delete;
        /// <summary>推进状态并输出 32 位随机数。</summary>
        /// <param name="state">64 位状态，会被改写。</param>
        /// <param name="increment">流增量，会被按奇数归一。</param>
        /// <returns>32 位随机数。</returns>
        [[nodiscard]] static UInt32 Next(UInt64& state, UInt64& increment) noexcept
        {
            state = state * 6364136223846793005ull + (increment | 1ull);
            const UInt32 shifted = static_cast<UInt32>(((state >> 18) ^ state) >> 27);
            const UInt32 rotate = static_cast<UInt32>(state >> 59);
            return static_cast<UInt32>((shifted >> rotate) | (shifted << ((32u - rotate) & 31u)));
        }
        /// <summary>生成小于指定上界的随机数。</summary>
        /// <param name="state">64 位状态，会被改写。</param>
        /// <param name="increment">流增量。</param>
        /// <param name="bound">上界（不含），为 0 时直接返回 0。</param>
        /// <returns>取值落在 [0, bound) 的随机数。</returns>
        [[nodiscard]] static UInt32 NextBounded(UInt64& state, UInt64& increment, UInt32 bound) noexcept
        {
            if (bound == 0) { return 0; }
            return static_cast<UInt32>((static_cast<UInt64>(Next(state, increment)) * bound) >> 32);
        }
        /// <summary>生成 [0, 1) 区间的单精度随机数。</summary>
        /// <param name="state">64 位状态，会被改写。</param>
        /// <param name="increment">流增量。</param>
        /// <returns>取值落在 [0, 1) 的随机数。</returns>
        [[nodiscard]] static Float32 NextFloat(UInt64& state, UInt64& increment) noexcept
        {
            return static_cast<Float32>(Next(state, increment) >> 8) * (1.0f / 16777216.0f);
        }
    };
}
#endif  // ASL_ALGORITHMS_PCGNEXTFAST_H
