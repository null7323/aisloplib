// ASL/Algorithms/ExponentialSearchFast.h
// 指数查找与下界
#ifndef ASL_ALGORITHMS_EXPONENTIALSEARCHFAST_H
#define ASL_ALGORITHMS_EXPONENTIALSEARCHFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>指数（倍增）查找。</summary>
    /// <remarks>
    /// 目标往往靠近数组前部（例如按时间排序的日志），从下标 0 开始按 1、2、4… 倍增，
    /// 先用 O(log k) 步框定区间再做二分，整体代价与 k 的对数成正比，
    /// 比从一开始就对整个数组二分更快。
    /// </remarks>
    class ExponentialSearchFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ExponentialSearchFast() = delete;
        /// <summary>在升序数组中查找目标值。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>命中下标，否则 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Find(const Int32* values, SizeType count,
                                          Int32 target) noexcept
        {
            if (values == nullptr || count == 0) { return InvalidIndex; }
            if (values[0] == target) { return 0; }
            SizeType bound = 1;
            while (bound < count && values[bound] < target)
            {
                if (bound > count / 2) { bound = count; break; }
                bound *= 2;
            }
            SizeType low = bound / 2;
            SizeType high = bound < count ? bound : count - 1;
            while (low <= high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                if (values[middle] < target) { low = middle + 1; }
                else if (values[middle] > target)
                {
                    if (middle == 0) { break; }
                    high = middle - 1;
                }
                else { return middle; }
            }
            return InvalidIndex;
        }
        /// <summary>求第一个不小于目标值的下标。</summary>
        /// <param name="values">升序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">目标值。</param>
        /// <returns>下界下标；全部小于目标时返回 count。</returns>
        [[nodiscard]] static SizeType LowerBound(const Int32* values, SizeType count,
                                                 Int32 target) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType bound = 0;
            SizeType step = 1;
            while (bound < count && values[bound] < target)
            {
                if (bound > count - step - 1) { return count; }
                bound += step;
                step *= 2;
            }
            SizeType low = bound >= step / 2 ? bound - step / 2 : 0;
            SizeType high = bound < count ? bound : count;
            while (low < high)
            {
                const SizeType middle = low + ((high - low) >> 1);
                if (values[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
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
    };
}
#endif  // ASL_ALGORITHMS_EXPONENTIALSEARCHFAST_H
