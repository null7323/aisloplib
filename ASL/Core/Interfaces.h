#pragma once

// ============================================================================
//  ASL/Core/Interfaces.h
//  基础接口契约 —— 对应 System 命名空间里的 IComparable / IEquatable /
//  IComparer / IEqualityComparer / IProgress
//
//  刻意没有提供的：ICloneable / IFormattable / IServiceProvider。
//  .NET 里它们存在的理由（引用类型 + 反射 + 统一的 object 根）在 C++ 并不成立：
//  ICloneable 在 .NET 自身都被官方标注为“不建议实现”，C++ 侧拷贝构造/克隆
//  函数本来就够用；IFormattable 的 format/provider 依赖 Type 对象；
//  IServiceProvider 用 Type 定位服务，C++ 没有 Type。硬造只会多一层没人用的
//  虚函数。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 与 .NET 一样，这些是"能力契约"而不是带实现的基类：派生类只实现方法，
//     不继承任何状态，因此不会引入额外的对象布局开销（只有一个 vptr）。
//  2. 同时提供 Comparer<T> / EqualityComparer<T> 两个抽象基类 + Default()：
//     对应 .NET 的 `Comparer<T>.Default`、`EqualityComparer<T>.Default`。
//     Default() 返回的是函数内 static 单例，没有堆分配。
//  3. 泛型版本一律 `const T&` 传参（.NET 的 `T` 对引用类型本来就是引用，
//     对值类型按值传递反而更贵）。
// ============================================================================

#include "Types.h"
#include "Hash.h"
#include "../String.h"

#include <cstring>
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>

namespace ASL
{
    // ========================================================================
    //  IComparable<T> / IEquatable<T>
    // ========================================================================

    /// <summary>与 .NET `IComparable&lt;T&gt;` 对应：自身可与同类型比较，返回负 / 零 / 正</summary>
    template <typename T>
    class IComparable
    {
    public:
        /// <summary>提供 <c>~IComparable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IComparable() = default;

        /// <summary>提供 <c>CompareTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Int32 CompareTo(const T& other) const = 0;
    };

    /// <summary>与 .NET `IEquatable&lt;T&gt;` 对应：避免走装箱比较</summary>
    template <typename T>
    class IEquatable
    {
    public:
        /// <summary>提供 <c>~IEquatable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IEquatable() = default;

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual bool Equals(const T& other) const = 0;
    };

    // ========================================================================
    //  IComparer<T> / Comparer<T>
    // ========================================================================

    /// <summary>与 .NET `IComparer&lt;T&gt;` 对应：外部比较器，用于排序 / 有序容器</summary>
    template <typename T>
    class IComparer
    {
    public:
        /// <summary>提供 <c>~IComparer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IComparer() = default;

        /// <summary>提供 <c>Compare</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Int32 Compare(const T& x, const T& y) const = 0;
    };

    /// <summary>与 .NET `Comparer&lt;T&gt;` 对应：默认比较器的入口</summary>
    template <typename T>
    class Comparer : public IComparer<T>
    {
    public:
        /// <summary>提供 <c>Default</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const Comparer<T>& Default() noexcept
        {
            static const Comparer<T> instance;
            return instance;
        }

        /// <summary>提供 <c>Compare</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Compare(const T& x, const T& y) const override
        {
            return DefaultCompare(x, y, std::bool_constant<HasLess<T>::value>{});
        }

    private:
        template <typename U, typename = void>
        /// <summary>类型 <c>HasLess</c>：职责与用法见下列公开成员。</summary>
        struct HasLess : std::false_type {};

        template <typename U>
        /// <summary>类型 <c>HasLess</c>：职责与用法见下列公开成员。</summary>
        struct HasLess<U, std::void_t<decltype(std::declval<const U&>() < std::declval<const U&>())>>
            : std::true_type {};

        template <typename U>
        /// <summary>提供 <c>DefaultCompare</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <param name="true_type">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 DefaultCompare(const U& x, const U& y, std::true_type)
        {
            if (x < y)
            {
                return -1;
            }
            if (y < x)
            {
                return 1;
            }
            return 0;
        }

