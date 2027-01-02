#pragma once

// ============================================================================
//  ASL/Serialization/Json/JsonNode.h
//  可变 JSON DOM（对应 System.Text.Json.Nodes）
//
//  与 JsonDocument / JsonElement 的分工
//  --------------------------------------------------------------------------
//    JsonDocument   解析一次、只读访问，内存紧凑（不可变值树）；
//    JsonNode       可增删改的树，每个节点独占自己的子节点，
//                   适合"拼装请求体 / 改写配置"这类场景。
//
//  所有权
//  --------------------------------------------------------------------------
//  * 树由 unique_ptr 独占：JsonObject / JsonArray 拥有子节点，
//    节点只可移动、不可复制；
//  * 需要复制整棵树时调用 DeepClone()，得到一棵完全独立的新树；
//  * 父节点析构即释放整棵子树，没有循环引用，也不需要共享指针。
//
//  用法
//  --------------------------------------------------------------------------
//      JsonObjectPtr root = JsonNode::ParseObject(R"({"a":1})");
//      root->Set("b", JsonPrimitive::Create(String("x")));
//      String text = root->ToJsonString(true);
// ============================================================================

#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Memory/Pointer.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../Json.h"
#include "../JsonDocument.h"

namespace ASL::Serialization
{
    class JsonNode;
    class JsonArray;
    class JsonObject;
    class JsonPrimitive;

    /// <summary>树节点的独占句柄</summary>
    using JsonNodePtr = Memory::UniquePointer<JsonNode>;

    // ========================================================================
    //  JsonNode —— 抽象基类
    // ========================================================================
    /// <summary>类型 <c>JsonNode</c>：职责与用法见下列公开成员。</summary>
    class JsonNode
    {
    protected:
        /// <summary>提供 <c>JsonNode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JsonNode() = default;

    public:
        /// <summary>提供 <c>~JsonNode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~JsonNode() = default;

