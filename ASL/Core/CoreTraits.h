#pragma once

#include "../Runtime/ThrowHelper.h"

// ============================================================================
//  ASL/Core/CoreTraits.h
//  类型特征与内省：StringComparisonTypes / TypeToken / HashCode / CallableTraits / StringInterner
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  五种都是编译期/类型层面的工具：字符串比较枚举、类型标识、哈希组合、可调用体签名推导、字符串驻留。共享 constexpr 与类型萃取。
//  （Features.h 是纯宏开关，不是类型，故不并入。）
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "Types.h"
#include "Traits.h"
#include "Hash.h"
#include "../Collections/Span.h"

#include <type_traits>
#include <utility>
#include <deque>
#include <stdexcept>
#include <string>
#include <string_view>
#include <unordered_map>

namespace ASL
{
    // ========================================================================
    //  //  ASL/Core/StringComparisonTypes.h
    //  //  StringComparison / StringSplitOptions —— 只有枚举，没有依赖
    //  //
    //  //  为什么要单独拆一个文件：
    //  //    String.h 需要这两个枚举来做 .NET 风格的重载（Equals / StartsWith /
    //  //    Split …），而 StringComparer（Core/StringComparison.h）又需要 String。
    //  //    把枚举单独放在这里，两边都能包含它，不形成头文件环。
    // ========================================================================


    /// <summary>与 System.StringComparison 对应（枚举值也一致）</summary>
    enum class StringComparison : Int32
    {
        /// <summary>枚举值 <c>CurrentCulture</c>。</summary>
        CurrentCulture = 0,
        /// <summary>枚举值 <c>CurrentCultureIgnoreCase</c>。</summary>
        CurrentCultureIgnoreCase = 1,
        /// <summary>枚举值 <c>InvariantCulture</c>。</summary>
        InvariantCulture = 2,
        /// <summary>枚举值 <c>InvariantCultureIgnoreCase</c>。</summary>
        InvariantCultureIgnoreCase = 3,
        /// <summary>枚举值 <c>Ordinal</c>。</summary>
        Ordinal = 4,
        /// <summary>枚举值 <c>OrdinalIgnoreCase</c>。</summary>
        OrdinalIgnoreCase = 5,
    };

    /// <summary>与 System.StringSplitOptions 对应</summary>
    enum class StringSplitOptions : Int32
    {
        /// <summary>枚举值 <c>None</c>。</summary>
        None = 0,
        /// <summary>枚举值 <c>RemoveEmptyEntries</c>。</summary>
        RemoveEmptyEntries = 1,
        /// <summary>枚举值 <c>TrimEntries</c>。</summary>
        TrimEntries = 2,
    };

    /// <summary>判断当前对象是否具有 <c>HasFlag</c> 描述的特征或成员。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <param name="flag">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] constexpr bool HasFlag(StringSplitOptions value, StringSplitOptions flag) noexcept
    {
        return (static_cast<Int32>(value) & static_cast<Int32>(flag)) != 0;
    }

    /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
    /// <param name="left">输入参数 <c>left</c>。</param>
    /// <param name="right">输入参数 <c>right</c>。</param>
    /// <returns>操作结果。</returns>
    [[nodiscard]] constexpr StringSplitOptions operator|(StringSplitOptions left, StringSplitOptions right) noexcept
    {
        return static_cast<StringSplitOptions>(static_cast<Int32>(left) | static_cast<Int32>(right));
    }

    /// <summary>该比较模式是否忽略大小写</summary>
    /// <param name="comparison">比较规则（序数、文化或大小写敏感性）。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] constexpr bool IsIgnoreCase(StringComparison comparison) noexcept
    {
        return comparison == StringComparison::OrdinalIgnoreCase ||
               comparison == StringComparison::CurrentCultureIgnoreCase ||
               comparison == StringComparison::InvariantCultureIgnoreCase;
    }

    /// <summary>把 ASCII 大写折成小写（.NET 的 Ordinal*IgnoreCase 在 ASCII 区间的行为）</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] constexpr char FoldAsciiCase(char value) noexcept
    {
        return (value >= 'A' && value <= 'Z') ? static_cast<char>(value - 'A' + 'a') : value;
    }

