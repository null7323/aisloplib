// ASL/Algorithms/NegateArrayFast.h
// 批量取负
#ifndef ASL_ALGORITHMS_NEGATEARRAYFAST_H
#define ASL_ALGORITHMS_NEGATEARRAYFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>批量取负与饱和取负。</summary>
    /// <remarks>
    /// 普通取负直接映射成一条指令；饱和版本把 Int32 最小值钳到最大值，
    /// 用于音频/像素这类"取负后立即参与混合"的场景，避免回绕产生爆音。
    /// </remarks>
    class NegateArrayFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NegateArrayFast() = delete;
        /// <summary>取负写入目标数组。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Negate(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = -source[index];
            }
            return count;
        }
        /// <summary>就地取负。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>处理的元素个数。</returns>
        static SizeType NegateInPlace(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index) { values[index] = -values[index]; }
            return count;
        }
        /// <summary>饱和取负（最小值钳位到最大值）。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType NegateSaturating(Int32* destination, const Int32* source,
                                         SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = source[index];
                if (value == -2147483647LL - 1)
                {
                    destination[index] = 2147483647;
                }
                else
                {
                    destination[index] = static_cast<Int32>(-value);
                }
            }
            return count;
        }
        /// <summary>把目标数组写成源数组的相反顺序并取负。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType NegateReversed(Int32* destination, const Int32* source,
                                       SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = -source[count - 1 - index];
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_NEGATEARRAYFAST_H
