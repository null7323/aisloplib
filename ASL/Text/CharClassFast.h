// ============================================================================
//  ASL/Text/CharClassFast.h
//  ASCII 字符类别 256 项位掩码表与批量扫描
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  词法分析、字段名校验与标识符扫描常要同时询问多个字符类别。逐字符调用
//  IsDigit/IsLetter/IsWhiteSpace 会反复做范围分支；本文件把 9 类常用 ASCII
//  属性预编译进一张 256 项 UInt16 位图，单次查表即可判断任意属性组合，
//  并提供 Count/HasAll/FindFirst 等批量扫描，全部零分配。
// ============================================================================
#ifndef ASL_TEXT_CHARCLASSFAST_H
#define ASL_TEXT_CHARCLASSFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 字符类别位掩码快速判定。</summary>
    class CharClassFast final
    {
    public:
        /// <summary>字符属性位（可按位或组合）。</summary>
        enum class Flags : UInt16
        {
            /// <summary>ASCII 空白（0x09–0x0D 与空格）。</summary>
            Space = 1u << 0,
            /// <summary>十进制数字 0–9。</summary>
            Digit = 1u << 1,
            /// <summary>小写字母 a–z。</summary>
            Lower = 1u << 2,
            /// <summary>大写字母 A–Z。</summary>
            Upper = 1u << 3,
            /// <summary>ASCII 字母。</summary>
            Alpha = 1u << 4,
            /// <summary>字母或数字。</summary>
            Alnum = 1u << 5,
            /// <summary>十六进制数字。</summary>
            Hex = 1u << 6,
            /// <summary>标识符起始字符（字母或下划线）。</summary>
            IdentStart = 1u << 7,
            /// <summary>标识符后续字符（字母、数字或下划线）。</summary>
            IdentContinue = 1u << 8
        };

        /// <summary>静态类，禁止实例化。</summary>
        CharClassFast() = delete;

        /// <summary>返回 256 项字符类别位图表。</summary>
        /// <returns>只读 UInt16 表指针，按字节值索引。</returns>
        [[nodiscard]] static const UInt16* FlagTable() noexcept
        {
            struct Table
            {
                UInt16 values[256];
                Table()
                {
                    for (int i = 0; i < 256; ++i) { values[i] = 0; }
                    for (int i = 0x09; i <= 0x0D; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Space);
                    }
                    values[0x20] |= static_cast<UInt16>(Flags::Space);
                    for (int i = '0'; i <= '9'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Digit) |
                                     static_cast<UInt16>(Flags::Alnum) |
                                     static_cast<UInt16>(Flags::Hex) |
                                     static_cast<UInt16>(Flags::IdentContinue);
                    }
                    for (int i = 'a'; i <= 'f'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Hex);
                    }
                    for (int i = 'A'; i <= 'F'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Hex);
                    }
                    for (int i = 'a'; i <= 'z'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Lower) |
                                     static_cast<UInt16>(Flags::Alpha) |
                                     static_cast<UInt16>(Flags::Alnum) |
                                     static_cast<UInt16>(Flags::IdentStart) |
                                     static_cast<UInt16>(Flags::IdentContinue);
                    }
                    for (int i = 'A'; i <= 'Z'; ++i)
                    {
                        values[i] |= static_cast<UInt16>(Flags::Upper) |
                                     static_cast<UInt16>(Flags::Alpha) |
                                     static_cast<UInt16>(Flags::Alnum) |
                                     static_cast<UInt16>(Flags::IdentStart) |
                                     static_cast<UInt16>(Flags::IdentContinue);
                    }
                    values['_'] |= static_cast<UInt16>(Flags::IdentStart) |
                                   static_cast<UInt16>(Flags::IdentContinue);
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>取字节的全部类别位。</summary>
        /// <param name="value">字符字节。</param>
        /// <returns>属性位掩码。</returns>
        [[nodiscard]] static UInt16 FlagsOf(char value) noexcept
        {
            return FlagTable()[static_cast<unsigned char>(value)];
        }

        /// <summary>判断字符是否满足指定的全部类别位。</summary>
        /// <param name="value">字符字节。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <returns>全部类别位均置位返回 true。</returns>
        [[nodiscard]] static bool Is(char value, Flags required) noexcept
        {
            return (FlagsOf(value) & static_cast<UInt16>(required)) ==
                   static_cast<UInt16>(required);
        }

        /// <summary>判断文本非空且每个字节都满足指定类别位。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <returns>全部满足返回 true；空输入返回 false。</returns>
        [[nodiscard]] static bool HasAll(StringView text, Flags required) noexcept
        {
            if (text.IsEmpty()) { return false; }
            const UInt16 mask = static_cast<UInt16>(required);
            const UInt16* table = FlagTable();
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if ((table[static_cast<unsigned char>(text[i])] & mask) != mask)
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>统计文本中满足指定类别位的字节数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <returns>命中字节数。</returns>
        [[nodiscard]] static SizeType CountWith(StringView text,
                                                Flags required) noexcept
        {
            const UInt16 mask = static_cast<UInt16>(required);
            const UInt16* table = FlagTable();
            SizeType count = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                if ((table[static_cast<unsigned char>(text[i])] & mask) == mask)
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>查找第一个满足指定类别位的字节下标。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>命中下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindFirstWith(StringView text, Flags required,
                                                    SizeType start = 0) noexcept
        {
            const UInt16 mask = static_cast<UInt16>(required);
            const UInt16* table = FlagTable();
            for (SizeType i = start; i < text.Length(); ++i)
            {
                if ((table[static_cast<unsigned char>(text[i])] & mask) == mask)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }

        /// <summary>查找第一个不满足指定类别位的字节下标。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="required">所需类别位组合。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>首个不匹配下标；全部匹配返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType FindFirstWithout(StringView text, Flags required,
                                                       SizeType start = 0) noexcept
        {
            const UInt16 mask = static_cast<UInt16>(required);
            const UInt16* table = FlagTable();
            for (SizeType i = start; i < text.Length(); ++i)
            {
                if ((table[static_cast<unsigned char>(text[i])] & mask) != mask)
                {
                    return i;
                }
            }
            return InvalidIndex;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_CHARCLASSFAST_H
