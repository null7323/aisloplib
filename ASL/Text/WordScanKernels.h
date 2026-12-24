// ASL/Text/WordScanKernels.h
// ASCII 单词边界扫描内核
#ifndef ASL_TEXT_WORDSCANKERNELS_H
#define ASL_TEXT_WORDSCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>ASCII 单词边界扫描内核内核。</summary>
    class WordScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WordScanKernels() = delete;
        /// <summary>判断 ASCII 字母或数字。</summary>
        /// <param name="ch">待判断字符。</param>
        /// <returns>属于单词字符返回 true。</returns>
        [[nodiscard]] static bool IsWordChar(char ch) noexcept
        {
            return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z');
        }
        /// <summary>统计连续单词段数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>单词数量。</returns>
        [[nodiscard]] static SizeType CountWords(StringView text) noexcept
        {
            SizeType count = 0;
            bool inWord = false;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const bool now = IsWordChar(text[i]);
                if (now && !inWord) { ++count; }
                inWord = now;
            }
            return count;
        }
        /// <summary>获取零基第 index 个单词的边界。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="index">单词序号。</param>
        /// <param name="start">输出起始偏移。</param>
        /// <param name="length">输出长度。</param>
        /// <returns>存在该单词返回 true。</returns>
        [[nodiscard]] static bool WordBounds(StringView text, SizeType index, SizeType& start, SizeType& length) noexcept
        {
            start = 0; length = 0;
            SizeType current = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                while (i < text.Length() && !IsWordChar(text[i])) { ++i; }
                if (i >= text.Length()) { break; }
                const SizeType begin = i;
                while (i < text.Length() && IsWordChar(text[i])) { ++i; }
                if (current == index) { start = begin; length = i - begin; return true; }
                ++current;
            }
            return false;
        }
        /// <summary>求最长单词长度。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>最长单词字节数。</returns>
        [[nodiscard]] static SizeType LongestWordLength(StringView text) noexcept
        {
            SizeType best = 0, i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                while (i < text.Length() && !IsWordChar(text[i])) { ++i; }
                const SizeType begin = i;
                while (i < text.Length() && IsWordChar(text[i])) { ++i; }
                if (i - begin > best) { best = i - begin; }
            }
            return best;
        }
    };
}
#endif  // ASL_TEXT_WORDSCANKERNELS_H
