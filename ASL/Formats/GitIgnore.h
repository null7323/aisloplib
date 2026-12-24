// ============================================================================
//  ASL/Formats/GitIgnore.h
//  .gitignore 规则读写与路径匹配
//
//    * 解析 glob 规则、! 否定、尾部 / 目录限定与 \# 转义；
//    * Matches 按后序优先规则匹配路径，支持 *（不跨 /）与 ?；
//    * 写出规范规则；空规则报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_GITIGNORE_H
#define ASL_FORMATS_GITIGNORE_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>.gitignore 规则。</summary>
    struct GitIgnoreRule final
    {
        /// <summary>glob 模式（不含前导 ! 或末尾目录 /）。</summary>
        String Pattern;
        /// <summary>是否为 ! 否定规则。</summary>
        bool Negated = false;
        /// <summary>是否仅匹配目录（尾部 /）。</summary>
        bool DirectoryOnly = false;
        /// <summary>是否相对根锚定（前导 /）。</summary>
        bool Anchored = false;
    };

    /// <summary>.gitignore 文档。</summary>
    struct GitIgnoreDocument final
    {
        /// <summary>规则列表。</summary>
        Collections::List<GitIgnoreRule> Rules;
    };

    /// <summary>.gitignore 解析、匹配与写出。</summary>
    class GitIgnore final
    {
    public:
        /// <summary>解析 .gitignore 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, GitIgnoreDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            GitIgnoreDocument document;
            SizeType start = 0;
            const SizeType textLength = text.Length();
            while (start < textLength)
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                start = end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                                text[end + 1] == '\n' ? end + 2
                            : (end < text.Length() ? end + 1 : text.Length());
                if (!line.IsEmpty() && line[line.Length() - 1] == '\r')
                {
                    line = StringView(line.Data(), line.Length() - 1);
                }
                while (!line.IsEmpty() && (line[0] == ' ' || line[0] == '\t'))
                {
                    line = StringView(line.Data() + 1, line.Length() - 1);
                }
                if (line.IsEmpty() || line[0] == '#') { continue; }
                GitIgnoreRule rule;
                if (line[0] == '!')
                {
                    rule.Negated = true;
                    line = StringView(line.Data() + 1, line.Length() - 1);
                }
                while (!line.IsEmpty() && (line[line.Length() - 1] == ' ' ||
                                           line[line.Length() - 1] == '\t'))
                {
                    line = StringView(line.Data(), line.Length() - 1);
                }
                if (line.IsEmpty()) { return Fail(error, "empty rule"); }
                if (line[line.Length() - 1] == '/')
                {
                    rule.DirectoryOnly = true;
                    line = StringView(line.Data(), line.Length() - 1);
                }
                if (line.IsEmpty()) { return Fail(error, "empty pattern"); }
                if (line[0] == '/')
                {
                    rule.Anchored = true;
                    line = StringView(line.Data() + 1, line.Length() - 1);
                }
                rule.Pattern = Unescape(line);
                document.Rules.PushBack(std::move(rule));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 .gitignore 文本。</summary>
        /// <param name="document">规则文档。</param>
        /// <returns>规则文本；空模式时返回空串。</returns>
        [[nodiscard]] static String Write(const GitIgnoreDocument& document)
        {
            String output;
            for (const GitIgnoreRule& rule : document.Rules)
            {
                if (rule.Pattern.IsEmpty()) { return String(); }
                if (rule.Negated) { output.PushBack('!'); }
                if (rule.Anchored) { output.PushBack('/'); }
                if (!rule.Pattern.IsEmpty() && rule.Pattern[0] == '#')
                {
                    output.PushBack('\\');
                }
                output.Append(rule.Pattern);
                if (rule.DirectoryOnly) { output.PushBack('/'); }
                output.PushBack('\n');
            }
            return output;
        }

        /// <summary>按 .gitignore 语义判断路径是否被忽略。</summary>
        /// <param name="document">规则文档。</param>
        /// <param name="path">相对路径（/ 分隔）。</param>
        /// <param name="isDirectory">路径是否为目录。</param>
        /// <returns>路径被忽略返回 true。</returns>
        [[nodiscard]] static bool Matches(const GitIgnoreDocument& document, StringView path,
                                          bool isDirectory = false)
        {
            StringView normalized = path;
            while (!normalized.IsEmpty() && normalized[0] == '/')
            {
                normalized = StringView(normalized.Data() + 1, normalized.Length() - 1);
            }
            if (normalized.IsEmpty()) { return false; }
            bool ignored = false;
            for (SizeType i = 0; i < document.Rules.Count(); ++i)
            {
                const GitIgnoreRule& rule = document.Rules[i];
                if (rule.DirectoryOnly && !isDirectory) { continue; }
                StringView pattern = StringView(rule.Pattern);
                const bool anchored = rule.Anchored;
                bool matched = false;
                if (anchored && rule.DirectoryOnly)
                {
                    String prefix = String(pattern) + String("/");
                    matched = normalized.Equals(pattern) || normalized.StartsWith(StringView(prefix));
                }
                else if (anchored || pattern.Contains(StringView("/")))
                {
                    matched = GlobMatch(pattern, normalized);
                }
                else
                {
                    SizeType start = 0;
                    while (start <= normalized.Length())
                    {
                        const StringView candidate = StringView(normalized.Data() + start,
                                                                normalized.Length() - start);
                        const SizeType slash = candidate.IndexOf('/');
                        const StringView component = slash == InvalidIndex
                                                         ? candidate
                                                         : StringView(candidate.Data(), slash);
                        if (GlobMatch(pattern, component)) { matched = true; break; }
                        if (slash == InvalidIndex) { break; }
                        start += slash + 1;
                    }
                }
                if (matched) { ignored = !rule.Negated; }
            }
            return ignored;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static String Unescape(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\\' && i + 1 < text.Length()) { output.PushBack(text[++i]); }
                else { output.PushBack(text[i]); }
            }
            return output;
        }

        [[nodiscard]] static bool GlobMatch(StringView pattern, StringView text)
        {
            SizeType p = 0;
            SizeType t = 0;
            SizeType star = InvalidIndex;
            SizeType starText = 0;
            const SizeType textLength = text.Length();
            while (t < textLength)
            {
                if (p < pattern.Length() && pattern[p] == '\\' && p + 1 < pattern.Length())
                {
                    ++p;
                }
                if (p < pattern.Length() && pattern[p] == '*')
                {
                    star = p++;
                    starText = t;
                    continue;
                }
                if (p < pattern.Length() && pattern[p] == '?' && text[t] != '/')
                {
                    ++p;
                    ++t;
                    continue;
                }
                if (p < pattern.Length() &&
                    pattern[p] == text[t] &&
                    (text[t] != '/' || pattern[p] == '/'))
                {
                    ++p;
                    ++t;
                    continue;
                }
                if (star != InvalidIndex)
                {
                    if (text[starText] == '/') { return false; }
                    p = star + 1;
                    t = ++starText;
                    continue;
                }
                return false;
            }
            while (p < pattern.Length() && pattern[p] == '*') { ++p; }
            return p == pattern.Length();
        }
    };
}  // namespace ASL::Formats
#endif
