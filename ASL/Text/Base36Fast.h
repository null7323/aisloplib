// ============================================================================
//  ASL/Text/Base36Fast.h
//  Base36 大整数编码：字节串与 0-9a-z 文本互转（无动态大数依赖）
// ============================================================================
#ifndef ASL_TEXT_BASE36FAST_H
#define ASL_TEXT_BASE36FAST_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>Base36 编解码器（大端字节串按无符号大整数解释）。</summary>
    class Base36Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base36Fast() = delete;

        /// <summary>Base36 字符表（小写）。</summary>
        /// <returns>36 字符字母表指针。</returns>
        [[nodiscard]] static const char* Alphabet() noexcept
        {
            return "0123456789abcdefghijklmnopqrstuvwxyz";
        }

        /// <summary>把字节串编码为 Base36 文本。</summary>
        /// <param name="data">大端字节串；空或空指针返回空串。</param>
        /// <param name="length">字节数。</param>
        /// <returns>规范 Base36 文本（最小长度，零字节串为 "0"）。</returns>
        [[nodiscard]] static String Encode(const UInt8* data, SizeType length)
        {
            if (length == 0 || data == nullptr) { return String(); }
            const char* alphabet = Alphabet();
            // 小端 36 进制数字数组
            Collections::List<UInt32> digits;
            digits.PushBack(0);
            for (SizeType index = 0; index < length; ++index)
            {
                UInt32 carry = static_cast<UInt32>(data[index]);
                for (SizeType d = 0; d < digits.Count(); ++d)
                {
                    const UInt32 value = digits[d] * 256u + carry;
                    digits[d] = value % 36u;
                    carry = value / 36u;
                }
                while (carry != 0)
                {
                    digits.PushBack(carry % 36u);
                    carry /= 36u;
                }
            }
            while (digits.Count() > 1 && digits[digits.Count() - 1] == 0)
            {
                digits.RemoveAt(digits.Count() - 1);
            }
            String output;
            output.Reserve(digits.Count());
            for (SizeType index = digits.Count(); index > 0; --index)
            {
                output.PushBack(alphabet[digits[index - 1]]);
            }
            return output;
        }

        /// <summary>解码 Base36 文本为大端字节串（忽略前导零）。</summary>
        /// <param name="text">Base36 文本，大小写均可。</param>
        /// <param name="output">输出字节列表；失败时被清空。</param>
        /// <returns>字符合法返回 true；空文本成功且输出为空。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<UInt8>& output)
        {
            output.Clear();
            if (text.IsEmpty()) { return true; }
            SizeType position = 0;
            while (position < text.Length() && text[position] == '0') { ++position; }
            if (position == text.Length())
            {
                output.PushBack(0);
                return true;
            }
            // 小端字节数组
            Collections::List<UInt8> littleEndian;
            littleEndian.PushBack(0);
            for (; position < text.Length(); ++position)
            {
                const int digit = ValueOf(text[position]);
                if (digit < 0)
                {
                    output.Clear();
                    return false;
                }
                UInt32 carry = static_cast<UInt32>(digit);
                for (SizeType index = 0; index < littleEndian.Count(); ++index)
                {
                    const UInt32 value =
                        static_cast<UInt32>(littleEndian[index]) * 36u + carry;
                    littleEndian[index] = static_cast<UInt8>(value & 0xFFu);
                    carry = value >> 8;
                }
                while (carry != 0)
                {
                    littleEndian.PushBack(static_cast<UInt8>(carry & 0xFFu));
                    carry >>= 8;
                }
            }
            for (SizeType index = littleEndian.Count(); index > 0; --index)
            {
                if (output.IsEmpty() && littleEndian[index - 1] == 0) { continue; }
                output.PushBack(littleEndian[index - 1]);
            }
            if (output.IsEmpty()) { output.PushBack(0); }
            return true;
        }

        /// <summary>判断文本是否为合法 Base36（允许前导零）。</summary>
        /// <param name="text">待判定文本。</param>
        /// <returns>非空且全部字符合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                if (ValueOf(text[index]) < 0) { return false; }
            }
            return true;
        }

        /// <summary>字符对应的 36 进制数值。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>0..35；非法字符返回 -1。</returns>
        [[nodiscard]] static int ValueOf(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'a' && ch <= 'z') { return ch - 'a' + 10; }
            if (ch >= 'A' && ch <= 'Z') { return ch - 'A' + 10; }
            return -1;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_BASE36FAST_H
