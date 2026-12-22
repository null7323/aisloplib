// ASL/Algorithms/SignMaskBuild.h
// 符号掩码与正负统计
#ifndef ASL_ALGORITHMS_SIGNMASKBUILD_H
#define ASL_ALGORITHMS_SIGNMASKBUILD_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把符号压成掩码或计数。</summary>
    /// <remarks>
    /// 符号只有三种状态，用 -1/0/1 的 Int8 表示最省空间；
    /// 若只关心正负分界，直接统计负数个数即可，无需先建掩码。
    /// 两者都不做除法，循环体只有一条比较与一次累加。
    /// </remarks>
    class SignMaskBuild final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SignMaskBuild() = delete;
        /// <summary>构建 -1/0/1 符号数组。</summary>
        /// <param name="signs">输出数组。</param>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>写入的元素个数。</returns>
        static SizeType Build(Int8* signs, const Int32* values, SizeType count) noexcept
        {
            if (signs == nullptr || values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 value = values[index];
                signs[index] = static_cast<Int8>(value > 0 ? 1 : (value < 0 ? -1 : 0));
            }
            return count;
        }
        /// <summary>统计正数个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>正数个数。</returns>
        [[nodiscard]] static SizeType CountPositive(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] > 0 ? 1u : 0u;
            }
            return total;
        }
        /// <summary>统计负数个数。</summary>
        /// <param name="values">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>负数个数。</returns>
        [[nodiscard]] static SizeType CountNegative(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += values[index] < 0 ? 1u : 0u;
            }
            return total;
        }
        /// <summary>按符号掩码统计置位个数。</summary>
        /// <param name="signs">符号数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>负号个数。</returns>
        [[nodiscard]] static SizeType CountMasked(const Int8* signs, SizeType count) noexcept
        {
            if (signs == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                total += signs[index] < 0 ? 1u : 0u;
            }
            return total;
        }
    };
}
#endif  // ASL_ALGORITHMS_SIGNMASKBUILD_H
