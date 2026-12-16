// ============================================================================
//  ASL/Formats/Json5.h
//  JSON5 解析与序列化（面向 Serialization::JsonValue）。
//
//  支持范围：
//    * 注释：// 行注释、/* 块注释 */；
//    * 键：允许不带引号的标识符（$ 与 _ 合法）；
//    * 字符串：单引号或双引号、\xHH、\uHHHH（含代理对）、反斜杠续行；
//    * 数字：十六进制、正负号、前导/尾随小数点、Infinity / NaN；
//    * 容器：对象与数组允许尾随逗号；可选关闭以上各扩展以接近严格 JSON。
//  输出：`Serialize` 生成 JSON5 文本（可配置无引号键、单引号、缩进与尾随逗号）。
// ============================================================================
#ifndef ASL_FORMATS_JSON5_H
#define ASL_FORMATS_JSON5_H

#include "../Core/Types.h"
#include "../Serialization/Json.h"
#include "../String.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <utility>

namespace ASL::Formats
{
    /// <summary>JSON5 解析选项（默认全部开启，设为 false 可收紧为严格 JSON）。</summary>
    struct Json5Options
    {
        /// <summary>允许 // 与 /* */ 注释。</summary>
        bool AllowComments = true;
        /// <summary>允许对象与数组的尾随逗号。</summary>
        bool AllowTrailingCommas = true;
        /// <summary>允许不带引号的对象键。</summary>
        bool AllowUnquotedKeys = true;
        /// <summary>允许单引号字符串。</summary>
        bool AllowSingleQuotes = true;
        /// <summary>允许 Infinity / NaN。</summary>
        bool AllowSpecialNumbers = true;
        /// <summary>最大嵌套深度。</summary>
        Int32 MaxDepth = 128;
    };

    /// <summary>JSON5 输出选项。</summary>
    struct Json5WriteOptions
    {
        /// <summary>合法的标识符键不加引号。</summary>
        bool UnquotedKeys = true;
        /// <summary>字符串使用单引号（默认双引号）。</summary>
        bool SingleQuotes = false;
        /// <summary>多行输出时最后一项也加逗号。</summary>
        bool TrailingComma = false;
        /// <summary>缩进空格数；0 表示紧凑单行输出。</summary>
        Int32 Indent = 2;
    };

    /// <summary>JSON5 编解码器。</summary>
    class Json5
    {
    public:
        /// <summary>解析 JSON5 文本。</summary>
        /// <param name="text">输入文本（UTF-8）。</param>
        /// <param name="out">输出值；失败时保持不变。</param>
        /// <param name="options">解析选项。</param>
        /// <param name="error">可选错误信息（含行号与列号）。</param>
        /// <returns>成功返回 true。</returns>
        static bool Parse(StringView text, Serialization::JsonValue& out,
                          const Json5Options& options = {}, String* error = nullptr)
        {
            Parser parser(text.Data(), text.Length(), options, error);
            Serialization::JsonValue result;
            if (!parser.ParseValue(result, 0)) { return false; }
            parser.SkipSpace();
            if (!parser.AtEnd())
            {
                (void)parser.Fail("unexpected trailing characters");
                return false;
            }
            out = std::move(result);
            return true;
        }

        /// <summary>序列化为 JSON5 文本。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="options">输出选项。</param>
        /// <returns>JSON5 文本。</returns>
        static String Serialize(const Serialization::JsonValue& value,
                                const Json5WriteOptions& options = {})
        {
            String output;
            WriteValue(value, output, options, 0);
            return output;
        }

    private:
        /// <summary>递归下降解析器。</summary>
        struct Parser
        {
            /// <summary>输入字节。</summary>
            const char* data = nullptr;
            /// <summary>输入长度。</summary>
            SizeType length = 0;
            /// <summary>当前读取位置。</summary>
            SizeType pos = 0;
            /// <summary>解析选项。</summary>
            Json5Options options;
            /// <summary>错误输出（可为 nullptr）。</summary>
            String* error = nullptr;

