// ============================================================================
//  ASL/Serialization/JsonNumberFast.h
//  JSON 数字严格解析与整数快速格式化：无区域设置依赖 + 单遍文法校验
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  JSON 只接受 [-?][0|[1-9][0-9]*](.[0-9]+)?([eE][+-]?[0-9]+)? 形式，
//  而系统 strtod 会接受前导空白、+ 号、inf/nan 且受 locale 小数点影响。
//  本文件手工校验 JSON 文法并累加尾数/指数，拒绝所有非规范形式；整数
//  写出直接逆序取位到栈缓冲，避免 snprintf 格式解析与分配。
// ============================================================================
#ifndef ASL_SERIALIZATION_JSONNUMBERFAST_H
#define ASL_SERIALIZATION_JSONNUMBERFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>JSON 数字解析与整数格式化快速路径。</summary>
    class JsonNumberFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonNumberFast() = delete;

        /// <summary>按 JSON 数字文法解析为 double。</summary>
        /// <param name="text">候选数字文本（整串必须完全匹配）。</param>
        /// <param name="value">成功时写入结果；失败保持不变。</param>
        /// <returns>文法合法且未上溢返回 true；非法、空白、前导零或上溢返回 false。</returns>
        [[nodiscard]] static bool Parse(StringView text, double& value) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0) { return false; }
            SizeType pos = 0;
            bool negative = false;
            if (text[pos] == '-')
            {
                negative = true;
                ++pos;
            }
            if (pos >= length) { return false; }
            double mantissa = 0.0;
            SizeType significant = 0;
            if (text[pos] == '0')
            {
                ++pos;
                if (pos < length && text[pos] >= '0' && text[pos] <= '9') { return false; }
            }
            else if (text[pos] >= '1' && text[pos] <= '9')
            {
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (significant < 19)
                    {
                        mantissa = mantissa * 10.0 + static_cast<double>(text[pos] - '0');
                        ++significant;
                        if (mantissa != 0.0) { /* 计数仅用于尾数截断 */ }
                    }
                    ++pos;
                }
            }
            else
            {
                return false;
            }
            int fractionDigits = 0;
            if (pos < length && text[pos] == '.')
            {
                ++pos;
                if (pos >= length || text[pos] < '0' || text[pos] > '9') { return false; }
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (significant < 19)
                    {
                        mantissa = mantissa * 10.0 + static_cast<double>(text[pos] - '0');
                        ++significant;
                    }
                    ++fractionDigits;
                    ++pos;
                }
            }
            int exponent = 0;
            if (pos < length && (text[pos] == 'e' || text[pos] == 'E'))
            {
                ++pos;
                bool expNegative = false;
                if (pos < length && (text[pos] == '+' || text[pos] == '-'))
                {
                    expNegative = text[pos] == '-';
                    ++pos;
                }
                if (pos >= length || text[pos] < '0' || text[pos] > '9') { return false; }
                while (pos < length && text[pos] >= '0' && text[pos] <= '9')
                {
                    if (exponent < 10000)
                    {
                        exponent = exponent * 10 + (text[pos] - '0');
                    }
                    ++pos;
                }
                if (expNegative) { exponent = -exponent; }
            }
            if (pos != length) { return false; }
            int totalExponent = exponent - fractionDigits;
            if (totalExponent > 308) { return false; }
            double result = mantissa;
            if (totalExponent > 0)
            {
                while (totalExponent > 0)
                {
                    const int step = totalExponent > 22 ? 22 : totalExponent;
                    result *= PowersOfTen()[step];
                    totalExponent -= step;
                }
                if (result > 1.7976931348623157e308) { return false; }
            }
            else if (totalExponent < 0)
            {
                while (totalExponent < 0)
                {
                    const int step = totalExponent < -22 ? 22 : -totalExponent;
                    result /= PowersOfTen()[step];
                    totalExponent += step;
                }
            }
            value = negative ? -result : result;
            return true;
        }

        /// <summary>按 JSON 整数文法解析为 64 位有符号整数（不接受小数点与指数）。</summary>
        /// <param name="text">候选整数文本。</param>
        /// <param name="value">成功时写入结果；失败保持不变。</param>
        /// <returns>合法且未溢出返回 true。</returns>
        [[nodiscard]] static bool ParseInt64(StringView text, Int64& value) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0) { return false; }
            SizeType pos = 0;
            const bool negative = text[0] == '-';
            if (negative) { ++pos; }
            if (pos >= length) { return false; }
            if (text[pos] == '0')
            {
                ++pos;
                if (pos != length) { return false; }
                value = 0;
                return true;
            }
            if (text[pos] < '1' || text[pos] > '9') { return false; }
            const UInt64 limit = negative ? (static_cast<UInt64>(1) << 63)
                                          : ((static_cast<UInt64>(1) << 63) - 1ull);
            UInt64 result = 0;
            while (pos < length)
            {
                const char ch = text[pos];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(ch - '0');
                if (result > (limit - digit) / 10ull) { return false; }
                result = result * 10ull + digit;
                ++pos;
            }
            value = negative
                        ? (result == (static_cast<UInt64>(1) << 63)
                               ? static_cast<Int64>(-9223372036854775807LL - 1)
                               : -static_cast<Int64>(result))
                        : static_cast<Int64>(result);
            return true;
        }

        /// <summary>把十进制整数追加到目标字符串（无区域设置、无格式化开销）。</summary>
        /// <param name="value">有符号整数。</param>
        /// <param name="output">追加目标。</param>
        static void AppendInt64(Int64 value, String& output)
        {
            UInt64 magnitude = 0;
            if (value < 0)
            {
                output.PushBack('-');
                magnitude = static_cast<UInt64>(-(value + 1)) + 1ull;
            }
            else
            {
                magnitude = static_cast<UInt64>(value);
            }
            char reversed[20];
            SizeType count = 0;
            if (magnitude == 0)
            {
                reversed[count++] = '0';
            }
            else
            {
                while (magnitude != 0)
                {
                    reversed[count++] = static_cast<char>('0' + (magnitude % 10));
                    magnitude /= 10;
                }
            }
            output.Reserve(output.Length() + count);
            while (count > 0) { output.PushBack(reversed[--count]); }
        }

        /// <summary>格式化为独立十进制字符串。</summary>
        /// <param name="value">有符号整数。</param>
        /// <returns>十进制文本。</returns>
        [[nodiscard]] static String FormatInt64(Int64 value)
        {
            String output;
            AppendInt64(value, output);
            return output;
        }

    private:
        static const double* PowersOfTen() noexcept
        {
            static const double table[23] = {
                1e0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6, 1e7, 1e8, 1e9, 1e10, 1e11,
                1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
            };
            return table;
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_JSONNUMBERFAST_H
