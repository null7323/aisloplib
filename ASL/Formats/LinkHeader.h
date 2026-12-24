// ASL/Formats/LinkHeader.h
// RFC 8288 Link 响应头
#ifndef ASL_FORMATS_LINKHEADER_H
#define ASL_FORMATS_LINKHEADER_H
#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Link 头字段。</summary>
    struct LinkHeaderInfo
    {
        /// <summary>链接目标（去掉尖括号与可选锚点）。</summary>
        Collections::List<String> Targets;
        /// <summary>与 Targets 一一对应的 rel 值。</summary>
        Collections::List<String> Relations;
        /// <summary>链接条数。</summary>
        SizeType Count = 0;
    };

    /// <summary>Link 头解析器。</summary>
    /// <remarks>
    /// 头值形如 &lt;/page/2&gt;; rel="next", &lt;/page/9&gt;; rel="last"。
    /// 尖括号外直到下一个不在引号内的逗号属于该链接的参数区；
    /// 只记录 rel，其余参数忽略。
    /// </remarks>
    class LinkHeader final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LinkHeader() = delete;

        /// <summary>解析 Link 头。</summary>
        /// <param name="header">头值。</param>
        /// <param name="info">输出字段。</param>
        /// <returns>解析出的链接条数。</returns>
        static SizeType Parse(StringView header, LinkHeaderInfo& info)
        {
            LinkHeaderInfo result;
            SizeType count = 0;
            SizeType cursor = 0;
            const SizeType headerLength = header.Length();
            while (cursor < headerLength)
            {
                const SizeType open = header.IndexOf('<', cursor);
                if (open == StringView::NPos) { break; }
                const SizeType close = header.IndexOf('>', open + 1);
                if (close == StringView::NPos) { break; }
                const StringView target = header.SubString(open + 1, close - open - 1).Trim();
                SizeType end = close + 1;
                bool quoted = false;
                while (end < header.Length())
                {
                    const char ch = header.Data()[end];
                    if (ch == '"') { quoted = !quoted; }
                    else if (ch == ',' && !quoted) { break; }
                    ++end;
                }
                const StringView segment = header.SubString(close + 1, end - close - 1);
                result.Targets.PushBack(String(target));
                result.Relations.PushBack(RelOf(segment));
                ++count;
                cursor = end + 1;
            }
            result.Count = count;
            info = std::move(result);
            return count;
        }

        /// <summary>按 rel 查找第一个匹配的链接目标。</summary>
        /// <param name="info">已解析的字段。</param>
        /// <param name="relation">rel 值，如 next。</param>
        /// <param name="target">输出目标。</param>
        /// <returns>命中返回 true。</returns>
        static bool Find(const LinkHeaderInfo& info, StringView relation, String& target)
        {
            for (SizeType index = 0; index < info.Relations.Count(); ++index)
            {
                if (info.Relations[index] == String(relation))
                {
                    target = info.Targets[index];
                    return true;
                }
            }
            return false;
        }

    private:
        /// <summary>从参数区取 rel 值。</summary>
        /// <param name="segment">参数区文本。</param>
        /// <returns>rel 值；缺失返回空串。</returns>
        static String RelOf(StringView segment)
        {
            const StringView key("rel=");
            const SizeType position = segment.IndexOf(key);
            if (position == StringView::NPos) { return String(); }
            const StringView rest = segment.SubString(position + key.Length()).Trim();
            if (!rest.IsEmpty() && rest.Data()[0] == '"')
            {
                const SizeType close = rest.IndexOf('"', 1);
                return String(close == StringView::NPos ? rest.SubString(1) : rest.SubString(1, close - 1));
            }
            const SizeType semicolon = rest.IndexOf(';');
            return String((semicolon == StringView::NPos ? rest : rest.SubString(0, semicolon)).Trim());
        }
    };
}
#endif  // ASL_FORMATS_LINKHEADER_H
