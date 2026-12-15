#pragma once

// ============================================================================
//  ASL/Core/Traits.h
//  类型特性、概念约束与编译期工具
//
//  设计要点：
//    * 提供 std 之外的语义特性，最重要的是 TriviallyRelocatable：
//      允许容器用 memmove 搬迁元素（std::string、ASL::List、智能指针等
//      都是“可平凡重定位”的，即使它们不是 trivially copyable）。
//    * 用户可通过特化 ASL::IsTriviallyRelocatable<T> 为自己的类型打标记。
// ============================================================================

#include "Types.h"

#include <iterator>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>

namespace ASL
{
    // ------------------------------------------------------------------------
    // 便捷别名
    // ------------------------------------------------------------------------
    template <typename T>
    /// <summary>别名 <c>RemoveRef</c>：等价于声明中的目标类型。</summary>
    using RemoveRef = typename std::remove_reference<T>::type;

    template <typename T>
    /// <summary>别名 <c>RemoveCv</c>：等价于声明中的目标类型。</summary>
    using RemoveCv = typename std::remove_cv<T>::type;

    template <typename T>
    /// <summary>别名 <c>RemoveCvRef</c>：等价于声明中的目标类型。</summary>
    using RemoveCvRef = RemoveCv<RemoveRef<T>>;

    template <typename T>
    /// <summary>别名 <c>Decay</c>：等价于声明中的目标类型。</summary>
    using Decay = typename std::decay<T>::type;

    template <bool Condition, typename T = void>
    /// <summary>别名 <c>EnableIf</c>：等价于声明中的目标类型。</summary>
    using EnableIf = typename std::enable_if<Condition, T>::type;

    // ------------------------------------------------------------------------
    // 平凡重定位（Trivially Relocatable）
    //
    // 若类型 T 满足：把对象按字节搬到另一地址（不调用移动构造/析构）后，
    // 语义与“移动构造 + 析构源对象”完全等价，则称 T 可平凡重定位。
    // 容器据此把元素搬迁优化为 memmove，是 List::Reallocate 的关键。
    // ------------------------------------------------------------------------
    template <typename T>
    /// <summary>类型 <c>IsTriviallyRelocatable</c>：职责与用法见下列公开成员。</summary>
    struct IsTriviallyRelocatable : std::bool_constant<
        std::is_trivially_move_constructible_v<T> && std::is_trivially_destructible_v<T>>
    {};

    template <typename T>
    /// <summary>保存 <c>IsTriviallyRelocatableV</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr bool IsTriviallyRelocatableV = IsTriviallyRelocatable<T>::value;

    /// <summary>用户侧打标记：可平凡重定位</summary>
    template <typename T>
    struct DeclareTriviallyRelocatable : std::true_type {};

    template <typename T>
    /// <summary>保存 <c>IsRelocatableV</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr bool IsRelocatableV = IsTriviallyRelocatableV<T>;

    // ------------------------------------------------------------------------
    // 零初始化安全：对象可否用 memset(0) 代替默认构造
    // ------------------------------------------------------------------------
    template <typename T>
    /// <summary>类型 <c>IsZeroInitializable</c>：职责与用法见下列公开成员。</summary>
    struct IsZeroInitializable
        : std::bool_constant<std::is_trivially_default_constructible_v<T> &&
                             std::is_trivially_destructible_v<T>>
    {};

    template <typename T>
    /// <summary>保存 <c>IsZeroInitializableV</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr bool IsZeroInitializableV = IsZeroInitializable<T>::value;

    // ------------------------------------------------------------------------
    // 字符类型判定（用于 CharTraits / 文本编码分派）
    // ------------------------------------------------------------------------
    template <typename T>
    /// <summary>类型 <c>IsCharacterType</c>：职责与用法见下列公开成员。</summary>
    struct IsCharacterType : std::false_type {};

    template <> struct IsCharacterType<char>     : std::true_type {};
    template <> struct IsCharacterType<wchar_t>  : std::true_type {};
    template <> struct IsCharacterType<char8_t>  : std::true_type {};
    template <> struct IsCharacterType<char16_t> : std::true_type {};
    template <> struct IsCharacterType<char32_t> : std::true_type {};
    template <> struct IsCharacterType<signed char>   : std::true_type {};
    template <> struct IsCharacterType<unsigned char> : std::true_type {};

    template <typename T>
    /// <summary>保存 <c>IsCharacterTypeV</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr bool IsCharacterTypeV = IsCharacterType<RemoveCv<T>>::value;

    // ------------------------------------------------------------------------
    // 概念约束（C++20）
    // ------------------------------------------------------------------------

    template <typename T>
    /// <summary>整型（含字符、布尔之外的所有整型）</summary>
    concept IntegralType = std::is_integral_v<RemoveCvRef<T>>;

    template <typename T>
    /// <summary>无符号整型</summary>
    concept UnsignedIntegralType = std::is_integral_v<RemoveCvRef<T>> && std::is_unsigned_v<RemoveCvRef<T>>;

    template <typename T>
    /// <summary>浮点型</summary>
    concept FloatingPointType = std::is_floating_point_v<RemoveCvRef<T>>;

    template <typename T>
    /// <summary>算术类型</summary>
    concept ArithmeticType = std::is_arithmetic_v<RemoveCvRef<T>>;

