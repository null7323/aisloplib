// ============================================================================
//  ASL/Formats/Sfz.h
//  SFZ 采样器乐器配置读写
//
//    * 解析 <global>/<group>/<region> 头与 key=value opcode；
//    * 支持 // 注释、CRLF 与引号路径值；
//    * 写出规范形式；段外 opcode/空段名/缺等号报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_SFZ_H
#define ASL_FORMATS_SFZ_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>SFZ opcode。</summary>
    struct SfzOpcode final
    {
        /// <summary>小写 opcode 名。</summary>
        String Key;
        /// <summary>值原文（引号已去除）。</summary>
        String Value;
    };

    /// <summary>SFZ 段（global/group/region/master 等）。</summary>
    struct SfzSection final
    {
        /// <summary>段类型名（不含尖括号）。</summary>
        String Kind;
        /// <summary>段内 opcode 列表。</summary>
        Collections::List<SfzOpcode> Opcodes;
    };

    /// <summary>SFZ 文档。</summary>
    struct SfzDocument final
    {
        /// <summary>段列表。</summary>
        Collections::List<SfzSection> Sections;
    };

    /// <summary>SFZ 解析与写出。</summary>
    class Sfz final
    {
    public:
        /// <summary>解析 SFZ 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, SfzDocument& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SfzDocument document;
            SfzSection* current = nullptr;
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
                const SizeType comment = content.IndexOf("//");
                if (comment != InvalidIndex) { content = StringView(content.Data(), comment); }
                content = content.Trim();
                if (content.IsEmpty()) { continue; }
                if (content[0] == '<')
                {
                    if (!content.EndsWith(StringView(">")) || content.Length() < 3)
                    {
                        return Fail(error, line, "invalid section header");
                    }
                    SfzSection section;
                    section.Kind = LowerAscii(StringView(content.Data() + 1, content.Length() - 2).Trim());
                    if (section.Kind.IsEmpty()) { return Fail(error, line, "empty section"); }
                    document.Sections.PushBack(std::move(section));
                    current = &document.Sections[document.Sections.Count() - 1];
                    continue;
                }
                if (current == nullptr) { return Fail(error, line, "opcode outside section"); }
                const SizeType equals = content.IndexOf('=');
                if (equals == InvalidIndex || equals == 0)
                {
                    return Fail(error, line, "missing =");
                }
                SfzOpcode opcode;
                opcode.Key = LowerAscii(StringView(content.Data(), equals).Trim());
                StringView value = StringView(content.Data() + equals + 1,
                                              content.Length() - equals - 1).Trim();
                if (value.Length() >= 2 && value[0] == '"' && value[value.Length() - 1] == '"')
                {
                    value = StringView(value.Data() + 1, value.Length() - 2);
                }
                opcode.Value = String(value);
                current->Opcodes.PushBack(std::move(opcode));
            }
            if (document.Sections.Count() == 0) { return Fail(error, 0, "no sections"); }
            output = std::move(document);
            return true;
        }

        /// <summary>写出 SFZ 文本。</summary>
        /// <param name="document">SFZ 文档。</param>
        /// <returns>SFZ 文本；段非法时返回空串。</returns>
        [[nodiscard]] static String Write(const SfzDocument& document)
        {
            if (document.Sections.Count() == 0) { return String(); }
            String output;
            for (const SfzSection& section : document.Sections)
            {
                if (section.Kind.IsEmpty()) { return String(); }
                output.PushBack('<');
                output.Append(section.Kind);
                output.Append(String(">\n"));
                for (const SfzOpcode& opcode : section.Opcodes)
                {
                    if (opcode.Key.IsEmpty()) { return String(); }
                    output.Append(opcode.Key);
                    output.PushBack('=');
                    if (opcode.Value.Contains(StringView(" ")))
                    {
                        output.PushBack('"');
                        output.Append(opcode.Value);
                        output.PushBack('"');
                    }
                    else
                    {
                        output.Append(opcode.Value);
                    }
                    output.PushBack('\n');
                }
            }
            return output;
        }

    private:
        static bool Fail(String* error, Int32 line, const char* message)
        {
            if (error == nullptr) { return false; }
            if (line <= 0) { *error = String(message); return false; }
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