        /// <summary>构造 <c>JsonNode</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const JsonNode&amp;</c>。</param>
        JsonNode(const JsonNode&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        JsonNode& operator=(const JsonNode&) = delete;
        /// <summary>构造 <c>JsonNode</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>JsonNode&amp;&amp;</c>。</param>
        JsonNode(JsonNode&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        JsonNode& operator=(JsonNode&&) noexcept = default;

        // --------------------------------------------------------------------
        // 基本信息
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual JsonType Type() const noexcept = 0;

        /// <summary>提供 <c>TypeName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const char* TypeName() const noexcept
        {
            switch (Type())
            {
            case JsonType::Null: return "null";
            case JsonType::Boolean: return "boolean";
            case JsonType::Number: return "number";
            case JsonType::String: return "string";
            case JsonType::Array: return "array";
            case JsonType::Object: return "object";
            default: return "unknown";
            }
        }

        /// <summary>判断 <c>IsNull</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNull() const noexcept { return Type() == JsonType::Null; }
        /// <summary>判断 <c>IsBoolean</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsBoolean() const noexcept { return Type() == JsonType::Boolean; }
        /// <summary>判断 <c>IsNumber</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsNumber() const noexcept { return Type() == JsonType::Number; }
        /// <summary>判断 <c>IsString</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsString() const noexcept { return Type() == JsonType::String; }
        /// <summary>判断 <c>IsArray</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsArray() const noexcept { return Type() == JsonType::Array; }
        /// <summary>判断 <c>IsObject</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsObject() const noexcept { return Type() == JsonType::Object; }

        // --------------------------------------------------------------------
        // 转换
        // --------------------------------------------------------------------
        /// <summary>深拷贝：返回一棵独立的新树</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual JsonNodePtr DeepClone() const = 0;

        /// <summary>转回不可变的 JsonValue（可与 JsonDocument / JsonSerializer 互通）</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual JsonValue ToValue() const = 0;

        /// <summary>提供 <c>ToJsonString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pretty">其类型与用途由方法签名决定。</param>
        /// <param name="indentWidth">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToJsonString(bool pretty = false, int indentWidth = 2) const
        {
            return ToValue().ToText(pretty, indentWidth);
        }

        // --------------------------------------------------------------------
        // 类型断言（类型不符抛 InvalidOperationException）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>AsObject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonObject& AsObject();
        /// <summary>提供 <c>AsObject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const JsonObject& AsObject() const;
        /// <summary>提供 <c>AsArray</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonArray& AsArray();
        /// <summary>提供 <c>AsArray</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const JsonArray& AsArray() const;

        // --------------------------------------------------------------------
        // 工厂
        // --------------------------------------------------------------------
        /// <summary>解析失败抛 FormatException</summary>
        [[nodiscard]] static JsonNodePtr Parse(
            /// <summary>保存 <c>options</c> 的状态；类型与取值范围见声明。</summary>
            const String& text, const JsonDocumentOptions& options = JsonDocumentOptions());

        /// <summary>从输入构造或解析出 <c>FromValue</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonNodePtr FromValue(const JsonValue& value);
    };

    // ========================================================================
    //  JsonPrimitive —— null / 布尔 / 数字 / 字符串
    // ========================================================================
    /// <summary>类型 <c>JsonPrimitive</c>：职责与用法见下列公开成员。</summary>
    class JsonPrimitive final : public JsonNode
    {
    private:
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        JsonValue value;

    public:
        /// <summary>提供 <c>JsonPrimitive</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="primitive">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit JsonPrimitive(JsonValue primitive) noexcept
            : value(std::move(primitive))
        {}

        /// <summary>构造并返回 <c>CreateNull</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonNodePtr CreateNull()
        {
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(JsonValue()).Release());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="boolean">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonNodePtr Create(bool boolean)
        {
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(JsonValue(boolean)).Release());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="number">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonNodePtr Create(double number)
        {
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(JsonValue(number)).Release());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="number">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonNodePtr Create(Int32 number)
        {
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(JsonValue(number)).Release());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="number">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonNodePtr Create(Int64 number)
        {
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(JsonValue(number)).Release());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonNodePtr Create(const String& text)
        {
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(JsonValue(text)).Release());
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static JsonNodePtr Create(const char* text)
        {
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(JsonValue(String(text))).Release());
        }

        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonType Type() const noexcept override
        {
            return value.Type();
        }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const JsonValue& Value() const noexcept
        {
            return value;
        }

        // ---- 取值（类型不符返回 fallback，与 JsonElement 的行为一致） ----
        /// <summary>提供 <c>AsBoolean</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool AsBoolean(bool fallback = false) const noexcept
        {
            return value.AsBoolean(fallback);
        }

        /// <summary>提供 <c>AsNumber</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double AsNumber(double fallback = 0.0) const noexcept
        {
            return value.AsNumber(fallback);
        }

        /// <summary>提供 <c>AsInteger</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 AsInteger(Int64 fallback = 0) const noexcept
        {
            return value.AsInteger(fallback);
        }

        /// <summary>提供 <c>AsString</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String AsString(const String& fallback = String()) const
        {
            return value.AsString(fallback);
        }

        /// <summary>提供 <c>DeepClone</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonNodePtr DeepClone() const override
        {
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(value).Release());
        }

        /// <summary>提供 <c>ToValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] JsonValue ToValue() const override
        {
            return value;
        }
    };

    // ========================================================================
    //  JsonArray
    // ========================================================================
    /// <summary>类型 <c>JsonArray</c>：职责与用法见下列公开成员。</summary>
    class JsonArray final : public JsonNode
    {
    private:
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<JsonNodePtr> items;

    public:
        /// <summary>提供 <c>JsonArray</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JsonArray() = default;

