#pragma once

// ============================================================================
//  ASL/Dynamic/ExpandoObject.h
//  Dynamic 命名空间 —— 对应 System.Dynamic（ExpandoObject / DynamicObject /
//  IDynamicMetaObjectProvider 的静态扩展）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. C++ 没有 DLR，因此这里不做"运行期绑定表达式"，而是把 .NET 里
//     ExpandoObject 的实际用途——"可动态增删属性的字符串键值包"——直接实现：
//     属性就是键、值就是 Object（本库用 JsonValue 作为统一的值容器）。
//  2. 索引器 + TryGetMember/TrySetMember 这两个 .NET 名字都保留，
//     从 .NET 迁移过来的代码可以直接照抄。
//  3. DynamicObject 保留为基类（虚函数 TryGetMember / TrySetMember /
//     TryInvokeMember），子类可以自己决定怎么解析成员名。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/Dictionary.h"
#include "../Serialization/Json.h"
#include "../Runtime/Exceptions.h"

namespace ASL::Dynamic
{
    /// <summary>成员值统一用 JsonValue 承载（字符串 / 数字 / 布尔 / 嵌套对象都能放）</summary>
    using DynamicValue = Serialization::JsonValue;

    // ========================================================================
    //  DynamicObject
    // ========================================================================
    /// <summary>类型 <c>DynamicObject</c>：职责与用法见下列公开成员。</summary>
    class DynamicObject
    {
    public:
        /// <summary>提供 <c>~DynamicObject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~DynamicObject() = default;

        /// <summary>对应 DynamicObject.TryGetMember</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual bool TryGetMember(const String& name, DynamicValue& result) const
        {
            (void)name;
            (void)result;
            return false;
        }

        /// <summary>对应 DynamicObject.TrySetMember</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual bool TrySetMember(const String& name, const DynamicValue& value)
        {
            (void)name;
            (void)value;
            return false;
        }

        /// <summary>对应 DynamicObject.TryInvokeMember（无参版本）</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual bool TryInvokeMember(const String& name, DynamicValue& result)
        {
            (void)name;
            (void)result;
            return false;
        }

        /// <summary>对应 DynamicObject.GetDynamicMemberNames</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Collections::List<String> GetDynamicMemberNames() const
        {
            return Collections::List<String>();
        }
    };

    // ========================================================================
    //  ExpandoObject
    // ========================================================================
    /// <summary>类型 <c>ExpandoObject</c>：职责与用法见下列公开成员。</summary>
    class ExpandoObject : public DynamicObject
    {
    private:
        /// <summary>保存 <c>members</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Dictionary<String, DynamicValue> members;

    public:
        /// <summary>提供 <c>ExpandoObject</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ExpandoObject() = default;

        // --------------------------------------------------------------------
        // 属性访问
        // --------------------------------------------------------------------
        /// <summary>对应 ExpandoObject 的索引器（成员不存在时抛 KeyNotFoundException）</summary>
        [[nodiscard]] DynamicValue& operator[](const String& name)
        {
            DynamicValue* found = members.TryGetValue(name);
            if (found == nullptr)
            {
                Runtime::ThrowHelpers::ThrowKeyNotFound();
            }
            return *found;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="name">输入参数 <c>name</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] const DynamicValue& operator[](const String& name) const
        {
            const DynamicValue* found = members.TryGetValue(name);
            if (found == nullptr)
            {
                Runtime::ThrowHelpers::ThrowKeyNotFound();
            }
            return *found;
        }

        /// <summary>对应 IDictionary&lt;string, object&gt;.Add</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const String& name, const DynamicValue& value)
        {
            if (!members.TryAdd(name, value))
            {
                Runtime::ThrowHelpers::ThrowArgument("An item with the same key has already been added.", "key");
            }
        }

        /// <summary>
        /// 对应 IDictionary&lt;string, object&gt;.TryAdd / TryGetValue
        /// 右值重载：值被移动进成员表
        /// </summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const String& name, DynamicValue&& value)
        {
            if (!members.TryAdd(name, std::move(value)))
            {
                Runtime::ThrowHelpers::ThrowArgument("An item with the same key has already been added.", "key");
            }
        }

        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryAdd(const String& name, const DynamicValue& value)
        {
            return members.TryAdd(name, value);
        }

        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryAdd(const String& name, DynamicValue&& value)
        {
            return members.TryAdd(name, std::move(value));
        }

        /// <summary>尝试完成 <c>TryGetMember</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryGetMember(const String& name, DynamicValue& result) const override
        {
            const DynamicValue* found = members.TryGetValue(name);
            if (found == nullptr)
            {
                return false;
            }
            result = *found;
            return true;
        }

        /// <summary>尝试完成 <c>TrySetMember</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TrySetMember(const String& name, const DynamicValue& value) override
        {
            members.SetItem(name, value);
            return true;
        }

        /// <summary>尝试完成 <c>TrySetMember</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TrySetMember(const String& name, DynamicValue&& value)
        {
            members.SetItem(name, std::move(value));
            return true;
        }

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool ContainsKey(const String& name) const
        {
            return members.ContainsKey(name);
        }

        /// <summary>移除 <c>Remove</c> 对应的元素；元素不存在时的行为见实现说明。</summary>
        /// <param name="name">名称标识。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Remove(const String& name)
        {
            return members.Remove(name);
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Clear()
        {
            members.Clear();
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const
        {
            return members.Count();
        }

        /// <summary>获取 <c>GetDynamicMemberNames</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Collections::List<String> GetDynamicMemberNames() const override
        {
            Collections::List<String> names;
            for (auto iterator = members.Begin(); iterator != members.End(); ++iterator)
            {
                names.PushBack(iterator->First);
            }
            return names;
        }
    };

    // ========================================================================
    //  DynamicObjectExtensions —— 对应 System.Dynamic 的扩展方法
    // ========================================================================
    /// <summary>类型 <c>DynamicObjectExtensions</c>：职责与用法见下列公开成员。</summary>
    class DynamicObjectExtensions
    {
    public:
        /// <summary>等价于在 C# 里写 `dynamic d = ...; var v = d.Name;`</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static DynamicValue GetMember(const DynamicObject& target, const String& name)
        {
            DynamicValue result;
            if (!target.TryGetMember(name, result))
            {
                Runtime::ThrowHelpers::ThrowKeyNotFound();
            }
            return result;
        }

        /// <summary>等价于 `d.Name = value;`</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        static void SetMember(DynamicObject& target, const String& name, const DynamicValue& value)
        {
            if (!target.TrySetMember(name, value))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("The member is not settable on this object.");
            }
        }

        /// <summary>判断 <c>IsMemberDefined</c> 描述的条件是否成立。</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <param name="name">名称标识。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsMemberDefined(const DynamicObject& target, const String& name)
        {
            DynamicValue ignored;
            return target.TryGetMember(name, ignored);
        }
    };
}  // namespace ASL::Dynamic
