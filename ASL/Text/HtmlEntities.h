#pragma once

// ============================================================================
//  ASL/Text/HtmlEntities.h
//  HTML 字符实体解码（命名实体 + 十进制/十六进制数值实体）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Text/Encodings/WebEncoders.h 里的 HtmlEncoder 只做编码（把 '&' '<' 等换成实体，
//  防 XSS），却没有反向操作：解析 HTML 片段、RSS 摘要或 HTML 邮件正文时，调用方
//  只能自己查表，一遇到 "&#x1F600;" 这类代理对之外的码点就写出非法 UTF-8。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * 常用 HTML5 命名实体（含 amp/lt/gt/quot/apos/nbsp/copy/reg/hellip/emdash 等）；
//  * &#169; 与 &#xA9; 数值实体，输出合法 UTF-8（含四字节 emoji）；
//  * 严格/宽容两种未知实体策略；严格模式把无效码点与未知名字报成带偏移的错误；
//  * 不会把 "&amp" 少掉的 ';' 误判成实体结尾，也不吞掉普通文本里的 '&'。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <cstdio>

namespace ASL::Text
{
    /// <summary>HTML 实体解码策略。</summary>
    struct HtmlEntityOptions final
    {
        /// <summary>未知命名实体是否报错；为 false 时原样保留 '&amp;unknown;' 的字节。</summary>
        bool StrictUnknown = false;
        /// <summary>数值实体指向非法码点（代理区、超过 U+10FFFF、NUL）时是否报错。</summary>
        bool StrictInvalidCodePoint = true;
    };

    // ========================================================================
    //  HtmlEntityDecoder
    // ========================================================================
    /// <summary>把 HTML 实体还原为 UTF-8 文本。</summary>
    /// <remarks>
    /// 无状态，所有接口都是静态的。解码只看字符语义，不解析标签结构：即使输入是
    /// 一段普通文本，里面的 '&amp;' 也会被还原，这正是 HTML 实体解码的契约。
    /// </remarks>
    class HtmlEntityDecoder final
    {
    private:
        /// <summary>命名实体表项。</summary>
        struct NamedEntity
        {
            /// <summary>不带 '&amp;' 与 ';' 的实体名。</summary>
            const char* Name;
            /// <summary>对应的 Unicode 码点。</summary>
            UInt32 CodePoint;
        };

        /// <summary>按名字长度分组的常用 HTML5 实体；查找线性扫描，表很小。</summary>
        static const NamedEntity* Entities() noexcept
        {
            static const NamedEntity table[] = {
                {"amp", 0x26u}, {"lt", 0x3Cu}, {"gt", 0x3Eu}, {"quot", 0x22u},
                {"apos", 0x27u}, {"nbsp", 0xA0u}, {"iexcl", 0xA1u}, {"cent", 0xA2u},
                {"pound", 0xA3u}, {"curren", 0xA4u}, {"yen", 0xA5u}, {"brvbar", 0xA6u},
                {"sect", 0xA7u}, {"uml", 0xA8u}, {"copy", 0xA9u}, {"ordf", 0xAAu},
                {"laquo", 0xABu}, {"not", 0xACu}, {"shy", 0xADu}, {"reg", 0xAEu},
                {"macr", 0xAFu}, {"deg", 0xB0u}, {"plusmn", 0xB1u}, {"sup2", 0xB2u},
                {"sup3", 0xB3u}, {"acute", 0xB4u}, {"micro", 0xB5u}, {"para", 0xB6u},
                {"middot", 0xB7u}, {"cedil", 0xB8u}, {"sup1", 0xB9u}, {"ordm", 0xBAu},
                {"raquo", 0xBBu}, {"frac14", 0xBCu}, {"frac12", 0xBDu}, {"frac34", 0xBEu},
                {"iquest", 0xBFu}, {"times", 0xD7u}, {"divide", 0xF7u},
                {"euro", 0x20ACu}, {"trade", 0x2122u}, {"hellip", 0x2026u},
                {"mdash", 0x2014u}, {"ndash", 0x2013u}, {"lsquo", 0x2018u},
                {"rsquo", 0x2019u}, {"ldquo", 0x201Cu}, {"rdquo", 0x201Du},
                {"bull", 0x2022u}, {"permil", 0x2030u}, {"lsaquo", 0x2039u},
                {"rsaquo", 0x203Au}, {"frasl", 0x2044u}, {"larr", 0x2190u},
                {"uarr", 0x2191u}, {"rarr", 0x2192u}, {"darr", 0x2193u},
                {"harr", 0x2194u}, {"minus", 0x2212u}, {"ne", 0x2260u},
                {"le", 0x2264u}, {"ge", 0x2265u}, {"approx", 0x2248u},
                {"infin", 0x221Eu}, {"sum", 0x2211u}, {"prod", 0x220Fu},
                {"int", 0x222Bu}, {"alpha", 0x3B1u}, {"beta", 0x3B2u},
                {"gamma", 0x3B3u}, {"delta", 0x3B4u}, {"pi", 0x3C0u},
                {"sigma", 0x3C3u}, {"omega", 0x3C9u},
                {nullptr, 0u}
            };
            return table;
        }

