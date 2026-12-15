#pragma once

// ============================================================================
//  ASL/Text/Unicode.h
//  Unicode 码点与区间（对应 System.Text.Unicode / System.Text.Rune）
//
//  提供
//  --------------------------------------------------------------------------
//    UnicodeRange   —— 区间 [FirstCodePoint, FirstCodePoint + Length)
//    UnicodeRanges  —— 常用命名区间（BasicLatin / CJK / Emoji ...）
//    Rune           —— 单个码点：UTF-8 / UTF-16 编解码、类别判定、大小写
//    Utf8           —— String ↔ UTF-8 字节串的便捷转换
//
//  实现范围（明确说明）
//  --------------------------------------------------------------------------
//  * 类别判定（IsLetter / IsDigit / IsWhiteSpace）用区间近似实现，覆盖
//    基本拉丁、拉丁补充、希腊、西里尔、CJK、假名、谚文等常用区段；
//  * 大小写转换覆盖 ASCII、Latin-1、希腊、西里尔；完整的 Unicode 大小写
//    映射需要上千条表项（.NET 用的是内部生成表），超出本库范围；
//  * 不实现规范化（NFC/NFD）—— 那需要完整的分解表。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/Span.h"
#include "../Core/Types.h"
#include "../String.h"
#include "Encoding.h"

namespace ASL::Text
{
    // ========================================================================
    //  UnicodeRange
    // ========================================================================
    /// <summary>类型 <c>UnicodeRange</c>：职责与用法见下列公开成员。</summary>
    struct UnicodeRange
    {
        /// <summary>保存 <c>FirstCodePoint</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 FirstCodePoint;
        /// <summary>保存 <c>Length</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 Length;

        /// <summary>判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool Contains(UInt32 codePoint) const noexcept
        {
            return codePoint >= FirstCodePoint && (codePoint - FirstCodePoint) < Length;
        }

        /// <summary>提供 <c>LastCodePoint</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr UInt32 LastCodePoint() const noexcept
        {
            return FirstCodePoint + Length - 1;
        }
    };

    // ========================================================================
    //  UnicodeRanges
    // ========================================================================
    /// <summary>类型 <c>UnicodeRanges</c>：职责与用法见下列公开成员。</summary>
    class UnicodeRanges
    {
    public:
        // ---- 基本拉丁与欧洲文字 ----
        static constexpr UnicodeRange BasicLatin{ 0x0000, 0x0080 };
        static constexpr UnicodeRange Latin1Supplement{ 0x0080, 0x0080 };
        static constexpr UnicodeRange LatinExtendedA{ 0x0100, 0x0080 };
        static constexpr UnicodeRange LatinExtendedB{ 0x0180, 0x00B0 };
        static constexpr UnicodeRange IPAExtensions{ 0x0250, 0x0090 };
        static constexpr UnicodeRange SpacingModifierLetters{ 0x02B0, 0x0030 };
        static constexpr UnicodeRange CombiningDiacriticalMarks{ 0x0300, 0x0070 };
        static constexpr UnicodeRange GreekAndCoptic{ 0x0370, 0x0080 };
        static constexpr UnicodeRange Cyrillic{ 0x0400, 0x0100 };
        static constexpr UnicodeRange CyrillicSupplement{ 0x0500, 0x0030 };
        static constexpr UnicodeRange Hebrew{ 0x0590, 0x0080 };
        static constexpr UnicodeRange Arabic{ 0x0600, 0x0100 };
        static constexpr UnicodeRange Devanagari{ 0x0900, 0x0080 };
        static constexpr UnicodeRange Thai{ 0x0E00, 0x0080 };
        static constexpr UnicodeRange Georgian{ 0x10A0, 0x0060 };
        static constexpr UnicodeRange HangulJamo{ 0x1100, 0x0100 };

