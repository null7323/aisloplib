#pragma once

// ============================================================================
//  ASL/Serialization/JsonConverter.h
//  JSON 转换器：让"任意类型"都能参与序列化
//
//  两个层次
//  --------------------------------------------------------------------------
//  1. JsonConverter<T> —— 类型级转换器，把整个值映射成任意 JSON 结构
//       （标量、数组、对象都可以）。库里为常用容器提供了泛型特化：
//         List<T> / LinkedList<T> / Dictionary<String,T> / Optional<T>
//       用户类型只要特化模板即可接入，无需改反射。
//
//  2. FieldCodec<T> —— 字段级编解码器（定义在 Reflection 里），
//       把"不透明成员"映射成一段文本。适合 DateTime / Guid / TimeSpan
//       这类"值语义但 JSON 里通常写成字符串"的类型。
//       本文件为它们提供了开箱即用的特化。
//
//  为什么要分两层
//  --------------------------------------------------------------------------
//  反射保存字段时只有"地址 + 大小 + 类别"，无法在类型擦除后调用模板。
//  因此字段级必须退化成"函数指针 + 字符串"这一最小接口；而类型级仍然
//  保留完整的模板信息，可以生成数组 / 对象等结构化 JSON。
// ============================================================================

#include "../Collections/Dictionary.h"
#include "../Collections/LinkedList.h"
#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Reflection/Reflection.h"
#include "../Runtime/Guid.h"
#include "../String.h"
#include "../Time/DateTime.h"
#include "../Time/TimeSpan.h"
#include "Json.h"

namespace ASL::Serialization
{
    // 递归声明：容器的转换器要调用元素类型的转换器
    template <typename T>
    /// <summary>执行 <c>ToJson</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="object">其类型与用途由方法签名决定。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] JsonValue ToJson(const T& object);

    template <typename T>
    /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
    /// <param name="json">其类型与用途由方法签名决定。</param>
    /// <param name="object">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] bool FromJson(const JsonValue& json, T& object);

