#pragma once

// ============================================================================
//  ASL/Formats/Yaml.h
//  YAML 1.2 子集解析器（→ ASL::Serialization::JsonValue）
//
//  支持的语法（工程常用子集）：
//    * 块映射 "key: value"（按缩进嵌套）、块序列 "- item"
//    * 紧凑写法："- key: value"（序列项即映射）、"- - 深层序列"
//    * 流式集合 [a, b] 与 {k: v}（可嵌套）
//    * 标量：plain / '单引号'（'' 转义）/ "双引号"（\n \t \" \\ \uXXXX 等）
//    * 块标量：| 字面量 与 > 折叠（含 -/+ 裁剪指示符）
//    * 锚点 &name / 别名 *name
//    * 注释（行首与行尾）、文档边界 --- 与 ...、true/false/null/~、
//      整数（含负）/ 浮点 → 类型化 JsonValue；其余为字符串
//    * 空值：键后无内容且无嵌套块 → null
//
//  不支持（超集行为）：多文档流迭代、复杂键、标签解析（!!int 等按
//  plain 标量处理）、%YAML 指令（跳过）。缩进必须一致（同层同宽）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Serialization/Json.h"
#include "../String.h"
#include "../Text/Encoding.h"

#include <cstdlib>
#include <cstring>

namespace ASL::Formats::Yaml
{
    /// <summary>YAML → JsonValue 解析器。</summary>
    class YamlDocument final
    {
    public:
        /// <summary>最大嵌套深度（防构造流撑爆栈）。</summary>
        static constexpr SizeType MaxDepth = 100;

        /// <summary>禁用实例化，解析入口是静态函数。</summary>
        YamlDocument() = delete;

