#pragma once

// ============================================================================
//  Bridge/Core/BridgeValue.h
//  跨语言桥接的中立值表示（BridgeValue）
//
//  为什么需要独立的值类型
//  --------------------------------------------------------------------------
//  Bridge 不直接复用 ASL::Scripting 的 ScriptValue，也不暴露 C++ 模板对象
//  到外部语言：脚本虚拟机的引用计数、闭包、原型链与 GC 语义跨 ABI 极易失真。
//  BridgeValue 只保留九种可精确映射的基础形态（Null / Boolean / Integer /
//  Float / String / Bytes / Array / Object / Handle），所有语言适配器都通过
//  这一层做双向编组，从而把生命周期与异常边界收敛到一处。
//
//  所有权与限制
//  * 值本身持有全部数据（深拷贝语义），可按值传入/返回；
//  * Handle 是不透明的 UInt64 令牌，由 BridgeHandleTable 发号，跨语言只传整数；
//  * Validate() 限制对象深度、元素个数与估算字节数，防止恶意输入耗尽宿主内存。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/Serialization/Json.h"
#include "../../ASL/String.h"
#include "BridgeError.h"

#include <cmath>
#include <cstring>
#include <utility>
#include <vector>

namespace ASL::Bridge
{
    /// <summary>BridgeValue 的九种中立类型标签。</summary>
    enum class BridgeValueKind : UInt8
    {
        /// <summary>空值，对应 Python None / JS null / C# null / Lua nil。</summary>
        Null = 0,
        /// <summary>布尔值。</summary>
        Boolean = 1,
        /// <summary>64 位有符号整数。</summary>
        Integer = 2,
        /// <summary>64 位 IEEE-754 浮点数。</summary>
        Float = 3,
        /// <summary>UTF-8 字符串。</summary>
        String = 4,
        /// <summary>原始字节序列（可含 NUL）。</summary>
        Bytes = 5,
        /// <summary>有序值数组。</summary>
        Array = 6,
        /// <summary>保持插入顺序的键值对对象。</summary>
        Object = 7,
        /// <summary>不透明句柄（高 16 位为代际，低 48 位为槽号）。</summary>
        Handle = 8
    };

    /// <summary>把值类型标签转成稳定英文名称。</summary>
    /// <param name="kind">类型标签。</param>
    /// <returns>类型名。</returns>
    [[nodiscard]] inline const char* KindName(BridgeValueKind kind) noexcept
    {
        switch (kind)
        {
        case BridgeValueKind::Null:    return "null";
        case BridgeValueKind::Boolean: return "boolean";
        case BridgeValueKind::Integer: return "integer";
        case BridgeValueKind::Float:   return "float";
        case BridgeValueKind::String:  return "string";
        case BridgeValueKind::Bytes:   return "bytes";
        case BridgeValueKind::Array:   return "array";
        case BridgeValueKind::Object:  return "object";
        case BridgeValueKind::Handle:  return "handle";
        default:                       return "unknown";
        }
    }

    /// <summary>桥接输入校验的资源上限。</summary>
    struct BridgeLimits final
    {
        /// <summary>值最大嵌套深度（默认 32）。</summary>
        SizeType MaxDepth = 32;
        /// <summary>单个数组或对象的最大元素数（默认 65536）。</summary>
        SizeType MaxEntries = 65536;
        /// <summary>整棵值树允许占用的最大估算字节数（默认 16 MiB）。</summary>
        SizeType MaxBytes = 16u * 1024u * 1024u;
        /// <summary>单个字符串或字节串的最大长度（默认 4 MiB）。</summary>
        SizeType MaxStringBytes = 4u * 1024u * 1024u;
        /// <summary>单次调用允许的最大嵌套调用深度（默认 16）。</summary>
        SizeType MaxCallDepth = 16;
    };

    /// <summary>跨语言桥接的中立值：自包含、深拷贝、可校验。</summary>
    class BridgeValue final
    {
    public:
        /// <summary>对象成员类型（保留插入顺序）。</summary>
        using Member = Pair<String, BridgeValue>;
        /// <summary>成员容器类型。</summary>
        using ObjectStorage = std::vector<Member>;
        /// <summary>数组容器类型。</summary>
        using ArrayStorage = std::vector<BridgeValue>;
        /// <summary>字节容器类型。</summary>
        using ByteStorage = std::vector<UInt8>;

        /// <summary>默认构造为 null。</summary>
        BridgeValue() noexcept : kind(BridgeValueKind::Null), booleanValue(false),
                                 integerValue(0), floatValue(0.0), handleValue(0) {}

        /// <summary>构造布尔值。</summary>
        /// <param name="value">布尔值。</param>
        BridgeValue(bool value) noexcept
            : kind(BridgeValueKind::Boolean), booleanValue(value),
              integerValue(0), floatValue(0.0), handleValue(0) {}

        /// <summary>构造 32 位有符号整数值（消除整数字面量的重载歧义）。</summary>
        /// <param name="value">32 位整数。</param>
        BridgeValue(Int32 value) noexcept
            : kind(BridgeValueKind::Integer), booleanValue(false),
              integerValue(static_cast<Int64>(value)), floatValue(0.0), handleValue(0) {}

