// ASL/Algorithms/AffineBlocks.h
// 仿射变换 y = a * x + b
#ifndef ASL_ALGORITHMS_AFFINEBLOCKS_H
#define ASL_ALGORITHMS_AFFINEBLOCKS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>对数组批量施加仿射变换并可选地夹紧到区间。</summary>
    /// <remarks>
    /// 变换是逐元素独立的，因此可以就地完成而不需要额外缓冲；
    /// 整数版本先把乘积累加到 64 位再加偏移，中途不会因为 32 位溢出而失真。
    /// ClampRange 常跟在变换之后，用来把越界结果压回可表示区间。
    /// </remarks>
    class AffineBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AffineBlocks() = delete;
        /// <summary>就地对浮点数组施加 y = scale * x + offset。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">缩放系数。</param>
        /// <param name="offset">偏移量。</param>
        /// <returns>被改写的元素个数；参数非法时返回 0。</returns>
        static SizeType Apply(Float32* values, SizeType count, Float32 scale,
                              Float32 offset) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = values[index] * scale + offset;
            }
            return count;
        }
        /// <summary>就地对整数数组施加 y = scale * x + offset。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">缩放系数。</param>
        /// <param name="offset">偏移量。</param>
        /// <returns>被改写的元素个数；参数非法时返回 0。</returns>
        static SizeType ApplyInt(Int32* values, SizeType count, Int32 scale,
                                 Int32 offset) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 result = static_cast<Int64>(values[index]) * scale + offset;
                values[index] = static_cast<Int32>(result);
            }
            return count;
        }
        /// <summary>就地把数组夹紧到闭区间。</summary>
        /// <param name="values">数组，会被改写。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="lower">区间下界（含）。</param>
        /// <param name="upper">区间上界（含）。</param>
        /// <returns>被夹紧的元素个数；下界大于上界或参数非法时返回 0 且不改写。</returns>
        static SizeType ClampRange(Float32* values, SizeType count, Float32 lower,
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
    };
}
#endif  // ASL_ALGORITHMS_AFFINEBLOCKS_H
