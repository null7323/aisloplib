// ============================================================================
//  ASL/Text/CaseFoldFast.h
//  ASCII 大小写折叠：256 项查表 + 原地转换 + 不敏感比较/查找
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  协议解析（HTTP 头名、MIME 类型、JSON 键）里的大小写折叠几乎全是 ASCII，
//  但通用字符串接口每次都要做范围判断（'A'..'Z'）并构造新字符串。头解析、
//  配置键匹配、日志过滤都属于"高频小字符串"负载，逐字符分支的成本不可忽略。
//  本文件用两张 256 项查表把折叠降为一次内存访问，并提供原地版本与
//  不敏感查找，避免中间分配。
//
//  边界
//  --------------------------------------------------------------------------
//  * 只处理 ASCII（A–Z / a–z），非 ASCII 字节原样保留，不破坏 UTF-8；
//  * 原地版本要求调用方保证缓冲区可写；
//  * IndexOfIgnoreAsciiCase 是朴素扫描（对短模式足够快，且零分配）。
// ============================================================================
#ifndef ASL_TEXT_CASEFOLDFAST_H
#define ASL_TEXT_CASEFOLDFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>ASCII 大小写折叠工具。</summary>
    class CaseFoldFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CaseFoldFast() = delete;

        /// <summary>小写查表（256 项，非字母项映射到自身）。</summary>
        /// <returns>表指针。</returns>
        [[nodiscard]] static const UInt8* LowerTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int index = 0; index < 256; ++index)
                    {
                        values[index] = static_cast<UInt8>(index);
                    }
                    for (int index = 'A'; index <= 'Z'; ++index)
                    {
                        values[index] = static_cast<UInt8>(index - 'A' + 'a');
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>大写查表（256 项）。</summary>
        /// <returns>表指针。</returns>
        [[nodiscard]] static const UInt8* UpperTable() noexcept
        {
            struct Table
            {
                UInt8 values[256];
                Table()
                {
                    for (int index = 0; index < 256; ++index)
                    {
                        values[index] = static_cast<UInt8>(index);
                    }
                    for (int index = 'a'; index <= 'z'; ++index)
                    {
                        values[index] = static_cast<UInt8>(index - 'a' + 'A');
                    }
                }
            };
            static const Table table;
            return table.values;
        }

        /// <summary>转小写（返回新字符串）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>折叠结果。</returns>
        [[nodiscard]] static String ToLower(StringView text)
        {
            const UInt8* table = LowerTable();
            String result;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                result.PushBack(static_cast<char>(
                    table[static_cast<unsigned char>(text[index])]));
            }
            return result;
        }

        /// <summary>转大写（返回新字符串）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>折叠结果。</returns>
        [[nodiscard]] static String ToUpper(StringView text)
        {
            const UInt8* table = UpperTable();
            String result;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                result.PushBack(static_cast<char>(
                    table[static_cast<unsigned char>(text[index])]));
            }
            return result;
        }

        /// <summary>原地转小写。</summary>
        /// <param name="data">可写缓冲区。</param>
        /// <param name="length">字节数。</param>
        static void ToLowerInPlace(char* data, SizeType length) noexcept
        {
            const UInt8* table = LowerTable();
            for (SizeType index = 0; index < length; ++index)
            {
                data[index] = static_cast<char>(table[static_cast<unsigned char>(data[index])]);
            }
        }

        /// <summary>原地转大写。</summary>
        /// <param name="data">可写缓冲区。</param>
        /// <param name="length">字节数。</param>
        static void ToUpperInPlace(char* data, SizeType length) noexcept
        {
            const UInt8* table = UpperTable();
            for (SizeType index = 0; index < length; ++index)
            {
                data[index] = static_cast<char>(table[static_cast<unsigned char>(data[index])]);
            }
        }

        /// <summary>ASCII 不敏感相等比较（零分配）。</summary>
        /// <param name="left">左值。</param>
        /// <param name="right">右值。</param>
        /// <returns>相等返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const UInt8* table = LowerTable();
            for (SizeType index = 0; index < left.Length(); ++index)
            {
                if (table[static_cast<unsigned char>(left[index])] !=
                    table[static_cast<unsigned char>(right[index])])
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>ASCII 不敏感子串查找。</summary>
        /// <param name="text">文本。</param>
        /// <param name="pattern">模式。</param>
        /// <param name="start">起始下标。</param>
        /// <returns>下标；未找到返回 InvalidIndex。</returns>
        [[nodiscard]] static SizeType IndexOfIgnoreCase(StringView text, StringView pattern,
                                                        SizeType start = 0) noexcept
        {
            const SizeType textLength = text.Length();
            const SizeType patternLength = pattern.Length();
            if (patternLength == 0 || textLength < patternLength ||
                start > textLength - patternLength)
            {
                return InvalidIndex;
            }
            const UInt8* table = LowerTable();
            for (SizeType position = start; position + patternLength <= textLength; ++position)
            {
                SizeType matched = 0;
                while (matched < patternLength &&
                       table[static_cast<unsigned char>(text[position + matched])] ==
                           table[static_cast<unsigned char>(pattern[matched])])
                {
                    ++matched;
                }
                if (matched == patternLength) { return position; }
            }
            return InvalidIndex;
        }

        /// <summary>是否全为 ASCII 大写字面量。</summary>
        /// <param name="text">文本。</param>
        /// <returns>全是大写返回 true（空串返回 false）。</returns>
        [[nodiscard]] static bool IsUpper(StringView text) noexcept
        {
            if (text.IsEmpty()) { return false; }
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const char c = text[index];
                if (c < 'A' || c > 'Z') { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Text

#endif  // ASL_TEXT_CASEFOLDFAST_H
