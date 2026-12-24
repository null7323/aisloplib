// ASL/Algorithms/PalindromeCount.h
// 回文子串计数
#ifndef ASL_ALGORITHMS_PALINDROMECOUNT_H
#define ASL_ALGORITHMS_PALINDROMECOUNT_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Algorithms
{
    /// <summary>回文子串计数工具。</summary>
    class PalindromeCount final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PalindromeCount() = delete;
        /// <summary>以中心扩展法统计字符串中所有回文子串数量（含单字符）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>回文子串总数。</returns>
        [[nodiscard]] static SizeType Count(StringView text)
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType center = 0; center < textLength; ++center)
            {
                total += Expand(text, center + 1, center);
                total += Expand(text, center + 1, center + 1);
            }
            return total;
        }
    private:
        /// <summary>以 (leftLimit - 1, rightStart) 为首对向外扩展统计回文个数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="leftLimit">左半侧上界（不含）。</param>
        /// <param name="rightStart">右半侧起始下标。</param>
        /// <returns>以该中心扩展出的回文数量。</returns>
        [[nodiscard]] static SizeType Expand(StringView text, SizeType leftLimit, SizeType rightStart)
        {
            SizeType found = 0;
            while (leftLimit > 0 && rightStart < text.Length() &&
                   text[leftLimit - 1] == text[rightStart])
            {
                --leftLimit;
                ++rightStart;
                ++found;
            }
            return found;
        }
    };
}
#endif  // ASL_ALGORITHMS_PALINDROMECOUNT_H
