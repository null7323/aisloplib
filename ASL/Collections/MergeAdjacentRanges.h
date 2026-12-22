// ASL/Collections/MergeAdjacentRanges.h
// 相邻区间归并
#ifndef ASL_COLLECTIONS_MERGEADJACENTRANGES_H
#define ASL_COLLECTIONS_MERGEADJACENTRANGES_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Collections
{
    /// <summary>相邻区间归并工具。</summary>
    class MergeAdjacentRanges final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MergeAdjacentRanges() = delete;
        /// <summary>归并按起点升序排列且闭口的重叠或相邻整数区间。</summary>
        /// <param name="starts">区间起点数组。</param>
        /// <param name="ends">区间终点数组（含端点）。</param>
        /// <param name="count">区间个数。</param>
        /// <param name="outStarts">输出起点数组。</param>
        /// <param name="outEnds">输出终点数组。</param>
        /// <returns>归并后区间个数。</returns>
        static SizeType Merge(const Int32* starts, const Int32* ends, SizeType count,
                              Int32* outStarts, Int32* outEnds)
        {
            if (count == 0) { return 0; }
            SizeType used = 0;
            Int32 curStart = starts[0], curEnd = ends[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (static_cast<Int64>(starts[i]) <= static_cast<Int64>(curEnd) + 1)
                {
                    if (ends[i] > curEnd) { curEnd = ends[i]; }
                }
                else
                {
                    outStarts[used] = curStart;
                    outEnds[used] = curEnd;
                    ++used;
                    curStart = starts[i];
                    curEnd = ends[i];
                }
            }
            outStarts[used] = curStart;
            outEnds[used] = curEnd;
            return used + 1;
        }
    };
}
#endif  // ASL_COLLECTIONS_MERGEADJACENTRANGES_H
