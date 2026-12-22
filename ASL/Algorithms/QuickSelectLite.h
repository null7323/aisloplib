// ASL/Algorithms/QuickSelectLite.h
// 三路划分快速选择
#ifndef ASL_ALGORITHMS_QUICKSELECTLITE_H
#define ASL_ALGORITHMS_QUICKSELECTLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>三路划分的快速选择。</summary>
    /// <remarks>
    /// 主元取首、中、尾三者的中位数，避免已排序输入退化成平方复杂度；
    /// 划分把数组切成"小于 / 等于 / 大于"三段，重复元素多时直接砍掉一大片，
    /// 这是二路划分做不到的。单边递归被改写成循环，栈深度是对数级。
    /// </remarks>
    class QuickSelectLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuickSelectLite() = delete;
        /// <summary>求第 rank 小的元素（0 表示最小）。</summary>
        /// <param name="values">输入数组，会被就地打乱。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="rank">名次，自动钳位到 [0, count-1]。</param>
        /// <returns>第 rank 小的值；空数组返回 0。</returns>
        [[nodiscard]] static Int32 Nth(Int32* values, SizeType count, SizeType rank) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            if (rank >= count) { rank = count - 1; }
            SizeType low = 0;
            SizeType high = count;
            while (high - low > 1)
            {
                const SizeType middle = low + ((high - low) >> 1);
                if (values[middle] < values[low]) { Swap(values, middle, low); }
                if (values[high - 1] < values[low]) { Swap(values, high - 1, low); }
                if (values[high - 1] < values[middle]) { Swap(values, high - 1, middle); }
                const Int32 pivot = values[middle];
                SizeType less = low;
                SizeType greater = high;
                SizeType index = low;
                while (index < greater)
                {
                    if (values[index] < pivot)
                    {
                        Swap(values, less, index);
                        ++less;
                        ++index;
                    }
                    else if (values[index] > pivot)
                    {
                        --greater;
                        Swap(values, index, greater);
                    }
                    else
                    {
                        ++index;
                    }
                }
                if (rank < less) { high = less; }
                else if (rank >= greater) { low = greater; }
                else { return pivot; }
            }
            return values[low];
        }
        /// <summary>求中位数。</summary>
        /// <param name="values">输入数组，会被就地打乱。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>下中位数；空数组返回 0。</returns>
        [[nodiscard]] static Int32 Median(Int32* values, SizeType count) noexcept
        {
            if (count == 0) { return 0; }
            return Nth(values, count, (count - 1) / 2);
        }
        /// <summary>按主元做三路划分，并给出等值区间。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pivot">主元值。</param>
        /// <param name="equalBegin">输出等值区间的起点。</param>
        /// <param name="equalEnd">输出等值区间的终点（不含）。</param>
        static void Partition(Int32* values, SizeType count, Int32 pivot, SizeType& equalBegin,
                              SizeType& equalEnd) noexcept
        {
            equalBegin = 0;
            equalEnd = 0;
            if (values == nullptr) { return; }
            SizeType less = 0;
            SizeType greater = count;
            SizeType index = 0;
            while (index < greater)
            {
                if (values[index] < pivot)
                {
                    Swap(values, less, index);
                    ++less;
                    ++index;
                }
                else if (values[index] > pivot)
                {
                    --greater;
                    Swap(values, index, greater);
                }
                else
                {
                    ++index;
                }
            }
            equalBegin = less;
            equalEnd = greater;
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
#endif  // ASL_ALGORITHMS_QUICKSELECTLITE_H