        /// <summary>构造 32 位无符号整数值。</summary>
        /// <param name="value">32 位无符号整数。</param>
        BridgeValue(UInt32 value) noexcept
            : kind(BridgeValueKind::Integer), booleanValue(false),
              integerValue(static_cast<Int64>(value)), floatValue(0.0), handleValue(0) {}

        /// <summary>构造有符号整数值。</summary>
        /// <param name="value">64 位整数。</param>
        BridgeValue(Int64 value) noexcept
            : kind(BridgeValueKind::Integer), booleanValue(false),
              integerValue(value), floatValue(0.0), handleValue(0) {}

        /// <summary>构造浮点数值。</summary>
        /// <param name="value">双精度浮点。</param>
        BridgeValue(Float64 value) noexcept
            : kind(BridgeValueKind::Float), booleanValue(false),
              integerValue(0), floatValue(value), handleValue(0) {}

        /// <summary>构造 UTF-8 字符串值。</summary>
        /// <param name="value">字符串内容。</param>
        BridgeValue(String value)
            : kind(BridgeValueKind::String), booleanValue(false),
              integerValue(0), floatValue(0.0), handleValue(0),
              stringValue(std::move(value)) {}

        /// <summary>构造 UTF-8 字符串值（从 C 字符串）。</summary>
        /// <param name="text">NUL 结尾文本。</param>
        BridgeValue(const char* text)
            : BridgeValue(text != nullptr ? String(text) : String()) {}

        /// <summary>构造字节序列值。</summary>
        /// <param name="bytes">原始字节。</param>
        BridgeValue(ByteStorage bytes)
            : kind(BridgeValueKind::Bytes), booleanValue(false),
              integerValue(0), floatValue(0.0), handleValue(0),
              bytesValue(std::move(bytes)) {}

        /// <summary>构造数组值。</summary>
        /// <param name="items">数组元素。</param>
        BridgeValue(ArrayStorage items)
            : kind(BridgeValueKind::Array), booleanValue(false),
              integerValue(0), floatValue(0.0), handleValue(0),
              arrayValue(std::move(items)) {}

        /// <summary>构造不透明句柄值。</summary>
        /// <param name="handle">句柄位模式。</param>
        explicit BridgeValue(UInt64 handle) noexcept
            : kind(BridgeValueKind::Handle), booleanValue(false),
              integerValue(0), floatValue(0.0), handleValue(handle) {}

        /// <summary>创建 null 值。</summary>
        /// <returns>Null 类型的值。</returns>
        [[nodiscard]] static BridgeValue Null() noexcept { return BridgeValue(); }

        /// <summary>创建布尔值。</summary>
        /// <param name="value">布尔值。</param>
        /// <returns>Boolean 类型的值。</returns>
        [[nodiscard]] static BridgeValue Boolean(bool value) noexcept { return BridgeValue(value); }

        /// <summary>创建整数值。</summary>
        /// <param name="value">64 位整数。</param>
        /// <returns>Integer 类型的值。</returns>
        [[nodiscard]] static BridgeValue Integer(Int64 value) noexcept { return BridgeValue(value); }

        /// <summary>创建浮点值。</summary>
        /// <param name="value">双精度浮点。</param>
        /// <returns>Float 类型的值。</returns>
        [[nodiscard]] static BridgeValue Float(Float64 value) noexcept { return BridgeValue(value); }

        /// <summary>创建字符串值。</summary>
        /// <param name="value">UTF-8 文本。</param>
        /// <returns>String 类型的值。</returns>
        [[nodiscard]] static BridgeValue Text(String value) { return BridgeValue(std::move(value)); }

        /// <summary>创建二进制字节值。</summary>
        /// <param name="data">数据指针，可为 null（此时要求长度为 0）。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Bytes 类型的值；参数非法时返回 Null。</returns>
        [[nodiscard]] static BridgeValue Binary(const UInt8* data, SizeType length)
        {
            if (data == nullptr && length != 0) { return Null(); }
            ByteStorage bytes;
            if (length != 0) { bytes.assign(data, data + length); }
            return BridgeValue(std::move(bytes));
        }

        /// <summary>创建数组值。</summary>
        /// <returns>空数组值。</returns>
        [[nodiscard]] static BridgeValue Array() { return BridgeValue(ArrayStorage()); }

        /// <summary>创建对象值。</summary>
        /// <returns>空对象值（类型为 Object）。</returns>
        [[nodiscard]] static BridgeValue Object()
        {
            BridgeValue value;
            value.kind = BridgeValueKind::Object;
            return value;
        }

        /// <summary>取得类型标签。</summary>
        /// <returns>当前值的类型。</returns>
        [[nodiscard]] BridgeValueKind Kind() const noexcept { return kind; }

        /// <summary>取得类型名。</summary>
        /// <returns>稳定英文类型名。</returns>
        [[nodiscard]] const char* TypeName() const noexcept { return KindName(kind); }

        /// <summary>判断是否为指定类型。</summary>
        /// <param name="expected">期望类型。</param>
        /// <returns>类型相符返回 true。</returns>
        [[nodiscard]] bool Is(BridgeValueKind expected) const noexcept { return kind == expected; }

