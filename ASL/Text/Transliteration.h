#pragma once

// ============================================================================
//  ASL/Text/Transliteration.h
//  字符转写与编码：BraillePattern / CaesarCipher / MorseCode / RomanNumeral / Utf16Codec
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  五个都是「一种字符表示换成另一种」的逐字符映射：盲文点阵、凯撒移位、摩尔斯电码、罗马数字、UTF-16 编解码。
//  它们都以 String/StringView 为接口、都不做分词，合并后查表与边界处理风格统一。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    // ========================================================================
    //  //  ASL/Text/BraillePattern.h
    //  //  盲文点阵：字母 a-z 与 6 点阵位掩码互转（一级英文盲文）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  盲文是经典的"位掩码编码"：6 个点对应 8 位整数（实际用低 6 位）。
    //  //  无障碍渲染、盲文终端、Unicode Braille 区块都用它。本文件实现一级英文
    //  //  字母映射，可用 Python 标准表对拍。
    //  //
    //  //  实现要点
    //  //  * 点编号 1-6 对应位 0-5（点 1 = bit0，点 2 = bit1，...）；
    //  //  * a-j 用点 1/2/4/5；k-t 在 a-j 基础上加点 3；u-z 再加点 6（w 特殊）；
    //  //  * 用静态表存储。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  仅小写 a-z；其他字符返回 -1。
    // ========================================================================


    /// <summary>盲文点阵映射。</summary>
    class BraillePattern final
    {
    public:
        /// <summary>构造 <c>BraillePattern</c>：按参数初始化实例。</summary>
        BraillePattern() = delete;

        /// <summary>字母转点阵位掩码。</summary>
        /// <param name="letter">小写字母。</param>
        /// <returns>位掩码；非 a-z 返回 -1。</returns>
        [[nodiscard]] static Int32 Encode(char letter) noexcept
        {
            switch (letter)
            {
                case 'a': return 0x01; case 'b': return 0x03; case 'c': return 0x09;
                case 'd': return 0x19; case 'e': return 0x11; case 'f': return 0x0B;
                case 'g': return 0x1B; case 'h': return 0x13; case 'i': return 0x0A;
                case 'j': return 0x1A; case 'k': return 0x05; case 'l': return 0x07;
                case 'm': return 0x0D; case 'n': return 0x1D; case 'o': return 0x15;
                case 'p': return 0x0F; case 'q': return 0x1F; case 'r': return 0x17;
                case 's': return 0x0E; case 't': return 0x1E; case 'u': return 0x25;
                case 'v': return 0x27; case 'w': return 0x3A; case 'x': return 0x2D;
                case 'y': return 0x3D; case 'z': return 0x35;
                default: return -1;
            }
        }

        /// <summary>点阵位掩码转字母。</summary>
        /// <param name="dots">位掩码。</param>
        /// <returns>小写字母；未知返回 0。</returns>
        [[nodiscard]] static char Decode(Int32 dots) noexcept
        {
            for (char letter = 'a'; letter <= 'z'; ++letter)
            {
                if (Encode(letter) == dots) { return letter; }
            }
            return 0;
        }

        /// <summary>点阵是否为空（无凸点）。</summary>
        [[nodiscard]] static bool IsEmpty(Int32 dots) noexcept { return dots == 0; }
    };

    // ========================================================================
    //  //  ASL/Text/CaesarCipher.h
    //  //  凯撒密码与 ROT13：字母循环移位（非加密用途，仅编码/教学）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 有一些编码器，但没有古典替换密码。ROT13 在论坛/谜题中用于"隐藏
    //  //  剧透"，凯撒移位是密码学入门。本文件实现字母表循环移位，可用 Python
    //  //  独立实现对拍。
    //  //
    //  //  实现要点
    //  //  * 小写/大写分别处理，非字母原样保留；
    //  //  * 移位对 26 取模，支持负数；
    //  //  * ROT13 即 shift=13（自反）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  非 ASCII 字母不受影响。
    // ========================================================================


    /// <summary>凯撒密码。</summary>
    class CaesarCipher final
    {
    public:
        /// <summary>构造 <c>CaesarCipher</c>：按参数初始化实例。</summary>
        CaesarCipher() = delete;

        /// <summary>按指定移位编码/解码（同一函数）。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="shift">移位（可负）。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String Apply(StringView text, Int32 shift)
        {
            Int32 normalized = shift % 26;
            if (normalized < 0) { normalized += 26; }
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char c = text[i];
                if (c >= 'a' && c <= 'z')
                {
                    c = static_cast<char>('a' + (c - 'a' + normalized) % 26);
                }
                else if (c >= 'A' && c <= 'Z')
                {
                    c = static_cast<char>('A' + (c - 'A' + normalized) % 26);
                }
                output.Append(c);
            }
            return output;
        }

        /// <summary>ROT13（自反）。</summary>
        /// <param name="text">输入。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String Rot13(StringView text)
        {
            return Apply(text, 13);
        }
    };

    // ========================================================================
    //  //  ASL/Text/MorseCode.h
    //  //  摩尔斯电码：字母数字与点划序列互转
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 有各类编码但没有摩尔斯。它是通信史的基础，也是"变长前缀码"的
    //  //  经典例子（常见字母用短码）。本文件实现 A-Z/0-9 的编解码，可用 Python
    //  //  标准码表对拍。
    //  //
    //  //  实现要点
    //  //  * 固定表：A-Z、0-9 到点划串；
    //  //  * 编码：字符间用空格分隔；
    //  //  * 解码：按空格切分逐段查表，未知串返回 '?'。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  不支持的字符编码为 '?'；空串返回空。
    // ========================================================================


    /// <summary>摩尔斯电码编解码器。</summary>
    class MorseCode final
    {
    private:
        /// <summary>码表项。</summary>
        struct Entry
        {
            /// <summary>字符。</summary>
            char Character;
            /// <summary>点划串。</summary>
            const char* Code;
        };

        /// <summary>码表。</summary>
        static constexpr Entry Table[] = {
            {'A', ".-"}, {'B', "-..."}, {'C', "-.-."}, {'D', "-.."}, {'E', "."},
            {'F', "..-."}, {'G', "--."}, {'H', "...."}, {'I', ".."}, {'J', ".---"},
            {'K', "-.-"}, {'L', ".-.."}, {'M', "--"}, {'N', "-."}, {'O', "---"},
            {'P', ".--."}, {'Q', "--.-"}, {'R', ".-."}, {'S', "..."}, {'T', "-"},
            {'U', "..-"}, {'V', "...-"}, {'W', ".--"}, {'X', "-..-"}, {'Y', "-.--"},
            {'Z', "--.."},
            {'0', "-----"}, {'1', ".----"}, {'2', "..---"}, {'3', "...--"}, {'4', "....-"},
            {'5', "....."}, {'6', "-...."}, {'7', "--..."}, {'8', "---.."}, {'9', "----."}
        };

        /// <summary>查字符对应的码。</summary>
        static const char* CodeOf(char c) noexcept
        {
            for (const Entry& entry : Table)
            {
                if (entry.Character == c) { return entry.Code; }
            }
            return nullptr;
        }

        /// <summary>查码对应的字符。</summary>
        static char CharacterOf(StringView code) noexcept
        {
            for (const Entry& entry : Table)
            {
                if (code == StringView(entry.Code)) { return entry.Character; }
            }
            return '?';
        }

    public:
        /// <summary>构造 <c>MorseCode</c>：按参数初始化实例。</summary>
        MorseCode() = delete;

        /// <summary>编码。</summary>
        /// <param name="text">大写字母数字串。</param>
        /// <returns>点划串（空格分隔）。</returns>
        [[nodiscard]] static String Encode(StringView text)
        {
            String output;
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                char upper = text[i];
                if (upper >= 'a' && upper <= 'z') { upper = static_cast<char>(upper - 32); }
                const char* code = CodeOf(upper);
                if (i > 0) { output.Append(' '); }
                output.Append(code != nullptr ? StringView(code) : StringView("?"));
            }
            return output;
        }

        /// <summary>解码。</summary>
        /// <param name="text">点划串（空格分隔）。</param>
        /// <returns>字符串。</returns>
        [[nodiscard]] static String Decode(StringView text)
        {
            String output;
            SizeType start = 0;
            for (SizeType i = 0; i <= text.Length(); ++i)
            {
                if (i == text.Length() || text[i] == ' ')
                {
                    if (i > start)
                    {
                        output.Append(CharacterOf(text.SubView(start, i - start)));
                    }
                    start = i + 1;
                }
            }
            return output;
        }
    };

    // ========================================================================
    //  //  ASL/Text/RomanNumeral.h
    //  //  RomanNumeral —— 罗马数字 ↔ 整数（1..3999，标准减写记法）
    //  //
    //  //    * ToRoman(1994)  → "MCMXCIV"
    //  //    * TryParse("mcmxciv", value) → 1994（大小写不敏感）
    //  //    * 非法/越界输入返回空串或 false（不含 "IIII"、"VV" 等非规范形式）
    // ========================================================================


    /// <summary>罗马数字转换。</summary>
    class RomanNumeral final
    {
    public:
        /// <summary>可表示范围下限。</summary>
        static constexpr Int32 MinValue = 1;
        /// <summary>可表示范围上限（无上划线记法）。</summary>
        static constexpr Int32 MaxValue = 3999;

        /// <summary>禁用实例化，转换都是静态函数。</summary>
        RomanNumeral() = delete;

        /// <summary>整数 → 罗马数字。</summary>
        /// <param name="value">1..3999。</param>
        /// <returns>大写罗马数字；越界返回空串。</returns>
        [[nodiscard]] static String ToRoman(Int32 value)
        {
            if (value < MinValue || value > MaxValue)
            {
                return String();
            }
            static const struct
            {
                /// <summary>数值。</summary>
                Int32 Value;
                /// <summary>记法。</summary>
                const char* Numeral;
            } table[] = {
                { 1000, "M" }, { 900, "CM" }, { 500, "D" }, { 400, "CD" },
                { 100, "C" },  { 90, "XC" },  { 50, "L" },  { 40, "XL" },
                { 10, "X" },   { 9, "IX" },   { 5, "V" },   { 4, "IV" },
                { 1, "I" }
            };
            String result;
            Int32 remaining = value;
            for (const auto& entry : table)
            {
                while (remaining >= entry.Value)
                {
                    result.Append(entry.Numeral);
                    remaining -= entry.Value;
                }
            }
            return result;
        }

        /// <summary>罗马数字 → 整数（大小写不敏感；接受非规范形式如 "IIII"，按加法求值）。</summary>
        /// <param name="text">罗马数字文本。</param>
        /// <param name="value">输出整数。</param>
        /// <returns>全部字符合法且非空时 true。</returns>
        [[nodiscard]] static bool TryParse(const StringView& text, Int32& value)
        {
            if (text.IsEmpty())
            {
                return false;
            }
            Int64 result = 0;
            Int64 previous = 0;
            for (SizeType index = 0; index < text.Length(); ++index)
            {
                const Int64 current = DigitValue(text[index]);
                if (current < 0)
                {
                    return false;
                }
                if (previous != 0 && current > previous)
                {
                    // 减写：把先前已加上的值撤回，改为 previous 与 current 的差
                    result += current - 2 * previous;
                }
                else
                {
                    result += current;
                }
                previous = current;
            }
            if (result < MinValue || result > MaxValue)
            {
                return false;
            }
            value = static_cast<Int32>(result);
            return true;
        }

        /// <summary>严格解析：要求规范减写形式（ToRoman 的逆运算）。</summary>
        /// <param name="text">罗马数字文本。</param>
        /// <param name="value">输出整数。</param>
        /// <returns>等于 ToRoman(value) 的规范形式时 true。</returns>
        [[nodiscard]] static bool TryParseCanonical(const StringView& text, Int32& value)
        {
            if (!TryParse(text, value))
            {
                return false;
            }
            const String canonical = ToRoman(value);
            // 大小写归一后比较
            if (canonical.Length() != text.Length())
            {
                return false;
            }
            for (SizeType index = 0; index < canonical.Length(); ++index)
            {
                const char expected = canonical[index];
                const char actual = text[index];
                if (actual != expected && actual != expected - 'A' + 'a')
                {
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>单个罗马字符的数值（大小写均可）；非法返回 -1。</summary>
        /// <param name="character">字符。</param>
        /// <returns>数值或 -1。</returns>
        [[nodiscard]] static Int64 DigitValue(char character) noexcept
        {
            switch (character)
            {
            case 'I': case 'i': return 1;
            case 'V': case 'v': return 5;
            case 'X': case 'x': return 10;
            case 'L': case 'l': return 50;
            case 'C': case 'c': return 100;
            case 'D': case 'd': return 500;
            case 'M': case 'm': return 1000;
            default: return -1;
            }
        }
    };

    // ========================================================================
    //  //  ASL/Text/Utf16Codec.h
    //  //  UTF-16 编解码：码点与代理对（surrogate pair）互转
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Text/ 下有 UTF-8 相关设施，但缺 UTF-16 的代理对处理。Windows API、Java/
    //  //  .NET 字符串、JSON 转义（\uXXXX）都涉及它，且"高低代理拼接"是最易错处。
    //  //  本文件提供码点 <-> 1~2 个 16 位字的转换，可用 Python 独立实现对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 码点 < 0x10000 直接一个 16 位字；
    //  //  * 否则减 0x10000，高 10 位加 0xD800、低 10 位加 0xDC00；
    //  //  * 解码时校验是否落在代理区间，非法返回 false。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  码点 > 0x10FFFF 视为非法；孤立代理无法解码。
    // ========================================================================


    /// <summary>UTF-16 编解码器。</summary>
    class Utf16Codec final
    {
    public:
        /// <summary>构造 <c>Utf16Codec</c>：按参数初始化实例。</summary>
        Utf16Codec() = delete;

        /// <summary>码点编码为 UTF-16 字。</summary>
        /// <param name="codePoint">码点。</param>
        /// <param name="words">输出缓冲（至少 2 个）。</param>
        /// <returns>字数（1 或 2）；非法返回 0。</returns>
        [[nodiscard]] static SizeType Encode(UInt32 codePoint, UInt16* words)
        {
            if (words == nullptr || codePoint > 0x10FFFFu)
            {
                return 0;
            }
            if (codePoint < 0x10000u)
            {
                words[0] = static_cast<UInt16>(codePoint);
                return 1;
            }
            const UInt32 value = codePoint - 0x10000u;
            words[0] = static_cast<UInt16>(0xD800u + (value >> 10));
            words[1] = static_cast<UInt16>(0xDC00u + (value & 0x3FFu));
            return 2;
        }

        /// <summary>UTF-16 字解码为码点。</summary>
        /// <param name="words">字起始。</param>
        /// <param name="count">可用字数。</param>
        /// <param name="consumed">实际消费字数。</param>
        /// <param name="codePoint">输出码点。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool Decode(const UInt16* words, SizeType count,
                                         SizeType& consumed, UInt32& codePoint) noexcept
        {
            consumed = 0;
            codePoint = 0;
            if (words == nullptr || count == 0)
            {
                return false;
            }
            const UInt16 first = words[0];
            if (first >= 0xD800 && first <= 0xDBFF)
            {
                if (count < 2)
                {
                    return false;
                }
                const UInt16 second = words[1];
                if (second < 0xDC00 || second > 0xDFFF)
                {
                    return false;
                }
                codePoint = 0x10000u
                    + ((static_cast<UInt32>(first) - 0xD800u) << 10)
                    + (static_cast<UInt32>(second) - 0xDC00u);
                consumed = 2;
                return true;
            }
            if (first >= 0xDC00 && first <= 0xDFFF)
            {
                return false;   // 孤立低代理
            }
            codePoint = first;
            consumed = 1;
            return true;
        }
    };

}  // namespace ASL::Text
