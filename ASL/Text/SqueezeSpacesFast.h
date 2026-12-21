// ============================================================================
//  ASL/Text/SqueezeSpacesFast.h
//  空白折叠与词数统计：连续空白压成单空格，可选去首尾
// ============================================================================
#ifndef ASL_TEXT_SQUEEZESPACESFAST_H
#define ASL_TEXT_SQUEEZESPACESFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 空白折叠、词数统计与空文本判断。</summary>
    class SqueezeSpacesFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SqueezeSpacesFast() = delete;

        /// <summary>是否为 ASCII 空白（空格、制表、回车、换行、垂直制表、换页）。</summary>
        /// <param name="ch">输入字节。</param>
        /// <returns>是空白返回 true。</returns>
        [[nodiscard]] static bool IsSpace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' ||
                   ch == '\v' || ch == '\f';
        }

        /// <summary>折叠连续 ASCII 空白为单个空格。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="trim">是否去除首尾空白。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType Squeeze(StringView text, String& output,
                                               bool trim = true)
        {
            output.Clear();
            bool pendingSpace = false;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                if (IsSpace(text[index]))
                {
                    pendingSpace = true;
                    continue;
                }
                if (pendingSpace)
                {
                    if (!(trim && output.IsEmpty())) { output.PushBack(' '); }
                    pendingSpace = false;
                }
                output.PushBack(text[index]);
            }
            if (pendingSpace && !trim) { output.PushBack(' '); }
            return output.Length();
        }

        /// <summary>统计以 ASCII 空白分隔的词数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>词数（连续空白不重复计数）。</returns>
        [[nodiscard]] static SizeType CountWords(StringView text) noexcept
        {
            SizeType count = 0;
            bool inside = false;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                if (IsSpace(text[index]))
                {
                    inside = false;
                }
                else if (!inside)
                {
                    inside = true;
                    ++count;
                }
            }
            return count;
        }

        /// <summary>判断文本是否全为空白（空串视为空白）。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>全为空白返回 true。</returns>
        [[nodiscard]] static bool IsBlank(StringView text) noexcept
        {
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                if (!IsSpace(text[index])) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_SQUEEZESPACESFAST_H
