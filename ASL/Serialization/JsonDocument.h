#pragma once

// ============================================================================
//  ASL/Serialization/JsonDocument.h
//  JSON DOM、命名策略与序列化门面（对应 System.Text.Json）
//
//  提供
//  --------------------------------------------------------------------------
//    JsonValueKind        —— Undefined / Object / Array / String / Number /
//                            True / False / Null
//    JsonDocumentOptions  —— AllowTrailingCommas / AllowDuplicateProperties /
//                            CommentHandling / MaxDepth
//    JsonDocument         —— Parse / TryParse / RootElement
//    JsonElement          —— 只读视图：Kind / GetString / GetInt32 / 索引 /
//                            TryGetProperty / EnumerateArray / EnumerateObject
//    JsonNamingPolicy     —— CamelCase / SnakeCaseLower / SnakeCaseUpper /
//                            KebabCaseLower / KebabCaseUpper
//    JsonSerializerOptions—— 命名策略、缩进、重复属性（含 .NET 10 的 Strict 预设）
//    JsonSerializer       —— Serialize / TryDeserialize 门面
//
//  所有权
//  --------------------------------------------------------------------------
//  JsonDocument 以 unique_ptr 唯一持有解析结果（只可移动，不可复制），
//  JsonElement 只是指向它的只读视图；文档存活期间元素有效。
//  （不要保存 JsonElement 到文档销毁之后——这与 .NET 的 using 作用域约束一致。）
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "Json.h"
#include "JsonConverter.h"

#include <memory>
#include <string>

namespace ASL::Serialization
{
    // ========================================================================
    //  JsonValueKind
    // ========================================================================
    /// <summary>类型 <c>JsonValueKind</c>：职责与用法见下列公开成员。</summary>
    enum class JsonValueKind : UInt8
    {
        /// <summary>枚举值 <c>Undefined</c>。</summary>
        Undefined = 0,
        /// <summary>枚举值 <c>Object</c>。</summary>
        Object = 1,
        /// <summary>枚举值 <c>Array</c>。</summary>
        Array = 2,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 3,
        /// <summary>枚举值 <c>Number</c>。</summary>
        Number = 4,
        /// <summary>枚举值 <c>True</c>。</summary>
        True = 5,
        /// <summary>枚举值 <c>False</c>。</summary>
        False = 6,
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 7
    };

    /// <summary>类型 <c>JsonCommentHandling</c>：职责与用法见下列公开成员。</summary>
    enum class JsonCommentHandling : UInt8
    {
        /// <summary>枚举值 <c>Disallow</c>。</summary>
        Disallow = 0,
        /// <summary>枚举值 <c>Skip</c>。</summary>
        Skip = 1,
        /// <summary>枚举值 <c>Allow</c>。</summary>
        Allow = 2
    };

    // ========================================================================
    //  JsonDocumentOptions
    // ========================================================================
    /// <summary>类型 <c>JsonDocumentOptions</c>：职责与用法见下列公开成员。</summary>
    class JsonDocumentOptions
    {
    public:
        /// <summary>保存 <c>AllowTrailingCommas</c> 的状态；类型与取值范围见声明。</summary>
        bool AllowTrailingCommas;
        /// <summary>.NET 10：false 时重复属性直接抛错</summary>
        bool AllowDuplicateProperties;
        /// <summary>保存 <c>CommentHandling</c> 的状态；类型与取值范围见声明。</summary>
        JsonCommentHandling CommentHandling;
        /// <summary>保存 <c>MaxDepth</c> 的状态；类型与取值范围见声明。</summary>
        Int32 MaxDepth;

        /// <summary>提供 <c>JsonDocumentOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JsonDocumentOptions() noexcept
            : AllowTrailingCommas(false)
            , AllowDuplicateProperties(true)
            , CommentHandling(JsonCommentHandling::Disallow)
            , MaxDepth(64)
        {}
    };

    // ========================================================================
    //  JsonElement
    // ========================================================================
    struct JsonProperty;

    class JsonElement final
    {
    private:
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        const JsonValue* value;

        /// <summary>字段 <c>JsonDocument</c>：保存所属类型的状态。</summary>
        friend class JsonDocument;

