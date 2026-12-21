// ============================================================================
//  ASL/Text/HtmlTagStripFast.h
//  HTML 标签剥离：跳过普通标签、引号内 '>' 与注释，保留文本
// ============================================================================
#ifndef ASL_TEXT_HTMLTAGSTRIPFAST_H
#define ASL_TEXT_HTMLTAGSTRIPFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>HTML 标签剥离工具（不做实体解码）。</summary>
    class HtmlTagStripFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HtmlTagStripFast() = delete;

        /// <summary>移除标签与注释，仅保留文本节点。</summary>
        /// <param name="html">输入 HTML 文本。</param>
        /// <param name="output">输出文本（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Strip(StringView html, String& output)
        {
            output.Clear();
            const SizeType length = html.Length();
            SizeType position = 0;
            while (position < length)
            {
                if (html[position] != '<')
                {
                    output.PushBack(html[position++]);
                    continue;
                }
                if (position + 3 < length && html[position + 1] == '!' &&
                    html[position + 2] == '-' && html[position + 3] == '-')
                {
                    position += 4;
                    bool closed = false;
                    while (position + 2 < length)
                    {
                        if (html[position] == '-' && html[position + 1] == '-' &&
                            html[position + 2] == '>')
                        {
                            position += 3;
                            closed = true;
                            break;
                        }
                        ++position;
                    }
                    if (!closed) { position = length; }
                    continue;
                }
                // 扫描到标签结束的 '>'，忽略引号内的 '>'
                ++position;
                char quote = 0;
                while (position < length)
                {
                    const char ch = html[position++];
                    if (quote != 0)
                    {
                        if (ch == quote) { quote = 0; }
                    }
                    else if (ch == '"' || ch == '\'')
                    {
                        quote = ch;
                    }
                    else if (ch == '>')
                    {
                        break;
                    }
                }
            }
            return output.Length();
        }

        /// <summary>统计非注释标签的起始个数。</summary>
        /// <param name="html">输入 HTML 文本。</param>
        /// <returns>标签数量（不含注释与未闭合的 '&lt;'）。</returns>
        [[nodiscard]] static SizeType CountTags(StringView html) noexcept
        {
            const SizeType length = html.Length();
            SizeType count = 0;
            SizeType position = 0;
            while (position < length)
            {
                if (html[position] != '<') { ++position; continue; }
                if (position + 3 < length && html[position + 1] == '!' &&
                    html[position + 2] == '-' && html[position + 3] == '-')
                {
                    position += 4;
                    SizeType close = InvalidIndex;
                    for (SizeType index = position; index + 2 < length; ++index)
                    {
                        if (html[index] == '-' && html[index + 1] == '-' &&
                            html[index + 2] == '>')
                        {
                            close = index + 3;
                            break;
                        }
                    }
                    position = close == InvalidIndex ? length : close;
                    continue;
                }
                ++position;
                char quote = 0;
                bool closed = false;
                while (position < length)
                {
                    const char ch = html[position++];
                    if (quote != 0)
                    {
                        if (ch == quote) { quote = 0; }
                    }
                    else if (ch == '"' || ch == '\'')
                    {
                        quote = ch;
                    }
                    else if (ch == '>')
                    {
                        closed = true;
                        break;
                    }
                }
                if (closed) { ++count; }
            }
            return count;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_HTMLTAGSTRIPFAST_H
