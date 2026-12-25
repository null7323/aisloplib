// ASL/Serialization/ZigZagCode.h
// ZigZag 有符号映射
#ifndef ASL_SERIALIZATION_ZIGZAGCODE_H
#define ASL_SERIALIZATION_ZIGZAGCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>ZigZag 有符号映射。</summary>
    class ZigZagCode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZigZagCode() = delete;
        /// <summary>把有符号整数映射为无符号 ZigZag 值。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>ZigZag 编码值。</returns>
        [[nodiscard]] static UInt64 Encode(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1) ^ static_cast<UInt64>(value >> 63);
        }
        /// <summary>把 ZigZag 值还原为有符号整数。</summary>
        /// <param name="value">ZigZag 编码值。</param>
        /// <returns>原始整数。</returns>
        [[nodiscard]] static Int64 Decode(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^ (~(value & 1ull) + 1ull));
        }
        /// <summary>ZigZag 值的绝对值通道（小负数编码为较小无符号数）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>无符号幅度。</returns>
        [[nodiscard]] static UInt64 Magnitude(Int64 value) noexcept
        {
            return Encode(value) >> 1;
        }
        /// <summary>验证编解码往返一致性。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>往返一致返回 true。</returns>
        [[nodiscard]] static bool RoundTrip(Int64 value) noexcept
        {
            return Decode(Encode(value)) == value;
        }
    };
}
#endif  // ASL_SERIALIZATION_ZIGZAGCODE_H