            /// <summary>构造解析器。</summary>
            /// <param name="source">输入字节。</param>
            /// <param name="size">输入长度。</param>
            /// <param name="settings">解析选项。</param>
            /// <param name="errorOut">错误输出。</param>
            Parser(const char* source, SizeType size, const Json5Options& settings,
                   String* errorOut)
                : data(source), length(size), options(settings), error(errorOut)
            {
            }

            /// <summary>是否到达末尾。</summary>
            /// <returns>无更多字符返回 true。</returns>
            [[nodiscard]] bool AtEnd() const noexcept { return pos >= length; }

            /// <summary>记录错误并返回 false（带行号/列号）。</summary>
            /// <param name="message">错误描述。</param>
            /// <returns>恒为 false。</returns>
            bool Fail(const char* message)
            {
                if (error == nullptr) { return false; }
                Int32 line = 1;
                Int32 column = 1;
                for (SizeType index = 0; index < pos && index < length; ++index)
                {
                    if (data[index] == '\n')
                    {
                        ++line;
                        column = 1;
                    }
                    else
                    {
                        ++column;
                    }
                }
                String text("line ");
                AppendNumber(text, line);
                text.Append(", column ");
                AppendNumber(text, column);
                text.Append(": ");
                text.Append(message);
                *error = text;
                return false;
            }

            /// <summary>跳过空白与注释。</summary>
            void SkipSpace()
            {
                while (pos < length)
                {
                    const char c = data[pos];
                    if (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' ||
                        c == '\v')
                    {
                        ++pos;
                        continue;
                    }
                    // UTF-8 BOM
                    if (pos == 0 && length >= 3 && static_cast<unsigned char>(data[0]) == 0xEF &&
                        static_cast<unsigned char>(data[1]) == 0xBB &&
                        static_cast<unsigned char>(data[2]) == 0xBF)
                    {
                        pos = 3;
                        continue;
                    }
                    if (options.AllowComments && c == '/' && pos + 1 < length)
                    {
                        if (data[pos + 1] == '/')
                        {
                            pos += 2;
                            while (pos < length && data[pos] != '\n') { ++pos; }
                            continue;
                        }
                        if (data[pos + 1] == '*')
                        {
                            pos += 2;
                            while (pos + 1 < length &&
                                   !(data[pos] == '*' && data[pos + 1] == '/'))
                            {
                                ++pos;
                            }
                            pos = (pos + 1 < length) ? pos + 2 : length;
                            continue;
                        }
                    }
                    break;
                }
            }

            /// <summary>解析一个值。</summary>
            /// <param name="out">输出值。</param>
            /// <param name="depth">当前嵌套深度。</param>
            /// <returns>成功返回 true。</returns>
            bool ParseValue(Serialization::JsonValue& out, Int32 depth)
            {
                if (depth > options.MaxDepth)
                {
                    return Fail("maximum nesting depth exceeded");
                }
                SkipSpace();
                if (AtEnd()) { return Fail("unexpected end of input"); }
                const char c = data[pos];
                if (c == '{') { return ParseObject(out, depth); }
                if (c == '[') { return ParseArray(out, depth); }
                if (c == '"' || c == '\'')
                {
                    if (c == '\'' && !options.AllowSingleQuotes)
                    {
                        return Fail("single-quoted strings are disabled");
                    }
                    String text;
                    if (!ParseString(text)) { return false; }
                    out = Serialization::JsonValue(text);
                    return true;
                }
                if (c == 't')
                {
                    if (!MatchWord("true")) { return Fail("invalid literal"); }
                    out = Serialization::JsonValue(true);
                    return true;
                }
                if (c == 'f')
                {
                    if (!MatchWord("false")) { return Fail("invalid literal"); }
                    out = Serialization::JsonValue(false);
                    return true;
                }
                if (c == 'n')
                {
                    if (!MatchWord("null")) { return Fail("invalid literal"); }
                    out = Serialization::JsonValue();
                    return true;
                }
                return ParseNumber(out);
            }