        /// <summary>提供 <c>JsonElement</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit JsonElement(const JsonValue* source) noexcept
            : value(source)
        {}

    public:
        /// <summary>提供 <c>JsonElement</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JsonElement() noexcept
            : value(nullptr)
        {}

        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return value != nullptr;
        }

        /// <summary>提供 <c>ValueKind</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonValueKind ValueKind() const noexcept
        {
            if (value == nullptr)
            {
                return JsonValueKind::Undefined;
            }
            switch (value->Type())
            {
            case JsonType::Null: return JsonValueKind::Null;
            case JsonType::Boolean: return value->AsBoolean() ? JsonValueKind::True : JsonValueKind::False;
            case JsonType::Number: return JsonValueKind::Number;
            case JsonType::String: return JsonValueKind::String;
            case JsonType::Array: return JsonValueKind::Array;
            case JsonType::Object: return JsonValueKind::Object;
            default: return JsonValueKind::Undefined;
            }
        }

        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept { return ValueKind() == JsonValueKind::Null; }
        /// <summary>判断 <c>IsString</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsString() const noexcept { return ValueKind() == JsonValueKind::String; }
        /// <summary>判断 <c>IsNumber</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNumber() const noexcept { return ValueKind() == JsonValueKind::Number; }
        /// <summary>判断 <c>IsObject</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsObject() const noexcept { return ValueKind() == JsonValueKind::Object; }
        /// <summary>判断 <c>IsArray</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsArray() const noexcept { return ValueKind() == JsonValueKind::Array; }

        /// <summary>获取 <c>GetBoolean</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] bool GetBoolean() const noexcept
        {
            return value != nullptr && value->AsBoolean();
        }

        /// <summary>获取 <c>GetString</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetString() const
        {
            return value == nullptr ? String() : value->AsString();
        }

        /// <summary>获取 <c>GetInt64</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int64 GetInt64() const noexcept
        {
            return value == nullptr ? 0 : value->AsInteger();
        }

        /// <summary>获取 <c>GetInt32</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int32 GetInt32() const noexcept
        {
            return static_cast<Int32>(GetInt64());
        }

        /// <summary>获取 <c>GetUInt64</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] UInt64 GetUInt64() const noexcept
        {
            return value == nullptr ? 0 : value->AsUnsignedInteger();
        }

        /// <summary>获取 <c>GetDouble</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] double GetDouble() const noexcept
        {
            return value == nullptr ? 0.0 : value->AsNumber();
        }

        // --------------------------------------------------------------------
        // 数组
        // --------------------------------------------------------------------
        /// <summary>获取 <c>GetArrayLength</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetArrayLength() const noexcept
        {
            if (value == nullptr || !value->IsArray())
            {
                return 0;
            }
            return value->Count();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] JsonElement operator[](SizeType index) const
        {
            if (value == nullptr || !value->IsArray() || index >= value->Count())
            {
                return JsonElement();
            }
            return JsonElement(&(*value)[index]);
        }

        /// <summary>提供 <c>EnumerateArray</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<JsonElement> EnumerateArray() const
        {
            Collections::List<JsonElement> elements;
            if (value == nullptr || !value->IsArray())
            {
                return elements;
            }
            for (SizeType i = 0; i < value->Count(); ++i)
            {
                elements.PushBack(JsonElement(&(*value)[i]));
            }
            return elements;
        }

        // --------------------------------------------------------------------
        // 对象
        // --------------------------------------------------------------------
        /// <summary>尝试完成 <c>TryGetProperty</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetProperty(const String& name, JsonElement& result) const
        {
            if (value == nullptr || !value->IsObject())
            {
                return false;
            }
            // JsonValue::Find 接受 C 字符串；name 可能是切片，先复制成独立缓冲
            std::string key(name.Data(), name.Length());
            const JsonValue* found = value->Find(key.c_str());
            if (found == nullptr)
            {
                return false;
            }
            result = JsonElement(found);
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] JsonElement operator[](const String& name) const
        {
            JsonElement result;
            (void)TryGetProperty(name, result);
            return result;
        }

        /// <summary>尝试完成 <c>TryGetProperty</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetProperty(const char* name, JsonElement& result) const
        {
            return TryGetProperty(String(name), result);
        }

