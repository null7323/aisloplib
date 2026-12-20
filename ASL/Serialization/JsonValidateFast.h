// ============================================================================
//  ASL/Serialization/JsonValidateFast.h
//  RFC 8259 JSON 严格校验：无分配递归下降 + 嵌套深度上限 + 数字/转义语法
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  不可信网络输入在构造 JSON DOM 前应先确认语法合法，否则解析器可能
//  在错误路径上分配大量临时节点。本文件直接在字符串视图上按文法校验
//  对象、数组、字符串、数字、true/false/null，拒绝前导零、尾逗号、控制
//  字符与非法转义，并限制嵌套深度避免栈溢出，通过后才继续后续解析。
// ============================================================================
#ifndef ASL_SERIALIZATION_JSONVALIDATEFAST_H
#define ASL_SERIALIZATION_JSONVALIDATEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>严格 JSON 语法校验工具。</summary>
    class JsonValidateFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonValidateFast() = delete;

        /// <summary>校验文本是否为完整合法的 JSON 值（允许首尾空白）。</summary>
        /// <param name="text">待校验文本。</param>
        /// <returns>合法返回 true；空文本或存在尾随内容返回 false。</returns>
        [[nodiscard]] static bool Validate(StringView text) noexcept
        {
            SizeType pos = 0;
            SkipWhitespace(text, pos);
            if (!ParseValue(text, pos, 0)) { return false; }
            SkipWhitespace(text, pos);
            return pos == text.Length();
        }

        /// <summary>校验文本是否为单个合法 JSON 数字（不含首尾空白）。</summary>
        /// <param name="text">数字文本。</param>
        /// <returns>符合 JSON number 文法返回 true。</returns>
        [[nodiscard]] static bool ValidateNumber(StringView text) noexcept
        {
            SizeType pos = 0;
            if (!ParseNumber(text, pos)) { return false; }
            return pos == text.Length();
        }

    private:
        [[nodiscard]] static bool IsWhitespace(char ch) noexcept
        {
            return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r';
        }

        static void SkipWhitespace(StringView text, SizeType& pos) noexcept
        {
            while (pos < text.Length() && IsWhitespace(text[pos])) { ++pos; }
        }

        [[nodiscard]] static bool IsDigit(char ch) noexcept
        {
            return ch >= '0' && ch <= '9';
        }

        [[nodiscard]] static bool IsHex(char ch) noexcept
        {
            return (ch >= '0' && ch <= '9') || (ch >= 'a' && ch <= 'f') ||
                   (ch >= 'A' && ch <= 'F');
        }

        [[nodiscard]] static bool MatchLiteral(StringView text, SizeType& pos,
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
            pos += i;
            return true;
        }

        [[nodiscard]] static bool ParseNumber(StringView text,
                                                SizeType& pos) noexcept
        {
            const SizeType length = text.Length();
            if (pos >= length) { return false; }
            if (text[pos] == '-') { ++pos; }
            if (pos >= length) { return false; }
            if (text[pos] == '0')
            {
                ++pos;
            }
            else if (text[pos] >= '1' && text[pos] <= '9')
            {
                while (pos < length && IsDigit(text[pos])) { ++pos; }
            }
            else
            {
                return false;
            }
            if (pos < length && text[pos] == '.')
            {
                ++pos;
                if (pos >= length || !IsDigit(text[pos])) { return false; }
                while (pos < length && IsDigit(text[pos])) { ++pos; }
            }
            if (pos < length && (text[pos] == 'e' || text[pos] == 'E'))
            {
                ++pos;
                if (pos < length && (text[pos] == '+' || text[pos] == '-'))
                {
                    ++pos;
                }
                if (pos >= length || !IsDigit(text[pos])) { return false; }
                while (pos < length && IsDigit(text[pos])) { ++pos; }
            }
            return true;
        }

        [[nodiscard]] static bool ParseString(StringView text,
                                                SizeType& pos) noexcept
        {
            const SizeType length = text.Length();
            if (pos >= length || text[pos] != '"') { return false; }
            ++pos;
            while (pos < length)
            {
                const char ch = text[pos++];
                if (ch == '"') { return true; }
                if (static_cast<unsigned char>(ch) < 0x20u) { return false; }
                if (ch != '\\') { continue; }
                if (pos >= length) { return false; }
                const char escape = text[pos++];
                if (escape == '"' || escape == '\\' || escape == '/' ||
                    escape == 'b' || escape == 'f' || escape == 'n' ||
                    escape == 'r' || escape == 't')
                {
                    continue;
                }
                if (escape != 'u' || pos + 4 > length) { return false; }
                for (SizeType i = 0; i < 4; ++i)
                {
                    if (!IsHex(text[pos + i])) { return false; }
                }
                pos += 4;
            }
            return false;
        }

        [[nodiscard]] static bool ParseValue(StringView text, SizeType& pos,
                                               SizeType depth) noexcept
        {
            if (depth > 128) { return false; }
            SkipWhitespace(text, pos);
            if (pos >= text.Length()) { return false; }
            const char ch = text[pos];
            if (ch == '{') { return ParseObject(text, pos, depth); }
            if (ch == '[') { return ParseArray(text, pos, depth); }
            if (ch == '"') { return ParseString(text, pos); }
            if (ch == 't') { return MatchLiteral(text, pos, "true"); }
            if (ch == 'f') { return MatchLiteral(text, pos, "false"); }
            if (ch == 'n') { return MatchLiteral(text, pos, "null"); }
            if (ch == '-' || IsDigit(ch)) { return ParseNumber(text, pos); }
            return false;
        }

        [[nodiscard]] static bool ParseArray(StringView text, SizeType& pos,
                                               SizeType depth) noexcept
        {
            ++pos;
            SkipWhitespace(text, pos);
            if (pos < text.Length() && text[pos] == ']')
            {
                ++pos;
                return true;
            }
            while (true)
            {
                SkipWhitespace(text, pos);
                if (!ParseValue(text, pos, depth + 1)) { return false; }
                SkipWhitespace(text, pos);
                if (pos >= text.Length()) { return false; }
                if (text[pos] == ',')
                {
                    ++pos;
                    continue;
                }
                if (text[pos] == ']')
                {
                    ++pos;
                    return true;
                }
                return false;
            }
        }

        [[nodiscard]] static bool ParseObject(StringView text, SizeType& pos,
                                                SizeType depth) noexcept
        {
            ++pos;
            SkipWhitespace(text, pos);
            if (pos < text.Length() && text[pos] == '}')
            {
                ++pos;
                return true;
            }
            while (true)
            {
                SkipWhitespace(text, pos);
                if (!ParseString(text, pos)) { return false; }
                SkipWhitespace(text, pos);
                if (pos >= text.Length() || text[pos] != ':') { return false; }
                ++pos;
                SkipWhitespace(text, pos);
                if (!ParseValue(text, pos, depth + 1)) { return false; }
                SkipWhitespace(text, pos);
                if (pos >= text.Length()) { return false; }
                if (text[pos] == ',')
                {
                    ++pos;
                    continue;
                }
                if (text[pos] == '}')
                {
                    ++pos;
                    return true;
                }
                return false;
            }
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_JSONVALIDATEFAST_H
