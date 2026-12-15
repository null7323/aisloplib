#pragma once

// ============================================================================
//  Extension/Markdown.h
//  Markdown 片段生成与轻量剥离
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    TextTable 输出的是等宽表格，Csv 输出的是逗号分隔；把报表 / 变更说明
//    直接生成 Markdown（表格、代码块、列表、链接）在本地工具里很常用，但
//    库中没有对应能力。手写最容易错在：单元格里的竖线与换行没转义导致表格
//    错列、代码块里的三个反引号把围栏提前闭合、以及链接文本里的方括号破坏
//    语法。
//
//  约定
//  --------------------------------------------------------------------------
//    * Escape 只转义会改变 Markdown 结构的字符，不转义普通标点，避免输出
//      满是反斜杠；
//    * 代码块内容含三个反引号时自动改用 ~~~ 围栏；
//    * 表格对齐支持 left / center / right，缺省按 left；
//    * StripMarkdown 是**近似**剥离（用于摘要预览），不保证与渲染器完全一致。
//
//  命名空间按功能命名为 ASL::Text，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <algorithm>
#include <string>

namespace ASL::Text
{
    /// <summary>Markdown 表格描述。</summary>
    struct MarkdownTable
    {
        /// <summary>表头单元格。</summary>
        Collections::List<String> Headers;
        /// <summary>数据行；每行单元格数不足时补空。</summary>
        Collections::List<Collections::List<String>> Rows;
        /// <summary>各列对齐：left / center / right；可留空。</summary>
        Collections::List<String> Alignments;
    };

    /// <summary>Markdown 片段生成。</summary>
    class Markdown final
    {
    private:
        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>表格单元格转义：竖线与换行。</summary>
        /// <param name="text">原文。</param>
        /// <returns>转义文本。</returns>
        [[nodiscard]] static std::string EscapeCell(const std::string& text)
        {
            std::string result;
            for (const char c : text)
            {
                if (c == '|') { result += "\\|"; }
                else if (c == '\n') { result += "<br>"; }
                else if (c == '\r') { continue; }
                else { result += c; }
            }
            return result;
        }

        /// <summary>对齐标记。</summary>
        /// <param name="alignment">对齐名。</param>
        /// <returns>分隔行片段。</returns>
        [[nodiscard]] static std::string AlignmentMarker(const String& alignment)
        {
            const std::string value = ToStd(alignment);
            if (value == "center") { return ":---:"; }
            if (value == "right") { return "---:"; }
            return "---";
        }

    public:
        /// <summary>转义会改变结构的 Markdown 字符。</summary>
        /// <param name="text">原文。</param>
        /// <returns>转义文本。</returns>
        [[nodiscard]] static String Escape(const String& text)
        {
            const std::string source = ToStd(text);
            std::string result;
            for (const char c : source)
            {
                switch (c)
                {
                    case '\\': case '`': case '*': case '_':
                    case '[': case ']': case '<': case '>': case '|':
                        result += '\\';
                        result += c;
                        break;
                    default:
                        result += c;
                        break;
                }
            }
            return MakeString(result);
        }

        /// <summary>生成行内代码。</summary>
        /// <param name="text">代码文本。</param>
        /// <returns>行内代码片段。</returns>
        [[nodiscard]] static String InlineCode(const String& text)
        {
            const std::string code = ToStd(text);
            if (code.find('`') == std::string::npos)
            {
                return MakeString("`" + code + "`");
            }
            return MakeString("`` " + code + " ``");
        }

        /// <summary>生成链接。</summary>
        /// <param name="text">链接文本。</param>
        /// <param name="url">目标地址。</param>
        /// <returns>链接片段。</returns>
        [[nodiscard]] static String Link(const String& text, const String& url)
        {
            std::string label = ToStd(text);
            std::string target = ToStd(url);
            std::string escapedLabel;
            for (const char c : label)
            {
                if (c == '[' || c == ']') { escapedLabel += '\\'; }
                escapedLabel += c;
            }
            // 用尖括号包住 URL，避免空格与括号破坏语法
            if (target.find_first_of(" ()<>") != std::string::npos)
            {
                target = "<" + target + ">";
            }
            return MakeString("[" + escapedLabel + "](" + target + ")");
        }

        /// <summary>生成围栏代码块。</summary>
        /// <param name="code">代码。</param>
        /// <param name="language">语言标识，可为空。</param>
        /// <returns>代码块。</returns>
        [[nodiscard]] static String CodeBlock(const String& code,
                                              const String& language = String())
        {
            const std::string body = ToStd(code);
            const char* fence = body.find("```") == std::string::npos ? "```" : "~~~";
            std::string result = fence;
            result += ToStd(language);
            result += '\n';
            result += body;
            if (!body.empty() && body.back() != '\n') { result += '\n'; }
            result += fence;
            return MakeString(result);
        }