        // ---- 标点与符号 ----
        static constexpr UnicodeRange GeneralPunctuation{ 0x2000, 0x0070 };
        static constexpr UnicodeRange SuperscriptsAndSubscripts{ 0x2070, 0x0030 };
        static constexpr UnicodeRange CurrencySymbols{ 0x20A0, 0x0020 };
        static constexpr UnicodeRange LetterlikeSymbols{ 0x2100, 0x0050 };
        static constexpr UnicodeRange NumberForms{ 0x2150, 0x0060 };
        static constexpr UnicodeRange Arrows{ 0x2190, 0x00A0 };
        static constexpr UnicodeRange MathematicalOperators{ 0x2200, 0x0100 };
        static constexpr UnicodeRange BoxDrawing{ 0x2500, 0x0080 };
        static constexpr UnicodeRange GeometricShapes{ 0x25A0, 0x0060 };
        static constexpr UnicodeRange MiscellaneousSymbols{ 0x2600, 0x0100 };
        static constexpr UnicodeRange Dingbats{ 0x2700, 0x0060 };

        // ---- CJK 与东亚 ----
        static constexpr UnicodeRange CJKRadicalsSupplement{ 0x2E80, 0x0070 };
        static constexpr UnicodeRange KangxiRadicals{ 0x2F00, 0x00D0 };
        static constexpr UnicodeRange CJKSymbolsAndPunctuation{ 0x3000, 0x0040 };
        static constexpr UnicodeRange Hiragana{ 0x3040, 0x0060 };
        static constexpr UnicodeRange Katakana{ 0x30A0, 0x0060 };
        static constexpr UnicodeRange Bopomofo{ 0x3100, 0x0030 };
        static constexpr UnicodeRange HangulCompatibilityJamo{ 0x3130, 0x0030 };
        static constexpr UnicodeRange Kanbun{ 0x3190, 0x0010 };
        static constexpr UnicodeRange EnclosedCJKLettersAndMonths{ 0x3200, 0x0100 };
        static constexpr UnicodeRange CJKCompatibility{ 0x3300, 0x0100 };
        static constexpr UnicodeRange CJKUnifiedIdeographs{ 0x4E00, 0xA000 };
        static constexpr UnicodeRange HangulSyllables{ 0xAC00, 0xD7A4 };
        static constexpr UnicodeRange CJKCompatibilityIdeographs{ 0xF900, 0x02B0 };
        static constexpr UnicodeRange HalfwidthAndFullwidthForms{ 0xFF00, 0x00F0 };

        // ---- 其他常用 ----
        static constexpr UnicodeRange PrivateUseArea{ 0xE000, 0x1900 };
        static constexpr UnicodeRange Specials{ 0xFFF0, 0x0010 };
        static constexpr UnicodeRange Emoticons{ 0x1F600, 0x0050 };
        static constexpr UnicodeRange TransportAndMapSymbols{ 0x1F680, 0x0070 };
        static constexpr UnicodeRange SupplementalSymbolsAndPictographs{ 0x1F900, 0x0070 };
        static constexpr UnicodeRange EnclosedAlphanumericSupplement{ 0x1F100, 0x0100 };
        static constexpr UnicodeRange CJKUnifiedIdeographsExtensionB{ 0x20000, 0x2A6E0 };

        /// <summary>全码点（0..0x10FFFF）；.NET 的 UnicodeRanges.All 与它等价</summary>
        static constexpr UnicodeRange All{ 0x0000, 0x110000 };
    };

    // ========================================================================
    //  Rune
    // ========================================================================
    /// <summary>类型 <c>Rune</c>：职责与用法见下列公开成员。</summary>
    struct Rune
    {
        /// <summary>保存 <c>Value</c> 的状态；类型与取值范围见声明。</summary>
        UInt32 Value;

        /// <summary>提供 <c>Rune</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr Rune() noexcept
            : Value(0)
        {}

        /// <summary>提供 <c>Rune</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr Rune(UInt32 codePoint) noexcept
            : Value(codePoint)
        {}

        /// <summary>从 char32_t 构造；码点非法时得到 U+FFFD（与 .NET 的 Rune.ReplacementChar 一致）</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Rune FromCodePoint(UInt32 codePoint) noexcept
        {
            return Rune(IsValidCodePoint(codePoint) ? codePoint : 0xFFFD);
        }

