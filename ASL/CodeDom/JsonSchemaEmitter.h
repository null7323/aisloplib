#pragma once

// ============================================================================
//  ASL/CodeDom/JsonSchemaEmitter.h
//  JSON Schema（2020-12）对象生成 —— 由属性模型生成带 constraints 的 schema
//
//  生成内容
//  --------------------------------------------------------------------------
//  * 根对象：$schema、title、可选 description、type=object、properties、
//    以及仅当存在必填属性时输出的 required 数组；
//  * 每个属性：type，可选 description / format / minimum / maximum /
//    maxLength / pattern / items（数组类型）；
//  * 数组类型 "T[]" 生成 <c>{ "type": "array", "items": { "type": ... } }</c>。
//
//  失败语义
//  --------------------------------------------------------------------------
//  title 为空、属性缺名/缺类型/重名时返回 false，输出保持不变。
// ============================================================================

#include "../String.h"

namespace ASL::CodeDom
{
    /// <summary>JSON Schema 属性描述。</summary>
    struct JsonSchemaProperty final
    {
        /// <summary>属性名（对象键）。</summary>
        String Name;
        /// <summary>属性类型（常用语言类型名，支持 "T[]" 数组后缀）。</summary>
        String Type;
        /// <summary>是否列入 required 数组。</summary>
        bool Required = false;
        /// <summary>属性说明文本。</summary>
        String Description;
        /// <summary>是否输出 minimum 约束。</summary>
        bool HasMinimum = false;
        /// <summary>minimum 约束值。</summary>
        Int64 Minimum = 0;
        /// <summary>是否输出 maximum 约束。</summary>
        bool HasMaximum = false;
        /// <summary>maximum 约束值。</summary>
        Int64 Maximum = 0;
        /// <summary>字符串最大长度；0 表示不限制。</summary>
        SizeType MaxLength = 0;
        /// <summary>正则模式文本；为空则不输出。</summary>
        String Pattern;
    };

    /// <summary>JSON Schema 对象描述。</summary>
    struct JsonSchemaObject final
    {
        /// <summary>schema 标题（非空）。</summary>
        String Title;
        /// <summary>schema 说明。</summary>
        String Description;
        /// <summary>属性列表。</summary>
        Collections::List<JsonSchemaProperty> Properties;
    };

    /// <summary>JSON Schema 生成器。</summary>
    class JsonSchemaEmitter final
    {
    public:
        /// <summary>生成 JSON Schema 文本。</summary>
        /// <param name="descriptor">对象描述。</param>
        /// <param name="output">输出：生成的 JSON 文本；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Emit(const JsonSchemaObject& descriptor, String& output,
                                       String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            if (descriptor.Title.IsEmpty())
            {
                return Fail(error, "title must not be empty");
            }
            for (SizeType i = 0; i < descriptor.Properties.Count(); ++i)
            {
                const JsonSchemaProperty& property = descriptor.Properties[i];
                if (property.Name.IsEmpty())
                {
                    return Fail(error, "property missing name");
                }
                if (property.Type.IsEmpty())
                {
                    return Fail(error, "property missing type: ", property.Name);
                }
                for (SizeType j = 0; j < i; ++j)
                {
                    if (descriptor.Properties[j].Name == property.Name)
                    {
                        return Fail(error, "duplicate property: ", property.Name);
                    }
                }
            }

            String text("{\n");
            text.Append(String("  \"$schema\": \"https://json-schema.org/draft/2020-12/schema\",\n"));
            text.Append(String("  \"title\": "));
            text.Append(Quote(descriptor.Title));
            text.PushBack(',');
            text.PushBack('\n');
            if (!descriptor.Description.IsEmpty())
            {
                text.Append(String("  \"description\": "));
                text.Append(Quote(descriptor.Description));
                text.PushBack(',');
                text.PushBack('\n');
            }
            text.Append(String("  \"type\": \"object\",\n"));
            if (descriptor.Properties.IsEmpty())
            {
                text.Append(String("  \"properties\": {}\n"));
            }
            else
            {
                text.Append(String("  \"properties\": {\n"));
                for (SizeType i = 0; i < descriptor.Properties.Count(); ++i)
                {
                    const JsonSchemaProperty& property = descriptor.Properties[i];
                    text.Append(String("    "));
                    text.Append(Quote(property.Name));
                    text.Append(String(": "));
                    AppendProperty(text, property);
                    if (i + 1 < descriptor.Properties.Count()) { text.PushBack(','); }
                    text.PushBack('\n');
                }
                text.Append(String("  }"));
            }
            bool anyRequired = false;
            for (SizeType i = 0; i < descriptor.Properties.Count(); ++i)
            {
                if (descriptor.Properties[i].Required) { anyRequired = true; break; }
            }
            if (anyRequired)
            {
                text.Append(String(",\n  \"required\": ["));
                bool first = true;
                for (SizeType i = 0; i < descriptor.Properties.Count(); ++i)
                {
                    if (!descriptor.Properties[i].Required) { continue; }
                    if (!first) { text.Append(String(", ")); }
                    text.Append(Quote(descriptor.Properties[i].Name));
                    first = false;
                }
                text.PushBack(']');
            }
            text.Append(String("\n}\n"));
            output = std::move(text);
            return true;
        }