    // ========================================================================
    //  //  ASL/Core/TypeToken.h
    //  //  零 RTTI 的编译期类型标记
    //  //
    //  //  用途
    //  //  --------------------------------------------------------------------------
    //  //  在 -fno-rtti 构建、跨 DLL 边界、或只需要「类型是否相同」而不需要名字的
    //  //  场景里，typeid 不可用也没必要。本工具给每个类型一个唯一的编译期地址：
    //  //
    //  //      if (value.Tag() == TypeToken<MyType>()) { ... }
    //  //      TypeId id = TypeId::Of<MyType>();
    //  //      Dictionary<TypeId, Handler> handlers;
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * `TypeTag<T>::Value` 是 `inline static constexpr char`，常量初始化，
    //  //    没有函数局部静态的守卫变量，也没有运行时注册；取地址是链接期常量；
    //  //  * 模板实例按类型去重，因此同一类型在同一程序里地址唯一；
    //  //  * `TypeToken<T>()` 会剥掉 cv / 引用，避免 `T` 与 `const T&` 得到不同标记；
    //  //  * `TypeId` 是这个地址的值类型包装，可拷贝、可比较、可哈希、可放进
    //  //    有序或哈希容器。空标记用 `TypeId()` 表示。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  * 跨动态库边界时地址唯一性依赖链接器合并模板实例；若需要跨 DLL 稳定，
    //  //    请在公共头里显式实例化或改用字符串名字；
    //  //  * 没有名字、继承关系、大小等反射信息——这些应由 ASL::Reflection 提供。
    // ========================================================================


    /// <summary>每个类型一个唯一的常量地址。</summary>
    template <typename T>
    struct TypeTag
    {
        /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
        inline static constexpr char Value = 0;
    };

    /// <summary>取类型 T 的零 RTTI 标记（cv / 引用被剥离）。</summary>
    template <typename T>
    [[nodiscard]] constexpr const void* TypeToken() noexcept
    {
        return &TypeTag<RemoveCvRef<T>>::Value;
    }

    /// <summary>可比较、可哈希的类型标记值。</summary>
    class TypeId final
    {
    public:
        /// <summary>构造 <c>TypeId</c>：按参数初始化实例。</summary>
        constexpr TypeId() noexcept = default;
        /// <summary>构造 <c>TypeId</c>：按参数初始化实例。</summary>
        /// <param name="token">输入参数 <c>token</c>。</param>
        constexpr explicit TypeId(const void* token) noexcept : token(token) {}

        /// <summary>从类型构造。</summary>
        template <typename T>
        /// <summary>函数 <c>Of</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static constexpr TypeId Of() noexcept
        {
            return TypeId(TypeToken<T>());
        }

        /// <summary>从已有标记构造。</summary>
        [[nodiscard]] static constexpr TypeId FromToken(const void* value) noexcept
        {
            return TypeId(value);
        }

        /// <summary>函数 <c>Token</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr const void* Token() const noexcept { return token; }
        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return token == nullptr; }
        /// <summary>函数 <c>bool</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] explicit constexpr operator bool() const noexcept
        {
            return token != nullptr;
        }

        /// <summary>函数 <c>Hash</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt64 Hash() const noexcept
        {
            // 指针低位通常按对齐为 0，混合高位再乘黄金比例常数打散；
            // reinterpret_cast 不能用于常量求值，因此这里不标 constexpr。
            const auto raw = reinterpret_cast<NativeUnsignedInteger>(token);
            UInt64 value = static_cast<UInt64>(raw);
            value ^= value >> 33;
            value *= 0xFF51AFD7ED558CCDULL;
            value ^= value >> 33;
            return value;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator==(TypeId left, TypeId right) noexcept
        {
            return left.token == right.token;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] friend constexpr bool operator!=(TypeId left, TypeId right) noexcept
        {
            return left.token != right.token;
        }

        /// <summary>只用于有序容器的稳定偏序。</summary>
        [[nodiscard]] friend bool operator<(TypeId left, TypeId right) noexcept
        {
            return reinterpret_cast<NativeUnsignedInteger>(left.token) <
                   reinterpret_cast<NativeUnsignedInteger>(right.token);
        }

    private:
        const void* token = nullptr;
    };