            /// <summary>匹配指定单词并前进。</summary>
            /// <param name="word">单词。</param>
            /// <returns>匹配返回 true。</returns>
            bool MatchWord(const char* word)
            {
                const SizeType wordLength = String(word).Length();
                if (pos + wordLength > length) { return false; }
                for (SizeType index = 0; index < wordLength; ++index)
                {
                    if (data[pos + index] != word[index]) { return false; }
                }
                pos += wordLength;
                return true;
            }

            /// <summary>解析对象。</summary>
            /// <param name="out">输出值。</param>
            /// <param name="depth">当前深度。</param>
            /// <returns>成功返回 true。</returns>
            bool ParseObject(Serialization::JsonValue& out, Int32 depth)
            {
                ++pos;   // '{'
                out = Serialization::JsonValue::MakeObject();
                while (true)
                {
                    SkipSpace();
                    if (AtEnd()) { return Fail("unterminated object"); }
                    if (data[pos] == '}')
                    {
                        ++pos;
                        return true;
                    }
                    String key;
                    if (!ParseKey(key)) { return false; }
                    SkipSpace();
                    if (AtEnd() || data[pos] != ':') { return Fail("expected ':'"); }
                    ++pos;
                    Serialization::JsonValue value;
                    if (!ParseValue(value, depth + 1)) { return false; }
                    out.Set(key, std::move(value));
                    SkipSpace();
                    if (AtEnd()) { return Fail("unterminated object"); }
                    if (data[pos] == ',')
                    {
                        ++pos;
                        SkipSpace();
                        if (!AtEnd() && data[pos] == '}')
                        {
                            if (!options.AllowTrailingCommas)
                            {
                                return Fail("trailing commas are disabled");
                            }
                            ++pos;
                            return true;
                        }
                        continue;
                    }
                    if (data[pos] == '}')
                    {
                        ++pos;
                        return true;
                    }
                    return Fail("expected ',' or '}'");
                }
            }

            /// <summary>解析数组。</summary>
            /// <param name="out">输出值。</param>
            /// <param name="depth">当前深度。</param>
            /// <returns>成功返回 true。</returns>
            bool ParseArray(Serialization::JsonValue& out, Int32 depth)
            {
                ++pos;   // '['
                out = Serialization::JsonValue::MakeArray();
                while (true)
                {
                    SkipSpace();
                    if (AtEnd()) { return Fail("unterminated array"); }
                    if (data[pos] == ']')
                    {
                        ++pos;
                        return true;
                    }
                    Serialization::JsonValue value;
                    if (!ParseValue(value, depth + 1)) { return false; }
                    out.Add(std::move(value));
                    SkipSpace();
                    if (AtEnd()) { return Fail("unterminated array"); }
                    if (data[pos] == ',')
                    {
                        ++pos;
                        SkipSpace();
                        if (!AtEnd() && data[pos] == ']')
                        {
                            if (!options.AllowTrailingCommas)
                            {
                                return Fail("trailing commas are disabled");
                            }
                            ++pos;
                            return true;
                        }
                        continue;
                    }
                    if (data[pos] == ']')
                    {
                        ++pos;
                        return true;
                    }
                    return Fail("expected ',' or ']'");
                }
            }

            /// <summary>解析对象键（带引号字符串或标识符）。</summary>
            /// <param name="key">输出键。</param>
            /// <returns>成功返回 true。</returns>
            bool ParseKey(String& key)
            {
                if (AtEnd()) { return Fail("expected object key"); }
                const char c = data[pos];
                if (c == '"' || c == '\'')
                {
                    if (c == '\'' && !options.AllowSingleQuotes)
                    {
                        return Fail("single-quoted strings are disabled");
                    }
                    return ParseString(key);
                }
                if (!options.AllowUnquotedKeys)
                {
                    return Fail("unquoted keys are disabled");
                }
                if (!IsIdentifierStart(c)) { return Fail("invalid object key"); }
                key = String();
                while (pos < length && IsIdentifierPart(data[pos]))
                {
                    key.PushBack(data[pos]);
                    ++pos;
                }
                return true;
            }

