#pragma once

/// <summary>
/// ASL/Agent/JsonSchemaValidator.h —— 工具调用参数的 JSON Schema 子集校验器。
/// 对 Harness 的 ToolSchema::Object(...) 或 function.parameters 生成的 schema 做轻量校验，
/// 避免把非法参数交给工具处理器。
/// </summary>
/// <remarks>
/// 支持的 schema 关键字：type / required / properties / enum / items。
/// 宽松策略：properties 中未声明的额外键一律放行，不视为错误；仅对显式声明的属性、
/// required 列表、enum 取值与 items 元素做递归校验。遇到首个错误立即返回。
/// </remarks>
/// <example>
/// JsonSchemaValidator::ValidationResult result = JsonSchemaValidator::Validate(schema, arguments);
/// if (!result.Valid) { /* 使用 result.Error */ }
/// </example>

#include "../Core/Types.h"
#include "../String.h"
#include "../Serialization/Json.h"

namespace ASL::Agent
{
    /// <summary>工具调用参数的 JSON Schema 子集校验器（纯静态、header-only）。</summary>
    /// <remarks>
    /// 宽松策略：schema.properties 未声明的额外键允许通过，不产生错误；只校验显式声明的属性、
    /// required、enum 与 items。校验在首个错误处立即返回，Error 只保留该错误信息。
    /// </remarks>
    class JsonSchemaValidator final
    {
    public:
        /// <summary>一次校验的结果。</summary>
        struct ValidationResult final
        {
            /// <summary>是否通过校验；默认失败。</summary>
            bool Valid = false;
            /// <summary>首个错误信息；校验通过时为空串。</summary>
            String Error;
        };

        /// <summary>
        /// 按 schema 校验 value。schema 必须是 JSON 对象且含非空字符串 type；
        /// 依次检查 type / enum / required / properties / items，递归校验子 schema。
        /// </summary>
        /// <param name="schema">ToolSchema::Object(...) 或 function.parameters 的结果。</param>
        /// <param name="value">待校验的工具调用参数。</param>
        /// <returns>校验结果；首个失败原因写入 Error，成功时 Error 为空。</returns>
        [[nodiscard]] static ValidationResult Validate(
            const Serialization::JsonValue& schema,
            const Serialization::JsonValue& value)
        {
            using JsonValue = Serialization::JsonValue;

            if (!schema.IsObject())
            {
                return Failed("schema must be a JSON object");
            }

            const JsonValue* typeNode = schema.Find("type");
            if (typeNode == nullptr || !typeNode->IsString() || typeNode->StringValue().IsEmpty())
            {
                return Failed("schema is missing a string 'type'");
            }

            const StringView typeName = typeNode->StringValue().View();
            if (!IsType(value, typeName))
            {
                return Failed(String("expected type '") + typeNode->StringValue()
                              + "' but got '" + value.TypeName() + "'");
            }

            /// <summary>enum：值必须等于数组中的某一项（按字符串 / 整数 / 数字比较）。</summary>
            const JsonValue* enumNode = schema.Find("enum");
            if (enumNode != nullptr && enumNode->IsArray())
            {
                const JsonValue::ArrayStorage& choices = enumNode->Items();
                bool matched = false;
                for (SizeType i = 0; i < choices.Count(); ++i)
                {
                    if (ValuesEqual(value, choices[i]))
                    {
                        matched = true;
                        break;
                    }
                }
                if (!matched)
                {
                    return Failed("value is not allowed by 'enum'");
                }
            }

            /// <summary>required：数组中的每一项都必须是 value 对象里的键。</summary>
            const JsonValue* requiredNode = schema.Find("required");
            if (requiredNode != nullptr && requiredNode->IsArray())
            {
                const JsonValue::ArrayStorage& keys = requiredNode->Items();
                for (SizeType i = 0; i < keys.Count(); ++i)
                {
                    const JsonValue& keyNode = keys[i];
                    if (!keyNode.IsString())
                    {
                        continue;
                    }
                    const String& key = keyNode.StringValue();
                    if (!value.Contains(key.CStr()))
                    {
                        return Failed(String("missing required property '") + key + "'");
                    }
                }
            }

            /// <summary>
            /// properties：逐键递归校验。仅遍历 schema 显式声明的键；
            /// value 中未声明的额外键不校验、不报错（宽松策略）。
            /// </summary>
            const JsonValue* propertiesNode = schema.Find("properties");
            if (propertiesNode != nullptr && propertiesNode->IsObject())
            {
                const JsonValue::ObjectStorage& declared = propertiesNode->Members();
                for (SizeType i = 0; i < declared.Count(); ++i)
                {
                    const String& key = declared[i].First;
                    const Serialization::JsonValue& propertySchema = declared[i].Second;
                    /// <remarks>未出现的可选属性直接跳过；必填性已由 required 单独校验。</remarks>
                    const JsonValue* child = value.Find(key.CStr());
                    if (child == nullptr)
                    {
                        continue;
                    }
                    const ValidationResult childResult = Validate(propertySchema, *child);
                    if (!childResult.Valid)
                    {
                        return childResult;
                    }
                }
            }

            /// <summary>items：数组元素共享同一份子 schema，逐项递归校验。</summary>
            const JsonValue* itemsNode = schema.Find("items");
            if (itemsNode != nullptr && itemsNode->IsObject())
            {
                const JsonValue::ArrayStorage& elements = value.Items();
                for (SizeType i = 0; i < elements.Count(); ++i)
                {
                    const ValidationResult itemResult = Validate(*itemsNode, elements[i]);
                    if (!itemResult.Valid)
                    {
                        return itemResult;
                    }
                }
            }

            ValidationResult result;
            result.Valid = true;
            return result;
        }

