#pragma once

// ============================================================================
//  ASL/Collections/Array.h
//  Array<T, N> —— 编译期定长数组
//
//  与 std::array 的区别：
//    * 提供 AsSpan()，可与所有接受 Span 的算法无缝衔接
//    * 提供 Fill / Swap / Reverse 等成员函数
//    * 元素直接内联在对象里，零间接层、零分配
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "../Core/Utility.h"
#include "Span.h"
#include "SpecializedContainers.h"

#include <cstring>
#include <initializer_list>
#include <iterator>
#include <utility>

namespace ASL::Collections
{
    template <typename T, SizeType N>
    /// <summary>类型 <c>Array</c>：职责与用法见下列公开成员。</summary>
    class Array
    {
        static_assert(N > 0, "Array size must be greater than zero.");

    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType       = T;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType        = ASL::SizeType;
        /// <summary>别名 <c>DifferenceType</c>：等价于声明中的目标类型。</summary>
        using DifferenceType  = Pointer;
        /// <summary>别名 <c>Reference</c>：等价于声明中的目标类型。</summary>
        using Reference       = T&;
        /// <summary>别名 <c>ConstReference</c>：等价于声明中的目标类型。</summary>
        using ConstReference  = const T&;
        /// <summary>别名 <c>Pointer</c>：等价于声明中的目标类型。</summary>
        using Pointer         = T*;
        /// <summary>别名 <c>ConstPointer</c>：等价于声明中的目标类型。</summary>
        using ConstPointer    = const T*;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator        = T*;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator   = const T*;
        /// <summary>别名 <c>ReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ReverseIterator = std::reverse_iterator<Iterator>;
        /// <summary>别名 <c>ConstReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ConstReverseIterator = std::reverse_iterator<ConstIterator>;

    private:
        T elements[N];

    public:
        /// <summary>默认构造：平凡类型不初始化（与 std::array 语义一致），避免无用开销</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Array() noexcept
        {}

        /// <summary>提供 <c>Array</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="init">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Array(std::initializer_list<T> init)
        {
            SizeType count = (init.size() < N) ? init.size() : N;
            SizeType index = 0;
            for (const T& value : init)
            {
                if (index >= count)
                {
                    break;
                }
                elements[index] = value;
                ++index;
            }
            for (; index < N; ++index)
            {
                elements[index] = T();
            }
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Reference operator[](SizeType index) noexcept
        {
            return elements[index];
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] ConstReference operator[](SizeType index) const noexcept
        {
            return elements[index];
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Reference At(SizeType index) noexcept
        {
            return elements[index];
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstReference At(SizeType index) const noexcept
        {
            return elements[index];
        }

        /// <summary>提供 <c>Front</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Reference Front() noexcept
        {
            return elements[0];
        }

        /// <summary>提供 <c>Front</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstReference Front() const noexcept
        {
            return elements[0];
        }

        /// <summary>提供 <c>Back</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Reference Back() noexcept
        {
            return elements[N - 1];
        }

        /// <summary>提供 <c>Back</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] ConstReference Back() const noexcept
        {
            return elements[N - 1];
        }

        /// <summary>提供 <c>Data</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Pointer Data() noexcept
        {
            return elements;
        }

        /// <summary>提供 <c>Data</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstPointer Data() const noexcept
        {
            return elements;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static constexpr SizeType Count()noexcept
        {
            return N;
        }

        /// <summary>返回 <c>SizeInBytes</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static constexpr SizeType SizeInBytes() noexcept
        {
            return N * sizeof(T);
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsEmpty() noexcept
        {
            return N == 0;
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() noexcept
        {
            return elements;
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator Begin() const noexcept
        {
            return elements;
        }

        /// <summary>提供 <c>CBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return elements;
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() noexcept
        {
            return elements + N;
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator End() const noexcept
        {
            return elements + N;
        }

        /// <summary>提供 <c>CEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return elements + N;
        }

        /// <summary>提供 <c>RBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReverseIterator RBegin() noexcept
        {
            return ReverseIterator(End());
        }

        /// <summary>提供 <c>RBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstReverseIterator RBegin() const noexcept
        {
            return ConstReverseIterator(End());
        }

        /// <summary>提供 <c>REnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReverseIterator REnd() noexcept
        {
            return ReverseIterator(Begin());
        }

        /// <summary>提供 <c>REnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstReverseIterator REnd() const noexcept
        {
            return ConstReverseIterator(Begin());
        }

        /// <summary>用同一个值填满整个数组</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Fill(const T& value)
        {
            for (SizeType i = 0; i < N; ++i)
            {
                elements[i] = value;
            }
        }

        /// <summary>原地反转</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reverse() noexcept
        {
            for (SizeType i = 0; i < N / 2; ++i)
            {
                T temp = std::move(elements[i]);
                elements[i] = std::move(elements[N - 1 - i]);
                elements[N - 1 - i] = std::move(temp);
            }
        }

        /// <summary>逐元素交换</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Swap(Array& other) noexcept
        {
            for (SizeType i = 0; i < N; ++i)
            {
                T temp = std::move(elements[i]);
                elements[i] = std::move(other.elements[i]);
                other.elements[i] = std::move(temp);
            }
        }

        /// <summary>转为 Span 视图</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<T, N> AsSpan() noexcept
        {
            return Span<T, N>(elements, N);
        }

        /// <summary>提供 <c>AsSpan</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<const T, N> AsSpan() const noexcept
        {
            return Span<const T, N>(elements, N);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Array& other) const
        {
            for (SizeType i = 0; i < N; ++i)
            {
                if (!(elements[i] == other.elements[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Array& other) const
        {
            return !(*this == other);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const Array& other) const
        {
            for (SizeType i = 0; i < N; ++i)
            {
                if (elements[i] < other.elements[i])
                {
                    return true;
                }
                if (other.elements[i] < elements[i])
                {
                    return false;
                }
            }
            return false;
        }
    };

    template <typename T, SizeType N>
    /// <summary>逐元素交换两个数组</summary>
    /// <param name="lhs">其类型与用途由方法签名决定。</param>
    /// <param name="rhs">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    inline void Swap(Array<T, N>& lhs, Array<T, N>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Collections