            /// <summary>解析字符串（当前字符为引号）。</summary>
            /// <param name="out">输出文本。</param>
            /// <returns>成功返回 true。</returns>
            bool ParseString(String& out)
            {
                const char quote = data[pos];
                ++pos;
                out = String();
                while (pos < length)
                {
                    const char c = data[pos];
                    if (c == quote)
                    {
                        ++pos;
                        return true;
                    }
                    if (c == '\n' || c == '\r')
                    {
                        return Fail("unescaped line break in string");
                    }
                    if (c != '\\')
                    {
                        out.PushBack(c);
                        ++pos;
                        continue;
                    }
                    ++pos;
                    if (AtEnd()) { return Fail("unterminated escape sequence"); }
                    const char escape = data[pos];
                    switch (escape)
                    {
                        case 'b': out.PushBack('\b'); ++pos; break;
                        case 'f': out.PushBack('\f'); ++pos; break;
                        case 'n': out.PushBack('\n'); ++pos; break;
                        case 'r': out.PushBack('\r'); ++pos; break;
                        case 't': out.PushBack('\t'); ++pos; break;
                        case 'v': out.PushBack('\v'); ++pos; break;
                        case '0': out.PushBack('\0'); ++pos; break;
                        case 'x':
                        {
                            ++pos;
                            if (pos + 2 > length) { return Fail("invalid \\x escape"); }
                            UInt32 value = 0;
                            for (Int32 index = 0; index < 2; ++index)
                            {
                                const Int32 digit = HexDigit(data[pos + index]);
                                if (digit < 0) { return Fail("invalid \\x escape"); }
                                value = value * 16 + static_cast<UInt32>(digit);
                            }
                            pos += 2;
                            AppendUtf8(out, value);
                            break;
                        }
                        case 'u':
                        {
                            ++pos;
                            UInt32 value = 0;
                            if (!ReadHex4(value)) { return Fail("invalid \\u escape"); }
                            if (value >= 0xD800 && value <= 0xDBFF && pos + 6 <= length &&
                                data[pos] == '\\' && data[pos + 1] == 'u')
                            {
                                SizeType saved = pos;
                                pos += 2;
                                UInt32 low = 0;
                                if (ReadHex4(low) && low >= 0xDC00 && low <= 0xDFFF)
                                {
                                    value = 0x10000 + ((value - 0xD800) << 10) +
                                            (low - 0xDC00);
                                }
                                else
                                {
                                    pos = saved;
                                }
                            }
                            AppendUtf8(out, value);
                            break;
                        }
                        case '\n': ++pos; break;   // 续行
                        case '\r':
                            ++pos;
                            if (!AtEnd() && data[pos] == '\n') { ++pos; }
                            break;
                        default: out.PushBack(escape); ++pos; break;
                    }
                }
                return Fail("unterminated string");
            }

            /// <summary>读取 4 位十六进制（当前位置起点），成功后前进。</summary>
            /// <param name="value">输出值。</param>
            /// <returns>成功返回 true。</returns>
            bool ReadHex4(UInt32& value)
            {
                if (pos + 4 > length) { return false; }
                value = 0;
                for (Int32 index = 0; index < 4; ++index)
                {
                    const Int32 digit = HexDigit(data[pos + index]);
                    if (digit < 0) { return false; }
                    value = value * 16 + static_cast<UInt32>(digit);
                }
                pos += 4;
                return true;
            }