        /// <summary>提供 <c>EnumerateObject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Collections::List<JsonProperty> EnumerateObject() const;

        /// <summary>原始 JSON 文本（紧凑输出）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String GetRawText() const
        {
            return value == nullptr ? String("") : value->ToText(false);
        }

        /// <summary>拷贝成独立的 JsonValue（脱离文档生命周期）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonValue ToValue() const
        {
            return value == nullptr ? JsonValue() : *value;
        }

        /// <summary>提供 <c>Raw</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const JsonValue* Raw() const noexcept
        {
            return value;
        }
    };

    /// <summary>对象的成员：名称 + 值视图</summary>
    struct JsonProperty
    {
        /// <summary>保存 <c>Name</c> 的状态；类型与取值范围见声明。</summary>
        String Name;
        /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
        JsonElement Value;
    };

    /// <summary>函数 <c>EnumerateObject</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Collections::List<JsonProperty> JsonElement::EnumerateObject() const
    {
        Collections::List<JsonProperty> properties;
        if (value == nullptr || !value->IsObject())
        {
            return properties;
        }
        for (const JsonValue::Member& member : value->Members())
        {
            properties.PushBack(JsonProperty{ member.First, JsonElement(&member.Second) });
        }
        return properties;
    }

    // ========================================================================
    //  JsonDocument
    // ========================================================================
    /// <summary>类型 <c>JsonDocument</c>：职责与用法见下列公开成员。</summary>
    class JsonDocument final
    {
    private:
        /// <summary>保存 <c>root</c> 的状态；类型与取值范围见声明。</summary>
        std::unique_ptr<JsonValue> root;

        /// <summary>提供 <c>JsonDocument</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="parsed">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit JsonDocument(std::unique_ptr<JsonValue> parsed) noexcept
            : root(std::move(parsed))
        {}

    public:
        /// <summary>提供 <c>JsonDocument</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JsonDocument() noexcept = default;

        // 文档唯一持有解析结果：只可移动，不可复制（JsonElement 是它的只读视图）
        /// <summary>构造 <c>JsonDocument</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const JsonDocument&amp;</c>。</param>
        JsonDocument(const JsonDocument&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        JsonDocument& operator=(const JsonDocument&) = delete;
        /// <summary>构造 <c>JsonDocument</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>JsonDocument&amp;&amp;</c>。</param>
        JsonDocument(JsonDocument&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        JsonDocument& operator=(JsonDocument&&) noexcept = default;

        /// <summary>解析失败时抛出 JsonException（FormatException 的派生类）</summary>
        [[nodiscard]] static JsonDocument Parse(const String& text,
                                                const JsonDocumentOptions& options = JsonDocumentOptions())
        {
            JsonDocument document;
            String error;
            if (!TryParse(text, document, options, &error))
            {
                Runtime::ThrowHelper::Throw<Runtime::FormatException>(
                    String("Invalid JSON: ") + error);
            }
            return document;
        }

        /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="output">输入参数 <c>output</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <param name="errorMessage">输入参数 <c>errorMessage</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryParse(const String& text, JsonDocument& output,
                                           const JsonDocumentOptions& options = JsonDocumentOptions(),
                                           String* errorMessage = nullptr)
        {
            auto parsed = std::make_unique<JsonValue>();
            String error;
            if (!JsonValue::TryParse(text, *parsed, &error, options.AllowDuplicateProperties))
            {
                if (errorMessage != nullptr)
                {
                    *errorMessage = error;
                }
                return false;
            }
            if (errorMessage != nullptr)
            {
                *errorMessage = String();
            }
            output.root = std::move(parsed);
            return true;
        }

        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return root != nullptr;
        }

        /// <summary>提供 <c>RootElement</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonElement RootElement() const
        {
            return root == nullptr ? JsonElement() : JsonElement(root.get());
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() noexcept
        {
            root.reset();
        }
    };

    // ========================================================================
    //  JsonNamingPolicy
    // ========================================================================
    /// <summary>类型 <c>JsonNamingPolicy</c>：职责与用法见下列公开成员。</summary>
    class JsonNamingPolicy
    {
    public:
        /// <summary>提供 <c>~JsonNamingPolicy</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~JsonNamingPolicy() = default;

        /// <summary>提供 <c>ConvertName</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual String ConvertName(const String& name) const = 0;

        // --------------------------------------------------------------------
        // 内置策略（单例引用，可长期持有）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>CamelCase</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const JsonNamingPolicy& CamelCase();
        /// <summary>提供 <c>SnakeCaseLower</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const JsonNamingPolicy& SnakeCaseLower();
        /// <summary>提供 <c>SnakeCaseUpper</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const JsonNamingPolicy& SnakeCaseUpper();
        /// <summary>提供 <c>KebabCaseLower</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const JsonNamingPolicy& KebabCaseLower();
        /// <summary>提供 <c>KebabCaseUpper</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const JsonNamingPolicy& KebabCaseUpper();
    };

    namespace Implementation
    {
        /// <summary>把 PascalCase / camelCase 拆成词；分隔符由参数决定</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="separator">分隔符。</param>
        /// <param name="upper">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline String ConvertCase(const String& name, char separator, bool upper)
        {
            if (name.IsEmpty())
            {
                return name;
            }
            StringBuilder builder;
            const SizeType nameLength = name.Length();
            for (SizeType i = 0; i < nameLength; ++i)
            {
                char character = name[i];
                bool isUpper = character >= 'A' && character <= 'Z';
                bool previousIsLower = i > 0 && name[i - 1] >= 'a' && name[i - 1] <= 'z';
                // 缩写边界：HTTPServer → http_server（在最后一个大写字母前断开）
                bool nextIsLower = i + 1 < name.Length() && name[i + 1] >= 'a' && name[i + 1] <= 'z';
                if (i > 0 && isUpper && (previousIsLower || nextIsLower))
                {
                    builder.Append(separator);
                }
                char output = isUpper ? static_cast<char>(character - 'A' + 'a') : character;
                builder.Append(upper ? static_cast<char>(output - 'a' + 'A') : output);
            }
            return builder.ToStringMove();
        }
    }  // namespace Implementation

    /// <summary>函数 <c>CamelCase</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const JsonNamingPolicy& JsonNamingPolicy::CamelCase()
    {
        class Policy final : public JsonNamingPolicy
        {
        public:
            /// <summary>提供 <c>ConvertName</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="name">名称标识。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String ConvertName(const String& name) const override
            {
                if (name.IsEmpty() || name[0] < 'A' || name[0] > 'Z')
                {
                    return name;
                }
                StringBuilder builder;
                builder.Append(static_cast<char>(name[0] - 'A' + 'a'));
                for (SizeType i = 1; i < name.Length(); ++i)
                {
                    builder.Append(name[i]);
                }
                return builder.ToStringMove();
            }
        };
        static Policy policy;
        return policy;
    }

    /// <summary>函数 <c>SnakeCaseLower</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const JsonNamingPolicy& JsonNamingPolicy::SnakeCaseLower()
    {
        class Policy final : public JsonNamingPolicy
        {
        public:
            /// <summary>提供 <c>ConvertName</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="name">名称标识。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String ConvertName(const String& name) const override
            {
                return Implementation::ConvertCase(name, '_', false);
            }
        };
        static Policy policy;
        return policy;
    }

    /// <summary>函数 <c>SnakeCaseUpper</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const JsonNamingPolicy& JsonNamingPolicy::SnakeCaseUpper()
    {
        class Policy final : public JsonNamingPolicy
        {
        public:
            /// <summary>提供 <c>ConvertName</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="name">名称标识。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String ConvertName(const String& name) const override
            {
                return Implementation::ConvertCase(name, '_', true);
            }
        };
        static Policy policy;
        return policy;
    }

    /// <summary>函数 <c>KebabCaseLower</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const JsonNamingPolicy& JsonNamingPolicy::KebabCaseLower()
    {
        class Policy final : public JsonNamingPolicy
        {
        public:
            /// <summary>提供 <c>ConvertName</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="name">名称标识。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String ConvertName(const String& name) const override
            {
                return Implementation::ConvertCase(name, '-', false);
            }
        };
        static Policy policy;
        return policy;
    }

    /// <summary>函数 <c>KebabCaseUpper</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const JsonNamingPolicy& JsonNamingPolicy::KebabCaseUpper()
    {
        class Policy final : public JsonNamingPolicy
        {
        public:
            /// <summary>提供 <c>ConvertName</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="name">名称标识。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            [[nodiscard]] String ConvertName(const String& name) const override
            {
                return Implementation::ConvertCase(name, '-', true);
            }
        };
        static Policy policy;
        return policy;
    }

    // ========================================================================
    //  JsonSerializerOptions
    // ========================================================================
    /// <summary>类型 <c>JsonSerializerOptions</c>：职责与用法见下列公开成员。</summary>
    class JsonSerializerOptions
    {
    public:
        /// <summary>保存 <c>PropertyNamingPolicy</c> 的状态；类型与取值范围见声明。</summary>
        const JsonNamingPolicy* PropertyNamingPolicy;
        /// <summary>保存 <c>WriteIndented</c> 的状态；类型与取值范围见声明。</summary>
        bool WriteIndented;
        /// <summary>保存 <c>AllowDuplicateProperties</c> 的状态；类型与取值范围见声明。</summary>
        bool AllowDuplicateProperties;

        /// <summary>提供 <c>JsonSerializerOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JsonSerializerOptions() noexcept
            : PropertyNamingPolicy(nullptr)
            , WriteIndented(false)
            , AllowDuplicateProperties(true)
        {}

        /// <summary>.NET 10 的 Strict 预设：重复属性视为错误</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonSerializerOptions Strict() noexcept
        {
            JsonSerializerOptions options;
            options.AllowDuplicateProperties = false;
            return options;
        }
    };

    // ========================================================================
    //  JsonSerializer
    // ========================================================================
    /// <summary>类型 <c>JsonSerializer</c>：职责与用法见下列公开成员。</summary>
    class JsonSerializer final
    {
    private:
        /// <summary>提供 <c>ApplyNaming</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="policy">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ApplyNaming(JsonValue& value, const JsonNamingPolicy& policy)
        {
            if (value.IsObject())
            {
                JsonValue renamed = JsonValue::MakeObject();
                for (const JsonValue::Member& member : value.Members())
                {
                    JsonValue child = member.Second;
                    ApplyNaming(child, policy);
                    renamed.Set(policy.ConvertName(member.First), child);
                }
                value = std::move(renamed);
            }
            else if (value.IsArray())
            {
                for (SizeType i = 0; i < value.Count(); ++i)
                {
                    ApplyNaming(value[i], policy);
                }
            }
        }

    public:
        template <typename T>
        /// <summary>函数 <c>Serialize</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static String Serialize(const T& value,
                                              const JsonSerializerOptions& options = JsonSerializerOptions())
        {
            JsonValue json = Serialization::ToJson(value);
            if (options.PropertyNamingPolicy != nullptr)
            {
                ApplyNaming(json, *options.PropertyNamingPolicy);
            }
            return json.ToText(options.WriteIndented);
        }

        template <typename T>
        /// <summary>函数 <c>TryDeserialize</c>：按参数完成对应操作。</summary>
        /// <param name="text">输入参数 <c>text</c>。</param>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <param name="errorMessage">输入参数 <c>errorMessage</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static bool TryDeserialize(const String& text, T& value,
                                                 const JsonSerializerOptions& options = JsonSerializerOptions(),
                                                 String* errorMessage = nullptr)
        {
            JsonDocumentOptions documentOptions;
            documentOptions.AllowDuplicateProperties = options.AllowDuplicateProperties;
            JsonDocument document;
            if (!JsonDocument::TryParse(text, document, documentOptions, errorMessage))
            {
                return false;
            }
            return Serialization::FromJson(document.RootElement().ToValue(), value);
        }

        /// <summary>便捷版本：失败返回默认构造的 T</summary>
        template <typename T>
        [[nodiscard]] static T Deserialize(const String& text,
                                           const JsonSerializerOptions& options = JsonSerializerOptions())
        {
            T value{};
            (void)TryDeserialize(text, value, options);
            return value;
        }
    };
}  // namespace ASL::Serialization