        /// <summary>判断 <c>IsValidCodePoint</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static constexpr bool IsValidCodePoint(UInt32 codePoint) noexcept
        {
            return codePoint <= 0x10FFFF && !(codePoint >= 0xD800 && codePoint <= 0xDFFF);
        }

        /// <summary>提供 <c>ReplacementChar</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr Rune ReplacementChar() noexcept
        {
            return Rune(0xFFFD);
        }

        // --------------------------------------------------------------------
        // 基本属性
        // --------------------------------------------------------------------
        /// <summary>判断 <c>IsAscii</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsAscii() const noexcept
        {
            return Value < 0x80;
        }

        /// <summary>判断 <c>IsBmp</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsBmp() const noexcept
        {
            return Value <= 0xFFFF;
        }

        /// <summary>提供 <c>Plane</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Plane() const noexcept
        {
            return static_cast<Int32>(Value >> 16);
        }

        /// <summary>提供 <c>Utf8SequenceLength</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Utf8SequenceLength() const noexcept
        {
            if (Value < 0x80)
            {
                return 1;
            }
            if (Value < 0x800)
            {
                return 2;
            }
            if (Value < 0x10000)
            {
                return 3;
            }
            return 4;
        }

        /// <summary>提供 <c>Utf16SequenceLength</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int32 Utf16SequenceLength() const noexcept
        {
            return Value < 0x10000 ? 1 : 2;
        }

        // --------------------------------------------------------------------
        // 类别判定（区间近似）
        // --------------------------------------------------------------------
        /// <summary>判断 <c>IsLetter</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsLetter() const noexcept
        {
            if ((Value >= 'A' && Value <= 'Z') || (Value >= 'a' && Value <= 'z'))
            {
                return true;
            }
            // Latin-1 字母：À..Ö、Ø..ö、ø..ÿ
            if ((Value >= 0x00C0 && Value <= 0x00D6) || (Value >= 0x00D8 && Value <= 0x00F6) ||
                (Value >= 0x00F8 && Value <= 0x00FF))
            {
                return true;
            }
            return UnicodeRanges::LatinExtendedA.Contains(Value) ||
                   UnicodeRanges::LatinExtendedB.Contains(Value) ||
                   UnicodeRanges::IPAExtensions.Contains(Value) ||
                   UnicodeRanges::GreekAndCoptic.Contains(Value) ||
                   UnicodeRanges::Cyrillic.Contains(Value) ||
                   UnicodeRanges::CyrillicSupplement.Contains(Value) ||
                   UnicodeRanges::Hebrew.Contains(Value) ||
                   UnicodeRanges::Arabic.Contains(Value) ||
                   UnicodeRanges::Devanagari.Contains(Value) ||
                   UnicodeRanges::Thai.Contains(Value) ||
                   UnicodeRanges::Georgian.Contains(Value) ||
                   UnicodeRanges::HangulJamo.Contains(Value) ||
                   UnicodeRanges::Hiragana.Contains(Value) ||
                   UnicodeRanges::Katakana.Contains(Value) ||
                   UnicodeRanges::Bopomofo.Contains(Value) ||
                   UnicodeRanges::HangulSyllables.Contains(Value) ||
                   UnicodeRanges::CJKUnifiedIdeographs.Contains(Value) ||
                   UnicodeRanges::CJKCompatibilityIdeographs.Contains(Value) ||
                   UnicodeRanges::CJKUnifiedIdeographsExtensionB.Contains(Value);
        }

        /// <summary>判断 <c>IsDigit</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDigit() const noexcept
        {
            return Value >= '0' && Value <= '9';
        }

        /// <summary>判断 <c>IsWhiteSpace</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsWhiteSpace() const noexcept
        {
            if (Value == 0x20 || (Value >= 0x09 && Value <= 0x0D) || Value == 0x85 || Value == 0xA0)
            {
                return true;
            }
            return Value == 0x1680 || (Value >= 0x2000 && Value <= 0x200A) || Value == 0x2028 ||
                   Value == 0x2029 || Value == 0x202F || Value == 0x205F || Value == 0x3000;
        }

