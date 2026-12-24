// ============================================================================
//  ASL/Formats/EditorConfig.h
//  EditorConfig 配置读写
//
//    * 解析 root=true 与 [glob] 段中的 key=value；
//    * 支持 #/; 注释、大小写不敏感键名与值原文保留；
//    * 写出规范形式；缺括号/缺等号/段外键报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_EDITORCONFIG_H
#define ASL_FORMATS_EDITORCONFIG_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>EditorConfig 键值对。</summary>
    struct EditorConfigEntry final
    {
        /// <summary>键名（小写规范化）。</summary>
        String Key;
        /// <summary>值原文。</summary>
        String Value;
    };

    /// <summary>EditorConfig 文件 glob 段。</summary>
    struct EditorConfigSection final
    {
        /// <summary>glob 模式（含中括号）。</summary>
        String Pattern;
        /// <summary>段内属性列表。</summary>
        Collections::List<EditorConfigEntry> Entries;
    };

    /// <summary>EditorConfig 文档。</summary>
    struct EditorConfigDocument final
    {
        /// <summary>是否为顶层 root=true。</summary>
        bool Root = false;
        /// <summary>glob 段列表。</summary>
        Collections::List<EditorConfigSection> Sections;
    };

    /// <summary>EditorConfig 解析与写出。</summary>
    class EditorConfig final
    {
    public:
        /// <summary>解析 EditorConfig 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, EditorConfigDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            EditorConfigDocument document;
            bool root = false;
            EditorConfigSection* current = nullptr;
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
                if (content[0] == '[')
                {
                    if (!content.EndsWith(StringView("]")) || content.Length() < 3)
                    {
                        return Fail(error, line, "invalid section");
                    }
                    EditorConfigSection section;
                    section.Pattern = String(content);
                    document.Sections.PushBack(std::move(section));
                    current = &document.Sections[document.Sections.Count() - 1];
                    continue;
                }
                const SizeType equals = content.IndexOf('=');
                if (equals == InvalidIndex || equals == 0)
                {
                    return Fail(error, line, "missing =");
                }
                EditorConfigEntry entry;
                entry.Key = LowerAscii(StringView(content.Data(), equals).Trim());
                entry.Value = String(StringView(content.Data() + equals + 1,
                                                content.Length() - equals - 1).Trim());
                if (entry.Key.IsEmpty()) { return Fail(error, line, "empty key"); }
                if (current == nullptr)
                {
                    if (entry.Key != String("root")) { return Fail(error, line, "key outside section"); }
                    root = entry.Value == String("true") || entry.Value == String("TRUE");
                    continue;
                }
                current->Entries.PushBack(std::move(entry));
            }
            document.Root = root;
            output = std::move(document);
            return true;
        }

        /// <summary>写出 EditorConfig 文本。</summary>
        /// <param name="document">配置文档。</param>
        /// <returns>配置文本；段非法时返回空串。</returns>
        [[nodiscard]] static String Write(const EditorConfigDocument& document)
        {
            String output;
            if (document.Root) { output.Append(String("root = true\n")); }
            for (const EditorConfigSection& section : document.Sections)
            {
                if (section.Pattern.Length() < 3 || section.Pattern[0] != '[' ||
                    section.Pattern[section.Pattern.Length() - 1] != ']')
                {
                    return String();
                }
                output.Append(section.Pattern);
                output.PushBack('\n');
                for (const EditorConfigEntry& entry : section.Entries)
                {
                    if (entry.Key.IsEmpty()) { return String(); }
                    output.Append(entry.Key);
                    output.Append(String(" = "));
                    output.Append(entry.Value);
                    output.PushBack('\n');
                }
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

        [[nodiscard]] static String LowerAscii(StringView text)
        {
            String output;
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char ch = text[i];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                output.PushBack(ch);
            }
            return output;
        }
    };
}  // namespace ASL::Formats
#endif
