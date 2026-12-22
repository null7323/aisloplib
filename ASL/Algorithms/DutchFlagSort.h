// ASL/Algorithms/DutchFlagSort.h
// 三值数组分组排序
#ifndef ASL_ALGORITHMS_DUTCHFLAGSORT_H
#define ASL_ALGORITHMS_DUTCHFLAGSORT_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>三值数组的分组排序（荷兰国旗问题）。</summary>
    /// <remarks>
    /// 输入只含三个不同取值时不需要通用排序：先用低值划分一次把全部低值推到前面，
    /// 再对剩余部分用高值划分一次，中间剩下的自然就是中值。
    /// 两趟线性扫描、零比较排序，结果按"低 / 中 / 高"分组。
    /// </remarks>
    class DutchFlagSort final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DutchFlagSort() = delete;
        /// <summary>把三值数组按低值、中值、高值分组。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lowValue">低值。</param>
        /// <param name="highValue">高值。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType Sort(Int32* values, SizeType count, Int32 lowValue,
                             Int32 highValue) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType low = 0;
            SizeType index = 0;
            while (index < count)
            {
                if (values[index] == lowValue)
                {
                    Swap(values, low, index);
                    ++low;
                }
                ++index;
            }
            SizeType high = low;
            index = low;
            while (index < count)
            {
                if (values[index] != highValue)
                {
                    Swap(values, high, index);
                    ++high;
                }
                ++index;
            }
            return count;
        }
        /// <summary>统计三个取值各自的个数。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lowValue">低值。</param>
        /// <param name="highValue">高值。</param>
        /// <param name="lowCount">输出低值个数。</param>
        /// <param name="middleCount">输出中值个数。</param>
        /// <param name="highCount">输出高值个数。</param>
        static void Count(const Int32* values, SizeType count, Int32 lowValue, Int32 highValue,
                          SizeType& lowCount, SizeType& middleCount,
                          SizeType& highCount) noexcept
        {
            lowCount = 0;
            middleCount = 0;
            highCount = 0;
            if (values == nullptr) { return; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] == lowValue) { ++lowCount; }
                else if (values[index] == highValue) { ++highCount; }
                else { ++middleCount; }
            }
        }
        /// <summary>判断数组是否已按三值分组。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lowValue">低值。</param>
        /// <param name="highValue">高值。</param>
        /// <returns>已分组返回 true。</returns>
        [[nodiscard]] static bool IsGrouped(const Int32* values, SizeType count, Int32 lowValue,
                                            Int32 highValue) noexcept
        {
            if (values == nullptr) { return true; }
            int stage = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                int current = 1;
                if (values[index] == lowValue) { current = 0; }
                else if (values[index] == highValue) { current = 2; }
                if (current < stage) { return false; }
                stage = current;
            }
            return true;
        }
    private:
        /// <summary>交换两个下标处的元素。</summary>
        /// <param name="values">数组。</param>
        /// <param name="left">下标一。</param>
        /// <param name="right">下标二。</param>
        static void Swap(Int32* values, SizeType left, SizeType right) noexcept
        {
            if (left == right) { return; }
            const Int32 swap = values[left];
            values[left] = values[right];
            values[right] = swap;
        }
    };
}
#endif  // ASL_ALGORITHMS_DUTCHFLAGSORT_H
