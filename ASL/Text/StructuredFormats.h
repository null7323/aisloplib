#pragma once

// ============================================================================
//  ASL/Text/StructuredFormats.h
//  结构化文本六件套：CSV / 定宽 / INI / JSON Pointer / S 表达式 / 表格报告
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Text/ 有 TOML/JSONPath/Mustache，但缺一批"运维与数据交换常用"的轻量解析：
//  CSV 引号转义、定宽列、带 section 的 INI、RFC 6901 JSON Pointer、S 表达式、
//  等宽表格渲染。这些各自有明确的规范边界（CSV 的 "" 转义、Pointer 的 ~0/~1、
//  S 表达式的前缀求值），适合用 Python 逐项对拍。
//
//  实现要点
//  * ParseCsvLine：支持双引号包裹与 "" 转义；
//  * ParseFixedWidth：按给定列宽切片并去空白；
//  * IniLookup：section + key 两级查找；
//  * JsonPointerResolve：只处理对象/数组与 ~0/~1 转义（自带极简 DOM）；
//  * EvalSExpression：递归前缀求值（+ - *）；
//  * RenderTable：按列宽补齐 + 分隔线。
//
//  边界
//  --------------------------------------------------------------------------
//  非法输入返回 false；越界返回空/0。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

#include <memory>
#include <utility>
#include <vector>

namespace ASL::Text
{
    /// <summary>结构化文本工具集。</summary>
    class StructuredFormats final
    {
    public:
        /// <summary>构造 <c>StructuredFormats</c>：按参数初始化实例。</summary>
        StructuredFormats() = delete;

        /// <summary>解析一行 CSV（支持引号与 "" 转义）。</summary>
        /// <param name="line">行文本。</param>
        /// <returns>字段列表。</returns>
        [[nodiscard]] static std::vector<String> ParseCsvLine(StringView line)
        {
            std::vector<String> fields;
            String current;
            bool inQuotes = false;
            const SizeType lineLength = line.Length();
            for (SizeType i = 0; i < lineLength; ++i)
            {
                const char c = line[i];
                if (inQuotes)
                {
                    if (c == '"')
                    {
                        if (i + 1 < line.Length() && line[i + 1] == '"')
                        {
                            current.Append('"');
                            ++i;
                        }
                        else
                        {
                            inQuotes = false;
                        }
                    }
                    else
                    {
                        current.Append(c);
                    }
                }
                else if (c == '"')
                {
                    inQuotes = true;
                }
                else if (c == ',')
                {
                    fields.push_back(current);
                    current = String();
                }
                else
                {
                    current.Append(c);
                }
            }
            fields.push_back(current);
            return fields;
        }

        /// <summary>按列宽解析定宽文本。</summary>
        /// <param name="line">行文本。</param>
        /// <param name="widths">列宽数组。</param>
        /// <param name="count">列数。</param>
        /// <returns>字段列表（已去首尾空白）。</returns>
        [[nodiscard]] static std::vector<String> ParseFixedWidth(StringView line, const SizeType* widths,
                                                                 SizeType count)
        {
            std::vector<String> fields;
            fields.reserve(count);
            SizeType position = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const SizeType width = widths[i];
                if (width == 0 || position >= line.Length())
                {
                    break;
                }
                StringView slice = line.SubView(position, (position + width > line.Length())
                    ? (line.Length() - position) : width);
                while (slice.Length() > 0 && (slice[0] == ' ' || slice[0] == '\t'))
                {
                    slice = slice.SubView(1);
                }
                while (slice.Length() > 0
                       && (slice[slice.Length() - 1] == ' ' || slice[slice.Length() - 1] == '\t'))
                {
                    slice = slice.SubView(0, slice.Length() - 1);
                }
                fields.push_back(String(slice));
                position += width;
            }
            return fields;
        }