        /// <summary>判断 <c>IsPunctuation</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsPunctuation() const noexcept
        {
            if (Value < 0x80)
            {
                return (Value >= 0x21 && Value <= 0x2F) || (Value >= 0x3A && Value <= 0x40) ||
                       (Value >= 0x5B && Value <= 0x60) || (Value >= 0x7B && Value <= 0x7E);
            }
            return UnicodeRanges::GeneralPunctuation.Contains(Value) ||
                   UnicodeRanges::CJKSymbolsAndPunctuation.Contains(Value);
        }

        /// <summary>判断 <c>IsControl</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsControl() const noexcept
        {
            return Value < 0x20 || (Value >= 0x7F && Value <= 0x9F);
        }

        /// <summary>判断 <c>IsSymbol</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSymbol() const noexcept
        {
            return UnicodeRanges::CurrencySymbols.Contains(Value) ||
                   UnicodeRanges::LetterlikeSymbols.Contains(Value) ||
                   UnicodeRanges::Arrows.Contains(Value) ||
                   UnicodeRanges::MathematicalOperators.Contains(Value) ||
                   UnicodeRanges::BoxDrawing.Contains(Value) ||
                   UnicodeRanges::GeometricShapes.Contains(Value) ||
                   UnicodeRanges::MiscellaneousSymbols.Contains(Value) ||
                   UnicodeRanges::Dingbats.Contains(Value) ||
                   UnicodeRanges::Emoticons.Contains(Value) ||
                   UnicodeRanges::TransportAndMapSymbols.Contains(Value) ||
                   UnicodeRanges::SupplementalSymbolsAndPictographs.Contains(Value);
        }

        // --------------------------------------------------------------------
        // 大小写（覆盖 ASCII / Latin-1 / 希腊 / 西里尔）
        // --------------------------------------------------------------------
        /// <summary>提供 <c>ToUpperInvariant</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Rune ToUpperInvariant() const noexcept
        {
            if (Value >= 'a' && Value <= 'z')
            {
                return Rune(Value - 0x20);
            }
            if (Value >= 0x00E0 && Value <= 0x00FE && Value != 0x00F7)
            {
                return Rune(Value - 0x20);
            }
            if (Value == 0x00FF)
            {
                return Rune(0x0178);
            }
            if (Value == 0x00B5)
            {
                return Rune(0x039C);   // µ → Μ
            }
            if (Value >= 0x03B1 && Value <= 0x03C9)
            {
                return Rune(Value - 0x20);
            }
            if (Value >= 0x0430 && Value <= 0x044F)
            {
                return Rune(Value - 0x20);
            }
            if (Value >= 0x0450 && Value <= 0x045F)
            {
                return Rune(Value - 0x50);
            }
            return *this;
        }

        /// <summary>提供 <c>ToLowerInvariant</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Rune ToLowerInvariant() const noexcept
        {
            if (Value >= 'A' && Value <= 'Z')
            {
                return Rune(Value + 0x20);
            }
            if (Value >= 0x00C0 && Value <= 0x00DE && Value != 0x00D7)
            {
                return Rune(Value + 0x20);
            }
            if (Value == 0x0178)
            {
                return Rune(0x00FF);
            }
            if (Value >= 0x0391 && Value <= 0x03A9)
            {
                return Rune(Value + 0x20);
            }
            if (Value >= 0x0410 && Value <= 0x042F)
            {
                return Rune(Value + 0x20);
            }
            if (Value >= 0x0400 && Value <= 0x040F)
            {
                return Rune(Value + 0x50);
            }
            return *this;
        }

