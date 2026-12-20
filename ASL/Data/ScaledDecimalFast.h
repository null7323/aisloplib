// ============================================================================
//  ASL/Data/ScaledDecimalFast.h
//  定点十进制解析/格式化/缩放：无浮点，精确到 10^-9 并带溢出检查
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  金额、税率、传感器读数与配置常量用二进制浮点表示会产生舍入误差。
//  本文件把 "12.34" 直接解析为按 10^scale 放大的 Int64 定点值，格式化
//  时仅用整数除法与补零，缩放时按 10 的幂精确乘除并检查溢出，全程不经过
//  浮点路径，适合账务与协议字段。
// ============================================================================
#ifndef ASL_DATA_SCALEDDECIMALFAST_H
#define ASL_DATA_SCALEDDECIMALFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Data
{
    /// <summary>Int64 定点十进制解析、格式化与比例缩放工具。</summary>
    class ScaledDecimalFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ScaledDecimalFast() = delete;

        /// <summary>把十进制文本解析为放大 10^scale 的定点整数。</summary>
        /// <param name="text">可带正负号与小数点的十进制文本，不接受空白。</param>
        /// <param name="scale">小数位数，范围 0..9。</param>
        /// <param name="output">成功时写入定点值；失败保持不变。</param>
        /// <returns>解析成功返回 true；格式非法、小数位过多或溢出返回 false。</returns>
        [[nodiscard]] static bool Parse(StringView text, UInt32 scale,
                                          Int64& output) noexcept
        {
            if (scale > 9 || text.IsEmpty()) { return false; }
            SizeType pos = 0;
            bool negative = false;
            if (text[pos] == '+' || text[pos] == '-')
            {
                negative = text[pos] == '-';
                ++pos;
            }
            if (pos >= text.Length()) { return false; }
            const UInt64 limit = 9223372036854775807ull;
            UInt64 magnitude = 0;
            UInt32 fractionDigits = 0;
            bool afterDot = false;
            bool sawDigit = false;
            while (pos < text.Length())
            {
                const char ch = text[pos];
                if (ch >= '0' && ch <= '9')
                {
                    sawDigit = true;
                    if (afterDot)
                    {
                        if (fractionDigits >= scale) { return false; }
                        ++fractionDigits;
                    }
                    const UInt32 digit = static_cast<UInt32>(ch - '0');
                    if (magnitude > (limit - digit) / 10ull) { return false; }
                    magnitude = magnitude * 10ull + digit;
                    ++pos;
                }
                else if (ch == '.' && !afterDot)
                {
                    afterDot = true;
                    ++pos;
                }
                else
                {
                    return false;
                }
            }
            if (!sawDigit) { return false; }
            while (fractionDigits < scale)
            {
                if (magnitude > limit / 10ull) { return false; }
                magnitude *= 10ull;
                ++fractionDigits;
            }
            const Int64 value = static_cast<Int64>(magnitude);
            output = negative ? -value : value;
            return true;
        }

        /// <summary>把定点整数格式化为带指定小数位的十进制文本。</summary>
        /// <param name="value">定点整数。</param>
        /// <param name="scale">小数位数，范围 0..9。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>成功返回 true；scale 超范围返回 false 且不修改输出。</returns>
        [[nodiscard]] static bool Format(Int64 value, UInt32 scale, String& output)
        {
            if (scale > 9) { return false; }
            output.Clear();
            const UInt64 magnitude = value < 0
                                   ? (0ull - static_cast<UInt64>(value))
                                   : static_cast<UInt64>(value);
            const UInt64 divisor = Pow10(scale);
            const UInt64 integerPart = magnitude / divisor;
            UInt64 fraction = magnitude % divisor;
            if (value < 0) { output.PushBack('-'); }
            char digits[24];
            SizeType digitCount = 0;
            UInt64 remaining = integerPart;
            do
            {
                digits[digitCount++] = static_cast<char>('0' + remaining % 10ull);
                remaining /= 10ull;
            } while (remaining != 0);
            output.Reserve(output.Length() + digitCount + scale + 1);
            for (SizeType i = digitCount; i > 0; --i)
            {
                output.PushBack(digits[i - 1]);
            }
            if (scale > 0)
            {
                output.PushBack('.');
                char fractionDigits[10] = {};
                for (UInt32 i = scale; i > 0; --i)
                {
                    fractionDigits[i - 1] = static_cast<char>('0' + fraction % 10ull);
                    fraction /= 10ull;
                }
                for (UInt32 i = 0; i < scale; ++i)
                {
                    output.PushBack(fractionDigits[i]);
                }
            }
            return true;
        }

        /// <summary>把定点值从一种小数位缩放到另一种小数位。</summary>
        /// <param name="value">原始定点值。</param>
        /// <param name="fromScale">原始小数位数，范围 0..9。</param>
        /// <param name="toScale">目标小数位数，范围 0..9。</param>
        /// <param name="output">成功时写入缩放结果；失败保持不变。</param>
        /// <returns>成功返回 true；小数位非法或放大溢出返回 false。</returns>
        [[nodiscard]] static bool Rescale(Int64 value, UInt32 fromScale,
                                            UInt32 toScale, Int64& output) noexcept
        {
            if (fromScale > 9 || toScale > 9) { return false; }
            if (fromScale == toScale)
            {
                output = value;
                return true;
            }
            if (toScale > fromScale)
            {
                const UInt64 factor = Pow10(toScale - fromScale);
                if (value > 0)
                {
                    if (static_cast<UInt64>(value) > 9223372036854775807ull / factor)
                    {
                        return false;
                    }
                }
                else if (value < 0)
                {
                    const UInt64 magnitude = 0ull - static_cast<UInt64>(value);
                    if (magnitude > 9223372036854775808ull / factor)
                    {
                        return false;
                    }
                }
                output = value * static_cast<Int64>(factor);
                return true;
            }
            const UInt64 factor = Pow10(fromScale - toScale);
            output = value / static_cast<Int64>(factor);
            return true;
        }

    private:
        [[nodiscard]] static UInt64 Pow10(UInt32 exponent) noexcept
        {
            UInt64 value = 1;
            for (UInt32 i = 0; i < exponent; ++i) { value *= 10ull; }
            return value;
        }
    };
}  // namespace ASL::Data

#endif  // ASL_DATA_SCALEDDECIMALFAST_H
