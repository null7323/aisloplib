#pragma once

// ============================================================================
//  ASL/Core/Tuple.h
//  元组（对应 System.Tuple 与 System.ValueTuple）
//
//  两者的差别（与 .NET 一致）
//  --------------------------------------------------------------------------
//    * Tuple<...>       —— 引用类型：堆上分配、按引用比较语义由 Equals 决定，
//                          元素只读（只暴露 Item1..ItemN）。
//    * ValueTuple<...>  —— 值类型：栈上分配、按值比较，元素可直接改写。
//                          C# 的 (int a, string b) 语法糖就是它。
//
//  C++ 侧为什么还要专门造一遍
//  --------------------------------------------------------------------------
//  std::tuple 的接口（std::get / std::tuple_size）与 .NET 的 Item1/Item2
//  不是一套命名，而本库的目标是让 .NET 代码能逐行迁移。这里只提供 .NET
//  侧的常用形态：Item1..Item4、Equals / GetHashCode / ToString、以及
//  1~4 元的 Create 工厂。元素数量超过 4 个时请直接用 std::tuple。
// ============================================================================

#include "Types.h"
#include "Hash.h"
#include "../String.h"

#include <cstdio>

namespace ASL
{
    namespace Implementation
    {
        template <typename T>
        /// <summary>把元素追加成 .NET 的 "(a, b, c)" 形式</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="isFirst">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void AppendTupleElement(StringBuilder& builder, const T& value, bool& isFirst)
        {
            if (!isFirst)
            {
                builder.Append(", ", 2);
            }
            isFirst = false;

            if constexpr (std::is_same_v<T, String>)
            {
                builder.Append(value);
            }
            else if constexpr (std::is_same_v<T, bool>)
            {
                builder.Append(value ? "True" : "False");
            }
            else if constexpr (std::is_integral_v<T> && std::is_signed_v<T>)
            {
                builder.Append(static_cast<Int64>(value));
            }
            else if constexpr (std::is_integral_v<T>)
            {
                char buffer[32] = {};
                std::snprintf(buffer, sizeof(buffer), "%llu",
                              static_cast<unsigned long long>(value));
                builder.Append(buffer);
            }
            else if constexpr (std::is_floating_point_v<T>)
            {
                builder.Append(static_cast<double>(value));
            }
            else if constexpr (std::is_pointer_v<T>)
            {
                builder.Append(value == nullptr ? "null" : "<object>");
            }
            else
            {
                builder.Append("<object>");
            }
        }

        template <typename T>
        /// <summary>单个元素的哈希：算术类型走数值哈希，字符串按内容，其余退化为 0</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline SizeType TupleElementHash(const T& value) noexcept
        {
            if constexpr (std::is_arithmetic_v<T>)
            {
                return static_cast<SizeType>(ASL::Hash<T>{}(value));
            }
            else if constexpr (std::is_same_v<T, String>)
            {
                return static_cast<SizeType>(Hashing::HashBytes(value.Data(), value.Length()));
            }
            else if constexpr (std::is_trivially_copyable_v<T> && std::is_pointer_v<T>)
            {
                return static_cast<SizeType>(ASL::Hash<T>{}(value));
            }
            else
            {
                return 0;   // 没有通用哈希约定的类型：按 .NET 的默认实现也不保证稳定
            }
        }

        /// <summary>把另一个对象的内容合并进当前对象；冲突处理见实现。</summary>
        /// <param name="seed">随机种子；相同种子产生可复现的序列。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline SizeType CombineTupleHash(SizeType seed, SizeType value) noexcept
        {
            UInt64 mixed = static_cast<UInt64>(seed);
            Hashing::HashCombine(mixed, static_cast<UInt64>(value));
            return static_cast<SizeType>(mixed);
        }
    }  // namespace Implementation

    // ========================================================================
    //  ValueTuple —— 值语义元组
    // ========================================================================
    template <typename... Ts>
    struct ValueTuple;

