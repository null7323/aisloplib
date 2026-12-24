// ASL/Diagnostics/TagFilter.h
// 标签过滤：包含集合与排除集合（逗号分隔，大小写不敏感）
#ifndef ASL_DIAGNOSTICS_TAGFILTER_H
#define ASL_DIAGNOSTICS_TAGFILTER_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Diagnostics
{
    /// <summary>标签过滤规则判断。</summary>
    class TagFilter final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        TagFilter() = delete;
        /// <summary>判断标签列表是否通过过滤。</summary>
        /// <param name="tags">待判定标签（逗号分隔）。</param>
        /// <param name="include">包含列表；空表示不限制。</param>
        /// <param name="exclude">排除列表；命中任一即拒绝。</param>
        /// <returns>允许通过返回 true。</returns>
        [[nodiscard]] static bool Allows(StringView tags, StringView include,
                                         StringView exclude)
        {
            if (ContainsAny(tags, exclude)) { return false; }
            if (include.IsEmpty()) { return true; }
            return ContainsAny(tags, include);
        }
    private:
        /// <summary>判断 tags 是否含 list 中任一标签。</summary>
        /// <param name="tags">标签集。</param>
        /// <param name="list">过滤列表。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool ContainsAny(StringView tags, StringView list)
        {
            SizeType pos = 0;
            const SizeType listLength = list.Length();
            while (pos < listLength)
            {
                SizeType end = pos;
                while (end < list.Length() && list[end] != ',') { ++end; }
                const StringView target = Trim(list.SubString(pos, end - pos));
                pos = end < list.Length() ? end + 1 : end;
                if (target.IsEmpty()) { continue; }
                SizeType tagPos = 0;
                const SizeType tagsLength = tags.Length();
                while (tagPos < tagsLength)
                {
                    SizeType tagEnd = tagPos;
                    while (tagEnd < tags.Length() && tags[tagEnd] != ',') { ++tagEnd; }
                    const StringView tag = Trim(tags.SubString(tagPos, tagEnd - tagPos));
                    tagPos = tagEnd < tags.Length() ? tagEnd + 1 : tagEnd;
                    if (EqualsIgnoreCase(tag, target)) { return true; }
                }
            }
            return false;
        }
        /// <summary>去除首尾空白。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType s = 0, e = text.Length();
            while (s < e && (text[s] == ' ' || text[s] == '\t')) { ++s; }
            while (e > s && (text[e - 1] == ' ' || text[e - 1] == '\t')) { --e; }
            return text.SubString(s, e - s);
        }
        /// <summary>大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i], b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_DIAGNOSTICS_TAGFILTER_H
