// ASL/Algorithms/RangeAddFast.h
// 差分数组上的区间加
#ifndef ASL_ALGORITHMS_RANGEADDFAST_H
#define ASL_ALGORITHMS_RANGEADDFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用差分数组把一次区间加压缩成两次单点修改。</summary>
    /// <remarks>
    /// 差分数组里 [lower, upper] 整体加 value 只需 lower 处加、upper + 1 处减，
    /// 因此 m 次区间加的代价是 O(m)，最后统一做一次前缀和即可还原原数组。
    /// 上界正好落在数组末尾时只需要写一个位置，返回值会如实反映写入个数。
    /// </remarks>
    class RangeAddFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RangeAddFast() = delete;
        /// <summary>在差分数组上记录一次区间加。</summary>
        /// <param name="difference">差分数组，应为全零或已累积多次修改。</param>
        /// <param name="count">数组元素个数。</param>
        /// <param name="lower">区间下界下标（含）。</param>
        /// <param name="upper">区间上界下标（含）。</param>
        /// <param name="value">增量。</param>
        /// <returns>实际写入的差分位置个数；区间非法时返回 0。</returns>
        static SizeType Apply(Int32* difference, SizeType count, SizeType lower,
                              SizeType upper, Int32 value) noexcept
        {
            if (difference == nullptr || lower > upper || lower >= count) { return 0; }
            difference[lower] += value;
            SizeType written = 1;
            const SizeType after = upper + 1;
            if (after < count)
            {
                difference[after] -= value;
                ++written;
            }
            return written;
        }
        /// <summary>把差分数组就地还原成前缀和数组。</summary>
        /// <param name="difference">差分数组，会被改写为原数组。</param>
        /// <param name="count">元素个数。</param>
        static void Materialize(Int32* difference, SizeType count) noexcept
        {
            if (difference == nullptr || count < 2) { return; }
            for (SizeType index = 1; index < count; ++index)
            {
                difference[index] += difference[index - 1];
            }
        }
        /// <summary>求还原后数组的最大值（不修改输入）。</summary>
        /// <param name="difference">差分数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大值；参数非法时返回 0。</returns>
        [[nodiscard]] static Int32 MaxValue(const Int32* difference, SizeType count) noexcept
        {
            if (difference == nullptr || count == 0) { return 0; }
            Int32 running = difference[0];
            Int32 best = running;
            for (SizeType index = 1; index < count; ++index)
            {
                running += difference[index];
                if (running > best) { best = running; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_RANGEADDFAST_H
