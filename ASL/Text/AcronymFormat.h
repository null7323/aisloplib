// ASL/Text/AcronymFormat.h
// 词首缩写提取：每个单词的首个 ASCII 字母转大写
#ifndef ASL_TEXT_ACRONYMFORMAT_H
#define ASL_TEXT_ACRONYMFORMAT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>首字母缩写工具。</summary>
    class AcronymFormat final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AcronymFormat() = delete;
        /// <summary>提取文本中每个词的首字母组成缩写。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>缩写长度。</returns>
        static SizeType Build(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            bool atWordStart = true;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                const bool alpha = (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
                if (!alpha) { atWordStart = true; continue; }
                if (atWordStart)
                {
                    output.PushBack(ch >= 'a' && ch <= 'z' ? static_cast<char>(ch - 'a' + 'A') : ch);
                    atWordStart = false;
                }
            }
            return output.Length();
        }
    };
}
#endif  // ASL_TEXT_ACRONYMFORMAT_H