    // ========================================================================
    //  //  ASL/Core/HashCode.h
    //  //  HashCode —— 对应 System.HashCode
    //  //
    //  //  设计要点
    //  //  --------------------------------------------------------------------------
    //  //  * 静态 Combine(...) 支持 1..8 个值；实例 Add / AddBytes 支持流式累加，
    //  //    ToHashCode() 得到最终结果。顺序敏感（a,b 与 b,a 不同）。
    //  //  * 单个值用 ASL::Hash<T> 取哈希，因此自定义类型只要特化 Hash<T> 就能用；
    //  //    Add(value, comparer) 也支持传入 StringComparer 这类带 GetHashCode 的
    //  //    比较器，或者直接传可调用对象。
    //  //  * .NET 用进程级随机种子，哈希值只在进程内稳定；ASL 这里刻意使用确定性
    //  //    种子，方便单元测试与可复现的持久化结构。返回 SizeType 而不是 int，与
    //  //    ASL 容器的 GetHashCode() 口径一致。
    // ========================================================================


    /// <summary>类型 <c>HashCode</c>：职责与用法见下列公开成员。</summary>
    class HashCode
    {
    private:
        /// <summary>保存 <c>accumulator</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 accumulator = 0xA0761D6478BD642Full;
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 elementCount = 0;

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddRaw(UInt64 value) noexcept
        {
            // 每次混入都带上序号，保证顺序敏感且不会因为 0 值而"消失"
            const UInt64 mixed = Implementation::Mix64(value ^ (GoldenRatio64 * (elementCount + 1)));
            Hashing::HashCombine(accumulator, mixed);
            accumulator = Implementation::Mix64(accumulator);
            ++elementCount;
        }

        template <typename Comparer, typename T, typename = void>
        /// <summary>类型 <c>HasGetHashCode</c>：职责与用法见下列公开成员。</summary>
        struct HasGetHashCode : std::false_type
        {};

        template <typename Comparer, typename T>
        /// <summary>类型 <c>HasGetHashCode</c>：职责与用法见下列公开成员。</summary>
        struct HasGetHashCode<Comparer, T,
            std::void_t<decltype(std::declval<const Comparer&>().GetHashCode(std::declval<const T&>()))>>
            : std::true_type
        {};

    public:
        /// <summary>提供 <c>HashCode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        constexpr HashCode() noexcept = default;

        template <typename T>
        /// <summary>混入一个值（用 ASL::Hash&lt;T&gt;）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Add(const T& value) noexcept
        {
            AddRaw(static_cast<UInt64>(Hash<std::decay_t<T>>{}(value)));
        }

        template <typename T, typename Comparer>
        /// <summary>混入一个值（用自定义比较器 / 哈希函数）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="comparer">自定义比较器。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Add(const T& value, Comparer&& comparer) noexcept
        {
            using C = std::decay_t<Comparer>;
            if constexpr (HasGetHashCode<C, T>::value)
            {
                AddRaw(static_cast<UInt64>(comparer.GetHashCode(value)));
            }
            else if constexpr (std::is_invocable_v<C&, const T&>)
            {
                AddRaw(static_cast<UInt64>(comparer(value)));
            }
            else
            {
                static_assert(HasGetHashCode<C, T>::value,
                              "HashCode::Add(value, comparer): comparer must provide "
                              "GetHashCode(value) or be callable with value");
            }
        }

        /// <summary>混入一段原始字节（对应 ReadOnlySpan&lt;byte&gt; 重载）</summary>
        /// <param name="bytes">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void AddBytes(Collections::Span<const Byte> bytes) noexcept
        {
            AddRaw(static_cast<UInt64>(bytes.Count()));
            if (!bytes.IsEmpty())
            {
                AddRaw(Hashing::MurmurHash64(bytes.Data(), bytes.Count(),
                                             accumulator ^ static_cast<UInt64>(bytes.Count())));
            }
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="data">其类型与用途由方法签名决定。</param>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddBytes(const void* data, SizeType length) noexcept
        {
            AddBytes(Collections::Span<const Byte>(static_cast<const Byte*>(data), length));
        }

        /// <summary>提供 <c>ToHashCode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] SizeType ToHashCode() const noexcept
        {
            const UInt64 finalValue = Implementation::Mix64(
                accumulator ^ (Hashing::Fnv1a64(&elementCount, sizeof(elementCount), 0)
                               * GoldenRatio64));
            return static_cast<SizeType>(finalValue ^ (finalValue >> 32));
        }

        template <typename... Args>
        /// <summary>对应 .NET 的 HashCode.Combine&lt;T1..T8&gt;（1..8 个参数）</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static SizeType Combine(const Args&... args) noexcept
        {
            static_assert(sizeof...(Args) >= 1 && sizeof...(Args) <= 8,
                          "HashCode::Combine supports 1..8 values; use Add() for more.");
            HashCode instance;
            (instance.Add(args), ...);
            return instance.ToHashCode();
        }
    };

