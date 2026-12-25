// ASL/Algorithms/MaxGapLite.h
// 最大相邻间隔
#ifndef ASL_ALGORITHMS_MAXGAPLITE_H
#define ASL_ALGORITHMS_MAXGAPLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>最大相邻间隔。</summary>
    class MaxGapLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MaxGapLite() = delete;
        /// <summary>求有序数组最大相邻差值；长度不足 2 返回 0。</summary>
        /// <param name="data">已排序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>最大间隔。</returns>
        [[nodiscard]] static Int32 Compute(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length < 2) { return 0; }
                Int32 best = data[1] - data[0];
                for (SizeType i = 2; i < length; ++i)
                {
                    const Int32 gap = data[i] - data[i - 1];
                    if (gap > best) { best = gap; }
                }
                return best;
        }
        /// <summary>统计相邻差值超过阈值的次数。</summary>
        /// <param name="data">已排序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <param name="threshold">阈值。</param>
        /// <returns>超过阈值的次数。</returns>
        [[nodiscard]] static SizeType GapCount(const Int32* data, SizeType length, Int32 threshold) noexcept
        {
                if (data == nullptr || length < 2) { return 0; }
                SizeType count = 0;
                for (SizeType i = 1; i < length; ++i) { if (data[i] - data[i - 1] > threshold) { ++count; } }
                return count;
        }
        /// <summary>判定数组是否非递减有序。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>有序返回 true。</returns>
        [[nodiscard]] static bool IsSorted(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length < 2) { return true; }
                for (SizeType i = 1; i < length; ++i) { if (data[i] < data[i - 1]) { return false; } }
                return true;
        }
        /// <summary>求有序数组最小相邻差值；长度不足 2 返回 0。</summary>
        /// <param name="data">已排序数组。</param>
        /// <param name="length">元素个数。</param>
        /// <returns>最小间隔。</returns>
        [[nodiscard]] static Int32 MinGap(const Int32* data, SizeType length) noexcept
        {
                if (data == nullptr || length < 2) { return 0; }
                Int32 best = data[1] - data[0];
                for (SizeType i = 2; i < length; ++i)
                {
                    const Int32 gap = data[i] - data[i - 1];
                    if (gap < best) { best = gap; }
                }
                return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_MAXGAPLITE_H
