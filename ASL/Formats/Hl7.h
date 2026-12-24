// ============================================================================
//  ASL/Formats/Hl7.h
//  HL7 v2 管道分隔消息（MSH/PID/OBX 等）读写
//
//    * 每条段以 3 字符段名开头后接 '|'，字段按 '|' 切分并保留空字段；
//    * MSH 段的 Fields[0] 是编码字符（MSH-2），不再重复分隔符；
//    * 行分隔符接受 \r、\n 与 \r\n；空行忽略；不含字段的段报错；
//    * SplitComponents 按 '^' 切分并解码 \F\ \S\ \T\ \R\ \E\ 转义。
// ============================================================================
#ifndef ASL_FORMATS_HL7_H
#define ASL_FORMATS_HL7_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>一条 HL7 段。</summary>
    struct Hl7Segment final
    {
        /// <summary>段名（3 字符，如 MSH/PID/OBX）。</summary>
        String Name;
        /// <summary>字段列表（不含段名；MSH 首项为编码字符）。</summary>
        Collections::List<String> Fields;
    };

    /// <summary>HL7 消息。</summary>
    struct Hl7Message final
    {
        /// <summary>段列表。</summary>
        Collections::List<Hl7Segment> Segments;
    };

    /// <summary>HL7 管道消息读写器。</summary>
    class Hl7 final
    {
    public:
        /// <summary>解析 HL7 管道消息。</summary>
        /// <param name="text">消息文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, Hl7Message& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Hl7Message message;
            SizeType pos = 0;
            const SizeType textLength = text.Length();
            while (pos < textLength)
            {
                SizeType end = pos;
                while (end < text.Length() && text[end] != '\r' && text[end] != '\n') { ++end; }
                const StringView line(text.Data() + pos, end - pos);
                if (end < text.Length() && text[end] == '\r' && end + 1 < text.Length() &&
                    text[end + 1] == '\n') { pos = end + 2; }
                else if (end < text.Length()) { pos = end + 1; }
                else { pos = text.Length(); }
                if (line.IsEmpty()) { continue; }
                if (line.Length() < 4 || line[3] != '|')
                {
                    return Fail(error, "segment must start with 3-char name and '|'");
                }
                Hl7Segment segment;
                for (SizeType i = 0; i < 3; ++i)
                {
                    const char ch = line[i];
                    if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')))
                    {
                        return Fail(error, "invalid segment name");
                    }
                    segment.Name.PushBack(ch);
                }
                SizeType start = 4;
                while (start <= line.Length())
                {
                    SizeType next = start;
                    while (next < line.Length() && line[next] != '|') { ++next; }
                    segment.Fields.PushBack(String(line.Data() + start, next - start));
                    if (next >= line.Length()) { break; }
                    start = next + 1;
                }
                message.Segments.PushBack(std::move(segment));
            }
            if (message.Segments.IsEmpty())
            {
                return Fail(error, "message has no segments");
            }
            output = std::move(message);
            return true;
        }

        /// <summary>写出 HL7 管道消息（行以 \r 分隔）。</summary>
        /// <param name="message">消息。</param>
        /// <returns>文本；段名非法或没有字段时返回空串。</returns>
        [[nodiscard]] static String Write(const Hl7Message& message)
        {
            if (message.Segments.IsEmpty()) { return String(); }
            String out;
            for (SizeType index = 0; index < message.Segments.Count(); ++index)
            {
                const Hl7Segment& segment = message.Segments[index];
                if (segment.Name.Length() != 3 || segment.Fields.IsEmpty()) { return String(); }
                for (SizeType i = 0; i < 3; ++i)
                {
                    const char ch = segment.Name[i];
                    if (!((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')))
                    {
                        return String();
                    }
                }
                if (index != 0) { out.PushBack('\r'); }
                out.Append(segment.Name);
                for (const String& field : segment.Fields)
                {
                    out.PushBack('|');
                    out.Append(field);
                }
            }
            return out;
        }

        /// <summary>切分字段为分量并解码 HL7 转义。</summary>
        /// <param name="field">原始字段文本。</param>
        /// <returns>分量列表。</returns>
        [[nodiscard]] static Collections::List<String> SplitComponents(const String& field)
        {
            Collections::List<String> parts;
            String current;
            const SizeType fieldLength = field.Length();
            for (SizeType i = 0; i < fieldLength; ++i)
            {
                const char ch = field[i];
                if (ch == '^')
                {
                    parts.PushBack(current);
                    current = String();
                    continue;
                }
                if (ch == '\\' && i + 2 < field.Length() && field[i + 2] == '\\')
                {
                    const char code = field[i + 1];
                    char decoded = 0;
                    if (code == 'F') { decoded = '|'; }
                    else if (code == 'S') { decoded = '^'; }
                    else if (code == 'T') { decoded = '&'; }
                    else if (code == 'R') { decoded = '~'; }
                    else if (code == 'E') { decoded = '\\'; }
                    if (decoded != 0)
                    {
                        current.PushBack(decoded);
                        i += 2;
                        continue;
                    }
                }
                current.PushBack(ch);
            }
            parts.PushBack(current);
            return parts;
        }

        /// <summary>转义字段分量中的保留字符。</summary>
        /// <param name="text">原文。</param>
        /// <returns>转义后的文本（不含 ^ 分隔符）。</returns>
        [[nodiscard]] static String EscapeComponent(StringView text)
        {
            String out;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                switch (text[i])
                {
                case '|': out.Append(String("\\F\\")); break;
                case '^': out.Append(String("\\S\\")); break;
                case '&': out.Append(String("\\T\\")); break;
                case '~': out.Append(String("\\R\\")); break;
                case '\\': out.Append(String("\\E\\")); break;
                default: out.PushBack(text[i]); break;
                }
            }
            return out;
        }

    private:
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }
    };
}  // namespace ASL::Formats
#endif
