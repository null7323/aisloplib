#pragma once

// ============================================================================
//  ASL/Core/Version.h
//  Version —— 对应 System.Version
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 四个分量都是 Int32，未指定时为 -1（.NET 同样用 -1 表示 Unset），
//     因此 `Version(1, 2)` 与 `Version(1, 2, 0)` 不相等，比较语义与 .NET 一致。
//  2. 比较顺序固定为 Major → Minor → Build → Revision，缺失分量按 -1 处理。
//  3. ToString(fieldCount) 支持 2/3/4 段输出，对应 .NET 的同名重载。
// ============================================================================

#include "Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"

#include <cstring>

namespace ASL
{
    /// <summary>类型 <c>Version</c>：职责与用法见下列公开成员。</summary>
    class Version final
    {
    public:
        /// <summary>未指定的分量</summary>
        static constexpr Int32 Unset = -1;

    private:
        /// <summary>保存 <c>major</c> 的状态；类型与取值范围见声明。</summary>
        Int32 major;
        /// <summary>保存 <c>minor</c> 的状态；类型与取值范围见声明。</summary>
        Int32 minor;
        /// <summary>保存 <c>build</c> 的状态；类型与取值范围见声明。</summary>
        Int32 build;
        /// <summary>保存 <c>revision</c> 的状态；类型与取值范围见声明。</summary>
        Int32 revision;

    public:
        /// <summary>提供 <c>Version</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Version() noexcept
            : major(0)
            , minor(0)
            , build(Unset)
            , revision(Unset)
        {}

        /// <summary>提供 <c>Version</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="majorValue">其类型与用途由方法签名决定。</param>
        /// <param name="minorValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Version(Int32 majorValue, Int32 minorValue) noexcept
            : major(majorValue)
            , minor(minorValue)
            , build(Unset)
            , revision(Unset)
        {}

        /// <summary>提供 <c>Version</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="majorValue">其类型与用途由方法签名决定。</param>
        /// <param name="minorValue">其类型与用途由方法签名决定。</param>
        /// <param name="buildValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Version(Int32 majorValue, Int32 minorValue, Int32 buildValue) noexcept
            : major(majorValue)
            , minor(minorValue)
            , build(buildValue)
            , revision(Unset)
        {}

        /// <summary>提供 <c>Version</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="majorValue">其类型与用途由方法签名决定。</param>
        /// <param name="minorValue">其类型与用途由方法签名决定。</param>
        /// <param name="buildValue">其类型与用途由方法签名决定。</param>
        /// <param name="revisionValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Version(Int32 majorValue, Int32 minorValue, Int32 buildValue, Int32 revisionValue) noexcept
            : major(majorValue)
            , minor(minorValue)
            , build(buildValue)
            , revision(revisionValue)
        {}

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Major</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Major() const noexcept { return major; }
        /// <summary>提供 <c>Minor</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Minor() const noexcept { return minor; }
        /// <summary>构造并返回 <c>Build</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Build() const noexcept { return build; }
        /// <summary>提供 <c>Revision</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Revision() const noexcept { return revision; }

        /// <summary>Revision 的高 16 位（对应 Version.MajorRevision）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int16 MajorRevision() const noexcept
        {
            return static_cast<Int16>(static_cast<UInt32>(revision) >> 16);
        }

        /// <summary>Revision 的低 16 位（对应 Version.MinorRevision）。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int16 MinorRevision() const noexcept
        {
            return static_cast<Int16>(static_cast<UInt16>(static_cast<UInt32>(revision)));
        }

        /// <summary>有效分量个数：2 / 3 / 4</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 FieldCount() const noexcept
        {
            if (build == Unset)
            {
                return 2;
            }
            return revision == Unset ? 3 : 4;
        }

        // --------------------------------------------------------------------
        // 比较
        // --------------------------------------------------------------------
        /// <summary>提供 <c>CompareTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 CompareTo(const Version& other) const noexcept
        {
            if (major != other.major)
            {
                return major < other.major ? -1 : 1;
            }
            if (minor != other.minor)
            {
                return minor < other.minor ? -1 : 1;
            }
            if (build != other.build)
            {
                return build < other.build ? -1 : 1;
            }
            if (revision != other.revision)
            {
                return revision < other.revision ? -1 : 1;
            }
            return 0;
        }

