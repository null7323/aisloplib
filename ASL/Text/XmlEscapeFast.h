// ============================================================================
//  ASL/Text/XmlEscapeFast.h
//  XML 文本/属性转义与实体还原：查表分支 + 单次预留写出
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  生成 XML、SVG、配置与日志片段时需要把 & < > 以及属性内的引号转义；
//  读入配置时又要还原命名实体与数字字符引用。逐字符字符串拼接会产生大量
//  临时对象；本文件一次扫描预留输出，查表写出固定实体，并把常见命名
//  实体与十进制/十六进制引用解码回 UTF-8 字节。
// ============================================================================
#ifndef ASL_TEXT_XMLESCAPEFAST_H
#define ASL_TEXT_XMLESCAPEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>XML 转义与实体还原工具。</summary>
    class XmlEscapeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XmlEscapeFast() = delete;

        /// <summary>转义 XML 文本内容（只处理 &amp; &lt; &gt;）。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeText(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(EscapedLength(text, false));
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                AppendEscaped(output, text[i], false);
            }
            return output.Length();
        }

        /// <summary>转义 XML 属性值（额外处理双引号与单引号）。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapeAttribute(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(EscapedLength(text, true));
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                AppendEscaped(output, text[i], true);
            }
            return output.Length();
        }

        /// <summary>计算转义后的精确字节长度。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="attribute">true 时额外转义单双引号。</param>
        /// <returns>输出字节数。</returns>
        [[nodiscard]] static SizeType EscapedLength(StringView text,
                                                     bool attribute) noexcept
        {
            SizeType total = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                total += EscapeWidth(text[i], attribute);
            }
            return total;
        }

        /// <summary>还原 XML 实体的文本，支持命名实体与数字字符引用。</summary>
        /// <param name="text">含实体的输入文本。</param>
        /// <param name="output">输出字符串，先清空后写入。</param>
        /// <returns>输出字节数；无法识别的实体原样保留。</returns>
        [[nodiscard]] static SizeType Unescape(StringView text, String& output)
        {
            output.Clear();
            output.Reserve(text.Length());
            SizeType i = 0;
            const SizeType length = text.Length();
            while (i < length)
            {
                if (text[i] != '&')
                {
                    output.PushBack(text[i++]);
                    continue;
                }
                const SizeType consumed = DecodeEntity(text, i, output);
                if (consumed == 0)
                {
                    output.PushBack(text[i++]);
                }
                else
                {
                    i += consumed;
                }
            }
            return output.Length();
        }

    private:
        [[nodiscard]] static UInt8 EscapeWidth(char ch, bool attribute) noexcept
        {
            if (ch == '&') { return 5; }
            if (ch == '<' || ch == '>') { return 4; }
            if (attribute && ch == '"') { return 6; }
            if (attribute && ch == '\'') { return 6; }
            return 1;
        }

        static void AppendEscaped(String& output, char ch, bool attribute)
        {
            switch (ch)
            {
            case '&': output.Reserve(output.Length() + 5); output.PushBack('&'); output.PushBack('a');
                output.PushBack('m'); output.PushBack('p'); output.PushBack(';'); return;
            case '<': output.Reserve(output.Length() + 4); output.PushBack('&'); output.PushBack('l');
                output.PushBack('t'); output.PushBack(';'); return;
            case '>': output.Reserve(output.Length() + 4); output.PushBack('&'); output.PushBack('g');
                output.PushBack('t'); output.PushBack(';'); return;
            case '"':
                if (attribute)
                {
                    output.Reserve(output.Length() + 6);
                    output.PushBack('&'); output.PushBack('q'); output.PushBack('u');
                    output.PushBack('o'); output.PushBack('t'); output.PushBack(';');
                    return;
                }
                break;
            case '\'':
                if (attribute)
                {
                    output.Reserve(output.Length() + 6);
                    output.PushBack('&'); output.PushBack('a'); output.PushBack('p');
                    output.PushBack('o'); output.PushBack('s'); output.PushBack(';');
                    return;
                }
                break;
            default:
                break;
            }
            output.PushBack(ch);
        }

        [[nodiscard]] static bool MatchAt(StringView text, SizeType pos,
                                           const char* literal) noexcept
        {
            SizeType i = 0;
            while (literal[i] != '\0')
            {
                if (pos + i >= text.Length() || text[pos + i] != literal[i])
                {
                    return false;
                }
                ++i;
            }
            return true;
        }

        static void AppendUtf8(String& output, UInt32 codePoint)
        {
            if (codePoint < 0x80)
            {
                output.PushBack(static_cast<char>(codePoint));
            }
            else if (codePoint < 0x800)
            {
                output.PushBack(static_cast<char>(0xC0 | (codePoint >> 6)));
                output.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
            else if (codePoint < 0x10000)
            {
                output.PushBack(static_cast<char>(0xE0 | (codePoint >> 12)));
                output.PushBack(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                output.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
            else if (codePoint <= 0x10FFFF)
            {
                output.PushBack(static_cast<char>(0xF0 | (codePoint >> 18)));
                output.PushBack(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
                output.PushBack(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                output.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
            }
        }

        [[nodiscard]] static SizeType DecodeEntity(StringView text, SizeType pos,
                                                    String& output)
        {
            if (MatchAt(text, pos, "&amp;")) { output.PushBack('&'); return 5; }
            if (MatchAt(text, pos, "&lt;")) { output.PushBack('<'); return 4; }
            if (MatchAt(text, pos, "&gt;")) { output.PushBack('>'); return 4; }
            if (MatchAt(text, pos, "&quot;")) { output.PushBack('"'); return 6; }
            if (MatchAt(text, pos, "&apos;")) { output.PushBack('\''); return 6; }
            if (pos + 2 >= text.Length() || text[pos + 1] != '#') { return 0; }
            SizeType cursor = pos + 2;
            bool hex = false;
            if (cursor < text.Length() && (text[cursor] == 'x' || text[cursor] == 'X'))
            {
                hex = true;
                ++cursor;
            }
            const SizeType digitStart = cursor;
            UInt32 value = 0;
            while (cursor < text.Length() && text[cursor] != ';')
            {
                const char ch = text[cursor];
                UInt32 digit = 0;
                if (ch >= '0' && ch <= '9') { digit = static_cast<UInt32>(ch - '0'); }
                else if (hex && ch >= 'a' && ch <= 'f')
                {
                    digit = static_cast<UInt32>(ch - 'a' + 10);
                }
                else if (hex && ch >= 'A' && ch <= 'F')
                {
                    digit = static_cast<UInt32>(ch - 'A' + 10);
                }
                else { return 0; }
                if (value > 0x10FFFFu) { return 0; }
                value = value * (hex ? 16u : 10u) + digit;
                ++cursor;
            }
            if (cursor == digitStart || cursor >= text.Length() || text[cursor] != ';')
            {
                return 0;
            }
            if (value > 0x10FFFFu || (value >= 0xD800u && value <= 0xDFFFu)) { return 0; }
            AppendUtf8(output, value);
            return cursor - pos + 1;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_XMLESCAPEFAST_H
