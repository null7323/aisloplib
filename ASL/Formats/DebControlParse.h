// ASL/Formats/DebControlParse.h
// Debian control 段落字段解析
#ifndef ASL_FORMATS_DEBCONTROLPARSE_H
#define ASL_FORMATS_DEBCONTROLPARSE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>Debian control 段落字段解析内核。</summary>
    class DebControlParse final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DebControlParse() = delete;
        /// <summary>解析单行 Key: Value 字段。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="key">输出字段名。</param>
        /// <param name="value">输出字段值（去前导空白）。</param>
        /// <returns>是合法字段行返回 true。</returns>
        [[nodiscard]] static bool IsFieldLine(StringView line, StringView& key, StringView& value)
        {
            SizeType colon = 0;
            while (colon < line.Length() && line[colon] != ':') { ++colon; }
            if (colon == 0 || colon >= line.Length()) { return false; }
            key = line.SubView(0, colon);
            SizeType start = colon + 1;
            while (start < line.Length() && line[start] == ' ') { ++start; }
            value = line.SubView(start);
            return true;
        }
        /// <summary>判断是否为续行（以空格或制表符开头）。</summary>
        /// <param name="line">输入行。</param>
        /// <returns>为续行返回 true。</returns>
        [[nodiscard]] static bool IsContinuation(StringView line) noexcept
        {
            return !line.IsEmpty() && (line[0] == ' ' || line[0] == '\t');
        }
        /// <summary>解析首个 control 段落的字段（忽略续行与空行）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="keys">输出字段名数组。</param>
        /// <param name="values">输出字段值数组。</param>
        /// <param name="capacity">输出容量。</param>
        /// <returns>字段数量，格式或容量非法返回 0。</returns>
        static SizeType ParseStanza(StringView text, StringView* keys, StringView* values, SizeType capacity)
        {
            SizeType count = 0;
            SizeType cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                SizeType end = cursor;
                while (end < text.Length() && text[end] != '\n') { ++end; }
                SizeType trimmed = end;
                if (trimmed > cursor && text[trimmed - 1] == '\r') { --trimmed; }
                const StringView line = text.SubView(cursor, trimmed - cursor);
                if (line.IsEmpty()) { break; }
                cursor = (end < text.Length()) ? end + 1 : end;
                if (IsContinuation(line)) { continue; }
                StringView key, value;
                if (!IsFieldLine(line, key, value)) { return 0; }
                if (count >= capacity) { return 0; }
                keys[count] = key; values[count] = value; ++count;
            }
            return count;
        }
    };
}
#endif  // ASL_FORMATS_DEBCONTROLPARSE_H
