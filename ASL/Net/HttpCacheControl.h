// ASL/Net/HttpCacheControl.h
// Cache-Control 指令解析：max-age 与指令存在性判断
#ifndef ASL_NET_HTTPCACHECONTROL_H
#define ASL_NET_HTTPCACHECONTROL_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Net
{
    /// <summary>Cache-Control 指令解析工具。</summary>
    class HttpCacheControl final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpCacheControl() = delete;
        /// <summary>提取 max-age 秒数。</summary>
        /// <param name="header">Cache-Control 字段值。</param>
        /// <param name="seconds">输出秒数。</param>
        /// <returns>存在且为合法十进制数返回 true。</returns>
        [[nodiscard]] static bool MaxAge(StringView header, UInt64& seconds)
        {
            seconds = 0;
            SizeType position = 0;
            const SizeType headerLength = header.Length();
            while (position < headerLength)
            {
                SizeType end = position;
                while (end < header.Length() && header[end] != ',') { ++end; }
                const StringView part = Trim(header.SubString(position, end - position));
                if (MatchPrefix(part, "max-age"))
                {
                    StringView rest = Trim(part.SubString(7));
                    if (rest.IsEmpty() || rest[0] != '=') { return false; }
                    rest = Trim(rest.SubString(1));
                    if (rest.Length() >= 2 && rest[0] == '"' && rest[rest.Length() - 1] == '"')
                    {
                        rest = rest.SubString(1, rest.Length() - 2);
                    }
                    return ParseUInt(rest, seconds);
                }
                position = end < header.Length() ? end + 1 : end;
            }
            return false;
        }
        /// <summary>判断是否包含指定指令（忽略参数部分）。</summary>
        /// <param name="header">Cache-Control 字段值。</param>
        /// <param name="name">指令名（大小写不敏感）。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] static bool HasDirective(StringView header, StringView name)
        {
            SizeType position = 0;
            const SizeType headerLength = header.Length();
            while (position < headerLength)
            {
                SizeType end = position;
                while (end < header.Length() && header[end] != ',') { ++end; }
                const StringView part = Trim(header.SubString(position, end - position));
                SizeType eq = part.Length();
                for (SizeType i = 0; i < part.Length(); ++i)
                {
                    if (part[i] == '=') { eq = i; break; }
                }
                if (EqualsIgnoreCase(Trim(part.SubString(0, eq)), name)) { return true; }
                position = end < header.Length() ? end + 1 : end;
            }
            return false;
        }
    private:
        /// <summary>去除首尾空白。</summary>
        /// <param name="text">输入视图。</param>
        /// <returns>裁剪结果。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType s = 0, e = text.Length();
            while (s < e && (text[s] == ' ' || text[s] == '\t')) { ++s; }
            while (e > s && (text[e - 1] == ' ' || text[e - 1] == '\t')) { --e; }
            return text.SubString(s, e - s);
        }
        /// <summary>判断前缀后接空白或 =。</summary>
        /// <param name="text">文本。</param>
        /// <param name="prefix">小写前缀。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchPrefix(StringView text, const char* prefix)
        {
            const StringView target(prefix);
            if (text.Length() < target.Length()) { return false; }
            if (!EqualsIgnoreCase(text.SubString(0, target.Length()), target)) { return false; }
            return text.Length() == target.Length() || text[target.Length()] == '=' ||
                   text[target.Length()] == ' ' || text[target.Length()] == '\t';
        }
        /// <summary>解析非负十进制整数。</summary>
        /// <param name="text">数字文本。</param>
        /// <param name="value">输出值。</param>
        /// <returns>合法且无溢出返回 true。</returns>
        [[nodiscard]] static bool ParseUInt(StringView text, UInt64& value) noexcept
        {
            if (text.IsEmpty()) { return false; }
            UInt64 result = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch < '0' || ch > '9') { return false; }
                const UInt64 d = static_cast<UInt64>(ch - '0');
                if (result > (0xFFFFFFFFFFFFFFFFull - d) / 10ull) { return false; }
                result = result * 10ull + d;
            }
            value = result;
            return true;
        }
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i], b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}
#endif  // ASL_NET_HTTPCACHECONTROL_H