    // ========================================================================
    //  //  ASL/Core/CallableTraits.h
    //  //  CallableTraits —— 任意可调用体的签名萃取（补齐 FunctionTraits 的空白）
    //  //
    //  //  与 Core/Traits.h::FunctionTraits 的分工
    //  //  --------------------------------------------------------------------------
    //  //    FunctionTraits  只覆盖函数指针与「非 const 成员函数指针」三种形态，
    //  //                    供反射模块使用；不碰它，避免改动既有使用点。
    //  //    CallableTraits  从零实现，覆盖函数类型 / 引用 / 指针 / noexcept /
    //  //                    成员函数指针（const、限定符）/ lambda / 仿函数 /
    //  //                    std::function，并额外给出 Signature、Arity、
    //  //                    IsNoexcept、ClassType 与 IsValid。
    //  //
    //  //  用法
    //  //  --------------------------------------------------------------------------
    //  //      auto lambda = [](Int32 a, const String& b) { return a + 1; };
    //  //      using Info = CallableTraits<decltype(lambda)>;
    //  //      static_assert(Info::Arity == 2);
    //  //      static_assert(std::is_same_v<Info::ReturnType, Int32>);
    //  //      static_assert(std::is_same_v<Info::Signature, Int32(Int32, const String&)>);
    //  //
    //  //      Delegate<CallableSignatureT<decltype(lambda)>> d = lambda;
    //  //
    //  //  约定
    //  //  --------------------------------------------------------------------------
    //  //  * 主模板 SFINAE 友好：不可调用类型得到 IsValid == false 与空的成员，
    //  //    而不是硬编译错误，方便在 requires / if constexpr 里探测；
    //  //  * 通用 lambda（operator() 是模板）无法萃取，IsValid == false；
    //  //    请显式指定签名；
    //  //  * 重载了 operator() 的仿函数同理。
    // ========================================================================


    namespace CallableTraitsDetail
    {
        /// <summary>按编译期下标取参数类型。</summary>
        template <SizeType Index, typename... Args>
        struct TypeListAt;

        template <typename Head, typename... Tail>
        /// <summary>类型 <c>TypeListAt</c>：职责与用法见下列公开成员。</summary>
        struct TypeListAt<0, Head, Tail...>
        {
            /// <summary>别名 <c>Type</c>：等价于声明中的目标类型。</summary>
            using Type = Head;
        };

        template <SizeType Index, typename Head, typename... Tail>
        /// <summary>类型 <c>TypeListAt</c>：职责与用法见下列公开成员。</summary>
        struct TypeListAt<Index, Head, Tail...> : TypeListAt<Index - 1, Tail...>
        {};

        template <typename R, bool Noexcept, typename... Args>
        /// <summary>类型 <c>SignatureInfo</c>：职责与用法见下列公开成员。</summary>
        struct SignatureInfo
        {
            /// <summary>别名 <c>ReturnType</c>：等价于声明中的目标类型。</summary>
            using ReturnType = R;
            /// <summary>别名 <c>Arguments</c>：等价于声明中的目标类型。</summary>
            using Arguments = TypeList<Args...>;
            /// <summary>别名 <c>Signature</c>：等价于声明中的目标类型。</summary>
            using Signature = R(Args...);
            static constexpr SizeType Arity = sizeof...(Args);
            /// <summary>字段 <c>IsNoexcept</c>：保存所属类型的状态。</summary>
            static constexpr bool IsNoexcept = Noexcept;
            /// <summary>字段 <c>IsValid</c>：保存所属类型的状态。</summary>
            static constexpr bool IsValid = true;

            template <SizeType Index>
            /// <summary>别名 <c>ArgumentAt</c>：等价于声明中的目标类型。</summary>
            using ArgumentAt = typename TypeListAt<Index, Args...>::Type;
        };

        template <typename T, typename = void>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation
        {
            /// <summary>字段 <c>IsValid</c>：保存所属类型的状态。</summary>
            static constexpr bool IsValid = false;
        };

