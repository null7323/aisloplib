// ============================================================================
//  ASL/Serialization/JsonScan.h
//  JSON 只读扫描：跳过值、校验格式、解码字符串、统计数组元素
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  Serialization/Json.h 的 TryParse 会**构建整棵 JsonValue 树**。但在转发、
//  过滤、按路径挑字段这类场景里，调用方只想知道"这个值到哪结束"：把 10 MB
//  的响应完整物化一遍既费内存也费时间。本文件提供不分配树的扫描器：
//  SkipValue 只按语法推进游标，TryReadString 才按需解转义。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 严格 JSON 语法：字符串必须双引号、数字不允许前导零/NaN/Infinity、
//    对象键必须是字符串、拒绝尾逗号与注释；
//  * SkipValue 失败时**不修改**游标，调用方可原地报错；
//  * 递归深度可控（默认 64），避免恶意深嵌套把栈压爆；
//  * \uXXXX 支持 Basic Multilingual Plane 与代理对合并为 UTF-8。
// ============================================================================
#ifndef ASL_SERIALIZATION_JSONSCAN_H
#define ASL_SERIALIZATION_JSONSCAN_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Serialization
{
    /// <summary>JSON 只读扫描器。</summary>
    class JsonScan final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        JsonScan() = delete;

        /// <summary>跳过空白（空格、制表、回车、换行）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标。</param>
        static void SkipWhitespace(StringView text, SizeType& position) noexcept
        {
            const SizeType textLength = text.Length();
            while (position < textLength)
            {
                const char c = text[position];
                if (c == ' ' || c == '\t' || c == '\r' || c == '\n') { ++position; }
                else { break; }
            }
        }

        /// <summary>跳过一个完整的 JSON 值。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标（成功时停在值之后）。</param>
        /// <param name="maxDepth">最大嵌套深度。</param>
        /// <returns>成功返回 true；失败时游标不变。</returns>
        [[nodiscard]] static bool SkipValue(StringView text, SizeType& position,
                                            Int32 maxDepth = 64) noexcept
        {
            const SizeType saved = position;
            if (!SkipValueCore(text, position, maxDepth))
            {
                position = saved;
                return false;
            }
            return true;
        }

        /// <summary>校验整段文本是否恰好是一个 JSON 值。</summary>
        /// <param name="text">文本。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValidValue(StringView text) noexcept
        {
            SizeType position = 0;
            if (!SkipValue(text, position)) { return false; }
            SkipWhitespace(text, position);
            return position == text.Length();
        }

        /// <summary>解码一个 JSON 字符串（调用时游标须指向引号）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标（成功时停在闭引号之后）。</param>
        /// <param name="value">输出解码结果。</param>
        /// <returns>成功返回 true；失败时游标与输出不变。</returns>
        [[nodiscard]] static bool TryReadString(StringView text, SizeType& position,
                                                String& value) noexcept
        {
            const SizeType saved = position;
            if (position >= text.Length() || text[position] != '"') { return false; }
            SizeType cursor = position + 1;
            String decoded;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                const char c = text[cursor];
                if (c == '"')
                {
                    position = cursor + 1;
                    value = std::move(decoded);
                    return true;
                }
                if (c == '\\')
                {
                    if (cursor + 1 >= text.Length())
                    {
                        position = saved;
                        return false;
                    }
                    const char escape = text[cursor + 1];
                    cursor += 2;
                    switch (escape)
                    {
                        case '"': decoded.PushBack('"'); break;
                        case '\\': decoded.PushBack('\\'); break;
                        case '/': decoded.PushBack('/'); break;
                        case 'b': decoded.PushBack('\b'); break;
                        case 'f': decoded.PushBack('\f'); break;
                        case 'n': decoded.PushBack('\n'); break;
                        case 'r': decoded.PushBack('\r'); break;
                        case 't': decoded.PushBack('\t'); break;
                        case 'u':
                        {
                            UInt32 codePoint = 0;
                            if (!ReadHex4(text, cursor, codePoint))
                            {
                                position = saved;
                                return false;
                            }
                            if (codePoint >= 0xD800 && codePoint <= 0xDBFF &&
                                cursor + 1 < text.Length() && text[cursor] == '\\' &&
                                text[cursor + 1] == 'u')
                            {
                                UInt32 low = 0;
                                SizeType afterLow = cursor + 2;
                                if (ReadHex4(text, afterLow, low) && low >= 0xDC00 &&
                                    low <= 0xDFFF)
                                {
                                    codePoint = 0x10000 + ((codePoint - 0xD800) << 10) +
                                                (low - 0xDC00);
                                    cursor = afterLow;
                                }
                            }
                            AppendUtf8(decoded, codePoint);
                            break;
                        }
                        default:
                            position = saved;
                            return false;
                    }
                    continue;
                }
                if (static_cast<unsigned char>(c) < 0x20)
                {
                    position = saved;
                    return false;
                }
                decoded.PushBack(c);
                ++cursor;
            }
            position = saved;
            return false;
        }

        /// <summary>统计顶层数组的元素个数。</summary>
        /// <param name="text">数组文本。</param>
        /// <returns>元素个数；非法输入返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType CountArrayElements(StringView text) noexcept
        {
            SizeType position = 0;
            SkipWhitespace(text, position);
            if (position >= text.Length() || text[position] != '[') { return InvalidIndex; }
            ++position;
            SkipWhitespace(text, position);
            if (position < text.Length() && text[position] == ']') { return 0; }
            SizeType total = 0;
            while (true)
            {
                if (!SkipValue(text, position)) { return InvalidIndex; }
                ++total;
                SkipWhitespace(text, position);
                if (position >= text.Length()) { return InvalidIndex; }
                if (text[position] == ',') { ++position; continue; }
                if (text[position] == ']') { return total; }
                return InvalidIndex;
            }
        }

    private:
        /// <summary>跳过一个值的核心实现。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标。</param>
        /// <param name="maxDepth">剩余深度。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SkipValueCore(StringView text, SizeType& position,
                                                Int32 maxDepth) noexcept
        {
            if (maxDepth <= 0) { return false; }
            SkipWhitespace(text, position);
            if (position >= text.Length()) { return false; }
            const char c = text[position];
            if (c == '"') { return SkipString(text, position); }
            if (c == '{') { return SkipObject(text, position, maxDepth); }
            if (c == '[') { return SkipArray(text, position, maxDepth); }
            if (c == 't')
            {
                if (MatchLiteral(text, position, "true")) { position += 4; return true; }
                return false;
            }
            if (c == 'f')
            {
                if (MatchLiteral(text, position, "false")) { position += 5; return true; }
                return false;
            }
            if (c == 'n')
            {
                if (MatchLiteral(text, position, "null")) { position += 4; return true; }
                return false;
            }
            return SkipNumber(text, position);
        }

        /// <summary>只跳过字符串（不解码，避免分配）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标（指向引号）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SkipString(StringView text, SizeType& position) noexcept
        {
            const SizeType saved = position;
            SizeType cursor = position + 1;
            const SizeType textLength = text.Length();
            while (cursor < textLength)
            {
                const char c = text[cursor];
                if (c == '"')
                {
                    position = cursor + 1;
                    return true;
                }
                if (c == '\\')
                {
                    if (cursor + 1 >= text.Length())
                    {
                        position = saved;
                        return false;
                    }
                    const char escape = text[cursor + 1];
                    cursor += 2;
                    if (escape == 'u')
                    {
                        UInt32 ignored = 0;
                        if (!ReadHex4(text, cursor, ignored))
                        {
                            position = saved;
                            return false;
                        }
                        continue;
                    }
                    if (escape == '"' || escape == '\\' || escape == '/' || escape == 'b' ||
                        escape == 'f' || escape == 'n' || escape == 'r' || escape == 't')
                    {
                        continue;
                    }
                    position = saved;
                    return false;
                }
                if (static_cast<unsigned char>(c) < 0x20)
                {
                    position = saved;
                    return false;
                }
                ++cursor;
            }
            position = saved;
            return false;
        }

        /// <summary>跳过对象。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标（指向 '{'）。</param>
        /// <param name="maxDepth">剩余深度。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SkipObject(StringView text, SizeType& position,
                                             Int32 maxDepth) noexcept
        {
            ++position;
            SkipWhitespace(text, position);
            if (position < text.Length() && text[position] == '}') { ++position; return true; }
            while (true)
            {
                SkipWhitespace(text, position);
                String key;
                if (!TryReadString(text, position, key)) { return false; }
                SkipWhitespace(text, position);
                if (position >= text.Length() || text[position] != ':') { return false; }
                ++position;
                if (!SkipValueCore(text, position, maxDepth - 1)) { return false; }
                SkipWhitespace(text, position);
                if (position >= text.Length()) { return false; }
                if (text[position] == ',') { ++position; continue; }
                if (text[position] == '}') { ++position; return true; }
                return false;
            }
        }

        /// <summary>跳过数组。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标（指向 '['）。</param>
        /// <param name="maxDepth">剩余深度。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SkipArray(StringView text, SizeType& position,
                                            Int32 maxDepth) noexcept
        {
            ++position;
            SkipWhitespace(text, position);
            if (position < text.Length() && text[position] == ']') { ++position; return true; }
            while (true)
            {
                if (!SkipValueCore(text, position, maxDepth - 1)) { return false; }
                SkipWhitespace(text, position);
                if (position >= text.Length()) { return false; }
                if (text[position] == ',') { ++position; continue; }
                if (text[position] == ']') { ++position; return true; }
                return false;
            }
        }

        /// <summary>跳过数字。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SkipNumber(StringView text, SizeType& position) noexcept
        {
            const SizeType start = position;
            if (position < text.Length() && text[position] == '-') { ++position; }
            if (position >= text.Length()) { position = start; return false; }
            if (text[position] == '0')
            {
                ++position;
            }
            else if (text[position] >= '1' && text[position] <= '9')
            {
                ++position;
                while (position < text.Length() && text[position] >= '0' &&
                       text[position] <= '9')
                {
                    ++position;
                }
            }
            else
            {
                position = start;
                return false;
            }
            if (position < text.Length() && text[position] == '.')
            {
                ++position;
                if (position >= text.Length() || text[position] < '0' ||
                    text[position] > '9')
                {
                    position = start;
                    return false;
                }
                while (position < text.Length() && text[position] >= '0' &&
                       text[position] <= '9')
                {
                    ++position;
                }
            }
            if (position < text.Length() && (text[position] == 'e' || text[position] == 'E'))
            {
                ++position;
                if (position < text.Length() &&
                    (text[position] == '+' || text[position] == '-'))
                {
                    ++position;
                }
                if (position >= text.Length() || text[position] < '0' ||
                    text[position] > '9')
                {
                    position = start;
                    return false;
                }
                while (position < text.Length() && text[position] >= '0' &&
                       text[position] <= '9')
                {
                    ++position;
                }
            }
            return true;
        }

        /// <summary>匹配关键字字面量。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">起始位置。</param>
        /// <param name="literal">字面量。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool MatchLiteral(StringView text, SizeType position,
                                               const char* literal) noexcept
        {
            for (SizeType index = 0; literal[index] != '\0'; ++index)
            {
                if (position + index >= text.Length()) { return false; }
                if (text[position + index] != literal[index]) { return false; }
            }
            return true;
        }

        /// <summary>读 4 位十六进制（游标前进 4）。</summary>
        /// <param name="text">文本。</param>
        /// <param name="position">游标。</param>
        /// <param name="value">输出数值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool ReadHex4(StringView text, SizeType& position,
                                           UInt32& value) noexcept
        {
            if (position + 4 > text.Length()) { return false; }
            UInt32 result = 0;
            for (SizeType index = 0; index < 4; ++index)
            {
                const char c = text[position + index];
                UInt32 digit = 0;
                if (c >= '0' && c <= '9') { digit = static_cast<UInt32>(c - '0'); }
                else if (c >= 'a' && c <= 'f') { digit = static_cast<UInt32>(c - 'a' + 10); }
                else if (c >= 'A' && c <= 'F') { digit = static_cast<UInt32>(c - 'A' + 10); }
                else { return false; }
                result = result * 16 + digit;
            }
            position += 4;
            value = result;
            return true;
        }

        /// <summary>把码点按 UTF-8 追加到文本。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="codePoint">码点。</param>
        static void AppendUtf8(String& text, UInt32 codePoint)
        {
            if (codePoint < 0x80)
            {
                text.PushBack(static_cast<char>(codePoint));
                return;
            }
            if (codePoint < 0x800)
            {
                text.PushBack(static_cast<char>(0xC0 | (codePoint >> 6)));
                text.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
                return;
            }
            if (codePoint < 0x10000)
            {
                text.PushBack(static_cast<char>(0xE0 | (codePoint >> 12)));
                text.PushBack(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
                text.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
                return;
            }
            text.PushBack(static_cast<char>(0xF0 | (codePoint >> 18)));
            text.PushBack(static_cast<char>(0x80 | ((codePoint >> 12) & 0x3F)));
            text.PushBack(static_cast<char>(0x80 | ((codePoint >> 6) & 0x3F)));
            text.PushBack(static_cast<char>(0x80 | (codePoint & 0x3F)));
        }
    };
}  // namespace ASL::Serialization

#endif  // ASL_SERIALIZATION_JSONSCAN_H
