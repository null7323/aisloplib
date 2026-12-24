// ASL/Text/AsciiWordCount.h
// ASCII 单词计数
#ifndef ASL_TEXT_ASCIIWORDCOUNT_H
#define ASL_TEXT_ASCIIWORDCOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 单词计数工具。</summary>
    class AsciiWordCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AsciiWordCount() = delete;
        /// <summary>统计由 ASCII 空白分隔的非空片段数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>单词数量。</returns>
        [[nodiscard]] static SizeType Count(StringView text)
        {
            SizeType words = 0;
            bool inWord = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                const bool space = ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
                if (!space && !inWord) { ++words; inWord = true; }
                else if (space) { inWord = false; }
            }
            return words;
        }
    };
}
#endif  // ASL_TEXT_ASCIIWORDCOUNT_H
