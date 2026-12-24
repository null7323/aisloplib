// ASL/Text/QuoteScanKernels.h
// 引号感知扫描与去引号内核
#ifndef ASL_TEXT_QUOTESCANKERNELS_H
#define ASL_TEXT_QUOTESCANKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Text
{
    /// <summary>引号感知扫描与去引号内核内核。</summary>
    class QuoteScanKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        QuoteScanKernels() = delete;
        /// <summary>查找不在引号内的目标字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="needle">目标字符。</param>
        /// <param name="quoted">输出结尾是否仍处于引号内。</param>
        /// <returns>命中下标，未找到时返回文本长度。</returns>
        [[nodiscard]] static SizeType FindUnquoted(StringView text, char needle, bool& quoted) noexcept
        {
            quoted = false;
            char active = '\0';
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '\\' && active != '\0')
                {
                    if (i + 1 < text.Length()) { ++i; }
                    continue;
                }
                if (active != '\0')
                {
                    if (ch == active) { active = '\0'; }
                    continue;
                }
                if (ch == '"' || ch == '\'') { active = ch; continue; }
                if (ch == needle) { return i; }
            }
            quoted = active != '\0';
            return text.Length();
        }
        /// <summary>统计不在引号内的目标字符数量。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="needle">目标字符。</param>
        /// <returns>命中数量。</returns>
        [[nodiscard]] static SizeType CountUnquoted(StringView text, char needle) noexcept
        {
            bool quoted = false;
            SizeType count = 0, from = 0;
            const SizeType textLength = text.Length();
            while (from < textLength)
            {
                const SizeType hit = FindUnquoted(text.SubView(from), needle, quoted);
                const StringView tail = text.SubView(from);
                if (hit >= tail.Length()) { break; }
                ++count;
                from += hit + 1;
            }
            return count;
        }
        /// <summary>移除首尾成对引号并还原转义字符。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>首尾引号匹配返回 true。</returns>
        [[nodiscard]] static bool Unquote(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            if (text.Length() < 2) { return false; }
            const char quote = text[0];
            if ((quote != '"' && quote != '\'') || text[text.Length() - 1] != quote) { return false; }
            for (SizeType i = 1; i + 1 < text.Length(); ++i)
            {
                if (text[i] == '\\' && i + 2 < text.Length())
                {
                    ++i;
                    if (text[i] == 'n') { output.PushBack('\n'); }
                    else if (text[i] == 't') { output.PushBack('\t'); }
                    else if (text[i] == 'r') { output.PushBack('\r'); }
                    else { output.PushBack(text[i]); }
                }
                else { output.PushBack(text[i]); }
            }
            return true;
        }
    };
}
#endif  // ASL_TEXT_QUOTESCANKERNELS_H