        /// <summary>把常用类型名映射为 JSON Schema type 值。</summary>
        /// <param name="type">类型名（支持 "T[]" 数组后缀）。</param>
        /// <returns>"integer" / "number" / "boolean" / "string" / "array" / "object"。</returns>
        [[nodiscard]] static String MapType(StringView type)
        {
            if (IsArrayType(type)) { return String("array"); }
            if (type == StringView("Int8") || type == StringView("Int16") ||
                type == StringView("Int32") || type == StringView("Int64") ||
                type == StringView("UInt8") || type == StringView("UInt16") ||
                type == StringView("UInt32") || type == StringView("UInt64") ||
                type == StringView("Byte"))
            {
                return String("integer");
            }
            if (type == StringView("Float32") || type == StringView("Float64"))
            {
                return String("number");
            }
            if (type == StringView("Boolean")) { return String("boolean"); }
            if (type == StringView("String") || type == StringView("DateTime") ||
                type == StringView("Bytes"))
            {
                return String("string");
            }
            if (type == StringView("Object")) { return String("object"); }
            return String("object");
        }

    private:
        /// <summary>判断是否为数组类型（以 "[]" 结尾）。</summary>
        /// <param name="type">类型名。</param>
        /// <returns>数组类型返回 true。</returns>
        [[nodiscard]] static bool IsArrayType(StringView type) noexcept
        {
            return type.Length() > 2 && type[type.Length() - 2] == '[' &&
                   type[type.Length() - 1] == ']';
        }

        /// <summary>输出单个属性的内联 schema 对象。</summary>
        /// <param name="text">目标文本。</param>
        /// <param name="property">属性描述。</param>
        static void AppendProperty(String& text, const JsonSchemaProperty& property)
        {
            const StringView type = StringView(property.Type);
            text.Append(String("{ \"type\": "));
            text.Append(Quote(MapType(type)));
            if (IsArrayType(type))
            {
                text.Append(String(", \"items\": { \"type\": "));
                text.Append(Quote(MapType(type.SubView(0, type.Length() - 2).Trim())));
                text.Append(String(" }"));
            }
            else if (type == StringView("DateTime"))
            {
                text.Append(String(", \"format\": \"date-time\""));
            }
            else if (type == StringView("Bytes"))
            {
                text.Append(String(", \"format\": \"byte\""));
            }
            if (!property.Description.IsEmpty())
            {
                text.Append(String(", \"description\": "));
                text.Append(Quote(property.Description));
            }
            if (property.HasMinimum)
            {
                text.Append(String(", \"minimum\": "));
                AppendInt(text, property.Minimum);
            }
            if (property.HasMaximum)
            {
                text.Append(String(", \"maximum\": "));
                AppendInt(text, property.Maximum);
            }
            if (property.MaxLength > 0)
            {
                text.Append(String(", \"maxLength\": "));
                AppendInt(text, static_cast<Int64>(property.MaxLength));
            }
            if (!property.Pattern.IsEmpty())
            {
                text.Append(String(", \"pattern\": "));
                text.Append(Quote(property.Pattern));
            }
            text.Append(String(" }"));
        }

        /// <summary>把文本转为 JSON 字符串字面量（含引号与转义）。</summary>
        /// <param name="value">原始文本。</param>
        /// <returns>JSON 字符串。</returns>
        [[nodiscard]] static String Quote(const String& value)
        {
            String output("\"");
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                const char ch = value[i];
                switch (ch)
                {
                case '\\': output.Append(String("\\\\")); break;
                case '"': output.Append(String("\\\"")); break;
                case '\n': output.Append(String("\\n")); break;
                case '\r': output.Append(String("\\r")); break;
                case '\t': output.Append(String("\\t")); break;
                default: output.PushBack(ch); break;
                }
            }
            output.PushBack('"');
            return output;
        }

        /// <summary>追加带符号十进制整数。</summary>
        /// <param name="output">目标文本。</param>
        /// <param name="value">整数。</param>
        static void AppendInt(String& output, Int64 value)
        {
            if (value < 0)
            {
                output.PushBack('-');
                value = -value;
            }
            char buffer[24];
            int count = 0;
            do
            {
                buffer[count++] = static_cast<char>('0' + value % 10);
                value /= 10;
            } while (value > 0);
            while (count > 0) { output.PushBack(buffer[--count]); }
        }

        /// <summary>写入错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="message">固定消息。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        /// <summary>写入带细节的错误消息并返回 false。</summary>
        /// <param name="error">可选错误输出。</param>
        /// <param name="prefix">消息前缀。</param>
        /// <param name="detail">细节文本。</param>
        /// <returns>恒为 false。</returns>
        [[nodiscard]] static bool Fail(String* error, const char* prefix, const String& detail)
        {
            if (error != nullptr)
            {
                String message(prefix);
                message.Append(detail);
                *error = std::move(message);
            }
            return false;
        }
    };
}  // namespace ASL::CodeDom
