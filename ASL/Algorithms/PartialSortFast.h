// ASL/Algorithms/PartialSortFast.h
// 部分排序：前 k 小就位
#ifndef ASL_ALGORITHMS_PARTIALSORTFAST_H
#define ASL_ALGORITHMS_PARTIALSORTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把前 k 小的元素排到数组头部。</summary>
    /// <remarks>
    /// 用选择法逐位确定最小值：第 i 轮在剩余区间里挑最小者换到位置 i，
    /// 因此前 k 位是全局有序的前 k 小，k 位之后不保证顺序。
    /// 零分配，k 远小于长度时比完整排序便宜得多。
    /// NthValue / KthIndex 在只读数组上按"数一数比它小的有几个"定位，
    /// 代价是 O(n^2) 但完全不改写入参。
    /// </remarks>
    class PartialSortFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PartialSortFast() = delete;
        /// <summary>就地做部分排序。</summary>
        /// <param name="values">数组，会被就地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="kth">需要就位的前缀长度，超过 count 时取 count。</param>
        /// <returns>实际就位的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* values, SizeType count, SizeType kth) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            const SizeType limit = kth < count ? kth : count;
            for (SizeType target = 0; target < limit; ++target)
            {
                SizeType best = target;
                for (SizeType index = target + 1; index < count; ++index)
                {
                    if (values[index] < values[best]) { best = index; }
                }
                if (best != target)
                {
                    const Int32 temp = values[target];
                    values[target] = values[best];
                    values[best] = temp;
                }
            }
            return limit;
        }
        /// <summary>求第 nth 小的元素值，不改写数组。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="nth">序号，从 0 开始。</param>
        /// <returns>第 nth 小的值；序号越界或参数为空时返回 0。</returns>
        [[nodiscard]] static Int32 NthValue(const Int32* values, SizeType count,
                                            SizeType nth) noexcept
        {
            if (values == nullptr || nth >= count) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 candidate = values[index];
                SizeType smaller = 0;
                SizeType equal = 0;
                for (SizeType scan = 0; scan < count; ++scan)
                {
                    if (values[scan] < candidate) { ++smaller; }
                    else if (values[scan] == candidate) { ++equal; }
                }
                if (nth >= smaller && nth < smaller + equal) { return candidate; }
            }
            return 0;
        }
        /// <summary>求第 nth 小的元素所在下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="nth">序号，从 0 开始。</param>
        /// <returns>第一个取到该值的位置；序号越界或参数为空时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType KthIndex(const Int32* values, SizeType count,
                                                SizeType nth) noexcept
        {
            if (values == nullptr || nth >= count) { return InvalidIndex; }
            const Int32 target = NthValue(values, count, nth);
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == target) { return index; }
            }
            return InvalidIndex;
        }
    };
}
#endif  // ASL_ALGORITHMS_PARTIALSORTFAST_H
