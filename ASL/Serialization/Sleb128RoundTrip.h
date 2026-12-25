// ASL/Serialization/Sleb128RoundTrip.h
// 有符号 LEB128 往返
#ifndef ASL_SERIALIZATION_SLEB128ROUNDTRIP_H
#define ASL_SERIALIZATION_SLEB128ROUNDTRIP_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>有符号 LEB128 往返。</summary>
    class Sleb128RoundTrip final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Sleb128RoundTrip() = delete;
        /// <summary>把整数编码为 LEB128 字节流。</summary>
        /// <param name="value">输入整数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        [[nodiscard]] static SizeType Encode(Int64 value, UInt8* output, SizeType capacity) noexcept
        {
                if (output == nullptr || capacity < 10) { return 0; }
                SizeType written = 0;
                UInt64 zz = (static_cast<UInt64>(value) << 1) ^ static_cast<UInt64>(value >> 63); while (zz >= 0x80ull) { output[written++] = static_cast<UInt8>((zz & 0x7Full) | 0x80ull); zz >>= 7; } output[written++] = static_cast<UInt8>(zz);
                return written;
        }
        /// <summary>解码 LEB128 字节流。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">输出整数。</param>
        /// <returns>消费字节数；失败返回 0。</returns>
        static SizeType Decode(const UInt8* data, SizeType length, Int64& value) noexcept
        {
                value = 0;
                if (data == nullptr || length == 0) { return 0; }
                SizeType i = 0; UInt64 result = 0; SizeType shift = 0;
                UInt64 zz = 0; while (i < length && i < 10) { const UInt8 b = data[i++]; zz |= static_cast<UInt64>(b & 0x7Fu) << shift; if ((b & 0x80u) == 0) { value = static_cast<Int64>((zz >> 1) ^ (~(zz & 1ull) + 1ull)); return i; } shift += 7; } return 0;
        }
        /// <summary>验证编解码往返一致性（使用栈缓冲）。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>往返一致返回 true。</returns>
        [[nodiscard]] static bool RoundTrip(Int64 value) noexcept
        {
                UInt8 buffer[10] = {};
                const SizeType used = Encode(value, buffer, 10);
                Int64 decoded = 0;
                return used > 0 && Decode(buffer, used, decoded) == used && decoded == value;
        }
        /// <summary>计算编码后字节数。</summary>
        /// <param name="value">输入整数。</param>
        /// <returns>字节数。</returns>
        [[nodiscard]] static SizeType EncodedSize(Int64 value) noexcept
        {
                UInt8 buffer[10] = {};
                return Encode(value, buffer, 10);
        }
    };
}
#endif  // ASL_SERIALIZATION_SLEB128ROUNDTRIP_H