    // ========================================================================
    //  JsonConverter<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>JsonConverter</c>：职责与用法见下列公开成员。</summary>
    struct JsonConverter
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = false;
    };

    /// <summary>JsonValue 自身：直接透传</summary>
    template <>
    struct JsonConverter<JsonValue>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;

        /// <summary>提供 <c>ToJson</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static JsonValue ToJson(const JsonValue& value)
        {
            return value;
        }

        /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromJson(const JsonValue& json, JsonValue& value)
        {
            value = json;
            return true;
        }
    };

    /// <summary>日期时间：ISO 8601 文本</summary>
    template <>
    struct JsonConverter<Time::DateTime>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;

        /// <summary>提供 <c>ToJson</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static JsonValue ToJson(const Time::DateTime& value)
        {
            return JsonValue(value.ToString());
        }

        /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromJson(const JsonValue& json, Time::DateTime& value)
        {
            if (!json.IsString())
            {
                return false;
            }
            Time::DateTime parsed;
            if (!Time::DateTime::TryParse(json.StringValue().CStr(), parsed))
            {
                return false;
            }
            value = parsed;
            return true;
        }
    };

    /// <summary>时间间隔：".NET 风格" 文本（[-][d.]hh:mm:ss[.fffffff]）</summary>
    template <>
    struct JsonConverter<Time::TimeSpan>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;

        /// <summary>提供 <c>ToJson</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static JsonValue ToJson(const Time::TimeSpan& value)
        {
            return JsonValue(value.ToString());
        }

        /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromJson(const JsonValue& json, Time::TimeSpan& value);
    };

    /// <summary>GUID：标准 "D" 格式文本</summary>
    template <>
    struct JsonConverter<Runtime::Guid>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;

        /// <summary>提供 <c>ToJson</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static JsonValue ToJson(const Runtime::Guid& value)
        {
            return JsonValue(value.ToString());
        }

        /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromJson(const JsonValue& json, Runtime::Guid& value)
        {
            if (!json.IsString())
            {
                return false;
            }
            Runtime::Guid parsed;
            if (!Runtime::Guid::TryParse(json.StringValue(), parsed))
            {
                return false;
            }
            value = parsed;
            return true;
        }
    };

    /// <summary>顺序容器：JSON 数组</summary>
    template <typename T>
    struct JsonConverter<Collections::List<T>>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;

        /// <summary>提供 <c>ToJson</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static JsonValue ToJson(const Collections::List<T>& value)
        {
            JsonValue array = JsonValue::MakeArray();
            for (SizeType i = 0; i < value.Count(); ++i)
            {
                array.Add(ASL::Serialization::ToJson(value[i]));
            }
            return array;
        }

        /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromJson(const JsonValue& json, Collections::List<T>& value)
        {
            if (!json.IsArray())
            {
                return false;
            }
            value.Clear();
            const auto& items = json.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                T element{};
                if (!ASL::Serialization::FromJson(items[i], element))
                {
                    return false;
                }
                value.PushBack(std::move(element));
            }
            return true;
        }
    };

    template <typename T>
    /// <summary>类型 <c>JsonConverter</c>：职责与用法见下列公开成员。</summary>
    struct JsonConverter<Collections::LinkedList<T>>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;

        /// <summary>提供 <c>ToJson</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static JsonValue ToJson(const Collections::LinkedList<T>& value)
        {
            JsonValue array = JsonValue::MakeArray();
            for (auto iterator = value.Begin(); iterator != value.End(); ++iterator)
            {
                array.Add(ASL::Serialization::ToJson(*iterator));
            }
            return array;
        }

        /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromJson(const JsonValue& json, Collections::LinkedList<T>& value)
        {
            if (!json.IsArray())
            {
                return false;
            }
            value.Clear();
            const auto& items = json.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                T element{};
                if (!ASL::Serialization::FromJson(items[i], element))
                {
                    return false;
                }
                value.PushBack(std::move(element));
            }
            return true;
        }
    };

    /// <summary>字符串键字典：JSON 对象</summary>
    template <typename T>
    struct JsonConverter<Collections::Dictionary<String, T>>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;

        /// <summary>提供 <c>ToJson</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static JsonValue ToJson(const Collections::Dictionary<String, T>& value)
        {
            JsonValue object = JsonValue::MakeObject();
            for (auto iterator = value.Begin(); iterator != value.End(); ++iterator)
            {
                object.Set(iterator->First, ASL::Serialization::ToJson(iterator->Second));
            }
            return object;
        }

        /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromJson(const JsonValue& json, Collections::Dictionary<String, T>& value)
        {
            if (!json.IsObject())
            {
                return false;
            }
            value.Clear();
            const auto& members = json.Members();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                T element{};
                if (!ASL::Serialization::FromJson(members[i].Second, element))
                {
                    return false;
                }
                value.InsertOrAssign(members[i].First, std::move(element));
            }
            return true;
        }
    };

    /// <summary>可空值：Null 或实际值</summary>
    template <typename T>
    struct JsonConverter<Optional<T>>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;

        /// <summary>提供 <c>ToJson</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static JsonValue ToJson(const Optional<T>& value)
        {
            if (!value.HasValue())
            {
                return JsonValue();
            }
            return ASL::Serialization::ToJson(value.Value());
        }

        /// <summary>从输入构造或解析出 <c>FromJson</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="json">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool FromJson(const JsonValue& json, Optional<T>& value)
        {
            if (json.IsNull())
            {
                value.Reset();
                return true;
            }
            T element{};
            if (!ASL::Serialization::FromJson(json, element))
            {
                return false;
            }
            value = element;
            return true;
        }
    };

    // ========================================================================
    //  文本辅助
    // ========================================================================
    namespace Implementation
    {
        /// <summary>解析 TimeSpan 文本：[-][d.]hh:mm:ss[.fffffff]</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline bool TryParseTimeSpan(const String& text, Time::TimeSpan& value)
        {
            SizeType index = 0;
            bool negative = false;
            if (index < text.Length() && (text[index] == '-' || text[index] == '+'))
            {
                negative = text[index] == '-';
                ++index;
            }

            Int64 days = 0;
            Int64 hours = 0;
            Int64 minutes = 0;
            Int64 seconds = 0;
            Int64 fraction = 0;

            auto readNumber = [&text, &index](Int64& target, int maxDigits) -> bool
            {
                int digits = 0;
                target = 0;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9' && digits < maxDigits)
                {
                    target = target * 10 + (text[index] - '0');
                    ++index;
                    ++digits;
                }
                return digits > 0;
            };

            // 先读第一段；若后面不是 ':'，说明它是天数
            Int64 first = 0;
            if (!readNumber(first, 8))
            {
                return false;
            }
            if (index < text.Length() && text[index] == '.')
            {
                // "d.hh:..."：第一段是天数
                ++index;
                days = first;
                if (!readNumber(hours, 2) || index >= text.Length() || text[index] != ':')
                {
                    return false;
                }
                ++index;
            }
            else
            {
                hours = first;
                if (index >= text.Length() || text[index] != ':')
                {
                    return false;
                }
                ++index;
            }

            if (!readNumber(minutes, 2))
            {
                return false;
            }
            if (index < text.Length() && text[index] == ':')
            {
                ++index;
                if (!readNumber(seconds, 2))
                {
                    return false;
                }
            }

            if (index < text.Length() && text[index] == '.')
            {
                ++index;
                int digits = 0;
                while (index < text.Length() && text[index] >= '0' && text[index] <= '9' && digits < 7)
                {
                    fraction = fraction * 10 + (text[index] - '0');
                    ++index;
                    ++digits;
                }
                if (digits == 0)
                {
                    return false;
                }
                while (digits < 7)
                {
                    fraction *= 10;
                    ++digits;
                }
            }

            if (index != text.Length())
            {
                return false;
            }
            if (hours > 23 || minutes > 59 || seconds > 59)
            {
                return false;
            }

            Int64 ticks = ((days * 24 + hours) * 3600 + minutes * 60 + seconds) * 10000000 + fraction;
            value = Time::TimeSpan::FromTicks(negative ? -ticks : ticks);
            return true;
        }
    }  // namespace Implementation

    /// <summary>函数 <c>FromJson</c>：按参数完成对应操作。</summary>
    /// <param name="json">输入参数 <c>json</c>。</param>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool JsonConverter<Time::TimeSpan>::FromJson(const JsonValue& json, Time::TimeSpan& value)
    {
        if (!json.IsString())
        {
            return false;
        }
        Time::TimeSpan parsed;
        if (!Implementation::TryParseTimeSpan(json.StringValue(), parsed))
        {
            return false;
        }
        value = parsed;
        return true;
    }
}  // namespace ASL::Serialization

