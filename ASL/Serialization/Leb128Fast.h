// ============================================================================
//  ASL/Serialization/Leb128Fast.h
//  LEB128 变长整数编解码：无符号/有符号 SLEB128，最多 10 字节且防溢出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  DWARF 调试信息、WebAssembly 指令流与 Protobuf 风格编码使用 7 位一组
//  的变长整数表示小值。本文件提供无符号与有符号 LEB128 的精确长度、编码
//  与解码：编码前检查容量避免半写，解码到局部变量并在截断、超过 10 字节
//  或末字节载荷越界时返回 false，成功后才写回输出参数。
// ============================================================================
#ifndef ASL_SERIALIZATION_LEB128FAST_H
#define ASL_SERIALIZATION_LEB128FAST_H

#include "../Core/Types.h"

namespace ASL::Serialization
{
    /// <summary>LEB128 变长整数编码与解码工具。</summary>
    class Leb128Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Leb128Fast() = delete;

        /// <summary>计算无符号 LEB128 编码字节数。</summary>
        /// <param name="value">无符号值。</param>
        /// <returns>1..10 字节。</returns>
        [[nodiscard]] static SizeType EncodedLengthUInt(UInt64 value) noexcept
        {
            SizeType length = 0;
            do
            {
                ++length;
                value >>= 7;
            } while (value != 0);
            return length;
        }

        /// <summary>计算有符号 LEB128 编码字节数。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>1..10 字节。</returns>
        [[nodiscard]] static SizeType EncodedLengthInt(Int64 value) noexcept
        {
            SizeType length = 0;
            while (true)
            {
                ++length;
                const UInt8 byte = static_cast<UInt8>(value & 0x7F);
                value >>= 7;
                const bool done = (value == 0 && (byte & 0x40) == 0) ||
                                  (value == -1 && (byte & 0x40) != 0);
                if (done) { break; }
            }
            return length;
        }

        /// <summary>把无符号整数编码为 LEB128。</summary>
        /// <param name="value">待编码值。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="capacity">输出缓冲容量。</param>
        /// <returns>写入字节数；空指针或容量不足返回 0 且不写缓冲。</returns>
        [[nodiscard]] static SizeType EncodeUInt(UInt64 value, UInt8* output,
                                                   SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            if (EncodedLengthUInt(value) > capacity) { return 0; }
            SizeType written = 0;
            while (true)
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7F);
                value >>= 7;
                if (value != 0) { byte |= 0x80u; }
                output[written++] = byte;
                if (value == 0) { break; }
            }
            return written;
        }

        /// <summary>解码无符号 LEB128。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="value">成功时写入解码值。</param>
        /// <param name="consumed">成功时写入消耗字节数。</param>
        /// <returns>成功返回 true；截断或溢出返回 false 且不改输出。</returns>
        [[nodiscard]] static bool DecodeUInt(const UInt8* data, SizeType length,
                                               UInt64& value,
                                               SizeType& consumed) noexcept
        {
            if (data == nullptr || length == 0) { return false; }
            UInt64 result = 0;
            SizeType shift = 0;
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                if (i == 9)
                {
                    if ((byte & 0xFEu) != 0) { return false; }
                    result |= static_cast<UInt64>(byte & 0x01u) << 63;
                    value = result;
                    consumed = 10;
                    return true;
                }
                result |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0)
                {
                    value = result;
                    consumed = i + 1;
                    return true;
                }
                shift += 7;
            }
            return false;
        }

        /// <summary>把有符号整数编码为 SLEB128。</summary>
        /// <param name="value">待编码值。</param>
        /// <param name="output">输出字节缓冲。</param>
        /// <param name="capacity">输出缓冲容量。</param>
        /// <returns>写入字节数；空指针或容量不足返回 0 且不写缓冲。</returns>
        [[nodiscard]] static SizeType EncodeInt(Int64 value, UInt8* output,
                                                  SizeType capacity) noexcept
        {
            if (output == nullptr || capacity == 0) { return 0; }
            if (EncodedLengthInt(value) > capacity) { return 0; }
            SizeType written = 0;
            while (true)
            {
                UInt8 byte = static_cast<UInt8>(value & 0x7F);
                value >>= 7;
                const bool done = (value == 0 && (byte & 0x40) == 0) ||
                                  (value == -1 && (byte & 0x40) != 0);
                if (!done) { byte |= 0x80u; }
                output[written++] = byte;
                if (done) { break; }
            }
            return written;
        }

        /// <summary>解码有符号 SLEB128。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">输入字节数。</param>
        /// <param name="value">成功时写入解码值。</param>
        /// <param name="consumed">成功时写入消耗字节数。</param>
        /// <returns>成功返回 true；截断或格式非法返回 false 且不改输出。</returns>
        [[nodiscard]] static bool DecodeInt(const UInt8* data, SizeType length,
                                              Int64& value,
                                              SizeType& consumed) noexcept
        {
            if (data == nullptr || length == 0) { return false; }
            UInt64 result = 0;
            SizeType shift = 0;
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                const UInt32 payload = static_cast<UInt32>(byte & 0x7Fu);
                if (i == 9)
                {
                    if ((byte & 0x80u) != 0) { return false; }
                    if (payload != 0x00u && payload != 0x7Fu) { return false; }
                    if (payload == 0x7Fu) { result |= (1ull << 63); }
                    value = static_cast<Int64>(result);
                    consumed = 10;
                    return true;
                }
                result |= static_cast<UInt64>(payload) << shift;
                if ((byte & 0x80u) == 0)
                {
                    if ((byte & 0x40u) != 0 && shift + 7 < 64)
                    {
                        result |= (~0ull << (shift + 7));
                    }
                    value = static_cast<Int64>(result);
                    consumed = i + 1;
                    return true;
                }
                shift += 7;
            }
            return false;
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_LEB128FAST_H