    template <typename T>
    /// <summary>可平凡拷贝：允许 memcpy 批量复制</summary>
    concept TriviallyCopyableType = std::is_trivially_copyable_v<RemoveCvRef<T>>;

    template <typename T>
    /// <summary>枚举类型</summary>
    concept EnumerationType = std::is_enum_v<RemoveCvRef<T>>;

    template <typename T>
    /// <summary>可平凡重定位：允许 memmove 批量搬迁</summary>
    concept RelocatableType = IsTriviallyRelocatableV<T>;

    /// <summary>前向迭代器</summary>
    template <typename T>
    concept ForwardIteratorType = std::is_convertible_v<
        typename std::iterator_traits<T>::iterator_category, std::forward_iterator_tag>;

    /// <summary>随机访问迭代器</summary>
    template <typename T>
    concept RandomAccessIteratorType = std::is_convertible_v<
        typename std::iterator_traits<T>::iterator_category, std::random_access_iterator_tag>;

    // ------------------------------------------------------------------------
    // 数值原语
    // ------------------------------------------------------------------------
    // Min / Max / Clamp / Abs / CeilLog2 / FloorLog2 已统一收进 ASL::Math
    // （Core/Math.h）：包成静态类后不再污染 ASL 命名空间，也不会和
    // std::min / std::max 抢重载。

    // ------------------------------------------------------------------------
    // 类型列表（反射 / 元组式元编程用）
    // ------------------------------------------------------------------------
    template <typename... Ts>
    /// <summary>类型 <c>TypeList</c>：职责与用法见下列公开成员。</summary>
    struct TypeList
    {
        /// <summary>保存 <c>Count</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Count = sizeof...(Ts);
    };

    template <typename T, typename... Ts>
    /// <summary>类型 <c>TypeList</c>：职责与用法见下列公开成员。</summary>
    struct TypeList<T, Ts...>
    {
        /// <summary>别名 <c>Head</c>：等价于声明中的目标类型。</summary>
        using Head = T;
        /// <summary>别名 <c>Tail</c>：等价于声明中的目标类型。</summary>
        using Tail = TypeList<Ts...>;
        /// <summary>保存 <c>Count</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Count = 1 + sizeof...(Ts);
    };

    /// <summary>判断 T 是否出现在类型列表中</summary>
    template <typename T, typename LinkedList>
    struct Contains;

    template <typename T>
    /// <summary>类型 <c>Contains</c>：职责与用法见下列公开成员。</summary>
    struct Contains<T, TypeList<>> : std::false_type {};

    template <typename T, typename Head, typename... Tail>
    /// <summary>类型 <c>Contains</c>：职责与用法见下列公开成员。</summary>
    struct Contains<T, TypeList<Head, Tail...>>
        : std::conditional_t<std::is_same_v<T, Head>, std::true_type, Contains<T, TypeList<Tail...>>>
    {};

    template <typename T, typename... Ts>
    /// <summary>保存 <c>ContainsV</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr bool ContainsV = Contains<T, TypeList<Ts...>>::value;

    /// <summary>判断 T 是否为 Ts... 之一</summary>
    template <typename T, typename... Ts>
    struct IsOneOf : std::bool_constant<(std::is_same_v<T, Ts> || ...)>
    {};

    template <typename T, typename... Ts>
    /// <summary>保存 <c>IsOneOfV</c> 的状态；类型与取值范围见声明。</summary>
    inline constexpr bool IsOneOfV = IsOneOf<T, Ts...>::value;

    // ------------------------------------------------------------------------
    // 函数签名萃取（反射模块用于提取参数 / 返回类型）
    // ------------------------------------------------------------------------
    template <typename F>
    struct FunctionTraits;

    template <typename R, typename... Args>
    /// <summary>类型 <c>FunctionTraits</c>：职责与用法见下列公开成员。</summary>
    struct FunctionTraits<R (*)(Args...)>
    {
        /// <summary>别名 <c>ReturnType</c>：等价于声明中的目标类型。</summary>
        using ReturnType = R;
        /// <summary>别名 <c>Arguments</c>：等价于声明中的目标类型。</summary>
        using Arguments = TypeList<Args...>;
        /// <summary>保存 <c>Arity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Arity = sizeof...(Args);
    };

    template <typename R, typename C, typename... Args>
    /// <summary>类型 <c>FunctionTraits</c>：职责与用法见下列公开成员。</summary>
    struct FunctionTraits<R (C::*)(Args...)>
    {
        /// <summary>别名 <c>ReturnType</c>：等价于声明中的目标类型。</summary>
        using ReturnType = R;
        /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
        using ClassType = C;
        /// <summary>别名 <c>Arguments</c>：等价于声明中的目标类型。</summary>
        using Arguments = TypeList<Args...>;
        /// <summary>保存 <c>Arity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Arity = sizeof...(Args);
    };

    template <typename R, typename C, typename... Args>
    /// <summary>类型 <c>FunctionTraits</c>：职责与用法见下列公开成员。</summary>
    struct FunctionTraits<R (C::*)(Args...) const>
    {
        /// <summary>别名 <c>ReturnType</c>：等价于声明中的目标类型。</summary>
        using ReturnType = R;
        /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
        using ClassType = C;
        /// <summary>别名 <c>Arguments</c>：等价于声明中的目标类型。</summary>
        using Arguments = TypeList<Args...>;
        /// <summary>保存 <c>Arity</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType Arity = sizeof...(Args);
    };

}  // namespace ASL
