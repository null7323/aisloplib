// ASL/Text/WordBoundaryScan.h
// ASCII 单词边界扫描
#ifndef ASL_TEXT_WORDBOUNDARYSCAN_H
#define ASL_TEXT_WORDBOUNDARYSCAN_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>ASCII 单词边界定位与计数。</summary>
    /// <remarks>
    /// 单词字符定义为字母、数字与下划线；边界判定只看"当前是否单词字符
    /// 且前一个不是"，因此单遍扫描即可计数，不需要分词与分配。
    /// </remarks>
    class WordBoundaryScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordBoundaryScan() = delete;
        /// <summary>是否单词字符。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>是单词字符返回 true。</returns>
        [[nodiscard]] static bool IsWordChar(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z')
                || (ch >= '0' && ch <= '9') || ch == '_';
        }
        /// <summary>统计单词个数。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <returns>单词个数。</returns>
        [[nodiscard]] static SizeType CountWords(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType total = 0;
            bool previousWord = false;
            for (SizeType i = 0; i < length; ++i)
            {
                const bool current = IsWordChar(text[i]);
                if (current && !previousWord) { ++total; }
                previousWord = current;
            }
            return total;
        }
        /// <summary>从 from 起找下一个单词的起点。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="from">起始偏移。</param>
        /// <returns>单词起点；没有则返回 length。</returns>
        [[nodiscard]] static SizeType NextWordStart(const char* text, SizeType length,
                                                    SizeType from) noexcept
        {
            if (text == nullptr || from >= length) { return length; }
            SizeType index = from;
            while (index < length && !IsWordChar(text[index])) { ++index; }
            return index;
        }
        /// <summary>从 from 起找当前或下一个单词的结束位置。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <param name="from">起始偏移。</param>
        /// <returns>单词结束偏移（不含）；没有则返回 length。</returns>
        [[nodiscard]] static SizeType NextWordEnd(const char* text, SizeType length,
                                                  SizeType from) noexcept
        {
            SizeType index = NextWordStart(text, length, from);
            while (index < length && IsWordChar(text[index])) { ++index; }
            return index;
        }
        /// <summary>统计最长单词长度。</summary>
        /// <param name="text">文本。</param>
        /// <param name="length">字节数。</param>
        /// <returns>最长单词长度。</returns>
        [[nodiscard]] static SizeType LongestWord(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType best = 0;
            SizeType current = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                if (IsWordChar(text[i]))
                {
                    ++current;
                    if (current > best) { best = current; }
                }
                else
                {
                    current = 0;
                }
            }
            return best;
        }
    };
}
#endif  // ASL_TEXT_WORDBOUNDARYSCAN_H
