#pragma once

// ============================================================================
//  ASL/Serialization/JsonSerializer.h
//  反射 <-> JSON 的桥
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 序列化方向没有反射负担：逐个字段按 FieldKind 取指针、装箱成 JsonValue；
//     嵌套的已登记类型通过 FieldInfo::NestedType() 递归下去。
//  2. 反序列化方向按"字段名"匹配 JSON 成员，缺失的成员保持对象原值，
//     这样配置文件只写需要覆盖的字段即可。
//  3. 支持的类型：bool、各类整型、float / double、String，以及任何
//     用 ASL_REFLECT_* 登记过的嵌套结构体。未登记的类型如果直接调用
//     ToJson 会退化为 null 并保持可读文本形式的输出（见 ToJsonText）。
// ============================================================================

#include "../Reflection/Reflection.h"
#include "Json.h"
#include "JsonConverter.h"

#include <cstring>
#include <type_traits>

namespace ASL::Serialization
{
    namespace Implementation
    {
        /// <summary>把一个字段的值装箱成 JsonValue</summary>
        /// <param name="field">其类型与用途由方法签名决定。</param>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline JsonValue PackField(const Reflection::FieldInfo& field, const void* pointer)
        {
            using Reflection::FieldKind;
            switch (field.Kind())
            {
            case FieldKind::Boolean:
            {
                bool value = false;
                std::memcpy(&value, pointer, sizeof(value));
                return JsonValue(value);
            }
            case FieldKind::SignedInteger:
            {
                Int64 value = 0;
                std::memcpy(&value, pointer,
                            field.SizeInBytes() < sizeof(value) ? field.SizeInBytes() : sizeof(value));
                return JsonValue(value);
            }
            case FieldKind::UnsignedInteger:
            {
                UInt64 value = 0;
                std::memcpy(&value, pointer,
                            field.SizeInBytes() < sizeof(value) ? field.SizeInBytes() : sizeof(value));
                return JsonValue(value);
            }
            case FieldKind::SinglePrecision:
            {
                float value = 0.0f;
                std::memcpy(&value, pointer, sizeof(value));
                return JsonValue(static_cast<double>(value));
            }
            case FieldKind::DoublePrecision:
            {
                double value = 0.0;
                std::memcpy(&value, pointer, sizeof(value));
                return JsonValue(value);
            }
            case FieldKind::Text:
            {
                const String* text = static_cast<const String*>(pointer);
                return JsonValue(*text);
            }
            case FieldKind::Opaque:
            default:
                // 不透明字段：若登记时挂了 FieldCodec，就编码成字符串或 JSON 片段
                if (field.HasTextCodec())
                {
                    String encoded = field.EncodeText(pointer);
                    if (field.EncodesJsonText())
                    {
                        JsonValue parsed;
                        if (JsonValue::TryParse(encoded, parsed))
                        {
                            return parsed;
                        }
                        return JsonValue();
                    }
                    return JsonValue(encoded);
                }
                return JsonValue();
            }
        }

        /// <summary>把 JsonValue 写回字段；类型不匹配时保持原值并返回 false</summary>
        /// <param name="field">其类型与用途由方法签名决定。</param>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline bool UnpackField(const Reflection::FieldInfo& field, void* pointer, const JsonValue& value)
        {
            using Reflection::FieldKind;
            switch (field.Kind())
            {
            case FieldKind::Boolean:
            {
                if (!value.IsBoolean())
                {
                    return false;
                }
                bool boolean = value.AsBoolean();
                std::memcpy(pointer, &boolean, sizeof(boolean));
                return true;
            }
            case FieldKind::SignedInteger:
            {
                if (!value.IsNumber())
                {
                    return false;
                }
                Int64 number = value.AsInteger();
                switch (field.SizeInBytes())
                {
                case 1: { Int8 narrowed = static_cast<Int8>(number); std::memcpy(pointer, &narrowed, 1); return true; }
                case 2: { Int16 narrowed = static_cast<Int16>(number); std::memcpy(pointer, &narrowed, 2); return true; }
                case 4: { Int32 narrowed = static_cast<Int32>(number); std::memcpy(pointer, &narrowed, 4); return true; }
                default: std::memcpy(pointer, &number, sizeof(number)); return true;
                }
            }
            case FieldKind::UnsignedInteger:
            {
                if (!value.IsNumber())
                {
                    return false;
                }
                UInt64 number = value.AsUnsignedInteger();
                switch (field.SizeInBytes())
                {
                case 1: { UInt8 narrowed = static_cast<UInt8>(number); std::memcpy(pointer, &narrowed, 1); return true; }
                case 2: { UInt16 narrowed = static_cast<UInt16>(number); std::memcpy(pointer, &narrowed, 2); return true; }
                case 4: { UInt32 narrowed = static_cast<UInt32>(number); std::memcpy(pointer, &narrowed, 4); return true; }
                default: std::memcpy(pointer, &number, sizeof(number)); return true;
                }
            }
            case FieldKind::SinglePrecision:
            {
                if (!value.IsNumber())
                {
                    return false;
                }
                float number = static_cast<float>(value.AsNumber());
                std::memcpy(pointer, &number, sizeof(number));
                return true;
            }
            case FieldKind::DoublePrecision:
            {
                if (!value.IsNumber())
                {
                    return false;
                }
                double number = value.AsNumber();
                std::memcpy(pointer, &number, sizeof(number));
                return true;
            }
            case FieldKind::Text:
            {
                if (!value.IsString())
                {
                    return false;
                }
                String* text = static_cast<String*>(pointer);
                *text = value.StringValue();
                return true;
            }
            case FieldKind::Opaque:
            default:
                if (field.HasTextCodec())
                {
                    if (field.EncodesJsonText())
                    {
                        String encoded = value.ToText(false);
                        return field.DecodeText(encoded.CStr(), encoded.Length(), pointer);
                    }
                    if (!value.IsString())
                    {
                        return false;
                    }
                    const String& text = value.StringValue();
                    return field.DecodeText(text.CStr(), text.Length(), pointer);
                }
                return false;
            }
        }

