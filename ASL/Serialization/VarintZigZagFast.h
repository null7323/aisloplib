// ASL/Serialization/VarintZigZagFast.h
// zigzag 与 varint 组合编码
#ifndef ASL_SERIALIZATION_VARINTZIGZAGFAST_H
#define ASL_SERIALIZATION_VARINTZIGZAGFAST_H
#include "../Core/Types.h"
namespace ASL::Serialization
{
    /// <summary>有符号整数的 zigzag + LEB128 编解码。</summary>
    /// <remarks>
    /// zigzag 把小的负数映射到小的无符号数（-1→1、1→2），
    /// 之后接 LEB128 即可让"接近零"的有符号值只占一个字节。
    /// </remarks>
    class VarintZigZagFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintZigZagFast() = delete;
        /// <summary>zigzag 编码。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>无符号编码。</returns>
        [[nodiscard]] static UInt64 ZigZagEncode(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1)
                ^ static_cast<UInt64>(value >> 63);
        }
        /// <summary>zigzag 解码。</summary>
        /// <param name="value">无符号编码。</param>
        /// <returns>有符号值。</returns>
        [[nodiscard]] static Int64 ZigZagDecode(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^ (~(value & 1ull) + 1ull));
        }
        /// <summary>编码有符号值到缓冲。</summary>
        /// <param name="value">有符号值。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType Write(Int64 value, Byte* output, SizeType capacity) noexcept
        {
            if (output == nullptr) { return 0; }
            UInt64 encoded = ZigZagEncode(value);
            SizeType written = 0;
            do
            {
                if (written >= capacity) { return 0; }
                Byte byte = static_cast<Byte>(encoded & 0x7Fu);
                encoded >>= 7;
                if (encoded != 0) { byte = static_cast<Byte>(byte | 0x80u); }
                output[written++] = byte;
            } while (encoded != 0);
            return written;
        }
        /// <summary>从缓冲解码有符号值。</summary>
        /// <param name="input">输入缓冲。</param>
        /// <param name="count">可用字节数。</param>
        /// <param name="value">输出有符号值。</param>
        /// <returns>消耗字节数；非法返回 0。</returns>
        static SizeType Read(const Byte* input, SizeType count, Int64& value) noexcept
        {
            value = 0;
            if (input == nullptr) { return 0; }
            UInt64 encoded = 0;
            SizeType shift = 0;
            for (SizeType i = 0; i < count && i < 10; ++i)
            {
                const Byte byte = input[i];
                encoded |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                shift += 7;
                if ((byte & 0x80u) == 0)
                {
                    value = ZigZagDecode(encoded);
                    return i + 1;
                }
            }
            return 0;
        }
        /// <summary>编码后的字节数。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>1-10。</returns>
        [[nodiscard]] static SizeType SizeOf(Int64 value) noexcept
        {
            UInt64 encoded = ZigZagEncode(value);
            SizeType size = 1;
            while (encoded >= 0x80u)
            {
                encoded >>= 7;
                ++size;
            }
            return size;
        }
    };
}
#endif  // ASL_SERIALIZATION_VARINTZIGZAGFAST_H
