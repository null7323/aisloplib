// ASL/Text/AsciiDigitTable.h
// 数字判定查表与快速解析
#ifndef ASL_TEXT_ASCIIDIGITTABLE_H
#define ASL_TEXT_ASCIIDIGITTABLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 数字判定与无符号整数快速解析。</summary>
    /// <remarks>
    /// 判定用一次区间比较（编译器会合成无分支的集合判断），
    /// 解析在循环内同时做溢出检查，避免解析完才发现越界。
    /// </remarks>
    class AsciiDigitTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiDigitTable() = delete;
        /// <summary>是否十进制数字。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>是数字返回 true。</returns>
        [[nodiscard]] static bool IsDigit(char ch) noexcept
        {
            return ch >= '0' && ch <= '9';
        }
        /// <summary>数字字符转数值。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>0-9；非数字返回 -1。</returns>
        [[nodiscard]] static Int32 Value(char ch) noexcept
        {
            return IsDigit(ch) ? (ch - '0') : -1;
        }
        /// <summary>解析无符号 64 位整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>解析成功返回 true；空串、非数字或溢出返回 false。</returns>
        static bool ParseUInt64(StringView text, UInt64& value) noexcept
        {
            value = 0;
            if (text.Length() == 0) { return false; }
            UInt64 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const Int32 digit = Value(text.Data()[i]);
                if (digit < 0) { return false; }
                const UInt64 scaled = result * 10ull + static_cast<UInt64>(digit);
                if (result > (~static_cast<UInt64>(0)) / 10ull
                    || scaled < result * 10ull)
                {
                    return false;
                }
                result = scaled;
            }
            value = result;
            return true;
        }
        /// <summary>解析有符号 64 位整数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool ParseInt64(StringView text, Int64& value) noexcept
        {
            value = 0;
            if (text.Length() == 0) { return false; }
            const char first = text.Data()[0];
            const bool negative = first == '-';
            const StringView digits = negative || first == '+' ? text.SubString(1) : text;
            UInt64 magnitude = 0;
            if (!ParseUInt64(digits, magnitude)) { return false; }
            if (negative)
            {
                if (magnitude > (static_cast<UInt64>(1) << 63)) { return false; }
                value = magnitude == (static_cast<UInt64>(1) << 63)
                    ? static_cast<Int64>(magnitude)
                    : -static_cast<Int64>(magnitude);
                return true;
            }
            if (magnitude > static_cast<UInt64>(~(static_cast<UInt64>(1) << 63))) { return false; }
            value = static_cast<Int64>(magnitude);
            return true;
        }
        /// <summary>统计数字字符个数。</summary>
        /// <param name="text">文本。</param>
        /// <returns>数字个数。</returns>
        [[nodiscard]] static SizeType CountDigits(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                total += IsDigit(text.Data()[i]) ? 1u : 0u;
            }
            return total;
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
#endif  // ASL_TEXT_ASCIIDIGITTABLE_H
