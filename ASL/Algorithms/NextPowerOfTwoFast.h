// ASL/Algorithms/NextPowerOfTwoFast.h
// 向上/向下取最近的 2 的幂
#ifndef ASL_ALGORITHMS_NEXTPOWEROFTWOFAST_H
#define ASL_ALGORITHMS_NEXTPOWEROFTWOFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>求不大于 / 不小于给定值的最接近 2 的幂。</summary>
    /// <remarks>
    /// 输入 0 时向上取整返回 1（空容器也至少要 1 个槽位），向下取整返回 0；
    /// 结果超出类型可表示范围时返回 0 作为"不可表示"的哨兵，调用方须先判断。
    /// </remarks>
    class NextPowerOfTwoFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NextPowerOfTwoFast() = delete;
        /// <summary>把 32 位值向上取整到 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不小于 value 的最小 2 的幂；不可表示时返回 0。</returns>
        [[nodiscard]] static UInt32 Ceil32(UInt32 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > 0x80000000u) { return 0; }
            UInt32 result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }
        /// <summary>把 32 位值向下取整到 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不大于 value 的最大 2 的幂；输入 0 时返回 0。</returns>
        [[nodiscard]] static UInt32 Floor32(UInt32 value) noexcept
        {
            if (value == 0) { return 0; }
            UInt32 result = 1;
            while (result <= (value >> 1)) { result <<= 1; }
            return result;
        }
        /// <summary>把 64 位值向上取整到 2 的幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>不小于 value 的最小 2 的幂；不可表示时返回 0。</returns>
        [[nodiscard]] static UInt64 Ceil64(UInt64 value) noexcept
        {
            if (value <= 1) { return 1; }
            if (value > 0x8000000000000000ull) { return 0; }
            UInt64 result = 1;
            while (result < value) { result <<= 1; }
            return result;
        }
    };
}
#endif  // ASL_ALGORITHMS_NEXTPOWEROFTWOFAST_H
