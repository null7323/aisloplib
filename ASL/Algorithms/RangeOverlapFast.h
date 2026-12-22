// ASL/Algorithms/RangeOverlapFast.h
// 半开区间重叠判定与合并
#ifndef ASL_ALGORITHMS_RANGEOVERLAPFAST_H
#define ASL_ALGORITHMS_RANGEOVERLAPFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>半开区间 [begin, end) 的重叠判定与合并。</summary>
    /// <remarks>
    /// 半开区间的端点相接不算重叠（[0,10) 与 [10,20) 相邻而不相交），
    /// 这样"把区间首尾拼起来"的连续划分不会被误判成冲突。
    /// begin &gt;= end 的区间视为空区间，与任何区间都不重叠。
    /// </remarks>
    class RangeOverlapFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeOverlapFast() = delete;
        /// <summary>判断两个半开区间是否重叠。</summary>
        /// <param name="firstBegin">第一个区间的起点（含）。</param>
        /// <param name="firstEnd">第一个区间的终点（不含）。</param>
        /// <param name="secondBegin">第二个区间的起点（含）。</param>
        /// <param name="secondEnd">第二个区间的终点（不含）。</param>
        /// <returns>存在公共元素时返回 true。</returns>
        [[nodiscard]] static bool Overlaps(SizeType firstBegin, SizeType firstEnd,
                                           SizeType secondBegin, SizeType secondEnd) noexcept
        {
            if (firstBegin >= firstEnd || secondBegin >= secondEnd) { return false; }
            return firstBegin < secondEnd && secondBegin < firstEnd;
        }
        /// <summary>两个区间重叠时给出合并后的区间。</summary>
        /// <param name="firstBegin">第一个区间的起点（含）。</param>
        /// <param name="firstEnd">第一个区间的终点（不含）。</param>
        /// <param name="secondBegin">第二个区间的起点（含）。</param>
        /// <param name="secondEnd">第二个区间的终点（不含）。</param>
        /// <param name="outBegin">输出合并区间起点。</param>
        /// <param name="outEnd">输出合并区间终点。</param>
        /// <returns>重叠并写入合并结果时返回 true。</returns>
        static bool MergeIfOverlap(SizeType firstBegin, SizeType firstEnd,
                                   SizeType secondBegin, SizeType secondEnd,
                                   SizeType& outBegin, SizeType& outEnd) noexcept
        {
            outBegin = firstBegin;
            outEnd = firstEnd;
            if (!Overlaps(firstBegin, firstEnd, secondBegin, secondEnd)) { return false; }
            if (secondBegin < outBegin) { outBegin = secondBegin; }
            if (secondEnd > outEnd) { outEnd = secondEnd; }
            return true;
        }
        /// <summary>统计与查询区间重叠的区间个数。</summary>
        /// <param name="begins">各区间起点数组。</param>
        /// <param name="ends">各区间终点数组。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="queryBegin">查询区间起点（含）。</param>
        /// <param name="queryEnd">查询区间终点（不含）。</param>
        /// <returns>重叠的区间个数。</returns>
        static SizeType CountOverlaps(const SizeType* begins, const SizeType* ends,
                                      SizeType count, SizeType queryBegin,
                                      SizeType queryEnd) noexcept
        {
            if (begins == nullptr || ends == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (Overlaps(begins[index], ends[index], queryBegin, queryEnd)) { ++total; }
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_RANGEOVERLAPFAST_H
