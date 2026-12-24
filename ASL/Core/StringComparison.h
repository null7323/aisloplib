#pragma once

// ============================================================================
//  ASL/Core/StringComparison.h
//  StringComparison / StringComparer —— 对应 System.StringComparison 与
//  System.StringComparer
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 枚举值与 .NET 保持一致（CurrentCulture = 0 … OrdinalIgnoreCase = 5），
//     方便把 .NET 代码逐行翻译过来。
//  2. 本库不依赖 ICU / 系统区域设置：Culture 系列目前与 Invariant 等价，
//     Ordinal 系列是逐字节（UTF-8 码点）比较——这是确定性最强的一档，
//     也是 .NET 里推荐的默认选择。
//  3. StringComparer 提供 Ordinal / OrdinalIgnoreCase / InvariantCulture /
//     InvariantCultureIgnoreCase 四个静态单例，可直接当作
//     EqualityComparer<String> 或 IComparer<String> 使用。
// ============================================================================

#include "Types.h"
#include "Interfaces.h"
#include "StringComparisonTypes.h"
#include "../String.h"

namespace ASL
{
    // StringComparison / StringSplitOptions / HasFlag / IsIgnoreCase /
    // FoldAsciiCase 都在 Core/StringComparisonTypes.h 里，本文件只管比较器实现。

    // ========================================================================
    //  StringComparer
    // ========================================================================
    /// <summary>类型 <c>StringComparer</c>：职责与用法见下列公开成员。</summary>
    class StringComparer : public IComparer<String>, public IEqualityComparer<String>
    {
    private:
        /// <summary>保存 <c>comparison</c> 的状态；类型与取值范围见声明。</summary>
        StringComparison comparison;

        /// <summary>提供 <c>StringComparer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr StringComparer(StringComparison mode) noexcept
            : comparison(mode)
        {}

    public:
        /// <summary>提供 <c>Ordinal</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr StringComparer Ordinal() noexcept
        {
            return StringComparer(StringComparison::Ordinal);
        }

        /// <summary>提供 <c>OrdinalIgnoreCase</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr StringComparer OrdinalIgnoreCase() noexcept
        {
            return StringComparer(StringComparison::OrdinalIgnoreCase);
        }

        /// <summary>提供 <c>InvariantCulture</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr StringComparer InvariantCulture() noexcept
        {
            return StringComparer(StringComparison::InvariantCulture);
        }

        /// <summary>提供 <c>InvariantCultureIgnoreCase</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr StringComparer InvariantCultureIgnoreCase() noexcept
        {
            return StringComparer(StringComparison::InvariantCultureIgnoreCase);
        }

        /// <summary>提供 <c>Mode</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr StringComparison Mode() const noexcept { return comparison; }

        /// <summary>判断 <c>IsIgnoreCase</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsIgnoreCase() const noexcept
        {
            return ASL::IsIgnoreCase(comparison);
        }

        // --------------------------------------------------------------------
        //  IComparer<String>
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Compare</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Compare(const String& x, const String& y) const override
        {
            SizeType common = (x.Length() < y.Length()) ? x.Length() : y.Length();
            for (SizeType i = 0; i < common; ++i)
            {
                unsigned char left = static_cast<unsigned char>(x[i]);
                unsigned char right = static_cast<unsigned char>(y[i]);
                if (ASL::IsIgnoreCase(comparison))
                {
                    left = static_cast<unsigned char>(FoldAsciiCase(static_cast<char>(left)));
                    right = static_cast<unsigned char>(FoldAsciiCase(static_cast<char>(right)));
                }
                if (left != right)
                {
                    return left < right ? -1 : 1;
                }
            }
            if (x.Length() == y.Length())
            {
                return 0;
            }
            return x.Length() < y.Length() ? -1 : 1;
        }

        // --------------------------------------------------------------------
        //  IEqualityComparer<String>
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool Equals(const String& x, const String& y) const override
        {
            return Compare(x, y) == 0;
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] SizeType GetHashCode(const String& value) const override
        {
            // FNV-1a（32 位）后按平台宽度扩展；忽略大小写时先折叠 ASCII
            UInt32 hash = 2166136261u;
            const SizeType valueLength = value.Length();
            for (SizeType i = 0; i < valueLength; ++i)
            {
                char character = value[i];
                if (ASL::IsIgnoreCase(comparison))
                {
                    character = FoldAsciiCase(character);
                }
                hash ^= static_cast<UInt32>(static_cast<unsigned char>(character));
                hash *= 16777619u;
            }
            return static_cast<SizeType>(hash);
        }

        /// <summary>便捷重载：直接对两个字符串做本比较器口径的相等判断</summary>
        /// <param name="x">横坐标（列）。</param>
        /// <param name="y">纵坐标（行）。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] bool Equals(const String& x, const char* y) const
        {
            return Equals(x, String(y));
        }
    };

    // ========================================================================
    //  字符串比较工具（String.Compare / String.Equals 的 StringComparison 重载靠它）
    // ========================================================================
    /// <summary>类型 <c>StringComparisonHelper</c>：职责与用法见下列公开成员。</summary>
    class StringComparisonHelper
    {
    public:
        /// <summary>提供 <c>Comparer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="comparison">比较规则（序数、文化或大小写敏感性）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static StringComparer Comparer(StringComparison comparison) noexcept
        {
            switch (comparison)
            {
                case StringComparison::OrdinalIgnoreCase:
                case StringComparison::CurrentCultureIgnoreCase:
                case StringComparison::InvariantCultureIgnoreCase:
                    return StringComparer::OrdinalIgnoreCase();
                default:
                    return StringComparer::Ordinal();
            }
        }

        /// <summary>String.Compare(a, b, comparison)</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="comparison">比较规则（序数、文化或大小写敏感性）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 Compare(const String& a, const String& b, StringComparison comparison)
        {
            return Comparer(comparison).Compare(a, b);
        }

        /// <summary>String.Equals(a, b, comparison)</summary>
        /// <param name="a">其类型与用途由方法签名决定。</param>
        /// <param name="b">其类型与用途由方法签名决定。</param>
        /// <param name="comparison">比较规则（序数、文化或大小写敏感性）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool Equals(const String& a, const String& b, StringComparison comparison)
        {
            return Comparer(comparison).Compare(a, b) == 0;
        }

        /// <summary>大小写不敏感的哈希（对应 String.GetHashCode(StringComparison)）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="comparison">比较规则（序数、文化或大小写敏感性）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType GetHashCode(const String& value, StringComparison comparison)
        {
            return Comparer(comparison).GetHashCode(value);
        }
    };
}  // namespace ASL
