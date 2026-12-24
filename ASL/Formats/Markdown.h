// ============================================================================
//  ASL/Formats/Markdown.h
//  Markdown 子集解析：行内强调/代码/链接 + 块级标题/列表/引用/围栏代码。
//
//  支持范围（有意保持最小可用集，不做完整 CommonMark）：
//    * 块级：# 标题、- / * / + 无序列表、1. 有序列表、> 引用、``` 围栏代码、
//            三个以上 - * _ 组成的分隔线、普通段落；
//    * 行内：**粗体**、*斜体* 或 _斜体_、`代码`、[文本](链接)；
//    * 输出：HTML（ToHtml）与纯文本（ToPlainText）。
//  不支持：嵌套列表、表格、脚注、任务列表、引用嵌套、HTML 直通。
// ============================================================================
#ifndef ASL_FORMATS_MARKDOWN_H
#define ASL_FORMATS_MARKDOWN_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>Markdown 输出选项。</summary>
    struct MarkdownOptions
    {
        /// <summary>空元素使用 XHTML 自闭合写法（&lt;hr/&gt; 而非 &lt;hr&gt;）。</summary>
        bool XhtmlSelfClosing = false;
    };

    /// <summary>Markdown 子集解析器（纯函数）。</summary>
    class Markdown
    {
    public:
        /// <summary>转义 HTML 特殊字符（&amp; &lt; &gt; " '）。</summary>
        /// <param name="text">原始文本。</param>
        /// <returns>转义后的文本。</returns>
        [[nodiscard]] static String EscapeHtml(StringView text)
        {
            String result;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text.Data()[i])
                {
                    case '&': result.Append("&amp;"); break;
                    case '<': result.Append("&lt;"); break;
                    case '>': result.Append("&gt;"); break;
                    case '"': result.Append("&quot;"); break;
                    case '\'': result.Append("&#39;"); break;
                    default: result.PushBack(text.Data()[i]); break;
                }
            }
            return result;
        }

        /// <summary>把行内 Markdown 转为 HTML（粗体/斜体/代码/链接）。</summary>
        /// <param name="text">单行文本。</param>
        /// <param name="options">输出选项。</param>
        /// <returns>HTML 片段。</returns>
        [[nodiscard]] static String InlineToHtml(StringView text,
                                                const MarkdownOptions& options = {})
        {
            (void)options;
            String result;
            const char* data = text.Data();
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char c = data[i];
                if (c == '`')
                {
                    const SizeType end = FindChar(data, length, i + 1, '`');
                    if (end != InvalidIndex)
                    {
                        result.Append("<code>");
                        result.Append(EscapeHtml(StringView(data + i + 1, end - i - 1)));
                        result.Append("</code>");
                        i = end + 1;
                        continue;
                    }
                }
                else if (c == '*' && i + 1 < length && data[i + 1] == '*')
                {
                    const SizeType end = FindSequence(data, length, i + 2, "**");
                    if (end != InvalidIndex && end > i + 2)
                    {
                        result.Append("<strong>");
                        result.Append(InlineToHtml(StringView(data + i + 2, end - i - 2)));
                        result.Append("</strong>");
                        i = end + 2;
                        continue;
                    }
                }
                else if (c == '*' || c == '_')
                {
                    const SizeType end = FindChar(data, length, i + 1, c);
                    if (end != InvalidIndex && end > i + 1)
                    {
                        result.Append("<em>");
                        result.Append(InlineToHtml(StringView(data + i + 1, end - i - 1)));
                        result.Append("</em>");
                        i = end + 1;
                        continue;
                    }
                }
                else if (c == '[')
                {
                    const SizeType close = FindChar(data, length, i + 1, ']');
                    if (close != InvalidIndex && close + 1 < length && data[close + 1] == '(')
                    {
                        const SizeType paren = FindChar(data, length, close + 2, ')');
                        if (paren != InvalidIndex)
                        {
                            result.Append("<a href=\"");
                            result.Append(EscapeHtml(
                                StringView(data + close + 2, paren - close - 2)));
                            result.Append("\">");
                            result.Append(InlineToHtml(StringView(data + i + 1,
                                                                  close - i - 1)));
                            result.Append("</a>");
                            i = paren + 1;
                            continue;
                        }
                    }
                }
                result.Append(EscapeHtml(StringView(data + i, 1)));
                ++i;
            }
            return result;
        }

        /// <summary>把 Markdown 文本转为 HTML。</summary>
        /// <param name="text">完整文档文本（支持 \n 与 \r\n）。</param>
        /// <param name="options">输出选项。</param>
        /// <returns>HTML 文本。</returns>
        [[nodiscard]] static String ToHtml(StringView text,
                                           const MarkdownOptions& options = {})
        {
            String html;
            bool inFence = false;
            Int32 listKind = 0;   // 0 = 无，1 = ul，2 = ol
            String paragraph;
            String line;
            const char* data = text.Data();
            const SizeType length = text.Length();
            const auto flushParagraph = [&html, &paragraph]()
            {
                if (paragraph.IsEmpty()) { return; }
                html.Append("<p>");
                html.Append(paragraph);
                html.Append("</p>\n");
                paragraph = String();
            };
            const auto closeList = [&html, &listKind]()
            {
                if (listKind == 1) { html.Append("</ul>\n"); }
                else if (listKind == 2) { html.Append("</ol>\n"); }
                listKind = 0;
            };
            SizeType index = 0;
            while (index <= length)
            {
                if (index == length || data[index] == '\n')
                {
                    (void)ProcessLine(line, html, options, inFence, listKind,
                                      paragraph, flushParagraph, closeList);
                    line = String();
                    ++index;
                    continue;
                }
                if (data[index] == '\r' && index + 1 < length && data[index + 1] == '\n')
                {
                    (void)ProcessLine(line, html, options, inFence, listKind,
                                      paragraph, flushParagraph, closeList);
                    line = String();
                    index += 2;
                    continue;
                }
                line.PushBack(data[index]);
                ++index;
            }
            if (inFence)
            {
                html.Append("</code></pre>\n");
            }
            flushParagraph();
            closeList();
            return html;
        }

        /// <summary>把 Markdown 文本转为纯文本（去掉全部标记）。</summary>
        /// <param name="text">完整文档文本。</param>
        /// <returns>纯文本，空行折叠为单个换行。</returns>
        [[nodiscard]] static String ToPlainText(StringView text)
        {
            String result;
            bool inFence = false;
            String line;
            const char* data = text.Data();
            const SizeType length = text.Length();
            const auto flush = [&result, &line, &inFence](bool force)
            {
                String trimmed = line.Trim();
                line = String();
                if (trimmed.StartsWith(String("```")))
                {
                    inFence = !inFence;
                    return;
                }
                if (inFence)
                {
                    result.Append(trimmed);
                    result.PushBack('\n');
                    return;
                }
                if (trimmed.IsEmpty())
                {
                    if (!result.IsEmpty() && !result.EndsWith(String("\n\n")))
                    {
                        result.PushBack('\n');
                        (void)force;
                    }
                    return;
                }
                if (IsHorizontalRule(trimmed)) { return; }
                // 标题：去掉前导 # 序列
                SizeType start = 0;
                while (start < trimmed.Length() && trimmed.Data()[start] == '#') { ++start; }
                if (start > 0 && start < trimmed.Length() && trimmed.Data()[start] == ' ')
                {
                    ++start;
                    result.Append(StripInline(StringView(trimmed.Data() + start,
                                                         trimmed.Length() - start)));
                    result.PushBack('\n');
                    return;
                }
                // 引用：去掉前导 >
                if (trimmed.Data()[0] == '>')
                {
                    SizeType offset = 1;
                    if (offset < trimmed.Length() && trimmed.Data()[offset] == ' ') { ++offset; }
                    result.Append(StripInline(StringView(trimmed.Data() + offset,
                                                         trimmed.Length() - offset)));
                    result.PushBack('\n');
                    return;
                }
                // 列表：去掉标记
                if (IsUnorderedItem(trimmed, start) || IsOrderedItem(trimmed, start))
                {
                    result.Append(StripInline(StringView(trimmed.Data() + start,
                                                         trimmed.Length() - start)));
                    result.PushBack('\n');
                    return;
                }
                result.Append(StripInline(StringView(trimmed)));
                result.PushBack('\n');
            };
            SizeType index = 0;
            while (index <= length)
            {
                if (index == length || data[index] == '\n')
                {
                    flush(false);
                    ++index;
                    continue;
                }
                if (data[index] == '\r' && index + 1 < length && data[index + 1] == '\n')
                {
                    flush(false);
                    index += 2;
                    continue;
                }
                line.PushBack(data[index]);
                ++index;
            }
            return result;
        }

    private:
        /// <summary>查找字符（从 start 起），返回下标或 InvalidIndex。</summary>
        [[nodiscard]] static SizeType FindChar(const char* data, SizeType length,
                                               SizeType start, char target) noexcept
        {
            for (SizeType i = start; i < length; ++i)
            {
                if (data[i] == target) { return i; }
            }
            return InvalidIndex;
        }

        /// <summary>查找子串（从 start 起），返回起始下标或 InvalidIndex。</summary>
        [[nodiscard]] static SizeType FindSequence(const char* data, SizeType length,
                                                   SizeType start,
                                                   const char* target) noexcept
        {
            const SizeType targetLength = String(target).Length();
            if (targetLength == 0 || start + targetLength > length) { return InvalidIndex; }
            for (SizeType i = start; i + targetLength <= length; ++i)
            {
                bool match = true;
                for (SizeType k = 0; k < targetLength; ++k)
                {
                    if (data[i + k] != target[k]) { match = false; break; }
                }
                if (match) { return i; }
            }
            return InvalidIndex;
        }

        /// <summary>判断是否为分隔线（三个以上 -、* 或 _，允许空格）。</summary>
        [[nodiscard]] static bool IsHorizontalRule(const String& line)
        {
            char marker = '\0';
            Int32 count = 0;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                const char c = line.Data()[i];
                if (c == ' ') { continue; }
                if (c != '-' && c != '*' && c != '_') { return false; }
                if (marker == '\0') { marker = c; }
                else if (c != marker) { return false; }
                ++count;
            }
            return count >= 3;
        }

        /// <summary>识别无序列表项；匹配时把 start 更新到正文起点。</summary>
        [[nodiscard]] static bool IsUnorderedItem(const String& line, SizeType& start)
        {
            if (line.Length() < 2) { return false; }
            const char c = line.Data()[0];
            if ((c == '-' || c == '*' || c == '+') && line.Data()[1] == ' ')
            {
                start = 2;
                return true;
            }
            return false;
        }

        /// <summary>识别有序列表项（数字 + '.' + 空格）；匹配时更新 start。</summary>
        [[nodiscard]] static bool IsOrderedItem(const String& line, SizeType& start)
        {
            SizeType i = 0;
            while (i < line.Length() && line.Data()[i] >= '0' && line.Data()[i] <= '9') { ++i; }
            if (i == 0 || i + 1 >= line.Length()) { return false; }
            if (line.Data()[i] != '.' || line.Data()[i + 1] != ' ') { return false; }
            start = i + 2;
            return true;
        }

        /// <summary>去掉行内标记（用于纯文本输出）。</summary>
        [[nodiscard]] static String StripInline(StringView text)
        {
            String result;
            const char* data = text.Data();
            const SizeType length = text.Length();
            SizeType i = 0;
            while (i < length)
            {
                const char c = data[i];
                if (c == '`')
                {
                    const SizeType end = FindChar(data, length, i + 1, '`');
                    if (end != InvalidIndex)
                    {
                        result.Append(StringView(data + i + 1, end - i - 1));
                        i = end + 1;
                        continue;
                    }
                }
                else if (c == '*' && i + 1 < length && data[i + 1] == '*')
                {
                    const SizeType end = FindSequence(data, length, i + 2, "**");
                    if (end != InvalidIndex)
                    {
                        result.Append(StripInline(StringView(data + i + 2, end - i - 2)));
                        i = end + 2;
                        continue;
                    }
                }
                else if (c == '*' || c == '_')
                {
                    const SizeType end = FindChar(data, length, i + 1, c);
                    if (end != InvalidIndex && end > i + 1)
                    {
                        result.Append(StripInline(StringView(data + i + 1, end - i - 1)));
                        i = end + 1;
                        continue;
                    }
                }
                else if (c == '[')
                {
                    const SizeType close = FindChar(data, length, i + 1, ']');
                    if (close != InvalidIndex && close + 1 < length && data[close + 1] == '(')
                    {
                        const SizeType paren = FindChar(data, length, close + 2, ')');
                        if (paren != InvalidIndex)
                        {
                            result.Append(StripInline(StringView(data + i + 1,
                                                                close - i - 1)));
                            i = paren + 1;
                            continue;
                        }
                    }
                }
                result.PushBack(c);
                ++i;
            }
            return result;
        }

        /// <summary>处理一行块级 Markdown（序列化到 html）。</summary>
        /// <returns>恒为 true（便于调用点忽略返回值）。</returns>
        template <typename FlushParagraph, typename CloseList>
        static bool ProcessLine(const String& line, String& html,
                                const MarkdownOptions& options, bool& inFence,
                                Int32& listKind, String& paragraph,
                                FlushParagraph flushParagraph, CloseList closeList)
        {
            const String trimmed = line.Trim();
            if (trimmed.StartsWith(String("```")))
            {
                flushParagraph();
                closeList();
                if (!inFence)
                {
                    inFence = true;
                    const String language = String(trimmed.Data() + 3,
                                                  trimmed.Length() - 3).Trim();
                    html.Append("<pre><code");
                    if (!language.IsEmpty())
                    {
                        html.Append(" class=\"language-");
                        html.Append(EscapeHtml(language));
                        html.Append("\"");
                    }
                    html.Append(">");
                }
                else
                {
                    inFence = false;
                    html.Append("</code></pre>\n");
                }
                return true;
            }
            if (inFence)
            {
                html.Append(EscapeHtml(trimmed));
                html.PushBack('\n');
                return true;
            }
            if (trimmed.IsEmpty())
            {
                flushParagraph();
                closeList();
                return true;
            }
            // 标题
            SizeType level = 0;
            while (level < trimmed.Length() && trimmed.Data()[level] == '#' && level < 6)
            {
                ++level;
            }
            if (level > 0 && level < trimmed.Length() && trimmed.Data()[level] == ' ')
            {
                flushParagraph();
                closeList();
                html.Append("<h");
                html.PushBack(static_cast<char>('0' + static_cast<char>(level)));
                html.Append(">");
                html.Append(InlineToHtml(StringView(trimmed.Data() + level + 1,
                                                    trimmed.Length() - level - 1),
                                         options));
                html.Append("</h");
                html.PushBack(static_cast<char>('0' + static_cast<char>(level)));
                html.Append(">\n");
                return true;
            }
            if (IsHorizontalRule(trimmed))
            {
                flushParagraph();
                closeList();
                html.Append(options.XhtmlSelfClosing ? "<hr/>\n" : "<hr>\n");
                return true;
            }
            if (trimmed.Data()[0] == '>')
            {
                flushParagraph();
                closeList();
                SizeType offset = 1;
                if (offset < trimmed.Length() && trimmed.Data()[offset] == ' ') { ++offset; }
                html.Append("<blockquote><p>");
                html.Append(InlineToHtml(StringView(trimmed.Data() + offset,
                                                    trimmed.Length() - offset),
                                         options));
                html.Append("</p></blockquote>\n");
                return true;
            }
            SizeType start = 0;
            if (IsUnorderedItem(trimmed, start))
            {
                flushParagraph();
                if (listKind != 1)
                {
                    closeList();
                    html.Append("<ul>\n");
                    listKind = 1;
                }
                html.Append("<li>");
                html.Append(InlineToHtml(StringView(trimmed.Data() + start,
                                                    trimmed.Length() - start),
                                         options));
                html.Append("</li>\n");
                return true;
            }
            if (IsOrderedItem(trimmed, start))
            {
                flushParagraph();
                if (listKind != 2)
                {
                    closeList();
                    html.Append("<ol>\n");
                    listKind = 2;
                }
                html.Append("<li>");
                html.Append(InlineToHtml(StringView(trimmed.Data() + start,
                                                    trimmed.Length() - start),
                                         options));
                html.Append("</li>\n");
                return true;
            }
            closeList();
            if (!paragraph.IsEmpty()) { paragraph.PushBack(' '); }
            paragraph.Append(InlineToHtml(StringView(trimmed), options));
            return true;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_MARKDOWN_H
