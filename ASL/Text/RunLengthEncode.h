// ASL/Text/RunLengthEncode.h
// 游程长度编码
#ifndef ASL_TEXT_RUNLENGTHENCODE_H
#define ASL_TEXT_RUNLENGTHENCODE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>游程长度编码工具。</summary>
    class RunLengthEncode final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RunLengthEncode() = delete;
        /// <summary>将连续相同字节编码为“字符 + 十进制重复次数”。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Encode(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const char ch = text[i];
                SizeType j = i + 1;
                while (j < text.Length() && text[j] == ch) { ++j; }
                output.PushBack(ch);
                char digits[24] = {};
                SizeType n = j - i, len = 0;
                do { digits[len++] = static_cast<char>('0' + (n % 10)); n /= 10; } while (n > 0);
                while (len > 0) { output.PushBack(digits[--len]); }
                i = j;
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_RUNLENGTHENCODE_H