    template <typename T1>
    /// <summary>类型 <c>ValueTuple</c>：职责与用法见下列公开成员。</summary>
    struct ValueTuple<T1>
    {
        T1 Item1{};

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator==(const ValueTuple& other) const
        {
            return Item1 == other.Item1;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator!=(const ValueTuple& other) const
        {
            return !(*this == other);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append('(');
            bool first = true;
            Implementation::AppendTupleElement(builder, Item1, first);
            builder.Append(')');
            return builder.ToStringMove();
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const
        {
            return Implementation::TupleElementHash(Item1);
        }
    };

    template <typename T1, typename T2>
    /// <summary>类型 <c>ValueTuple</c>：职责与用法见下列公开成员。</summary>
    struct ValueTuple<T1, T2>
    {
        T1 Item1{};
        T2 Item2{};

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator==(const ValueTuple& other) const
        {
            return Item1 == other.Item1 && Item2 == other.Item2;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator!=(const ValueTuple& other) const
        {
            return !(*this == other);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append('(');
            bool first = true;
            Implementation::AppendTupleElement(builder, Item1, first);
            Implementation::AppendTupleElement(builder, Item2, first);
            builder.Append(')');
            return builder.ToStringMove();
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const
        {
            return Implementation::CombineTupleHash(Implementation::TupleElementHash(Item1),
                                            Implementation::TupleElementHash(Item2));
        }
    };

    template <typename T1, typename T2, typename T3>
    /// <summary>类型 <c>ValueTuple</c>：职责与用法见下列公开成员。</summary>
    struct ValueTuple<T1, T2, T3>
    {
        T1 Item1{};
        T2 Item2{};
        T3 Item3{};

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator==(const ValueTuple& other) const
        {
            return Item1 == other.Item1 && Item2 == other.Item2 && Item3 == other.Item3;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator!=(const ValueTuple& other) const
        {
            return !(*this == other);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append('(');
            bool first = true;
            Implementation::AppendTupleElement(builder, Item1, first);
            Implementation::AppendTupleElement(builder, Item2, first);
            Implementation::AppendTupleElement(builder, Item3, first);
            builder.Append(')');
            return builder.ToStringMove();
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const
        {
            return Implementation::CombineTupleHash(
                Implementation::CombineTupleHash(Implementation::TupleElementHash(Item1),
                                                 Implementation::TupleElementHash(Item2)),
                Implementation::TupleElementHash(Item3));
        }
    };

    template <typename T1, typename T2, typename T3, typename T4>
    /// <summary>类型 <c>ValueTuple</c>：职责与用法见下列公开成员。</summary>
    struct ValueTuple<T1, T2, T3, T4>
    {
        T1 Item1{};
        T2 Item2{};
        T3 Item3{};
        T4 Item4{};

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator==(const ValueTuple& other) const
        {
            return Item1 == other.Item1 && Item2 == other.Item2 && Item3 == other.Item3 &&
                   Item4 == other.Item4;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator!=(const ValueTuple& other) const
        {
            return !(*this == other);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append('(');
            bool first = true;
            Implementation::AppendTupleElement(builder, Item1, first);
            Implementation::AppendTupleElement(builder, Item2, first);
            Implementation::AppendTupleElement(builder, Item3, first);
            Implementation::AppendTupleElement(builder, Item4, first);
            builder.Append(')');
            return builder.ToStringMove();
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const
        {
            return Implementation::CombineTupleHash(
                Implementation::CombineTupleHash(Implementation::TupleElementHash(Item1),
                                                 Implementation::TupleElementHash(Item2)),
                Implementation::CombineTupleHash(Implementation::TupleElementHash(Item3),
                                                 Implementation::TupleElementHash(Item4)));
        }
    };

    template <typename T1>
    /// <summary>对应 ValueTuple.Create</summary>
    /// <param name="first">其类型与用途由方法签名决定。</param>
    /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
    [[nodiscard]] inline ValueTuple<T1> CreateValueTuple(T1 first)
    {
        return ValueTuple<T1>{ std::move(first) };
    }

    template <typename T1, typename T2>
    /// <summary>构造并返回 <c>CreateValueTuple</c> 描述的新实例或结果。</summary>
    /// <param name="first">其类型与用途由方法签名决定。</param>
    /// <param name="second">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline ValueTuple<T1, T2> CreateValueTuple(T1 first, T2 second)
    {
        return ValueTuple<T1, T2>{ std::move(first), std::move(second) };
    }

    template <typename T1, typename T2, typename T3>
    /// <summary>构造并返回 <c>CreateValueTuple</c> 描述的新实例或结果。</summary>
    /// <param name="first">其类型与用途由方法签名决定。</param>
    /// <param name="second">其类型与用途由方法签名决定。</param>
    /// <param name="third">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline ValueTuple<T1, T2, T3> CreateValueTuple(T1 first, T2 second, T3 third)
    {
        return ValueTuple<T1, T2, T3>{ std::move(first), std::move(second), std::move(third) };
    }

    // ========================================================================
    //  Tuple —— 引用语义元组（元素只读）
    // ========================================================================
    template <typename... Ts>
    class Tuple;

    template <typename T1>
    /// <summary>类型 <c>Tuple</c>：职责与用法见下列公开成员。</summary>
    class Tuple<T1>
    {
    private:
        /// <summary>保存 <c>first</c> 的状态；类型与取值范围见声明。</summary>
        T1 first;

    public:
        /// <summary>提供 <c>Tuple</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Tuple() = default;

        /// <summary>提供 <c>Tuple</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item1">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Tuple(T1 item1)
            : first(std::move(item1))
        {}

        /// <summary>提供 <c>Item1</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T1& Item1() const noexcept
        {
            return first;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const Tuple& other) const
        {
            return first == other.first;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator==(const Tuple& other) const
        {
            return Equals(other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator!=(const Tuple& other) const
        {
            return !Equals(other);
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const
        {
            return Implementation::TupleElementHash(first);
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append('(');
            bool isFirst = true;
            Implementation::AppendTupleElement(builder, first, isFirst);
            builder.Append(')');
            return builder.ToStringMove();
        }

        /// <summary>对应 Tuple.Create</summary>
        /// <param name="item1">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static Tuple Create(T1 item1)
        {
            return Tuple(std::move(item1));
        }
    };

    template <typename T1, typename T2>
    /// <summary>类型 <c>Tuple</c>：职责与用法见下列公开成员。</summary>
    class Tuple<T1, T2>
    {
    private:
        /// <summary>保存 <c>first</c> 的状态；类型与取值范围见声明。</summary>
        T1 first;
        /// <summary>保存 <c>second</c> 的状态；类型与取值范围见声明。</summary>
        T2 second;

    public:
        /// <summary>提供 <c>Tuple</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Tuple() = default;

        /// <summary>提供 <c>Tuple</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item1">其类型与用途由方法签名决定。</param>
        /// <param name="item2">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Tuple(T1 item1, T2 item2)
            : first(std::move(item1))
            , second(std::move(item2))
        {}

        /// <summary>提供 <c>Item1</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T1& Item1() const noexcept
        {
            return first;
        }

        /// <summary>提供 <c>Item2</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T2& Item2() const noexcept
        {
            return second;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const Tuple& other) const
        {
            return first == other.first && second == other.second;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator==(const Tuple& other) const
        {
            return Equals(other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator!=(const Tuple& other) const
        {
            return !Equals(other);
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const
        {
            return Implementation::CombineTupleHash(Implementation::TupleElementHash(first),
                                                Implementation::TupleElementHash(second));
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append('(');
            bool isFirst = true;
            Implementation::AppendTupleElement(builder, first, isFirst);
            Implementation::AppendTupleElement(builder, second, isFirst);
            builder.Append(')');
            return builder.ToStringMove();
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="item1">其类型与用途由方法签名决定。</param>
        /// <param name="item2">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Tuple Create(T1 item1, T2 item2)
        {
            return Tuple(std::move(item1), std::move(item2));
        }
    };

    template <typename T1, typename T2, typename T3>
    /// <summary>类型 <c>Tuple</c>：职责与用法见下列公开成员。</summary>
    class Tuple<T1, T2, T3>
    {
    private:
        /// <summary>保存 <c>first</c> 的状态；类型与取值范围见声明。</summary>
        T1 first;
        /// <summary>保存 <c>second</c> 的状态；类型与取值范围见声明。</summary>
        T2 second;
        /// <summary>保存 <c>third</c> 的状态；类型与取值范围见声明。</summary>
        T3 third;

    public:
        /// <summary>提供 <c>Tuple</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Tuple() = default;

        /// <summary>提供 <c>Tuple</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item1">其类型与用途由方法签名决定。</param>
        /// <param name="item2">其类型与用途由方法签名决定。</param>
        /// <param name="item3">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Tuple(T1 item1, T2 item2, T3 item3)
            : first(std::move(item1))
            , second(std::move(item2))
            , third(std::move(item3))
        {}

        /// <summary>提供 <c>Item1</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T1& Item1() const noexcept
        {
            return first;
        }

        /// <summary>提供 <c>Item2</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T2& Item2() const noexcept
        {
            return second;
        }

        /// <summary>提供 <c>Item3</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const T3& Item3() const noexcept
        {
            return third;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const Tuple& other) const
        {
            return first == other.first && second == other.second && third == other.third;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator==(const Tuple& other) const
        {
            return Equals(other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        bool operator!=(const Tuple& other) const
        {
            return !Equals(other);
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const
        {
            return Implementation::CombineTupleHash(
                Implementation::CombineTupleHash(Implementation::TupleElementHash(first),
                                                 Implementation::TupleElementHash(second)),
                Implementation::TupleElementHash(third));
        }

        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            StringBuilder builder;
            builder.Append('(');
            bool isFirst = true;
            Implementation::AppendTupleElement(builder, first, isFirst);
            Implementation::AppendTupleElement(builder, second, isFirst);
            Implementation::AppendTupleElement(builder, third, isFirst);
            builder.Append(')');
            return builder.ToStringMove();
        }

        /// <summary>构造并返回 <c>Create</c> 描述的新实例或结果。</summary>
        /// <param name="item1">其类型与用途由方法签名决定。</param>
        /// <param name="item2">其类型与用途由方法签名决定。</param>
        /// <param name="item3">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Tuple Create(T1 item1, T2 item2, T3 item3)
        {
            return Tuple(std::move(item1), std::move(item2), std::move(item3));
        }
    };
}  // namespace ASL
