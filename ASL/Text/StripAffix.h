// ASL/Text/StripAffix.h
// 前后缀剥离
#ifndef ASL_TEXT_STRIPAFFIX_H
#define ASL_TEXT_STRIPAFFIX_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>前后缀剥离工具。</summary>
    class StripAffix final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        StripAffix() = delete;
        /// <summary>剥离文本首部匹配的前缀与尾部匹配的后缀，返回剩余视图。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="prefix">前缀，空串表示不处理前缀。</param>
        /// <param name="suffix">后缀，空串表示不处理后缀。</param>
        /// <param name="inner">输出剩余视图。</param>
        /// <returns>至少剥离了一侧返回 true。</returns>
        [[nodiscard]] static bool Strip(StringView text, StringView prefix, StringView suffix,
                                        StringView& inner)
        {
            inner = text;
            SizeType start = 0;
            SizeType end = text.Length();
            bool changed = false;
            if (!prefix.IsEmpty() && prefix.Length() <= text.Length() && MatchesAt(text, 0, prefix))
            {
                start = prefix.Length();
                changed = true;
            }
            if (!suffix.IsEmpty() && suffix.Length() <= end - start &&
                MatchesEnd(text, end, suffix))
            {
                end -= suffix.Length();
                changed = true;
            }
            if (changed) { inner = text.SubView(start, end - start); }
            return changed;
        }
    private:
        /// <summary>判断从指定偏移开始是否匹配目标文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="offset">起始偏移。</param>
        /// <param name="target">目标文本。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchesAt(StringView text, SizeType offset, StringView target)
        {
            const SizeType targetLength = target.Length();
            for (SizeType i = 0; i < targetLength; ++i)
            {
                if (text[offset + i] != target[i]) { return false; }
            }
            return true;
        }
        /// <summary>判断在 end 结束处是否匹配目标后缀。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="end">结束偏移（不含）。</param>
        /// <param name="target">目标后缀。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchesEnd(StringView text, SizeType end, StringView target)
        {
            const SizeType start = end - target.Length();
            const SizeType targetLength = target.Length();
            for (SizeType i = 0; i < targetLength; ++i)
            {
                if (text[start + i] != target[i]) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_TEXT_STRIPAFFIX_H
