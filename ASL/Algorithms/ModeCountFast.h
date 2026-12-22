// ASL/Algorithms/ModeCountFast.h
// 小范围整数众数统计（计数数组）
#ifndef ASL_ALGORITHMS_MODECOUNTFAST_H
#define ASL_ALGORITHMS_MODECOUNTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>值域受限时的众数统计。</summary>
    /// <remarks>
    /// 值域已知且较窄时，用计数数组一次遍历即可得到众数与频次，
    /// 复杂度 O(n + range)，优于排序的 O(n log n)。
    /// </remarks>
    class ModeCountFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ModeCountFast() = delete;
        /// <summary>统计众数（并列时取较小值）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minValue">值域下界（含）。</param>
        /// <param name="maxValue">值域上界（含）。</param>
        /// <param name="outCount">输出众数出现次数。</param>
        /// <param name="buckets">调用方提供的计数缓冲，长度不小于 maxValue-minValue+1。</param>
        /// <returns>众数；输入为空或值域非法时返回 minValue。</returns>
        static Int32 Mode(const Int32* values, SizeType count, Int32 minValue, Int32 maxValue,
                          SizeType& outCount, SizeType* buckets)
        {
            outCount = 0;
            if (values == nullptr || count == 0 || buckets == nullptr || maxValue < minValue)
            {
                return minValue;
            }
            const SizeType range = static_cast<SizeType>(maxValue - minValue) + 1;
            for (SizeType i = 0; i < range; ++i) { buckets[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 value = values[i];
                if (value < minValue || value > maxValue) { continue; }
                ++buckets[static_cast<SizeType>(value - minValue)];
            }
            Int32 best = minValue;
            SizeType bestCount = 0;
            for (SizeType i = 0; i < range; ++i)
            {
                if (buckets[i] > bestCount)
                {
                    bestCount = buckets[i];
                    best = minValue + static_cast<Int32>(i);
                }
            }
            outCount = bestCount;
            return best;
        }
        /// <summary>统计某个值出现的次数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType CountValue(const Int32* values, SizeType count, Int32 target)
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                total += (values[i] == target) ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计不同值的个数（要求值域受限）。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="minValue">值域下界（含）。</param>
        /// <param name="maxValue">值域上界（含）。</param>
        /// <param name="buckets">计数缓冲，长度不小于 maxValue-minValue+1。</param>
        /// <returns>不同值个数。</returns>
        static SizeType DistinctCount(const Int32* values, SizeType count, Int32 minValue,
                                      Int32 maxValue, SizeType* buckets)
        {
            if (values == nullptr || buckets == nullptr || maxValue < minValue) { return 0; }
            const SizeType range = static_cast<SizeType>(maxValue - minValue) + 1;
            for (SizeType i = 0; i < range; ++i) { buckets[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                const Int32 value = values[i];
                if (value < minValue || value > maxValue) { continue; }
                buckets[static_cast<SizeType>(value - minValue)] = 1;
            }
            SizeType distinct = 0;
            for (SizeType i = 0; i < range; ++i)
            {
                distinct += buckets[i] != 0 ? 1u : 0u;
            }
            return distinct;
        }
    };
}
#endif  // ASL_ALGORITHMS_MODECOUNTFAST_H
