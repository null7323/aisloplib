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

        public:
        /// <summary>无分支最小值（算术选择，适合不可预测数据）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较小者。</returns>
        [[nodiscard]] static Int32 BlMin(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return right + (d & (d >> 31));
        }

        /// <summary>无分支最大值（算术选择）。</summary>
        /// <param name="left">第一个整数。</param>
        /// <param name="right">第二个整数。</param>
        /// <returns>较大者。</returns>
        [[nodiscard]] static Int32 BlMax(Int32 left, Int32 right) noexcept
        {
            const Int32 d = left - right; return left - (d & (d >> 31));
        }

        /// <summary>无分支区间钳位（lower 不大于 upper）。</summary>
        /// <param name="value">待钳位值。</param>
        /// <param name="lower">下界。</param>
        /// <param name="upper">上界。</param>
        /// <returns>钳位结果。</returns>
        [[nodiscard]] static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
        {
            return BlMin(BlMax(value, lower), upper);
        }

        /// <summary>无分支绝对值（INT32_MIN 按位返回其本身）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>绝对值。</returns>
        [[nodiscard]] static Int32 BlAbs(Int32 value) noexcept
        {
            const Int32 mask = value >> 31; return (value ^ mask) - mask;
        }

        /// <summary>无分支符号函数：负数 -1，零 0，正数 1。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>符号值。</returns>
        [[nodiscard]] static Int32 BlSign(Int32 value) noexcept
        {
            return (value > 0) - (value < 0);
        }

    };
}
#endif  // ASL_ALGORITHMS_AFFINEBLOCKS_H
