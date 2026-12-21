// ASL/Algorithms/SortedInsertPosition.h
// 有序数组插入位置
#ifndef ASL_ALGORITHMS_SORTEDINSERTPOSITION_H
#define ASL_ALGORITHMS_SORTEDINSERTPOSITION_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>有序数组插入位置工具。</summary>
    class SortedInsertPosition final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SortedInsertPosition() = delete;
        /// <summary>在升序数组中二分查找第一个大于等于给定值的位置。</summary>
        /// <param name="data">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">待插入值。</param>
        /// <returns>插入下标，范围为 [0, count]。</returns>
        [[nodiscard]] static SizeType Find(const Int32* data, SizeType count, Int32 value)
        {
            SizeType lo = 0, hi = count;
            while (lo < hi)
            {
                const SizeType mid = lo + (hi - lo) / 2;
                if (data[mid] < value) { lo = mid + 1; }
                else { hi = mid; }
            }
            return lo;
        }
    };
}
#endif  // ASL_ALGORITHMS_SORTEDINSERTPOSITION_H
