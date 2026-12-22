// ASL/Algorithms/AbsDiffBlocksFast.h
// 批量绝对差
#ifndef ASL_ALGORITHMS_ABSDIFFBLOCKSFAST_H
#define ASL_ALGORITHMS_ABSDIFFBLOCKSFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>成对求两个数组的绝对差，并提供求和与最大值。</summary>
    /// <remarks>
    /// 差值在 64 位里计算，两个方向相反的极值相减也不会溢出；
    /// 写回目标时超过 Int32 最大值的部分饱和到最大值，只保留无量纲的幅度。
    /// 求和与最大值用无符号 64 位累加，长数组合计不会绕回。
    /// </remarks>
    class AbsDiffBlocksFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AbsDiffBlocksFast() = delete;
        /// <summary>把两个数组的绝对差写入目标数组。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Apply(Int32* destination, const Int32* left, const Int32* right,
                              SizeType count) noexcept
        {
            if (destination == nullptr || left == nullptr || right == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 difference = static_cast<Int64>(left[index]) -
                                         static_cast<Int64>(right[index]);
                const Int64 magnitude = difference < 0 ? -difference : difference;
                destination[index] = static_cast<Int32>(
                    magnitude > 2147483647LL ? 2147483647LL : magnitude);
            }
            return count;
        }
        /// <summary>求所有绝对差的合计。</summary>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>合计值；参数非法时返回 0。</returns>
        [[nodiscard]] static UInt64 Sum(const Int32* left, const Int32* right,
                                        SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 difference = static_cast<Int64>(left[index]) -
                                         static_cast<Int64>(right[index]);
                total += static_cast<UInt64>(difference < 0 ? -difference : difference);
            }
            return total;
        }
        /// <summary>求最大绝对差。</summary>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对差；参数非法时返回 0。</returns>
        [[nodiscard]] static UInt64 Max(const Int32* left, const Int32* right,
                                        SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 best = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int64 difference = static_cast<Int64>(left[index]) -
                                         static_cast<Int64>(right[index]);
                const UInt64 magnitude = static_cast<UInt64>(difference < 0 ? -difference
                                                                            : difference);
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
    };
}
#endif  // ASL_ALGORITHMS_ABSDIFFBLOCKSFAST_H
