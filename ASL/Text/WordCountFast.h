// ASL/Text/WordCountFast.h
// 词数统计
#ifndef ASL_TEXT_WORDCOUNTFAST_H
#define ASL_TEXT_WORDCOUNTFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>ASCII 文本的词数、行数与最长词长度统计。</summary>
    /// <remarks>
    /// 空白只认空格、制表、换行、回车、垂直制表与换页六种字节，
    /// 词数按"从空白进入词"计次，所以连续多个空白不会被重复计数；
    /// 行数把末尾换行视为上一行的结束，不额外产生空行。
    /// </remarks>
    class WordCountFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordCountFast() = delete;
        /// <summary>统计空白分隔的词数。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>词数；空指针返回 0。</returns>
        [[nodiscard]] static SizeType Count(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType words = 0;
            bool inside = false;
            for (SizeType index = 0; index < length; ++index)
            {
                if (IsSpace(data[index]))
                {
                    inside = false;
                }
                else if (!inside)
                {
                    inside = true;
                    ++words;
                }
            }
            return words;
        }
        /// <summary>统计行数。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>行数；空指针或零长度返回 0。</returns>
        [[nodiscard]] static SizeType CountLines(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            SizeType lines = 1;
            for (SizeType index = 0; index < length; ++index)
            {
                if (data[index] == '\n') { ++lines; }
            }
            if (data[length - 1] == '\n') { --lines; }
            return lines;
        }
        /// <summary>求最长单词的字节长度。</summary>
        /// <param name="data">文本字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>最长词长度；全是空白或空指针返回 0。</returns>
        [[nodiscard]] static SizeType LongestWordLength(const Byte* data, SizeType length) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType longest = 0;
            SizeType current = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                if (IsSpace(data[index]))
                {
                    current = 0;
                }
                else
                {
                    ++current;
                    if (current > longest) { longest = current; }
                }
            }
            return longest;
        }
    private:
        static bool IsSpace(Byte value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\n' || value == '\r' ||
                   value == '\v' || value == '\f';
        }
    };
}
#endif  // ASL_TEXT_WORDCOUNTFAST_H
