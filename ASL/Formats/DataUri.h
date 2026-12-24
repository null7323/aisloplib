// ASL/Formats/DataUri.h
// data: URI
#ifndef ASL_FORMATS_DATAURI_H
#define ASL_FORMATS_DATAURI_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Formats
{
    /// <summary>data URI 摘要。</summary>
    struct DataUri
    {
        /// <summary>媒体类型（缺省为 text/plain）。</summary>
        String MediaType;
        /// <summary>charset 参数（可选）。</summary>
        String Charset;
        /// <summary>是否 base64 编码负载。</summary>
        bool IsBase64 = false;
        /// <summary>负载视图（编码后的原文）。</summary>
        StringView Payload;

        /// <summary>解析 data URI。</summary>
        /// <param name="text">URI 文本。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool Parse(StringView text, DataUri& uri)
        {
            uri = DataUri();
            const StringView body = text.Trim();
            if (!body.StartsWith(StringView("data:"))) { return false; }
            const StringView rest = body.SubString(5);
            const SizeType comma = rest.IndexOf(StringView(","));
            if (comma == InvalidIndex) { return false; }
            const StringView header = rest.SubString(0, comma);
            uri.Payload = rest.SubString(comma + 1);
            if (header.Length() == 0)
            {
                uri.MediaType = String("text/plain");
                return true;
            }
            SizeType start = 0;
            SizeType semicolon = 0;
            while (semicolon < header.Length() && header.Data()[semicolon] != ';') { ++semicolon; }
            if (semicolon == header.Length() || semicolon > 0)
            {
                uri.MediaType = header.SubString(0, semicolon).Trim().ToString();
                start = semicolon;
            }
            while (start < header.Length())
            {
                if (header.Data()[start] == ';') { ++start; }
                SizeType end = start;
                while (end < header.Length() && header.Data()[end] != ';') { ++end; }
                const StringView parameter = header.SubString(start, end - start).Trim();
                if (EqualsIgnoreCase(parameter, StringView("base64")))
                {
                    uri.IsBase64 = true;
                }
                else if (parameter.StartsWith(StringView("charset="))
                         || parameter.StartsWith(StringView("charset ="))
                         || StartsWithIgnoreCase(parameter, StringView("charset=")))
                {
                    const SizeType equals = parameter.IndexOf(StringView("="));
                    uri.Charset = parameter.SubString(equals + 1).Trim().ToString();
                }
                start = end;
            }
            if (uri.MediaType.IsEmpty()) { uri.MediaType = String("text/plain"); }
            return true;
        }
        /// <summary>负载字节数（base64 时按解码后估算）。</summary>
        /// <returns>字节数。</returns>
        [[nodiscard]] SizeType DecodedSize() const noexcept
        {
            if (!IsBase64) { return Payload.Length(); }
            SizeType padding = 0;
            for (SizeType index = Payload.Length(); index > 0; --index)
            {
                if (Payload.Data()[index - 1] != '=') { break; }
                ++padding;
            }
            const SizeType padded = (Payload.Length() + 3) / 4 * 4;
            const SizeType bytes = padded / 4 * 3;
            return bytes > padding ? bytes - padding : 0;
        }
    private:
        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>相同返回 true。</returns>
        static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType index = 0; index < leftLength; ++index)
            {
                char a = left.Data()[index];
                char b = right.Data()[index];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
        /// <summary>前缀比较（大小写不敏感）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="prefix">前缀。</param>
        /// <returns>匹配返回 true。</returns>
        static bool StartsWithIgnoreCase(StringView text, StringView prefix) noexcept
        {
            return text.Length() >= prefix.Length()
                && EqualsIgnoreCase(text.SubString(0, prefix.Length()), prefix);
        }
    };
}
#endif  // ASL_FORMATS_DATAURI_H
