#pragma once

// ============================================================================
//  Extension/Formats/JsonPath.h
//  Read-only JSONPath subset with JsonElement views and JSON Pointer output.
// ============================================================================

#include "JsonPointer.h"
#include "../../ASL/Collections/List.h"
#include "../../ASL/Serialization/JsonDocument.h"
#include "../../ASL/String.h"
#include "../../ASL/Runtime/Convert.h"

#include <limits>
#include <vector>

namespace ASL::Serialization
{
    /// <summary>JSONPath 单步的种类。</summary>
    enum class JsonPathStepKind : UInt8
    {
        /// <summary>按属性名选取子节点。</summary>
        Property = 0,
        /// <summary>按数组下标选取元素。</summary>
        ArrayIndex,
        /// <summary>选取对象的全部成员。</summary>
        ObjectWildcard,
        /// <summary>选取数组的全部元素。</summary>
        ArrayWildcard
    };

    /// <summary>JSONPath 的一个步骤（属性、下标或通配符）。</summary>
    struct JsonPathStep final
    {
        /// <summary>步骤种类。</summary>
        JsonPathStepKind Kind = JsonPathStepKind::Property;
        /// <summary>属性名（Kind 为 Property 时有效）。</summary>
        String Property;
        /// <summary>数组下标（Kind 为 ArrayIndex 时有效）。</summary>
        SizeType Index = 0;
    };

    /// <summary>JSONPath 的一次匹配结果。</summary>
    struct JsonPathMatch final
    {
        /// <summary>匹配节点的 JSON Pointer。</summary>
        String Pointer;
        /// <summary>匹配到的 JSON 元素。</summary>
        JsonElement Value;
    };

    /// <summary>JSONPath 表达式：解析、选择与指针输出。</summary>
    class JsonPath final
    {
    private:
        struct Candidate final
        {
            JsonElement Value;
            String Pointer;
        };

        String expression;
        Collections::List<JsonPathStep> steps;

        [[nodiscard]] static bool IsDigit(char value) noexcept
        {
            return value >= '0' && value <= '9';
        }

        [[nodiscard]] static bool ParseQuoted(const String& text, SizeType& position,
                                              String& value) noexcept
        {
            if (position >= text.Length() || (text[position] != '\'' && text[position] != '"'))
            {
                return false;
            }
            const char quote = text[position++];
            StringBuilder builder;
            while (position < text.Length())
            {
                const char c = text[position++];
                if (c == quote)
                {
                    value = builder.ToString();
                    return true;
                }
                if (c == '\\')
                {
                    if (position >= text.Length()) { return false; }
                    const char escaped = text[position++];
                    if (escaped != '\\' && escaped != '\'' && escaped != '"') { return false; }
                    builder.Append(escaped);
                }
                else
                {
                    builder.Append(c);
                }
            }
            return false;
        }

        [[nodiscard]] static bool ParseIndex(const String& text, SizeType& position,
                                             SizeType& index) noexcept
        {
            const SizeType start = position;
            if (position >= text.Length() || !IsDigit(text[position])) { return false; }
            if (text[position] == '0')
            {
                ++position;
                if (position < text.Length() && IsDigit(text[position])) { return false; }
                index = 0;
                return true;
            }
            SizeType value = 0;
            while (position < text.Length() && IsDigit(text[position]))
            {
                const SizeType digit = static_cast<SizeType>(text[position++] - '0');
                if (value > ((std::numeric_limits<SizeType>::max)() - digit) / 10) { return false; }
                value = value * 10 + digit;
            }
            if (position == start) { return false; }
            index = value;
            return true;
        }

        [[nodiscard]] static String AppendPointer(const String& base, const String& token)
        {
            return base + String("/") + JsonPointer::Escape(token);
        }

        [[nodiscard]] static String AppendIndex(const String& base, SizeType index)
        {
            return base + String("/") + Runtime::Convert::ToString(static_cast<UInt64>(index));
        }

