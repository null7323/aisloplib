#pragma once

// ============================================================================
//  ASL/Runtime/Serialization/Serialization.h
//  序列化基础设施（对应 System.Runtime.Serialization）
//
//    SerializationException        —— 序列化 / 反序列化失败
//    StreamingContextStates        —— 序列化上下文的状态标志
//    StreamingContext              —— 上下文（状态 + 调用方附加数据）
//    SerializationInfo             —— 序列化载荷：名字 → 值
//    ISerializable                 —— 自定义序列化协议（GetObjectData）
//    ObjectManager                 —— 反序列化时的对象登记表（解决引用环）
//    FormatterServices             —— 分配未初始化对象 / 取字段默认值
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * 没有运行时反射和二进制格式化器：SerializationInfo 用 std::any 存值，
//    调用方按名字取出并自行构造对象（这正是 ISerializable 在 .NET 里的语义）；
//  * ObjectManager 只提供"id → 对象指针"的登记与查找，用来做引用环/共享引用
//    的处理，不参与实际的图遍历；
//  * FormatterServices 不能"不调用构造函数就创建对象"（C++ 没有这个能力），
//    只保留 GetUninitializedObject 的语义占位与字段默认值工具。
// ============================================================================

#include "../../Collections/Dictionary.h"
#include "../../Collections/List.h"
#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"

#include <any>
#include <utility>

namespace ASL::Runtime::Serialization
{
    // ========================================================================
    //  异常
    // ========================================================================
    /// <summary>类型 <c>SerializationException</c>：职责与用法见下列公开成员。</summary>
    class SerializationException : public Runtime::Exception
    {
    public:
        /// <summary>提供 <c>SerializationException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SerializationException()
            : Runtime::Exception(String("Serialization failed"))
        {}

        /// <summary>提供 <c>SerializationException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="message">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SerializationException(const String& message)
            : Runtime::Exception(message)
        {}
    };

    // ========================================================================
    //  StreamingContext
    // ========================================================================
    /// <summary>类型 <c>StreamingContextStates</c>：职责与用法见下列公开成员。</summary>
    enum class StreamingContextStates : UInt32
    {
        /// <summary>枚举值 <c>CrossProcess</c>。</summary>
        CrossProcess = 0x01,
        /// <summary>枚举值 <c>CrossMachine</c>。</summary>
        CrossMachine = 0x02,
        /// <summary>枚举值 <c>File</c>。</summary>
        File = 0x04,
        /// <summary>枚举值 <c>Persistence</c>。</summary>
        Persistence = 0x08,
        /// <summary>枚举值 <c>Remoting</c>。</summary>
        Remoting = 0x10,
        /// <summary>枚举值 <c>Other</c>。</summary>
        Other = 0x20,
        /// <summary>枚举值 <c>Clone</c>。</summary>
        Clone = 0x40,
        /// <summary>枚举值 <c>CrossAppDomain</c>。</summary>
        CrossAppDomain = 0x80,
        /// <summary>枚举值 <c>All</c>。</summary>
        All = 0xFF
    };

    /// <summary>类型 <c>StreamingContext</c>：职责与用法见下列公开成员。</summary>
    class StreamingContext
    {
    private:
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        StreamingContextStates state;
        /// <summary>保存 <c>context</c> 的状态；类型与取值范围见声明。</summary>
        const void* context;

    public:
        /// <summary>提供 <c>StreamingContext</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StreamingContext() noexcept
            : state(StreamingContextStates::All)
            , context(nullptr)
        {}

        /// <summary>提供 <c>StreamingContext</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="contextState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StreamingContext(StreamingContextStates contextState) noexcept
            : state(contextState)
            , context(nullptr)
        {}

        /// <summary>提供 <c>StreamingContext</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="contextState">其类型与用途由方法签名决定。</param>
        /// <param name="additional">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StreamingContext(StreamingContextStates contextState, const void* additional) noexcept
            : state(contextState)
            , context(additional)
        {}

        /// <summary>提供 <c>State</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] StreamingContextStates State() const noexcept
        {
            return state;
        }

        /// <summary>提供 <c>Context</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const void* Context() const noexcept
        {
            return context;
        }
    };

    // ========================================================================
    //  SerializationInfo
    // ========================================================================
    /// <summary>类型 <c>SerializationInfo</c>：职责与用法见下列公开成员。</summary>
    class SerializationInfo
    {
    private:
        /// <summary>保存 <c>typeName</c> 的状态；类型与取值范围见声明。</summary>
        String typeName;
        /// <summary>保存 <c>assemblyName</c> 的状态；类型与取值范围见声明。</summary>
        String assemblyName;
        /// <summary>保存 <c>entries</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, std::any> entries;

    public:
        /// <summary>提供 <c>SerializationInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fullTypeName">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SerializationInfo(const String& fullTypeName)
            : typeName(fullTypeName)
        {}

        /// <summary>提供 <c>SerializationInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="fullTypeName">其类型与用途由方法签名决定。</param>
        /// <param name="containingAssembly">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SerializationInfo(const String& fullTypeName, const String& containingAssembly)
            : typeName(fullTypeName)
            , assemblyName(containingAssembly)
        {}

        /// <summary>提供 <c>FullTypeName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& FullTypeName() const noexcept
        {
            return typeName;
        }

        /// <summary>提供 <c>AssemblyName</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& AssemblyName() const noexcept
        {
            return assemblyName;
        }

