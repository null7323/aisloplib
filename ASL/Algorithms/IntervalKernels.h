// ASL/Algorithms/IntervalKernels.h
// 闭区间合并与覆盖查询内核
#ifndef ASL_ALGORITHMS_INTERVALKERNELS_H
#define ASL_ALGORITHMS_INTERVALKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>闭区间合并与覆盖查询内核内核。</summary>
    class IntervalKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        IntervalKernels() = delete;
        /// <summary>合并重叠或相邻闭区间。</summary>
        /// <param name="starts">起点数组。</param>
        /// <param name="ends">终点数组。</param>
        /// <param name="count">区间数。</param>
        /// <param name="outStarts">输出起点。</param>
        /// <param name="outEnds">输出终点。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>合并后数量，容量不足返回 0。</returns>
        static SizeType Merge(const Int32* starts, const Int32* ends, SizeType count, Int32* outStarts, Int32* outEnds, SizeType capacity) noexcept
        {
            if (starts == nullptr || ends == nullptr || count == 0) { return 0; }
            Int32* keys = new Int32[count];
            Int32* vals = new Int32[count];
            for (SizeType i = 0; i < count; ++i) { keys[i] = starts[i]; vals[i] = ends[i]; }
            for (SizeType i = 1; i < count; ++i)
            {
                const Int32 k = keys[i]; const Int32 v = vals[i];
                SizeType j = i;
                while (j > 0 && keys[j - 1] > k) { keys[j] = keys[j - 1]; vals[j] = vals[j - 1]; --j; }
                keys[j] = k; vals[j] = v;
            }
            SizeType merged = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (merged > 0 && static_cast<Int64>(keys[i]) <= static_cast<Int64>(outEnds[merged - 1]) + 1)
                {
                    if (vals[i] > outEnds[merged - 1]) { outEnds[merged - 1] = vals[i]; }
                }
                else
                {
                    if (merged >= capacity) { delete[] keys; delete[] vals; return 0; }
                    outStarts[merged] = keys[i]; outEnds[merged] = vals[i]; ++merged;
                }
            }
            delete[] keys; delete[] vals;
            return merged;
        }
        /// <summary>求已合并闭区间的总覆盖整数点数。</summary>
        /// <param name="starts">起点数组。</param>
        /// <param name="ends">终点数组。</param>
        /// <param name="count">区间数。</param>
        /// <returns>覆盖点数。</returns>
        [[nodiscard]] static Int64 TotalLength(const Int32* starts, const Int32* ends, SizeType count) noexcept
        {
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (ends[i] >= starts[i]) { total += static_cast<Int64>(ends[i]) - starts[i] + 1; }
            }
            return total;
        }
        /// <summary>判断点是否落在已合并闭区间内。</summary>
        /// <param name="starts">升序起点数组。</param>
        /// <param name="ends">终点数组。</param>
        /// <param name="count">区间数。</param>
        /// <param name="point">查询点。</param>
        /// <returns>被覆盖返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* starts, const Int32* ends, SizeType count, Int32 point) noexcept
        {
            for (SizeType i = 0; i < count; ++i)
            {
                if (point < starts[i]) { return false; }
                if (point <= ends[i]) { return true; }
            }
            return false;
        }
    };
}
#endif  // ASL_ALGORITHMS_INTERVALKERNELS_H
