// ASL/Text/NumberScanKernels.h
// 十进制数字扫描与格式化内核
#ifndef ASL_TEXT_NUMBERSCANKERNELS_H
#define ASL_TEXT_NUMBERSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>十进制数字扫描与格式化内核工具。</summary>
    class NumberScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        NumberScanKernels() = delete;
        /// <summary>解析无符号 64 位十进制整数（仅数字、溢出检查）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ParseUInt64(StringView text, UInt64& value) noexcept
        {
            value = 0;
            if (text.IsEmpty()) { return false; }
            UInt64 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (result > (0xFFFFFFFFFFFFFFFFull - digit) / 10ull) { return false; }
                result = result * 10ull + digit;
            }
            value = result;
            return true;
        }
        /// <summary>解析有符号 64 位十进制整数（可选正负号）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(StringView text, Int64& value) noexcept
        {
            value = 0;
            if (text.IsEmpty()) { return false; }
            SizeType index = 0;
            bool negative = false;
            if (text[0] == '-' || text[0] == '+')
            {
                negative = text[0] == '-';
                index = 1;
            }
            if (index >= text.Length()) { return false; }
            const UInt64 limit = negative ? 0x8000000000000000ull : 0x7FFFFFFFFFFFFFFFull;
            UInt64 magnitude = 0;
            for (; index < text.Length(); ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (magnitude > (limit - digit) / 10ull) { return false; }
                magnitude = magnitude * 10ull + digit;
            }
            if (negative)
            {
                value = magnitude == 0x8000000000000000ull
                    ? (-9223372036854775807ll - 1)
                    : -static_cast<Int64>(magnitude);
            }
            else { value = static_cast<Int64>(magnitude); }
            return true;
        }
        /// <summary>返回无符号十进制数字位数（0 为 1 位）。</summary>
        /// <param name="value">输入数值。</param>
        /// <returns>位数。</returns>
        [[nodiscard]] static SizeType DigitCount(UInt64 value) noexcept
        {
            SizeType digits = 1;
            while (value >= 10ull) { value /= 10ull; ++digits; }
            return digits;
        }
        /// <summary>把无符号 64 位整数格式化为十进制文本。</summary>
        /// <param name="value">输入数值。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType FormatUInt64(UInt64 value, String& output)
        {
            output.Clear();
            char buffer[24] = {};
            SizeType count = 0;
            do
            {
                buffer[count++] = static_cast<char>('0' + (value % 10ull));
                value /= 10ull;
            } while (value > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
            return output.Length();
        }
        /// <summary>判断文本非空且全部为十进制数字。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>全为数字返回 true。</returns>
        [[nodiscard]] static bool IsAllDigits(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] < '0' || text[i] > '9') { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_TEXT_NUMBERSCANKERNELS_H