        /// <summary>结构体 -&gt; JSON 对象（递归）</summary>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <param name="info">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline JsonValue PackObject(const void* instance, const Reflection::TypeInfo& info)
        {
            JsonValue result = JsonValue::MakeObject();
            const Collections::List<Reflection::FieldInfo>& fields = info.Fields();
            for (SizeType i = 0; i < fields.Count(); ++i)
            {
                const Reflection::FieldInfo& field = fields[i];
                const void* pointer = field.Pointer(instance);
                if (pointer == nullptr)
                {
                    continue;
                }

                const Reflection::TypeInfo* nested = field.NestedType();
                if (nested != nullptr)
                {
                    result.Set(field.Name(), PackObject(pointer, *nested));
                    continue;
                }

                JsonValue packed = PackField(field, pointer);
                if (!packed.IsNull())
                {
                    result.Set(field.Name(), packed);
                }
            }
            return result;
        }

        /// <summary>JSON 对象 -&gt; 结构体（递归），按字段名匹配</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="instance">其类型与用途由方法签名决定。</param>
        /// <param name="info">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline bool UnpackObject(const JsonValue& json, void* instance, const Reflection::TypeInfo& info)
        {
            if (!json.IsObject())
            {
                return false;
            }
            const Collections::List<Reflection::FieldInfo>& fields = info.Fields();
            for (SizeType i = 0; i < fields.Count(); ++i)
            {
                const Reflection::FieldInfo& field = fields[i];
                const JsonValue* member = json.Find(field.Name());
                if (member == nullptr)
                {
                    continue;   // 缺省字段保持原值
                }

                void* pointer = field.Pointer(instance);
                if (pointer == nullptr)
                {
                    continue;
                }

                const Reflection::TypeInfo* nested = field.NestedType();
                if (nested != nullptr)
                {
                    UnpackObject(*member, pointer, *nested);
                    continue;
                }
                UnpackField(field, pointer, *member);
            }
            return true;
        }
    }  // namespace Implementation

    template <typename T>
    /// <summary>
    /// 任意类型 -&gt; JsonValue
    ///   * 标量与 String 直接装箱
    ///   * 已登记的结构体按字段递归
    ///   * 其它类型（未登记）返回 null
    /// </summary>
    /// <param name="object">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline JsonValue ToJson(const T& object)
    {
        using Plain = RemoveCvRef<T>;
        if constexpr (std::is_same_v<Plain, bool>)
        {
            return JsonValue(object);
        }
        else if constexpr (std::is_same_v<Plain, String>)
        {
            return JsonValue(object);
        }
        else if constexpr (std::is_integral_v<Plain>)
        {
            if constexpr (std::is_unsigned_v<Plain>)
            {
                return JsonValue(static_cast<UInt64>(object));
            }
            else
            {
                return JsonValue(static_cast<Int64>(object));
            }
        }
        else if constexpr (std::is_floating_point_v<Plain>)
        {
            return JsonValue(static_cast<double>(object));
        }
        else if constexpr (JsonConverter<Plain>::IsDefined)
        {
            // 容器、时间、Guid 等：交给类型级转换器
            return JsonConverter<Plain>::ToJson(object);
        }
        else
        {
            const Reflection::TypeInfo& info = Reflection::TypeRegistry::TypeOf<Plain>();
            if (info.Fields().Count() == 0)
            {
                return JsonValue();
            }
            return Implementation::PackObject(static_cast<const void*>(&object), info);
        }
    }

    template <typename T>
    /// <summary>JsonValue -&gt; 任意类型；失败返回 false（对象保持原值）</summary>
    /// <param name="json">其类型与用途由方法签名决定。</param>
    /// <param name="object">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline bool FromJson(const JsonValue& json, T& object)
    {
        using Plain = RemoveCvRef<T>;
        if constexpr (std::is_same_v<Plain, bool>)
        {
            if (!json.IsBoolean())
            {
                return false;
            }
            object = json.AsBoolean();
            return true;
        }
        else if constexpr (std::is_same_v<Plain, String>)
        {
            if (!json.IsString())
            {
                return false;
            }
            object = json.StringValue();
            return true;
        }
        else if constexpr (std::is_integral_v<Plain>)
        {
            if (!json.IsNumber())
            {
                return false;
            }
            object = static_cast<Plain>(json.AsInteger());
            return true;
        }
        else if constexpr (std::is_floating_point_v<Plain>)
        {
            if (!json.IsNumber())
            {
                return false;
            }
            object = static_cast<Plain>(json.AsNumber());
            return true;
        }
        else if constexpr (JsonConverter<Plain>::IsDefined)
        {
            return JsonConverter<Plain>::FromJson(json, object);
        }
        else
        {
            const Reflection::TypeInfo& info = Reflection::TypeRegistry::TypeOf<Plain>();
            if (info.Fields().Count() == 0)
            {
                return false;
            }
            return Implementation::UnpackObject(json, static_cast<void*>(&object), info);
        }
    }

    template <typename T>
    /// <summary>结构体 -&gt; JSON 文本</summary>
    /// <param name="object">其类型与用途由方法签名决定。</param>
    /// <param name="pretty">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline String ToJsonText(const T& object, bool pretty = false)
    {
        return ToJson(object).ToText(pretty);
    }

}  // namespace ASL::Serialization