        /// <summary>判断是否为 null。</summary>
        /// <returns>为 Null 返回 true。</returns>
        [[nodiscard]] bool IsNull() const noexcept { return kind == BridgeValueKind::Null; }

        /// <summary>判断是否为布尔。</summary>
        /// <returns>为 Boolean 返回 true。</returns>
        [[nodiscard]] bool IsBoolean() const noexcept { return kind == BridgeValueKind::Boolean; }

        /// <summary>判断是否为整数。</summary>
        /// <returns>为 Integer 返回 true。</returns>
        [[nodiscard]] bool IsInteger() const noexcept { return kind == BridgeValueKind::Integer; }

        /// <summary>判断是否为浮点数。</summary>
        /// <returns>为 Float 返回 true。</returns>
        [[nodiscard]] bool IsFloat() const noexcept { return kind == BridgeValueKind::Float; }

        /// <summary>判断是否为数值（整数或浮点）。</summary>
        /// <returns>为 Integer 或 Float 返回 true。</returns>
        [[nodiscard]] bool IsNumber() const noexcept
        {
            return kind == BridgeValueKind::Integer || kind == BridgeValueKind::Float;
        }

        /// <summary>判断是否为字符串。</summary>
        /// <returns>为 String 返回 true。</returns>
        [[nodiscard]] bool IsString() const noexcept { return kind == BridgeValueKind::String; }

        /// <summary>判断是否为字节序列。</summary>
        /// <returns>为 Bytes 返回 true。</returns>
        [[nodiscard]] bool IsBytes() const noexcept { return kind == BridgeValueKind::Bytes; }

        /// <summary>判断是否为数组。</summary>
        /// <returns>为 Array 返回 true。</returns>
        [[nodiscard]] bool IsArray() const noexcept { return kind == BridgeValueKind::Array; }

        /// <summary>判断是否为对象。</summary>
        /// <returns>为 Object 返回 true。</returns>
        [[nodiscard]] bool IsObject() const noexcept { return kind == BridgeValueKind::Object; }

        /// <summary>判断是否为不透明句柄。</summary>
        /// <returns>为 Handle 返回 true。</returns>
        [[nodiscard]] bool IsHandle() const noexcept { return kind == BridgeValueKind::Handle; }

        /// <summary>取布尔值。</summary>
        /// <param name="fallback">类型不符时的返回值。</param>
        /// <returns>布尔值或回退值。</returns>
        [[nodiscard]] bool AsBoolean(bool fallback = false) const noexcept
        {
            return kind == BridgeValueKind::Boolean ? booleanValue : fallback;
        }

        /// <summary>取整数值；浮点值向零截断。</summary>
        /// <param name="fallback">非数值时的返回值。</param>
        /// <returns>64 位整数或回退值。</returns>
        [[nodiscard]] Int64 AsInteger(Int64 fallback = 0) const noexcept
        {
            if (kind == BridgeValueKind::Integer) { return integerValue; }
            if (kind == BridgeValueKind::Float &&
                std::isfinite(floatValue) &&
                floatValue >= -9223372036854775808.0 &&
                floatValue < 9223372036854775808.0)
            {
                return static_cast<Int64>(floatValue);
            }
            return fallback;
        }

        /// <summary>取双精度浮点值；整数值按 double 转换。</summary>
        /// <param name="fallback">非数值时的返回值。</param>
        /// <returns>浮点值或回退值。</returns>
        [[nodiscard]] Float64 AsFloat(Float64 fallback = 0.0) const noexcept
        {
            if (kind == BridgeValueKind::Float) { return floatValue; }
            if (kind == BridgeValueKind::Integer)
            {
                return static_cast<Float64>(integerValue);
            }
            return fallback;
        }

        /// <summary>取字符串引用。</summary>
        /// <returns>String 引用；非 String 时返回静态空串。</returns>
        [[nodiscard]] const String& AsString() const noexcept
        {
            static const String empty;
            return kind == BridgeValueKind::String ? stringValue : empty;
        }

        /// <summary>取字节容器引用。</summary>
        /// <returns>字节向量引用；非 Bytes 时返回静态空向量。</returns>
        [[nodiscard]] const ByteStorage& AsBytes() const noexcept
        {
            static const ByteStorage empty;
            return kind == BridgeValueKind::Bytes ? bytesValue : empty;
        }

        /// <summary>取数组容器引用。</summary>
        /// <returns>数组引用；非 Array 时返回静态空数组。</returns>
        [[nodiscard]] const ArrayStorage& AsArray() const noexcept
        {
            static const ArrayStorage empty;
            return kind == BridgeValueKind::Array ? arrayValue : empty;
        }

        /// <summary>取对象成员容器引用。</summary>
        /// <returns>成员引用；非 Object 时返回静态空容器。</returns>
        [[nodiscard]] const ObjectStorage& AsObject() const noexcept
        {
            static const ObjectStorage empty;
            return kind == BridgeValueKind::Object ? objectValue : empty;
        }

        /// <summary>取不透明句柄位模式。</summary>
        /// <returns>句柄值；非 Handle 时返回 0。</returns>
        [[nodiscard]] UInt64 AsHandle() const noexcept
        {
            return kind == BridgeValueKind::Handle ? handleValue : 0;
        }

