// ASL/Algorithms/CountSignChanges.h
// 符号变化与过零计数
#ifndef ASL_ALGORITHMS_COUNTSIGNCHANGES_H
#define ASL_ALGORITHMS_COUNTSIGNCHANGES_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>统计符号翻转次数。</summary>
    /// <remarks>
    /// 一次线性扫描比较相邻两个元素的符号即可；零值既不属于正也不算负，
    /// 因此"跨过零"的判断要先跳过零，否则一段连续零会被算成多次翻转。
    /// 过零率是音频特征里最便宜的一个，这里顺带给出按区间长度归一化的版本。
    /// </remarks>
    class CountSignChanges final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CountSignChanges() = delete;
        /// <summary>统计相邻元素符号翻转次数（忽略零）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>翻转次数。</returns>
        [[nodiscard]] static SizeType Count(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return 0; }
            SizeType total = 0;
            Int32 previous = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 value = values[index];
                if (value == 0) { continue; }
                if (previous != 0 && ((previous > 0) != (value > 0))) { ++total; }
                previous = value;
            }
            return total;
        }
        /// <summary>统计 16 位样本的过零次数。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <returns>过零次数。</returns>
        [[nodiscard]] static SizeType CountInt16(const Int16* samples, SizeType count) noexcept
        {
            if (samples == nullptr || count < 2) { return 0; }
            SizeType total = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                const bool previousNegative = samples[index - 1] < 0;
                const bool currentNegative = samples[index] < 0;
                total += previousNegative != currentNegative ? 1u : 0u;
            }
            return total;
        }
        /// <summary>求过零率（每样本）。</summary>
        /// <param name="samples">样本数组。</param>
        /// <param name="count">样本数。</param>
        /// <returns>过零次数除以样本数。</returns>
        [[nodiscard]] static Float64 ZeroCrossingRate(const Int16* samples,
                                                      SizeType count) noexcept
        {
            if (count < 2) { return 0.0; }
            return static_cast<Float64>(CountInt16(samples, count)) /
                   static_cast<Float64>(count - 1);
        }
        /// <summary>统计相邻元素相等（无变化）的次数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>相等次数。</returns>
        [[nodiscard]] static SizeType CountEqualAdjacent(const Int32* values,
                                                         SizeType count) noexcept
        {
            if (values == nullptr || count < 2) { return 0; }
            SizeType total = 0;
            for (SizeType index = 1; index < count; ++index)
            {
                total += values[index] == values[index - 1] ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_COUNTSIGNCHANGES_H
