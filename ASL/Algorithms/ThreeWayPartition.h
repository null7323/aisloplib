// ASL/Algorithms/ThreeWayPartition.h
// 三路就地划分
#ifndef ASL_ALGORITHMS_THREEWAYPARTITION_H
#define ASL_ALGORITHMS_THREEWAYPARTITION_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按主元值做三路就地划分。</summary>
    /// <remarks>
    /// 用两个游标从两端向中间收缩：小于主元的换到左区，大于主元的换到右区，
    /// 等于主元的原地不动。一趟扫描之后数组被切成三段，
    /// 等值区间的左右端点直接给出，重复元素较多时后续只需处理两侧。
    /// </remarks>
    class ThreeWayPartition final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ThreeWayPartition() = delete;
        /// <summary>按主元值划分数组。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pivot">主元值。</param>
        /// <param name="equalBegin">输出等值区间起点。</param>
        /// <param name="equalEnd">输出等值区间终点（不含）。</param>
        /// <returns>等值区间的元素个数。</returns>
        static SizeType Partition(Int32* values, SizeType count, Int32 pivot,
                                   SizeType& equalBegin, SizeType& equalEnd) noexcept
        {
            equalBegin = 0;
            equalEnd = 0;
            if (values == nullptr || count == 0) { return 0; }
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
            return greater - less;
        }
        /// <summary>统计小于、等于、大于主元的元素个数。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pivot">主元值。</param>
        /// <param name="lessCount">输出小于主元的个数。</param>
        /// <param name="equalCount">输出等于主元的个数。</param>
        /// <param name="greaterCount">输出大于主元的个数。</param>
        static void Count(const Int32* values, SizeType count, Int32 pivot, SizeType& lessCount,
                          SizeType& equalCount, SizeType& greaterCount) noexcept
        {
            lessCount = 0;
            equalCount = 0;
            greaterCount = 0;
            if (values == nullptr) { return; }
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < pivot) { ++lessCount; }
                else if (values[index] > pivot) { ++greaterCount; }
                else { ++equalCount; }
            }
        }
        /// <summary>检查数组是否已按主元划分好。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pivot">主元值。</param>
        /// <returns>三段次序正确返回 true。</returns>
        [[nodiscard]] static bool IsPartitioned(const Int32* values, SizeType count,
                                                Int32 pivot) noexcept
        {
            if (values == nullptr) { return true; }
            int stage = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const int current = values[index] < pivot ? 0 : (values[index] > pivot ? 2 : 1);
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
#endif  // ASL_ALGORITHMS_THREEWAYPARTITION_H
