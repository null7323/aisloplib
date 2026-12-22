// ASL/Algorithms/ClampBlocksFast.h
// 批量钳位到闭区间
#ifndef ASL_ALGORITHMS_CLAMPBLOCKSFAST_H
#define ASL_ALGORITHMS_CLAMPBLOCKSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把数组元素批量压回 [lower, upper] 区间。</summary>
    /// <remarks>
    /// 只改写真正越界的元素，区间内的元素一次比较就跳过，
    /// 因此对大部分已经在范围内的数据几乎零成本。
    /// 下界大于上界属于调用方的逻辑错误，此时一个元素都不改，返回值也是 0。
    /// </remarks>
    class ClampBlocksFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ClampBlocksFast() = delete;
        /// <summary>就地把整数数组钳位到闭区间。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>被改写的元素个数；区间非法时返回 0 且不改写。</returns>
        static SizeType Apply(Int32* values, SizeType count, Int32 lower,
                              Int32 upper) noexcept
        {
            if (values == nullptr || count == 0 || lower > upper) { return 0; }
            SizeType clamped = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < lower)
                {
                    values[index] = lower;
                    ++clamped;
                }
                else if (values[index] > upper)
                {
                    values[index] = upper;
                    ++clamped;
                }
            }
            return clamped;
        }
        /// <summary>就地把浮点数组钳位到闭区间。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>被改写的元素个数；区间非法时返回 0 且不改写。</returns>
        static SizeType ApplyFloat(Float32* values, SizeType count, Float32 lower,
                                   Float32 upper) noexcept
        {
            if (values == nullptr || count == 0 || lower > upper) { return 0; }
            SizeType clamped = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < lower)
                {
                    values[index] = lower;
                    ++clamped;
                }
                else if (values[index] > upper)
                {
                    values[index] = upper;
                    ++clamped;
                }
            }
            return clamped;
        }
        /// <summary>统计越界元素个数（不修改输入）。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>需要钳位的元素个数；区间非法时返回 0。</returns>
        [[nodiscard]] static SizeType CountClamped(const Int32* values, SizeType count,
                                                   Int32 lower, Int32 upper) noexcept
        {
            if (values == nullptr || count == 0 || lower > upper) { return 0; }
            SizeType clamped = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < lower || values[index] > upper) { ++clamped; }
            }
            return clamped;
        }
    };
}
#endif  // ASL_ALGORITHMS_CLAMPBLOCKSFAST_H
