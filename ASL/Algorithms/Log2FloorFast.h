// ASL/Algorithms/Log2FloorFast.h
// 以 2 为底的对数取整
#ifndef ASL_ALGORITHMS_LOG2FLOORFAST_H
#define ASL_ALGORITHMS_LOG2FLOORFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>整数二进制对数（向下/向上取整）。</summary>
    class Log2FloorFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Log2FloorFast() = delete;
        /// <summary>floor(log2(value))。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>0-63；输入为 0 时返回 -1。</returns>
        [[nodiscard]] static Int32 Floor(UInt64 value) noexcept
        {
            if (value == 0) { return -1; }
            Int32 exponent = 0;
            if ((value >> 32) != 0) { exponent += 32; value >>= 32; }
            if ((value >> 16) != 0) { exponent += 16; value >>= 16; }
            if ((value >> 8) != 0) { exponent += 8; value >>= 8; }
            if ((value >> 4) != 0) { exponent += 4; value >>= 4; }
            if ((value >> 2) != 0) { exponent += 2; value >>= 2; }
            if ((value >> 1) != 0) { exponent += 1; }
            return exponent;
        }
        /// <summary>ceil(log2(value))。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>0-64；输入为 0 时返回 -1。</returns>
        [[nodiscard]] static Int32 Ceil(UInt64 value) noexcept
        {
            if (value == 0) { return -1; }
            const Int32 floorValue = Floor(value);
            if (value == (static_cast<UInt64>(1) << floorValue)) { return floorValue; }
            return floorValue + 1;
        }
        /// <summary>求能够容纳 value 个元素的最少位数。</summary>
        /// <param name="value">元素个数。</param>
        /// <returns>0 返回 1，其余为 ceil(log2(value + 1))。</returns>
        [[nodiscard]] static Int32 BitsForCount(UInt64 value) noexcept
        {
            if (value == 0) { return 1; }
            return Ceil(value + 1);
        }
        /// <summary>判断是否为 2 的整数次幂。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>是 2 的幂返回 true（0 返回 false）。</returns>
        [[nodiscard]] static bool IsPowerOfTwo(UInt64 value) noexcept
        {
            return value != 0 && (value & (value - 1)) == 0;
        }
    };
}
#endif  // ASL_ALGORITHMS_LOG2FLOORFAST_H
