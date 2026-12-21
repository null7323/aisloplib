// ============================================================================
//  ASL/Algorithms/SubsetSumBits.h
//  子集和可达性：UInt64 位图移位 DP（调用方提供工作区）
// ============================================================================
#ifndef ASL_ALGORITHMS_SUBSETSUMBITS_H
#define ASL_ALGORITHMS_SUBSETSUMBITS_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>子集和位图 DP。</summary>
    class SubsetSumBits final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SubsetSumBits() = delete;

        /// <summary>返回覆盖 0..target 所需的 UInt64 字数。</summary>
        /// <param name="target">目标和。</param>
        /// <returns>字数（至少 1）。</returns>
        [[nodiscard]] static SizeType RequiredWords(SizeType target) noexcept
        {
            return target / 64 + 1;
        }

        /// <summary>计算可达子集和位图。</summary>
        /// <param name="values">物品重量数组。</param>
        /// <param name="count">物品个数。</param>
        /// <param name="target">目标和。</param>
        /// <param name="bits">工作区，长度至少 RequiredWords(target)。</param>
        static void Compute(const UInt32* values, SizeType count, SizeType target,
                            UInt64* bits) noexcept
        {
            if (bits == nullptr) { return; }
            const SizeType words = RequiredWords(target);
            for (SizeType word = 0; word < words; ++word) { bits[word] = 0; }
            bits[0] = 1;
            if (values == nullptr) { return; }
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt64 value = values[index];
                if (value > target) { continue; }
                const SizeType wordShift = static_cast<SizeType>(value / 64u);
                const UInt32 bitShift = static_cast<UInt32>(value % 64u);
                for (SizeType word = words; word > 0; --word)
                {
                    const SizeType destination = word - 1;
                    if (destination < wordShift) { continue; }
                    UInt64 shifted = bits[destination - wordShift] << bitShift;
                    if (bitShift != 0 && destination > wordShift)
                    {
                        shifted |= bits[destination - wordShift - 1] >> (64u - bitShift);
                    }
                    bits[destination] |= shifted;
                }
            }
        }

        /// <summary>判断子集和位图中目标是否可达。</summary>
        /// <param name="bits">已计算的位图。</param>
        /// <param name="target">目标和。</param>
        /// <returns>可达返回 true。</returns>
        [[nodiscard]] static bool IsReachable(const UInt64* bits, SizeType target) noexcept
        {
            if (bits == nullptr) { return false; }
            return ((bits[target / 64] >> (target % 64)) & 1ull) != 0;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_SUBSETSUMBITS_H