        /// <summary>提供 <c>Equals</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Equals(const Version& other) const noexcept
        {
            return major == other.major && minor == other.minor &&
                   build == other.build && revision == other.revision;
        }

        /// <summary>获取 <c>GetHashCode</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] constexpr SizeType GetHashCode() const noexcept
        {
            SizeType hash = static_cast<SizeType>(static_cast<UInt32>(major)) * 1000003u;
            hash ^= static_cast<SizeType>(static_cast<UInt32>(minor)) * 1000033u;
            hash ^= static_cast<SizeType>(static_cast<UInt32>(build + 1)) * 1000037u;
            hash ^= static_cast<SizeType>(static_cast<UInt32>(revision + 1)) * 1000039u;
            return hash;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const Version& other) const noexcept { return Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const Version& other) const noexcept { return !Equals(other); }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<(const Version& other) const noexcept { return CompareTo(other) < 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>(const Version& other) const noexcept { return CompareTo(other) > 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<=(const Version& other) const noexcept { return CompareTo(other) <= 0; }
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>=(const Version& other) const noexcept { return CompareTo(other) >= 0; }

        // --------------------------------------------------------------------
        // 文本
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            return ToString(FieldCount());
        }

        /// <summary>输出前 fieldCount 段（2 / 3 / 4）</summary>
        /// <param name="fieldCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString(Int32 fieldCount) const
        {
            if (fieldCount < 0 || fieldCount > 4)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("fieldCount");
            }

            StringBuilder builder;
            builder.Append(static_cast<Int64>(major));
            builder.Append('.');
            builder.Append(static_cast<Int64>(minor));
            if (fieldCount >= 3)
            {
                builder.Append('.');
                builder.Append(static_cast<Int64>(build));
            }
            if (fieldCount >= 4)
            {
                builder.Append('.');
                builder.Append(static_cast<Int64>(revision));
            }
            return builder.ToStringMove();
        }

        /// <summary>解析 "major[.minor[.build[.revision]]]"</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static Version Parse(const String& text)
        {
            Version result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析版本文本（视图版，零拷贝）。</summary>
        /// <param name="text">版本视图。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Version Parse(StringView text)
        {
            Version result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>解析版本文本（指针 + 长度，零分配）。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static Version Parse(const char* data, SizeType length)
        {
            Version result;
            if (!TryParse(data, length, result))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return result;
        }

        /// <summary>从输入构造或解析出 <c>Parse</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Version Parse(const char* text)
        {
            return Parse(text, text == nullptr ? 0 : std::strlen(text));
        }

        /// <summary>尝试完成 <c>TryParse</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] static bool TryParse(const String& text, Version& result)
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>解析 "major[.minor[.build[.revision]]]"（C 字符串版，不构造 <see cref="String"/>）。</summary>
        /// <param name="text">以 '\0' 结尾的版本文本。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const char* text, Version& result)
        {
            return text == nullptr ? false : TryParse(text, std::strlen(text), result);
        }

        /// <summary>解析版本的视图版（零拷贝）。</summary>
        /// <param name="text">版本视图。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, Version& result)
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>指针 + 长度核心：直接按索引扫描，零分配。</summary>
        /// <param name="data">文本起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const char* data, SizeType length, Version& result)
        {
            Int32 parts[4] = { 0, 0, Unset, Unset };
            Int32 partCount = 0;

            SizeType index = 0;
            while (index <= length)
            {
                SizeType start = index;
                while (index < length && data[index] != '.')
                {
                    ++index;
                }
                if (partCount >= 4)
                {
                    return false;
                }

                SizeType digitCount = index - start;
                if (digitCount == 0)
                {
                    return false;
                }
                Int64 value = 0;
                for (SizeType i = start; i < index; ++i)
                {
                    char digit = data[i];
                    if (digit < '0' || digit > '9')
                    {
                        return false;
                    }
                    value = value * 10 + (digit - '0');
                    if (value > 2147483647LL)
                    {
                        return false;
                    }
                }
                parts[partCount++] = static_cast<Int32>(value);
                ++index;   // 跨过 '.'
            }

            if (partCount < 2)
            {
                return false;
            }

            result = Version(parts[0], parts[1], parts[2], parts[3]);
            return true;
        }
    };
}  // namespace ASL
