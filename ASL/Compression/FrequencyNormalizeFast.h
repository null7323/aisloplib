// ============================================================================
//  ASL/Compression/FrequencyNormalizeFast.h
//  频率表归一化：保持零符号与最小频次 1，按占比/余数缩放到目标总和
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  算术编码、rANS 与 Huffman 构树前必须把原始计数缩放到有限总和（如
//  4096 或 32768），同时保证出现过的符号至少分配 1，否则编码器会把
//  小概率符号当作永不出现。本文件按最大余数法分配整数份额，零计数
//  保持为零，并在总和非零符号数无法满足时显式失败不修改输出。
// ============================================================================
#ifndef ASL_COMPRESSION_FREQUENCYNORMALIZEFAST_H
#define ASL_COMPRESSION_FREQUENCYNORMALIZEFAST_H

#include "../Core/Types.h"

namespace ASL::Compression
{
    /// <summary>符号频次表归一化与校验工具。</summary>
    class FrequencyNormalizeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FrequencyNormalizeFast() = delete;

        /// <summary>计算频次表总和。</summary>
        /// <param name="counts">频次数组。</param>
        /// <param name="alphabet">符号个数。</param>
        /// <returns>总和；空指针返回 0。</returns>
        [[nodiscard]] static UInt64 Total(const UInt32* counts,
                                            SizeType alphabet) noexcept
        {
            if (counts == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < alphabet; ++i) { total += counts[i]; }
            return total;
        }

        /// <summary>统计频次非零的符号个数。</summary>
        /// <param name="counts">频次数组。</param>
        /// <param name="alphabet">符号个数。</param>
        /// <returns>非零频次个数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType NonZeroCount(const UInt32* counts,
                                                     SizeType alphabet) noexcept
        {
            if (counts == nullptr) { return 0; }
            SizeType count = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (counts[i] != 0) { ++count; }
            }
            return count;
        }

        /// <summary>把原始频次表归一化到指定总和。</summary>
        /// <param name="counts">原始频次数组。</param>
        /// <param name="alphabet">符号个数。</param>
        /// <param name="target">目标总和，必须不小于非零符号数且大于 0。</param>
        /// <param name="output">归一化结果数组，失败时保持不变。</param>
        /// <returns>成功返回 true；参数非法或无有效频次返回 false。</returns>
        [[nodiscard]] static bool Normalize(const UInt32* counts, SizeType alphabet,
                                              UInt32 target, UInt32* output) noexcept
        {
            if (counts == nullptr || output == nullptr || alphabet == 0 ||
                target == 0)
            {
                return false;
            }
            const SizeType nonZero = NonZeroCount(counts, alphabet);
            const UInt64 total = Total(counts, alphabet);
            if (nonZero == 0 || total == 0 || target < nonZero) { return false; }
            UInt64 sum = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (counts[i] == 0)
                {
                    output[i] = 0;
                    continue;
                }
                UInt64 scaled = (static_cast<UInt64>(counts[i]) * target) / total;
                if (scaled == 0) { scaled = 1; }
                output[i] = static_cast<UInt32>(scaled);
                sum += scaled;
            }
            while (sum < target)
            {
                SizeType best = 0;
                UInt64 bestRemainder = 0;
                bool found = false;
                for (SizeType i = 0; i < alphabet; ++i)
                {
                    if (counts[i] == 0) { continue; }
                    const UInt64 remainder =
                        (static_cast<UInt64>(counts[i]) * target) % total;
                    if (!found || remainder > bestRemainder)
                    {
                        found = true;
                        best = i;
                        bestRemainder = remainder;
                    }
                }
                ++output[best];
                ++sum;
            }
            while (sum > target)
            {
                SizeType best = alphabet;
                UInt32 bestValue = 0;
                for (SizeType i = 0; i < alphabet; ++i)
                {
                    if (counts[i] == 0 || output[i] <= 1) { continue; }
                    if (best == alphabet || output[i] > bestValue)
                    {
                        best = i;
                        bestValue = output[i];
                    }
                }
                if (best == alphabet) { return false; }
                --output[best];
                --sum;
            }
            return true;
        }

        /// <summary>校验归一化结果的总和与零符号约束。</summary>
        /// <param name="counts">原始频次数组。</param>
        /// <param name="normalized">归一化结果数组。</param>
        /// <param name="alphabet">符号个数。</param>
        /// <param name="target">期望目标总和。</param>
        /// <returns>总和等于 target、零保持为零、非零不小于 1 时返回 true。</returns>
        [[nodiscard]] static bool Verify(const UInt32* counts,
                                           const UInt32* normalized,
                                           SizeType alphabet,
                                           UInt32 target) noexcept
        {
            if (counts == nullptr || normalized == nullptr) { return false; }
            UInt64 sum = 0;
            for (SizeType i = 0; i < alphabet; ++i)
            {
                if (counts[i] == 0 && normalized[i] != 0) { return false; }
                if (counts[i] != 0 && normalized[i] == 0) { return false; }
                sum += normalized[i];
            }
            return sum == target;
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_FREQUENCYNORMALIZEFAST_H