        /// <summary>INI 查找（section + key）。</summary>
        /// <param name="lines">行数组。</param>
        /// <param name="lineCount">行数。</param>
        /// <param name="sectionName">section 名。</param>
        /// <param name="key">键。</param>
        /// <param name="value">输出值。</param>
        /// <returns>找到返回 true。</returns>
        static bool IniLookup(const char* const* lines, SizeType lineCount,
                              StringView sectionName, StringView key, String& value)
        {
            StringView currentSection;
            for (SizeType i = 0; i < lineCount; ++i)
            {
                const StringView line(lines[i]);
                if (line.Length() == 0 || line[0] == ';' || line[0] == '#') { continue; }
                if (line[0] == '[')
                {
                    const SizeType close = line.IndexOf(']');
                    if (close != StringView::NPos)
                    {
                        currentSection = line.SubView(1, close - 1);
                    }
                    continue;
                }
                if (currentSection != sectionName)
                {
                    // 允许没有 section 的全局键（sectionName 为空）
                    continue;
                }
                const SizeType equal = line.IndexOf('=');
                if (equal == StringView::NPos) { continue; }
                StringView name = line.SubView(0, equal);
                while (name.Length() > 0 && name[name.Length() - 1] == ' ') { name = name.SubView(0, name.Length() - 1); }
                if (name != key) { continue; }
                StringView raw = line.SubView(equal + 1);
                while (raw.Length() > 0 && raw[0] == ' ') { raw = raw.SubView(1); }
                value = String(raw);
                return true;
            }
            return false;
        }

        /// <summary>极简 JSON 节点（Pointer 用）。</summary>
        struct JsonNode
        {
            /// <summary>类型：0=整数 1=对象 2=数组 3=其他。</summary>
            UInt8 Type = 3;
            /// <summary>整数值。</summary>
            Int64 Number = 0;
            /// <summary>对象成员。</summary>
            std::vector<std::pair<String, std::shared_ptr<JsonNode>>> Members;
            /// <summary>数组元素。</summary>
            std::vector<std::shared_ptr<JsonNode>> Items;
        };

        /// <summary>解析极简 JSON（对象/数组/整数/字符串/字面量）。</summary>
        /// <param name="text">文本。</param>
        /// <returns>根节点；失败返回 nullptr。</returns>
        [[nodiscard]] static std::shared_ptr<JsonNode> ParseJson(StringView text)
        {
            SizeType position = 0;
            auto skip = [&]()
            {
                while (position < text.Length()
                       && (text[position] == ' ' || text[position] == '\t'
                           || text[position] == '\n' || text[position] == '\r'))
                {
                    ++position;
                }
            };
            // 递归 lambda 用 std::function 会引入 <functional>，改用成员辅助
            struct Local
            {
                static std::shared_ptr<JsonNode> Node(StringView input, SizeType& cursor)
                {
                    auto skipWs = [&]()
                    {
                        while (cursor < input.Length()
                               && (input[cursor] == ' ' || input[cursor] == '\t'
                                   || input[cursor] == '\n' || input[cursor] == '\r'))
                        {
                            ++cursor;
                        }
                    };
                    skipWs();
                    if (cursor >= input.Length()) { return nullptr; }
                    auto node = std::make_shared<JsonNode>();
                    const char c = input[cursor];
                    if (c == '{')
                    {
                        ++cursor;
                        node->Type = 1;
                        skipWs();
                        if (cursor < input.Length() && input[cursor] == '}') { ++cursor; return node; }
                        while (cursor < input.Length())
                        {
                            skipWs();
                            if (cursor >= input.Length() || input[cursor] != '"') { return nullptr; }
                            String key;
                            if (!ReadString(input, cursor, key)) { return nullptr; }
                            skipWs();
                            if (cursor >= input.Length() || input[cursor] != ':') { return nullptr; }
                            ++cursor;
                            auto child = Node(input, cursor);
                            if (child == nullptr) { return nullptr; }
                            node->Members.push_back(std::make_pair(key, child));
                            skipWs();
                            if (cursor < input.Length() && input[cursor] == ',') { ++cursor; continue; }
                            if (cursor < input.Length() && input[cursor] == '}') { ++cursor; break; }
                            return nullptr;
                        }
                        return node;
                    }
                    if (c == '[')
                    {
                        ++cursor;
                        node->Type = 2;
                        skipWs();
                        if (cursor < input.Length() && input[cursor] == ']') { ++cursor; return node; }
                        while (cursor < input.Length())
                        {
                            auto child = Node(input, cursor);
                            if (child == nullptr) { return nullptr; }
                            node->Items.push_back(child);
                            skipWs();
                            if (cursor < input.Length() && input[cursor] == ',') { ++cursor; continue; }
                            if (cursor < input.Length() && input[cursor] == ']') { ++cursor; break; }
                            return nullptr;
                        }
                        return node;
                    }
                    if (c == '-' || (c >= '0' && c <= '9'))
                    {
                        node->Type = 0;
                        const bool negative = (c == '-');
                        if (negative) { ++cursor; }
                        Int64 value = 0;
                        while (cursor < input.Length() && input[cursor] >= '0' && input[cursor] <= '9')
                        {
                            value = value * 10 + (input[cursor] - '0');
                            ++cursor;
                        }
                        node->Number = negative ? -value : value;
                        return node;
                    }
                    if (c == '"')
                    {
                        String ignored;
                        if (!ReadString(input, cursor, ignored)) { return nullptr; }
                        return node;   // Type=3
                    }
                    while (cursor < input.Length() && input[cursor] >= 'a' && input[cursor] <= 'z')
                    {
                        ++cursor;
                    }
                    return node;
                }

                static bool ReadString(StringView input, SizeType& cursor, String& output)
                {
                    if (cursor >= input.Length() || input[cursor] != '"') { return false; }
                    ++cursor;
                    output = String();
                    while (cursor < input.Length() && input[cursor] != '"')
                    {
                        output.Append(input[cursor]);
                        ++cursor;
                    }
                    if (cursor >= input.Length()) { return false; }
                    ++cursor;   // 跳过结尾引号
                    return true;
                }
            };
            return Local::Node(text, position);
        }

