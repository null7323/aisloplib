// ASL/Algorithms/FixedPointMulFast.h
// 16.16 定点乘除
#ifndef ASL_ALGORITHMS_FIXEDPOINTMULFAST_H
#define ASL_ALGORITHMS_FIXEDPOINTMULFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>Q16.16 定点数的乘法、除法与浮点转换。</summary>
    /// <remarks>
    /// 定点值 = 真实值 * 65536，乘法先升到 64 位再右移 16 位，避免中间结果溢出；
    /// 除法先左移 16 位再除，遇到除零返回 0，结果超界时钳到 Int32 边界。
    /// </remarks>
    class FixedPointMulFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        FixedPointMulFast() = delete;
        /// <summary>两个 Q16.16 定点数相乘。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>乘积的 Q16.16 表示，向负无穷取整。</returns>
        [[nodiscard]] static Int32 Mul(Int32 left, Int32 right) noexcept
        {
            const Int64 product = static_cast<Int64>(left) * static_cast<Int64>(right);
            return Clamp(product >> 16);
        }
        /// <summary>两个 Q16.16 定点数相除。</summary>
        /// <param name="left">被除数。</param>
        /// <param name="right">除数，为 0 时返回 0。</param>
        /// <returns>商的 Q16.16 表示，向零截断。</returns>
        [[nodiscard]] static Int32 Div(Int32 left, Int32 right) noexcept
        {
            if (right == 0) { return 0; }
            const Int64 scaled = static_cast<Int64>(left) << 16;
            return Clamp(scaled / static_cast<Int64>(right));
        }
        /// <summary>把 Q16.16 定点值还原成浮点数。</summary>
        /// <param name="value">定点值。</param>
        /// <returns>对应的浮点数值。</returns>
        [[nodiscard]] static Float32 ToFloat(Int32 value) noexcept
        {
            return static_cast<Float32>(value) / 65536.0f;
        }
    private:
        static Int32 Clamp(Int64 value) noexcept
        {
            if (value > 2147483647LL) { return 2147483647; }
            if (value < -2147483647LL - 1) { return -2147483647 - 1; }
            return static_cast<Int32>(value);
        }
    };
}
#endif  // ASL_ALGORITHMS_FIXEDPOINTMULFAST_H
