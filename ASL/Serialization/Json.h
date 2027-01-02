#pragma once

// ============================================================================
//  ASL/Serialization/Json.h
//  JSON 值模型 + 解析器 + 写出器
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. JsonValue 是一个"简化版 variant"：null / 布尔 / 数字 / 字符串 /
//     数组 / 对象。数字同时保留整数与浮点两种视图，整数不会因为
//     经过 double 而丢精度（这点在序列化 64 位 ID 时很关键）。
//  2. 解析器是手写递归下降：遇到错误返回 false 并给出出错位置，
//     不抛异常。深度上限可防止恶意的超深嵌套把栈打爆。
//  3. 写出器支持紧凑与缩进两种形式；浮点用 %.17g 保证可无损往返。
//  4. 对象成员用"有序数组 + 线性查找"表示：JSON 对象通常只有几个字段，
//     线性查找比哈希表更快，而且保留了键的原始顺序（便于 diff）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../String.h"
#include "../Text/Encoding.h"

#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <system_error>

namespace ASL::Serialization
{
    /// <summary>类型 <c>JsonType</c>：职责与用法见下列公开成员。</summary>
    enum class JsonType : UInt8
    {
        /// <summary>枚举值 <c>Null</c>。</summary>
        Null = 0,
        /// <summary>枚举值 <c>Boolean</c>。</summary>
        Boolean = 1,
        /// <summary>枚举值 <c>Number</c>。</summary>
        Number = 2,
        /// <summary>枚举值 <c>String</c>。</summary>
        String = 3,
        /// <summary>枚举值 <c>Array</c>。</summary>
        Array = 4,
        /// <summary>枚举值 <c>Object</c>。</summary>
        Object = 5
    };

    /// <summary>类型 <c>JsonValue</c>：职责与用法见下列公开成员。</summary>
    class JsonValue final
    {
    public:
        /// <summary>别名 <c>Member</c>：等价于声明中的目标类型。</summary>
        using Member = Pair<String, JsonValue>;
        /// <summary>别名 <c>ArrayStorage</c>：等价于声明中的目标类型。</summary>
        using ArrayStorage = Collections::List<JsonValue>;
        /// <summary>别名 <c>ObjectStorage</c>：等价于声明中的目标类型。</summary>
        using ObjectStorage = Collections::List<Member>;

    private:
        /// <summary>当前值的 JSON 类型标签，决定其余字段中哪一个有效。</summary>
        JsonType type;
        /// <summary>Boolean 类型的值；其余类型下无意义。</summary>
        bool booleanValue;
        /// <summary>Number 是否以整数位模式保存；为 false 时按 <c>numberValue</c> 作浮点解释。</summary>
        bool isIntegerValue;
        bool isUnsignedValue;      // 整数里是否按无符号解释（决定输出与取值）
        UInt64 integerBits;        // 整数值的位模式（Int64 / UInt64 共用）
        /// <summary>Number 的浮点视图；整数构造时同步填充，浮点路径按此输出。</summary>
        double numberValue;
        /// <summary>String 类型的文本内容；其余类型下为空串。</summary>
        String stringValue;
        /// <summary>Array 类型的元素容器，按需分配并由析构释放。</summary>
        ArrayStorage* arrayStorage;
        /// <summary>Object 类型的成员容器，保留键的插入顺序，按需分配。</summary>
        ObjectStorage* objectStorage;

        /// <summary>确保数组容器已分配，供写操作使用。</summary>
        /// <returns>数组存储的引用；首次调用时创建空容器。</returns>
        [[nodiscard]] ArrayStorage& EnsureArray()
        {
            if (arrayStorage == nullptr)
            {
                arrayStorage = new ArrayStorage();
            }
            return *arrayStorage;
        }

        /// <summary>确保对象容器已分配，供写操作使用。</summary>
        /// <returns>成员存储的引用；首次调用时创建空容器。</returns>
        [[nodiscard]] ObjectStorage& EnsureObject()
        {
            if (objectStorage == nullptr)
            {
                objectStorage = new ObjectStorage();
            }
            return *objectStorage;
        }

        /// <summary>释放数组与对象容器并将指针置空，供赋值与析构复用。</summary>
        void ReleaseContainers() noexcept
        {
            delete arrayStorage;
            delete objectStorage;
            arrayStorage = nullptr;
            objectStorage = nullptr;
        }

        /// <summary>深拷贝另一个值的全部字段，容器逐份复制而不共享。</summary>
        /// <param name="other">源值；其数组/对象容器非空时逐元素复制。</param>
        void CopyFrom(const JsonValue& other)
        {
            type = other.type;
            booleanValue = other.booleanValue;
            isIntegerValue = other.isIntegerValue;
            isUnsignedValue = other.isUnsignedValue;
            integerBits = other.integerBits;
            numberValue = other.numberValue;
            stringValue = other.stringValue;
            if (other.arrayStorage != nullptr)
            {
                arrayStorage = new ArrayStorage(*other.arrayStorage);
            }
            if (other.objectStorage != nullptr)
            {
                objectStorage = new ObjectStorage(*other.objectStorage);
            }
        }

    public:
        // --------------------------------------------------------------------
        // 构造
        // --------------------------------------------------------------------
        /// <summary>默认构造为 JSON null，所有容器指针为空。</summary>
        JsonValue() noexcept
            : type(JsonType::Null)
            , booleanValue(false)
            , isIntegerValue(false)
            , isUnsignedValue(false)
            , integerBits(0)
            , numberValue(0.0)
            , arrayStorage(nullptr)
            , objectStorage(nullptr)
        {}

        /// <summary>由 <c>nullptr</c> 构造 JSON null，语义同默认构造。</summary>
        /// <param name="nullptr_t">仅用于选择此重载的标签参数，无实际取值。</param>
        JsonValue(std::nullptr_t) noexcept
            : JsonValue()
        {}

        /// <summary>由布尔值构造 JSON boolean。</summary>
        /// <param name="value">写入的布尔值，对应文本 <c>true</c> / <c>false</c>。</param>
        JsonValue(bool value) noexcept
            : JsonValue()
        {
            type = JsonType::Boolean;
            booleanValue = value;
        }

        /// <summary>由 64 位有符号整数构造 JSON number，按整数位模式保存以避免 double 精度损失。</summary>
        /// <param name="value">任意 <c>Int64</c>；同时填充浮点视图供 <c>AsNumber</c> 使用。</param>
        JsonValue(Int64 value) noexcept
            : JsonValue()
        {
            type = JsonType::Number;
            isIntegerValue = true;
            isUnsignedValue = false;
            integerBits = static_cast<UInt64>(value);
            numberValue = static_cast<double>(value);
        }