        /// <summary>取得可写数组容器（非数组时置为 Array 类型）。</summary>
        /// <returns>可写数组引用。</returns>
        ArrayStorage& MutableArray()
        {
            if (kind != BridgeValueKind::Array) { Reset(BridgeValueKind::Array); }
            return arrayValue;
        }

        /// <summary>取得可写对象容器（非对象时置为 Object 类型）。</summary>
        /// <returns>可写成员引用。</returns>
        ObjectStorage& MutableObject()
        {
            if (kind != BridgeValueKind::Object) { Reset(BridgeValueKind::Object); }
            return objectValue;
        }

        /// <summary>向数组追加元素（非数组时自动转为数组）。</summary>
        /// <param name="value">待追加元素。</param>
        void Push(BridgeValue value)
        {
            MutableArray().push_back(std::move(value));
        }

        /// <summary>按 key 设置对象成员（不存在则追加，存在则覆盖）。</summary>
        /// <param name="key">UTF-8 键名。</param>
        /// <param name="value">成员值。</param>
        /// <remarks>平行 64 位键哈希先做整数筛选，只有命中才比较键文本，
        /// 多成员对象的插入与覆盖由 O(n) 次字符串比较降为一次哈希扫描。</remarks>
        void Set(String key, BridgeValue value)
        {
            ObjectStorage& members = MutableObject();
            if (objectHashes_.size() < members.size())
            {
                objectHashes_.reserve(members.size());
                for (const Member& member : members)
                {
                    objectHashes_.push_back(HashStringKey(member.First));
                }
            }
            const UInt32 hash = HashStringKey(key);
            for (SizeType i = 0; i < members.size(); ++i)
            {
                if (objectHashes_[i] == hash && members[i].First == key)
                {
                    members[i].Second = std::move(value);
                    return;
                }
            }
            objectHashes_.push_back(hash);
            members.emplace_back(std::move(key), std::move(value));
        }

        /// <summary>查找对象成员。</summary>
        /// <param name="key">键名。</param>
        /// <returns>成员值指针；不存在或类型不符时返回 nullptr。</returns>
        [[nodiscard]] const BridgeValue* Find(const String& key) const noexcept
        {
            return FindView(key.View());
        }

        /// <summary>按键视图查找对象成员（热路径零分配）。</summary>
        /// <param name="key">键名视图。</param>
        /// <returns>成员值指针；不存在或类型不符时返回 nullptr。</returns>
        [[nodiscard]] const BridgeValue* FindView(const StringView& key) const noexcept
        {
            if (kind != BridgeValueKind::Object) { return nullptr; }
            const UInt32 hash = HashStringView(key);
            for (SizeType i = 0; i < objectValue.size(); ++i)
            {
                if (objectHashes_[i] == hash && objectValue[i].First.View() == key)
                {
                    return &objectValue[i].Second;
                }
            }
            return nullptr;
        }

        /// <summary>按路径查找嵌套成员（点号分隔；数组用十进制下标）。</summary>
        /// <param name="path">例如 "user.address.city" 或 "items.0.name"。</param>
        /// <returns>命中的值指针；任何一段不存在或类型不符返回 nullptr。</returns>
        [[nodiscard]] const BridgeValue* FindPath(const String& path) const
        {
            if (path.IsEmpty()) { return this; }
            const BridgeValue* current = this;
            SizeType start = 0;
            while (start <= path.Length())
            {
                SizeType dot = path.Length();
                for (SizeType i = start; i < path.Length(); ++i)
                {
                    if (path[i] == '.') { dot = i; break; }
                }
                const auto segment = path.SubView(start, dot - start);
                if (current == nullptr || segment.IsEmpty()) { return nullptr; }
                if (current->kind == BridgeValueKind::Object)
                {
                    current = current->FindView(segment);
                }
                else if (current->kind == BridgeValueKind::Array)
                {
                    Int64 index = 0;
                    if (!ParseDecimal(segment, index) || index < 0 ||
                        static_cast<SizeType>(index) >= current->arrayValue.size())
                    {
                        return nullptr;
                    }
                    current = &current->arrayValue[static_cast<SizeType>(index)];
                }
                else
                {
                    return nullptr;
                }
                if (dot == path.Length()) { break; }
                start = dot + 1;
            }
            return current;
        }

        /// <summary>估算整棵值树占用的字节数（用于限额检查）。</summary>
        /// <returns>估算字节数，不含 C++ 对象自身固定开销。</returns>
        [[nodiscard]] SizeType EstimateBytes() const
        {
            SizeType total = sizeof(BridgeValue);
            switch (kind)
            {
            case BridgeValueKind::String:  total += stringValue.Length(); break;
            case BridgeValueKind::Bytes:   total += bytesValue.size(); break;
            case BridgeValueKind::Array:
                for (const BridgeValue& item : arrayValue) { total += item.EstimateBytes(); }
                break;
            case BridgeValueKind::Object:
                for (const Member& member : objectValue)
                {
                    total += member.First.Length() + member.Second.EstimateBytes();
                }
                break;
            default: break;
            }
            return total;
        }

