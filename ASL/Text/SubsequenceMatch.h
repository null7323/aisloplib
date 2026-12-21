// ASL/Text/SubsequenceMatch.h
// 子序列匹配
#ifndef ASL_TEXT_SUBSEQUENCEMATCH_H
#define ASL_TEXT_SUBSEQUENCEMATCH_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>子序列匹配工具。</summary>
    class SubsequenceMatch final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SubsequenceMatch() = delete;
        /// <summary>判断模式串是否为文本串的子序列（字符顺序一致，允许跳过）。</summary>
        /// <param name="pattern">模式串，空串视为任意文本的子序列。</param>
        /// <param name="text">目标文本。</param>
        /// <returns>匹配成功返回 true。</returns>
        [[nodiscard]] static bool IsSubsequence(StringView pattern, StringView text)
        {
            SizeType p = 0;
            for (SizeType i = 0; i < text.Length() && p < pattern.Length(); ++i)
            {
                if (text[i] == pattern[p]) { ++p; }
            }
            return p == pattern.Length();
        }
    };
}
#endif  // ASL_TEXT_SUBSEQUENCEMATCH_H
