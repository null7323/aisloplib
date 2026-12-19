// ============================================================================
//  ASL/Collections/IntervalMergeFast.h
//  半开区间归并快速路径：已排序单遍合并 + 排序合并 + 覆盖长度
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  区间调度、内存段与时间窗合并常得到 [begin, end) 区间列表。逐对检查
//  或反复插入会退化为平方；本文件单遍线性扫描已按起点排序的区间，把
//  重叠或首尾相接的区间合并（可配置是否合并相接），并跳过空区间
//  （begin >= end）。SortAndMerge 先按起点排序再合并，输出容量不足返回
//  false 且不修改输出计数。
// ============================================================================
#ifndef ASL_COLLECTIONS_INTERVALMERGEFAST_H
#define ASL_COLLECTIONS_INTERVALMERGEFAST_H

#include "../Core/Types.h"
#include "../Collections/SortFast.h"
#include "../Collections/List.h"

namespace ASL::Collections
{
    /// <summary>半开区间归并工具。</summary>
    class IntervalMergeFast final
    {
    public:
        /// <summary>半开区间 [Begin, End)，Begin &gt;= End 视为空区间并忽略。</summary>
        struct Interval
        {
            /// <summary>区间起点（含）。</summary>
            Int64 Begin = 0;
            /// <summary>区间终点（不含）。</summary>
            Int64 End = 0;
        };

        /// <summary>静态类，禁止实例化。</summary>
        IntervalMergeFast() = delete;

        /// <summary>合并已按 Begin 升序排列的区间列表。</summary>
        /// <param name="input">已排序区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">输出缓冲容量（至少为有效区间数）。</param>
        /// <param name="outputCount">成功时写入合并后的区间数；失败保持不变。</param>
        /// <param name="mergeTouching">true 时 next.Begin == current.End 也合并。</param>
        /// <returns>容量足够并成功返回 true；容量不足或参数非法返回 false。</returns>
        [[nodiscard]] static bool TryMergeSorted(const Interval* input, SizeType count,
                                                  Interval* output, SizeType capacity,
                                                  SizeType& outputCount,
                                                  bool mergeTouching = true)
        {
            if (input == nullptr && count != 0) { return false; }
            SizeType produced = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Interval& current = input[i];
                if (current.Begin >= current.End) { continue; }
                if (produced > 0)
                {
                    Interval& last = output[produced - 1];
                    const bool extend = mergeTouching
                                            ? (current.Begin <= last.End)
                                            : (current.Begin < last.End);
                    if (extend)
                    {
                        if (current.End > last.End) { last.End = current.End; }
                        continue;
                    }
                }
                if (produced >= capacity) { return false; }
                output[produced++] = current;
            }
            outputCount = produced;
            return true;
        }

        /// <summary>把任意顺序的区间排序后合并到输出缓冲。</summary>
        /// <param name="intervals">输入区间数组（不会被修改）。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">输出缓冲容量（至少为有效区间数）。</param>
        /// <param name="outputCount">成功时写入合并后的区间数；失败保持不变。</param>
        /// <param name="mergeTouching">true 时首尾相接也合并。</param>
        /// <returns>成功返回 true；容量不足或参数非法返回 false。</returns>
        [[nodiscard]] static bool SortAndMerge(const Interval* intervals,
                                                SizeType count, Interval* output,
                                                SizeType capacity,
                                                SizeType& outputCount,
                                                bool mergeTouching = true)
        {
            if (intervals == nullptr && count != 0) { return false; }
            if (count == 0)
            {
                outputCount = 0;
                return true;
            }
            List<Interval> copy;
            copy.Resize(count);
            for (SizeType i = 0; i < count; ++i) { copy[i] = intervals[i]; }
            SortFast::Sort(&copy[0], count, [](const Interval& a, const Interval& b) {
                if (a.Begin != b.Begin) { return a.Begin < b.Begin; }
                return a.End < b.End;
            });
            return TryMergeSorted(&copy[0], count, output, capacity, outputCount,
                                  mergeTouching);
        }

        /// <summary>计算合并后的总覆盖长度（半开区间并集大小）。</summary>
        /// <param name="intervals">已排序区间数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="mergeTouching">首尾相接是否合并（不影响总长度）。</param>
        /// <returns>所有非空区间并集的总长度（UInt64 累加）。</returns>
        [[nodiscard]] static UInt64 CoveredLength(const Interval* intervals,
                                                    SizeType count,
                                                    bool mergeTouching = true)
        {
            if (intervals == nullptr || count == 0) { return 0; }
            List<Interval> merged;
            merged.Resize(count);
            SizeType produced = 0;
            if (!TryMergeSorted(intervals, count, &merged[0], count, produced,
                                mergeTouching))
            {
                return 0;
            }
            UInt64 total = 0;
            for (SizeType i = 0; i < produced; ++i)
            {
                total += static_cast<UInt64>(merged[i].End - merged[i].Begin);
            }
            return total;
        }
    };
}  // namespace ASL::Collections

#endif  // ASL_COLLECTIONS_INTERVALMERGEFAST_H
