#pragma once

// ============================================================================
//  ASL/Collections/Span.h
//  Span —— 连续内存的非拥有视图
//
//  零开销抽象：一个对象 = 指针 + 长度。用于把所有“数组参数”统一成
//  一个类型，同时保留编译期长度信息（Extent != DynamicExtent 时）。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Traits.h"
#include "SpecializedContainers.h"

#include <cstring>
#include <iterator>

namespace ASL::Collections
{
    /// <summary>动态长度标记</summary>
    inline constexpr SizeType DynamicExtent = static_cast<SizeType>(-1);

    template <typename T, SizeType Extent = DynamicExtent>
    /// <summary>类型 <c>Span</c>：职责与用法见下列公开成员。</summary>
    class Span
    {
    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType     = T;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType       = typename std::remove_cv<T>::type;
        /// <summary>别名 <c>SizeType</c>：等价于声明中的目标类型。</summary>
        using SizeType        = ASL::SizeType;
        /// <summary>别名 <c>Pointer</c>：等价于声明中的目标类型。</summary>
        using Pointer         = T*;
        /// <summary>别名 <c>ConstPointer</c>：等价于声明中的目标类型。</summary>
        using ConstPointer    = const T*;
        /// <summary>别名 <c>Reference</c>：等价于声明中的目标类型。</summary>
        using Reference       = T&;
        /// <summary>别名 <c>ConstReference</c>：等价于声明中的目标类型。</summary>
        using ConstReference  = const T&;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator        = T*;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator   = const T*;
        /// <summary>别名 <c>ReverseIterator</c>：等价于声明中的目标类型。</summary>
        using ReverseIterator = std::reverse_iterator<Iterator>;

        /// <summary>保存 <c>ExtentValue</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr SizeType ExtentValue = Extent;

    private:
        /// <summary>保存 <c>dataPointer</c> 的状态；类型与取值范围见声明。</summary>
        T* dataPointer;
        /// <summary>保存 <c>elementCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount;

    public:
        /// <summary>提供 <c>Span</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Span() noexcept
            : dataPointer(nullptr)
            , elementCount(0)
        {}

        /// <summary>提供 <c>Span</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Span(T* pointer, SizeType count) noexcept
            : dataPointer(pointer)
            , elementCount(count)
        {}

        /// <summary>提供 <c>Span</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Span(T* first, T* last) noexcept
            : dataPointer(first)
            , elementCount(static_cast<SizeType>(last - first))
        {}

        template <SizeType N>
        /// <summary>构造 <c>Span</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>T (&amp;array)[N]</c>。</param>
        Span(T (&array)[N]) noexcept
            : dataPointer(array)
            , elementCount(N)
        {}

        template <typename Container>
        /// <summary>从任何提供 Data() / Count() 的连续容器构造</summary>
        /// <param name="container">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Span(Container& container) noexcept
            : dataPointer(container.Data())
            , elementCount(container.Count())
        {}

        template <typename U, SizeType OtherExtent>
        /// <summary>提供 <c>Span</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Span(const Span<U, OtherExtent>& other) noexcept
            : dataPointer(other.Data())
            , elementCount(other.Count())
        {}

        /// <summary>提供 <c>Data</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T* Data() const noexcept
        {
            return dataPointer;
        }

        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return elementCount;
        }

        /// <summary>返回 <c>SizeInBytes</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType SizeInBytes() const noexcept
        {
            return elementCount * sizeof(T);
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return elementCount == 0;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Reference operator[](SizeType index) const
        {
            return dataPointer[index];
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Reference At(SizeType index) const
        {
            return dataPointer[index];
        }

        /// <summary>提供 <c>Front</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Reference Front() const
        {
            return dataPointer[0];
        }

        /// <summary>提供 <c>Back</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Reference Back() const
        {
            return dataPointer[elementCount - 1];
        }

        /// <summary>取子视图：从 offset 开始最多 count 个元素</summary>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Span<T, DynamicExtent> SubSpan(SizeType offset, SizeType count = DynamicExtent) const noexcept
        {
            if (offset >= elementCount)
            {
                return Span<T, DynamicExtent>();
            }
            SizeType remaining = elementCount - offset;
            SizeType actualCount = (count == DynamicExtent || count > remaining) ? remaining : count;
            return Span<T, DynamicExtent>(dataPointer + offset, actualCount);
        }

        /// <summary>前 count 个元素</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Span<T, DynamicExtent> First(SizeType count) const noexcept
        {
            return SubSpan(0, count);
        }

        /// <summary>后 count 个元素</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Span<T, DynamicExtent> Last(SizeType count) const noexcept
        {
            if (count >= elementCount)
            {
                return SubSpan(0, elementCount);
            }
            return SubSpan(elementCount - count, count);
        }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() const noexcept
        {
            return dataPointer;
        }

        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() const noexcept
        {
            return dataPointer + elementCount;
        }

        /// <summary>提供 <c>CBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept
        {
            return dataPointer;
        }

        /// <summary>提供 <c>CEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept
        {
            return dataPointer + elementCount;
        }

        /// <summary>提供 <c>RBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReverseIterator RBegin() const noexcept
        {
            return ReverseIterator(End());
        }

        /// <summary>提供 <c>REnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ReverseIterator REnd() const noexcept
        {
            return ReverseIterator(Begin());
        }

        /// <summary>按只读字节重新解释</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<const Byte, DynamicExtent> AsBytes() const noexcept
        {
            return Span<const Byte, DynamicExtent>(
                reinterpret_cast<const Byte*>(dataPointer), elementCount * sizeof(T));
        }

        /// <summary>按可写字节重新解释（仅非 const 元素可用）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<Byte, DynamicExtent> AsWritableBytes() const noexcept
        {
            return Span<Byte, DynamicExtent>(
                reinterpret_cast<Byte*>(dataPointer), elementCount * sizeof(T));
        }

        /// <summary>逐元素复制（长度不足时按较短者复制），返回实际复制的元素数</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SizeType CopyFrom(Span<const ValueType> source) noexcept
        {
            SizeType count = (source.Count() < elementCount) ? source.Count() : elementCount;
            if constexpr (std::is_trivially_copyable_v<ValueType>)
            {
                std::memcpy(static_cast<void*>(dataPointer),
                            static_cast<const void*>(source.Data()),
                            count * sizeof(ValueType));
            }
            else
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    dataPointer[i] = source[i];
                }
            }
            return count;
        }

        /// <summary>用 value 填满整个视图</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Fill(const ValueType& value) noexcept
        {
            for (SizeType i = 0; i < elementCount; ++i)
            {
                dataPointer[i] = value;
            }
        }

        // --------------------------------------------------------------------
        // 工厂：由指针 / 区间构造（等价于构造函数，便于在模板里做类型推导）
        // --------------------------------------------------------------------
        /// <summary>从输入构造或解析出 <c>From</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="pointer">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Span From(T* pointer, SizeType count) noexcept
        {
            return Span(pointer, count);
        }

        /// <summary>从输入构造或解析出 <c>From</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="first">其类型与用途由方法签名决定。</param>
        /// <param name="last">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Span From(T* first, T* last) noexcept
        {
            return Span(first, last);
        }
    };

}  // namespace ASL::Collections