        /// <summary>由 32 位有符号整数构造，委托给 <c>Int64</c> 重载。</summary>
        /// <param name="value">任意 <c>Int32</c>，按整数形式保存。</param>
        JsonValue(Int32 value) noexcept
            : JsonValue(static_cast<Int64>(value))
        {}

        /// <summary>由 32 位无符号整数构造，委托给 <c>Int64</c> 重载（值恒非负，安全）。</summary>
        /// <param name="value">任意 <c>UInt32</c>，按有符号整数形式保存。</param>
        JsonValue(UInt32 value) noexcept
            : JsonValue(static_cast<Int64>(value))
        {}

        /// <summary>由 64 位无符号整数构造，保留完整 64 位精度，输出时不经过 double。</summary>
        /// <param name="value">任意 <c>UInt64</c>；超过 <c>2^63-1</c> 时按无符号形式输出。</param>
        JsonValue(UInt64 value) noexcept
            : JsonValue()
        {
            // 无符号整数统一保留完整 64 位精度，输出时不经过 double
            type = JsonType::Number;
            isIntegerValue = true;
            isUnsignedValue = true;
            integerBits = value;
            numberValue = static_cast<double>(value);
        }

        /// <summary>由双精度浮点构造 JSON number，以浮点视图保存。</summary>
        /// <param name="value">任意 <c>double</c>；NaN 与无穷在写出时转为 <c>null</c>。</param>
        JsonValue(double value) noexcept
            : JsonValue()
        {
            type = JsonType::Number;
            isIntegerValue = false;
            numberValue = value;
        }

        /// <summary>由单精度浮点构造，提升为 <c>double</c> 后委托给对应重载。</summary>
        /// <param name="value">任意 <c>float</c>。</param>
        JsonValue(float value) noexcept
            : JsonValue(static_cast<double>(value))
        {}

        /// <summary>由 C 字符串构造 JSON string。</summary>
        /// <param name="value">以 NUL 结尾的文本，不可为 null；按内容复制。</param>
        JsonValue(const char* value)
            : JsonValue()
        {
            type = JsonType::String;
            stringValue = String(value);
        }

        /// <summary>由 <c>String</c> 构造 JSON string。</summary>
        /// <param name="value">任意字符串，按值复制。</param>
        JsonValue(const String& value)
            : JsonValue()
        {
            type = JsonType::String;
            stringValue = value;
        }

        /// <summary>由 <c>String</c> 右值构造 JSON string（窃取缓冲区）。</summary>
        /// <param name="value">右值字符串；构造后其内容被移走。</param>
        /// <remarks>
        /// 解析器每读到一个字符串都会就地构造 JsonValue，走 const&amp; 版本会为每个
        /// 键和每个字符串值多付一次分配 + 拷贝。
        /// </remarks>
        JsonValue(String&& value)
            : JsonValue()
        {
            type = JsonType::String;
            stringValue = std::move(value);
        }

        /// <summary>深拷贝构造，数组与对象容器逐份复制而不共享。</summary>
        /// <param name="other">被拷贝的源值。</param>
        JsonValue(const JsonValue& other)
            : JsonValue()
        {
            CopyFrom(other);
        }

