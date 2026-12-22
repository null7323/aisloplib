// ASL/Algorithms/AbsArrayFast.h
// 批量绝对值
#ifndef ASL_ALGORITHMS_ABSARRAYFAST_H
#define ASL_ALGORITHMS_ABSARRAYFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>批量求绝对值。</summary>
    /// <remarks>
    /// 先转 64 位再取负，因此 Int32 的最小值不会在取负时溢出；
    /// 幅度超过 Int32 最大值时钳到最大值（与饱和取负一致），不会回绕成负数。
    /// 就地版本省掉一次目标写入，对已是正数的元素不做任何操作。
    /// </remarks>
    class AbsArrayFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AbsArrayFast() = delete;
        /// <summary>把源数组的绝对值写入目标数组。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="source">源数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Abs(Int32* destination, const Int32* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = source[index];
                const Int64 magnitude = value < 0 ? -value : value;
                destination[index] = static_cast<Int32>(magnitude > 2147483647LL ? 2147483647LL
                                                                                : magnitude);
            }
            return count;
        }
        /// <summary>就地求绝对值。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType AbsInPlace(Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType changed = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (values[index] < 0)
                {
                    const Int64 value = values[index];
                    const Int64 magnitude = -value;
                    values[index] = static_cast<Int32>(magnitude > 2147483647LL ? 2147483647LL
                                                                               : magnitude);
                    ++changed;
                }
            }
            return changed;
        }
        /// <summary>求绝对值最大的元素。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对值。</returns>
        [[nodiscard]] static UInt64 MaxAbs(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            UInt64 best = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 value = values[index];
                const UInt64 magnitude = static_cast<UInt64>(value < 0 ? -value : value);
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_ABSARRAYFAST_H