        /// <summary>按 RFC 6901 解析 Pointer 并取整数。</summary>
        /// <param name="document">JSON 文本。</param>
        /// <param name="pointer">如 /a/b/0。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] static bool JsonPointerResolve(StringView document, StringView pointer, Int64& output)
        {
            const auto root = ParseJson(document);
            if (root == nullptr) { return false; }
            std::shared_ptr<JsonNode> current = root;
            SizeType cursor = 0;
            const SizeType pointerLength = pointer.Length();
            while (cursor < pointerLength)
            {
                if (pointer[cursor] != '/') { return false; }
                ++cursor;
                const SizeType begin = cursor;
                while (cursor < pointer.Length() && pointer[cursor] != '/') { ++cursor; }
                // 处理 ~1 -> '/'，~0 -> '~'
                String token;
                for (SizeType i = begin; i < cursor; ++i)
                {
                    if (pointer[i] == '~' && i + 1 < cursor)
                    {
                        if (pointer[i + 1] == '1') { token.Append('/'); ++i; continue; }
                        if (pointer[i + 1] == '0') { token.Append('~'); ++i; continue; }
                    }
                    token.Append(pointer[i]);
                }
                if (current->Type == 1)
                {
                    std::shared_ptr<JsonNode> next;
                    for (const auto& pair : current->Members)
                    {
                        if (pair.first == token) { next = pair.second; break; }
                    }
                    if (next == nullptr) { return false; }
                    current = next;
                }
                else if (current->Type == 2)
                {
                    Int64 index = 0;
                    for (SizeType i = 0; i < token.Length(); ++i)
                    {
                        if (token[i] < '0' || token[i] > '9') { return false; }
                        index = index * 10 + (token[i] - '0');
                    }
                    if (index >= static_cast<Int64>(current->Items.size())) { return false; }
                    current = current->Items[static_cast<SizeType>(index)];
                }
                else
                {
                    return false;
                }
            }
            if (current->Type != 0) { return false; }
            output = current->Number;
            return true;
        }

