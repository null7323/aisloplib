// ASL/Serialization/XmlEscapeCodec.h
// XML 文本转义与反转义
#ifndef ASL_SERIALIZATION_XMLESCAPECODEC_H
#define ASL_SERIALIZATION_XMLESCAPECODEC_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Serialization
{
    /// <summary>XML 文本转义与反转义工具。</summary>
    class XmlEscapeCodec final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XmlEscapeCodec() = delete;
        /// <summary>判断文本是否需要 XML 转义。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>需要返回 true。</returns>
        [[nodiscard]] static bool NeedsEscape(StringView text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '&' || ch == '<' || ch == '>' || ch == '"' || ch == '\'') { return true; }
            }
            return false;
        }
        /// <summary>计算转义后的字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapedSize(StringView text) noexcept
        {
            SizeType total = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '&') { total += 5; }
                else if (ch == '<' || ch == '>') { total += 4; }
                else if (ch == '"' || ch == '\'') { total += 6; }
                else { ++total; }
            }
            return total;
        }
        /// <summary>把文本转义为 XML 逃逸文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>输出字节数。</returns>
        static SizeType Escape(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const char ch = text[i];
                if (ch == '&') { output.Append(StringView("&amp;")); }
                else if (ch == '<') { output.Append(StringView("&lt;")); }
                else if (ch == '>') { output.Append(StringView("&gt;")); }
                else if (ch == '"') { output.Append(StringView("&quot;")); }
                else if (ch == '\'') { output.Append(StringView("&apos;")); }
                else { output.PushBack(ch); }
            }
            return output.Length();
        }
        /// <summary>反转义 XML 实体（含十进制与十六进制数字实体）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出字符串（先清空）。</param>
        /// <returns>实体合法返回 true；失败清空。</returns>
        [[nodiscard]] static bool Unescape(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (text[i] != '&') { output.PushBack(text[i]); continue; }
                SizeType semicolon = i + 1;
                while (semicolon < text.Length() && text[semicolon] != ';' &&
                       semicolon - i < 12) { ++semicolon; }
                if (semicolon >= text.Length() || text[semicolon] != ';')
                {
                    output.Clear();
                    return false;
                }
                const StringView entity = text.SubView(i + 1, semicolon - i - 1);
                if (entity == StringView("amp")) { output.PushBack('&'); }
                else if (entity == StringView("lt")) { output.PushBack('<'); }
                else if (entity == StringView("gt")) { output.PushBack('>'); }
                else if (entity == StringView("quot")) { output.PushBack('"'); }
                else if (entity == StringView("apos")) { output.PushBack('\''); }
                else if (!entity.IsEmpty() && entity[0] == '#')
                {
                    UInt32 code = 0;
                    bool hex = entity.Length() > 1 && (entity[1] == 'x' || entity[1] == 'X');
                    const SizeType start = hex ? 2 : 1;
                    if (start >= entity.Length()) { output.Clear(); return false; }
                    for (SizeType k = start; k < entity.Length(); ++k)
                    {
                        const char ch = entity[k];
                        int digit = -1;
                        if (ch >= '0' && ch <= '9') { digit = ch - '0'; }
                        else if (hex && ch >= 'a' && ch <= 'f') { digit = ch - 'a' + 10; }
                        else if (hex && ch >= 'A' && ch <= 'F') { digit = ch - 'A' + 10; }
                        if (digit < 0 || (!hex && digit >= 10)) { output.Clear(); return false; }
                        code = code * (hex ? 16u : 10u) + static_cast<UInt32>(digit);
                        if (code > 0x10FFFFu) { output.Clear(); return false; }
                    }
                    if (code == 0 || (code >= 0xD800u && code <= 0xDFFFu)) { output.Clear(); return false; }
                    AppendUtf8(code, output);
                }
                else { output.Clear(); return false; }
                i = semicolon;
            }
            return true;
        }
    private:
        /// <summary>追加 UTF-8 编码码点。</summary>
        /// <param name="codePoint">码点。</param>
        /// <param name="output">目标字符串。</param>
        /// <returns>无返回值。</returns>
        static void AppendUtf8(UInt32 codePoint, String& output)
        {
            if (codePoint < 0x80u) { output.PushBack(static_cast<char>(codePoint)); }
            else if (codePoint < 0x800u)
            {
                output.PushBack(static_cast<char>(0xC0u | (codePoint >> 6)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
            else if (codePoint < 0x10000u)
            {
                output.PushBack(static_cast<char>(0xE0u | (codePoint >> 12)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
            else
            {
                output.PushBack(static_cast<char>(0xF0u | (codePoint >> 18)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)));
                output.PushBack(static_cast<char>(0x80u | (codePoint & 0x3Fu)));
            }
        }
    };
}
#endif  // ASL_SERIALIZATION_XMLESCAPECODEC_H
