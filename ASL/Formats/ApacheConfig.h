// ============================================================================
//  ASL/Formats/ApacheConfig.h
//  Apache HTTP 服务器配置读写（单层 Section 子集）
//
//    * 解析全局指令与 <Section argument> ... </Section> 块；
//    * 支持 # 注释、带引号参数与空值开关指令；
//    * 写出规范缩进形式；未闭合/错配标签报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_APACHECONFIG_H
#define ASL_FORMATS_APACHECONFIG_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>Apache 配置指令。</summary>
    struct ApacheDirective final
    {
        /// <summary>指令名。</summary>
        String Key;
        /// <summary>参数原文；无参数时为空。</summary>
        String Value;
    };

    /// <summary>Apache 配置块（如 &lt;Directory&gt;）。</summary>
    struct ApacheBlock final
    {
        /// <summary>块标签名。</summary>
        String Tag;
        /// <summary>块参数（可空）。</summary>
        String Argument;
        /// <summary>块内指令列表。</summary>
        Collections::List<ApacheDirective> Directives;
    };

    /// <summary>Apache 配置文档。</summary>
    struct ApacheConfigDocument final
    {
        /// <summary>全局指令列表。</summary>
        Collections::List<ApacheDirective> Global;
        /// <summary>块列表。</summary>
        Collections::List<ApacheBlock> Blocks;
    };

    /// <summary>Apache 配置解析与写出。</summary>
    class ApacheConfig final
    {
    public:
        /// <summary>解析 Apache 配置文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, ApacheConfigDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            ApacheConfigDocument document;
            ApacheBlock* current = nullptr;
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
                if (content[0] == '<')
                {
                    const bool closing = content.Length() > 1 && content[1] == '/';
                    const SizeType gt = content.IndexOf('>');
                    if (gt == InvalidIndex) { return Fail(error, line, "missing >"); }
                    StringView inside = StringView(content.Data() + (closing ? 2 : 1),
                                                   gt - (closing ? 2 : 1));
                    const SizeType space = inside.IndexOf(' ');
                    const StringView tag = space == InvalidIndex ? inside.Trim()
                                                                 : StringView(inside.Data(), space);
                    StringView arg = space == InvalidIndex ? StringView()
                                                           : StringView(inside.Data() + space,
                                                                        inside.Length() - space).Trim();
                    if (tag.IsEmpty()) { return Fail(error, line, "empty section tag"); }
                    if (closing)
                    {
                        if (current == nullptr || !current->Tag.Equals(tag))
                        {
                            return Fail(error, line, "mismatched closing section");
                        }
                        if (!arg.IsEmpty() && !arg.Equals(current->Argument))
                        {
                            return Fail(error, line, "mismatched closing argument");
                        }
                        current = nullptr;
                        continue;
                    }
                    if (current != nullptr)
                    {
                        return Fail(error, line, "nested sections not supported");
                    }
                    ApacheBlock block;
                    block.Tag = String(tag);
                    if (arg.Length() >= 2 && arg[0] == '"' && arg[arg.Length() - 1] == '"')
                    {
                        block.Argument = String(StringView(arg.Data() + 1, arg.Length() - 2));
                    }
                    else
                    {
                        block.Argument = String(arg);
                    }
                    document.Blocks.PushBack(std::move(block));
                    current = &document.Blocks[document.Blocks.Count() - 1];
                    continue;
                }
                SizeType cut = 0;
                while (cut < content.Length() && content[cut] != ' ' && content[cut] != '\t')
                {
                    ++cut;
                }
                ApacheDirective directive;
                directive.Key = String(StringView(content.Data(), cut));
                directive.Value = String(StringView(content.Data() + cut,
                                                    content.Length() - cut).Trim());
                if (current != nullptr) { current->Directives.PushBack(std::move(directive)); }
                else { document.Global.PushBack(std::move(directive)); }
            }
            if (current != nullptr) { return Fail(error, line, "unclosed section"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Apache 配置文本。</summary>
        /// <param name="document">配置文档。</param>
        /// <returns>配置文本；非法块时返回空串。</returns>
        [[nodiscard]] static String Write(const ApacheConfigDocument& document)
        {
            String output;
            for (const ApacheDirective& directive : document.Global)
            {
                if (!AppendDirective(output, directive, 0)) { return String(); }
            }
            for (const ApacheBlock& block : document.Blocks)
            {
                if (block.Tag.IsEmpty()) { return String(); }
                output.PushBack('<');
                output.Append(block.Tag);
                if (!block.Argument.IsEmpty())
                {
                    output.PushBack(' ');
                    output.Append(block.Argument.Contains(StringView(" "))
                                      ? String("\"") + block.Argument + String("\"")
                                      : block.Argument);
                }
                output.Append(String(">\n"));
                for (const ApacheDirective& directive : block.Directives)
                {
                    if (!AppendDirective(output, directive, 1)) { return String(); }
                }
                output.Append(String("</"));
                output.Append(block.Tag);
                output.Append(String(">\n"));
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

        [[nodiscard]] static bool AppendDirective(String& output,
                                                  const ApacheDirective& directive,
                                                  SizeType indent)
        {
            if (directive.Key.IsEmpty()) { return false; }
            for (SizeType i = 0; i < indent; ++i) { output.Append(String("    ")); }
            output.Append(directive.Key);
            if (!directive.Value.IsEmpty())
            {
                output.PushBack(' ');
                output.Append(directive.Value);
            }
            output.PushBack('\n');
            return true;
        }
    };
}  // namespace ASL::Formats
#endif
