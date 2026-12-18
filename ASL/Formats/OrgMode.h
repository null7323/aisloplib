// ============================================================================
//  ASL/Formats/OrgMode.h
//  Org-mode 大纲文档读写
//
//    * 解析 * 标题层级、TODO 关键字、尾部 :tag: 标签与所属正文行；
//    * 保留 preamble 文本，忽略空标题；
//    * 写出规范标题与正文；非法层级/空标题报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_ORGMODE_H
#define ASL_FORMATS_ORGMODE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>Org 标题节点（扁平层级表示）。</summary>
    struct OrgHeading final
    {
        /// <summary>标题层级（* 数量，>=1）。</summary>
        Int32 Level = 1;
        /// <summary>TODO/DONE 等状态关键字；无则为空。</summary>
        String Todo;
        /// <summary>标题正文（不含星号、状态与标签）。</summary>
        String Title;
        /// <summary>标签列表（不含冒号）。</summary>
        Collections::List<String> Tags;
        /// <summary>标题下正文行（含空行）。</summary>
        Collections::List<String> Body;
    };

    /// <summary>Org 文档。</summary>
    struct OrgDocument final
    {
        /// <summary>首个标题之前的文本行。</summary>
        Collections::List<String> Preamble;
        /// <summary>标题节点列表。</summary>
        Collections::List<OrgHeading> Headings;
    };

    /// <summary>Org-mode 解析与写出。</summary>
    class OrgMode final
    {
    public:
        /// <summary>解析 Org-mode 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, OrgDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            OrgDocument document;
            OrgHeading* current = nullptr;
            SizeType start = 0;
            Int32 line = 0;
            while (start <= text.Length())
            {
                ++line;
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView content(text.Data() + start, end - start);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n') { start = end + 2; }
                else if (end < text.Length()) { start = end + 1; }
                else { start = text.Length() + 1; }
                SizeType stars = 0;
                while (stars < content.Length() && content[stars] == '*') { ++stars; }
                if (stars > 0)
                {
                    if (stars >= content.Length() || content[stars] != ' ')
                    {
                        if (current == nullptr) { document.Preamble.PushBack(String(content)); }
                        else { current->Body.PushBack(String(content)); }
                        continue;
                    }
                    StringView rest = StringView(content.Data() + stars + 1,
                                                 content.Length() - stars - 1).Trim();
                    if (rest.IsEmpty()) { return Fail(error, line, "empty heading"); }
                    OrgHeading heading;
                    heading.Level = static_cast<Int32>(stars);
                    // Trailing :tag: list.
                    if (rest.EndsWith(StringView(":")))
                    {
                        SizeType tokenStart = rest.Length();
                        while (tokenStart > 0 && rest[tokenStart - 1] != ' ') { --tokenStart; }
                        const StringView tagToken = rest.SubView(tokenStart);
                        if (tagToken.Length() >= 3 && tagToken[0] == ':')
                        {
                            bool valid = true;
                            SizeType t = 1;
                            while (t < tagToken.Length())
                            {
                                SizeType next = t;
                                while (next < tagToken.Length() && tagToken[next] != ':') { ++next; }
                                const StringView tag = tagToken.SubView(t, next - t);
                                if (tag.IsEmpty()) { valid = false; break; }
                                for (SizeType k = 0; k < tag.Length(); ++k)
                                {
                                    const char ch = tag[k];
                                    if (!((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                                          (ch >= '0' && ch <= '9') || ch == '_' || ch == '@' ||
                                          ch == '#' || ch == '%'))
                                    {
                                        valid = false;
                                        break;
                                    }
                                }
                                if (!valid) { break; }
                                heading.Tags.PushBack(String(tag));
                                t = next + 1;
                            }
                            if (valid)
                            {
                                rest = rest.SubView(0, tokenStart).TrimEnd();
                            }
                            else
                            {
                                heading.Tags.Clear();
                            }
                        }
                    }
                    const SizeType space = rest.IndexOf(' ');
                    if (space != InvalidIndex && IsTodo(StringView(rest.Data(), space)))
                    {
                        heading.Todo = String(StringView(rest.Data(), space));
                        rest = StringView(rest.Data() + space + 1,
                                          rest.Length() - space - 1).Trim();
                    }
                    if (rest.IsEmpty() || IsTodo(rest)) { return Fail(error, line, "empty heading title"); }
                    heading.Title = String(rest);
                    document.Headings.PushBack(std::move(heading));
                    current = &document.Headings[document.Headings.Count() - 1];
                    continue;
                }
                if (current == nullptr) { document.Preamble.PushBack(String(content)); }
                else { current->Body.PushBack(String(content)); }
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Org-mode 文本。</summary>
        /// <param name="document">Org 文档。</param>
        /// <returns>Org 文本；标题非法时返回空串。</returns>
        [[nodiscard]] static String Write(const OrgDocument& document)
        {
            String output;
            for (const String& line : document.Preamble)
            {
                output.Append(line);
                output.PushBack('\n');
            }
            for (const OrgHeading& heading : document.Headings)
            {
                if (heading.Level < 1 || heading.Title.IsEmpty()) { return String(); }
                for (Int32 i = 0; i < heading.Level; ++i) { output.PushBack('*'); }
                output.PushBack(' ');
                if (!heading.Todo.IsEmpty())
                {
                    output.Append(heading.Todo);
                    output.PushBack(' ');
                }
                output.Append(heading.Title);
                if (heading.Tags.Count() > 0)
                {
                    output.Append(String(" :"));
                    for (const String& tag : heading.Tags)
                    {
                        if (tag.IsEmpty() || tag.Contains(StringView(":"))) { return String(); }
                        output.Append(tag);
                        output.PushBack(':');
                    }
                }
                output.PushBack('\n');
                for (const String& body : heading.Body)
                {
                    output.Append(body);
                    output.PushBack('\n');
                }
            }
            return output;
        }

    private:
        static bool Fail(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return false; }
            String text("line ");
            char buffer[16];
            int n = 0;
            Int32 value = line;
            do { buffer[n++] = static_cast<char>('0' + value % 10); value /= 10; } while (value > 0);
            while (n > 0) { text.PushBack(buffer[--n]); }
            text.Append(String(": "));
            text.Append(String(message));
            *error = std::move(text);
            return false;
        }

        [[nodiscard]] static bool IsTodo(StringView text)
        {
            return text == StringView("TODO") || text == StringView("DONE") ||
                   text == StringView("NEXT") || text == StringView("WAITING") ||
                   text == StringView("CANCELLED") || text == StringView("CANCELED");
        }
    };
}  // namespace ASL::Formats
#endif
