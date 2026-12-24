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
    };
}
#endif  // ASL_TEXT_ASCIIDIGITTABLE_H
