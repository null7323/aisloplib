// ============================================================================
//  ASL/Net/MediaTypeFast.h
//  Content-Type 媒体类型与参数解析：大小写归一、引用值反转义
// ============================================================================
#ifndef ASL_NET_MEDIATYPEFAST_H
#define ASL_NET_MEDIATYPEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>媒体类型（type/subtype; name=value）解析工具。</summary>
    class MediaTypeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MediaTypeFast() = delete;

        /// <summary>解析媒体类型主类型与子类型（小写归一）。</summary>
        /// <param name="text">Content-Type 文本。</param>
        /// <param name="type">输出主类型（小写）；失败时为空。</param>
        /// <param name="subtype">输出子类型（小写）；失败时为空。</param>
        /// <returns>含合法 token/token 返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, String& type,
                                         String& subtype)
        {
            type.Clear();
            subtype.Clear();
            const StringView trimmed = Trim(text);
            if (trimmed.IsEmpty()) { return false; }
            SizeType end = 0;
            while (end < trimmed.Length() && trimmed[end] != ';') { ++end; }
            const StringView media = Trim(trimmed.SubString(0, end));
            SizeType slash = InvalidIndex;
            for (SizeType index = 0; index < media.Length(); ++index)
            {
                if (media[index] != '/') { continue; }
                if (slash != InvalidIndex) { return false; }
                slash = index;
            }
            if (slash == InvalidIndex || slash == 0 || slash + 1 >= media.Length())
            {
                return false;
            }
            const StringView left = media.SubString(0, slash);
            const StringView right = media.SubString(slash + 1);
            if (!IsToken(left) || !IsToken(right)) { return false; }
            AppendLower(left, type);
            AppendLower(right, subtype);
            return true;
        }

        /// <summary>提取指定参数值（参数名大小写不敏感，引用值反转义）。</summary>
        /// <param name="text">Content-Type 文本。</param>
        /// <param name="name">参数名。</param>
        /// <param name="value">输出参数值；未找到时为空。</param>
        /// <returns>找到合法参数返回 true。</returns>
        [[nodiscard]] static bool Parameter(StringView text, StringView name,
                                              String& value)
        {
            value.Clear();
            SizeType position = 0;
            while (position < text.Length() && text[position] != ';') { ++position; }
            if (position >= text.Length()) { return false; }
            ++position;
            while (position < text.Length())
            {
                while (position < text.Length() &&
                       (text[position] == ' ' || text[position] == '\t'))
                {
                    ++position;
                }
                if (position >= text.Length()) { break; }
                if (text[position] == ';')
                {
                    ++position;
                    continue;
                }
                const SizeType nameStart = position;
                while (position < text.Length() && text[position] != '=' &&
                       text[position] != ';')
                {
                    ++position;
                }
                if (position >= text.Length() || text[position] == ';')
                {
                    if (position < text.Length()) { ++position; }
                    continue;
                }
                const StringView paramName =
                    Trim(text.SubString(nameStart, position - nameStart));
                ++position;
                while (position < text.Length() &&
                       (text[position] == ' ' || text[position] == '\t'))
                {
                    ++position;
                }
                String parsed;
                if (position < text.Length() && text[position] == '"')
                {
                    ++position;
                    bool closed = false;
                    while (position < text.Length())
                    {
                        const char ch = text[position++];
                        if (ch == '"')
                        {
                            closed = true;
                            break;
                        }
                        if (ch == '\\' && position < text.Length())
                        {
                            parsed.PushBack(text[position++]);
                        }
                        else
                        {
                            parsed.PushBack(ch);
                        }
                    }
                    if (!closed) { return false; }
                    while (position < text.Length() && text[position] != ';')
                    {
                        ++position;
                    }
                }
                else
                {
                    const SizeType valueStart = position;
                    while (position < text.Length() && text[position] != ';')
                    {
                        ++position;
                    }
                    const StringView raw =
                        Trim(text.SubString(valueStart, position - valueStart));
                    for (SizeType index = 0; index < raw.Length(); ++index)
                    {
                        parsed.PushBack(raw[index]);
                    }
                }
                if (EqualsIgnoreCase(paramName, name))
                {
                    value = parsed;
                    return true;
                }
                if (position < text.Length() && text[position] == ';') { ++position; }
            }
            return false;
        }

    private:
        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>判断是否为 HTTP token 字符。</summary>
        /// <param name="ch">字节。</param>
        /// <returns>合法 token 字符返回 true。</returns>
        [[nodiscard]] static bool IsTokenChar(char ch) noexcept
        {
            if ((ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') ||
                (ch >= '0' && ch <= '9'))
            {
                return true;
            }
            switch (ch)
            {
            case '!': case '#': case '$': case '%': case '&': case '\'': case '*':
            case '+': case '-': case '.': case '^': case '_': case '`': case '|':
            case '~':
                return true;
            default:
                return false;
            }
        }

        /// <summary>判断整个视图是否非空且全为 token 字符。</summary>
        /// <param name="text">待检查文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsToken(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                if (!IsTokenChar(text[index])) { return false; }
            }
            return true;
        }

        /// <summary>追加小写文本。</summary>
        /// <param name="text">源文本。</param>
        /// <param name="output">目标字符串。</param>
        static void AppendLower(StringView text, String& output)
        {
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                char ch = text[index];
                if (ch >= 'A' && ch <= 'Z') { ch = static_cast<char>(ch - 'A' + 'a'); }
                output.PushBack(ch);
            }
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略大小写相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            for (SizeType index = 0; index < left.Length(); ++index)
            {
                char a = left[index];
                char b = right[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_MEDIATYPEFAST_H
