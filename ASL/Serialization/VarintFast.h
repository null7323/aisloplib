// ============================================================================
//  ASL/Serialization/VarintFast.h
//  LEB128 / Protobuf varint 快速编解码：精确长度、连续写与严格溢出校验
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  协议字段、索引表与稀疏编码大量使用 varint。通用 List<Byte> 写出会逐字节
//  检查容器容量；本文件直接写入预分配 String 字节缓冲，编码长度一次算出，
//  解码采用展开的 7 位装载循环并在第 10 字节严格校验溢出，失败不改输出。
// ============================================================================
#ifndef ASL_SERIALIZATION_VARINTFAST_H
#define ASL_SERIALIZATION_VARINTFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>无符号 LEB128（proto2/proto3 varint）快速路径。</summary>
    class VarintFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        VarintFast() = delete;

        /// <summary>计算无符号整数的 varint 字节数。</summary>
        /// <param name="value">64 位无符号值。</param>
        /// <returns>字节数，范围 1..10。</returns>
        [[nodiscard]] static SizeType EncodedLength(UInt64 value) noexcept
        {
            SizeType length = 1;
            while (value >= 0x80u) { value >>= 7; ++length; }
            return length;
        }

        /// <summary>把 varint 追加到字节字符串（精确预留一次）。</summary>
        /// <param name="value">待编码值。</param>
        /// <param name="output">字节输出（可已有前缀）。</param>
        /// <returns>追加的字节数。</returns>
        static SizeType Append(UInt64 value, String& output)
        {
            const SizeType length = EncodedLength(value);
            output.Reserve(output.Length() + length);
            const SizeType start = output.Length();
            while (value >= 0x80u)
            {
                output.PushBack(static_cast<char>((value & 0x7Fu) | 0x80u));
                value >>= 7;
            }
            output.PushBack(static_cast<char>(value));
            return output.Length() - start;
        }

        /// <summary>编码为独立字节串。</summary>
        /// <param name="value">待编码值。</param>
        /// <returns>varint 字节串。</returns>
        [[nodiscard]] static String Encode(UInt64 value)
        {
            String output;
            (void)Append(value, output);
            return output;
        }

        /// <summary>从偏移处解码一个 varint，并报告消费的字节数。</summary>
        /// <param name="input">字节输入。</param>
        /// <param name="offset">起始偏移；成功时推进到下一个字节。</param>
        /// <param name="output">成功时写入解码值，失败保持不变。</param>
        /// <returns>成功返回 true；截断、超过 10 字节或第 10 字节溢出返回 false。</returns>
        [[nodiscard]] static bool TryDecode(StringView input, SizeType& offset,
                                            UInt64& output) noexcept
        {
            UInt64 result = 0;
            SizeType pos = offset;
            for (int shift = 0; shift <= 63; shift += 7)
            {
                if (pos >= input.Length()) { return false; }
                const UInt64 byte = static_cast<UInt8>(input[pos++]);
                const UInt64 payload = byte & 0x7Fu;
                if (shift == 63)
                {
                    if (payload > 1u || (byte & 0x80u) != 0u) { return false; }
                    result |= payload << 63;
                    offset = pos;
                    output = result;
                    return true;
                }
                result |= payload << shift;
                if ((byte & 0x80u) == 0u)
                {
                    offset = pos;
                    output = result;
                    return true;
                }
            }
            return false;
        }

        /// <summary>要求整个输入恰好是一个合法 varint。</summary>
        /// <param name="input">字节输入。</param>
        /// <param name="output">成功时写入解码值，失败保持不变。</param>
        /// <returns>整串合法返回 true。</returns>
        [[nodiscard]] static bool TryDecodeAll(StringView input,
                                               UInt64& output) noexcept
        {
            SizeType offset = 0;
            UInt64 parsed = 0;
            if (!TryDecode(input, offset, parsed)) { return false; }
            if (offset != input.Length()) { return false; }
            output = parsed;
            return true;
        }

        /// <summary>ZigZag 有符号编码（将小负数映射为小无符号数）。</summary>
        /// <param name="value">有符号值。</param>
        /// <returns>无符号 ZigZag 值。</returns>
        [[nodiscard]] static UInt64 ZigZagEncode(Int64 value) noexcept
        {
            return (static_cast<UInt64>(value) << 1) ^
                   static_cast<UInt64>(value >> 63);
        }

        /// <summary>ZigZag 解码。</summary>
        /// <param name="value">无符号 ZigZag 值。</param>
        /// <returns>原始有符号值。</returns>
        [[nodiscard]] static Int64 ZigZagDecode(UInt64 value) noexcept
        {
            return static_cast<Int64>((value >> 1) ^ (~(value & 1ull) + 1ull));
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_VARINTFAST_H
