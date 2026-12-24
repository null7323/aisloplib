// ============================================================================
//  ASL/Formats/Edn.h
//  EDN（Extensible Data Notation）子集读写
//
//    * 解析 nil/true/false、数字、符号、:keyword、字符串、vector/list/map/set；
//    * 支持 ; 注释、逗号空白、反斜杠转义与嵌套结构；
//    * 写出规范形式；未闭合括号/奇数映射/非法转义报错且不修改输出。
// ============================================================================
#ifndef ASL_FORMATS_EDN_H
#define ASL_FORMATS_EDN_H

#include "../Core/Types.h"
#include "../Collections/List.h"
#include "../String.h"

#include <utility>

namespace ASL::Formats
{
    /// <summary>EDN 值种类。</summary>
    enum class EdnType
    {
        /// <summary>nil。</summary>
        Nil,
        /// <summary>true 或 false。</summary>
        Boolean,
        /// <summary>数字字面量。</summary>
        Number,
        /// <summary>字符串（Text 为反转义内容）。</summary>
        String,
        /// <summary>关键字（Text 不含前导冒号）。</summary>
        Keyword,
        /// <summary>符号。</summary>
        Symbol,
        /// <summary>向量 [...]。</summary>
        Vector,
        /// <summary>列表 (...)。</summary>
        List,
        /// <summary>映射 {...}，Items 为交替键值。</summary>
        Map,
        /// <summary>集合 #{...}。</summary>
        Set
    };

    /// <summary>EDN 值节点。</summary>
    struct EdnValue final
    {
        /// <summary>值类型。</summary>
        EdnType Type = EdnType::Nil;
        /// <summary>标量文本或原始标识符。</summary>
        String Text;
        /// <summary>复合类型的子值。</summary>
        Collections::List<EdnValue> Items;
    };

    /// <summary>EDN 解析与写出。</summary>
    class Edn final
    {
    public:
        /// <summary>解析 EDN 文本。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="output">解析结果（成功时写入）。</param>
        /// <param name="error">失败原因（可选）。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Parse(StringView text, EdnValue& output,
                                        String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            SizeType i = 0;
            EdnValue value;
            if (!ParseValue(text, i, value, error)) { return false; }
            Skip(text, i);
            if (i != text.Length()) { return Fail(error, "trailing content"); }
            output = std::move(value);
            return true;
        }

        /// <summary>写出 EDN 文本。</summary>
        /// <param name="value">值树。</param>
        /// <returns>EDN 文本；节点非法时返回空串。</returns>
        [[nodiscard]] static String Write(const EdnValue& value)
        {
            String output;
            if (!WriteValue(value, output)) { return String(); }
            return output;
        }