        /// <summary>构造 <c>JsonArray</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>JsonArray&amp;&amp;</c>。</param>
        JsonArray(JsonArray&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        JsonArray& operator=(JsonArray&&) noexcept = default;

        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonType Type() const noexcept override
        {
            return JsonType::Array;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return items.Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return items.IsEmpty();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] JsonNode& operator[](SizeType index)
        {
            return *items[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const JsonNode& operator[](SizeType index) const
        {
            return *items[index];
        }

        /// <summary>追加一个节点（接管所有权）</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        JsonArray& Add(JsonNodePtr item)
        {
            if (item == nullptr)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("item");
            }
            items.PushBack(std::move(item));
            return *this;
        }

        /// <summary>追加一个标量（便捷重载）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        JsonArray& Add(const JsonValue& value)
        {
            return Add(JsonNode::FromValue(value));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JsonArray& Insert(SizeType index, JsonNodePtr item)
        {
            if (index > items.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            if (item == nullptr)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("item");
            }
            items.Insert(items.Begin() + index, std::move(item));
            return *this;
        }

        /// <summary>移除 <c>RemoveAt</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool RemoveAt(SizeType index)
        {
            if (index >= items.Count())
            {
                return false;
            }
            items.Erase(items.Begin() + index);
            return true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            items.Clear();
        }

        /// <summary>移出某个位置的节点（所有权交给调用方）</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonNodePtr TakeAt(SizeType index)
        {
            if (index >= items.Count())
            {
                return JsonNodePtr();
            }
            JsonNodePtr node = std::move(items[index]);
            items.Erase(items.Begin() + index);
            return node;
        }

        /// <summary>提供 <c>Items</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<JsonNodePtr>& Items() const noexcept
        {
            return items;
        }

        /// <summary>提供 <c>DeepClone</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonNodePtr DeepClone() const override
        {
            auto clone = Memory::MakeUnique<JsonArray>();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                clone->Add(items[i]->DeepClone());
            }
            return clone;
        }

        /// <summary>提供 <c>ToValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] JsonValue ToValue() const override
        {
            JsonValue result = JsonValue::MakeArray();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                result.Add(items[i]->ToValue());
            }
            return result;
        }
    };

    // ========================================================================
    //  JsonObject
    // ========================================================================
    /// <summary>类型 <c>JsonObject</c>：职责与用法见下列公开成员。</summary>
    class JsonObject final : public JsonNode
    {
    private:
        /// <summary>保存 <c>members</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Pair<String, JsonNodePtr>> members;

        /// <summary>提供 <c>IndexOfKey</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType IndexOfKey(const String& key) const
        {
            const SizeType membersCount = members.Count();
            for (SizeType i = 0; i < membersCount; ++i)
            {
                if (members[i].First == key)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

    public:
        /// <summary>提供 <c>JsonObject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        JsonObject() = default;

        /// <summary>构造 <c>JsonObject</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>JsonObject&amp;&amp;</c>。</param>
        JsonObject(JsonObject&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        JsonObject& operator=(JsonObject&&) noexcept = default;

        /// <summary>提供 <c>Type</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonType Type() const noexcept override
        {
            return JsonType::Object;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return members.Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return members.IsEmpty();
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsKey(const String& key) const
        {
            return IndexOfKey(key) != InvalidIndex;
        }

        /// <summary>查找成员；不存在返回 nullptr</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] JsonNode* TryGetProperty(const String& key) const
        {
            SizeType index = IndexOfKey(key);
            return index == InvalidIndex ? nullptr : members[index].Second.Get();
        }

        /// <summary>取成员，不存在时抛 KeyNotFoundException</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] JsonNode& GetProperty(const String& key) const
        {
            JsonNode* found = TryGetProperty(key);
            if (found == nullptr)
            {
                Runtime::ThrowHelper::Throw<Runtime::KeyNotFoundException>(
                    String("The given key was not present: ") + key);
            }
            return *found;
        }

        /// <summary>添加成员；键已存在抛 InvalidOperationException（与 .NET 的 Add 一致）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        JsonObject& Add(const String& key, JsonNodePtr value)
        {
            if (value == nullptr)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("value");
            }
            if (ContainsKey(key))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("An item with the same key has already been added");
            }
            members.PushBack(Pair<String, JsonNodePtr>(key, std::move(value)));
            return *this;
        }

        /// <summary>设置成员（存在则替换，保持原有顺序）</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        JsonObject& Set(const String& key, JsonNodePtr value)
        {
            if (value == nullptr)
            {
                Runtime::ThrowHelpers::ThrowArgumentNull("value");
            }
            SizeType index = IndexOfKey(key);
            if (index == InvalidIndex)
            {
                members.PushBack(Pair<String, JsonNodePtr>(key, std::move(value)));
            }
            else
            {
                members[index].Second = std::move(value);
            }
            return *this;
        }

        /// <summary>便捷重载：直接放标量</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        JsonObject& Set(const String& key, const JsonValue& value)
        {
            return Set(key, JsonNode::FromValue(value));
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="key">用于定位条目的键；比较规则由容器实现决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const String& key)
        {
            SizeType index = IndexOfKey(key);
            if (index == InvalidIndex)
            {
                return false;
            }
            members.Erase(members.Begin() + index);
            return true;
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            members.Clear();
        }

        /// <summary>提供 <c>Members</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const Collections::List<Pair<String, JsonNodePtr>>& Members() const noexcept
        {
            return members;
        }

        /// <summary>提供 <c>DeepClone</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] JsonNodePtr DeepClone() const override
        {
            auto clone = Memory::MakeUnique<JsonObject>();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                clone->Add(members[i].First, members[i].Second->DeepClone());
            }
            return clone;
        }

        /// <summary>提供 <c>ToValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] JsonValue ToValue() const override
        {
            JsonValue result = JsonValue::MakeObject();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                result.Set(members[i].First, members[i].Second->ToValue());
            }
            return result;
        }
    };

