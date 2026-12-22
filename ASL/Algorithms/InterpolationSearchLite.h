// ASL/Algorithms/InterpolationSearchLite.h
// 插值查找
#ifndef ASL_ALGORITHMS_INTERPOLATIONSEARCHLITE_H
#define ASL_ALGORITHMS_INTERPOLATIONSEARCHLITE_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按值比例估算位置的插值查找。</summary>
    /// <remarks>
    /// 均匀分布的有序数组上，插值查找平均只需 O(log log n) 次探测：
    /// 用目标值在端点之间的比例直接算出可能下标。数据倾斜时退化成接近线性，
    /// 因此每轮仍用区间钳位，且端点相等时直接收尾避免除零。
    /// </remarks>
    class InterpolationSearchLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        InterpolationSearchLite() = delete;
        /// <summary>在升序数组中查找目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中下标，否则 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            SizeType low = 0;
            SizeType high = count - 1;
            while (low <= high && target >= values[low] && target <= values[high])
            {
                const Int64 span = static_cast<Int64>(values[high]) - values[low];
                if (span <= 0)
                {
                    return values[low] == target ? low : InvalidIndex;
                }
                const Int64 offset = static_cast<Int64>(target) - values[low];
                const SizeType guess = low + static_cast<SizeType>(
                                                   offset * static_cast<Int64>(high - low) / span);
                if (values[guess] == target) { return guess; }
                if (values[guess] < target)
                {
                    low = guess + 1;
                }
                else
                {
                    if (guess == 0) { return InvalidIndex; }
                    high = guess - 1;
                }
            }
            return InvalidIndex;
        }
        /// <summary>判断升序数组是否含有目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>含有返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* values, SizeType count,
                                           Int32 target) noexcept
        {
            return Find(values, count, target) != InvalidIndex;
        }
        /// <summary>给出目标值按比例估算的首次落点（不保证命中）。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>估算下标。</returns>
        [[nodiscard]] static SizeType Guess(const Int32* values, SizeType count,
                                            Int32 target) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            const Int64 span = static_cast<Int64>(values[count - 1]) - values[0];
            if (span <= 0) { return 0; }
            const Int64 offset = static_cast<Int64>(target) - values[0];
            if (offset <= 0) { return 0; }
            if (offset >= span) { return count - 1; }
            return static_cast<SizeType>(offset * static_cast<Int64>(count - 1) / span);
        }
    };
}
#endif  // ASL_ALGORITHMS_INTERPOLATIONSEARCHLITE_H
