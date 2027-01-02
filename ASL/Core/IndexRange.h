#pragma once

// ============================================================================
//  ASL/Core/IndexRange.h
//  Index / Range —— 对应 System.Index / System.Range
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. Index 可以从头（FromStart）或从尾（FromEnd）计数，从尾时 ^0 表示
//     "末尾之后"，^1 才是最后一个元素——与 .NET 完全一致。
//  2. Range 只组合两个 Index，不含长度；真正换算成 (offset, length) 需要
//     集合长度，所以由 GetOffsetAndLength(length) 完成，越界行为同 .NET
//     （抛 ArgumentOutOfRangeException）。
//  3. 供 Span / String / List 的切片重载使用。
// ============================================================================

#include "Types.h"
#include "../Runtime/Exceptions.h"

namespace ASL
{
    // ========================================================================
    //  Index
    // ========================================================================
    /// <summary>类型 <c>Index</c>：职责与用法见下列公开成员。</summary>
    class Index
    {
    private:
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        Int32 value;
        /// <summary>保存 <c>fromEnd</c> 的状态；类型与取值范围见声明。</summary>
        bool fromEnd;

        /// <summary>提供 <c>Index</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="indexValue">其类型与用途由方法签名决定。</param>
        /// <param name="end">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Index(Int32 indexValue, bool end) noexcept
            : value(indexValue)
            , fromEnd(end)
        {}

    public:
        /// <summary>提供 <c>Index</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Index() noexcept
            : value(0)
            , fromEnd(false)
        {}

        /// <summary>从尾计数（^.NET 的 ^n 写法）</summary>
        /// <param name="indexValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Index FromEnd(Int32 indexValue) noexcept
        {
            if (indexValue < 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("value");
            }
            return Index(indexValue, true);
        }

        /// <summary>从输入构造或解析出 <c>FromStart</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="indexValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Index FromStart(Int32 indexValue) noexcept
        {
            if (indexValue < 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("value");
            }
            return Index(indexValue, false);
        }

        /// <summary>Index.Start / Index.End（= ^0）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Index Start() noexcept { return Index(0, false); }
        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Index End() noexcept { return Index(0, true); }

        /// <summary>提供 <c>Value</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Value() const noexcept { return value; }
        /// <summary>判断 <c>IsFromEnd</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsFromEnd() const noexcept { return fromEnd; }

        /// <summary>换算成从头开始的偏移；超出 [0, length] 时抛异常</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr SizeType GetOffset(SizeType length) const
        {
            if (fromEnd)
            {
                if (static_cast<SizeType>(value) > length)
                {
                    Runtime::ThrowHelpers::ThrowArgumentOutOfRange("length");
                }
                return length - static_cast<SizeType>(value);
            }
            if (static_cast<SizeType>(value) > length)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("length");
            }
            return static_cast<SizeType>(value);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const Index& other) const noexcept
        {
            return value == other.value && fromEnd == other.fromEnd;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const Index& other) const noexcept
        {
            return !(*this == other);
        }
    };

    // ========================================================================
    //  Range
    // ========================================================================
    /// <summary>类型 <c>Range</c>：职责与用法见下列公开成员。</summary>
    class Range
    {
    public:
        /// <summary>GetOffsetAndLength 的返回值（对应 .NET 的 (int Offset, int Length) 元组）</summary>
        struct OffsetAndLength
        {
            /// <summary>保存 <c>Offset</c> 的状态；类型与取值范围见声明。</summary>
            SizeType Offset;
            /// <summary>保存 <c>Length</c> 的状态；类型与取值范围见声明。</summary>
            SizeType Length;
        };

    private:
        /// <summary>保存 <c>startIndex</c> 的状态；类型与取值范围见声明。</summary>
        Index startIndex;
        /// <summary>保存 <c>endIndex</c> 的状态；类型与取值范围见声明。</summary>
        Index endIndex;

    public:
        /// <summary>提供 <c>Range</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Range() noexcept
            : startIndex(Index::Start())
            , endIndex(Index::End())
        {}

        /// <summary>提供 <c>Range</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <param name="end">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Range(Index start, Index end) noexcept
            : startIndex(start)
            , endIndex(end)
        {}

        /// <summary>Range.All —— 整个集合</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Range All() noexcept { return Range(); }

        /// <summary>提供 <c>StartAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Range StartAt(Index start) noexcept
        {
            return Range(start, Index::End());
        }

        /// <summary>提供 <c>EndAt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="end">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Range EndAt(Index end) noexcept
        {
            return Range(Index::Start(), end);
        }

        /// <summary>提供 <c>Start</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Index Start() const noexcept { return startIndex; }
        /// <summary>提供 <c>End</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Index End() const noexcept { return endIndex; }

        /// <summary>提供 <c>WithStart</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="start">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Range WithStart(Index start) const noexcept { return Range(start, endIndex); }
        /// <summary>提供 <c>WithEnd</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="end">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Range WithEnd(Index end) const noexcept { return Range(startIndex, end); }

        /// <summary>换算成 (offset, length)；start &gt; end 时抛异常（同 .NET）</summary>
        /// <param name="length">长度（元素个数或字节数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] OffsetAndLength GetOffsetAndLength(SizeType length) const
        {
            SizeType start = startIndex.GetOffset(length);
            SizeType end = endIndex.GetOffset(length);
            if (start > end)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("length");
            }
            return OffsetAndLength{ start, end - start };
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const Range& other) const noexcept
        {
            return startIndex == other.startIndex && endIndex == other.endIndex;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const Range& other) const noexcept
        {
            return !(*this == other);
        }
    };
}  // namespace ASL