        /// <summary>解析第一个 YAML 文档。</summary>
        /// <param name="text">YAML 文本。</param>
        /// <param name="output">输出 JSON 值；失败时不修改。</param>
        /// <param name="errorMessage">可选错误信息输出。</param>
        /// <returns>是否成功。</returns>
        [[nodiscard]] static bool TryParse(const StringView& text, Serialization::JsonValue& output,
                                           String* errorMessage = nullptr)
        {
            YamlParser parser(text);
            Serialization::JsonValue value;
            if (!parser.ParseDocument(value) || !parser.IsSuccess())
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = parser.ErrorMessage();
                }
                return false;
            }
            output = std::move(value);
            return true;
        }

        /// <summary>解析第一个 YAML 文档；失败返回 null 值。</summary>
        /// <param name="text">YAML 文本。</param>
        /// <returns>JSON 值（失败为 null）。</returns>
        [[nodiscard]] static Serialization::JsonValue Parse(const StringView& text)
        {
            Serialization::JsonValue value;
            if (!TryParse(text, value))
            {
                return Serialization::JsonValue();
            }
            return value;
        }

    private:
        // ====================================================================
        //  行缓冲与解析器
        // ====================================================================

        /// <summary>单行预处理结果。</summary>
        struct SourceLine
        {
            /// <summary>缩进列数。</summary>
            SizeType Indent = 0;
            /// <summary>去缩进后的内容（不含注释）。</summary>
            String Content;
            /// <summary>原文本行号（1 起，报错用）。</summary>
            SizeType Number = 0;
        };

        /// <summary>解析状态。</summary>
        class YamlParser
        {
        public:
            /// <summary>构造并预分行。</summary>
            /// <param name="text">YAML 文本。</param>
            explicit YamlParser(const StringView& text)
                : position(0)
                , success(true)
            {
                SplitLines(text);
            }

            /// <summary>解析第一个文档。</summary>
            /// <param name="output">输出值。</param>
            /// <returns>是否成功。</returns>
            bool ParseDocument(Serialization::JsonValue& output)
            {
                SkipDocumentPrologue();
                // 空文档
                if (position >= lines.Count() || IsDocumentEnd(lines[position]))
                {
                    output = Serialization::JsonValue();
                    return true;
                }
                const SizeType indent = lines[position].Indent;
                Serialization::JsonValue value;
                if (!ParseNode(indent, value, 0))
                {
                    return false;
                }
                output = std::move(value);
                return true;
            }

            /// <summary>是否成功。</summary>
            /// <returns>无错误时 true。</returns>
            [[nodiscard]] bool IsSuccess() const noexcept
            {
                return success;
            }

            /// <summary>错误信息。</summary>
            /// <returns>错误描述。</returns>
            [[nodiscard]] const String& ErrorMessage() const noexcept
            {
                return error;
            }

        private:
            /// <summary>保存 <c>lines</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<SourceLine> lines;
            /// <summary>保存 <c>position</c> 的状态；类型与取值范围见声明。</summary>
            SizeType position;
            /// <summary>保存 <c>success</c> 的状态；类型与取值范围见声明。</summary>
            bool success;
            /// <summary>保存 <c>error</c> 的状态；类型与取值范围见声明。</summary>
            String error;
            /// <summary>字段 <c>anchors</c>——已解析锚点。</summary>
            Collections::List<ASL::Pair<String, Serialization::JsonValue>> anchors;

            /// <summary>记录错误。</summary>
            /// <param name="message">描述。</param>
            void Fail(const char* message)
            {
                if (success)
                {
                    success = false;
                    error = String(message);
                    if (position < lines.Count())
                    {
                        error.Append(" (line ");
                        AppendNumber(error, static_cast<Int64>(lines[position].Number));
                        error.Append(")");
                    }
                }
            }

            /// <summary>把整数追加到字符串。</summary>
            /// <param name="target">目标。</param>
            /// <param name="value">整数。</param>
            static void AppendNumber(String& target, Int64 value)
            {
                if (value == 0)
                {
                    target.Append('0');
                    return;
                }
                char buffer[24];
                int position = 24;
                UInt64 magnitude = value < 0 ? static_cast<UInt64>(-(value + 1)) + 1u
                                             : static_cast<UInt64>(value);
                while (magnitude != 0u)
                {
                    buffer[--position] = static_cast<char>('0' + (magnitude % 10u));
                    magnitude /= 10u;
                }
                if (value < 0)
                {
                    buffer[--position] = '-';
                }
                target.Append(buffer + position, static_cast<SizeType>(24 - position));
            }

            /// <summary>按行切分并剥离注释 / 计算缩进。</summary>
            /// <param name="text">原始文本。</param>
            void SplitLines(const StringView& text)
            {
                SizeType lineStart = 0;
                SizeType number = 0;
                while (lineStart <= text.Length())
                {
                    const SizeType found = text.SubView(lineStart).IndexOf('\n');
                    SizeType lineEnd = (found == StringView::NPos)
                                           ? text.Length()
                                           : (lineStart + found);
                    ++number;
                    StringView raw = text.SubView(lineStart, lineEnd - lineStart);
                    if (!raw.IsEmpty() && raw[raw.Length() - 1] == '\r')
                    {
                        raw = raw.SubView(0, raw.Length() - 1);
                    }
                    SourceLine line;
                    line.Number = number;
                    // 缩进
                    SizeType content = 0;
                    while (content < raw.Length() && raw[content] == ' ')
                    {
                        ++content;
                    }
                    line.Indent = content;
                    StringView body = raw.SubView(content, raw.Length() - content);
                    // 注释剥离（不在引号内的 #）
                    line.Content = StripComment(body);
                    lines.PushBack(std::move(line));
                    if (lineEnd == text.Length())
                    {
                        break;
                    }
                    lineStart = lineEnd + 1;
                }
            }

            /// <summary>剥离行尾注释（# 前有空白或 # 在行首，且不在引号内）。</summary>
            /// <param name="body">行内容。</param>
            /// <returns>剥离后文本。</returns>
            [[nodiscard]] static String StripComment(const StringView& body)
            {
                bool inSingle = false;
                bool inDouble = false;
                for (SizeType index = 0; index < body.Length(); ++index)
                {
                    const char current = body[index];
                    if (inDouble)
                    {
                        if (current == '\\')
                        {
                            ++index;
                        }
                        else if (current == '"')
                        {
                            inDouble = false;
                        }
                    }
                    else if (inSingle)
                    {
                        if (current == '\'')
                        {
                            inSingle = false;
                        }
                    }
                    else if (current == '"')
                    {
                        inDouble = true;
                    }
                    else if (current == '\'')
                    {
                        inSingle = true;
                    }
                    else if (current == '#' &&
                             (index == 0 || body[index - 1] == ' ' || body[index - 1] == '\t'))
                    {
                        return String(body.SubView(0, index));
                    }
                }
                return String(body);
            }

            /// <summary>跳过空行 / 注释行 / --- 与 % 指令。</summary>
            void SkipDocumentPrologue()
            {
                while (position < lines.Count())
                {
                    const String& content = lines[position].Content;
                    const String trimmed = Trim(content);
                    if (trimmed.IsEmpty() || trimmed.StartsWith("---") ||
                        trimmed.StartsWith("%"))
                    {
                        ++position;
                        continue;
                    }
                    break;
                }
            }

            /// <summary>当前行是否是文档结束标记。</summary>
            /// <param name="line">行。</param>
            /// <returns>是 "..." 或 "---" 时 true。</returns>
            [[nodiscard]] static bool IsDocumentEnd(const SourceLine& line) noexcept
            {
                const String trimmed = Trim(line.Content);
                return trimmed == "..." || trimmed.StartsWith("---");
            }

            /// <summary>去首尾空白。</summary>
            /// <param name="text">文本。</param>
            /// <returns>修剪结果。</returns>
            [[nodiscard]] static String Trim(const String& text)
            {
                SizeType start = 0;
                SizeType end = text.Length();
                while (start < end && IsBlank(text[start]))
                {
                    ++start;
                }
                while (end > start && IsBlank(text[end - 1]))
                {
                    --end;
                }
                return String(text.SubView(start, end - start));
            }

            /// <summary>判断空白字符。</summary>
            /// <param name="character">字符。</param>
            /// <returns>是空白时 true。</returns>
            [[nodiscard]] static bool IsBlank(char character) noexcept
            {
                return character == ' ' || character == '\t';
            }

            /// <summary>是否是 "- " 序列项（或单独 "-"）。</summary>
            /// <param name="content">行内容。</param>
            /// <returns>是序列项时 true。</returns>
            [[nodiscard]] static bool IsSequenceEntry(const String& content) noexcept
            {
                return content == "-" ||
                       (content.Length() >= 2 && content[0] == '-' &&
                        (content[1] == ' ' || content[1] == '\t'));
            }

            /// <summary>行是否是映射键行（顶层无引号/流的 ": " 或尾 ":"）。</summary>
            /// <param name="content">行内容。</param>
            /// <param name="keyEnd">输出冒号位置。</param>
            /// <returns>是键行时 true。</returns>
            [[nodiscard]] static bool IsMappingLine(const String& content, SizeType& keyEnd)
            {
                bool inSingle = false;
                bool inDouble = false;
                int flowDepth = 0;
                for (SizeType index = 0; index < content.Length(); ++index)
                {
                    const char current = content[index];
                    if (inDouble)
                    {
                        if (current == '\\')
                        {
                            ++index;
                        }
                        else if (current == '"')
                        {
                            inDouble = false;
                        }
                    }
                    else if (inSingle)
                    {
                        if (current == '\'')
                        {
                            inSingle = false;
                        }
                    }
                    else if (current == '"')
                    {
                        inDouble = true;
                    }
                    else if (current == '\'')
                    {
                        inSingle = true;
                    }
                    else if (current == '[' || current == '{')
                    {
                        ++flowDepth;
                    }
                    else if (current == ']' || current == '}')
                    {
                        --flowDepth;
                    }
                    else if (current == ':' && flowDepth == 0)
                    {
                        if (index + 1 == content.Length())
                        {
                            keyEnd = index;
                            return true;
                        }
                        if (content[index + 1] == ' ' || content[index + 1] == '\t')
                        {
                            keyEnd = index;
                            return true;
                        }
                    }
                }
                return false;
            }

            /// <summary>解析一个节点（映射 / 序列 / 标量）。</summary>
            /// <param name="indent">本层缩进。</param>
            /// <param name="output">输出值。</param>
            /// <param name="depth">当前深度。</param>
            /// <returns>是否成功。</returns>
            bool ParseNode(SizeType indent, Serialization::JsonValue& output, SizeType depth)
            {
                if (depth > MaxDepth)
                {
                    Fail("nesting too deep");
                    return false;
                }
                if (position >= lines.Count())
                {
                    output = Serialization::JsonValue();
                    return true;
                }
                const String& content = lines[position].Content;
                if (IsSequenceEntry(content))
                {
                    return ParseSequence(indent, output, depth);
                }
                SizeType keyEnd = 0;
                if (IsMappingLine(content, keyEnd))
                {
                    return ParseMapping(indent, output, depth);
                }
                // 标量行（可能带锚点 / 块标量指示）
                return ParseInlineValue(content, indent, output, depth);
            }

            /// <summary>解析块序列。</summary>
            /// <param name="indent">序列缩进。</param>
            /// <param name="output">输出数组。</param>
            /// <param name="depth">深度。</param>
            /// <returns>是否成功。</returns>
            bool ParseSequence(SizeType indent, Serialization::JsonValue& output, SizeType depth)
            {
                Serialization::JsonValue array = Serialization::JsonValue::MakeArray();
                while (position < lines.Count())
                {
                    const SourceLine& line = lines[position];
                    if (IsDocumentEnd(line) || line.Indent < indent)
                    {
                        break;
                    }
                    if (line.Indent > indent)
                    {
                        Fail("bad indentation in sequence");
                        return false;
                    }
                    if (!IsSequenceEntry(line.Content))
                    {
                        break;   // 同层映射键或其它 → 交给上层
                    }
                    // "- " 之后的内容
                    StringView rest;
                    if (line.Content == "-")
                    {
                        rest = StringView();
                    }
                    else
                    {
                        rest = line.Content.SubView(1);
                        while (!rest.IsEmpty() && (rest[0] == ' ' || rest[0] == '\t'))
                        {
                            rest = rest.SubView(1);
                        }
                    }
                    ++position;
                    Serialization::JsonValue item;
                    if (rest.IsEmpty())
                    {
                        // 嵌套块（缩进更深）
                        if (!ParseNested(indent, item, depth))
                        {
                            return false;
                        }
                    }
                    else if (IsSequenceEntry(String(rest)))
                    {
                        // "- - a"：内联嵌套序列；首项来自 rest 的内联部分，
                        // 后续 "- x" 项由上层循环按同缩进继续
                        const SizeType virtualIndent = indent + 2;
                        if (!ParseInlineSequenceEntry(rest, virtualIndent, item, depth))
                        {
                            return false;
                        }
                    }
                    else
                    {
                        SizeType keyEnd = 0;
                        if (IsMappingLine(String(rest), keyEnd))
                        {
                            // "- key: value"：紧凑映射，键列在 indent+2
                            if (!ParseCompactMappingEntry(rest, indent + 2, item, depth))
                            {
                                return false;
                            }
                        }
                        else
                        {
                            if (!ParseInlineValue(String(rest), indent + 2, item, depth))
                            {
                                return false;
                            }
                        }
                    }
                    array.Add(std::move(item));
                }
                output = std::move(array);
                return true;
            }

            /// <summary>解析嵌套块（当前行缩进 > 父缩进）。</summary>
            /// <param name="parentIndent">父缩进。</param>
            /// <param name="output">输出值。</param>
            /// <param name="depth">深度。</param>
            /// <returns>是否成功。</returns>
            bool ParseNested(SizeType parentIndent, Serialization::JsonValue& output, SizeType depth)
            {
                while (position < lines.Count() && Trim(lines[position].Content).IsEmpty())
                {
                    ++position;
                }
                if (position >= lines.Count() || IsDocumentEnd(lines[position]) ||
                    lines[position].Indent <= parentIndent)
                {
                    output = Serialization::JsonValue();   // 空项 → null
                    return true;
                }
                return ParseNode(lines[position].Indent, output, depth);
            }

            /// <summary>解析块映射。</summary>
            /// <param name="indent">映射缩进。</param>
            /// <param name="output">输出对象。</param>
            /// <param name="depth">深度。</param>
            /// <returns>是否成功。</returns>
            bool ParseMapping(SizeType indent, Serialization::JsonValue& output, SizeType depth)
            {
                Serialization::JsonValue object = Serialization::JsonValue::MakeObject();
                while (position < lines.Count())
                {
                    const SourceLine& line = lines[position];
                    if (IsDocumentEnd(line) || line.Indent < indent)
                    {
                        break;
                    }
                    if (line.Indent > indent)
                    {
                        Fail("bad indentation in mapping");
                        return false;
                    }
                    const String& content = line.Content;
                    if (content.IsEmpty() || IsSequenceEntry(content))
                    {
                        break;   // 空行或同层序列 → 上层处理
                    }
                    SizeType keyEnd = 0;
                    if (!IsMappingLine(content, keyEnd))
                    {
                        Fail("expected key: value");
                        return false;
                    }
                    const String keyText = Trim(String(content.SubView(0, keyEnd)));
                    String key;
                    if (!ParseScalarText(keyText, key))
                    {
                        Fail("bad key");
                        return false;
                    }
                    StringView rest = content.SubView(keyEnd + 1);
                    // 行尾注释已在切行时剥离
                    while (!rest.IsEmpty() && (rest[0] == ' ' || rest[0] == '\t'))
                    {
                        rest = rest.SubView(1);
                    }
                    ++position;
                    Serialization::JsonValue value;
                    if (rest.IsEmpty())
                    {
                        if (!ParseNested(indent, value, depth))
                        {
                            return false;
                        }
                    }
                    else
                    {
                        // 行内值：锚点 / 别名 / 块标量 / 标量
                        if (!ParseInlineValue(String(rest), indent, value, depth))
                        {
                            return false;
                        }
                        // 块标量（| 或 >）会自行消费后续行；键行后的嵌套块不处理
                    }
                    object.Set(key, std::move(value));
                }
                output = std::move(object);
                return true;
            }

            /// <summary>解析 "- key: value" 紧凑映射（含后续同缩进键行）。</summary>
            /// <param name="rest">"- " 之后的内容。</param>
            /// <param name="contentIndent">映射内容的虚拟缩进（如 indent+2）。</param>
            /// <param name="output">输出对象。</param>
            /// <param name="depth">深度。</param>
            /// <returns>是否成功。</returns>
            bool ParseCompactMappingEntry(const StringView& rest, SizeType contentIndent,
                                          Serialization::JsonValue& output, SizeType depth)
            {
                Serialization::JsonValue object = Serialization::JsonValue::MakeObject();
                // 第一对键值来自 rest
                SizeType keyEnd = 0;
                if (!IsMappingLine(String(rest), keyEnd))
                {
                    Fail("expected key: value");
                    return false;
                }
                const String keyText = Trim(String(rest.SubView(0, keyEnd)));
                String key;
                if (!ParseScalarText(keyText, key))
                {
                    Fail("bad key");
                    return false;
                }
                StringView valueText = rest.SubView(keyEnd + 1);
                while (!valueText.IsEmpty() && (valueText[0] == ' ' || valueText[0] == '\t'))
                {
                    valueText = valueText.SubView(1);
                }
                Serialization::JsonValue value;
                if (valueText.IsEmpty())
                {
                    if (!ParseNested(contentIndent, value, depth))
                    {
                        return false;
                    }
                }
                else
                {
                    if (!ParseInlineValue(String(valueText), contentIndent, value, depth))
                    {
                        return false;
                    }
                }
                object.Set(key, std::move(value));

                // 后续键行：缩进 == contentIndent 的映射行（属于同一项）
                while (position < lines.Count())
                {
                    const SourceLine& line = lines[position];
                    if (IsDocumentEnd(line) || line.Indent < contentIndent)
                    {
                        break;
                    }
                    if (line.Indent > contentIndent)
                    {
                        Fail("bad indentation after sequence item");
                        return false;
                    }
                    if (IsSequenceEntry(line.Content))
                    {
                        break;   // 下一个序列项
                    }
                    SizeType nextKeyEnd = 0;
                    if (!IsMappingLine(line.Content, nextKeyEnd))
                    {
                        break;
                    }
                    const String nextKeyText = Trim(String(line.Content.SubView(0, nextKeyEnd)));
                    String nextKey;
                    if (!ParseScalarText(nextKeyText, nextKey))
                    {
                        Fail("bad key");
                        return false;
                    }
                    StringView nextRest = line.Content.SubView(nextKeyEnd + 1);
                    while (!nextRest.IsEmpty() && (nextRest[0] == ' ' || nextRest[0] == '\t'))
                    {
                        nextRest = nextRest.SubView(1);
                    }
                    ++position;
                    Serialization::JsonValue nextValue;
                    if (nextRest.IsEmpty())
                    {
                        if (!ParseNested(contentIndent, nextValue, depth))
                        {
                            return false;
                        }
                    }
                    else
                    {
                        if (!ParseInlineValue(String(nextRest), contentIndent, nextValue, depth))
                        {
                            return false;
                        }
                    }
                    object.Set(nextKey, std::move(nextValue));
                }
                output = std::move(object);
                return true;
            }

            /// <summary>解析 "- - inner1" 形式的内联嵌套序列：
            /// rest 以 "- " 开头时它本身就是内层序列的第一项，
            /// 后续缩进 == contentIndent 的 "- x" 行属于同一个内层序列。</summary>
            /// <param name="rest">外层 "- " 之后的内容（以 "- " 开头）。</param>
            /// <param name="contentIndent">内层序列的虚拟缩进列。</param>
            /// <param name="output">输出数组。</param>
            /// <param name="depth">深度。</param>
            /// <returns>是否成功。</returns>
            bool ParseInlineSequenceEntry(const StringView& rest, SizeType contentIndent,
                                          Serialization::JsonValue& output, SizeType depth)
            {
                Serialization::JsonValue array = Serialization::JsonValue::MakeArray();
                // 首项：rest[1..]（跳过 '-'）
                StringView itemText = rest.SubView(1);
                while (!itemText.IsEmpty() && (itemText[0] == ' ' || itemText[0] == '	'))
                {
                    itemText = itemText.SubView(1);
                }
                Serialization::JsonValue first;
                if (!ParseSequenceItemValue(itemText, contentIndent, first, depth))
                {
                    return false;
                }
                array.Add(std::move(first));
                // 后续项：行缩进 == contentIndent 且以 "- " 开头
                while (position < lines.Count())
                {
                    const SourceLine& line = lines[position];
                    if (IsDocumentEnd(line) || line.Indent < contentIndent)
                    {
                        break;
                    }
                    if (line.Indent > contentIndent)
                    {
                        Fail("bad indentation in nested sequence");
                        return false;
                    }
                    if (!IsSequenceEntry(line.Content))
                    {
                        break;
                    }
                    StringView after = line.Content.SubView(1);
                    while (!after.IsEmpty() && (after[0] == ' ' || after[0] == '	'))
                    {
                        after = after.SubView(1);
                    }
                    ++position;
                    Serialization::JsonValue next;
                    if (!ParseSequenceItemValue(after, contentIndent, next, depth))
                    {
                        return false;
                    }
                    array.Add(std::move(next));
                }
                output = std::move(array);
                return true;
            }

            /// <summary>解析单个序列项的值（"- " 之后的内容）。</summary>
            /// <param name="itemText">项内容（可空）。</param>
            /// <param name="contentIndent">该项的虚拟缩进列。</param>
            /// <param name="output">输出值。</param>
            /// <param name="depth">深度。</param>
            /// <returns>是否成功。</returns>
            bool ParseSequenceItemValue(const StringView& itemText, SizeType contentIndent,
                                        Serialization::JsonValue& output, SizeType depth)
            {
                if (itemText.IsEmpty())
                {
                    return ParseNested(contentIndent, output, depth);
                }
                if (IsSequenceEntry(String(itemText)))
                {
                    // "- - 更深"：递归内层序列
                    return ParseInlineSequenceEntry(itemText, contentIndent + 2, output, depth);
                }
                SizeType keyEnd = 0;
                if (IsMappingLine(String(itemText), keyEnd))
                {
                    return ParseCompactMappingEntry(itemText, contentIndent + 2, output, depth);
                }
                return ParseInlineValue(String(itemText), contentIndent, output, depth);
            }

            /// <summary>解析行内值：锚点 / 别名 / 块标量 / 流集合 / 标量。</summary>
            /// <param name="text">行内文本。</param>
            /// <param name="lineIndent">所在行缩进（块标量基线）。</param>
            /// <param name="output">输出值。</param>
            /// <param name="depth">深度。</param>
            /// <returns>是否成功。</returns>
            bool ParseInlineValue(const String& text, SizeType lineIndent,
                                  Serialization::JsonValue& output, SizeType depth)
            {
                // 1) 锚点 &name / 标签 !!tag 前缀
                String value = Trim(text);
                String anchorName;
                while (true)
                {
                    if (value.StartsWith("&"))
                    {
                        const SizeType space = value.IndexOf(' ');
                        if (space == InvalidIndex)
                        {
                            anchorName = String(value.SubView(1));
                            value = String();
                        }
                        else
                        {
                            anchorName = String(value.SubView(1, space - 1));
                            value = Trim(String(value.SubView(space + 1)));
                        }
                        continue;
                    }
                    if (value.StartsWith("!!"))
                    {
                        const SizeType space = value.IndexOf(' ');
                        if (space == InvalidIndex)
                        {
                            value = String();
                        }
                        else
                        {
                            value = Trim(String(value.SubView(space + 1)));
                        }
                        continue;
                    }
                    break;
                }

                // 2) 空值
                if (value.IsEmpty())
                {
                    if (!anchorName.IsEmpty())
                    {
                        StoreAnchor(anchorName, Serialization::JsonValue());
                    }
                    output = Serialization::JsonValue();
                    return true;
                }

                // 3) 别名
                if (value.StartsWith("*"))
                {
                    const String aliasName = Trim(String(value.SubView(1)));
                    const Serialization::JsonValue* found = FindAnchor(aliasName);
                    if (found == nullptr)
                    {
                        Fail("unknown alias");
                        return false;
                    }
                    output = *found;
                    return true;
                }

                // 4) 块标量 | 与 >
                if (value == "|" || value == "|-" || value == "|+" ||
                    value == ">" || value == ">-" || value == ">+")
                {
                    if (!ParseBlockScalar(value, lineIndent, output))
                    {
                        return false;
                    }
                    if (!anchorName.IsEmpty())
                    {
                        StoreAnchor(anchorName, output);
                    }
                    return true;
                }

                // 5) 流式集合
                if (value[0] == '[' || value[0] == '{')
                {
                    SizeType consumed = 0;
                    if (!ParseFlowValue(value, 0, output, depth, consumed))
                    {
                        return false;
                    }
                    if (!anchorName.IsEmpty())
                    {
                        StoreAnchor(anchorName, output);
                    }
                    return true;
                }

                // 6) 普通标量
                String scalar;
                if (!ParseScalarText(value, scalar))
                {
                    Fail("bad scalar");
                    return false;
                }
                output = TypedScalar(scalar);
                if (!anchorName.IsEmpty())
                {
                    StoreAnchor(anchorName, output);
                }
                return true;
            }

            /// <summary>解析块标量（| 字面量 / > 折叠）。</summary>
            /// <param name="indicator">"|"/">-"/… 指示符。</param>
            /// <param name="parentIndent">键行缩进。</param>
            /// <param name="output">输出字符串值。</param>
            /// <returns>是否成功。</returns>
            bool ParseBlockScalar(const String& indicator, SizeType parentIndent,
                                  Serialization::JsonValue& output)
            {
                const bool folded = (indicator[0] == '>');
                const char chomp = (indicator.Length() > 1) ? indicator[1] : '\0';
                // 收集内容行：缩进 > parentIndent
                Collections::List<String> bodyLines;
                SizeType contentIndent = 0;
                while (position < lines.Count())
                {
                    const SourceLine& line = lines[position];
                    const bool blank = Trim(line.Content).IsEmpty();
                    if (!blank)
                    {
                        if (line.Indent <= parentIndent || IsDocumentEnd(line))
                        {
                            break;
                        }
                        if (contentIndent == 0)
                        {
                            contentIndent = line.Indent;
                        }
                        if (line.Indent < contentIndent)
                        {
                            break;
                        }
                        // SourceLine.Content 已剥去行自身缩进；
                        // 相对块基线的额外缩进要保留
                        const SizeType extraIndent = contentIndent - line.Indent;
                        String content = String(line.Content.SubView(extraIndent));
                        bodyLines.PushBack(std::move(content));
                    }
                    else
                    {
                        bodyLines.PushBack(String());   // 空行保留
                    }
                    ++position;
                }
                // 去掉尾随空行（clip/strip 时）
                while (!bodyLines.IsEmpty() && bodyLines[bodyLines.Count() - 1].IsEmpty())
                {
                    bodyLines.RemoveAt(static_cast<Int32>(bodyLines.Count() - 1));
                }

                String result;
                if (folded)
                {
                    // 折叠：非空行之间的单个换行变空格；空行变换行
                    bool previousBlank = false;
                    for (SizeType index = 0; index < bodyLines.Count(); ++index)
                    {
                        const bool blank = bodyLines[index].IsEmpty();
                        if (index == 0)
                        {
                            result.Append(bodyLines[index]);
                        }
                        else if (blank)
                        {
                            result.Append('\n');
                        }
                        else if (previousBlank)
                        {
                            result.Append(bodyLines[index]);
                        }
                        else
                        {
                            result.Append(' ');
                            result.Append(bodyLines[index]);
                        }
                        previousBlank = blank;
                    }
                    if (!bodyLines.IsEmpty())
                    {
                        result.Append('\n');
                    }
                }
                else
                {
                    for (SizeType index = 0; index < bodyLines.Count(); ++index)
                    {
                        result.Append(bodyLines[index]);
                        if (index + 1 < bodyLines.Count())
                        {
                            result.Append('\n');
                        }
                    }
                    if (!bodyLines.IsEmpty())
                    {
                        result.Append('\n');
                    }
                }
                // chomping：- 去掉尾部换行；+ 保留全部（默认 clip 一个）
                if (chomp == '-')
                {
                    while (!result.IsEmpty() && result[result.Length() - 1] == '\n')
                    {
                        result = String(result.SubView(0, result.Length() - 1));
                    }
                }
                output = Serialization::JsonValue(result);
                return true;
            }

            /// <summary>解析流式值 [..] / {..}。</summary>
            /// <param name="text">文本。</param>
            /// <param name="start">起始下标（'[' 或 '{'）。</param>
            /// <param name="output">输出值。</param>
            /// <param name="depth">深度。</param>
            /// <param name="consumed">输出消耗的字符数（含收尾括号）。</param>
            /// <returns>是否成功。</returns>
            bool ParseFlowValue(const String& text, SizeType start,
                                Serialization::JsonValue& output, SizeType depth, SizeType& consumed)
            {
                if (depth > MaxDepth)
                {
                    Fail("nesting too deep");
                    return false;
                }
                const char open = text[start];
                const char close = (open == '[') ? ']' : '}';
                SizeType cursor = start + 1;
                Serialization::JsonValue collection =
                    (open == '[') ? Serialization::JsonValue::MakeArray()
                                  : Serialization::JsonValue::MakeObject();

                // 跳空白
                const auto skipBlanks = [&]() {
                    while (cursor < text.Length() && (text[cursor] == ' ' || text[cursor] == '\t'))
                    {
                        ++cursor;
                    }
                };

                skipBlanks();
                if (cursor < text.Length() && text[cursor] == close)
                {
                    ++cursor;
                    consumed = cursor - start;
                    output = std::move(collection);
                    return true;
                }
                while (cursor < text.Length())
                {
                    skipBlanks();
                    if (cursor >= text.Length())
                    {
                        Fail("unterminated flow collection");
                        return false;
                    }
                    if (open == '[')
                    {
                        Serialization::JsonValue item;
                        if (text[cursor] == '[' || text[cursor] == '{')
                        {
                            SizeType inner = 0;
                            if (!ParseFlowValue(text, cursor, item, depth + 1, inner))
                            {
                                return false;
                            }
                            cursor += inner;
                        }
                        else
                        {
                            String scalarText;
                            if (!ReadFlowScalar(text, cursor, scalarText, cursor))
                            {
                                return false;
                            }
                            String decoded;
                            if (!ParseScalarText(scalarText, decoded))
                            {
                                Fail("bad flow scalar");
                                return false;
                            }
                            item = TypedScalar(decoded);
                        }
                        collection.Add(std::move(item));
                        skipBlanks();
                        if (cursor < text.Length() && text[cursor] == ',')
                        {
                            ++cursor;
                            continue;
                        }
                        if (cursor < text.Length() && text[cursor] == ']')
                        {
                            ++cursor;
                            consumed = cursor - start;
                            output = std::move(collection);
                            return true;
                        }
                        Fail("expected , or ] in flow sequence");
                        return false;
                    }
                    // 流式映射 {k: v, ...}
                    String keyText;
                    if (text[cursor] == '"' || text[cursor] == '\'')
                    {
                        if (!ReadFlowScalar(text, cursor, keyText, cursor))
                        {
                            return false;
                        }
                    }
                    else
                    {
                        const SizeType keyStart = cursor;
                        while (cursor < text.Length() && text[cursor] != ':' &&
                               text[cursor] != ',' && text[cursor] != '}')
                        {
                            ++cursor;
                        }
                        keyText = String(text.SubView(keyStart, cursor - keyStart));
                    }
                    String key;
                    if (!ParseScalarText(Trim(keyText), key))
                    {
                        Fail("bad flow key");
                        return false;
                    }
                    skipBlanks();
                    Serialization::JsonValue value;
                    if (cursor < text.Length() && text[cursor] == ':')
                    {
                        ++cursor;
                        skipBlanks();
                        if (text[cursor] == '[' || text[cursor] == '{')
                        {
                            SizeType inner = 0;
                            if (!ParseFlowValue(text, cursor, value, depth + 1, inner))
                            {
                                return false;
                            }
                            cursor += inner;
                        }
                        else
                        {
                            String scalarText;
                            if (!ReadFlowScalar(text, cursor, scalarText, cursor))
                            {
                                return false;
                            }
                            String decoded;
                            if (!ParseScalarText(scalarText, decoded))
                            {
                                Fail("bad flow scalar");
                                return false;
                            }
                            value = TypedScalar(decoded);
                        }
                    }
                    object_set(collection, key, std::move(value));
                    skipBlanks();
                    if (cursor < text.Length() && text[cursor] == ',')
                    {
                        ++cursor;
                        continue;
                    }
                    if (cursor < text.Length() && text[cursor] == '}')
                    {
                        ++cursor;
                        consumed = cursor - start;
                        output = std::move(collection);
                        return true;
                    }
                    Fail("expected , or } in flow mapping");
                    return false;
                }
                Fail("unterminated flow collection");
                return false;
            }

            /// <summary>向对象值写入成员（JsonValue::Set 的便捷包装）。</summary>
            /// <param name="object">对象。</param>
            /// <param name="key">键。</param>
            /// <param name="value">值。</param>
            static void object_set(Serialization::JsonValue& object, const String& key,
                                   Serialization::JsonValue&& value)
            {
                object.Set(key, std::move(value));
            }

            /// <summary>读取流式标量（引号串到闭引号；plain 到 , ] } 之一）。</summary>
            /// <param name="text">文本。</param>
            /// <param name="start">起始下标。</param>
            /// <param name="output">输出原始文本。</param>
            /// <param name="end">输出结束下标（指向分隔符或闭括号）。</param>
            /// <returns>是否成功。</returns>
            [[nodiscard]] static bool ReadFlowScalar(const String& text, SizeType start,
                                                     String& output, SizeType& end)
            {
                if (start >= text.Length())
                {
                    return false;
                }
                if (text[start] == '"' || text[start] == '\'')
                {
                    const char quote = text[start];
                    SizeType cursor = start + 1;
                    while (cursor < text.Length())
                    {
                        if (quote == '"' && text[cursor] == '\\')
                        {
                            cursor += 2;
                            continue;
                        }
                        if (text[cursor] == quote)
                        {
                            output = String(text.SubView(start, cursor - start + 1));
                            end = cursor + 1;
                            return true;
                        }
                        ++cursor;
                    }
                    return false;
                }
                SizeType cursor = start;
                while (cursor < text.Length() && text[cursor] != ',' &&
                       text[cursor] != ']' && text[cursor] != '}')
                {
                    ++cursor;
                }
                output = String(text.SubView(start, cursor - start));
                end = cursor;
                return true;
            }

            /// <summary>处理标量文本：去锚点/标签前缀，解引号。</summary>
            /// <param name="text">原始文本。</param>
            /// <param name="output">输出（引号已解）。</param>
            /// <returns>是否成功。</returns>
            [[nodiscard]] static bool ParseScalarText(const String& text, String& output)
            {
                String value = Trim(text);
                // 标签 / 锚点前缀（键位置也可能有 &）
                while (true)
                {
                    if (value.StartsWith("&") || value.StartsWith("!!"))
                    {
                        const SizeType space = value.IndexOf(' ');
                        if (space == InvalidIndex)
                        {
                            value = String();
                        }
                        else
                        {
                            value = Trim(String(value.SubView(space + 1)));
                        }
                        continue;
                    }
                    break;
                }
                if (value.IsEmpty())
                {
                    output = String();
                    return true;
                }
                if (value[0] == '"' && value.Length() >= 2 && value[value.Length() - 1] == '"')
                {
                    return UnescapeDouble(value.SubView(1, value.Length() - 2), output);
                }
                if (value[0] == '\'' && value.Length() >= 2 && value[value.Length() - 1] == '\'')
                {
                    String body = String(value.SubView(1, value.Length() - 2));
                    // '' → '
                    String result;
                    for (SizeType index = 0; index < body.Length(); ++index)
                    {
                        if (body[index] == '\'' && index + 1 < body.Length() &&
                            body[index + 1] == '\'')
                        {
                            result.Append('\'');
                            ++index;
                        }
                        else
                        {
                            result.Append(body[index]);
                        }
                    }
                    output = std::move(result);
                    return true;
                }
                output = std::move(value);
                return true;
            }

            /// <summary>双引号串反转义（\n \t \r \\ \" \0 \uXXXX）。</summary>
            /// <param name="body">不含首尾引号的内容。</param>
            /// <param name="output">输出。</param>
            /// <returns>转义非法时 false。</returns>
            [[nodiscard]] static bool UnescapeDouble(const StringView& body, String& output)
            {
                String result;
                for (SizeType index = 0; index < body.Length(); ++index)
                {
                    if (body[index] != '\\')
                    {
                        result.Append(body[index]);
                        continue;
                    }
                    ++index;
                    if (index >= body.Length())
                    {
                        return false;
                    }
                    switch (body[index])
                    {
                    case 'n': result.Append('\n'); break;
                    case 't': result.Append('\t'); break;
                    case 'r': result.Append('\r'); break;
                    case '0': result.Append('\0'); break;
                    case 'a': result.Append('\a'); break;
                    case 'b': result.Append('\b'); break;
                    case 'f': result.Append('\f'); break;
                    case 'v': result.Append('\v'); break;
                    case '"': result.Append('"'); break;
                    case '\\': result.Append('\\'); break;
                    case '/': result.Append('/'); break;
                    case 'u':
                    case 'U':
                    case 'x':
                    {
                        const int digits = (body[index] == 'u') ? 4 : (body[index] == 'x' ? 2 : 8);
                        if (index + digits >= body.Length())
                        {
                            return false;
                        }
                        UInt32 codePoint = 0;
                        for (int d = 0; d < digits; ++d)
                        {
                            const char c = body[index + 1 + d];
                            int value = -1;
                            if (c >= '0' && c <= '9') { value = c - '0'; }
                            else if (c >= 'a' && c <= 'f') { value = c - 'a' + 10; }
                            else if (c >= 'A' && c <= 'F') { value = c - 'A' + 10; }
                            if (value < 0)
                            {
                                return false;
                            }
                            codePoint = codePoint * 16u + static_cast<UInt32>(value);
                        }
                        index += static_cast<SizeType>(digits);
                        char encoded[4];
                        const SizeType written = Text::Utf8Codec::EncodeUtf8(codePoint, encoded);
                        if (written == 0)
                        {
                            return false;
                        }
                        result.Append(encoded, written);
                        break;
                    }
                    default:
                        return false;
                    }
                }
                output = std::move(result);
                return true;
            }

            /// <summary>类型化标量：bool / null / 整数 / 浮点 / 其余为字符串。</summary>
            /// <param name="text">已解引号文本。</param>
            /// <returns>JSON 值。</returns>
            [[nodiscard]] static Serialization::JsonValue TypedScalar(const String& text)
            {
                using Serialization::JsonValue;
                if (text == "null" || text == "~" || text.IsEmpty())
                {
                    return JsonValue();
                }
                if (text == "true" || text == "True" || text == "TRUE")
                {
                    return JsonValue(true);
                }
                if (text == "false" || text == "False" || text == "FALSE")
                {
                    return JsonValue(false);
                }
                // 整数（含正负号）
                {
                    const StringView digits = text.View();
                    bool isInteger = !digits.IsEmpty();
                    for (SizeType index = 0; index < digits.Length() && isInteger; ++index)
                    {
                        const char current = digits[index];
                        if (index == 0 && (current == '-' || current == '+'))
                        {
                            continue;
                        }
                        if (current < '0' || current > '9')
                        {
                            isInteger = false;
                        }
                    }
                    if (isInteger)
                    {
                        return JsonValue(static_cast<Int64>(std::strtoll(text.Data(), nullptr, 10)));
                    }
                }
                // 浮点（含 . 与 e/E）
                {
                    bool isFloat = false;
                    bool hasDigit = false;
                    for (SizeType index = 0; index < text.Length(); ++index)
                    {
                        const char current = text[index];
                        if (current >= '0' && current <= '9')
                        {
                            hasDigit = true;
                            continue;
                        }
                        if (current == '.' || current == 'e' || current == 'E' ||
                            current == '-' || current == '+')
                        {
                            isFloat = true;
                            continue;
                        }
                        isFloat = false;
                        break;
                    }
                    if (isFloat && hasDigit)
                    {
                        return JsonValue(std::strtod(text.Data(), nullptr));
                    }
                }
                return JsonValue(text);
            }

            /// <summary>存锚点。</summary>
            /// <param name="name">锚点名。</param>
            /// <param name="value">值。</param>
            void StoreAnchor(const String& name, const Serialization::JsonValue& value)
            {
                for (SizeType index = 0; index < anchors.Count(); ++index)
                {
                    if (anchors[index].First == name)
                    {
                        anchors[index].Second = value;
                        return;
                    }
                }
                anchors.PushBack(ASL::Pair<String, Serialization::JsonValue>(name, value));
            }

            /// <summary>查锚点。</summary>
            /// <param name="name">锚点名。</param>
            /// <returns>值指针；不存在返回 nullptr。</returns>
            [[nodiscard]] const Serialization::JsonValue* FindAnchor(const String& name) const
            {
                for (SizeType index = 0; index < anchors.Count(); ++index)
                {
                    if (anchors[index].First == name)
                    {
                        return &anchors[index].Second;
                    }
                }
                return nullptr;
            }
        };
    };
}
