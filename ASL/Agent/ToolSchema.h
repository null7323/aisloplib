#pragma once

/// <summary>
/// ASL/Agent/ToolSchema.h —— OpenAI function-calling 风格的 tool definition 构造器。
/// 仅构造 JSON（ASL::Serialization::JsonValue），不发起网络请求，不依赖 AI 客户端。
/// </summary>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Serialization/Json.h"

namespace ASL::Agent
{
    /// <summary>JSON 值类型别名，便于工具定义 API 直接使用 JsonValue。</summary>
    using JsonValue = Serialization::JsonValue;

    /// <summary>构造 OpenAI function-calling 工具定义的纯静态工具类。</summary>
    class ToolSchema final
    {
    public:
        /// <summary>参数在 JSON Schema 中的取值类型。</summary>
        enum class ValueType : UInt8
        {
            /// <summary>JSON 字符串。</summary>
            String,
            /// <summary>JSON 整数。</summary>
            Integer,
            /// <summary>JSON 浮点数。</summary>
            Number,
            /// <summary>JSON 布尔值。</summary>
            Boolean,
            /// <summary>JSON 数组。</summary>
            Array,
            /// <summary>JSON 对象。</summary>
            Object
        };

        /// <summary>一个工具函数的参数声明。</summary>
        struct Parameter final
        {
            /// <summary>参数名；为空或与先前参数重名时该参数被跳过。</summary>
            String Name;
            /// <summary>参数的 schema 类型，默认 string。</summary>
            ValueType Type = ValueType::String;
            /// <summary>参数描述；允许空字符串，但仍输出 description 键。</summary>
            String Description;
            /// <summary>枚举取值；非空时生成 enum 数组。</summary>
            Collections::List<String> EnumValues;
            /// <summary>是否必填；仅必填参数进入 required 数组。</summary>
            bool Required = true;
            /// <summary>Type==Array 时可选的元素 schema；为 null 时不输出 items。</summary>
            JsonValue Items;
        };

        /// <summary>
        /// 生成 JSON Schema 对象：{"type":"object","description":...,"properties":{...},"required":[...]}。
        /// 空名与重名参数被跳过；required 按参数声明顺序排列。
        /// </summary>
        /// <param name="description">schema 描述，可为空字符串。</param>
        /// <param name="parameters">参数声明列表。</param>
        /// <returns>JSON Schema 对象。</returns>
        [[nodiscard]] static JsonValue Object(const String& description,
                                              const Collections::List<Parameter>& parameters)
        {
            JsonValue schema = JsonValue::MakeObject();
            schema.Set("type", JsonValue("object"));
            schema.Set("description", JsonValue(description));

            JsonValue properties = JsonValue::MakeObject();
            JsonValue required = JsonValue::MakeArray();

            Collections::List<String> seen;
            for (SizeType i = 0; i < parameters.Count(); ++i)
            {
                const Parameter& parameter = parameters[i];
                if (parameter.Name.IsEmpty())
                {
                    continue;
                }

                bool duplicate = false;
                for (SizeType j = 0; j < seen.Count(); ++j)
                {
                    if (seen[j] == parameter.Name)
                    {
                        duplicate = true;
                        break;
                    }
                }
                if (duplicate)
                {
                    continue;
                }
                seen.PushBack(parameter.Name);

                JsonValue property = JsonValue::MakeObject();
                property.Set("type", JsonValue(TypeToken(parameter.Type)));
                property.Set("description", JsonValue(parameter.Description));

                if (!parameter.EnumValues.IsEmpty())
                {
                    JsonValue enumeration = JsonValue::MakeArray();
                    for (SizeType k = 0; k < parameter.EnumValues.Count(); ++k)
                    {
                        enumeration.Add(JsonValue(parameter.EnumValues[k]));
                    }
                    property.Set("enum", enumeration);
                }

                if (parameter.Type == ValueType::Array && !parameter.Items.IsNull())
                {
                    property.Set("items", parameter.Items);
                }

                properties.Set(parameter.Name, property);
                if (parameter.Required)
                {
                    required.Add(JsonValue(parameter.Name));
                }
            }

            schema.Set("properties", properties);
            schema.Set("required", required);
            return schema;
        }

        /// <summary>
        /// 生成 OpenAI function tool：
        /// {"type":"function","function":{"name":...,"description":...,"parameters":{...}}}。
        /// </summary>
        /// <param name="name">函数名。</param>
        /// <param name="description">函数描述，可为空字符串。</param>
        /// <param name="parameters">参数声明列表。</param>
        /// <returns>单个 function tool 对象。</returns>
        [[nodiscard]] static JsonValue Function(const String& name, const String& description,
                                                const Collections::List<Parameter>& parameters)
        {
            JsonValue function = JsonValue::MakeObject();
            function.Set("name", JsonValue(name));
            function.Set("description", JsonValue(description));
            function.Set("parameters", Object(description, parameters));

            JsonValue tool = JsonValue::MakeObject();
            tool.Set("type", JsonValue("function"));
            tool.Set("function", function);
            return tool;
        }

        /// <summary>生成 tools 数组，元素顺序与输入一致。</summary>
        /// <param name="functions">function tool 对象列表。</param>
        /// <returns>tools 数组。</returns>
        [[nodiscard]] static JsonValue ToolsArray(const Collections::List<JsonValue>& functions)
        {
            JsonValue array = JsonValue::MakeArray();
            for (SizeType i = 0; i < functions.Count(); ++i)
            {
                array.Add(functions[i]);
            }
            return array;
        }

        /// <summary>返回类型名：string / integer / number / boolean / array / object。</summary>
        /// <param name="type">取值类型。</param>
        /// <returns>对应的类型名视图。</returns>
        [[nodiscard]] static StringView TypeName(ValueType type) noexcept
        {
            return StringView(TypeToken(type));
        }

    private:
        /// <summary>类型名文字表，供 TypeName 与 schema 构造共用。</summary>
        /// <param name="type">取值类型。</param>
        /// <returns>以 '\0' 结尾的类型名。</returns>
        [[nodiscard]] static const char* TypeToken(ValueType type) noexcept
        {
            switch (type)
            {
            case ValueType::String:  return "string";
            case ValueType::Integer: return "integer";
            case ValueType::Number:  return "number";
            case ValueType::Boolean: return "boolean";
            case ValueType::Array:   return "array";
            case ValueType::Object:  return "object";
            }
            return "string";
        }
    };
}
