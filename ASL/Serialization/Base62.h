// ============================================================================
//  ASL/Serialization/Base62.h
//  Base62 大整数编码（0-9A-Za-z）与规范解码
// ============================================================================
#ifndef ASL_SERIALIZATION_BASE62_H
#define ASL_SERIALIZATION_BASE62_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>Base62 大整数编解码器。</summary>
    class Base62 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Base62() = delete;

        /// <summary>Base62 字母表。</summary>
        /// <returns>62 字符表指针。</returns>
        [[nodiscard]] static const char* Alphabet() noexcept
        {
            return "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz";
        }

        /// <summary>把大端字节串编码为 Base62 文本。</summary>
        /// <param name="data">字节数组；空返回空串。</param>
        /// <param name="length">字节数。</param>
        /// <returns>规范 Base62 文本。</returns>
        [[nodiscard]] static String Encode(const UInt8* data, SizeType length)
        {
            if (data == nullptr || length == 0) { return String(); }
            const char* alphabet = Alphabet();
            Collections::List<UInt32> digits;
            digits.PushBack(0);
            for (SizeType index = 0; index < length; ++index)
            {
                UInt32 carry = data[index];
                for (SizeType d = 0; d < digits.Count(); ++d)
                {
                    const UInt32 value = digits[d] * 256u + carry;
                    digits[d] = value % 62u;
                    carry = value / 62u;
                }
                while (carry != 0)
                {
                    digits.PushBack(carry % 62u);
                    carry /= 62u;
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

        /// <summary>解码 Base62 文本为大端字节串。</summary>
        /// <param name="text">Base62 文本（大小写敏感）。</param>
        /// <param name="output">输出字节列表；失败时清空。</param>
        /// <returns>字符合法返回 true；空文本成功且输出为空。</returns>
        [[nodiscard]] static bool Decode(StringView text, Collections::List<UInt8>& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (text.IsEmpty()) { return true; }
            SizeType position = 0;
            while (position < text.Length() && text[position] == '0') { ++position; }
            if (position == text.Length())
            {
                output.PushBack(0);
                return true;
            }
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
                    const UInt32 value = static_cast<UInt32>(littleEndian[index]) * 62u + carry;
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

        /// <summary>判断文本是否为非空合法 Base62。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>全部字符合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                if (ValueOf(text[index]) < 0) { return false; }
            }
            return true;
        }

        /// <summary>字符转 62 进制数值。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>0-61 或 -1。</returns>
        [[nodiscard]] static int ValueOf(char ch) noexcept
        {
            if (ch >= '0' && ch <= '9') { return ch - '0'; }
            if (ch >= 'A' && ch <= 'Z') { return ch - 'A' + 10; }
            if (ch >= 'a' && ch <= 'z') { return ch - 'a' + 36; }
            return -1;
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_BASE62_H