        template <typename U>
        /// <summary>提供 <c>DefaultCompare</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <param name="false_type">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Int32 DefaultCompare(const U& x, const U& y, std::false_type)
        {
            // 没有 operator< 的类型退回到 IComparable<T>
            if constexpr (std::is_base_of_v<IComparable<U>, U>)
            {
                return x.CompareTo(y);
            }
            else
            {
                return std::memcmp(&x, &y, sizeof(U)) < 0 ? -1 : (std::memcmp(&x, &y, sizeof(U)) > 0 ? 1 : 0);
            }
        }
    };

    // ========================================================================
    //  IEqualityComparer<T> / EqualityComparer<T>
    // ========================================================================

    /// <summary>与 .NET `IEqualityComparer&lt;T&gt;` 对应：哈希容器使用的相等比较</summary>
    template <typename T>
    class IEqualityComparer
    {
    public:
        /// <summary>提供 <c>~IEqualityComparer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IEqualityComparer() = default;

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] virtual bool Equals(const T& x, const T& y) const = 0;

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] virtual SizeType GetHashCode(const T& value) const = 0;
    };

    /// <summary>与 .NET `EqualityComparer&lt;T&gt;` 对应：默认相等比较器的入口</summary>
    template <typename T>
    class EqualityComparer : public IEqualityComparer<T>
    {
    public:
        /// <summary>提供 <c>Default</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static const EqualityComparer<T>& Default() noexcept
        {
            static const EqualityComparer<T> instance;
            return instance;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const T& x, const T& y) const override
        {
            if constexpr (std::is_base_of_v<IEquatable<T>, T>)
            {
                return x.Equals(y);
            }
            else
            {
                return x == y;
            }
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode(const T& value) const override
        {
            // 用本库的 Hash<T>（String / 指针 / 算术类型都有专门特化），
            // 而不是 std::hash —— 后者没有 String 的特化
            return static_cast<SizeType>(Hash<RemoveCvRef<T>>{}(value));
        }
    };

    /// <summary>
    /// 与 .NET `ReferenceEqualityComparer` 对应：按**对象身份**比较，而不是按值相等。
    /// 指针类型直接比较地址；其它类型比较对象地址（即"同一个实例"）。
    /// </summary>
    /// <typeparam name="T">要比较的类型。</typeparam>
    template <typename T>
    class ReferenceEqualityComparer : public IEqualityComparer<T>
    {
    public:
        /// <summary>共享实例（对应 .NET 的 ReferenceEqualityComparer.Instance）</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static const ReferenceEqualityComparer<T>& Instance() noexcept
        {
            static const ReferenceEqualityComparer<T> instance;
            return instance;
        }

        /// <summary>按对象身份判断相等</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>是同一对象（或同一指针值）时为 true。</returns>
        [[nodiscard]] bool Equals(const T& x, const T& y) const override
        {
            if constexpr (std::is_pointer_v<T>)
            {
                return x == y;
            }
            else
            {
                return std::addressof(x) == std::addressof(y);
            }
        }

        /// <summary>按对象地址取哈希（做一次 64 位混淆，避免对齐造成的低位聚集）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode(const T& value) const override
        {
            SizeType address = 0;
            if constexpr (std::is_pointer_v<T>)
            {
                address = reinterpret_cast<SizeType>(value);
            }
            else
            {
                address = reinterpret_cast<SizeType>(std::addressof(value));
            }
            UInt64 mixed = static_cast<UInt64>(address);
            mixed ^= mixed >> 33;
            mixed *= 0xFF51AFD7ED558CCDull;
            mixed ^= mixed >> 33;
            return static_cast<SizeType>(mixed);
        }
    };

    // ========================================================================
    //  IProgress<T>
    // ========================================================================

    /// <summary>与 .NET `IProgress&lt;T&gt;` 对应：进度回调（配合 ComponentModel::Progress&lt;T&gt; 使用）</summary>
    template <typename T>
    class IProgress
    {
    public:
        /// <summary>提供 <c>~IProgress</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~IProgress() = default;

        /// <summary>提供 <c>Report</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Report(const T& value) = 0;
    };
}  // namespace ASL
