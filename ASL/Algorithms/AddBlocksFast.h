// ASL/Algorithms/AddBlocksFast.h
// 逐块加减与饱和累加
#ifndef ASL_ALGORITHMS_ADDBLOCKSFAST_H
#define ASL_ALGORITHMS_ADDBLOCKSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>逐元素加减与饱和加法。</summary>
    /// <remarks>
    /// 普通加减让编译器直接映射成 SIMD 指令；饱和版本额外做上下界收敛，
    /// 用于混音、像素叠加这类"越界即钳位"的场景，避免溢出回绕产生的爆音/花屏。
    /// </remarks>
    class AddBlocksFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AddBlocksFast() = delete;
        /// <summary>逐元素相加：destination += source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType AddBlocks(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] += source[index];
            }
            return count;
        }
        /// <summary>逐元素相减：destination -= source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType SubBlocks(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] -= source[index];
            }
            return count;
        }
        /// <summary>饱和相加：结果钳位到 [low, high]。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType AddSaturating(Int32* destination, const Int32* source, SizeType count,
                                      Int32 low, Int32 high) noexcept
        {
            if (destination == nullptr || source == nullptr || low > high) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 sum = static_cast<Int64>(destination[index]) + source[index];
                destination[index] = sum < low ? low : (sum > high ? high : static_cast<Int32>(sum));
            }
            return count;
        }
        /// <summary>字节饱和相加（上限 255）。</summary>
        /// <param name="destination">目标缓冲。</param>
        /// <param name="source">源缓冲。</param>
        /// <param name="count">字节数。</param>
        /// <returns>处理的字节数。</returns>
        static SizeType AddBytesSaturating(Byte* destination, const Byte* source,
                                           SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 sum = static_cast<UInt32>(destination[index]) + source[index];
                destination[index] = static_cast<Byte>(sum > 255u ? 255u : sum);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_ADDBLOCKSFAST_H
