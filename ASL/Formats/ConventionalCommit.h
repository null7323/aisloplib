// ASL/Formats/ConventionalCommit.h
// 约定式提交（Conventional Commits）
#ifndef ASL_FORMATS_CONVENTIONALCOMMIT_H
#define ASL_FORMATS_CONVENTIONALCOMMIT_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>约定式提交摘要。</summary>
    struct ConventionalCommit
    {
        /// <summary>类型（feat / fix 等）。</summary>
        String Type;
        /// <summary>可选范围（括号内）。</summary>
        String Scope;
        /// <summary>描述文本。</summary>
        String Description;
        /// <summary>是否为破坏性变更（'!' 或 BREAKING CHANGE）。</summary>
        bool Breaking = false;
        /// <summary>是否解析成功。</summary>
        bool Valid = false;

        /// <summary>解析提交标题行。</summary>
        /// <param name="line">标题行（可含正文，仅解析首行）。</param>
        /// <returns>解析结果。</returns>
        static ConventionalCommit Parse(StringView line)
        {
            ConventionalCommit result;
            SizeType index = 0;
            const StringView text = line.Trim();
            const SizeType colon = text.IndexOf(StringView(":"));
            if (colon == InvalidIndex) { return result; }
            const StringView head = text.SubString(0, colon);
            SizeType cursor = 0;
            while (cursor < head.Length() && IsTypeChar(head.Data()[cursor])) { ++cursor; }
            if (cursor == 0) { return result; }
            result.Type = head.SubString(0, cursor).ToString();
            if (cursor < head.Length() && head.Data()[cursor] == '(')
            {
                const SizeType close = head.IndexOf(StringView(")"));
                if (close == InvalidIndex || close < cursor) { return result; }
                result.Scope = head.SubString(cursor + 1, close - cursor - 1).ToString();
                cursor = close + 1;
            }
            if (cursor < head.Length() && head.Data()[cursor] == '!')
            {
                result.Breaking = true;
                ++cursor;
            }
            if (cursor != head.Length()) { return result; }
            result.Description = text.SubString(colon + 1).Trim().ToString();
            if (result.Description.IsEmpty()) { return result; }
            result.Valid = true;
            index = 0;
            (void)index;
            return result;
        }
        /// <summary>全文是否含 BREAKING CHANGE 标记。</summary>
        /// <param name="body">提交正文。</param>
        /// <returns>含标记返回 true。</returns>
        [[nodiscard]] static bool HasBreakingNote(StringView body) noexcept
        {
            return body.IndexOf(StringView("BREAKING CHANGE:")) != InvalidIndex
                || body.IndexOf(StringView("BREAKING-CHANGE:")) != InvalidIndex;
        }
    private:
        /// <summary>类型字符（字母与数字）。</summary>
        /// <param name="ch">字符。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsTypeChar(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9');
        }
    };
}
#endif  // ASL_FORMATS_CONVENTIONALCOMMIT_H
