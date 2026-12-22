// ASL/Algorithms/Median3Fast.h
// 三个数的中值
#ifndef ASL_ALGORITHMS_MEDIAN3FAST_H
#define ASL_ALGORITHMS_MEDIAN3FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>求三个数（或数组前三个元素）的中值。</summary>
    /// <remarks>
    /// 中值只用两次比较就能定出，不需要排序：先比较前两个确定较小者，
    /// 再用第三个数与两者比较，夹在中间的那个就是中值。
    /// 因此排序网络、抗锯齿采样、边界钳位这类"取三者居中值"的场景
    /// 不会付出完整排序的代价。
    /// </remarks>
    class Median3Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Median3Fast() = delete;
        /// <summary>求三个数的中值。</summary>
        /// <param name="first">第一个数。</param>
        /// <param name="second">第二个数。</param>
        /// <param name="third">第三个数。</param>
        /// <returns>三者按大小排序后位于中间的那个。</returns>
        [[nodiscard]] static Int32 Of(Int32 first, Int32 second, Int32 third) noexcept
        {
            if (first > second)
            {
                const Int32 temp = first;
                first = second;
                second = temp;
            }
            if (second > third)
            {
                second = third;
                if (first > second) { second = first; }
            }
            return second;
        }
        /// <summary>求数组前三个元素的中值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>中值；count 为 2 取较小者，为 1 取该元素，为 0 返回 0。</returns>
        [[nodiscard]] static Int32 OfArray(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            if (count == 1) { return values[0]; }
            if (count == 2) { return values[0] < values[1] ? values[0] : values[1]; }
            return Of(values[0], values[1], values[2]);
        }
        /// <summary>求数组前三个元素中中值所在的下标。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>中值下标；不足三个元素时返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType Median3Index(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count < 3) { return InvalidIndex; }
            const Int32 middle = Of(values[0], values[1], values[2]);
            if (values[0] == middle) { return 0; }
            if (values[1] == middle) { return 1; }
            return 2;
        }
    };
}
#endif  // ASL_ALGORITHMS_MEDIAN3FAST_H