    // ========================================================================
    //  JsonNode 的其余实现（依赖上面两个具体类型）
    // ========================================================================
    /// <summary>函数 <c>AsObject</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline JsonObject& JsonNode::AsObject()
    {
        if (!IsObject())
        {
            Runtime::ThrowHelpers::ThrowInvalidOperation("The node is not a JSON object");
        }
        return *static_cast<JsonObject*>(this);
    }

    /// <summary>函数 <c>AsObject</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const JsonObject& JsonNode::AsObject() const
    {
        if (!IsObject())
        {
            Runtime::ThrowHelpers::ThrowInvalidOperation("The node is not a JSON object");
        }
        return *static_cast<const JsonObject*>(this);
    }

    /// <summary>函数 <c>AsArray</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline JsonArray& JsonNode::AsArray()
    {
        if (!IsArray())
        {
            Runtime::ThrowHelpers::ThrowInvalidOperation("The node is not a JSON array");
        }
        return *static_cast<JsonArray*>(this);
    }

    /// <summary>函数 <c>AsArray</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline const JsonArray& JsonNode::AsArray() const
    {
        if (!IsArray())
        {
            Runtime::ThrowHelpers::ThrowInvalidOperation("The node is not a JSON array");
        }
        return *static_cast<const JsonArray*>(this);
    }

    /// <summary>函数 <c>FromValue</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline JsonNodePtr JsonNode::FromValue(const JsonValue& value)
    {
        switch (value.Type())
        {
        case JsonType::Array:
        {
            auto array = Memory::MakeUnique<JsonArray>();
            const JsonValue::ArrayStorage& items = value.Items();
            for (SizeType i = 0; i < items.Count(); ++i)
            {
                array->Add(FromValue(items[i]));
            }
            return array;
        }
        case JsonType::Object:
        {
            auto object = Memory::MakeUnique<JsonObject>();
            const JsonValue::ObjectStorage& members = value.Members();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                object->Set(members[i].First, FromValue(members[i].Second));
            }
            return object;
        }
        default:
            return JsonNodePtr(Memory::MakeUnique<JsonPrimitive>(value).Release());
        }
    }

    /// <summary>函数 <c>Parse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="options">输入参数 <c>options</c>。</param>
    /// <returns>操作结果。</returns>
    inline JsonNodePtr JsonNode::Parse(const String& text, const JsonDocumentOptions& options)
    {
        JsonValue parsed;
        String error;
        if (!JsonValue::TryParse(text, parsed, &error, options.AllowDuplicateProperties))
        {
            Runtime::ThrowHelper::Throw<Runtime::FormatException>(String("Invalid JSON: ") + error);
        }
        return FromValue(parsed);
    }
}  // namespace ASL::Serialization
