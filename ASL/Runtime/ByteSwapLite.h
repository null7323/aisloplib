// ASL/Runtime/ByteSwapLite.h
// 字节序翻转工具
#ifndef ASL_RUNTIME_BYTESWAPLITE_H
#define ASL_RUNTIME_BYTESWAPLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Runtime
{
    /// <summary>字节序翻转工具工具。</summary>
    class ByteSwapLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ByteSwapLite() = delete;
        /// <summary>翻转 16 位整数字节序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节交换后的值。</returns>
        [[nodiscard]] static UInt16 Swap16(UInt16 value) noexcept
        {
            return static_cast<UInt16>((value << 8) | (value >> 8));
        }
        /// <summary>翻转 32 位整数字节序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节交换后的值。</returns>
        [[nodiscard]] static UInt32 Swap32(UInt32 value) noexcept
        {
            return ((value & 0x000000FFu) << 24) | ((value & 0x0000FF00u) << 8) |
                   ((value & 0x00FF0000u) >> 8) | ((value & 0xFF000000u) >> 24);
        }
        /// <summary>翻转 64 位整数字节序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节交换后的值。</returns>
        [[nodiscard]] static UInt64 Swap64(UInt64 value) noexcept
        {
            return (static_cast<UInt64>(Swap32(static_cast<UInt32>(value))) << 32) |
                   static_cast<UInt64>(Swap32(static_cast<UInt32>(value >> 32)));
        }

        public:
        /// <summary>LEB128 变长编码所需字节数。</summary>
        /// <param name="value">待编码无符号整数。</param>
        /// <returns>字节数（1 到 10）。</returns>
        [[nodiscard]] static SizeType VarintSize(UInt64 value) noexcept
        {
            SizeType size = 1;
            while (value >= 0x80ull) { value >>= 7; ++size; }
            return size;
        }

        /// <summary>把无符号整数写入 LEB128 变长字节流。</summary>
        /// <param name="value">待编码整数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType VarintEncode(UInt64 value, UInt8* output, SizeType capacity) noexcept
        {
            if (output == nullptr || capacity < VarintSize(value)) { return 0; }
            SizeType written = 0;
            while (value >= 0x80ull)
            {
                output[written++] = static_cast<UInt8>((value & 0x7Full) | 0x80ull);
                value >>= 7;
            }
            output[written++] = static_cast<UInt8>(value);
            return written;
        }

        /// <summary>解码 LEB128 变长无符号整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>消费字节数；数据不完整返回 0。</returns>
        static SizeType VarintDecode(const UInt8* data, SizeType length, UInt64& value) noexcept
        {
            value = 0;
            if (data == nullptr || length == 0) { return 0; }
            UInt64 result = 0;
            SizeType shift = 0;
            for (SizeType i = 0; i < length && i < 10; ++i)
            {
                const UInt8 byte = data[i];
                result |= static_cast<UInt64>(byte & 0x7Fu) << shift;
                if ((byte & 0x80u) == 0) { value = result; return i + 1; }
                shift += 7;
            }
            return 0;
        }

        /// <summary>ZigZag + LEB128 编码有符号整数。</summary>
        /// <param name="value">待编码整数。</param>
        /// <param name="output">输出缓冲。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入字节数；容量不足返回 0。</returns>
        static SizeType SignedVarintEncode(Int64 value, UInt8* output, SizeType capacity) noexcept
        {
            const UInt64 zigzag = (static_cast<UInt64>(value) << 1) ^ static_cast<UInt64>(value >> 63);
            return VarintEncode(zigzag, output, capacity);
        }

        /// <summary>解码 ZigZag + LEB128 有符号整数。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>消费字节数；数据不完整返回 0。</returns>
        static SizeType SignedVarintDecode(const UInt8* data, SizeType length, Int64& value) noexcept
        {
            value = 0;
            UInt64 zigzag = 0;
            const SizeType used = VarintDecode(data, length, zigzag);
            if (used == 0) { return 0; }
            value = static_cast<Int64>((zigzag >> 1) ^ (~(zigzag & 1ull) + 1ull));
            return used;
        }

    };
}
#endif  // ASL_RUNTIME_BYTESWAPLITE_H
