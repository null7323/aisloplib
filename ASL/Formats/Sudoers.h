// ============================================================================
//  ASL/Formats/Sudoers.h
//  sudoers 授权配置读写（行结构层）
//
//    * 解析 Defaults 指令与用户授权规则，支持 # 注释与反斜杠续行；
//    * 校验规则至少包含 用户/主机/命令 三段；
//    * 写出规范化配置；非法续行/空规则报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_SUDOERS_H
#define ASL_FORMATS_SUDOERS_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>sudoers 条目。</summary>
    struct SudoersEntry final
    {
        /// <summary>条目类型：Defaults 或 Rule。</summary>
        String Kind;
        /// <summary>规范化后的条目文本。</summary>
        String Content;
    };

    /// <summary>sudoers 配置文档。</summary>
    struct SudoersDocument final
    {
        /// <summary>条目列表。</summary>
        Collections::List<SudoersEntry> Entries;
    };

    /// <summary>sudoers 解析与写出。</summary>
    class Sudoers final
    {
    public:
        /// <summary>解析 sudoers 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SudoersDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SudoersDocument document;
            SizeType start = 0;
            Int32 line = 0;
            String pending;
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
                const SizeType hash = content.IndexOf('#');
                if (hash != InvalidIndex) { content = StringView(content.Data(), hash); }
                content = content.Trim();
                if (content.IsEmpty()) { continue; }
                const bool continuation = content[content.Length() - 1] == '\\';
                if (continuation)
                {
                    pending.Append(StringView(content.Data(), content.Length() - 1));
                    continue;
                }
                String full;
                if (pending.IsEmpty()) { full = String(content); }
                else
                {
                    pending.Append(content);
                    full = std::move(pending);
                    pending = String();
                }
                const StringView normalized = StringView(full).Trim();
                SudoersEntry entry;
                if (normalized.StartsWith(StringView("Defaults")))
                {
                    entry.Kind = String("Defaults");
                    entry.Content = String(normalized);
                    if (normalized.Length() <= 8) { return Fail(error, line, "empty Defaults"); }
                }
                else
                {
                    if (CountWords(normalized) < 3)
                    {
                        return Fail(error, line, "rule needs user, host and command");
                    }
                    entry.Kind = String("Rule");
                    entry.Content = String(normalized);
                }
                document.Entries.PushBack(std::move(entry));
            }
            if (!pending.IsEmpty()) { return Fail(error, line, "dangling continuation"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 sudoers 文本。</summary>
        /// <param name="document">配置文档。</param>
        /// <returns>配置文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const SudoersDocument& document)
        {
            String output;
            for (const SudoersEntry& entry : document.Entries)
            {
                if (entry.Content.IsEmpty() ||
                    (entry.Kind != String("Defaults") && entry.Kind != String("Rule")))
                {
                    return String();
                }
                output.Append(entry.Content);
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

        [[nodiscard]] static SizeType CountWords(StringView text)
        {
            SizeType count = 0;
            SizeType i = 0;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                while (i < text.Length() && (text[i] == ' ' || text[i] == '\t')) { ++i; }
                if (i >= text.Length()) { break; }
                ++count;
                while (i < text.Length() && text[i] != ' ' && text[i] != '\t') { ++i; }
            }
            return count;
        }
    };
}  // namespace ASL::Formats
#endif