        /// <summary>求值 S 表达式（+ - *）。</summary>
        /// <param name="expression">表达式。</param>
        /// <param name="output">输出值。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool EvalSExpression(StringView expression, Int64& output)
        {
            // 分词
            std::vector<String> tokens;
            String current;
            const SizeType expressionLength = expression.Length();
            for (SizeType i = 0; i < expressionLength; ++i)
            {
                const char c = expression[i];
                if (c == '(' || c == ')')
                {
                    if (!current.IsEmpty()) { tokens.push_back(current); current = String(); }
                    tokens.push_back(String(c == '(' ? StringView("(") : StringView(")")));
                }
                else if (c == ' ' || c == '\t')
                {
                    if (!current.IsEmpty()) { tokens.push_back(current); current = String(); }
                }
                else
                {
                    current.Append(c);
                }
            }
            if (!current.IsEmpty()) { tokens.push_back(current); }
            if (tokens.empty()) { return false; }
            SizeType position = 0;
            bool ok = true;
            const Int64 value = EvalTokens(tokens, position, ok);
            if (!ok || position != tokens.size()) { return false; }
            output = value;
            return true;
        }

    private:
        /// <summary>递归求值 token 流。</summary>
        static Int64 EvalTokens(const std::vector<String>& tokens, SizeType& position, bool& ok)
        {
            if (position >= tokens.size()) { ok = false; return 0; }
            const String& token = tokens[position++];
            if (token == StringView("("))
            {
                if (position >= tokens.size()) { ok = false; return 0; }
                const String operation = tokens[position++];
                std::vector<Int64> arguments;
                while (position < tokens.size() && tokens[position] != StringView(")"))
                {
                    arguments.push_back(EvalTokens(tokens, position, ok));
                    if (!ok) { return 0; }
                }
                if (position >= tokens.size()) { ok = false; return 0; }
                ++position;   // 跳过 ')'
                if (operation == StringView("+"))
                {
                    Int64 total = 0;
                    for (const Int64 value : arguments) { total += value; }
                    return total;
                }
                if (operation == StringView("*"))
                {
                    Int64 total = 1;
                    for (const Int64 value : arguments) { total *= value; }
                    return total;
                }
                if (operation == StringView("-"))
                {
                    if (arguments.empty()) { ok = false; return 0; }
                    Int64 total = arguments[0];
                    for (SizeType i = 1; i < arguments.size(); ++i) { total -= arguments[i]; }
                    return total;
                }
                ok = false;
                return 0;
            }
            Int64 value = 0;
            const bool negative = (token.Length() > 0 && token[0] == '-');
            const SizeType start = negative ? 1 : 0;
            if (start >= token.Length()) { ok = false; return 0; }
            for (SizeType i = start; i < token.Length(); ++i)
            {
                if (token[i] < '0' || token[i] > '9') { ok = false; return 0; }
                value = value * 10 + (token[i] - '0');
            }
            return negative ? -value : value;
        }

    public:

        /// <summary>渲染等宽表格。</summary>
        /// <param name="rows">行数据（每行字段数一致）。</param>
        /// <param name="widths">列宽。</param>
        /// <param name="columnCount">列数。</param>
        /// <returns>渲染文本（含分隔线）。</returns>
        [[nodiscard]] static String RenderTable(const std::vector<std::vector<String>>& rows,
                                                const SizeType* widths, SizeType columnCount)
        {
            String output;
            auto separator = [&]()
            {
                for (SizeType c = 0; c < columnCount; ++c)
                {
                    for (SizeType k = 0; k < widths[c]; ++k) { output.Append('-'); }
                    if (c + 1 < columnCount) { output.Append(StringView("   ")); }
                }
                output.Append('\n');
            };
            separator();
            for (const auto& row : rows)
            {
                for (SizeType c = 0; c < columnCount && c < row.size(); ++c)
                {
                    const SizeType length = row[c].Length();
                    output.Append(StringView(row[c]));
                    for (SizeType k = length; k < widths[c]; ++k) { output.Append(' '); }
                    if (c + 1 < columnCount) { output.Append(StringView("   ")); }
                }
                output.Append('\n');
            }
            separator();
            return output;
        }
    };
}  // namespace ASL::Text
