#pragma once

// ============================================================================
//  ASL/Collections/ArraySegment.h
//  ArraySegment<T> —— 对应 System.ArraySegment<T>
//
//  设计要点
//  --------------------------------------------------------------------------
//  * 纯非拥有视图：只保存"底层数组首地址 + 总长度 + 区间起点 + 区间长度"，
//    不做引用计数、不引入 SharedPointer，构造/切片/拷贝都是常数开销。
//  * Array() 返回**整个**底层数组的 Span（.NET 语义），AsSpan() 返回当前
//    区间的 Span；索引器与 begin/end 都相对区间起点。
//  * 与 Span<T> 双向互通：可从 Span / List / 原生数组构造，也能隐式转成
//    Span<T>，因此现有接受 Span 的算法可以直接吃 ArraySegment。
//  * Equals 按 .NET 语义比较底层数组引用、Offset、Count（不是逐元素比较）；
//    需要逐元素相等时用 AsSpan() 配合算法。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Hash.h"
#include "../Runtime/Exceptions.h"
#include "Span.h"
#include "List.h"

#include <cstring>
#include <iterator>

namespace ASL::Collections
{
    template <typename T>
    /// <summary>类型 <c>ArraySegment</c>：职责与用法见下列公开成员。</summary>
    class ArraySegment
    {
    public:
        /// <summary>别名 <c>ElementType</c>：等价于声明中的目标类型。</summary>
        using ElementType    = T;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType      = typename std::remove_cv<T>::type;
        /// <summary>别名 <c>Pointer</c>：等价于声明中的目标类型。</summary>
        using Pointer        = T*;
        /// <summary>别名 <c>Reference</c>：等价于声明中的目标类型。</summary>
        using Reference      = T&;
        /// <summary>别名 <c>Iterator</c>：等价于声明中的目标类型。</summary>
        using Iterator       = T*;
        /// <summary>别名 <c>ConstIterator</c>：等价于声明中的目标类型。</summary>
        using ConstIterator  = const T*;

    private:
        /// <summary>保存 <c>underlying</c> 的状态；类型与取值范围见声明。</summary>
        T* underlying = nullptr;
        /// <summary>保存 <c>underlyingCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType underlyingCount = 0;
        /// <summary>保存 <c>segmentOffset</c> 的状态；类型与取值范围见声明。</summary>
        SizeType segmentOffset = 0;
        /// <summary>保存 <c>segmentCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType segmentCount = 0;

        /// <summary>保留底层数组总长度的构造（切片时用，Array() 才能返回完整数组）</summary>
        constexpr ArraySegment(T* array, SizeType totalCount, SizeType offset, SizeType count,
                               bool /* tag */) noexcept
            : underlying(array)
            , underlyingCount(totalCount)
            , segmentOffset(offset)
            , segmentCount(count)
        {}

    public:
        /// <summary>提供 <c>ArraySegment</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr ArraySegment() noexcept = default;

        /// <summary>整个数组作为一个区间</summary>
        /// <param name="array">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ArraySegment(T* array, SizeType count) noexcept
            : underlying(array)
            , underlyingCount(count)
            , segmentOffset(0)
            , segmentCount(count)
        {}

        /// <summary>
        /// 数组中的 [offset, offset + count) 区间。
        /// 原生指针不携带长度，所以底层数组长度按 offset+count 记；
        /// 若需要 Array() 返回更大的原始数组，请用 Span / List 构造。
        /// </summary>
        /// <param name="array">其类型与用途由方法签名决定。</param>
        /// <param name="offset">相对起始位置的偏移量。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr ArraySegment(T* array, SizeType offset, SizeType count) noexcept
            : underlying(array)
            , underlyingCount(offset + count)
            , segmentOffset(offset)
            , segmentCount(count)
        {}

        template <SizeType N>
        /// <summary>构造 <c>ArraySegment</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>T (&amp;array)[N]</c>。</param>
        ArraySegment(T (&array)[N]) noexcept
            : ArraySegment(array, N)
        {}

        /// <summary>提供 <c>ArraySegment</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArraySegment(const Span<T>& span) noexcept
            : ArraySegment(span.Data(), span.Count())
        {}

        /// <summary>提供 <c>ArraySegment</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="list">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ArraySegment(List<ValueType>& list) noexcept
            : ArraySegment(list.Data(), list.Count())
        {}

        /// <summary>提供 <c>Empty</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static ArraySegment Empty() noexcept { return ArraySegment(); }

        // ---- 属性 ----
        /// <summary>提供 <c>Array</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<T> Array() const noexcept
        {
            return Span<T>(underlying, underlyingCount);
        }