// ============================================================================
//  FieldCodec 特化：让这些类型可以作为结构体字段被文本化
// ============================================================================
namespace ASL::Reflection
{
    template <>
    /// <summary>类型 <c>FieldCodec</c>：职责与用法见下列公开成员。</summary>
    struct FieldCodec<Time::DateTime>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;
        /// <summary>保存 <c>IsJson</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsJson = false;

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const Time::DateTime& value)
        {
            return value.ToString();
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const String& text, Time::DateTime& value)
        {
            Time::DateTime parsed;
            if (!Time::DateTime::TryParse(text.CStr(), parsed))
            {
                return false;
            }
            value = parsed;
            return true;
        }
    };

    template <>
    /// <summary>类型 <c>FieldCodec</c>：职责与用法见下列公开成员。</summary>
    struct FieldCodec<Time::TimeSpan>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;
        /// <summary>保存 <c>IsJson</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsJson = false;

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const Time::TimeSpan& value)
        {
            return value.ToString();
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const String& text, Time::TimeSpan& value)
        {
            return Serialization::Implementation::TryParseTimeSpan(text, value);
        }
    };

    template <>
    /// <summary>类型 <c>FieldCodec</c>：职责与用法见下列公开成员。</summary>
    struct FieldCodec<Runtime::Guid>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;
        /// <summary>保存 <c>IsJson</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsJson = false;

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const Runtime::Guid& value)
        {
            return value.ToString();
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const String& text, Runtime::Guid& value)
        {
            Runtime::Guid parsed;
            if (!Runtime::Guid::TryParse(text, parsed))
            {
                return false;
            }
            value = parsed;
            return true;
        }
    };
}  // namespace ASL::Reflection