    private:
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        static void Skip(StringView text, SizeType& i)
        {
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const char ch = text[i];
                if (ch == ';')
                {
                    while (i < text.Length() && text[i] != '\n') { ++i; }
                    continue;
                }
                if (ch == ' ' || ch == '\t' || ch == '\r' || ch == '\n' || ch == ',') { ++i; continue; }
                break;
            }
        }

        [[nodiscard]] static bool ParseValue(StringView text, SizeType& i, EdnValue& value,
                                             String* error)
        {
            Skip(text, i);
            if (i >= text.Length()) { return Fail(error, "unexpected end"); }
            const char ch = text[i];
            if (ch == '"') { return ParseString(text, i, value, error); }
            if (ch == '[' || ch == '(' || ch == '{')
            {
                const char close = ch == '[' ? ']' : (ch == '(' ? ')' : '}');
                value.Type = ch == '[' ? EdnType::Vector
                                       : (ch == '(' ? EdnType::List : EdnType::Map);
                ++i;
                if (!ParseItems(text, i, close, value, error)) { return false; }
                if (value.Type == EdnType::Map && (value.Items.Count() & 1u) != 0u)
                {
                    return Fail(error, "map requires even items");
                }
                return true;
            }
            if (ch == '#' && i + 1 < text.Length() && text[i + 1] == '{')
            {
                value.Type = EdnType::Set;
                i += 2;
                return ParseItems(text, i, '}', value, error);
            }
            if (ch == '#' && i + 1 < text.Length() && text[i + 1] == '_')
            {
                i += 2;
                EdnValue ignored;
                if (!ParseValue(text, i, ignored, error)) { return false; }
                return ParseValue(text, i, value, error);
            }
            if (ch == '}' || ch == ']' || ch == ')')
            {
                return Fail(error, "unexpected closing delimiter");
            }
            const SizeType start = i;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const char c = text[i];
                if (c == ';' || c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',' ||
                    c == ']' || c == '}' || c == ')' || c == '[' || c == '(' || c == '{' ||
                    c == '"')
                {
                    break;
                }
                ++i;
            }
            const StringView token(text.Data() + start, i - start);
            value.Text = String(token);
            if (token == StringView("nil")) { value.Type = EdnType::Nil; }
            else if (token == StringView("true") || token == StringView("false"))
            {
                value.Type = EdnType::Boolean;
            }
            else if (token[0] == ':')
            {
                if (token.Length() < 2) { return Fail(error, "empty keyword"); }
                value.Type = EdnType::Keyword;
                value.Text = String(StringView(token.Data() + 1, token.Length() - 1));
            }
            else if (IsNumber(token)) { value.Type = EdnType::Number; }
            else { value.Type = EdnType::Symbol; }
            return true;
        }

        [[nodiscard]] static bool ParseItems(StringView text, SizeType& i, char close,
                                             EdnValue& value, String* error)
        {
            while (true)
            {
                Skip(text, i);
                if (i >= text.Length()) { return Fail(error, "unclosed collection"); }
                if (text[i] == close) { ++i; return true; }
                EdnValue item;
                if (!ParseValue(text, i, item, error)) { return false; }
                value.Items.PushBack(std::move(item));
            }
        }

        [[nodiscard]] static bool ParseString(StringView text, SizeType& i, EdnValue& value,
                                              String* error)
        {
            ++i;
            String output;
            const SizeType textLength = text.Length();
            while (i < textLength)
            {
                const char ch = text[i++];
                if (ch == '"')
                {
                    value.Type = EdnType::String;
                    value.Text = std::move(output);
                    return true;
                }
                if (ch == '\\')
                {
                    if (i >= text.Length()) { return Fail(error, "dangling escape"); }
                    const char esc = text[i++];
                    if (esc == 'n') { output.PushBack('\n'); }
                    else if (esc == 't') { output.PushBack('\t'); }
                    else if (esc == 'r') { output.PushBack('\r'); }
                    else if (esc == '"' || esc == '\\') { output.PushBack(esc); }
                    else { return Fail(error, "invalid escape"); }
                    continue;
                }
                output.PushBack(ch);
            }
            return Fail(error, "unclosed string");
        }

        [[nodiscard]] static bool IsNumber(StringView token)
        {
            if (token.IsEmpty()) { return false; }
            SizeType i = 0;
            if (token[i] == '-' || token[i] == '+') { ++i; }
            if (i >= token.Length()) { return false; }
            if (token[i] < '0' || token[i] > '9') { return false; }
            while (i < token.Length() && token[i] >= '0' && token[i] <= '9') { ++i; }
            if (i < token.Length() && token[i] == '.')
            {
                ++i;
                while (i < token.Length() && token[i] >= '0' && token[i] <= '9') { ++i; }
            }
            if (i < token.Length() && (token[i] == 'e' || token[i] == 'E'))
            {
                ++i;
                if (i < token.Length() && (token[i] == '+' || token[i] == '-')) { ++i; }
                while (i < token.Length() && token[i] >= '0' && token[i] <= '9') { ++i; }
            }
            return i == token.Length();
        }

        [[nodiscard]] static bool WriteValue(const EdnValue& value, String& output)
        {
            switch (value.Type)
            {
            case EdnType::Nil: output.Append(String("nil")); return true;
            case EdnType::Boolean:
                if (value.Text != String("true") && value.Text != String("false")) { return false; }
                output.Append(value.Text);
                return true;
            case EdnType::Number:
                if (!IsNumber(StringView(value.Text))) { return false; }
                output.Append(value.Text);
                return true;
            case EdnType::Symbol:
                if (value.Text.IsEmpty()) { return false; }
                output.Append(value.Text);
                return true;
            case EdnType::Keyword:
                if (value.Text.IsEmpty()) { return false; }
                output.PushBack(':');
                output.Append(value.Text);
                return true;
            case EdnType::String:
                output.PushBack('"');
                for (SizeType i = 0; i < value.Text.Length(); ++i)
                {
                    const char ch = value.Text[i];
                    if (ch == '"' || ch == '\\') { output.PushBack('\\'); output.PushBack(ch); }
                    else if (ch == '\n') { output.Append(String("\\n")); }
                    else if (ch == '\t') { output.Append(String("\\t")); }
                    else if (ch == '\r') { output.Append(String("\\r")); }
                    else { output.PushBack(ch); }
                }
                output.PushBack('"');
                return true;
            case EdnType::Vector:
            case EdnType::List:
            case EdnType::Map:
            case EdnType::Set:
            {
                const char open = value.Type == EdnType::Vector ? '['
                                  : (value.Type == EdnType::List ? '('
                                     : (value.Type == EdnType::Map ? '{' : '#'));
                const char close = value.Type == EdnType::Vector ? ']'
                                   : (value.Type == EdnType::List ? ')'
                                      : '}');
                if (value.Type == EdnType::Set) { output.Append(String("#{")); }
                else { output.PushBack(open); }
                if (value.Type == EdnType::Map && (value.Items.Count() & 1u) != 0u)
                {
                    return false;
                }
                for (SizeType i = 0; i < value.Items.Count(); ++i)
                {
                    if (i > 0) { output.PushBack(' '); }
                    if (!WriteValue(value.Items[i], output)) { return false; }
                }
                output.PushBack(close);
                return true;
            }
            }
            return false;
        }
    };
}  // namespace ASL::Formats
#endif