        /// <summary>提供 <c>Offset</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr SizeType Offset() const noexcept { return segmentOffset; }
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] constexpr SizeType Count() const noexcept { return segmentCount; }
        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsEmpty() const noexcept { return segmentCount == 0; }

        /// <summary>提供 <c>AsSpan</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<T> AsSpan() const noexcept
        {
            if (underlying == nullptr) { return Span<T>(); }
            return Span<T>(underlying + segmentOffset, segmentCount);
        }

        /// <summary>提供 <c>AsReadOnlySpan</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Span<const T> AsReadOnlySpan() const noexcept
        {
            if (underlying == nullptr) { return Span<const T>(); }
            return Span<const T>(underlying + segmentOffset, segmentCount);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] operator Span<T>() const noexcept { return AsSpan(); }

        // ---- 索引与迭代 ----
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="index">输入参数 <c>index</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Reference operator[](SizeType index) const
        {
            if (index >= segmentCount)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("ArraySegment: index is outside the segment."));
            }
            return underlying[segmentOffset + index];
        }

        /// <summary>提供 <c>At</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Reference At(SizeType index) const { return (*this)[index]; }
        /// <summary>提供 <c>Front</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Reference Front() const { return (*this)[0]; }
        /// <summary>提供 <c>Back</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Reference Back() const { return (*this)[segmentCount - 1]; }

        /// <summary>提供 <c>Begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator Begin() const noexcept
        {
            return underlying == nullptr ? nullptr : underlying + segmentOffset;
        }
        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator End() const noexcept
        {
            return underlying == nullptr ? nullptr : underlying + segmentOffset + segmentCount;
        }
        /// <summary>提供 <c>CBegin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CBegin() const noexcept { return Begin(); }
        /// <summary>提供 <c>CEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ConstIterator CEnd() const noexcept { return End(); }
        /// <summary>提供 <c>begin</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator begin() const noexcept { return Begin(); }
        /// <summary>提供 <c>end</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Iterator end() const noexcept { return End(); }

        // ---- 切片 ----
        /// <summary>提供 <c>Slice</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ArraySegment Slice(SizeType index) const
        {
            if (index > segmentCount)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("ArraySegment.Slice: index is outside the segment."));
            }
            return ArraySegment(underlying, underlyingCount,
                                segmentOffset + index, segmentCount - index, true);
        }

        /// <summary>提供 <c>Slice</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ArraySegment Slice(SizeType index, SizeType count) const
        {
            if (index > segmentCount || count > segmentCount - index)
            {
                ASL_THROW(Runtime::ArgumentOutOfRangeException,
                          String("ArraySegment.Slice: index/count is outside the segment."));
            }
            return ArraySegment(underlying, underlyingCount,
                                segmentOffset + index, count, true);
        }

        /// <summary>
        /// 对应 .NET 的 T[] ToArray()；ASL 的固定数组是 Array&lt;T,N&gt;（编译期长度），
        /// 运行期长度只能用 List&lt;T&gt;，所以返回 List&lt;T&gt;。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] List<ValueType> ToArray() const
        {
            List<ValueType> result(segmentCount);
            for (SizeType i = 0; i < segmentCount; ++i)
            {
                result[i] = underlying[segmentOffset + i];
            }
            return result;
        }

        /// <summary>提供 <c>ToList</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] List<ValueType> ToList() const { return ToArray(); }

        // ---- 比较 ----
        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const ArraySegment& other) const noexcept
        {
            return underlying == other.underlying
                && segmentOffset == other.segmentOffset
                && segmentCount == other.segmentCount;
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode() const noexcept
        {
            UInt64 hash = ::ASL::Hashing::Fnv1a64(&underlying, sizeof(underlying));
            ::ASL::Hashing::HashCombine(hash, static_cast<UInt64>(segmentOffset));
            ::ASL::Hashing::HashCombine(hash, static_cast<UInt64>(segmentCount));
            return static_cast<SizeType>(::ASL::Implementation::Mix64(hash));
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const ArraySegment& other) const noexcept
        {
            return Equals(other);
        }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const ArraySegment& other) const noexcept
        {
            return !Equals(other);
        }
    };

    template <typename T>
    /// <summary>对应 ArraySegment&lt;T&gt;.Empty 的便捷构造</summary>
    /// <param name="array">其类型与用途由方法签名决定。</param>
    /// <param name="count">元素个数。</param>
    /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
    [[nodiscard]] inline ArraySegment<T> MakeArraySegment(T* array, SizeType count) noexcept
    {
        return ArraySegment<T>(array, count);
    }
}  // namespace ASL::Collections

namespace ASL
{
    /// <summary>别名 <c>Collections::ArraySegment</c>：等价于声明中的目标类型。</summary>
    using Collections::ArraySegment;
}  // namespace ASL