// ============================================================================
//  容器类型的字段级编解码：让 List / Dictionary / Optional 可以作为结构体字段
//
//  实现方式：先转换成 JSON 片段文本，再由序列化层解析回 JsonValue。
//  多了一次"文本 → JSON"的往返，但换来的是反射层无需知道 JsonValue 类型，
//  依赖方向保持干净（Reflection 不依赖 Serialization）。
// ============================================================================
namespace ASL::Reflection
{
    template <typename T>
    /// <summary>类型 <c>FieldCodec</c>：职责与用法见下列公开成员。</summary>
    struct FieldCodec<Collections::List<T>>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;
        /// <summary>保存 <c>IsJson</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsJson = true;

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const Collections::List<T>& value)
        {
            return Serialization::JsonConverter<Collections::List<T>>::ToJson(value).ToText(false);
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const String& text, Collections::List<T>& value)
        {
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(text, parsed))
            {
                return false;
            }
            return Serialization::JsonConverter<Collections::List<T>>::FromJson(parsed, value);
        }
    };

    template <typename T>
    /// <summary>类型 <c>FieldCodec</c>：职责与用法见下列公开成员。</summary>
    struct FieldCodec<Collections::LinkedList<T>>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;
        /// <summary>保存 <c>IsJson</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsJson = true;

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const Collections::LinkedList<T>& value)
        {
            return Serialization::JsonConverter<Collections::LinkedList<T>>::ToJson(value).ToText(false);
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const String& text, Collections::LinkedList<T>& value)
        {
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(text, parsed))
            {
                return false;
            }
            return Serialization::JsonConverter<Collections::LinkedList<T>>::FromJson(parsed, value);
        }
    };

    template <typename T>
    /// <summary>类型 <c>FieldCodec</c>：职责与用法见下列公开成员。</summary>
    struct FieldCodec<Collections::Dictionary<String, T>>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;
        /// <summary>保存 <c>IsJson</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsJson = true;

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const Collections::Dictionary<String, T>& value)
        {
            return Serialization::JsonConverter<Collections::Dictionary<String, T>>::ToJson(value).ToText(false);
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const String& text, Collections::Dictionary<String, T>& value)
        {
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(text, parsed))
            {
                return false;
            }
            return Serialization::JsonConverter<Collections::Dictionary<String, T>>::FromJson(parsed, value);
        }
    };

    template <typename T>
    /// <summary>类型 <c>FieldCodec</c>：职责与用法见下列公开成员。</summary>
    struct FieldCodec<Optional<T>>
    {
        /// <summary>保存 <c>IsDefined</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsDefined = true;
        /// <summary>保存 <c>IsJson</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr bool IsJson = true;

        /// <summary>提供 <c>Encode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String Encode(const Optional<T>& value)
        {
            return Serialization::JsonConverter<Optional<T>>::ToJson(value).ToText(false);
        }

        /// <summary>提供 <c>Decode</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Decode(const String& text, Optional<T>& value)
        {
            Serialization::JsonValue parsed;
            if (!Serialization::JsonValue::TryParse(text, parsed))
            {
                return false;
            }
            return Serialization::JsonConverter<Optional<T>>::FromJson(parsed, value);
        }
    };
}  // namespace ASL::Reflection
