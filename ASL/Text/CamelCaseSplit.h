// ASL/Text/CamelCaseSplit.h
// 驼峰命名分词工具
#ifndef ASL_TEXT_CAMELCASESPLIT_H
#define ASL_TEXT_CAMELCASESPLIT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>驼峰命名分词工具内核。</summary>
    class CamelCaseSplit final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CamelCaseSplit() = delete;
        /// <summary>判断大写字母。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>为大写返回 true。</returns>
        [[nodiscard]] static bool IsUpper(char ch) noexcept
        {
            return ch >= 'A' && ch <= 'Z';
        }
        /// <summary>按大小写与数字边界拆分驼峰标识符。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="words">输出词数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>词数，容量不足返回 0。</returns>
        static SizeType Split(StringView text, String* words, SizeType capacity)
        {
            SizeType count = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                while (i < text.Length() && !((text[i] >= 'a' && text[i] <= 'z') ||
                                              (text[i] >= 'A' && text[i] <= 'Z') ||
                                              (text[i] >= '0' && text[i] <= '9'))) { ++i; }
                if (i >= text.Length()) { break; }
                if (count >= capacity) { return 0; }
                String word;
                const SizeType start = i;
                ++i;
                while (i < text.Length())
                {
                    const char cur = text[i];
                    const bool alnum = (cur >= 'a' && cur <= 'z') || (cur >= 'A' && cur <= 'Z') ||
                                       (cur >= '0' && cur <= '9');
                    if (!alnum) { break; }
                    const char prev = text[i - 1];
                    const bool boundary = (IsUpper(cur) && !(IsUpper(prev) && i + 1 < text.Length() && IsUpper(text[i + 1]))) ||
                                          (cur >= '0' && cur <= '9' && !(prev >= '0' && prev <= '9')) ||
                                          (prev >= '0' && prev <= '9' && IsUpper(cur));
                    if (boundary && i > start) { break; }
                    ++i;
                }
                for (SizeType k = start; k < i; ++k) { word.PushBack(text[k]); }
                words[count++] = word;
            }
            return count;
        }
        /// <summary>拆分后转小写并用分隔符连接。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="separator">分隔符。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType JoinLower(StringView text, char separator, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            String words[32];
            const SizeType count = Split(text, words, 32);
            for (SizeType i = 0; i < count; ++i)
            {
                if (i > 0) { output.PushBack(separator); }
                for (SizeType j = 0; j < words[i].Length(); ++j)
                {
                    char ch = words[i][j];
                    if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                    output.PushBack(ch);
                }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_CAMELCASESPLIT_H