            /// <summary>解析数字（含十六进制与 Infinity / NaN）。</summary>
            /// <param name="out">输出值。</param>
            /// <returns>成功返回 true。</returns>
            bool ParseNumber(Serialization::JsonValue& out)
            {
                bool negative = false;
                if (pos < length && (data[pos] == '+' || data[pos] == '-'))
                {
                    negative = data[pos] == '-';
                    ++pos;
                }
                if (MatchWord("Infinity"))
                {
                    if (!options.AllowSpecialNumbers)
                    {
                        return Fail("special numbers are disabled");
                    }
                    const double value = std::numeric_limits<double>::infinity();
                    out = Serialization::JsonValue(negative ? -value : value);
                    return true;
                }
                if (MatchWord("NaN"))
                {
                    if (!options.AllowSpecialNumbers)
                    {
                        return Fail("special numbers are disabled");
                    }
                    out = Serialization::JsonValue(std::numeric_limits<double>::quiet_NaN());
                    return true;
                }
                if (pos + 1 < length && data[pos] == '0' &&
                    (data[pos + 1] == 'x' || data[pos + 1] == 'X'))
                {
                    pos += 2;
                    UInt64 value = 0;
                    Int32 digits = 0;
                    while (pos < length)
                    {
                        const Int32 digit = HexDigit(data[pos]);
                        if (digit < 0) { break; }
                        if (value > (0xFFFFFFFFFFFFFFFFULL - static_cast<UInt64>(digit)) / 16)
                        {
                            return Fail("hexadecimal literal overflow");
                        }
                        value = value * 16 + static_cast<UInt64>(digit);
                        ++pos;
                        ++digits;
                    }
                    if (digits == 0) { return Fail("invalid hexadecimal literal"); }
                    if (negative)
                    {
                        if (value > 0x8000000000000000ULL)
                        {
                            return Fail("hexadecimal literal out of range");
                        }
                        out = Serialization::JsonValue(
                            static_cast<Int64>(0ULL - value));
                    }
                    else if (value > 0x7FFFFFFFFFFFFFFFULL)
                    {
                        out = Serialization::JsonValue(value);
                    }
                    else
                    {
                        out = Serialization::JsonValue(static_cast<Int64>(value));
                    }
                    return true;
                }
                const SizeType start = pos;
                bool seenDigit = false;
                while (pos < length && data[pos] >= '0' && data[pos] <= '9')
                {
                    ++pos;
                    seenDigit = true;
                }
                bool seenDot = false;
                if (pos < length && data[pos] == '.')
                {
                    seenDot = true;
                    ++pos;
                    while (pos < length && data[pos] >= '0' && data[pos] <= '9')
                    {
                        ++pos;
                        seenDigit = true;
                    }
                }
                if (!seenDigit) { return Fail("invalid number"); }
                bool seenExponent = false;
                if (pos < length && (data[pos] == 'e' || data[pos] == 'E'))
                {
                    seenExponent = true;
                    ++pos;
                    if (pos < length && (data[pos] == '+' || data[pos] == '-')) { ++pos; }
                    Int32 exponentDigits = 0;
                    while (pos < length && data[pos] >= '0' && data[pos] <= '9')
                    {
                        ++pos;
                        ++exponentDigits;
                    }
                    if (exponentDigits == 0) { return Fail("invalid exponent"); }
                }
                const SizeType digitCount = pos - start;
                if (!seenDot && !seenExponent)
                {
                    UInt64 magnitude = 0;
                    for (SizeType index = start; index < pos; ++index)
                    {
                        const UInt64 digit = static_cast<UInt64>(data[index] - '0');
                        if (magnitude > (0xFFFFFFFFFFFFFFFFULL - digit) / 10)
                        {
                            return Fail("integer literal overflow");
                        }
                        magnitude = magnitude * 10 + digit;
                    }
                    if (negative)
                    {
                        if (magnitude > 0x8000000000000000ULL)
                        {
                            return Fail("integer literal out of range");
                        }
                        out = Serialization::JsonValue(static_cast<Int64>(0ULL - magnitude));
                    }
                    else if (magnitude > 0x7FFFFFFFFFFFFFFFULL)
                    {
                        out = Serialization::JsonValue(magnitude);
                    }
                    else
                    {
                        out = Serialization::JsonValue(static_cast<Int64>(magnitude));
                    }
                    return true;
                }
                if (digitCount >= 120) { return Fail("number literal too long"); }
                char buffer[128] = {};
                for (SizeType index = 0; index < digitCount; ++index)
                {
                    buffer[index] = data[start + index];
                }
                buffer[digitCount] = '\0';
                double value = std::strtod(buffer, nullptr);
                out = Serialization::JsonValue(negative ? -value : value);
                return true;
            }

            /// <summary>十六进制字符转数值（非法返回 -1）。</summary>
            /// <param name="c">字符。</param>
            /// <returns>0..15 或 -1。</returns>
            [[nodiscard]] static Int32 HexDigit(char c) noexcept
            {
                if (c >= '0' && c <= '9') { return c - '0'; }
                if (c >= 'a' && c <= 'f') { return c - 'a' + 10; }
                if (c >= 'A' && c <= 'F') { return c - 'A' + 10; }
                return -1;
            }

