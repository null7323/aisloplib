// ASL/Algorithms/MedianOfMediansLite.h
// 中位数的中位数选主元
#ifndef ASL_ALGORITHMS_MEDIANOFMEDIANSLITE_H
#define ASL_ALGORITHMS_MEDIANOFMEDIANSLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用"中位数的中位数"挑选线性时间的主元。</summary>
    /// <remarks>
    /// 每五个元素一组就地插入排序，把组中位数换到数组前部，
    /// 再对这批中位数递归求中位数。选出的主元保证至少有 30% 的元素在其两侧，
    /// 因此最坏情况也是线性；常数比随机化快选大，但胜在确定性。
    /// </remarks>
    class MedianOfMediansLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MedianOfMediansLite() = delete;
        /// <summary>求第 rank 小的元素（0 表示最小）。</summary>
        /// <param name="values">输入数组，会被就地打乱。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="rank">名次，自动钳位到 [0, count-1]。</param>
        /// <returns>第 rank 小的值；空数组返回 0。</returns>
        [[nodiscard]] static Int32 NthSmallest(Int32* values, SizeType count, SizeType rank) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            if (rank >= count) { rank = count - 1; }
            SizeType low = 0;
            SizeType high = count;
            while (high - low > 1)
            {
                const SizeType pivotIndex = SelectPivot(values + low, high - low);
                const Int32 pivot = values[low + pivotIndex];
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
            return NthSmallest(values, count, (count - 1) / 2);
        }
        /// <summary>挑选主元并返回其下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>主元下标。</returns>
        [[nodiscard]] static SizeType SelectPivot(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            if (count <= 5)
            {
                SortSmall(values, count);
                return count / 2;
            }
            const SizeType groups = (count + 4) / 5;
            for (SizeType group = 0; group < groups; ++group)
            {
                const SizeType begin = group * 5;
                SizeType end = begin + 5;
                if (end > count) { end = count; }
                SortSmall(values + begin, end - begin);
                const SizeType median = begin + (end - begin) / 2;
                Swap(values, group, median);
            }
            return SelectPivot(values, groups);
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
        /// <summary>对至多五个元素做插入排序。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        static void SortSmall(Int32* values, SizeType count) noexcept
        {
            for (SizeType index = 1; index < count; ++index)
            {
                const Int32 value = values[index];
                SizeType position = index;
                while (position > 0 && values[position - 1] > value)
                {
                    values[position] = values[position - 1];
                    --position;
                }
                values[position] = value;
            }
        }
    };
}
#endif  // ASL_ALGORITHMS_MEDIANOFMEDIANSLITE_H
