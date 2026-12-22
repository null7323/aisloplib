// ASL/Algorithms/MulAddBlocksFast.h
// 乘加（AXPY）与缩放
#ifndef ASL_ALGORITHMS_MULADDBLOCKSFAST_H
#define ASL_ALGORITHMS_MULADDBLOCKSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>乘加（AXPY）与按比例缩放。</summary>
    /// <remarks>
    /// destination += scale * source 是线性代数最内层的循环形态，
    /// 把乘加写成一条表达式可让编译器选择融合成一条乘加指令；
    /// 整数版本先按 64 位中间值计算再截断，避免 32 位乘法溢出。
    /// </remarks>
    class MulAddBlocksFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MulAddBlocksFast() = delete;
        /// <summary>整数乘加：destination += scale * source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">比例系数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType Axpy(Int32* destination, const Int32* source, SizeType count,
                             Int32 scale) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = static_cast<Int32>(
                    static_cast<Int64>(destination[index]) +
                    static_cast<Int64>(source[index]) * scale);
            }
            return count;
        }
        /// <summary>64 位乘加：destination += scale * source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">比例系数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType AxpyUInt64(UInt64* destination, const UInt64* source, SizeType count,
                                   UInt64 scale) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] += source[index] * scale;
            }
            return count;
        }
        /// <summary>浮点乘加：destination += scale * source。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">比例系数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType AxpyFloat(Float64* destination, const Float64* source, SizeType count,
                                  Float64 scale) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] += scale * source[index];
            }
            return count;
        }
        /// <summary>就地缩放整数数组。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="scale">比例系数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType ScaleBlocks(Int32* values, SizeType count, Int32 scale) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = static_cast<Int32>(static_cast<Int64>(values[index]) * scale);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_MULADDBLOCKSFAST_H
