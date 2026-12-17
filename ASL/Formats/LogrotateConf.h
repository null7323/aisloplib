// ============================================================================
//  ASL/Formats/LogrotateConf.h
//  logrotate 配置读写
//
//    * 解析全局指令与 "路径 { 指令... }" 块，支持 # 注释；
//    * 支持单行内联花括号与多值指令；
//    * 写出规范缩进形式；缺花括号/空路径/缺参数报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_LOGROTATECONF_H
#define ASL_FORMATS_LOGROTATECONF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>logrotate 指令。</summary>
    struct LogrotateDirective final
    {
        /// <summary>指令名（如 daily、rotate）。</summary>
        String Key;
        /// <summary>参数文本；无参数时为空。</summary>
        String Value;
    };

    /// <summary>logrotate 路径块。</summary>
    struct LogrotateBlock final
    {
        /// <summary>日志路径或 glob 模式。</summary>
        String Path;
        /// <summary>块内指令列表。</summary>
        Collections::List<LogrotateDirective> Directives;
    };

    /// <summary>logrotate 配置文件。</summary>
    struct LogrotateDocument final
    {
        /// <summary>全局指令列表。</summary>
        Collections::List<LogrotateDirective> Global;
        /// <summary>日志块列表。</summary>
        Collections::List<LogrotateBlock> Blocks;
    };

    /// <summary>logrotate 解析与写出。</summary>
    class LogrotateConf final
    {
    public:
        /// <summary>解析 logrotate 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, LogrotateDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            LogrotateDocument document;
            LogrotateBlock* current = nullptr;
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
                const SizeType hash = content.IndexOf('#');
                if (hash != InvalidIndex) { content = StringView(content.Data(), hash); }
                content = content.Trim();
                if (content.IsEmpty()) { continue; }
                if (current != nullptr)
                {
                    const SizeType close = content.IndexOf('}');
                    if (close != InvalidIndex)
                    {
                        StringView before = StringView(content.Data(), close).Trim();
                        if (!before.IsEmpty() && !AddDirective(current->Directives, before))
                        {
                            return Fail(error, line, "missing directive key");
                        }
                        current = nullptr;
                        continue;
                    }
                    if (!AddDirective(current->Directives, content))
                    {
                        return Fail(error, line, "missing directive key");
                    }
                    continue;
                }
                const SizeType open = content.IndexOf('{');
                if (open != InvalidIndex)
                {
                    if (open == 0) { return Fail(error, line, "empty path"); }
                    const StringView path = StringView(content.Data(), open).Trim();
                    if (path.IsEmpty()) { return Fail(error, line, "empty path"); }
                    LogrotateBlock block;
                    block.Path = String(path);
                    document.Blocks.PushBack(std::move(block));
                    current = &document.Blocks[document.Blocks.Count() - 1];
                    const SizeType close = content.IndexOf('}', open + 1);
                    if (close != InvalidIndex)
                    {
                        StringView inside = StringView(content.Data() + open + 1, close - open - 1).Trim();
                        SizeType pos = 0;
                        while (pos < inside.Length())
                        {
                            while (pos < inside.Length() && (inside[pos] == ' ' || inside[pos] == '\t')) { ++pos; }
                            if (pos >= inside.Length()) { break; }
                            const SizeType begin = pos;
                            while (pos < inside.Length() && inside[pos] != ' ' && inside[pos] != '\t') { ++pos; }
                            LogrotateDirective directive;
                            directive.Key = String(StringView(inside.Data() + begin, pos - begin));
                            current->Directives.PushBack(std::move(directive));
                        }
                        current = nullptr;
                    }
                    continue;
                }
                if (content[0] == '}') { return Fail(error, line, "unmatched }"); }
                if (!AddDirective(document.Global, content))
                {
                    return Fail(error, line, "missing directive key");
                }
            }
            if (current != nullptr) { return Fail(error, line, "missing }"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 logrotate 文本。</summary>
        /// <param name="document">配置文档。</param>
        /// <returns>配置文本；块非法时返回空串。</returns>
        [[nodiscard]] static String Write(const LogrotateDocument& document)
        {
            String output;
            for (const LogrotateDirective& directive : document.Global)
            {
                if (directive.Key.IsEmpty()) { return String(); }
                output.Append(directive.Key);
                if (!directive.Value.IsEmpty())
                {
                    output.PushBack(' ');
                    output.Append(directive.Value);
                }
                output.PushBack('\n');
            }
            for (const LogrotateBlock& block : document.Blocks)
            {
                if (block.Path.IsEmpty()) { return String(); }
                output.Append(block.Path);
                output.Append(String(" {\n"));
                for (const LogrotateDirective& directive : block.Directives)
                {
                    if (directive.Key.IsEmpty()) { return String(); }
                    output.Append(String("    "));
                    output.Append(directive.Key);
                    if (!directive.Value.IsEmpty())
                    {
                        output.PushBack(' ');
                        output.Append(directive.Value);
                    }
                    output.PushBack('\n');
                }
                output.Append(String("}\n"));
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

        [[nodiscard]] static bool AddDirective(Collections::List<LogrotateDirective>& out,
                                               StringView content)
        {
            SizeType cut = 0;
            while (cut < content.Length() && content[cut] != ' ' && content[cut] != '\t')
            {
                ++cut;
            }
            if (cut == 0) { return false; }
            LogrotateDirective directive;
            directive.Key = String(StringView(content.Data(), cut));
            directive.Value = String(StringView(content.Data() + cut,
                                                content.Length() - cut).Trim());
            out.PushBack(std::move(directive));
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
