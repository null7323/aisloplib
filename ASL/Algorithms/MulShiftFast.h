// ASL/Algorithms/MulShiftFast.h
// 乘后右移的定点运算
#ifndef ASL_ALGORITHMS_MULSHIFTFAST_H
#define ASL_ALGORITHMS_MULSHIFTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>先做宽乘法再右移，用于比例缩放的定点运算。</summary>
    /// <remarks>
    /// 乘积在 64 位里完成，因此约定的"Q31 乘 Q31 再回到 Q31"不会中途溢出；
    /// S32 使用算术右移（向下取整），Round 则额外加上半个单位实现四舍五入。
    /// </remarks>
    class MulShiftFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MulShiftFast() = delete;
        /// <summary>无符号乘法后逻辑右移。</summary>
        /// <param name="left">被乘数。</param>
        /// <param name="right">乘数。</param>
        /// <param name="shift">右移位数，取值 0..63。</param>
        /// <returns>(left * right) >> shift；位移越界时返回 0。</returns>
        [[nodiscard]] static UInt32 U32(UInt32 left, UInt32 right, int shift) noexcept
        {
            if (shift < 0 || shift >= 64) { return 0; }
            const UInt64 product = static_cast<UInt64>(left) * static_cast<UInt64>(right);
            const UInt64 shifted = shift == 0 ? product : (product >> shift);
            return static_cast<UInt32>(shifted > 0xFFFFFFFFull ? 0xFFFFFFFFull : shifted);
        }
        /// <summary>有符号乘法后算术右移。</summary>
        /// <param name="left">被乘数。</param>
        /// <param name="right">乘数。</param>
        /// <param name="shift">右移位数，取值 0..63。</param>
        /// <returns>(left * right) >> shift，向负无穷取整；位移越界时返回 0。</returns>
        [[nodiscard]] static Int32 S32(Int32 left, Int32 right, int shift) noexcept
        {
            if (shift < 0 || shift >= 64) { return 0; }
            const Int64 product = static_cast<Int64>(left) * static_cast<Int64>(right);
            if (shift == 0)
            {
                if (product > 2147483647LL) { return 2147483647; }
                if (product < -2147483647LL - 1) { return -2147483647 - 1; }
                return static_cast<Int32>(product);
            }
            const Int64 shifted = product >> shift;
            if (shifted > 2147483647LL) { return 2147483647; }
            if (shifted < -2147483647LL - 1) { return -2147483647 - 1; }
            return static_cast<Int32>(shifted);
        }
        /// <summary>乘法后右移，并按四舍五入处理被丢弃的位。</summary>
        /// <param name="left">被乘数。</param>
        /// <param name="right">乘数。</param>
        /// <param name="shift">右移位数，取值 0..63。</param>
        /// <returns>带舍入的 (left * right) >> shift；位移越界时返回 0。</returns>
        [[nodiscard]] static UInt32 Round(UInt32 left, UInt32 right, int shift) noexcept
        {
            if (shift < 0 || shift >= 64) { return 0; }
            UInt64 product = static_cast<UInt64>(left) * static_cast<UInt64>(right);
            if (shift > 0) { product += static_cast<UInt64>(1) << (shift - 1); }
            const UInt64 shifted = shift == 0 ? product : (product >> shift);
            return static_cast<UInt32>(shifted > 0xFFFFFFFFull ? 0xFFFFFFFFull : shifted);
        }
    };
}
#endif  // ASL_ALGORITHMS_MULSHIFTFAST_H
