// ============================================================================
//  ASL/Text/SentenceCase.h
//  句首大写：每个句子首个字母大写，其余字符保持原样
// ============================================================================
#ifndef ASL_TEXT_SENTENCECASE_H
#define ASL_TEXT_SENTENCECASE_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>英文句首大写转换。</summary>
    class SentenceCase final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SentenceCase() = delete;

        /// <summary>把每个句子首个 ASCII 字母转为大写。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Apply(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool startOfSentence = true;
            const SizeType textLength = text.Length();
            for (SizeType index = 0; index < textLength; ++index)
            {
                char ch = text[index];
                if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z'))
                {
                    if (startOfSentence)
                    {
                        if (ch >= 'a' && ch <= 'z')
                        {
                            ch = static_cast<char>(ch - 'a' + 'A');
                        }
                        startOfSentence = false;
                    }
                }
                else if (ch == '.' || ch == '!' || ch == '?')
                {
                    startOfSentence = true;
                }
                output.PushBack(ch);
            }
            return output.Length();
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_SENTENCECASE_H
