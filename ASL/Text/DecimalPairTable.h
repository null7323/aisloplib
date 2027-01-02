// ASL/Text/DecimalPairTable.h
// 两位十进制查表整数格式化
#ifndef ASL_TEXT_DECIMALPAIRTABLE_H
#define ASL_TEXT_DECIMALPAIRTABLE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>整数转十进制文本（两位一组查表）。</summary>
    /// <remarks>
    /// 先把 200 项的 "00".."99" 两字符表按从低位到高位倒序写入，
    /// 再整体反转，避免逐位除法与取模的乘法链。
    /// </remarks>
    class DecimalPairTable final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DecimalPairTable() = delete;
        /// <summary>估算十进制位数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>位数（0 记 1 位）。</returns>
        [[nodiscard]] static SizeType DigitCount(UInt32 value) noexcept
        {
            SizeType digits = 1;
            while (value >= 10)
            {
                value /= 10;
                ++digits;
            }
            return digits;
        }
        /// <summary>把无符号整数格式化为十进制文本。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>十进制字符串。</returns>
        [[nodiscard]] static String Format(UInt32 value)
        {
            char buffer[10];
            SizeType length = 0;
            if (value < 10)
            {
                buffer[length++] = static_cast<char>('0' + value);
            }
            else
            {
                while (value >= 100)
                {
                    const UInt32 pair = value % 100;
                    value /= 100;
                    const char* digits = Pairs() + pair * 2;
                    buffer[length++] = digits[1];
                    buffer[length++] = digits[0];
                }
                if (value < 10)
                {
                    buffer[length++] = static_cast<char>('0' + value);
                }
                else
                {
                    const char* digits = Pairs() + value * 2;
                    buffer[length++] = digits[1];
                    buffer[length++] = digits[0];
                }
            }
            String result;
            result.ResizeUninitialized(length);
            for (SizeType i = 0; i < length; ++i)
            {
                result[i] = buffer[length - 1 - i];
            }
            return result;
        }
        /// <summary>把整数写入调用方缓冲。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="output">输出缓冲，建议至少 10 字节。</param>
        /// <param name="capacity">缓冲容量。</param>
        /// <returns>写入的字符数；容量不足返回 0。</returns>
        static SizeType FormatInto(UInt32 value, char* output, SizeType capacity) noexcept
        {
            const String text = Format(value);
            if (output == nullptr || capacity < text.Length()) { return 0; }
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                output[i] = text[i];
            }
            return text.Length();
        }
    private:
        /// <summary>两位十进制字符表（200 字节）。</summary>
        /// <returns>表首指针。</returns>
        [[nodiscard]] static const char* Pairs() noexcept
        {
            static const char kPairs[] =
                "00010203040506070809"
                "10111213141516171819"
                "20212223242526272829"
                "30313233343536373839"
                "40414243444546474849"
                "50515253545556575859"
                "60616263646566676869"
                "70717273747576777879"
                "80818283848586878889"
                "90919293949596979899";
            return kPairs;
        }
    };
}
#endif  // ASL_TEXT_DECIMALPAIRTABLE_H
