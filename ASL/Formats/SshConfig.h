// ============================================================================
//  ASL/Formats/SshConfig.h
//  OpenSSH 客户端配置读写
//
//    * 解析全局选项与 Host/Match 条件块；
//    * 支持 # 注释、首尾引号去除与大小写不敏感的块关键字；
//    * 写出规范缩进形式；缺参数/空键/非 Host 块起始报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_SSHCONFIG_H
#define ASL_FORMATS_SSHCONFIG_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>SSH 配置选项。</summary>
    struct SshOption final
    {
        /// <summary>选项名（保留原始大小写）。</summary>
        String Key;
        /// <summary>选项值（去除外层单/双引号）。</summary>
        String Value;
    };

    /// <summary>SSH Host 或 Match 条件块。</summary>
    struct SshBlock final
    {
        /// <summary>块关键字，规范为 Host 或 Match。</summary>
        String Kind;
        /// <summary>条件模式或表达式。</summary>
        String Matcher;
        /// <summary>块内选项列表。</summary>
        Collections::List<SshOption> Options;
    };

    /// <summary>SSH 配置文件。</summary>
    struct SshConfigDocument final
    {
        /// <summary>全局选项列表（出现在首个条件块之前）。</summary>
        Collections::List<SshOption> Global;
        /// <summary>条件块列表。</summary>
        Collections::List<SshBlock> Blocks;
    };

    /// <summary>SSH 配置解析与写出。</summary>
    class SshConfig final
    {
    public:
        /// <summary>解析 OpenSSH 配置文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SshConfigDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SshConfigDocument document;
            SshBlock* current = nullptr;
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
                if (content.IsEmpty() || content[0] == '#') { continue; }
                const SizeType space = content.IndexOf(' ');
                const SizeType tab = content.IndexOf('\t');
                SizeType split = space;
                if (split == InvalidIndex || (tab != InvalidIndex && tab < split)) { split = tab; }
                if (split == InvalidIndex || split == 0)
                {
                    return Fail(error, line, "missing option value");
                }
                const StringView key = StringView(content.Data(), split);
                const StringView value = StringView(content.Data() + split + 1,
                                                    content.Length() - split - 1).Trim();
                if (value.IsEmpty()) { return Fail(error, line, "missing option value"); }
                const bool host = EqualsIgnoreCase(key, StringView("Host"));
                const bool match = EqualsIgnoreCase(key, StringView("Match"));
                if (host || match)
                {
                    SshBlock block;
                    block.Kind = host ? String("Host") : String("Match");
                    block.Matcher = Unquote(value);
                    document.Blocks.PushBack(std::move(block));
                    current = &document.Blocks[document.Blocks.Count() - 1];
                    continue;
                }
                SshOption option;
                option.Key = String(key);
                option.Value = Unquote(value);
                if (current != nullptr) { current->Options.PushBack(std::move(option)); }
                else { document.Global.PushBack(std::move(option)); }
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 OpenSSH 配置文本。</summary>
        /// <param name="document">配置文件。</param>
        /// <returns>配置文本；缺键或值非法时返回空串。</returns>
        [[nodiscard]] static String Write(const SshConfigDocument& document)
        {
            String output;
            for (const SshOption& option : document.Global)
            {
                if (option.Key.IsEmpty() || option.Value.IsEmpty()) { return String(); }
                AppendOption(output, option, false);
            }
            for (const SshBlock& block : document.Blocks)
            {
                if ((block.Kind != String("Host") && block.Kind != String("Match")) ||
                    block.Matcher.IsEmpty())
                {
                    return String();
                }
                output.Append(block.Kind);
                output.PushBack(' ');
                AppendValue(output, block.Matcher);
                output.PushBack('\n');
                for (const SshOption& option : block.Options)
                {
                    if (option.Key.IsEmpty() || option.Value.IsEmpty()) { return String(); }
                    AppendOption(output, option, true);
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

        [[nodiscard]] static bool EqualsIgnoreCase(StringView a, StringView b)
        {
            if (a.Length() != b.Length()) { return false; }
            const SizeType aLength = a.Length();
            for (SizeType i = 0; i < aLength; ++i)
            {
                char x = a[i]; char y = b[i];
                if (x >= 'A' && x <= 'Z') { x = static_cast<char>(x - 'A' + 'a'); }
                if (y >= 'A' && y <= 'Z') { y = static_cast<char>(y - 'A' + 'a'); }
                if (x != y) { return false; }
            }
            return true;
        }

        [[nodiscard]] static String Unquote(StringView value)
        {
            if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
            {
                return String(StringView(value.Data() + 1, value.Length() - 2));
            }
            return String(value);
        }

        static void AppendValue(String& output, StringView value)
        {
            bool needsQuote = value.IsEmpty();
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                if (value[i] == '#') { needsQuote = true; }
            }
            if (!needsQuote) { output.Append(value); return; }
            output.PushBack('"');
            output.Append(value);
            output.PushBack('"');
        }

        static void AppendOption(String& output, const SshOption& option, bool indent)
        {
            if (indent) { output.Append(String("    ")); }
            output.Append(option.Key);
            output.PushBack(' ');
            AppendValue(output, option.Value);
            output.PushBack('\n');
        }
    };
}  // namespace ASL::Formats
#endif
