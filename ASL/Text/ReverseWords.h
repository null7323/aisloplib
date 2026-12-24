// ASL/Text/ReverseWords.h
// 反转词顺序：按 ASCII 空白分词后以单空格逆序拼接
#ifndef ASL_TEXT_REVERSEWORDS_H
#define ASL_TEXT_REVERSEWORDS_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>词序反转工具。</summary>
    class ReverseWords final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReverseWords() = delete;
        /// <summary>把文本按词逆序重组。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Reverse(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            Collections::List<String> words;
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                while (i < text.Length() && IsSpace(text[i])) { ++i; }
                if (i >= text.Length()) { break; }
                SizeType end = i;
                while (end < text.Length() && !IsSpace(text[end])) { ++end; }
                String word;
                for (SizeType k = i; k < end; ++k) { word.PushBack(text[k]); }
                words.PushBack(word);
                i = end;
            }
            for (SizeType w = words.Count(); w > 0; --w)
            {
                if (w != words.Count()) { output.PushBack(' '); }
                const String& word = words[w - 1];
                for (SizeType k = 0; k < word.Length(); ++k) { output.PushBack(word[k]); }
            }
            return output.Length();
        }
    private:
        /// <summary>是否 ASCII 空白。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n';
        }
    };
}
#endif  // ASL_TEXT_REVERSEWORDS_H