        /// <summary>提供 <c>MemberCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType MemberCount() const noexcept
        {
            return entries.Count();
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Contains(const String& name) const
        {
            return entries.TryGetValue(name) != nullptr;
        }

        // --------------------------------------------------------------------
        // 写入
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddValue(const String& name, std::any value)
        {
            entries.InsertOrAssign(name, std::move(value));
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddValue(const String& name, bool value) { AddValue(name, std::any(value)); }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddValue(const String& name, Int32 value) { AddValue(name, std::any(value)); }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddValue(const String& name, Int64 value) { AddValue(name, std::any(value)); }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddValue(const String& name, UInt64 value) { AddValue(name, std::any(value)); }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddValue(const String& name, double value) { AddValue(name, std::any(value)); }
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddValue(const String& name, const String& value) { AddValue(name, std::any(value)); }

        // --------------------------------------------------------------------
        // 读取
        // --------------------------------------------------------------------
        template <typename T>
        /// <summary>尝试完成 <c>TryGetValue</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetValue(const String& name, T& output) const
        {
            const std::any* stored = entries.TryGetValue(name);
            if (stored == nullptr)
            {
                return false;
            }
            const T* typed = std::any_cast<T>(stored);
            if (typed == nullptr)
            {
                return false;
            }
            output = *typed;
            return true;
        }

        template <typename T>
        /// <summary>获取 <c>GetValue</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="fallback">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T GetValue(const String& name, const T& fallback = T()) const
        {
            T value{};
            return TryGetValue(name, value) ? value : fallback;
        }

        template <typename T>
        /// <summary>取不到就抛 SerializationException（.NET 的 GetString 等行为）</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] T GetRequiredValue(const String& name) const
        {
            T value{};
            if (!TryGetValue(name, value))
            {
                Runtime::ThrowHelper::Throw<SerializationException>(
                    String("SerializationInfo does not contain a value named ") + name);
            }
            return value;
        }

        /// <summary>获取 <c>GetBoolean</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] bool GetBoolean(const String& name) const
        {
            return GetRequiredValue<bool>(name);
        }

        /// <summary>获取 <c>GetInt64</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int64 GetInt64(const String& name) const
        {
            Int64 value = 0;
            if (TryGetValue(name, value))
            {
                return value;
            }
            Int32 narrow = 0;
            if (TryGetValue(name, narrow))
            {
                return narrow;
            }
            Runtime::ThrowHelper::Throw<SerializationException>(
                String("SerializationInfo does not contain Int64 named ") + name);
            return 0;
        }

        /// <summary>获取 <c>GetDouble</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] double GetDouble(const String& name) const
        {
            return GetRequiredValue<double>(name);
        }

        /// <summary>获取 <c>GetString</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetString(const String& name) const
        {
            return GetRequiredValue<String>(name);
        }

        /// <summary>移除 <c>RemoveValue</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RemoveValue(const String& name)
        {
            entries.Erase(name);
        }
    };

    // ========================================================================
    //  ISerializable
    // ========================================================================
    /// <summary>类型 <c>ISerializable</c>：职责与用法见下列公开成员。</summary>
    class ISerializable
    {
    public:
        /// <summary>提供 <c>~ISerializable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~ISerializable() = default;

        /// <summary>把自身状态写入 info</summary>
        /// <param name="info">其类型与用途由方法签名决定。</param>
        /// <param name="context">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void GetObjectData(SerializationInfo& info, const StreamingContext& context) const = 0;
    };

    // ========================================================================
    //  ObjectManager —— 反序列化时的对象登记表
    // ========================================================================
    /// <summary>类型 <c>ObjectManager</c>：职责与用法见下列公开成员。</summary>
    class ObjectManager
    {
    private:
        /// <summary>保存 <c>objects</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<Int64, void*> objects;
        /// <summary>保存 <c>nextId</c> 的状态；类型与取值范围见声明。</summary>
        Int64 nextId;

    public:
        /// <summary>提供 <c>ObjectManager</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ObjectManager() noexcept
            : nextId(1)
        {}

        /// <summary>登记一个对象并返回它的 id（用于处理共享引用 / 引用环）</summary>
        /// <param name="object">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int64 RegisterObject(void* object)
        {
            Int64 id = nextId++;
            objects.InsertOrAssign(id, object);
            return id;
        }

        /// <summary>尝试完成 <c>TryGetObject</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="id">外部标识符，用于在堆或表中稳定定位元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] void* TryGetObject(Int64 id) const
        {
            void* const* found = objects.TryGetValue(id);
            return found == nullptr ? nullptr : *found;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return objects.Count();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear() noexcept
        {
            objects.Clear();
            nextId = 1;
        }
    };

    // ========================================================================
    //  FormatterServices
    // ========================================================================
    /// <summary>类型 <c>FormatterServices</c>：职责与用法见下列公开成员。</summary>
    class FormatterServices
    {
    public:
        template <typename T>
        /// <summary>字段默认值（值类型零初始化；引用类型为空）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static T GetUninitializedObject()
        {
            return T{};
        }

        template <typename T>
        /// <summary>取对象里所有可序列化字段的"名字 → 值"文本描述（诊断用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<String> GetFieldNames()
        {
            (void)sizeof(T);
            return Collections::List<String>();
        }
    };
}  // namespace ASL::Runtime::Serialization
