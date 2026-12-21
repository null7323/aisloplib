// ASL/Serialization/ZigZagCodec.h
// ZigZag 有符号变长编码映射
#ifndef ASL_SERIALIZATION_ZIGZAGCODEC_H
#define ASL_SERIALIZATION_ZIGZAGCODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>ZigZag 有符号变长编码映射工具。</summary>
    class ZigZagCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ZigZagCodec() = delete;
        /// <summary>将有符号 32 位整数映射为无符号 ZigZag 编码值。</summary>
        /// <param name="value">有符号整数。</param>
        /// <returns>无符号编码值。</returns>
        [[nodiscard]] static UInt32 Encode(Int32 value)
        {
            return (static_cast<UInt32>(value) << 1) ^ static_cast<UInt32>(value >> 31);
        }
        /// <summary>将 ZigZag 无符号值还原为有符号 32 位整数。</summary>
        /// <param name="encoded">无符号编码值。</param>
        /// <returns>原始有符号整数。</returns>
        [[nodiscard]] static Int32 Decode(UInt32 encoded)
        {
            return static_cast<Int32>((encoded >> 1) ^ (~(encoded & 1u) + 1u));
        }
    };
}
#endif  // ASL_SERIALIZATION_ZIGZAGCODEC_H
