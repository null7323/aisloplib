// ASL/Text/ReverseWordsFast.h
// 原地翻转字符与单词
#ifndef ASL_TEXT_REVERSEWORDSFAST_H
#define ASL_TEXT_REVERSEWORDSFAST_H
#include "../Core/Types.h"
namespace ASL::Text
{
    /// <summary>原地翻转字符序列与单词顺序。</summary>
    /// <remarks>
    /// 先整体翻转、再逐个单词翻转，两步都是双指针向中间靠拢，
    /// 每个字符被交换一次，额外空间为零。"单词"以空格、制表、换行分隔，
    /// 连续分隔符之间的空段会被跳过而不产生空单词。
    /// </remarks>
    class ReverseWordsFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ReverseWordsFast() = delete;
        /// <summary>原地翻转整段字符。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>处理的字符数。</returns>
        static SizeType ReverseChars(char* text, SizeType length) noexcept
        {
            if (text == nullptr || length < 2) { return length; }
            SizeType left = 0;
            SizeType right = length - 1;
            while (left < right)
            {
                const char swap = text[left];
                text[left] = text[right];
                text[right] = swap;
                ++left;
                --right;
            }
            return length;
        }
        /// <summary>原地翻转单词顺序（单词内部字符保持原序）。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>单词个数。</returns>
        static SizeType ReverseWords(char* text, SizeType length) noexcept
        {
            if (text == nullptr || length == 0) { return 0; }
            ReverseChars(text, length);
            SizeType words = 0;
            SizeType index = 0;
            while (index < length)
            {
                while (index < length && IsSpace(text[index])) { ++index; }
                const SizeType begin = index;
                while (index < length && !IsSpace(text[index])) { ++index; }
                if (index > begin)
                {
                    ReverseChars(text + begin, index - begin);
                    ++words;
                }
            }
            return words;
        }
        /// <summary>统计单词个数。</summary>
        /// <param name="text">字符缓冲。</param>
        /// <param name="length">字符数。</param>
        /// <returns>单词个数。</returns>
        [[nodiscard]] static SizeType CountWords(const char* text, SizeType length) noexcept
        {
            if (text == nullptr) { return 0; }
            SizeType words = 0;
            bool inside = false;
            for (SizeType index = 0; index < length; ++index)
            {
                if (IsSpace(text[index]))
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
    private:
        /// <summary>判断是否为词间分隔符。</summary>
        /// <param name="value">字符。</param>
        /// <returns>是分隔符返回 true。</returns>
        static bool IsSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n' ||
                   value == '\f' || value == '\v';
        }
    };
}
#endif  // ASL_TEXT_REVERSEWORDSFAST_H
