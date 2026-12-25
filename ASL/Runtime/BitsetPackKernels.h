// ASL/Runtime/BitsetPackKernels.h
// 布尔数组位图打包内核
#ifndef ASL_RUNTIME_BITSETPACKKERNELS_H
#define ASL_RUNTIME_BITSETPACKKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>布尔数组位图打包内核内核。</summary>
    class BitsetPackKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        BitsetPackKernels() = delete;
        /// <summary>把布尔数组按低位优先打包为字节。</summary>
        /// <param name="flags">布尔数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出字节数组，长度至少 (count+7)/8。</param>
        /// <returns>无返回值。</returns>
        static void Pack(const bool* flags, SizeType count, UInt8* output) noexcept
        {
            const SizeType bytes = (count + 7) / 8;
            for (SizeType i = 0; i < bytes; ++i) { output[i] = 0; }
            for (SizeType i = 0; i < count; ++i)
            {
                if (flags[i]) { output[i / 8] |= static_cast<UInt8>(1u << (i % 8)); }
            }
        }
        /// <summary>把位图还原为布尔数组。</summary>
        /// <param name="packed">输入字节数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="flags">输出布尔数组。</param>
        /// <returns>无返回值。</returns>
        static void Unpack(const UInt8* packed, SizeType count, bool* flags) noexcept
        {
            for (SizeType i = 0; i < count; ++i)
            {
                flags[i] = (packed[i / 8] & static_cast<UInt8>(1u << (i % 8))) != 0u;
            }
        }
        /// <summary>统计打包位图中真值数量。</summary>
        /// <param name="packed">输入字节数组。</param>
        /// <param name="count">有效位数。</param>
        /// <returns>真值数量。</returns>
        [[nodiscard]] static SizeType CountTrue(const UInt8* packed, SizeType count) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (packed[i / 8] & static_cast<UInt8>(1u << (i % 8))) { ++total; }
            }
            return total;
        }

        public:
        /// <summary>把浮点数转为 Q16.16 定点数（截断，损失小数精度）。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>定点表示。</returns>
        [[nodiscard]] static Int32 FixedFromDouble(double value) noexcept
        {
            return static_cast<Int32>(value * 65536.0);
        }

        /// <summary>把 Q16.16 定点数转为浮点数。</summary>
        /// <param name="value">定点表示。</param>
        /// <returns>浮点值。</returns>
        [[nodiscard]] static double FixedToDouble(Int32 value) noexcept
        {
            return static_cast<double>(value) / 65536.0;
        }

        /// <summary>Q16.16 定点乘法（64 位中间量，末端四舍五入）。</summary>
        /// <param name="left">左侧定点数。</param>
        /// <param name="right">右侧定点数。</param>
        /// <returns>乘积定点数。</returns>
        [[nodiscard]] static Int32 FixedMul(Int32 left, Int32 right) noexcept
        {
            return static_cast<Int32>((static_cast<Int64>(left) * static_cast<Int64>(right) + 32768) >> 16);
        }

        /// <summary>Q16.16 定点除法；除数为 0 返回 0。</summary>
        /// <param name="left">被除数。</param>
        /// <param name="right">除数。</param>
        /// <returns>商的定点数。</returns>
        [[nodiscard]] static Int32 FixedDiv(Int32 left, Int32 right) noexcept
        {
            return right == 0 ? 0 : static_cast<Int32>((static_cast<Int64>(left) << 16) / right);
        }

        /// <summary>Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。</summary>
        /// <param name="value">非负定点数。</param>
        /// <returns>平方根定点数；负数返回 0。</returns>
        [[nodiscard]] static Int32 FixedSqrt(Int32 value) noexcept
        {
            if (value <= 0) { return 0; }
            Int64 x = static_cast<Int64>(value);
            Int64 guess = x < 65536 ? 65536 : x;
            for (int i = 0; i < 12; ++i)
            {
                guess = (guess + (static_cast<Int64>(value) << 16) / guess) >> 1;
            }
            return static_cast<Int32>(guess);
        }

    };
}
#endif  // ASL_RUNTIME_BITSETPACKKERNELS_H
