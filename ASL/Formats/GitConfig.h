// ============================================================================
//  ASL/Formats/GitConfig.h
//  Git 配置（.gitconfig / config）读写
//
//    * 解析 [section] / [section "subsection"] 与 key = value；
//    * 支持 #/; 注释、引号值与 \n/\t/\\/\" 转义；
//    * 写出时合并相邻同段条目；缺 ]、空键、缺 = 报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_GITCONFIG_H
#define ASL_FORMATS_GITCONFIG_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>Git 配置条目。</summary>
    struct GitConfigEntry final
    {
        /// <summary>段名（原样保存）。</summary>
        String Section;
        /// <summary>子段名（无则为空）。</summary>
        String Subsection;
        /// <summary>键名。</summary>
        String Key;
        /// <summary>值文本（已反转义）。</summary>
        String Value;
    };

    /// <summary>Git 配置文件。</summary>
    struct GitConfigDocument final
    {
        /// <summary>条目列表。</summary>
        Collections::List<GitConfigEntry> Entries;
    };

    /// <summary>Git 配置解析与写出。</summary>
    class GitConfig final
    {
    public:
        /// <summary>解析 Git 配置文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, GitConfigDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            GitConfigDocument document;
            String section;
            String subsection;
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
                content = content.Trim();
                if (content.IsEmpty() || content[0] == '#' || content[0] == ';') { continue; }
                if (content[0] == '[')
                {
                    if (!content.EndsWith(StringView("]")) || content.Length() < 3)
                    {
                        return Fail(error, line, "invalid section header");
                    }
                    const StringView inside(content.Data() + 1, content.Length() - 2);
                    const SizeType quote = inside.IndexOf('"');
                    if (quote == InvalidIndex)
                    {
                        section = String(inside.Trim());
                        subsection.Clear();
                    }
                    else
                    {
                        section = String(StringView(inside.Data(), quote).Trim());
                        if (!inside.EndsWith(StringView("\"")))
                        {
                            return Fail(error, line, "unclosed subsection");
                        }
                        const StringView raw(inside.Data() + quote + 1,
                                             inside.Length() - quote - 2);
                        String sub;
                        if (!Unescape(raw, sub)) { return Fail(error, line, "invalid escape"); }
                        subsection = std::move(sub);
                    }
                    if (section.IsEmpty()) { return Fail(error, line, "empty section"); }
                    continue;
                }
                if (section.IsEmpty()) { return Fail(error, line, "key outside section"); }
                SizeType equals = content.IndexOf('=');
                if (equals == InvalidIndex)
                {
                    return Fail(error, line, "missing =");
                }
                const StringView key = StringView(content.Data(), equals).Trim();
                if (key.IsEmpty()) { return Fail(error, line, "empty key"); }
                StringView raw = StringView(content.Data() + equals + 1,
                                            content.Length() - equals - 1).Trim();
                if (raw.Length() >= 2 && raw[0] == '"' && raw[raw.Length() - 1] == '"')
                {
                    raw = StringView(raw.Data() + 1, raw.Length() - 2);
                }
                GitConfigEntry entry;
                entry.Section = section;
                entry.Subsection = subsection;
                entry.Key = String(key);
                if (!Unescape(raw, entry.Value)) { return Fail(error, line, "invalid escape"); }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Git 配置文本。</summary>
        /// <param name="document">配置文件。</param>
        /// <returns>配置文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const GitConfigDocument& document)
        {
            String output;
            String section;
            String subsection;
            for (const GitConfigEntry& entry : document.Entries)
            {
                if (entry.Section.IsEmpty() || entry.Key.IsEmpty()) { return String(); }
                if (entry.Section != section || entry.Subsection != subsection)
                {
                    section = entry.Section;
                    subsection = entry.Subsection;
                    output.PushBack('[');
                    output.Append(section);
                    if (!subsection.IsEmpty())
                    {
                        output.Append(String(" \""));
                        output.Append(subsection);
                        output.PushBack('"');
                    }
                    output.Append(String("]\n"));
                }
                output.Append(String("\t"));
                output.Append(entry.Key);
                output.Append(String(" = "));
                if (!entry.Value.IsEmpty() && NeedsQuote(entry.Value)) { output.PushBack('"'); }
                for (SizeType i = 0; i < entry.Value.Length(); ++i)
                {
                    const char ch = entry.Value[i];
                    if (ch == '\\' || ch == '"') { output.PushBack('\\'); output.PushBack(ch); }
                    else if (ch == '\n') { output.Append(String("\\n")); }
                    else if (ch == '\t') { output.Append(String("\\t")); }
                    else { output.PushBack(ch); }
                }
                if (!entry.Value.IsEmpty() && NeedsQuote(entry.Value)) { output.PushBack('"'); }
                output.PushBack('\n');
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

        [[nodiscard]] static bool NeedsQuote(StringView value)
        {
            if (value.IsEmpty()) { return false; }
            if (value[0] == ' ' || value[0] == '\t' || value[value.Length() - 1] == ' ') { return true; }
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char ch = value[i];
                if (ch == '\t' || ch == '\n' || ch == '#' || ch == ';' ||
                    ch == '"' || ch == '\\')
                {
                    return true;
                }
            }
            return false;
        }

        [[nodiscard]] static bool Unescape(StringView text, String& output)
        {
            String value;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch != '\\') { value.PushBack(ch); continue; }
                if (++i >= text.Length()) { return false; }
                const char esc = text[i];
                if (esc == 'n') { value.PushBack('\n'); }
                else if (esc == 't') { value.PushBack('\t'); }
                else if (esc == '"' || esc == '\\') { value.PushBack(esc); }
                else { return false; }
            }
            output = std::move(value);
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