        /// <summary>移动构造，窃取源值的容器并将源值置为 null。</summary>
        /// <param name="other">源值；构造后其类型为 Null、容器指针为空。</param>
        JsonValue(JsonValue&& other) noexcept
            : type(other.type)
            , booleanValue(other.booleanValue)
            , isIntegerValue(other.isIntegerValue)
            , isUnsignedValue(other.isUnsignedValue)
            , integerBits(other.integerBits)
            , numberValue(other.numberValue)
            , stringValue(std::move(other.stringValue))
            , arrayStorage(other.arrayStorage)
            , objectStorage(other.objectStorage)
        {
            other.type = JsonType::Null;
            other.arrayStorage = nullptr;
            other.objectStorage = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        JsonValue& operator=(const JsonValue& other)
        {
            if (this != &other)
            {
                ReleaseContainers();
                CopyFrom(other);
            }
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        JsonValue& operator=(JsonValue&& other) noexcept
        {
            if (this != &other)
            {
                ReleaseContainers();
                type = other.type;
                booleanValue = other.booleanValue;
                isIntegerValue = other.isIntegerValue;
                isUnsignedValue = other.isUnsignedValue;
                integerBits = other.integerBits;
                numberValue = other.numberValue;
                stringValue = std::move(other.stringValue);
                arrayStorage = other.arrayStorage;
                objectStorage = other.objectStorage;
                other.type = JsonType::Null;
                other.arrayStorage = nullptr;
                other.objectStorage = nullptr;
            }
            return *this;
        }

        /// <summary>析构时释放持有的数组与对象容器。</summary>
        ~JsonValue()
        {
            ReleaseContainers();
        }

        // --------------------------------------------------------------------
        // 工厂
        // --------------------------------------------------------------------
        /// <summary>创建空的 JSON 数组。</summary>
        /// <returns>类型为 Array、元素列表为空的新值。</returns>
        [[nodiscard]] static JsonValue MakeArray()
        {
            JsonValue value;
            value.type = JsonType::Array;
            (void)value.EnsureArray();
            return value;
        }

        /// <summary>创建空的 JSON 对象。</summary>
        /// <returns>类型为 Object、成员列表为空的新值。</returns>
        [[nodiscard]] static JsonValue MakeObject()
        {
            JsonValue value;
            value.type = JsonType::Object;
            (void)value.EnsureObject();
            return value;
        }

        // --------------------------------------------------------------------
        // 类型查询
        // --------------------------------------------------------------------
        /// <summary>返回当前值的 JSON 类型标签。</summary>
        /// <returns>对应的 <c>JsonType</c> 枚举值。</returns>
        [[nodiscard]] JsonType Type() const noexcept
        {
            return type;
        }

        /// <summary>返回类型的英文名称，便于日志与诊断。</summary>
        /// <returns>静态字符串 null/boolean/number/string/array/object；未知类型返回 unknown。</returns>
        [[nodiscard]] const char* TypeName() const noexcept
        {
            switch (type)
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

        /// <summary>判断当前值是否为 JSON null。</summary>
        /// <returns>类型为 Null 时 true。</returns>
        [[nodiscard]] bool IsNull() const noexcept { return type == JsonType::Null; }
        /// <summary>判断当前值是否为 JSON boolean。</summary>
        /// <returns>类型为 Boolean 时 true。</returns>
        [[nodiscard]] bool IsBoolean() const noexcept { return type == JsonType::Boolean; }
        /// <summary>判断当前值是否为 JSON number（整数或浮点）。</summary>
        /// <returns>类型为 Number 时 true。</returns>
        [[nodiscard]] bool IsNumber() const noexcept { return type == JsonType::Number; }
        /// <summary>判断当前值是否为 JSON string。</summary>
        /// <returns>类型为 String 时 true。</returns>
        [[nodiscard]] bool IsString() const noexcept { return type == JsonType::String; }
        /// <summary>判断当前值是否为 JSON array。</summary>
        /// <returns>类型为 Array 时 true。</returns>
        [[nodiscard]] bool IsArray() const noexcept { return type == JsonType::Array; }
        /// <summary>判断当前值是否为 JSON object。</summary>
        /// <returns>类型为 Object 时 true。</returns>
        [[nodiscard]] bool IsObject() const noexcept { return type == JsonType::Object; }
        /// <summary>数值是否以整数位型保存（JSON 解析时区分 int / double）</summary>
        /// <returns>整数形式为 true；浮点形式（含小数或指数）为 false。</returns>
        [[nodiscard]] bool IsIntegerValue() const noexcept { return isIntegerValue; }
        /// <summary>整数是否以无符号形式保存（UInt64 全精度路径）</summary>
        /// <returns>无符号整数为 true，此时输出与取值都按 UInt64 口径。</returns>
        [[nodiscard]] bool IsUnsignedValue() const noexcept { return isUnsignedValue; }

        // --------------------------------------------------------------------
        // 取值（类型不符时返回 fallback）
        // --------------------------------------------------------------------
        /// <summary>取布尔值，类型不符时返回调用方给定的默认值。</summary>
        /// <param name="fallback">类型不是 Boolean 时的返回值，默认 false。</param>
        /// <returns>Boolean 类型的实际值，否则为 <c>fallback</c>。</returns>
        [[nodiscard]] bool AsBoolean(bool fallback = false) const noexcept
        {
            return type == JsonType::Boolean ? booleanValue : fallback;
        }

        /// <summary>取 64 位有符号整数，类型不符时返回默认值。</summary>
        /// <param name="fallback">类型不是 Number 时的返回值，默认 0。</param>
        /// <returns>整数形式按位模式转 <c>Int64</c>，浮点形式向零截断；非 Number 返回 <c>fallback</c>。</returns>
        [[nodiscard]] Int64 AsInteger(Int64 fallback = 0) const noexcept
        {
            if (type != JsonType::Number)
            {
                return fallback;
            }
            return isIntegerValue ? static_cast<Int64>(integerBits) : static_cast<Int64>(numberValue);
        }

        /// <summary>取 64 位无符号整数，保留完整的 UInt64 精度路径。</summary>
        /// <param name="fallback">类型不是 Number 时的返回值，默认 0。</param>
        /// <returns>整数形式返回原始位模式，浮点形式转 <c>UInt64</c>；非 Number 返回 <c>fallback</c>。</returns>
        [[nodiscard]] UInt64 AsUnsignedInteger(UInt64 fallback = 0) const noexcept
        {
            if (type != JsonType::Number)
            {
                return fallback;
            }
            return isIntegerValue ? integerBits : static_cast<UInt64>(numberValue);
        }

        /// <summary>取双精度浮点视图，便于无差别地读取数值。</summary>
        /// <param name="fallback">类型不是 Number 时的返回值，默认 0.0。</param>
        /// <returns>按 <c>isUnsignedValue</c> 分别走 UInt64 / Int64 路径；两种路径都只可能在超过 double 尾数精度（2<sup>53</sup>）时失真，不会翻符号。</returns>
        [[nodiscard]] double AsNumber(double fallback = 0.0) const noexcept
        {
            if (type != JsonType::Number)
            {
                return fallback;
            }
            if (!isIntegerValue) { return numberValue; }
            // 无符号整数必须走无符号路径：走 AsInteger() 会把 >= 2^63 的位型
            // 当成 Int64 解释而翻成负数，而 JsonSchema 的 minimum/maximum
            // 比较直接消费这个值。
            return isUnsignedValue ? static_cast<double>(AsUnsignedInteger())
                                     : static_cast<double>(AsInteger());
        }

        /// <summary>取字符串值，类型不符时返回默认值。</summary>
        /// <param name="fallback">类型不是 String 时的返回值，默认为空串。</param>
        /// <returns>String 类型的文本内容，否则为 <c>fallback</c>。</returns>
        [[nodiscard]] String AsString(const String& fallback = String()) const
        {
            return type == JsonType::String ? stringValue : fallback;
        }

        /// <summary>直接返回内部字符串的引用，不做类型检查。</summary>
        /// <returns>内部 <c>String</c> 的常量引用；非 String 类型时为空串。</returns>
        [[nodiscard]] const String& StringValue() const noexcept
        {
            return stringValue;
        }

        // --------------------------------------------------------------------
        // 数组操作
        // --------------------------------------------------------------------
        /// <summary>返回数组元素数或对象成员数。</summary>
        /// <returns>Array/Object 的条目数；其他类型或空容器返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            if (type == JsonType::Array && arrayStorage != nullptr)
            {
                return arrayStorage->Count();
            }
            if (type == JsonType::Object && objectStorage != nullptr)
            {
                return objectStorage->Count();
            }
            return 0;
        }

        /// <summary>向数组末尾追加元素；当前非数组时先清空并转为数组。</summary>
        /// <param name="value">待追加的值，按拷贝写入。</param>
        /// <returns>新追加元素的引用，可继续就地修改。</returns>
        JsonValue& Add(const JsonValue& value)
        {
            if (type != JsonType::Array)
            {
                ReleaseContainers();
                type = JsonType::Array;
            }
            ArrayStorage& items = EnsureArray();
            items.PushBack(value);
            return items.Back();
        }

        /// <summary>向数组末尾追加元素（移动版）：窃取整棵子树，不深拷贝。</summary>
        /// <param name="value">右值；移动后变为 null。</param>
        /// <returns>新追加元素的引用，可继续就地修改。</returns>
        /// <remarks>
        /// 解析器的写法是「在局部 JsonValue 里构造好再塞进容器」，走 const&amp; 版本
        /// 会把已经构造完成的值整棵复制一遍（字符串重新分配、子数组逐元素复制，
        /// 嵌套时是平方级开销）。
        /// </remarks>
        JsonValue& Add(JsonValue&& value)
        {
            if (type != JsonType::Array)
            {
                ReleaseContainers();
                type = JsonType::Array;
            }
            ArrayStorage& items = EnsureArray();
            items.PushBack(std::move(value));
            return items.Back();
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] JsonValue& operator[](SizeType index)
        {
            ArrayStorage& items = EnsureArray();
            return items[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const JsonValue& operator[](SizeType index) const
        {
            static const JsonValue empty;
            if (type != JsonType::Array || arrayStorage == nullptr || index >= arrayStorage->Count())
            {
                return empty;
            }
            return (*arrayStorage)[index];
        }

        /// <summary>返回数组元素的只读视图。</summary>
        /// <returns>Array 的元素列表常量引用；非数组或空容器时返回静态空列表。</returns>
        [[nodiscard]] const ArrayStorage& Items() const
        {
            static const ArrayStorage empty;
            return (type == JsonType::Array && arrayStorage != nullptr) ? *arrayStorage : empty;
        }

        // --------------------------------------------------------------------
        // 对象操作
        // --------------------------------------------------------------------
        /// <summary>按键线性查找对象成员。</summary>
        /// <param name="key">以 NUL 结尾的键名，可为 null（返回 nullptr）。</param>
        /// <returns>命中时返回值的指针，否则返回 nullptr；非 Object 类型同样返回 nullptr。</returns>
        /// <remarks>对象以有序数组存储，查找复杂度 O(成员数)，换来键的原始插入顺序。</remarks>
        [[nodiscard]] const JsonValue* Find(const char* key) const
        {
            if (type != JsonType::Object || objectStorage == nullptr || key == nullptr)
            {
                return nullptr;
            }
            for (SizeType i = 0; i < objectStorage->Count(); ++i)
            {
                if ((*objectStorage)[i].First == key)
                {
                    return &(*objectStorage)[i].Second;
                }
            }
            return nullptr;
        }

        /// <summary>判断对象是否含有指定键。</summary>
        /// <param name="key">以 NUL 结尾的键名，可为 null。</param>
        /// <returns>找到该键时为 true；非 Object、null 键或键不存在时为 false。</returns>
        [[nodiscard]] bool Contains(const char* key) const
        {
            return Find(key) != nullptr;
        }

        /// <summary>判断对象是否含有指定键（<c>String</c> 版，零拷贝）。</summary>
        /// <param name="key">键名，按内容比较。</param>
        /// <returns>找到该键时为 true；非 Object 或键不存在时为 false。</returns>
        [[nodiscard]] bool Contains(const String& key) const
        {
            if (type != JsonType::Object || objectStorage == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < objectStorage->Count(); ++i)
            {
                if ((*objectStorage)[i].First == key)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>取成员；不存在时返回 null 值</summary>
        /// <param name="key">以 NUL 结尾的键名，可为 null。</param>
        /// <returns>命中时返回值的拷贝，未找到或非 Object 时返回 JSON null。</returns>
        [[nodiscard]] JsonValue Get(const char* key) const
        {
            const JsonValue* found = Find(key);
            return found != nullptr ? *found : JsonValue();
        }

        /// <summary>设置成员（已存在则覆盖，保持原有顺序）</summary>
        /// <param name="key">成员名；当前非 Object 时会先清空并转为对象。</param>
        /// <param name="value">写入的值，按拷贝保存。</param>
        void Set(const String& key, const JsonValue& value)
        {
            if (type != JsonType::Object)
            {
                ReleaseContainers();
                type = JsonType::Object;
            }
            ObjectStorage& members = EnsureObject();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                if (members[i].First == key)
                {
                    members[i].Second = value;
                    return;
                }
            }
            members.PushBack(Member(key, value));
        }

        /// <summary>设置成员（移动版）：已存在则覆盖，保持原有顺序。</summary>
        /// <param name="key">成员名。</param>
        /// <param name="value">右值；移动后变为 null。</param>
        void Set(const String& key, JsonValue&& value)
        {
            if (type != JsonType::Object)
            {
                ReleaseContainers();
                type = JsonType::Object;
            }
            ObjectStorage& members = EnsureObject();
            for (SizeType i = 0; i < members.Count(); ++i)
            {
                if (members[i].First == key)
                {
                    members[i].Second = std::move(value);
                    return;
                }
            }
            members.PushBack(Member(key, std::move(value)));
        }

        /// <summary>设置成员（C 字符串键 + 右值），语义同 <c>Set(const String&amp;, JsonValue&amp;&amp;)</c>。</summary>
        /// <param name="key">以 NUL 结尾的键名，不可为 null。</param>
        /// <param name="value">右值；移动后变为 null。</param>
        /// <remarks>
        /// 必须单独给出：否则 <c>obj.Set("k", JsonValue(...))</c> 在
        /// <c>Set(const char*, const JsonValue&amp;)</c> 与
        /// <c>Set(const String&amp;, JsonValue&amp;&amp;)</c> 之间二义（字面量转 String 与
        /// 右值绑定各占一项，代价相同）。
        /// </remarks>
        void Set(const char* key, JsonValue&& value)
        {
            Set(String(key), std::move(value));
        }

        /// <summary>以 C 字符串为键设置成员，语义同 <c>Set(const String&amp;, ...)</c>。</summary>
        /// <param name="key">以 NUL 结尾的键名，不可为 null。</param>
        /// <param name="value">写入的值，按拷贝保存。</param>
        void Set(const char* key, const JsonValue& value)
        {
            Set(String(key), value);
        }

        /// <summary>按键删除对象成员。</summary>
        /// <param name="key">以 NUL 结尾的待删键名，可为 null。</param>
        /// <returns>删除成功为 true；非 Object、null 键或键不存在时为 false。</returns>
        bool Remove(const char* key)
        {
            if (type != JsonType::Object || objectStorage == nullptr)
            {
                return false;
            }
            for (SizeType i = 0; i < objectStorage->Count(); ++i)
            {
                if ((*objectStorage)[i].First == key)
                {
                    objectStorage->Erase(objectStorage->Begin() + i);
                    return true;
                }
            }
            return false;
        }

        /// <summary>对象的成员列表（键按插入顺序）</summary>
        /// <returns>Object 的成员常量引用；非 Object 或空容器时返回静态空列表。</returns>
        [[nodiscard]] const ObjectStorage& Members() const
        {
            static const ObjectStorage empty;
            return (type == JsonType::Object && objectStorage != nullptr) ? *objectStorage : empty;
        }

        // --------------------------------------------------------------------
        // 序列化为文本
        // --------------------------------------------------------------------
        /// <summary>把当前值序列化为 JSON 文本。</summary>
        /// <param name="pretty">为 true 时按缩进美化输出，false 为紧凑形式。</param>
        /// <param name="indentWidth">每级缩进的空格数，仅 <c>pretty</c> 为 true 时生效，默认 2。</param>
        /// <returns>JSON 文本；NaN/Infinity 写为 null，浮点用 %.17g 保证可无损往返。</returns>
        [[nodiscard]] String ToText(bool pretty = false, int indentWidth = 2) const
        {
            StringBuilder builder;
            WriteTo(builder, pretty, indentWidth, 0);
            return builder.ToStringMove();
        }

        /// <summary>按 JSON 语法解析文本，失败不抛异常。</summary>
        /// <param name="text">以 NUL 结尾的 JSON 文本，可为 null（解析失败）。</param>
        /// <param name="output">输出：成功时写入解析结果，失败时保持不变。</param>
        /// <param name="errorMessage">可选：失败时写入含字符偏移量的错误描述。</param>
        /// <param name="allowDuplicateProperties">为 true 允许重复键（后者覆盖前者），为 false 时重复键导致解析失败。</param>
        /// <returns>解析成功为 true；语法错误、嵌套过深或严格模式下的重复键为 false。</returns>
        /// <remarks>手写递归下降，深度上限 256 防止栈溢出；不读系统时区与区域设置。</remarks>
        static bool TryParse(const char* text, JsonValue& output, String* errorMessage = nullptr,
                             bool allowDuplicateProperties = true);
        /// <summary>按 JSON 语法解析 <c>String</c>，语义同 C 字符串重载。</summary>
        /// <param name="text">待解析文本；不要求 NUL 结尾，内部先拷入连续缓冲。</param>
        /// <param name="output">输出：成功时写入解析结果，失败时保持不变。</param>
        /// <param name="errorMessage">可选：失败时写入含偏移量的错误描述。</param>
        /// <param name="allowDuplicateProperties">为 true 允许重复键，为 false 时重复键视为错误。</param>
        /// <returns>解析成功为 true，否则为 false。</returns>
        static bool TryParse(const String& text, JsonValue& output, String* errorMessage = nullptr,
                             bool allowDuplicateProperties = true);

        /// <summary>返回 256 项转义长度表（不含首尾引号）。</summary>
        /// <returns>表指针：普通字节为 1，需转义字节为 2 或 6。</returns>
        [[nodiscard]] static const UInt8* EscapeWidthTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 1; }
                    for (int i = 0x00; i < 0x20; ++i) { values[i] = 6; }
                    values['\b'] = 2;
                    values['\f'] = 2;
                    values['\n'] = 2;
                    values['\r'] = 2;
                    values['\t'] = 2;
                    values['"'] = 2;
                    values['\\'] = 2;
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>计算 JSON 字符串转义后所需字节数。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="quoted">是否计入首尾双引号。</param>
        /// <returns>精确字节数。</returns>
        [[nodiscard]] static SizeType EscapedLength(StringView text,
                                                    bool quoted = true) noexcept
        {
            const UInt8* table = EscapeWidthTable();
            SizeType total = quoted ? 2 : 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                total += table[static_cast<unsigned char>(text[i])];
            }
            return total;
        }

        /// <summary>把 JSON 转义结果追加到已有 String，一次预留精确容量。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="output">目标字符串（写入已有前缀之后）。</param>
        /// <param name="quoted">是否写入首尾双引号。</param>
        static void AppendEscaped(StringView text, String& output,
                                  bool quoted = true)
        {
            const SizeType extra = EscapedLength(text, quoted);
            if (extra == 0) { return; }
            output.Reserve(output.Length() + extra);
            if (quoted) { output.PushBack('"'); }
            const UInt8* table = EscapeWidthTable();
            SizeType safeStart = 0;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                const unsigned char code = static_cast<unsigned char>(text[i]);
                const UInt8 width = table[code];
                if (width == 1) { continue; }
                if (i > safeStart)
                {
                    output.Append(StringView(text.Data() + safeStart, i - safeStart));
                }
                switch (code)
                {
                case '"':  output.Append(StringView("\\\"")); break;
                case '\\': output.Append(StringView("\\\\")); break;
                case '\b': output.Append(StringView("\\b")); break;
                case '\f': output.Append(StringView("\\f")); break;
                case '\n': output.Append(StringView("\\n")); break;
                case '\r': output.Append(StringView("\\r")); break;
                case '\t': output.Append(StringView("\\t")); break;
                default:
                {
                    static const char digits[] = "0123456789abcdef";
                    char buffer[6] = { '\\', 'u', '0', '0',
                                       digits[(code >> 4) & 0xFu],
                                       digits[code & 0xFu] };
                    output.Append(StringView(buffer, sizeof(buffer)));
                    break;
                }
                }
                safeStart = i + 1;
            }
            if (text.Length() > safeStart)
            {
                output.Append(StringView(text.Data() + safeStart,
                                         text.Length() - safeStart));
            }
            if (quoted) { output.PushBack('"'); }
        }

        /// <summary>转义为独立 JSON 字符串。</summary>
        /// <param name="text">原始文本。</param>
        /// <param name="quoted">是否包含首尾双引号。</param>
        /// <returns>转义后的字符串。</returns>
        [[nodiscard]] static String Escape(StringView text, bool quoted = true)
        {
            String output;
            AppendEscaped(text, output, quoted);
            return output;
        }

    private:
        /// <summary>把当前值递归写入字符串构造器。</summary>
        /// <param name="builder">目标构造器，追加写入。</param>
        /// <param name="pretty">是否输出换行与缩进。</param>
        /// <param name="indentWidth">每级缩进的空格数。</param>
        /// <param name="depth">当前嵌套深度，用于计算缩进量。</param>
        void WriteTo(StringBuilder& builder, bool pretty, int indentWidth, int depth) const
        {
            switch (type)
            {
            case JsonType::Null:
                builder.Append("null");
                return;

            case JsonType::Boolean:
                builder.Append(booleanValue ? "true" : "false");
                return;

            case JsonType::Number:
                AppendNumber(builder);
                return;

            case JsonType::String:
                AppendQuoted(builder, stringValue);
                return;

            case JsonType::Array:
            {
                const ArrayStorage& items = Items();
                if (items.IsEmpty())
                {
                    builder.Append("[]");
                    return;
                }
                builder.Append('[');
                for (SizeType i = 0; i < items.Count(); ++i)
                {
                    if (i > 0)
                    {
                        builder.Append(',');
                    }
                    NewLine(builder, pretty, indentWidth, depth + 1);
                    items[i].WriteTo(builder, pretty, indentWidth, depth + 1);
                }
                NewLine(builder, pretty, indentWidth, depth);
                builder.Append(']');
                return;
            }

            case JsonType::Object:
            {
                const ObjectStorage& members = Members();
                if (members.IsEmpty())
                {
                    builder.Append("{}");
                    return;
                }
                builder.Append('{');
                for (SizeType i = 0; i < members.Count(); ++i)
                {
                    if (i > 0)
                    {
                        builder.Append(',');
                    }
                    NewLine(builder, pretty, indentWidth, depth + 1);
                    AppendQuoted(builder, members[i].First);
                    builder.Append(':');
                    if (pretty)
                    {
                        builder.Append(' ');
                    }
                    members[i].Second.WriteTo(builder, pretty, indentWidth, depth + 1);
                }
                NewLine(builder, pretty, indentWidth, depth);
                builder.Append('}');
                return;
            }

            default:
                builder.Append("null");
                return;
            }
        }

        /// <summary>美化模式下输出换行及与深度对应的缩进空格。</summary>
        /// <param name="builder">目标构造器。</param>
        /// <param name="pretty">为 false 时直接返回，不输出任何字符。</param>
        /// <param name="indentWidth">每级缩进的空格数。</param>
        /// <param name="depth">当前嵌套深度。</param>
        static void NewLine(StringBuilder& builder, bool pretty, int indentWidth, int depth)
        {
            if (!pretty)
            {
                return;
            }
            builder.Append('\n');
            for (int i = 0; i < depth * indentWidth; ++i)
            {
                builder.Append(' ');
            }
        }

        /// <summary>按保存形式写出数字：整数按位模式格式化，浮点用 %.17g。</summary>
        /// <param name="builder">目标构造器，追加写入。</param>
        /// <remarks>NaN 与无穷写为 null；值为整数的浮点写成更短的整数形式。</remarks>
        void AppendNumber(StringBuilder& builder) const
        {
            if (isIntegerValue)
            {
                char buffer[32];
                int written = isUnsignedValue
                    ? std::snprintf(buffer, sizeof(buffer), "%llu",
                                    static_cast<unsigned long long>(integerBits))
                    : std::snprintf(buffer, sizeof(buffer), "%lld",
                                    static_cast<long long>(static_cast<Int64>(integerBits)));
                builder.Append(buffer, static_cast<SizeType>(written));
                return;
            }

            double value = numberValue;
            if (std::isnan(value) || std::isinf(value))
            {
                builder.Append("null");   // JSON 没有 NaN / Infinity
                return;
            }
            if (value == static_cast<double>(static_cast<Int64>(value)) &&
                value >= -9.0e15 && value <= 9.0e15)
            {
                // 整数值的浮点直接写成整数形式，输出更短且不丢精度
                char buffer[32];
                int written = std::snprintf(buffer, sizeof(buffer), "%lld",
                                            static_cast<long long>(value));
                builder.Append(buffer, static_cast<SizeType>(written));
                return;
            }

            char buffer[40];
            int written = std::snprintf(buffer, sizeof(buffer), "%.17g", value);
            builder.Append(buffer, static_cast<SizeType>(written));
        }

        /// <summary>把字符串写成带双引号的 JSON 文本，转义控制字符与特殊符号。</summary>
        /// <param name="builder">目标构造器，追加写入。</param>
        /// <param name="text">原始文本；码点小于 0x20 的字符写成 <c>\u00xx</c> 形式。</param>
        static void AppendQuoted(StringBuilder& builder, const String& text)
        {
            builder.Append('"');
            const UInt8* table = EscapeWidthTable();
            const StringView view(text);
            SizeType safeStart = 0;
            for (SizeType i = 0; i < view.Length(); ++i)
            {
                const unsigned char code = static_cast<unsigned char>(view[i]);
                if (table[code] == 1) { continue; }
                if (i > safeStart)
                {
                    builder.Append(view.Data() + safeStart, i - safeStart);
                }
                switch (code)
                {
                case '"':  builder.Append("\\\""); break;
                case '\\': builder.Append("\\\\"); break;
                case '\b': builder.Append("\\b"); break;
                case '\f': builder.Append("\\f"); break;
                case '\n': builder.Append("\\n"); break;
                case '\r': builder.Append("\\r"); break;
                case '\t': builder.Append("\\t"); break;
                default:
                {
                    static const char digits[] = "0123456789abcdef";
                    char escape[6] = { '\\', 'u', '0', '0',
                                       digits[(code >> 4) & 0xFu],
                                       digits[code & 0xFu] };
                    builder.Append(escape, 6);
                    break;
                }
                }
                safeStart = i + 1;
            }
            if (view.Length() > safeStart)
            {
                builder.Append(view.Data() + safeStart, view.Length() - safeStart);
            }
            builder.Append('"');
        }
    };

    // ========================================================================
    //  解析器
    // ========================================================================
    namespace Implementation
    {
        /// <summary>类型 <c>JsonParser</c>：职责与用法见下列公开成员。</summary>
        class JsonParser
        {
        private:
            /// <summary>当前读取位置，指向待解析文本中的下一个字符。</summary>
            const char* cursor;
            /// <summary>输入文本的起始指针，用于计算错误发生的字符偏移量。</summary>
            const char* begin;
            /// <summary>首个错误描述；空串表示尚未出错。</summary>
            String error;
            /// <summary>当前递归深度，超过 <c>MaxDepth</c> 即中止解析。</summary>
            int depth;
            /// <summary>是否允许对象中出现重复键；为 false 时重复键报错。</summary>
            bool allowDuplicateProperties;
            /// <summary>最大嵌套深度 256，防止超深 JSON 耗尽调用栈。</summary>
            static constexpr int MaxDepth = 256;

            /// <summary>记录首个错误（含当前字符偏移量）并返回 false，供各解析函数统一失败出口。</summary>
            /// <param name="message">错误描述；已有错误时不再覆盖。</param>
            /// <returns>恒为 false，便于 <c>return Failed(...)</c> 的写法。</returns>
            [[nodiscard]] bool Failed(const char* message)
            {
                if (error.IsEmpty())
                {
                    StringBuilder builder;
                    builder.Append(message);
                    builder.Append(" at offset ");
                    char digits[24];
                    std::snprintf(digits, sizeof(digits), "%lld",
                                  static_cast<long long>(cursor - begin));
                    builder.Append(digits);
                    error = builder.ToString();
                }
                return false;
            }

            /// <summary>跳过空格、制表符、换行与回车四类 JSON 空白。</summary>
            void SkipWhitespace() noexcept
            {
                while (*cursor == ' ' || *cursor == '\t' || *cursor == '\n' || *cursor == '\r')
                {
                    ++cursor;
                }
            }

            /// <summary>按首字符分派解析任意 JSON 值：对象、数组、字符串、字面量或数字。</summary>
            /// <param name="output">输出：成功时写入解析结果，失败时不变。</param>
            /// <returns>解析成功为 true；嵌套超过 <c>MaxDepth</c> 或语法错误为 false。</returns>
            [[nodiscard]] bool ParseValue(JsonValue& output)
            {
                if (++depth > MaxDepth)
                {
                    return Failed("nesting too deep");
                }
                SkipWhitespace();
                bool success = false;
                switch (*cursor)
                {
                case '{': success = ParseObject(output); break;
                case '[': success = ParseArray(output); break;
                case '"': success = ParseString(output); break;
                case 't':
                    success = Expect("true");
                    if (success)
                    {
                        output = JsonValue(true);
                    }
                    break;
                case 'f':
                    success = Expect("false");
                    if (success)
                    {
                        output = JsonValue(false);
                    }
                    break;
                case 'n':
                    success = Expect("null");
                    if (success)
                    {
                        output = JsonValue();
                    }
                    break;
                default:
                    success = ParseNumber(output);
                    break;
                }
                --depth;
                return success;
            }

            [[nodiscard]] bool Expect(const char* literal)
            {
                SizeType index = 0;
                while (literal[index] != '\0')
                {
                    if (cursor[index] != literal[index])
                    {
                        return Failed("unexpected literal");
                    }
                    ++index;
                }
                cursor += index;
                return true;
            }

            [[nodiscard]] bool ParseNumber(JsonValue& output)
            {
                const char* start = cursor;
                bool isInteger = true;
                if (*cursor == '-')
                {
                    ++cursor;
                }
                if (*cursor < '0' || *cursor > '9')
                {
                    return Failed("invalid number");
                }
                while (*cursor >= '0' && *cursor <= '9')
                {
                    ++cursor;
                }
                if (*cursor == '.')
                {
                    isInteger = false;
                    ++cursor;
                    while (*cursor >= '0' && *cursor <= '9')
                    {
                        ++cursor;
                    }
                }
                if (*cursor == 'e' || *cursor == 'E')
                {
                    isInteger = false;
                    ++cursor;
                    if (*cursor == '+' || *cursor == '-')
                    {
                        ++cursor;
                    }
                    while (*cursor >= '0' && *cursor <= '9')
                    {
                        ++cursor;
                    }
                }

                SizeType length = static_cast<SizeType>(cursor - start);
                if (length == 0 || length >= 64)
                {
                    return Failed("number too long");
                }

                if (isInteger)
                {
                    // 快速路径：直接对输入切片做 from_chars，不复制、不走 CRT。
                    // 旧实现为了给 strtoll 准备 '\0' 结尾的缓冲区，每次都复制一遍，
                    // 光是 strtoll 就要 ~50 ns；from_chars 整数解析只要 ~5 ns。
                    Int64 signedValue = 0;
                    const std::from_chars_result parsed = std::from_chars(start, cursor, signedValue);
                    if (parsed.ec == std::errc() && parsed.ptr == cursor)
                    {
                        output = JsonValue(signedValue);
                        return true;
                    }
                    // 慢路径保持旧语义：溢出且是纯正整数时改按无符号重新解析，
                    // 其余情况（含溢出到 LLONG_MIN 的负数）交给 strtoll 决定。
                    char buffer[64];
                    for (SizeType i = 0; i < length; ++i)
                    {
                        buffer[i] = start[i];
                    }
                    buffer[length] = '\0';
                    errno = 0;
                    long long legacyValue = std::strtoll(buffer, nullptr, 10);
                    if (errno == ERANGE && buffer[0] != '-')
                    {
                        output = JsonValue(static_cast<UInt64>(std::strtoull(buffer, nullptr, 10)));
                    }
                    else
                    {
                        output = JsonValue(static_cast<Int64>(legacyValue));
                    }
                    return true;
                }

                // 浮点同样的思路：from_chars 直接读切片；只有越界或非法才回退 strtod。
                double parsedValue = 0.0;
                const std::from_chars_result parsedFloat =
                    std::from_chars(start, cursor, parsedValue, std::chars_format::general);
                if (parsedFloat.ec == std::errc() && parsedFloat.ptr == cursor)
                {
                    output = JsonValue(parsedValue);
                    return true;
                }

                char buffer[64];
                for (SizeType i = 0; i < length; ++i)
                {
                    buffer[i] = start[i];
                }
                buffer[length] = '\0';
                output = JsonValue(std::strtod(buffer, nullptr));
                return true;
            }

            [[nodiscard]] bool ParseString(JsonValue& output)
            {
                String text;
                if (!ReadStringBody(text))
                {
                    return false;
                }
                output = JsonValue(std::move(text));
                return true;
            }

            [[nodiscard]] bool ReadStringBody(String& output)
            {
                if (*cursor != '"')
                {
                    return Failed("expected string");
                }

                // 快速路径：整段没有转义时一次扫描 + 一次构造。
                // 旧实现无论有没有转义都走 StringBuilder 逐字符 Append，
                // 每个键（JSON 里键比值还多）都要为此付一次缓冲区增长 + 一次 ToString 拷贝。
                {
                    const char* scan = cursor + 1;
                    while (*scan != '\0' && *scan != '"' && *scan != '\\')
                    {
                        ++scan;
                    }
                    if (*scan == '"')
                    {
                        output = String(cursor + 1, static_cast<SizeType>(scan - (cursor + 1)));
                        cursor = scan + 1;
                        return true;
                    }
                }

                ++cursor;

                StringBuilder builder;
                while (true)
                {
                    char character = *cursor;
                    if (character == '\0')
                    {
                        return Failed("unterminated string");
                    }
                    if (character == '"')
                    {
                        ++cursor;
                        output = builder.ToString();
                        return true;
                    }
                    if (character == '\\')
                    {
                        ++cursor;
                        switch (*cursor)
                        {
                        case '"': builder.Append('"'); ++cursor; break;
                        case '\\': builder.Append('\\'); ++cursor; break;
                        case '/': builder.Append('/'); ++cursor; break;
                        case 'b': builder.Append('\b'); ++cursor; break;
                        case 'f': builder.Append('\f'); ++cursor; break;
                        case 'n': builder.Append('\n'); ++cursor; break;
                        case 'r': builder.Append('\r'); ++cursor; break;
                        case 't': builder.Append('\t'); ++cursor; break;
                        case 'u':
                        {
                            ++cursor;
                            UInt32 codePoint = 0;
                            if (!ReadHex4(codePoint))
                            {
                                return false;
                            }
                            if (codePoint >= 0xD800 && codePoint <= 0xDBFF)
                            {
                                // 高位代理：后面必须紧跟低位代理
                                if (cursor[0] != '\\' || cursor[1] != 'u')
                                {
                                    return Failed("lone high surrogate");
                                }
                                cursor += 2;
                                UInt32 low = 0;
                                if (!ReadHex4(low))
                                {
                                    return false;
                                }
                                if (low < 0xDC00 || low > 0xDFFF)
                                {
                                    return Failed("invalid low surrogate");
                                }
                                codePoint = Text::Surrogates::CombineSurrogates(static_cast<UInt16>(codePoint),
                                                                    static_cast<UInt16>(low));
                            }
                            AppendUtf8(builder, codePoint);
                            break;
                        }
                        default:
                            return Failed("invalid escape");
                        }
                        continue;
                    }
                    builder.Append(character);
                    ++cursor;
                }
            }

            [[nodiscard]] bool ReadHex4(UInt32& value)
            {
                value = 0;
                for (int i = 0; i < 4; ++i)
                {
                    char digit = cursor[i];
                    UInt32 nibble = 0;
                    if (digit >= '0' && digit <= '9')
                    {
                        nibble = static_cast<UInt32>(digit - '0');
                    }
                    else if (digit >= 'a' && digit <= 'f')
                    {
                        nibble = static_cast<UInt32>(digit - 'a' + 10);
                    }
                    else if (digit >= 'A' && digit <= 'F')
                    {
                        nibble = static_cast<UInt32>(digit - 'A' + 10);
                    }
                    else
                    {
                        return Failed("invalid \\u escape");
                    }
                    value = (value << 4) | nibble;
                }
                cursor += 4;
                return true;
            }

            static void AppendUtf8(StringBuilder& builder, UInt32 codePoint)
            {
                char buffer[4];
                SizeType length = Text::Utf8Codec::EncodeUtf8(codePoint, buffer);
                builder.Append(buffer, length);
            }

            [[nodiscard]] bool ParseArray(JsonValue& output)
            {
                ++cursor;   // '['
                JsonValue result = JsonValue::MakeArray();
                SkipWhitespace();
                if (*cursor == ']')
                {
                    ++cursor;
                    output = std::move(result);
                    return true;
                }
                while (true)
                {
                    JsonValue element;
                    if (!ParseValue(element))
                    {
                        return false;
                    }
                    result.Add(std::move(element));
                    SkipWhitespace();
                    if (*cursor == ',')
                    {
                        ++cursor;
                        continue;
                    }
                    if (*cursor == ']')
                    {
                        ++cursor;
                        output = std::move(result);
                        return true;
                    }
                    return Failed("expected ',' or ']'");
                }
            }

            [[nodiscard]] bool ParseObject(JsonValue& output)
            {
                ++cursor;   // '{'
                JsonValue result = JsonValue::MakeObject();
                SkipWhitespace();
                if (*cursor == '}')
                {
                    ++cursor;
                    output = std::move(result);
                    return true;
                }
                while (true)
                {
                    SkipWhitespace();
                    String key;
                    if (!ReadStringBody(key))
                    {
                        return false;
                    }
                    SkipWhitespace();
                    if (*cursor != ':')
                    {
                        return Failed("expected ':'");
                    }
                    ++cursor;
                    JsonValue value;
                    if (!ParseValue(value))
                    {
                        return false;
                    }
                    // .NET 10 的 JsonDocumentOptions.AllowDuplicateProperties：
                    // 关闭时重复键直接报错，而不是静默保留最后一个。
                    // 这里用 String 版的 Contains：原先为了给 const char* 版本准备
                    // NUL 结尾，每个键都要额外构造一个 std::string（一次分配）。
                    if (!allowDuplicateProperties && result.Contains(key))
                    {
                        return Failed("duplicate property");
                    }
                    result.Set(key, std::move(value));
                    SkipWhitespace();
                    if (*cursor == ',')
                    {
                        ++cursor;
                        continue;
                    }
                    if (*cursor == '}')
                    {
                        ++cursor;
                        output = std::move(result);
                        return true;
                    }
                    return Failed("expected ',' or '}'");
                }
            }

        public:
            /// <summary>用待解析文本构造解析器。</summary>
            /// <param name="text">以 NUL 结尾的 JSON 文本，可为 null（<c>Run</c> 时失败）。</param>
            /// <param name="allowDuplicates">为 false 时对象中的重复键报错；默认 true 允许后者覆盖前者。</param>
            explicit JsonParser(const char* text, bool allowDuplicates = true) noexcept
                : cursor(text)
                , begin(text)
                , depth(0)
                , allowDuplicateProperties(allowDuplicates)
            {}

            /// <summary>执行解析，要求整个文本恰为一个 JSON 值且不含尾随字符。</summary>
            /// <param name="output">输出：成功时写入解析结果，失败时不变。</param>
            /// <returns>解析成功为 true；null 输入、语法错误或尾随字符为 false。</returns>
            [[nodiscard]] bool Run(JsonValue& output)
            {
                if (cursor == nullptr)
                {
                    return Failed("null input");
                }
                if (!ParseValue(output))
                {
                    return false;
                }
                SkipWhitespace();
                if (*cursor != '\0')
                {
                    return Failed("trailing characters");
                }
                return true;
            }

            /// <summary>返回首个错误的描述（含字符偏移量）。</summary>
            /// <returns>错误描述的常量引用；无错误时为空串。</returns>
            [[nodiscard]] const String& Error() const noexcept
            {
                return error;
            }
        };
    }  // namespace Implementation

    /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="output">输入参数 <c>output</c>。</param>
    /// <param name="errorMessage">输入参数 <c>errorMessage</c>。</param>
    /// <param name="allowDuplicateProperties">输入参数 <c>allowDuplicateProperties</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool JsonValue::TryParse(const char* text, JsonValue& output, String* errorMessage,
                                    bool allowDuplicateProperties)
    {
        if (text == nullptr)
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = String("null input");
            }
            return false;
        }
        Implementation::JsonParser parser(text, allowDuplicateProperties);
        JsonValue result;
        if (!parser.Run(result))
        {
            if (errorMessage != nullptr)
            {
                *errorMessage = parser.Error();
            }
            return false;
        }
        output = std::move(result);
        return true;
    }

    /// <summary>函数 <c>TryParse</c>：按参数完成对应操作。</summary>
    /// <param name="text">输入参数 <c>text</c>。</param>
    /// <param name="output">输入参数 <c>output</c>。</param>
    /// <param name="errorMessage">输入参数 <c>errorMessage</c>。</param>
    /// <param name="allowDuplicateProperties">输入参数 <c>allowDuplicateProperties</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool JsonValue::TryParse(const String& text, JsonValue& output, String* errorMessage,
                                    bool allowDuplicateProperties)
    {
        // String 不保证以 '\0' 结尾（切片），这里先复制到连续缓冲
        Collections::List<char> buffer;
        buffer.ResizeUninitialized(text.Length() + 1);
        for (SizeType i = 0; i < text.Length(); ++i)
        {
            buffer[i] = text[i];
        }
        buffer[text.Length()] = '\0';
        return TryParse(buffer.Data(), output, errorMessage, allowDuplicateProperties);
    }
}  // namespace ASL::Serialization
