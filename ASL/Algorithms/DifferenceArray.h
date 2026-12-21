// ============================================================================
//  ASL/Algorithms/DifferenceArray.h
//  差分数组：构建、区间加法与重建前缀和
// ============================================================================
#ifndef ASL_ALGORITHMS_DIFFERENCEARRAY_H
#define ASL_ALGORITHMS_DIFFERENCEARRAY_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>Int64 差分数组工具。</summary>
    class DifferenceArray final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DifferenceArray() = delete;

        /// <summary>由原数组构建差分数组。</summary>
        /// <param name="values">原数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="diff">输出差分数组（长度至少 count）。</param>
        static void Build(const Int64* values, SizeType count, Int64* diff) noexcept
        {
            if (values == nullptr || diff == nullptr || count == 0) { return; }
            diff[0] = values[0];
            for (SizeType index = 1; index < count; ++index)
            {
                diff[index] = values[index] - values[index - 1];
            }
        }

        /// <summary>由差分数组重建原数组。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组（长度至少 count，可与 diff 相同）。</param>
        static void Apply(const Int64* diff, SizeType count, Int64* output) noexcept
        {
            if (diff == nullptr || output == nullptr || count == 0) { return; }
            Int64 running = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                running += diff[index];
                output[index] = running;
            }
        }

        /// <summary>对区间 [left, right) 增加 delta。</summary>
        /// <param name="diff">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="left">起始下标（含）。</param>
        /// <param name="right">结束下标（不含）。</param>
        /// <param name="delta">增量。</param>
        /// <returns>区间合法返回 true。</returns>
        [[nodiscard]] static bool RangeAdd(Int64* diff, SizeType count, SizeType left,
                                            SizeType right, Int64 delta) noexcept
        {
            if (diff == nullptr || left >= right || right > count) { return false; }
            diff[left] += delta;
            if (right < count) { diff[right] -= delta; }
            return true;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_DIFFERENCEARRAY_H