        /// <summary>生成标题（级别自动限制在 1 到 6）。</summary>
        /// <param name="level">标题级别。</param>
        /// <param name="text">标题文本。</param>
        /// <returns>标题行。</returns>
        [[nodiscard]] static String Heading(UInt32 level, const String& text)
        {
            const UInt32 clamped = std::min(std::max(level, 1U), 6U);
            std::string result(static_cast<std::string::size_type>(clamped), '#');
            result += ' ';
            result += ToStd(text);
            return MakeString(result);
        }

        /// <summary>生成无序列表。</summary>
        /// <param name="items">条目。</param>
        /// <returns>列表文本。</returns>
        [[nodiscard]] static String BulletList(const Collections::List<String>& items)
        {
            std::string result;
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (i != 0) { result += '\n'; }
                result += "- ";
                result += ToStd(items[i]);
            }
            return MakeString(result);
        }

        /// <summary>生成有序列表。</summary>
        /// <param name="items">条目。</param>
        /// <returns>列表文本。</returns>
        [[nodiscard]] static String OrderedList(const Collections::List<String>& items)
        {
            std::string result;
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                if (i != 0) { result += '\n'; }
                result += std::to_string(i + 1);
                result += ". ";
                result += ToStd(items[i]);
            }
            return MakeString(result);
        }

        /// <summary>生成引用块（逐行加前缀）。</summary>
        /// <param name="text">引用内容。</param>
        /// <returns>引用块。</returns>
        [[nodiscard]] static String BlockQuote(const String& text)
        {
            const std::string source = ToStd(text);
            std::string result;
            std::string current;
            for (const char c : source)
            {
                if (c == '\n')
                {
                    result += "> " + current + '\n';
                    current.clear();
                }
                else { current += c; }
            }
            result += "> " + current;
            return MakeString(result);
        }

        /// <summary>水平分隔线。</summary>
        /// <returns>---。</returns>
        [[nodiscard]] static String HorizontalRule() { return String("---"); }

        /// <summary>生成管道表格。</summary>
        /// <param name="table">表格描述。</param>
        /// <returns>表格文本；无表头时返回空串。</returns>
        [[nodiscard]] static String Table(const MarkdownTable& table)
        {
            if (table.Headers.Count() == 0) { return String(); }
            std::string result = "|";
            for (SizeType i = 0; i < table.Headers.Count(); ++i)
            {
                result += ' ';
                result += EscapeCell(ToStd(table.Headers[i]));
                result += " |";
            }
            result += '\n';
            result += '|';
            for (SizeType i = 0; i < table.Headers.Count(); ++i)
            {
                const String alignment = i < table.Alignments.Count()
                                             ? table.Alignments[i]
                                             : String();
                result += ' ';
                result += AlignmentMarker(alignment);
                result += " |";
            }
            for (SizeType row = 0; row < table.Rows.Count(); ++row)
            {
                result += '\n';
                result += '|';
                const Collections::List<String>& cells = table.Rows[row];
                for (SizeType column = 0; column < table.Headers.Count(); ++column)
                {
                    result += ' ';
                    if (column < cells.Count())
                    {
                        result += EscapeCell(ToStd(cells[column]));
                    }
                    result += " |";
                }
            }
            return MakeString(result);
        }

        /// <summary>近似剥离 Markdown 标记（用于摘要预览）。</summary>
        /// <param name="markdown">Markdown 文本。</param>
        /// <returns>纯文本。</returns>
        [[nodiscard]] static String StripMarkdown(const String& markdown)
        {
            const std::string source = ToStd(markdown);
            std::string result;
            std::string::size_type i = 0;
            bool atLineStart = true;
            while (i < source.size())
            {
                const char c = source[i];
                if (c == '\n')
                {
                    result += c;
                    atLineStart = true;
                    ++i;
                    continue;
                }
                if (atLineStart && (c == ' ' || c == '\t')) { ++i; continue; }
                if (atLineStart && c == '#')
                {
                    while (i < source.size() && source[i] == '#') { ++i; }
                    while (i < source.size() && source[i] == ' ') { ++i; }
                    atLineStart = false;
                    continue;
                }
                if (atLineStart && c == '>' )
                {
                    ++i;
                    if (i < source.size() && source[i] == ' ') { ++i; }
                    continue;
                }
                if (c == '`')
                {
                    // 跳过反引号，保留其中文本
                    ++i;
                    while (i < source.size() && source[i] != '`')
                    {
                        result += source[i];
                        ++i;
                    }
                    if (i < source.size()) { ++i; }
                    atLineStart = false;
                    continue;
                }
                if (c == '[')
                {
                    // 链接：保留 [text]，丢弃 (url)
                    ++i;
                    while (i < source.size() && source[i] != ']')
                    {
                        result += source[i];
                        ++i;
                    }
                    if (i < source.size())
                    {
                        ++i;
                        if (i < source.size() && source[i] == '(')
                        {
                            while (i < source.size() && source[i] != ')') { ++i; }
                            if (i < source.size()) { ++i; }
                        }
                    }
                    atLineStart = false;
                    continue;
                }
                if (c == '*' || c == '_')
                {
                    ++i;
                    continue;
                }
                result += c;
                atLineStart = false;
                ++i;
            }
            return MakeString(result);
        }
    };
}  // namespace ASL::Text
