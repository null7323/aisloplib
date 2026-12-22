// ASL/Collections/RangeAccumulateFast.h
// 差分数组区间累加
#ifndef ASL_COLLECTIONS_RANGEACCUMULATEFAST_H
#define ASL_COLLECTIONS_RANGEACCUMULATEFAST_H
#include "../Core/Types.h"
namespace ASL::Collections
{
    /// <summary>差分数组：多区间累加后一次性还原。</summary>
    /// <remarks>
    /// 每个区间只改两个位置（起点加、终点减），最后做一次前缀和；
    /// k 个区间 + n 个元素的代价是 O(n+k)，远优于逐区间遍历的 O(nk)。
    /// </remarks>
    class RangeAccumulateFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeAccumulateFast() = delete;
        /// <summary>清空差分数组。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        static void Clear(Int64* diff, SizeType count) noexcept
        {
            if (diff == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i) { diff[i] = 0; }
        }
        /// <summary>在 [begin, end) 上加 delta。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="begin">起点（含）。</param>
        /// <param name="end">终点（不含）。</param>
        /// <param name="delta">增量。</param>
        /// <returns>修改的位置数。</returns>
        static SizeType AddRange(Int64* diff, SizeType count, SizeType begin, SizeType end,
                                 Int64 delta) noexcept
        {
            if (diff == nullptr || begin >= end || begin >= count) { return 0; }
            diff[begin] += delta;
            SizeType changes = 1;
            if (end < count)
            {
                diff[end] -= delta;
                ++changes;
            }
            return changes;
        }
        /// <summary>由差分数组还原值数组。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="values">输出值数组。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType PrefixSum(const Int64* diff, SizeType count, Int64* values) noexcept
        {
            if (diff == nullptr || values == nullptr) { return 0; }
            Int64 running = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                running += diff[i];
                values[i] = running;
            }
            return count;
        }
        /// <summary>取还原后数组的最大值。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大值；空数组返回 0。</returns>
        [[nodiscard]] static Int64 MaxValue(const Int64* diff, SizeType count) noexcept
        {
            if (diff == nullptr || count == 0) { return 0; }
            Int64 running = 0;
            Int64 best = 0;
            bool first = true;
            for (SizeType i = 0; i < count; ++i)
            {
                running += diff[i];
                if (first || running > best)
                {
                    best = running;
                    first = false;
                }
            }
            return best;
        }
        /// <summary>取还原后数组的最小值。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最小值；空数组返回 0。</returns>
        [[nodiscard]] static Int64 MinValue(const Int64* diff, SizeType count) noexcept
        {
            if (diff == nullptr || count == 0) { return 0; }
            Int64 running = 0;
            Int64 best = 0;
            bool first = true;
            for (SizeType i = 0; i < count; ++i)
            {
                running += diff[i];
                if (first || running < best)
                {
                    best = running;
                    first = false;
                }
            }
            return best;
        }
    };
}
#endif  // ASL_COLLECTIONS_RANGEACCUMULATEFAST_H
