// ============================================================================
//  ASL/Formats/Vmx.h
//  VMware VMX 虚拟机配置读写
//
//    * 解析 key = value 行，支持 # 注释、双引号与 \n/\t/\\/\" 转义；
//    * 允许重复键并按出现顺序保留；写出一律规范双引号形式；
//    * 缺等号/空键/未闭合引号报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_VMX_H
#define ASL_FORMATS_VMX_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>VMX 配置项。</summary>
    struct VmxEntry final
    {
        /// <summary>键名。</summary>
        String Key;
        /// <summary>值文本（已反转义）。</summary>
        String Value;
    };

    /// <summary>VMX 配置文档。</summary>
    struct VmxDocument final
    {
        /// <summary>配置项列表。</summary>
        Collections::List<VmxEntry> Entries;
    };

    /// <summary>VMX 解析与写出。</summary>
    class Vmx final
    {
    public:
        /// <summary>解析 VMX 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, VmxDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            VmxDocument document;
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
                const SizeType equals = content.IndexOf('=');
                if (equals == InvalidIndex) { return Fail(error, line, "missing ="); }
                const StringView key = StringView(content.Data(), equals).Trim();
                if (key.IsEmpty()) { return Fail(error, line, "empty key"); }
                const StringView raw = StringView(content.Data() + equals + 1,
                                                  content.Length() - equals - 1).Trim();
                if (raw.IsEmpty()) { return Fail(error, line, "missing value"); }
                VmxEntry entry;
                entry.Key = String(key);
                if (raw[0] == '"')
                {
                    if (raw.Length() < 2 || raw[raw.Length() - 1] != '"')
                    {
                        return Fail(error, line, "unclosed quote");
                    }
                    const StringView inner(raw.Data() + 1, raw.Length() - 2);
                    String decoded;
                    if (!Unescape(inner, decoded)) { return Fail(error, line, "invalid escape"); }
                    entry.Value = std::move(decoded);
                }
                else
                {
                    entry.Value = String(raw);
                }
                document.Entries.PushBack(std::move(entry));
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 VMX 文本。</summary>
        /// <param name="document">VMX 配置。</param>
        /// <returns>VMX 文本；条目非法时返回空串。</returns>
        [[nodiscard]] static String Write(const VmxDocument& document)
        {
            String output;
            for (const VmxEntry& entry : document.Entries)
            {
                if (entry.Key.IsEmpty()) { return String(); }
                output.Append(entry.Key);
                output.Append(String(" = \""));
                for (SizeType i = 0; i < entry.Value.Length(); ++i)
                {
                    const char ch = entry.Value[i];
                    if (ch == '\\' || ch == '"') { output.PushBack('\\'); output.PushBack(ch); }
                    else if (ch == '\n') { output.Append(String("\\n")); }
                    else if (ch == '\t') { output.Append(String("\\t")); }
                    else { output.PushBack(ch); }
                }
                output.Append(String("\"\n"));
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