        /// <summary>查找命名实体。</summary>
        /// <param name="name">实体名（不含 '&amp;' 与 ';'）。</param>
        /// <param name="codePoint">输出码点。</param>
        /// <returns>找到返回 true。</returns>
        [[nodiscard]] static bool FindNamed(const String& name, UInt32& codePoint) noexcept
        {
            const NamedEntity* table = Entities();
            for (const NamedEntity* item = table; item->Name != nullptr; ++item)
            {
                SizeType length = 0;
                while (item->Name[length] != '\0') { ++length; }
                if (name.Length() != length)
                {
                    continue;
                }
                bool same = true;
                for (SizeType index = 0; index < length; ++index)
                {
                    if (name[index] != static_cast<char>(item->Name[index]))
                    {
                        same = false;
                        break;
                    }
                }
                if (same)
                {
                    codePoint = item->CodePoint;
                    return true;
                }
            }
            return false;
        }

        /// <summary>把一个码点编码为 UTF-8 并追加到输出。</summary>
        /// <param name="codePoint">Unicode 码点。</param>
        /// <param name="output">输出字符串。</param>
        /// <remarks>
        /// 严格按 RFC 3629 的区间切分：代理区（D800~DFFF）与超过 10FFFF 的值都不
        /// 是合法码点，调用方应在写入前校验；这里对它们输出替换字符 U+FFFD，
        /// 以免产生会被下游解析器拒绝的非法 UTF-8。
        /// </remarks>
        static void AppendUtf8(UInt32 codePoint, String& output)
        {
            if (codePoint > 0x10FFFFu || (codePoint >= 0xD800u && codePoint <= 0xDFFFu) ||
                codePoint == 0u)
            {
                codePoint = 0xFFFDu;
            }
            if (codePoint <= 0x7Fu)
            {
                const char ch = static_cast<char>(codePoint);
                output += String(&ch, 1);
            }
            else if (codePoint <= 0x7FFu)
            {
                const char bytes[2] = {
                    static_cast<char>(0xC0u | (codePoint >> 6)),
                    static_cast<char>(0x80u | (codePoint & 0x3Fu))
                };
                output += String(bytes, 2);
            }
            else if (codePoint <= 0xFFFFu)
            {
                const char bytes[3] = {
                    static_cast<char>(0xE0u | (codePoint >> 12)),
                    static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)),
                    static_cast<char>(0x80u | (codePoint & 0x3Fu))
                };
                output += String(bytes, 3);
            }
            else
            {
                const char bytes[4] = {
                    static_cast<char>(0xF0u | (codePoint >> 18)),
                    static_cast<char>(0x80u | ((codePoint >> 12) & 0x3Fu)),
                    static_cast<char>(0x80u | ((codePoint >> 6) & 0x3Fu)),
                    static_cast<char>(0x80u | (codePoint & 0x3Fu))
                };
                output += String(bytes, 4);
            }
        }

        /// <summary>解析 '&amp;' 之后的实体。</summary>
        /// <param name="text">完整输入。</param>
        /// <param name="start">'&amp;' 的下标。</param>
        /// <param name="options">解码策略。</param>
        /// <param name="output">输出字符串。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>返回 '&amp;;' 之后应继续扫描的下标；解析失败也返回可继续的位置。</returns>
        static SizeType DecodeOne(const String& text, SizeType start,
                                  const HtmlEntityOptions& options, String& output, String& error)
        {
            SizeType cursor = start + 1;
            if (cursor >= text.Length())
            {
                output += String("&");
                return cursor;
            }

            if (text[cursor] == '#')
            {
                ++cursor;
                const bool hexadecimal = (cursor < text.Length() &&
                                          (text[cursor] == 'x' || text[cursor] == 'X'));
                if (hexadecimal)
                {
                    ++cursor;
                }
                const SizeType digitsStart = cursor;
                UInt64 value = 0;
                bool overflow = false;
                const SizeType textLength = text.Length();
                while (cursor < textLength)
                {
                    const char ch = text[cursor];
                    UInt32 digit = 0;
                    if (ch >= '0' && ch <= '9')
                    {
                        digit = static_cast<UInt32>(ch - '0');
                    }
                    else if (hexadecimal && ch >= 'a' && ch <= 'f')
                    {
                        digit = static_cast<UInt32>(ch - 'a' + 10);
                    }
                    else if (hexadecimal && ch >= 'A' && ch <= 'F')
                    {
                        digit = static_cast<UInt32>(ch - 'A' + 10);
                    }
                    else
                    {
                        break;
                    }
                    if (value > 0x10FFFFull / 16ull)
                    {
                        overflow = true;
                    }
                    value = value * (hexadecimal ? 16ull : 10ull) + digit;
                    ++cursor;
                }
                if (digitsStart == cursor || cursor >= text.Length() || text[cursor] != ';')
                {
                    // 没有完整终止的 ';'：按普通文本处理整个 '&' 前缀。
                    output += String("&");
                    return start + 1;
                }
                ++cursor;
                if (overflow || value > 0x10FFFFull ||
                    (value >= 0xD800ull && value <= 0xDFFFull) || value == 0u)
                {
                    if (options.StrictInvalidCodePoint)
                    {
                        error = String("HtmlEntityDecoder: invalid numeric code point");
                        return cursor;
                    }
                }
                AppendUtf8(static_cast<UInt32>(value), output);
                return cursor;
            }

            const SizeType nameStart = cursor;
            while (cursor < text.Length() &&
                   ((text[cursor] >= 'a' && text[cursor] <= 'z') ||
                    (text[cursor] >= 'A' && text[cursor] <= 'Z') ||
                    (text[cursor] >= '0' && text[cursor] <= '9')))
            {
                ++cursor;
            }
            if (nameStart == cursor || cursor >= text.Length() || text[cursor] != ';')
            {
                output += String("&");
                return start + 1;
            }
            const String name = text.SubString(nameStart, cursor - nameStart);
            UInt32 codePoint = 0;
            ++cursor;
            if (!FindNamed(name, codePoint))
            {
                if (options.StrictUnknown)
                {
                    error = String("HtmlEntityDecoder: unknown named entity");
                    return cursor;
                }
                output += String("&");
                output += name;
                output += String(";");
                return cursor;
            }
            AppendUtf8(codePoint, output);
            return cursor;
        }

    public:
        /// <summary>解码 HTML 实体。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="options">解码策略。</param>
        /// <param name="output">输出容器；失败时清空。</param>
        /// <param name="error">失败原因与字符偏移；成功时清空。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 错误串里带上字符偏移，是因为 HTML 片段往往很长，只有"第几个字节出错"
        /// 才能把问题定位回模板源。宽容模式下未知实体与截断的 '&amp;' 都原样保留，
        /// 保证解码后再看文本不会出现信息丢失。
        /// </remarks>
        static bool Decode(const String& text, const HtmlEntityOptions& options,
                           String& output, String& error)
        {
            error = String();
            output = String();
            SizeType cursor = 0;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                if (text[cursor] != '&')
                {
                    const char ch = text[cursor];
                    output += String(&ch, 1);
                    ++cursor;
                    continue;
                }
                const SizeType before = output.Length();
                cursor = DecodeOne(text, cursor, options, output, error);
                if (!error.IsEmpty())
                {
                    char prefix[64];
                    std::snprintf(prefix, sizeof(prefix), "HtmlEntityDecoder: offset %llu: ",
                                  static_cast<unsigned long long>(before));
                    error = String(prefix) + error;
                    output = String();
                    return false;
                }
            }
            return true;
        }

        /// <summary>用默认策略解码 HTML 实体。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">输出容器。</param>
        /// <param name="error">失败原因。</param>
        /// <returns>成功返回 true。</returns>
        static bool Decode(const String& text, String& output, String& error)
        {
            return Decode(text, HtmlEntityOptions(), output, error);
        }

        /// <summary>宽容解码，永不失败。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>实体还原后的文本；非法实体按策略保留或替换为 U+FFFD。</returns>
        [[nodiscard]] static String DecodeLenient(const String& text)
        {
            String output;
            String error;
            HtmlEntityOptions options;
            options.StrictUnknown = false;
            options.StrictInvalidCodePoint = false;
            (void)Decode(text, options, output, error);
            return output;
        }
    };
}  // namespace ASL::Text
