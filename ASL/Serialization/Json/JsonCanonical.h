#pragma once

#include "JsonNode.h"
#include "../../Core/Hash.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

namespace ASL::Serialization
{
    namespace JsonCanonicalImplementation
    {
        /// <summary>函数 <c>AppendQuoted</c>：按参数完成对应操作。</summary>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <returns>操作结果。</returns>
        inline void AppendQuoted(StringBuilder& output, const String& text)
        {
            output.Append('"');
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char ch = static_cast<unsigned char>(text[i]);
                switch (ch)
                {
                case '"': output.Append("\\\""); break;
                case '\\': output.Append("\\\\"); break;
                case '\b': output.Append("\\b"); break;
                case '\f': output.Append("\\f"); break;
                case '\n': output.Append("\\n"); break;
                case '\r': output.Append("\\r"); break;
                case '\t': output.Append("\\t"); break;
                default:
                    if (ch < 0x20)
                    {
                        char escaped[7];
                        std::snprintf(escaped, sizeof(escaped), "\\u%04x", ch);
                        output.Append(escaped, 6);
                    }
                    else
                    {
                        output.Append(static_cast<char>(ch));
                    }
                    break;
                }
            }
            output.Append('"');
        }

        /// <summary>函数 <c>Write</c>：按参数完成对应操作。</summary>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        inline void Write(StringBuilder& output, const JsonValue& value)
        {
            switch (value.Type())
            {
            case JsonType::Null:
                output.Append("null");
                return;
            case JsonType::Boolean:
                output.Append(value.AsBoolean() ? "true" : "false");
                return;
            case JsonType::Number:
            {
                if (!value.IsIntegerValue() && !std::isfinite(value.AsNumber()))
                {
                    Runtime::ThrowHelpers::ThrowInvalidData("Canonical JSON rejects non-finite numbers");
                }
                if (value.IsIntegerValue())
                {
                    char digits[32];
                    const int count = value.IsUnsignedValue()
                        ? std::snprintf(digits, sizeof(digits), "%llu",
                                        static_cast<unsigned long long>(value.AsUnsignedInteger()))
                        : std::snprintf(digits, sizeof(digits), "%lld",
                                        static_cast<long long>(value.AsInteger()));
                    output.Append(digits, static_cast<SizeType>(count));
                }
                else
                {
                    char digits[40];
                    const int count = std::snprintf(digits, sizeof(digits), "%.17g", value.AsNumber());
                    output.Append(digits, static_cast<SizeType>(count));
                }
                return;
            }
            case JsonType::String:
                AppendQuoted(output, value.StringValue());
                return;
            case JsonType::Array:
            {
                output.Append('[');
                for (SizeType i = 0; i < value.Items().Count(); ++i)
                {
                    if (i != 0) output.Append(',');
                    Write(output, value.Items()[i]);
                }
                output.Append(']');
                return;
            }
            case JsonType::Object:
            {
                const JsonValue::ObjectStorage& members = value.Members();
                std::vector<SizeType> order(members.Count());
                for (SizeType i = 0; i < order.size(); ++i) order[i] = i;
                std::sort(order.begin(), order.end(), [&members](SizeType a, SizeType b)
                {
                    const String& left = members[a].First;
                    const String& right = members[b].First;
                    const SizeType common = left.Length() < right.Length() ? left.Length() : right.Length();
                    const int compared = std::char_traits<char>::compare(left.Data(), right.Data(), common);
                    return compared != 0 ? compared < 0 : left.Length() < right.Length();
                });
                output.Append('{');
                for (SizeType i = 0; i < order.size(); ++i)
                {
                    if (i != 0) output.Append(',');
                    const auto& member = members[order[i]];
                    AppendQuoted(output, member.First);
                    output.Append(':');
                    Write(output, member.Second);
                }
                output.Append('}');
                return;
            }
            }
        }
    }

    /// <summary>函数 <c>ToCanonicalJson</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline String ToCanonicalJson(const JsonValue& value)
    {
        StringBuilder output;
        JsonCanonicalImplementation::Write(output, value);
        return output.ToStringMove();
    }

    /// <summary>函数 <c>ToCanonicalJson</c>：按参数完成对应操作。</summary>
    /// <param name="node">输入参数 <c>node</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline String ToCanonicalJson(const JsonNode& node)
    {
        return ToCanonicalJson(node.ToValue());
    }

    /// <summary>函数 <c>JsonCanonicalHash</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline UInt64 JsonCanonicalHash(const JsonValue& value)
    {
        const String text = ToCanonicalJson(value);
        return Hashing::HashBytes(text.Data(), text.Length());
    }

    /// <summary>函数 <c>JsonCanonicalHash</c>：按参数完成对应操作。</summary>
    /// <param name="node">输入参数 <c>node</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline UInt64 JsonCanonicalHash(const JsonNode& node)
    {
        return JsonCanonicalHash(node.ToValue());
    }
}
