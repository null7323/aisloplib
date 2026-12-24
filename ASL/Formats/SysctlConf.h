// ============================================================================
//  ASL/Formats/SysctlConf.h
//  sysctl.conf 内核参数配置读写
//
//    * 解析 key = value 与 key value 两种写法，忽略 #/; 注释；
//    * 保留条目顺序与值原文；
//    * 写出规范 key = value；缺键/缺值报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_SYSCTLCONF_H
#define ASL_FORMATS_SYSCTLCONF_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>sysctl 参数条目。</summary>
    struct SysctlEntry final
    {
        /// <summary>参数名（点分键）。</summary>
        String Key;
        /// <summary>参数值。</summary>
        String Value;
    };

    /// <summary>sysctl.conf 文档。</summary>
    struct SysctlDocument final
    {
        /// <summary>条目列表。</summary>
        Collections::List<SysctlEntry> Entries;
    };

    /// <summary>sysctl.conf 解析与写出。</summary>
    class SysctlConf final
    {
    public:
        /// <summary>解析 sysctl.conf 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SysctlDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SysctlDocument document;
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
                const SizeType semi = content.IndexOf(';');
                SizeType cut = hash;
                if (cut == InvalidIndex || (semi != InvalidIndex && semi < cut)) { cut = semi; }
                if (cut != InvalidIndex) { content = StringView(content.Data(), cut); }
                content = content.Trim();
                if (content.IsEmpty()) { continue; }
                const SizeType equals = content.IndexOf('=');
                if (equals == InvalidIndex)
                {
                    const SizeType space = FindSpace(content);
                    if (space == InvalidIndex) { return Fail(error, line, "missing value"); }
                    SysctlEntry entry;
                    entry.Key = String(StringView(content.Data(), space));
                    entry.Value = String(StringView(content.Data() + space + 1,
                                                    content.Length() - space - 1).Trim());
                    if (entry.Key.IsEmpty() || entry.Value.IsEmpty())
                    {
                        return Fail(error, line, "empty key or value");
                    }
                    document.Entries.PushBack(std::move(entry));
                    continue;
                }
                SysctlEntry entry;
                entry.Key = String(StringView(content.Data(), equals).Trim());
                entry.Value = String(StringView(content.Data() + equals + 1,
                                                content.Length() - equals - 1).Trim());
                if (entry.Key.IsEmpty() || entry.Value.IsEmpty())
                {
                    return Fail(error, line, "empty key or value");
                }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 sysctl.conf 文本。</summary>
        /// <param name="document">配置文档。</param>
        /// <returns>配置文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const SysctlDocument& document)
        {
            String output;
            for (const SysctlEntry& entry : document.Entries)
            {
                if (entry.Key.IsEmpty() || entry.Value.IsEmpty()) { return String(); }
                output.Append(entry.Key);
                output.Append(String(" = "));
                output.Append(entry.Value);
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

        [[nodiscard]] static SizeType FindSpace(StringView text)
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == ' ' || text[i] == '\t') { return i; }
            }
            return InvalidIndex;
        }
    };
}  // namespace ASL::Formats
#endif
