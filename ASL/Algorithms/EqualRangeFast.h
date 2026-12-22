// ASL/Algorithms/EqualRangeFast.h
// 有序数组的等值区间
#ifndef ASL_ALGORITHMS_EQUALRANGEFAST_H
#define ASL_ALGORITHMS_EQUALRANGEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>求某个值在非降序数组中的完整出现区间。</summary>
    /// <remarks>
    /// 结果用半开区间 [Begin, End) 表示，元素个数就是 End - Begin，
    /// 因此不需要再单独返回计数。值不存在时 Begin 与 End 相等，
    /// 且恰好等于该值的插入位置，可直接用于插入而不破坏有序性。
    /// </remarks>
    class EqualRangeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EqualRangeFast() = delete;
        /// <summary>半开下标区间。</summary>
        struct Span
        {
            /// <summary>区间起点（含）。</summary>
            SizeType Begin;
            /// <summary>区间终点（不含）。</summary>
            SizeType End;
        };
        /// <summary>求值在数组中的等值区间。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>等值区间；不存在时返回空的插入位置区间。</returns>
        [[nodiscard]] static Span Apply(const Int32* data, SizeType count,
                                       Int32 target) noexcept
        {
            Span span{0, 0};
            if (data == nullptr || count == 0) { return span; }
            span.Begin = Lower(data, count, target);
            span.End = Upper(data, count, target);
            return span;
        }
        /// <summary>统计值在数组中出现的次数。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>出现次数。</returns>
        [[nodiscard]] static SizeType Count(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            const Span span = Apply(data, count, target);
            return span.End - span.Begin;
        }
        /// <summary>判断值是否在数组中出现。</summary>
        /// <param name="data">非降序数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="target">查找值。</param>
        /// <returns>出现返回 true。</returns>
        [[nodiscard]] static bool Contains(const Int32* data, SizeType count,
                                           Int32 target) noexcept
        {
            return Count(data, count, target) != 0;
        }
    private:
        /// <summary>下界：首个不小于目标的下标。</summary>
        [[nodiscard]] static SizeType Lower(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] < target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
        /// <summary>上界：首个大于目标的下标。</summary>
        [[nodiscard]] static SizeType Upper(const Int32* data, SizeType count,
                                            Int32 target) noexcept
        {
            SizeType low = 0;
            SizeType high = count;
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (data[middle] <= target) { low = middle + 1; }
                else { high = middle; }
            }
            return low;
        }
    };
}
#endif  // ASL_ALGORITHMS_EQUALRANGEFAST_H