        [[nodiscard]] static bool ParseExpression(const String& text,
                                                  Collections::List<JsonPathStep>& parsed,
                                                  String* error)
        {
            parsed.Clear();
            if (text.IsEmpty() || text[0] != '$')
            {
                if (error != nullptr) { *error = String("expression must start with $"); }
                return false;
            }
            SizeType position = 1;
            while (position < text.Length())
            {
                if (text[position] == '.')
                {
                    ++position;
                    if (position < text.Length() && text[position] == '*')
                    {
                        ++position;
                        parsed.PushBack(JsonPathStep{JsonPathStepKind::ObjectWildcard, String(), 0});
                        continue;
                    }
                    const SizeType start = position;
                    while (position < text.Length() &&
                           (IsDigit(text[position]) ||
                            (text[position] >= 'a' && text[position] <= 'z') ||
                            (text[position] >= 'A' && text[position] <= 'Z') ||
                            text[position] == '_' || text[position] == '$'))
                    {
                        ++position;
                    }
                    if (position == start)
                    {
                        if (error != nullptr) { *error = String("expected property after ."); }
                        return false;
                    }
                    parsed.PushBack(JsonPathStep{JsonPathStepKind::Property,
                                                 text.SubString(start, position - start), 0});
                    continue;
                }
                if (text[position] == '[')
                {
                    ++position;
                    if (position >= text.Length())
                    {
                        if (error != nullptr) { *error = String("unterminated bracket expression"); }
                        return false;
                    }
                    if (text[position] == '*')
                    {
                        ++position;
                        if (position >= text.Length() || text[position] != ']')
                        {
                            if (error != nullptr) { *error = String("unterminated array wildcard"); }
                            return false;
                        }
                        ++position;
                        parsed.PushBack(JsonPathStep{JsonPathStepKind::ArrayWildcard, String(), 0});
                        continue;
                    }
                    if (text[position] == '\'' || text[position] == '"')
                    {
                        String property;
                        if (!ParseQuoted(text, position, property) || position >= text.Length() ||
                            text[position] != ']')
                        {
                            if (error != nullptr) { *error = String("invalid quoted property"); }
                            return false;
                        }
                        ++position;
                        parsed.PushBack(JsonPathStep{JsonPathStepKind::Property, property, 0});
                        continue;
                    }
                    SizeType index = 0;
                    if (!ParseIndex(text, position, index) || position >= text.Length() ||
                        text[position] != ']')
                    {
                        if (error != nullptr) { *error = String("invalid array index"); }
                        return false;
                    }
                    ++position;
                    parsed.PushBack(JsonPathStep{JsonPathStepKind::ArrayIndex, String(), index});
                    continue;
                }
                if (error != nullptr) { *error = String("unexpected character in expression"); }
                return false;
            }
            if (position != text.Length())
            {
                if (error != nullptr) { *error = String("invalid bracket expression"); }
                return false;
            }
            return true;
        }

    public:
        /// <summary>构造空路径（不匹配任何节点）。</summary>
        JsonPath() = default;

        /// <summary>解析 JSONPath 表达式；失败返回 false 并写回错误。</summary>
        [[nodiscard]] static bool TryParse(StringView text, JsonPath& result,
                                            String* error = nullptr)
        {
            const String expressionText(text.Data(), text.Length());
            Collections::List<JsonPathStep> parsed;
            if (!ParseExpression(expressionText, parsed, error)) { return false; }
            result.expression = expressionText;
            result.steps = std::move(parsed);
            return true;
        }

        /// <summary>解析 JSONPath 表达式（String 重载）。</summary>
        [[nodiscard]] static bool TryParse(const String& text, JsonPath& result,
                                           String* error = nullptr)
        {
            return TryParse(StringView(text.Data(), text.Length()), result, error);
        }

        /// <summary>原始表达式文本。</summary>
        [[nodiscard]] const String& Expression() const noexcept { return expression; }
        /// <summary>解析得到的步骤数量。</summary>
        [[nodiscard]] SizeType StepCount() const noexcept { return steps.Count(); }

        /// <summary>返回全部匹配节点及其 Pointer。</summary>
        [[nodiscard]] Collections::List<JsonPathMatch> Select(const JsonElement& root) const
        {
            Collections::List<Candidate> current;
            current.PushBack(Candidate{root, String()});
            for (const JsonPathStep& step : steps)
            {
                Collections::List<Candidate> next;
                for (const Candidate& candidate : current)
                {
                    if (step.Kind == JsonPathStepKind::Property)
                    {
                        JsonElement child;
                        if (candidate.Value.TryGetProperty(step.Property, child))
                        {
                            next.PushBack(Candidate{child, AppendPointer(candidate.Pointer, step.Property)});
                        }
                    }
                    else if (step.Kind == JsonPathStepKind::ArrayIndex)
                    {
                        const JsonElement child = candidate.Value[step.Index];
                        if (child.IsValid())
                        {
                            next.PushBack(Candidate{child, AppendIndex(candidate.Pointer, step.Index)});
                        }
                    }
                    else if (step.Kind == JsonPathStepKind::ObjectWildcard)
                    {
                        for (const JsonProperty& property : candidate.Value.EnumerateObject())
                        {
                            next.PushBack(Candidate{property.Value,
                                AppendPointer(candidate.Pointer, property.Name)});
                        }
                    }
                    else
                    {
                        for (SizeType index = 0; index < candidate.Value.GetArrayLength(); ++index)
                        {
                            next.PushBack(Candidate{candidate.Value[index],
                                AppendIndex(candidate.Pointer, index)});
                        }
                    }
                }
                current = std::move(next);
                if (current.IsEmpty()) { break; }
            }
            Collections::List<JsonPathMatch> result;
            result.Reserve(current.Count());
            for (const Candidate& candidate : current)
            {
                result.PushBack(JsonPathMatch{candidate.Pointer, candidate.Value});
            }
            return result;
        }

        /// <summary>返回全部匹配节点的 JSON Pointer 文本。</summary>
        [[nodiscard]] Collections::List<String> SelectPointers(const JsonElement& root) const
        {
            Collections::List<String> result;
            const Collections::List<JsonPathMatch> matches = Select(root);
            result.Reserve(matches.Count());
            for (const JsonPathMatch& match : matches) { result.PushBack(match.Pointer); }
            return result;
        }
    };
}
