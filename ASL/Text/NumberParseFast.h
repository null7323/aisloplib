// ============================================================================
//  ASL/Text/NumberParseFast.h
//  十进制/十六进制整数查表解析：零分配、逐位溢出检测
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  通用词法转换在短整数上要构造临时缓冲并调用系统转换函数；
//  协议头、配置项、索引字段的解析却要求严格整串消费、无空白、可预测溢出。
//  本文件用 256 项数字值表把"判数字 + 取值"合成一次查表，循环内只做
//  无符号乘加与上限比较，失败时绝不修改输出参数。
// ============================================================================
#ifndef ASL_TEXT_NUMBERPARSEFAST_H
#define ASL_TEXT_NUMBERPARSEFAST_H

#include "../Core/Types.h"
#include "../String.h"

#include <limits>

namespace ASL::Text
{
    /// <summary>严格整数文本解析快速路径。</summary>
    class NumberParseFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NumberParseFast() = delete;

    private:
        [[nodiscard]] static StringView SkipLeadingSpace(StringView text) noexcept
        {
            SizeType i = 0;
            while (i < text.Length())
            {
                const unsigned char code = static_cast<unsigned char>(text[i]);
                if (code != 0x20u && (code < 0x09u || code > 0x0Du)) { break; }
                ++i;
            }
            return text.SubView(i);
        }

    public:
        /// <summary>返回 256 项十进制数字值表（非数字为 0xFF）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* DecimalDigitTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0xFFu; }
                    for (int i = '0'; i <= '9'; ++i)
                    {
                        values[i] = static_cast<UInt8>(i - '0');
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>返回 256 项十六进制数字值表（非十六进制数字为 0xFF）。</summary>
        /// <returns>只读表指针。</returns>
        [[nodiscard]] static const UInt8* HexDigitTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0xFFu; }
                    for (int i = '0'; i <= '9'; ++i)
                    {
                        values[i] = static_cast<UInt8>(i - '0');
                    }
                    for (int i = 'a'; i <= 'f'; ++i)
                    {
                        values[i] = static_cast<UInt8>(i - 'a' + 10);
                    }
                    for (int i = 'A'; i <= 'F'; ++i)
                    {
                        values[i] = static_cast<UInt8>(i - 'A' + 10);
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>解析无符号十进制整数（允许前导 ASCII 空白与单个 +，与 LexicalCast 一致）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">成功时写入结果，失败保持不变。</param>
        /// <returns>整串合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool TryParseUInt64(StringView text, UInt64& output) noexcept
        {
            text = SkipLeadingSpace(text);
            if (!text.IsEmpty() && text[0] == '+') { text = text.SubView(1); }
            if (text.IsEmpty()) { return false; }
            const UInt8* table = DecimalDigitTable();
            UInt64 value = 0;
            constexpr UInt64 limit = static_cast<UInt64>(-1);
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                const UInt8 digit = table[static_cast<unsigned char>(text[i])];
                if (digit == 0xFFu) { return false; }
                if (value > (limit - digit) / 10u) { return false; }
                value = value * 10u + digit;
            }
            output = value;
            return true;
        }

        /// <summary>解析有符号十进制整数（允许前导 ASCII 空白与 +/-，与 LexicalCast 一致）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">成功时写入结果，失败保持不变。</param>
        /// <returns>整串合法且在 Int64 范围内返回 true。</returns>
        [[nodiscard]] static bool TryParseInt64(StringView text, Int64& output) noexcept
        {
            text = SkipLeadingSpace(text);
            if (text.IsEmpty()) { return false; }
            SizeType start = 0;
            bool negative = false;
            if (text[0] == '-' || text[0] == '+')
            {
                negative = text[0] == '-';
                start = 1;
            }
            if (start >= text.Length()) { return false; }
            const UInt8* table = DecimalDigitTable();
            const UInt64 limit = negative ? (static_cast<UInt64>(1) << 63)
                                          : ((static_cast<UInt64>(1) << 63) - 1u);
            UInt64 value = 0;
            for (SizeType i = start; i < text.Length(); ++i)
            {
                const UInt8 digit = table[static_cast<unsigned char>(text[i])];
                if (digit == 0xFFu) { return false; }
                if (value > (limit - digit) / 10u) { return false; }
                value = value * 10u + digit;
            }
            output = negative
                         ? (value == (static_cast<UInt64>(1) << 63)
                                ? std::numeric_limits<Int64>::min()
                                : -static_cast<Int64>(value))
                         : static_cast<Int64>(value);
            return true;
        }

        /// <summary>解析 32 位有符号十进制整数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">成功时写入结果，失败保持不变。</param>
        /// <returns>整串合法且在 Int32 范围内返回 true。</returns>
        [[nodiscard]] static bool TryParseInt32(StringView text, Int32& output) noexcept
        {
            Int64 value = 0;
            if (!TryParseInt64(text, value)) { return false; }
            if (value < -2147483648LL || value > 2147483647LL) { return false; }
            output = static_cast<Int32>(value);
            return true;
        }

        /// <summary>解析十六进制整数（可选 0x/0X 前缀，不允许空白与符号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">成功时写入结果，失败保持不变。</param>
        /// <returns>整串合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool TryParseHex64(StringView text, UInt64& output) noexcept
        {
            SizeType start = 0;
            if (text.Length() >= 2 && text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
            {
                start = 2;
            }
            if (start >= text.Length()) { return false; }
            const UInt8* table = HexDigitTable();
            UInt64 value = 0;
            constexpr UInt64 limit = static_cast<UInt64>(-1);
            for (SizeType i = start; i < text.Length(); ++i)
            {
                const UInt8 digit = table[static_cast<unsigned char>(text[i])];
                if (digit == 0xFFu) { return false; }
                if (value > (limit - digit) / 16u) { return false; }
                value = value * 16u + digit;
            }
            output = value;
            return true;
        }

        /// <summary>解析失败时返回回退值的有符号整数读取。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="fallback">解析失败时返回的值。</param>
        /// <returns>解析结果或 fallback。</returns>
        [[nodiscard]] static Int64 ParseInt64Or(StringView text,
                                                Int64 fallback) noexcept
        {
            Int64 value = fallback;
            return TryParseInt64(text, value) ? value : fallback;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_NUMBERPARSEFAST_H
