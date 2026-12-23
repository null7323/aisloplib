// ASL/Algorithms/ArrayStatsKernels.h
// 整型数组统计内核
#ifndef ASL_ALGORITHMS_ARRAYSTATSKERNELS_H
#define ASL_ALGORITHMS_ARRAYSTATSKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>整型数组统计内核工具。</summary>
    class ArrayStatsKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ArrayStatsKernels() = delete;
        /// <summary>求数组最小值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">输出最小值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool MinElement(const Int32* data, SizeType count, Int32& value) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            Int32 best = data[0];
            for (SizeType i = 1; i < count; ++i) { if (data[i] < best) { best = data[i]; } }
            value = best;
            return true;
        }
        /// <summary>求数组最大值。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">输出最大值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool MaxElement(const Int32* data, SizeType count, Int32& value) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            Int32 best = data[0];
            for (SizeType i = 1; i < count; ++i) { if (data[i] > best) { best = data[i]; } }
            value = best;
            return true;
        }
        /// <summary>求数组元素总和。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>总和；空数组返回 0。</returns>
        [[nodiscard]] static Int64 Sum(const Int32* data, SizeType count) noexcept
        {
            Int64 total = 0;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { total += data[i]; }
            return total;
        }
        /// <summary>求数组整数均值（向零截断）。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="average">输出均值。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] static bool Average(const Int32* data, SizeType count, Int32& average) noexcept
        {
            if (data == nullptr || count == 0) { return false; }
            const Int64 total = Sum(data, count);
            average = static_cast<Int32>(total / static_cast<Int64>(count));
            return true;
        }
        /// <summary>统计大于阈值的元素个数。</summary>
        /// <param name="data">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="pivot">阈值。</param>
        /// <returns>个数。</returns>
        [[nodiscard]] static SizeType CountGreater(const Int32* data, SizeType count, Int32 pivot) noexcept
        {
            SizeType total = 0;
            if (data == nullptr) { return 0; }
            for (SizeType i = 0; i < count; ++i) { if (data[i] > pivot) { ++total; } }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_ARRAYSTATSKERNELS_H