            /// <summary>是否为标识符首字符。</summary>
            /// <param name="c">字符。</param>
            /// <returns>合法返回 true。</returns>
            [[nodiscard]] static bool IsIdentifierStart(char c) noexcept
            {
                return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_' ||
                       c == '$';
            }

            /// <summary>是否为标识符后续字符。</summary>
            /// <param name="c">字符。</param>
            /// <returns>合法返回 true。</returns>
            [[nodiscard]] static bool IsIdentifierPart(char c) noexcept
            {
                return IsIdentifierStart(c) || (c >= '0' && c <= '9');
            }

            /// <summary>追加十进制整数。</summary>
            /// <param name="out">输出。</param>
            /// <param name="value">整数。</param>
            static void AppendNumber(String& out, Int32 value)
            {
                char digits[12] = {};
                Int32 count = 0;
                if (value == 0) { out.PushBack('0'); return; }
                if (value < 0)
                {
                    out.PushBack('-');
                    value = -value;
                }
                while (value > 0 && count < 11)
                {
                    digits[count++] = static_cast<char>('0' + value % 10);
                    value /= 10;
                }
                while (count > 0) { out.PushBack(digits[--count]); }
            }

            /// <summary>追加 UTF-8 编码的码点。</summary>
            /// <param name="out">输出。</param>
            /// <param name="code">码点。</param>
            static void AppendUtf8(String& out, UInt32 code)
            {
                if (code <= 0x7F)
                {
                    out.PushBack(static_cast<char>(code));
                }
                else if (code <= 0x7FF)
                {
                    out.PushBack(static_cast<char>(0xC0 | (code >> 6)));
                    out.PushBack(static_cast<char>(0x80 | (code & 0x3F)));
                }
                else if (code <= 0xFFFF)
                {
                    out.PushBack(static_cast<char>(0xE0 | (code >> 12)));
                    out.PushBack(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                    out.PushBack(static_cast<char>(0x80 | (code & 0x3F)));
                }
                else
                {
                    out.PushBack(static_cast<char>(0xF0 | (code >> 18)));
                    out.PushBack(static_cast<char>(0x80 | ((code >> 12) & 0x3F)));
                    out.PushBack(static_cast<char>(0x80 | ((code >> 6) & 0x3F)));
                    out.PushBack(static_cast<char>(0x80 | (code & 0x3F)));
                }
            }
        };

        /// <summary>是否为合法标识符（用于省略键引号）。</summary>
        /// <param name="text">键文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsIdentifier(StringView text)
        {
            if (text.Length() == 0) { return false; }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char c = text.Data()[index];
                if (index == 0)
                {
                    if (!Parser::IsIdentifierStart(c)) { return false; }
                }
                else if (!Parser::IsIdentifierPart(c))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>写缩进。</summary>
        /// <param name="out">输出。</param>
        /// <param name="options">输出选项。</param>
        /// <param name="depth">深度。</param>
        static void WriteIndent(String& out, const Json5WriteOptions& options, Int32 depth)
        {
            if (options.Indent <= 0) { return; }
            out.PushBack('\n');
            for (Int32 i = 0; i < depth * options.Indent; ++i) { out.PushBack(' '); }
        }

        /// <summary>写字符串字面量。</summary>
        /// <param name="out">输出。</param>
        /// <param name="text">文本。</param>
        /// <param name="options">输出选项。</param>
        static void WriteString(String& out, StringView text,
                                const Json5WriteOptions& options)
        {
            const char quote = options.SingleQuotes ? '\'' : '"';
            out.PushBack(quote);
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char c = text.Data()[index];
                if (c == '\\' || c == quote)
                {
                    out.PushBack('\\');
                    out.PushBack(c);
                }
                else if (c == '\n') { out.Append("\\n"); }
                else if (c == '\r') { out.Append("\\r"); }
                else if (c == '\t') { out.Append("\\t"); }
                else if (c == '\b') { out.Append("\\b"); }
                else if (c == '\f') { out.Append("\\f"); }
                else if (static_cast<unsigned char>(c) < 0x20)
                {
                    char buffer[8] = {};
                    std::snprintf(buffer, sizeof(buffer), "\\u%04X",
                                  static_cast<unsigned int>(static_cast<unsigned char>(c)));
                    out.Append(buffer);
                }
                else
                {
                    out.PushBack(c);
                }
            }
            out.PushBack(quote);
        }

