// ASL/Formats/KvLine.h
// 键值行解析与格式化（key=value / key: value，支持 # ; 注释行）
#ifndef ASL_FORMATS_KVLINE_H
#define ASL_FORMATS_KVLINE_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Formats
{
    /// <summary>简单键值行工具。</summary>
    class KvLine final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KvLine() = delete;

        /// <summary>解析一行键值文本。</summary>
        /// <param name="line">输入行。</param>
        /// <param name="key">输出键（先清空）。</param>
        /// <param name="value">输出值（先清空）。</param>
        /// <param name="separator">键值分隔符。</param>
        /// <param name="trim">是否裁剪键值首尾空白。</param>
        /// <returns>非空且键非空返回 true；注释/空行返回 false。</returns>
        static bool Parse(StringView line, String& key, String& value,
                          char separator = '=', bool trim = true)
        {
            key.Clear();
            key.Reserve(line.Length());
            value.Clear();
            value.Reserve(line.Length());
            const StringView body = trim ? Trim(line) : line;
            if (body.IsEmpty() || body[0] == '#' || body[0] == ';') { return false; }
            SizeType position = 0;
            while (position < body.Length() && body[position] != separator) { ++position; }
            if (position >= body.Length()) { return false; }
            StringView keyView = body.SubString(0, position);
            StringView valueView = body.SubString(position + 1);
            if (trim)
            {
                keyView = Trim(keyView);
                valueView = Trim(valueView);
            }
            if (keyView.IsEmpty()) { return false; }
            for (SizeType i = 0; i < keyView.Length(); ++i) { key.PushBack(keyView[i]); }
            for (SizeType i = 0; i < valueView.Length(); ++i) { value.PushBack(valueView[i]); }
            return true;
        }

        /// <summary>格式化键值行。</summary>
        /// <param name="key">键（非空且不含换行与分隔符）。</param>
        /// <param name="value">值（不含换行）。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <param name="separator">分隔符。</param>
        /// <returns>成功返回输出字节数；非法输入返回 0。</returns>
        static SizeType Format(StringView key, StringView value, String& output,
                               char separator = '=')
        {
            output.Clear();
            output.Reserve(key.Length());
            if (key.IsEmpty() || HasControlOr(key, separator) || HasControl(value))
            {
                return 0;
            }
            const SizeType keyLength = key.Length();
            for (SizeType i = 0; i < keyLength; ++i) { output.PushBack(key[i]); }
            output.PushBack(separator);
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i) { output.PushBack(value[i]); }
            return output.Length();
        }

    private:
        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>检查是否含换行或指定分隔符。</summary>
        /// <param name="text">文本。</param>
        /// <param name="separator">分隔符。</param>
        /// <returns>含非法字符返回 true。</returns>
        [[nodiscard]] static bool HasControlOr(StringView text, char separator) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == separator || text[i] == '\n' || text[i] == '\r' ||
                    text[i] == '\0') { return true; }
            }
            return false;
        }

        /// <summary>检查是否含 CR/LF/NUL。</summary>
        /// <param name="text">文本。</param>
        /// <returns>含控制换行返回 true。</returns>
        [[nodiscard]] static bool HasControl(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] == '\n' || text[i] == '\r' || text[i] == '\0') { return true; }
            }
            return false;
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_KVLINE_H
