#pragma once

// ============================================================================
//  ASL/Dynamic/VariantJson.h
//  Variant 与 DynamicValue(JsonValue) / JSON 文本的标量互转
//
//  映射规则
//  --------------------------------------------------------------------------
//  | Variant  | JSON              |
//  |----------|-------------------|
//  | Empty    | null              |
//  | Integer  | 整数              |
//  | Real     | 浮点数            |
//  | Boolean  | true / false      |
//  | Text/View| 字符串            |
//  | Pointer  | null（不落盘）    |
//
//  反向转换中数组/对象没有对应的 Variant 形态：ToJson 容器视为 null，
//  TryFromJson 返回 false 并保持输出不变；FromJsonText 解析到容器时报错。
// ============================================================================

#include "Variant.h"
#include "../Serialization/Json.h"

namespace ASL::Dynamic
{
    /// <summary>Variant 与 JSON 值/文本之间的标量转换工具。</summary>
    class VariantJson final
    {
    public:
        /// <summary>把 Variant 转为 JSON 值（Pointer 与 Empty 均为 null）。</summary>
        /// <param name="value">输入变体。</param>
        /// <returns>对应的 JSON 标量值。</returns>
        [[nodiscard]] static Serialization::JsonValue ToJson(const Variant& value)
        {
            switch (value.Kind())
            {
            case VariantKind::Integer:
                return Serialization::JsonValue(value.AsInt64());
            case VariantKind::Real:
                return Serialization::JsonValue(static_cast<double>(value.AsDouble()));
            case VariantKind::Boolean:
                return Serialization::JsonValue(value.AsBool());
            case VariantKind::Text:
            case VariantKind::View:
                return Serialization::JsonValue(String(value.AsView()));
            case VariantKind::Pointer:
            case VariantKind::Empty:
            default:
                return Serialization::JsonValue();
            }
        }

        /// <summary>尝试把 JSON 标量值转为 Variant。</summary>
        /// <param name="value">输入 JSON 值。</param>
        /// <param name="output">输出：转换结果；失败时保持不变。</param>
        /// <returns>输入为标量（null/布尔/数字/字符串）时返回 true。</returns>
        [[nodiscard]] static bool TryFromJson(const Serialization::JsonValue& value,
                                              Variant& output)
        {
            if (value.IsNull())
            {
                output = Variant();
                return true;
            }
            if (value.IsBoolean())
            {
                output = Variant(value.AsBoolean());
                return true;
            }
            if (value.IsNumber())
            {
                if (value.IsIntegerValue())
                {
                    output = Variant(value.AsInteger());
                }
                else
                {
                    output = Variant(static_cast<Float64>(value.AsNumber()));
                }
                return true;
            }
            if (value.IsString())
            {
                output = Variant(value.AsString());
                return true;
            }
            return false;
        }

        /// <summary>把 JSON 值转为 Variant；容器与未知类型返回 Empty。</summary>
        /// <param name="value">输入 JSON 值。</param>
        /// <returns>转换结果（失败返回空 Variant）。</returns>
        [[nodiscard]] static Variant FromJson(const Serialization::JsonValue& value)
        {
            Variant output;
            (void)TryFromJson(value, output);
            return output;
        }

        /// <summary>把 Variant 序列化为 JSON 标量文本。</summary>
        /// <param name="value">输入变体。</param>
        /// <returns>JSON 文本（字符串带引号与转义，Pointer/Empty 为 "null"）。</returns>
        [[nodiscard]] static String ToJsonText(const Variant& value)
        {
            return ToJson(value).ToText(false);
        }

        /// <summary>解析 JSON 标量文本为 Variant。</summary>
        /// <param name="text">JSON 文本。</param>
        /// <param name="output">输出：解析结果；失败时保持不变。</param>
        /// <param name="error">可选错误消息输出。</param>
        /// <returns>解析到标量并转换成功返回 true。</returns>
        [[nodiscard]] static bool FromJsonText(StringView text, Variant& output,
                                               String* error = nullptr)
        {
            if (error != nullptr) { error->Clear(); }
            Serialization::JsonValue parsed;
            String parseError;
            if (!Serialization::JsonValue::TryParse(String(text), parsed, &parseError))
            {
                if (error != nullptr)
                {
                    *error = parseError.IsEmpty() ? String("invalid json") : parseError;
                }
                return false;
            }
            Variant converted;
            if (!TryFromJson(parsed, converted))
            {
                if (error != nullptr) { *error = String("json container is not a variant scalar"); }
                return false;
            }
            output = std::move(converted);
            return true;
        }

        /// <summary>尝试读取整数（仅 Integer 类型）。</summary>
        /// <param name="value">输入变体。</param>
        /// <param name="output">输出：整数值；失败时不变。</param>
        /// <returns>类型为 Integer 时返回 true。</returns>
        [[nodiscard]] static bool TryGetInt64(const Variant& value, Int64& output) noexcept
        {
            if (value.Kind() != VariantKind::Integer) { return false; }
            output = value.AsInt64();
            return true;
        }

        /// <summary>尝试读取浮点数（Integer 与 Real 均可）。</summary>
        /// <param name="value">输入变体。</param>
        /// <param name="output">输出：浮点值；失败时不变。</param>
        /// <returns>类型为 Integer 或 Real 时返回 true。</returns>
        [[nodiscard]] static bool TryGetDouble(const Variant& value, Float64& output) noexcept
        {
            if (value.Kind() == VariantKind::Real)
            {
                output = value.AsDouble();
                return true;
            }
            if (value.Kind() == VariantKind::Integer)
            {
                output = static_cast<Float64>(value.AsInt64());
                return true;
            }
            return false;
        }
    };
}  // namespace ASL::Dynamic
