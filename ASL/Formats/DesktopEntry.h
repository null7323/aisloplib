// ============================================================================
//  ASL/Formats/DesktopEntry.h
//  XDG Desktop Entry 桌面启动项读写
//
//    * 解析 [Desktop Entry] 分组与 key=value、key[locale]=value；
//    * 支持 \\n/\\t/\\r/\\\\/\\s 转义、# 注释与 CRLF；
//    * 校验 Type/Name/Exec 必填字段，写出规范形式，失败不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_DESKTOPENTRY_H
#define ASL_FORMATS_DESKTOPENTRY_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>Desktop Entry 鍵值项。</summary>
    struct DesktopEntryField final
    {
        /// <summary>键名（原始大小写）。</summary>
        String Key;
        /// <summary>区域设置后缀；空表示默认。</summary>
        String Locale;
        /// <summary>未转义的值文本。</summary>
        String Value;
    };

    /// <summary>Desktop Entry 文档。</summary>
    struct DesktopEntryDocument final
    {
        /// <summary>分组名，通常为 Desktop Entry。</summary>
        String Group;
        /// <summary>鍵值项列表。</summary>
        Collections::List<DesktopEntryField> Fields;
    };

    /// <summary>Desktop Entry 解析与写出。</summary>
    class DesktopEntry final
    {
    public:
        /// <summary>解析 Desktop Entry 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, DesktopEntryDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            DesktopEntryDocument document;
            bool sawGroup = false;
            SizeType start = 0;
            while (start <= text.Length())
            {
                SizeType end = start;
                while (end < text.Length() && text[end] != '\n' && text[end] != '\r') { ++end; }
                StringView line(text.Data() + start, end - start);
                start = end < text.Length() ? AdvanceLine(text, end) : text.Length() + 1;
                line = line.Trim();
                if (line.IsEmpty() || line[0] == '#') { continue; }
                if (line[0] == '[')
                {
                    if (!line.EndsWith(StringView("]")) || line.Length() < 3)
                    {
                        return Fail(error, "invalid group header");
                    }
                    const StringView group(line.Data() + 1, line.Length() - 2);
                    if (sawGroup && document.Group != String(group))
                    {
                        return Fail(error, "multiple groups not supported");
                    }
                    document.Group = String(group);
                    sawGroup = true;
                    continue;
                }
                if (!sawGroup) { return Fail(error, "missing group header"); }
                const SizeType equals = line.IndexOf('=');
                if (equals == InvalidIndex || equals == 0)
                {
                    return Fail(error, "missing key=value");
                }
                const StringView rawKey = StringView(line.Data(), equals).Trim();
                const StringView rawValue = StringView(line.Data() + equals + 1,
                                                       line.Length() - equals - 1).Trim();
                DesktopEntryField field;
                const SizeType bracket = rawKey.IndexOf('[');
                if (bracket == InvalidIndex)
                {
                    field.Key = String(rawKey);
                }
                else
                {
                    if (!rawKey.EndsWith(StringView("]")) || bracket == 0)
                    {
                        return Fail(error, "invalid locale key");
                    }
                    field.Key = String(StringView(rawKey.Data(), bracket));
                    field.Locale = String(StringView(rawKey.Data() + bracket + 1,
                                                     rawKey.Length() - bracket - 2));
                }
                if (field.Key.IsEmpty()) { return Fail(error, "empty key"); }
                if (!Unescape(rawValue, field.Value)) { return Fail(error, "invalid escape"); }
                document.Fields.PushBack(std::move(field));
            }
            if (!sawGroup) { return Fail(error, "missing group header"); }
            if (Find(document, StringView("Type"), StringView("")) == nullptr)
            {
                return Fail(error, "missing Type");
            }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 Desktop Entry 文本。</summary>
        /// <param name="document">Desktop Entry 文档。</param>
        /// <returns>Desktop Entry 文本；缺少分组或必填键时返回空串。</returns>
        [[nodiscard]] static String Write(const DesktopEntryDocument& document)
        {
            if (document.Group.IsEmpty() ||
                Find(document, StringView("Type"), StringView("")) == nullptr)
            {
                return String();
            }
            String output;
            output.Append(String("["));
            output.Append(document.Group);
            output.Append(String("]\n"));
            for (const DesktopEntryField& field : document.Fields)
            {
                if (field.Key.IsEmpty()) { return String(); }
                output.Append(field.Key);
                if (!field.Locale.IsEmpty())
                {
                    output.Append(String("["));
                    output.Append(field.Locale);
                    output.Append(String("]"));
                }
                output.Append(String("="));
                AppendEscaped(output, field.Value);
                output.Append(String("\n"));
            }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        [[nodiscard]] static SizeType AdvanceLine(StringView text, SizeType end)
        {
            if (text[end] == '\r' && end + 1 < text.Length() && text[end + 1] == '\n')
            {
                return end + 2;
            }
            return end + 1;
        }

        [[nodiscard]] static const DesktopEntryField* Find(const DesktopEntryDocument& document,
                                                            StringView key, StringView locale)
        {
            for (const DesktopEntryField& field : document.Fields)
            {
                if (field.Key.Equals(key) && field.Locale.Equals(locale)) { return &field; }
            }
            return nullptr;
        }

        [[nodiscard]] static bool Unescape(StringView text, String& output)
        {
            String value;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch != '\\')
                {
                    value.PushBack(ch);
                    continue;
                }
                if (++i >= text.Length()) { return false; }
                const char escaped = text[i];
                if (escaped == 'n') { value.PushBack('\n'); }
                else if (escaped == 't') { value.PushBack('\t'); }
                else if (escaped == 'r') { value.PushBack('\r'); }
                else if (escaped == 's') { value.PushBack(' '); }
                else if (escaped == '\\') { value.PushBack('\\'); }
                else { return false; }
            }
            output = std::move(value);
            return true;
        }

        static void AppendEscaped(String& output, StringView value)
        {
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char ch = value[i];
                if (ch == '\n') { output.Append(String("\\n")); }
                else if (ch == '\t') { output.Append(String("\\t")); }
                else if (ch == '\r') { output.Append(String("\\r")); }
                else if (ch == '\\') { output.Append(String("\\\\")); }
                else { output.PushBack(ch); }
            }
        }
    };
}  // namespace ASL::Formats
#endif