        /// <summary>判断 value 是否匹配给定的 JSON Schema 类型名。</summary>
        /// <param name="value">待判断的 JSON 值。</param>
        /// <param name="typeName">string / integer / number / boolean / array / object。</param>
        /// <returns>匹配返回 true；未知类型名返回 false。</returns>
        /// <remarks>
        /// integer 要求值为数字且以整数位型保存（拒绝浮点，例如 JsonValue(1.5)）；
        /// number 同时接受整数与浮点。
        /// </remarks>
        [[nodiscard]] static bool IsType(const Serialization::JsonValue& value,
                                         StringView typeName) noexcept
        {
            if (typeName.Equals("string"))  { return value.IsString(); }
            if (typeName.Equals("integer")) { return value.IsNumber() && value.IsIntegerValue(); }
            if (typeName.Equals("number"))  { return value.IsNumber(); }
            if (typeName.Equals("boolean")) { return value.IsBoolean(); }
            if (typeName.Equals("array"))   { return value.IsArray(); }
            if (typeName.Equals("object"))  { return value.IsObject(); }
            return false;
        }

    private:
        /// <summary>构造一个失败结果，Error 为给定消息。</summary>
        /// <param name="message">首个错误描述。</param>
        /// <returns>Valid=false 的结果。</returns>
        [[nodiscard]] static ValidationResult Failed(const String& message)
        {
            ValidationResult result;
            result.Error = message;
            return result;
        }

        /// <summary>enum 取值相等比较：字符串 / 整数 / 数字 / 布尔 / null 按值比较。</summary>
        /// <param name="left">第一个值。</param>
        /// <param name="right">第二个值。</param>
        /// <returns>相等返回 true；类型不可比时返回 false。</returns>
        [[nodiscard]] static bool ValuesEqual(const Serialization::JsonValue& left,
                                              const Serialization::JsonValue& right) noexcept
        {
            if (left.IsString() && right.IsString())
            {
                return left.StringValue() == right.StringValue();
            }
            if (left.IsNumber() && right.IsNumber())
            {
                if (left.IsIntegerValue() && right.IsIntegerValue())
                {
                    return left.AsInteger() == right.AsInteger();
                }
                return left.AsNumber() == right.AsNumber();
            }
            if (left.IsBoolean() && right.IsBoolean())
            {
                return left.AsBoolean() == right.AsBoolean();
            }
            if (left.IsNull() && right.IsNull())
            {
                return true;
            }
            return false;
        }
    };
}