        template <typename F>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<F, std::void_t<decltype(&F::operator())>>
            : Implementation<decltype(&F::operator())>
        {
            /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
            using ClassType = F;
        };

        // ---- 函数类型 / 引用 / 指针 ----
        template <typename R, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R(Args...), void> : SignatureInfo<R, false, Args...> {};

        template <typename R, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R(Args...) noexcept, void> : SignatureInfo<R, true, Args...> {};

        template <typename R, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (&)(Args...), void> : SignatureInfo<R, false, Args...> {};

        template <typename R, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (&)(Args...) noexcept, void> : SignatureInfo<R, true, Args...> {};

        template <typename R, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (*)(Args...), void> : SignatureInfo<R, false, Args...> {};

        template <typename R, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (*)(Args...) noexcept, void> : SignatureInfo<R, true, Args...> {};

        // ---- 成员函数指针（含 const 与 noexcept 组合） ----
        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (C::*)(Args...), void> : SignatureInfo<R, false, Args...>
        {
            /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
            using ClassType = C;
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (C::*)(Args...) const, void> : SignatureInfo<R, false, Args...>
        {
            /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
            using ClassType = C;
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (C::*)(Args...) noexcept, void> : SignatureInfo<R, true, Args...>
        {
            /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
            using ClassType = C;
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (C::*)(Args...) const noexcept, void>
            : SignatureInfo<R, true, Args...>
        {
            /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
            using ClassType = C;
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (C::*)(Args...)&, void> : SignatureInfo<R, false, Args...>
        {
            /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
            using ClassType = C;
        };

        template <typename R, typename C, typename... Args>
        /// <summary>类型 <c>Implementation</c>：职责与用法见下列公开成员。</summary>
        struct Implementation<R (C::*)(Args...) const&, void> : SignatureInfo<R, false, Args...>
        {
            /// <summary>别名 <c>ClassType</c>：等价于声明中的目标类型。</summary>
            using ClassType = C;
        };
    }

    /// <summary>任意可调用体的签名信息；不可萃取时 IsValid == false。</summary>
    template <typename F>
    struct CallableTraits : CallableTraitsDetail::Implementation<RemoveCvRef<F>>
    {};

    /// <summary>可调用体的函数签名类型（如 Int32(Int32)）。</summary>
    template <typename F>
    using CallableSignatureT = typename CallableTraits<F>::Signature;

    /// <summary>可调用体是否可被萃取出唯一签名。</summary>
    template <typename F>
    inline constexpr bool IsSignatureExtractableV = CallableTraits<F>::IsValid;

    // ========================================================================
    //  StringInterner
    // ========================================================================


    /// <summary>类型 <c>StringInterner</c>：职责与用法见下列公开成员。</summary>
    class StringInterner
    {
    private:
        std::deque<std::string> strings;
        std::unordered_map<std::string, UInt32> ids;

    public:
        /// <summary>函数 <c>Intern</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] UInt32 Intern(std::string_view value)
        {
            auto found = ids.find(std::string(value));
            if (found != ids.end())
            {
                return found->second;
            }
            if (strings.size() > static_cast<SizeType>((std::numeric_limits<UInt32>::max)()))
            {
                Runtime::ThrowHelper::Throw<std::length_error>("StringInterner exhausted UInt32 IDs");
            }

            UInt32 id = static_cast<UInt32>(strings.size());
            strings.emplace_back(value.data(), value.size());
            try
            {
                ids.emplace(strings.back(), id);
            }
            catch (...)
            {
                strings.pop_back();
                throw;
            }
            return id;
        }

        /// <summary>函数 <c>TryGetId</c>：按参数完成对应操作。</summary>
        /// <param name="value">输入参数 <c>value</c>。</param>
        /// <param name="id">输入参数 <c>id</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool TryGetId(std::string_view value, UInt32& id) const
        {
            auto found = ids.find(std::string(value));
            if (found == ids.end())
            {
                return false;
            }
            id = found->second;
            return true;
        }

        /// <summary>函数 <c>View</c>：按参数完成对应操作。</summary>
        /// <param name="id">输入参数 <c>id</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] std::string_view View(UInt32 id) const noexcept
        {
            return id < strings.size() ? std::string_view(strings[id].data(), strings[id].size()) : std::string_view();
        }

        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return strings.size();
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept
        {
            ids.clear();
            strings.clear();
        }
    };

}  // namespace ASL