        /// <summary>写数字字面量。</summary>
        /// <param name="out">输出。</param>
        /// <param name="value">JSON 值。</param>
        static void WriteNumber(String& out, const Serialization::JsonValue& value)
        {
            if (value.IsIntegerValue())
            {
                char buffer[32] = {};
                if (value.IsUnsignedValue())
                {
                    std::snprintf(buffer, sizeof(buffer), "%llu",
                                  static_cast<unsigned long long>(value.AsUnsignedInteger()));
                }
                else
                {
                    std::snprintf(buffer, sizeof(buffer), "%lld",
                                  static_cast<long long>(value.AsInteger()));
                }
                out.Append(buffer);
                return;
            }
            const double number = value.AsNumber();
            if (std::isnan(number)) { out.Append("NaN"); return; }
            if (std::isinf(number))
            {
                out.Append(number < 0.0 ? "-Infinity" : "Infinity");
                return;
            }
            char buffer[64] = {};
            std::snprintf(buffer, sizeof(buffer), "%.17g", number);
            out.Append(buffer);
        }

        /// <summary>递归写值。</summary>
        /// <param name="value">值。</param>
        /// <param name="out">输出。</param>
        /// <param name="options">输出选项。</param>
        /// <param name="depth">深度。</param>
        static void WriteValue(const Serialization::JsonValue& value, String& out,
                               const Json5WriteOptions& options, Int32 depth)
        {
            using Serialization::JsonType;
            switch (value.Type())
            {
                case JsonType::Null: out.Append("null"); return;
                case JsonType::Boolean:
                    out.Append(value.AsBoolean() ? "true" : "false");
                    return;
                case JsonType::Number: WriteNumber(out, value); return;
                case JsonType::String:
                {
                    const String text = value.AsString();
                    WriteString(out, StringView(text), options);
                    return;
                }
                case JsonType::Array:
                {
                    const auto& items = value.Items();
                    if (items.Count() == 0)
                    {
                        out.Append("[]");
                        return;
                    }
                    out.PushBack('[');
                    for (SizeType index = 0; index < items.Count(); ++index)
                    {
                        if (index > 0) { out.PushBack(','); }
                        WriteIndent(out, options, depth + 1);
                        WriteValue(items[index], out, options, depth + 1);
                    }
                    if (options.Indent > 0)
                    {
                        if (options.TrailingComma) { out.PushBack(','); }
                        WriteIndent(out, options, depth);
                    }
                    out.PushBack(']');
                    return;
                }
                case JsonType::Object:
                {
                    const auto& members = value.Members();
                    if (members.Count() == 0)
                    {
                        out.Append("{}");
                        return;
                    }
                    out.PushBack('{');
                    for (SizeType index = 0; index < members.Count(); ++index)
                    {
                        if (index > 0) { out.PushBack(','); }
                        WriteIndent(out, options, depth + 1);
                        const String& key = members[index].First;
                        if (options.UnquotedKeys && IsIdentifier(StringView(key)))
                        {
                            out.Append(key);
                        }
                        else
                        {
                            WriteString(out, StringView(key), options);
                        }
                        out.PushBack(':');
                        if (options.Indent > 0) { out.PushBack(' '); }
                        WriteValue(members[index].Second, out, options, depth + 1);
                    }
                    if (options.Indent > 0)
                    {
                        if (options.TrailingComma) { out.PushBack(','); }
                        WriteIndent(out, options, depth);
                    }
                    out.PushBack('}');
                    return;
                }
                default: out.Append("null"); return;
            }
        }
    };
}  // namespace ASL::Formats

#endif  // ASL_FORMATS_JSON5_H