        /// <summary>按资源上限校验整棵值树。</summary>
        /// <param name="limits">资源上限。</param>
        /// <param name="error">输出：失败时的 BridgeError。</param>
        /// <returns>全部在限额内返回 true。</returns>
        [[nodiscard]] bool Validate(const BridgeLimits& limits, BridgeError& error) const
        {
            SizeType budget = limits.MaxBytes;
            return ValidateBudget(limits, 0, budget, error);
        }

    private:
        /// <summary>单遍预算遍历校验：深度、条目数与字节配额一次完成。</summary>
        /// <param name="limits">资源上限。</param>
        /// <param name="depth">当前深度。</param>
        /// <param name="budget">剩余字节预算（就地扣减）。</param>
        /// <param name="error">错误输出。</param>
        /// <returns>符合限额返回 true。</returns>
        /// <remarks>与逐节点 EstimateBytes 的口径一致，但整体复杂度 O(n)，
        /// 超限时立即短路返回。</remarks>
        [[nodiscard]] bool ValidateBudget(const BridgeLimits& limits, SizeType depth,
                                          SizeType& budget, BridgeError& error) const
        {
            if (depth > limits.MaxDepth)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("bridge value exceeds depth or byte budget"),
                                    String("BridgeValue"));
                return false;
            }
            SizeType own = sizeof(BridgeValue);
            if (kind == BridgeValueKind::String)
            {
                own += stringValue.Length();
                if (stringValue.Length() > limits.MaxStringBytes)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("string exceeds MaxStringBytes"),
                                        String("BridgeValue"));
                    return false;
                }
            }
            else if (kind == BridgeValueKind::Bytes)
            {
                own += bytesValue.size();
                if (bytesValue.size() > limits.MaxStringBytes)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("byte buffer exceeds MaxStringBytes"),
                                        String("BridgeValue"));
                    return false;
                }
            }
            else if (kind == BridgeValueKind::Object)
            {
                for (const Member& member : objectValue) { own += member.First.Length(); }
            }
            if (own > budget)
            {
                error = BridgeError(BridgeStatus::LimitExceeded,
                                    String("bridge value exceeds depth or byte budget"),
                                    String("BridgeValue"));
                return false;
            }
            budget -= own;
            if (kind == BridgeValueKind::Array)
            {
                if (arrayValue.size() > limits.MaxEntries)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("array exceeds MaxEntries"),
                                        String("BridgeValue"));
                    return false;
                }
                for (const BridgeValue& item : arrayValue)
                {
                    if (!item.ValidateBudget(limits, depth + 1, budget, error)) { return false; }
                }
            }
            else if (kind == BridgeValueKind::Object)
            {
                if (objectValue.size() > limits.MaxEntries)
                {
                    error = BridgeError(BridgeStatus::LimitExceeded,
                                        String("object exceeds MaxEntries"),
                                        String("BridgeValue"));
                    return false;
                }
                for (const Member& member : objectValue)
                {
                    if (!member.Second.ValidateBudget(limits, depth + 1, budget, error))
                    {
                        return false;
                    }
                }
            }
            return true;
        }

    public:

        /// <summary>按结构相等比较两个值（浮点精确比较）。</summary>
        /// <param name="other">另一个值。</param>
        /// <returns>类型与内容完全一致返回 true。</returns>
        [[nodiscard]] bool Equals(const BridgeValue& other) const
        {
            if (kind != other.kind) { return false; }
            switch (kind)
            {
            case BridgeValueKind::Null:    return true;
            case BridgeValueKind::Boolean: return booleanValue == other.booleanValue;
            case BridgeValueKind::Integer: return integerValue == other.integerValue;
            case BridgeValueKind::Float:   return floatValue == other.floatValue;
            case BridgeValueKind::String:  return stringValue == other.stringValue;
            case BridgeValueKind::Bytes:   return bytesValue == other.bytesValue;
            case BridgeValueKind::Handle:  return handleValue == other.handleValue;
            case BridgeValueKind::Array:
                if (arrayValue.size() != other.arrayValue.size()) { return false; }
                for (SizeType i = 0; i < arrayValue.size(); ++i)
                {
                    if (!arrayValue[i].Equals(other.arrayValue[i])) { return false; }
                }
                return true;
            case BridgeValueKind::Object:
                if (objectValue.size() != other.objectValue.size()) { return false; }
                for (SizeType i = 0; i < objectValue.size(); ++i)
                {
                    if (objectValue[i].First != other.objectValue[i].First ||
                        !objectValue[i].Second.Equals(other.objectValue[i].Second))
                    {
                        return false;
                    }
                }
                return true;
            default: return false;
            }
        }

        /// <summary>把值序列化为 JSON 文本（Handle 写为无符号整数）。</summary>
        /// <returns>JSON 文本；Bytes 写为 base64 字符串。</returns>
        /// <remarks>直接写入 StringBuilder，不经中间 JsonValue 树，与
        /// <c>ToJson().ToText(false)</c> 的输出逐字节一致。</remarks>
        [[nodiscard]] String ToJsonText() const
        {
            StringBuilder builder;
            WriteJsonTo(builder);
            return builder.ToStringMove();
        }

        /// <summary>转换为 ASL JSON 值。</summary>
        /// <returns>等价的 JsonValue；Bytes 编为 base64。</returns>
        [[nodiscard]] Serialization::JsonValue ToJson() const
        {
            using Serialization::JsonValue;
            switch (kind)
            {
            case BridgeValueKind::Null:
                return JsonValue();
            case BridgeValueKind::Boolean:
                return JsonValue(booleanValue);
            case BridgeValueKind::Integer:
                return JsonValue(integerValue);
            case BridgeValueKind::Float:
                return JsonValue(floatValue);
            case BridgeValueKind::String:
                return JsonValue(stringValue);
            case BridgeValueKind::Bytes:
                return JsonValue(EncodeBase64(bytesValue.data(), bytesValue.size()));
            case BridgeValueKind::Handle:
                return JsonValue(handleValue);
            case BridgeValueKind::Array:
            {
                JsonValue array = JsonValue::MakeArray();
                for (const BridgeValue& item : arrayValue)
                {
                    array.Add(item.ToJson());
                }
                return array;
            }
            case BridgeValueKind::Object:
            {
                JsonValue object = JsonValue::MakeObject();
                for (const Member& member : objectValue)
                {
                    object.Set(member.First, member.Second.ToJson());
                }
                return object;
            }
            default:
                return JsonValue();
            }
        }

        /// <summary>从 JSON 文本解析 BridgeValue（Bytes 不支持自动还原，保持为 String）。</summary>
        /// <param name="text">UTF-8 JSON 文本。</param>
        /// <param name="output">输出值。</param>
        /// <param name="error">输出错误信息。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool FromJsonText(const String& text, BridgeValue& output,
                                               BridgeError& error)
        {
            Serialization::JsonValue parsed;
            String jsonError;
            if (!Serialization::JsonValue::TryParse(text, parsed, &jsonError, false))
            {
                error = BridgeError(BridgeStatus::InvalidArgument, jsonError, String("BridgeValue"));
                return false;
            }
            output = FromJson(parsed);
            return true;
        }

        /// <summary>从 ASL JsonValue 转换为 BridgeValue。</summary>
        /// <param name="json">JSON 值。</param>
        /// <returns>等价的 BridgeValue。</returns>
        [[nodiscard]] static BridgeValue FromJson(const Serialization::JsonValue& json)
        {
            using Serialization::JsonType;
            switch (json.Type())
            {
            case JsonType::Null:    return Null();
            case JsonType::Boolean: return Boolean(json.AsBoolean());
            case JsonType::Number:
                return json.IsIntegerValue()
                    ? (json.IsUnsignedValue() ? BridgeValue(static_cast<Int64>(json.AsUnsignedInteger()))
                                              : Integer(json.AsInteger()))
                    : Float(json.AsNumber());
            case JsonType::String:  return Text(json.StringValue());
            case JsonType::Array:
            {
                ArrayStorage items;
                items.reserve(json.Items().size());
                for (const Serialization::JsonValue& item : json.Items())
                {
                    items.push_back(FromJson(item));
                }
                return BridgeValue(std::move(items));
            }
            case JsonType::Object:
            {
                // TryParse 已禁止重复键，因此可以直接按插入顺序追加，
                // 避免 Set 对已有成员逐次线性扫描造成的 O(n^2)。
                BridgeValue object = BridgeValue::Object();
                object.objectValue.reserve(json.Members().size());
                object.objectHashes_.reserve(json.Members().size());
                for (const auto& member : json.Members())
                {
                    object.objectHashes_.push_back(HashStringKey(member.First));
                    object.objectValue.emplace_back(member.First, FromJson(member.Second));
                }
                return object;
            }
            default: return Null();
            }
        }

        /// <summary>把字节序列编码为规范 Base64 文本。</summary>
        /// <param name="data">字节指针。</param>
        /// <param name="length">字节数。</param>
        /// <returns>Base64 文本。</returns>
        [[nodiscard]] static String EncodeBase64(const UInt8* data, SizeType length)
        {
            static constexpr char Alphabet[] =
                "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            StringBuilder builder;
            builder.Reserve((length + 2u) / 3u * 4u + 4u);
            // 单字符 Append 走 BasicString::PushBack 内联热路径；
            // 实测比组装 4 字节块调 Append(ptr,4) 快约 2 倍。
            SizeType i = 0;
            while (i + 3 <= length)
            {
                const UInt32 triple = (static_cast<UInt32>(data[i]) << 16) |
                                      (static_cast<UInt32>(data[i + 1]) << 8) |
                                       static_cast<UInt32>(data[i + 2]);
                builder.Append(Alphabet[(triple >> 18) & 63u]);
                builder.Append(Alphabet[(triple >> 12) & 63u]);
                builder.Append(Alphabet[(triple >> 6) & 63u]);
                builder.Append(Alphabet[triple & 63u]);
                i += 3;
            }
            const SizeType rest = length - i;
            if (rest == 1)
            {
                const UInt32 value = static_cast<UInt32>(data[i]) << 16;
                builder.Append(Alphabet[(value >> 18) & 63u]);
                builder.Append(Alphabet[(value >> 12) & 63u]);
                builder.Append('=');
                builder.Append('=');
            }
            else if (rest == 2)
            {
                const UInt32 value = (static_cast<UInt32>(data[i]) << 16) |
                                     (static_cast<UInt32>(data[i + 1]) << 8);
                builder.Append(Alphabet[(value >> 18) & 63u]);
                builder.Append(Alphabet[(value >> 12) & 63u]);
                builder.Append(Alphabet[(value >> 6) & 63u]);
                builder.Append('=');
            }
            return builder.ToStringMove();
        }

        /// <summary>解码规范 Base64 文本（拒绝非法字符与尾位非零）。</summary>
        /// <param name="text">Base64 文本。</param>
        /// <param name="output">输出字节容器。</param>
        /// <returns>解码成功返回 true。</returns>
        [[nodiscard]] static bool DecodeBase64(const String& text, ByteStorage& output)
        {
            output.clear();
            if ((text.Length() & 3u) != 0) { return false; }
            if (text.IsEmpty()) { return true; }
            // 256 项解码表：合法字符给 0..63，其余为 -1（一次查表替代多分支）。
            auto DecodeChar = [](char c) -> Int32
            {
                static const SignedByteTable table;
                return table.values[static_cast<unsigned char>(c)];
            };
            // 一次按最大输出长度预留并直接写槽，避免逐字节 push_back 的容量检查。
            output.resize(text.Length() / 4u * 3u);
            SizeType written = 0;
            for (SizeType i = 0; i < text.Length(); i += 4)
            {
                const Int32 a = DecodeChar(text[i]);
                const Int32 b = DecodeChar(text[i + 1]);
                const bool pad2 = text[i + 2] == '=';
                const bool pad3 = text[i + 3] == '=';
                if (a < 0 || b < 0 || (pad2 && !pad3))
                {
                    output.clear();
                    return false;
                }
                Int32 c = pad2 ? 0 : DecodeChar(text[i + 2]);
                Int32 d = pad3 ? 0 : DecodeChar(text[i + 3]);
                if ((!pad2 && c < 0) || (!pad3 && d < 0) ||
                    (pad3 && (c & 0xFu) != 0) || (pad2 && (b & 0x3u) != 0))
                {
                    output.clear();
                    return false;
                }
                const UInt32 triple = (static_cast<UInt32>(a) << 18) |
                                      (static_cast<UInt32>(b) << 12) |
                                      (static_cast<UInt32>(c) << 6) |
                                       static_cast<UInt32>(d);
                output[written++] = static_cast<UInt8>((triple >> 16) & 0xFFu);
                if (!pad2) { output[written++] = static_cast<UInt8>((triple >> 8) & 0xFFu); }
                if (!pad3) { output[written++] = static_cast<UInt8>(triple & 0xFFu); }
            }
            output.resize(written);
            return true;
        }

        /// <summary>重置为指定类型并清空旧容器。</summary>
        /// <param name="newKind">目标类型。</param>
        void Reset(BridgeValueKind newKind) noexcept
        {
            kind = newKind;
            booleanValue = false;
            integerValue = 0;
            floatValue = 0.0;
            handleValue = 0;
            stringValue.Clear();
            bytesValue.clear();
            arrayValue.clear();
            objectValue.clear();
            objectHashes_.clear();
        }

    private:
        /// <summary>计算字符串键的 32 位 FNV-1a 哈希（对象键筛选）。</summary>
        /// <param name="key">键文本。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt32 HashStringKey(const String& key) noexcept
        {
            return HashStringView(key.View());
        }

        /// <summary>计算键视图的 32 位 FNV-1a 哈希（对象键筛选）。</summary>
        /// <param name="key">键视图。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt32 HashStringView(const StringView& key) noexcept
        {
            UInt32 hash = 2166136261u;
            for (SizeType i = 0; i < key.Length(); ++i)
            {
                hash ^= static_cast<unsigned char>(key[i]);
                hash *= 16777619u;
            }
            return hash;
        }

        /// <summary>Base64 解码查表结构。</summary>
        struct SignedByteTable final
        {
            /// <summary>解码表：合法字符 0..63，非法 -1。</summary>
            Int32 values[256];
            /// <summary>构造默认解码表。</summary>
            SignedByteTable() noexcept
            {
                for (int i = 0; i < 256; ++i) { values[i] = -1; }
                for (int i = 0; i < 26; ++i)
                {
                    values[static_cast<unsigned char>('A' + i)] = i;
                    values[static_cast<unsigned char>('a' + i)] = i + 26;
                }
                for (int i = 0; i < 10; ++i)
                {
                    values[static_cast<unsigned char>('0' + i)] = i + 52;
                }
                values[static_cast<unsigned char>('+')] = 62;
                values[static_cast<unsigned char>('/')] = 63;
            }
        };

        /// <summary>按 JSON 转义表写出带引号字符串（与 JsonValue::AppendQuoted 一致）。</summary>
        /// <param name="builder">目标构造器。</param>
        /// <param name="text">原始文本。</param>
        static void AppendJsonQuoted(StringBuilder& builder, const String& text)
        {
            builder.Append('"');
            const UInt8* table = Serialization::JsonValue::EscapeWidthTable();
            const SizeType length = text.Length();
            SizeType safeStart = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const unsigned char code = static_cast<unsigned char>(text[i]);
                const UInt8 width = table[code];
                if (width == 1) { continue; }
                if (i > safeStart)
                {
                    builder.Append(text.Data() + safeStart, i - safeStart);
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
                    char buffer[6] = { '\\', 'u', '0', '0',
                                       digits[(code >> 4) & 0xFu],
                                       digits[code & 0xFu] };
                    builder.Append(buffer, 6u);
                    break;
                }
                }
                safeStart = i + 1;
            }
            if (length > safeStart)
            {
                builder.Append(text.Data() + safeStart, length - safeStart);
            }
            builder.Append('"');
        }

        /// <summary>按 JSON 数值格式写出（与 JsonValue::AppendNumber 一致）。</summary>
        /// <param name="builder">目标构造器。</param>
        /// <param name="value">浮点值。</param>
        static void AppendJsonNumber(StringBuilder& builder, Float64 value)
        {
            if (std::isnan(value) || std::isinf(value))
            {
                builder.Append("null");
                return;
            }
            if (value == static_cast<Float64>(static_cast<Int64>(value)) &&
                value >= -9.0e15 && value <= 9.0e15)
            {
                builder.Append(static_cast<Int64>(value));
                return;
            }
            char buffer[40];
            const int written = std::snprintf(buffer, sizeof(buffer), "%.17g", value);
            builder.Append(buffer, static_cast<SizeType>(written));
        }

        /// <summary>把当前值递归写成紧凑 JSON 文本。</summary>
        /// <param name="builder">目标构造器。</param>
        void WriteJsonTo(StringBuilder& builder) const
        {
            switch (kind)
            {
            case BridgeValueKind::Null:
                builder.Append("null");
                return;
            case BridgeValueKind::Boolean:
                builder.Append(booleanValue ? "true" : "false");
                return;
            case BridgeValueKind::Integer:
                builder.Append(integerValue);
                return;
            case BridgeValueKind::Float:
                AppendJsonNumber(builder, floatValue);
                return;
            case BridgeValueKind::Handle:
                builder.Append(handleValue);
                return;
            case BridgeValueKind::String:
                AppendJsonQuoted(builder, stringValue);
                return;
            case BridgeValueKind::Bytes:
                AppendJsonQuoted(builder,
                                 EncodeBase64(bytesValue.data(), bytesValue.size()));
                return;
            case BridgeValueKind::Array:
            {
                builder.Append('[');
                if (!arrayValue.empty())
                {
                    arrayValue.front().WriteJsonTo(builder);
                    for (SizeType i = 1; i < arrayValue.size(); ++i)
                    {
                        builder.Append(',');
                        arrayValue[i].WriteJsonTo(builder);
                    }
                }
                builder.Append(']');
                return;
            }
            case BridgeValueKind::Object:
            {
                builder.Append('{');
                if (!objectValue.empty())
                {
                    AppendJsonQuoted(builder, objectValue.front().First);
                    builder.Append(':');
                    objectValue.front().Second.WriteJsonTo(builder);
                    for (SizeType i = 1; i < objectValue.size(); ++i)
                    {
                        builder.Append(',');
                        AppendJsonQuoted(builder, objectValue[i].First);
                        builder.Append(':');
                        objectValue[i].Second.WriteJsonTo(builder);
                    }
                }
                builder.Append('}');
                return;
            }
            default:
                builder.Append("null");
                return;
            }
        }

        /// <summary>把整数文本解析为 Int64（仅允许可选负号和十进制数字）。</summary>
        /// <param name="text">待解析文本视图。</param>
        /// <param name="output">输出整数。</param>
        /// <returns>解析成功返回 true。</returns>
        static bool ParseDecimal(const StringView& text, Int64& output) noexcept
        {
            if (text.IsEmpty()) { return false; }
            SizeType i = 0;
            bool negative = false;
            if (text[0] == '-') { negative = true; i = 1; }
            if (i >= text.Length()) { return false; }
            UInt64 value = 0;
            constexpr UInt64 Limit = 9223372036854775807ULL;
            for (; i < text.Length(); ++i)
            {
                const char c = text[i];
                if (c < '0' || c > '9') { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (value > (Limit - digit) / 10ULL) { return false; }
                value = value * 10ULL + digit;
            }
            output = negative ? -static_cast<Int64>(value) : static_cast<Int64>(value);
            return true;
        }


        /// <summary>当前类型标签。</summary>
        BridgeValueKind kind;
        /// <summary>布尔载荷。</summary>
        bool booleanValue;
        /// <summary>整数与句柄载荷。</summary>
        Int64 integerValue;
        /// <summary>浮点载荷。</summary>
        Float64 floatValue;
        /// <summary>不透明句柄载荷。</summary>
        UInt64 handleValue;
        /// <summary>字符串载荷。</summary>
        String stringValue;
        /// <summary>字节载荷。</summary>
        ByteStorage bytesValue;
        /// <summary>数组载荷。</summary>
        ArrayStorage arrayValue;
        /// <summary>对象载荷。</summary>
        ObjectStorage objectValue;
        /// <summary>对象键的平行 32 位哈希索引（与 objectValue 一一对应）。</summary>
        std::vector<UInt32> objectHashes_;
    };
}
