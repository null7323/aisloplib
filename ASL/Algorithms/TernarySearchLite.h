// ASL/Algorithms/TernarySearchLite.h
// 单峰序列三分搜索
#ifndef ASL_ALGORITHMS_TERNARYSEARCHLITE_H
#define ASL_ALGORITHMS_TERNARYSEARCHLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>单峰序列的三分搜索。</summary>
    /// <remarks>
    /// 每次取两个三等分点比较，丢掉不可能含极值的那一侧三分之一，
    /// 因此每轮区间缩到 2/3，收敛比对半慢一些但不需要导数。
    /// 循环收缩到只剩两三个元素后改为直接扫描，避免浮点与取整误差。
    /// </remarks>
    class TernarySearchLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TernarySearchLite() = delete;
        /// <summary>求先降后升序列的极小值下标。</summary>
        /// <param name="values">单峰（谷）数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>极小值下标；空数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Minimum(const Int32* values, SizeType count) noexcept
        {
            return Extreme(values, count, true);
        }
        /// <summary>求先升后降序列的极大值下标。</summary>
        /// <param name="values">单峰（峰）数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>极大值下标；空数组返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Maximum(const Int32* values, SizeType count) noexcept
        {
            return Extreme(values, count, false);
        }
        /// <summary>判断数组是否先严格递减再严格递增。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>是谷形返回 true。</returns>
        [[nodiscard]] static bool IsValley(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 3) { return true; }
            SizeType index = 1;
            while (index < count && values[index] < values[index - 1]) { ++index; }
            while (index < count && values[index] > values[index - 1]) { ++index; }
            return index == count;
        }
    private:
        /// <summary>三分收缩求极值下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="wantMinimum">true 求极小，false 求极大。</param>
        /// <returns>极值下标。</returns>
        static SizeType Extreme(const Int32* values, SizeType count, bool wantMinimum) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType left = 0;
            SizeType right = count - 1;
            while (right - left > 2)
            {
                const SizeType third = (right - left) / 3;
                const SizeType first = left + third;
                const SizeType second = right - third;
                const bool goLeft = wantMinimum ? values[first] < values[second]
                                                : values[first] > values[second];
                if (goLeft) { right = second; }
                else { left = first; }
            }
            SizeType best = left;
            for (SizeType index = left + 1; index <= right; ++index)
            {
                const bool better = wantMinimum ? values[index] < values[best]
                                                : values[index] > values[best];
                if (better) { best = index; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_TERNARYSEARCHLITE_H