        // --------------------------------------------------------------------
        // 编解码
        // --------------------------------------------------------------------
        /// <summary>从 UTF-8 解码；返回 ReplacementChar 并通过 consumed 告知长度（非法时 consumed = 1）</summary>
        [[nodiscard]] static Rune DecodeUtf8(const Byte* source, SizeType available,
                                             SizeType& consumed) noexcept
        {
            consumed = 1;
            if (source == nullptr || available == 0)
            {
                consumed = 0;
                return ReplacementChar();
            }
            UInt32 codePoint = 0;
            SizeType length = ::ASL::Text::Utf8Codec::DecodeUtf8(reinterpret_cast<const char*>(source), available,
                                                     codePoint);
            if (length == 0)
            {
                return ReplacementChar();
            }
            consumed = length;
            return FromCodePoint(codePoint);
        }

        /// <summary>写入 UTF-8；返回字节数（缓冲区不足时返回 0，不写部分数据）</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] Int32 EncodeUtf8(Collections::Span<Byte> destination) const noexcept
        {
            Int32 needed = Utf8SequenceLength();
            if (destination.Count() < static_cast<SizeType>(needed))
            {
                return 0;
            }
            SizeType written = ::ASL::Text::Utf8Codec::EncodeUtf8(Value, reinterpret_cast<char*>(destination.Data()));
            return static_cast<Int32>(written);
        }

        /// <summary>代理对 → Rune</summary>
        /// <param name="high">其类型与用途由方法签名决定。</param>
        /// <param name="low">其类型与用途由方法签名决定。</param>
        /// <param name="rune">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] static bool TryCreateFromUtf16(char16_t high, char16_t low, Rune& rune) noexcept
        {
            if (high >= 0xD800 && high <= 0xDBFF && low >= 0xDC00 && low <= 0xDFFF)
            {
                UInt32 value = 0x10000 + ((static_cast<UInt32>(high) - 0xD800) << 10) +
                               (static_cast<UInt32>(low) - 0xDC00);
                rune = Rune(value);
                return true;
            }
            return false;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator==(const Rune& other) const noexcept
        {
            return Value == other.Value;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator!=(const Rune& other) const noexcept
        {
            return Value != other.Value;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool operator<(const Rune& other) const noexcept
        {
            return Value < other.Value;
        }
    };

    // ========================================================================
    //  Utf8 —— String 与 UTF-8 字节串互转
    //
    //  注意命名：这里的 String 已经是 UTF-8 字节串，所谓 FromUtf16/ToUtf16
    //  指的是"字符序列 ↔ 字节序列"，不是宽度转换。字符宽度之间的转换
    //  （U8String / U16String / U32String / WString 互转）在
    //  Text/UnicodeString.h 的 ASL::Unicode 命名空间里，无分配、无异常，
    //  新代码优先用那边。
    // ========================================================================
    /// <summary>类型 <c>Utf8</c>：职责与用法见下列公开成员。</summary>
    class Utf8
    {
    public:
        /// <summary>String → UTF-8 字节（不含 BOM）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static void FromUtf16(const String& source, Collections::List<Byte>& destination)
        {
            destination = Encoding::Utf8().GetBytes(source);
        }

        /// <summary>从输入构造或解析出 <c>FromUtf16</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<Byte> FromUtf16(const String& source)
        {
            Collections::List<Byte> bytes;
            FromUtf16(source, bytes);
            return bytes;
        }

        /// <summary>UTF-8 字节 → String（非法序列按 U+FFFD 替换）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String ToUtf16(Collections::Span<const Byte> source)
        {
            return Encoding::Utf8().GetString(source.Data(), source.Count());
        }

        /// <summary>统计码点个数（代理对算一个）</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static SizeType RuneCount(Collections::Span<const Byte> source) noexcept
        {
            SizeType count = 0;
            SizeType index = 0;
            while (index < source.Count())
            {
                SizeType consumed = 0;
                Rune rune = Rune::DecodeUtf8(source.Data() + index, source.Count() - index, consumed);
                (void)rune;
                index += consumed == 0 ? 1 : consumed;
                ++count;
            }
            return count;
        }
    };
}  // namespace ASL::Text
