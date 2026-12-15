#pragma once

// ============================================================================
//  ASL/Text/UnicodeString.h
//  不同字符宽度之间的字符串转换（U8String / U16String / U32String / WString）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  BasicString<CharT> 本身是模板，但"把一份文本交给另一个字符宽度的 API"
//  是绕不开的：Windows 的 Win32 只有 W 版接口（UTF-16），POSIX 的文件名是
//  UTF-8 字节串，ICU / .NET 互操作又用 UTF-16。每处都手写一遍编码循环，最后
//  一定会有人把 surrogate 拼错。
//
//  这里提供两个层次：
//    * DecodeCodePoint / EncodeCodePoint —— 单码点原语（wchar_t 按 sizeof 分派
//      到 UTF-16 或 UTF-32，Windows 与 Unix 都对）；
//    * ConvertString / ToUtf8 / ToUtf16 / ToUtf32 / ToWide —— 整串转换。
//
//  返回类型跟别名走
//  --------------------------------------------------------------------------
//  ToUtf16 返回 U16String：Windows 上就是 BasicString<wchar_t>，可直接喂给
//  Win32 的 W 版接口；Unix 上 wchar_t 是 32 位，U16String 退化为 char16_t。
//  需要"结果不随平台漂移"（协议、文件格式）时改用 ToChar16 / ToChar32，
//  它们永远返回 char16_t / char32_t 版本。
//
//  口径
//  --------------------------------------------------------------------------
//  * 与 Text::Encoding 不同，这里**不报错、不抛异常**：遇到非法字节序列、
//    孤立代理项、超范围码点时替换为 U+FFFD 并继续。转换是"尽力而为"的便利
//    接口；需要严格校验请用 Text::Encoding 或 IsValidString。
//  * 同宽度转换（U8String -> U8String）直接原样返回，不做解码/重编码，
//    既省一次分配，也避免把原本非法的字节"洗白"。
//  * 非 ASCII 一律按码点处理：UTF-8 的 0xE4 0xB8 0xAD（"中"）在 UTF-16 里是
//    单个 0x4E2D，而不是三个字符。
// ============================================================================

#include "../String.h"
#include "../Core/Types.h"

namespace ASL::Unicode
{
    /// <summary>Unicode 替换字符（U+FFFD），非法输入的统一替身</summary>
    inline constexpr UInt32 ReplacementCodePoint = 0xFFFD;

    /// <summary>是否为代理项码点（UTF-16 的 D800-DFFF，不能单独编码为 UTF-8/UTF-32）</summary>
    /// <param name="codePoint">其类型与用途由方法签名决定。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline constexpr bool IsSurrogateCodePoint(UInt32 codePoint) noexcept
    {
        return codePoint >= 0xD800 && codePoint <= 0xDFFF;
    }

    /// <summary>判断 <c>IsValidCodePoint</c> 描述的条件是否成立。</summary>
    /// <param name="codePoint">其类型与用途由方法签名决定。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline constexpr bool IsValidCodePoint(UInt32 codePoint) noexcept
    {
        return codePoint <= 0x10FFFF && !IsSurrogateCodePoint(codePoint);
    }

    /// <summary>
    /// 解码一个码点。
    ///
    /// 返回消耗的字符数（对 CharT 而言），**永远 &gt;= 1**（除非 available == 0），
    /// 所以调用方可以无条件 `index += consumed` 推进。非法序列统一给出
    /// U+FFFD，并只吞掉能确定属于这个非法序列的那几个单元。
    /// </summary>
    template <typename CharT>
    [[nodiscard]] inline SizeType DecodeCodePoint(const CharT* text, SizeType available,
                                              UInt32& codePoint) noexcept
    {
        if (text == nullptr || available == 0)
        {
            codePoint = ReplacementCodePoint;
            return 0;
        }

        if constexpr (sizeof(CharT) == 1)
        {
            const auto* bytes = reinterpret_cast<const unsigned char*>(text);
            const unsigned char lead = bytes[0];
            if (lead < 0x80)
            {
                codePoint = lead;
                return 1;
            }

            SizeType needed = 0;
            UInt32 minimum = 0;
            if ((lead & 0xE0) == 0xC0)
            {
                needed = 2;
                minimum = 0x80;
                codePoint = lead & 0x1Fu;
            }
            else if ((lead & 0xF0) == 0xE0)
            {
                needed = 3;
                minimum = 0x800;
                codePoint = lead & 0x0Fu;
            }
            else if ((lead & 0xF8) == 0xF0)
            {
                needed = 4;
                minimum = 0x10000;
                codePoint = lead & 0x07u;
            }
            else
            {
                // 0x80-0xBF（孤立的续接字节）或 0xF8-0xFF（非法首字节）
                codePoint = ReplacementCodePoint;
                return 1;
            }

            if (available < needed)
            {
                // 末尾被截断的多字节序列：整个吞掉，给一个替换字符
                codePoint = ReplacementCodePoint;
                return available;
            }

            for (SizeType i = 1; i < needed; ++i)
            {
                const unsigned char continuation = bytes[i];
                if ((continuation & 0xC0) != 0x80)
                {
                    // 不是续接字节：把已经读掉的部分当成一个坏序列
                    codePoint = ReplacementCodePoint;
                    return i;
                }
                codePoint = (codePoint << 6) | (continuation & 0x3Fu);
            }

            // overlong 编码 / surrogate / 超出 U+10FFFF 都不接受
            if (codePoint < minimum || !IsValidCodePoint(codePoint))
            {
                codePoint = ReplacementCodePoint;
            }
            return needed;
        }
        else if constexpr (sizeof(CharT) == 2)
        {
            const UInt32 unit = static_cast<UInt32>(static_cast<UInt16>(text[0]));
            if (unit >= 0xD800 && unit <= 0xDBFF)
            {
                if (available < 2)
                {
                    codePoint = ReplacementCodePoint;
                    return 1;
                }
                const UInt32 low = static_cast<UInt32>(static_cast<UInt16>(text[1]));
                if (low < 0xDC00 || low > 0xDFFF)
                {
                    codePoint = ReplacementCodePoint;
                    return 1;
                }
                codePoint = 0x10000u + ((unit - 0xD800u) << 10) + (low - 0xDC00u);
                return 2;
            }
            if (unit >= 0xDC00 && unit <= 0xDFFF)
            {
                codePoint = ReplacementCodePoint;   // 孤立低位代理
                return 1;
            }
            codePoint = unit;
            return 1;
        }
        else
        {
            const UInt32 value = static_cast<UInt32>(text[0]);
            codePoint = IsValidCodePoint(value) ? value : ReplacementCodePoint;
            return 1;
        }
    }

    template <typename CharT>
    /// <summary>
    /// 把一个码点编码成目标字符类型；返回写入的单元数（UTF-8 最多 4，UTF-16 最多 2）
    ///
    /// 调用方必须提供至少 4 个 CharT 的落点（UTF-16 只会用前 2 个）。
    /// </summary>
    /// <param name="codePoint">其类型与用途由方法签名决定。</param>
    /// <param name="destination">目标对象或目标缓冲区。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline SizeType EncodeCodePoint(UInt32 codePoint, CharT* destination) noexcept
    {
        if (!IsValidCodePoint(codePoint))
        {
            codePoint = ReplacementCodePoint;
        }

        if constexpr (sizeof(CharT) == 1)
        {
            auto* bytes = reinterpret_cast<unsigned char*>(destination);
            if (codePoint < 0x80)
            {
                bytes[0] = static_cast<unsigned char>(codePoint);
                return 1;
            }
            if (codePoint < 0x800)
            {
                bytes[0] = static_cast<unsigned char>(0xC0u | (codePoint >> 6));
                bytes[1] = static_cast<unsigned char>(0x80u | (codePoint & 0x3Fu));
                return 2;
            }
            if (codePoint < 0x10000)
            {
                bytes[0] = static_cast<unsigned char>(0xE0u | (codePoint >> 12));
                bytes[1] = static_cast<unsigned char>(0x80u | ((codePoint >> 6) & 0x3Fu));
                bytes[2] = static_cast<unsigned char>(0x80u | (codePoint & 0x3Fu));
                return 3;
            }
            bytes[0] = static_cast<unsigned char>(0xF0u | (codePoint >> 18));
            bytes[1] = static_cast<unsigned char>(0x80u | ((codePoint >> 12) & 0x3Fu));
            bytes[2] = static_cast<unsigned char>(0x80u | ((codePoint >> 6) & 0x3Fu));
            bytes[3] = static_cast<unsigned char>(0x80u | (codePoint & 0x3Fu));
            return 4;
        }
        else if constexpr (sizeof(CharT) == 2)
        {
            if (codePoint < 0x10000)
            {
                destination[0] = static_cast<CharT>(codePoint);
                return 1;
            }
            const UInt32 offset = codePoint - 0x10000u;
            destination[0] = static_cast<CharT>(0xD800u + (offset >> 10));
            destination[1] = static_cast<CharT>(0xDC00u + (offset & 0x3FFu));
            return 2;
        }
        else
        {
            destination[0] = static_cast<CharT>(codePoint);
            return 1;
        }
    }

    template <typename CharT>
    /// <summary>
    /// 整串是否全为 ASCII（&lt;= 0x7F）。
    ///
    /// 8 路展开，编译器会向量化；命中第一个非 ASCII 立刻返回。
    /// 这是跨宽度转换的快速闸门：标识符、JSON 键、文件名、日志大多纯 ASCII，
    /// 走"逐字符提升/截断"比走码点状态机快一个数量级。
    /// </summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsAscii(const CharT* text, SizeType length) noexcept
    {
        if (text == nullptr)
        {
            return length == 0;
        }

        SizeType index = 0;
        for (; index + 8 <= length; index += 8)
        {
            if (static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index])) > 0x7Fu ||
                static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index + 1])) > 0x7Fu ||
                static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index + 2])) > 0x7Fu ||
                static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index + 3])) > 0x7Fu ||
                static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index + 4])) > 0x7Fu ||
                static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index + 5])) > 0x7Fu ||
                static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index + 6])) > 0x7Fu ||
                static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index + 7])) > 0x7Fu)
            {
                return false;
            }
        }
        for (; index < length; ++index)
        {
            if (static_cast<UInt32>(static_cast<std::make_unsigned_t<CharT>>(text[index])) > 0x7Fu)
            {
                return false;
            }
        }
        return true;
    }

    template <typename CharT>
    /// <summary>判断 <c>IsAscii</c> 描述的条件是否成立。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsAscii(const BasicString<CharT>& value) noexcept
    {
        return IsAscii(value.Data(), value.Length());
    }

    template <typename ToChar, typename FromChar>
    /// <summary>
    /// 整串转换（任意字符宽度 -&gt; 任意字符宽度）
    ///
    /// 先按源编码解码成码点，再按目标编码写出。同宽度时原样返回（零解码）。
    /// </summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline BasicString<ToChar> ConvertString(const FromChar* text, SizeType length)
    {
        if (text == nullptr || length == 0)
        {
            return BasicString<ToChar>();
        }

        if constexpr (std::is_same_v<ToChar, FromChar>)
        {
            return BasicString<ToChar>(text, length);
        }
        else
        {
            // 纯 ASCII：值域 0x00-0x7F 在所有编码里都占一个单元，
            // 直接逐字符提升/截断，省掉整条码点状态机
            if (IsAscii(text, length))
            {
                return BasicString<ToChar>::Build(length, [text, length](ToChar* destination)
                {
                    for (SizeType i = 0; i < length; ++i)
                    {
                        destination[i] = static_cast<ToChar>(text[i]);
                    }
                });
            }

            // 先计算准确的目标长度，再直接写入最终字符串。旧实现经过
            // List<ToChar> 中转，最后 BasicString 又完整复制一次；跨编码转换
            // 现在只保留一次最终分配和一次写入。
            SizeType outputLength = 0;
            SizeType scan = 0;
            while (scan < length)
            {
                UInt32 codePoint = 0;
                const SizeType consumed = DecodeCodePoint(text + scan, length - scan, codePoint);
                if (consumed == 0) { break; }
                scan += consumed;
                ToChar encoded[4] = {};
                const SizeType written = EncodeCodePoint(codePoint, encoded);
                if (outputLength > NumericLimits::MaxValue<SizeType>() - written)
                {
                    return BasicString<ToChar>();
                }
                outputLength += written;
            }

            return BasicString<ToChar>::Build(outputLength,
                [text, length](ToChar* destination)
                {
                    SizeType index = 0;
                    SizeType writtenTotal = 0;
                    while (index < length)
                    {
                        UInt32 codePoint = 0;
                        const SizeType consumed = DecodeCodePoint(text + index,
                                                                  length - index, codePoint);
                        if (consumed == 0) { break; }
                        index += consumed;
                        ToChar encoded[4] = {};
                        const SizeType written = EncodeCodePoint(codePoint, encoded);
                        for (SizeType i = 0; i < written; ++i)
                        {
                            destination[writtenTotal++] = encoded[i];
                        }
                    }
                });
        }
    }

    template <typename ToChar, typename FromChar>
    /// <summary>执行 <c>ConvertString</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
    [[nodiscard]] inline BasicString<ToChar> ConvertString(const BasicString<FromChar>& value)
    {
        return ConvertString<ToChar>(value.Data(), value.Length());
    }

    template <typename CharT>
    /// <summary>执行 <c>ToUtf8</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline U8String ToUtf8(const CharT* text, SizeType length)
    {
        return ConvertString<U8String::CharacterType>(text, length);
    }

    template <typename CharT>
    /// <summary>执行 <c>ToUtf8</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline U8String ToUtf8(const BasicString<CharT>& value)
    {
        return ConvertString<U8String::CharacterType>(value);
    }

    template <typename CharT>
    /// <summary>
    /// 转成平台上的 UTF-16 字符串。
    /// Windows 上返回 U16String = BasicString&lt;wchar_t&gt;，可直接交给 Win32 API；
    /// 其它平台返回 BasicString&lt;char16_t&gt;。要"永远 char16_t"请用 ToChar16。
    /// </summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline U16String ToUtf16(const CharT* text, SizeType length)
    {
        return ConvertString<U16String::CharacterType>(text, length);
    }

    template <typename CharT>
    /// <summary>执行 <c>ToUtf16</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline U16String ToUtf16(const BasicString<CharT>& value)
    {
        return ConvertString<U16String::CharacterType>(value);
    }

    template <typename CharT>
    /// <summary>执行 <c>ToUtf32</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline U32String ToUtf32(const CharT* text, SizeType length)
    {
        return ConvertString<U32String::CharacterType>(text, length);
    }

    template <typename CharT>
    /// <summary>执行 <c>ToUtf32</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline U32String ToUtf32(const BasicString<CharT>& value)
    {
        return ConvertString<U32String::CharacterType>(value);
    }

    template <typename CharT>
    /// <summary>宽度确定的 UTF-16：网络协议 / 文件格式 / 跨平台序列化用这个</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline Char16String ToChar16(const CharT* text, SizeType length)
    {
        return ConvertString<char16_t>(text, length);
    }

    template <typename CharT>
    /// <summary>执行 <c>ToChar16</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline Char16String ToChar16(const BasicString<CharT>& value)
    {
        return ConvertString<char16_t>(value);
    }

    template <typename CharT>
    /// <summary>宽度确定的 UTF-32</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline Char32String ToChar32(const CharT* text, SizeType length)
    {
        return ConvertString<char32_t>(text, length);
    }

    template <typename CharT>
    /// <summary>执行 <c>ToChar32</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline Char32String ToChar32(const BasicString<CharT>& value)
    {
        return ConvertString<char32_t>(value);
    }

    template <typename CharT>
    /// <summary>平台宽字符串：Windows 上是 UTF-16，Unix 上是 UTF-32（由 sizeof(wchar_t) 决定）</summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline WString ToWide(const CharT* text, SizeType length)
    {
        return ConvertString<WString::CharacterType>(text, length);
    }

    template <typename CharT>
    /// <summary>执行 <c>ToWide</c> 定义的操作；具体语义见实现。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline WString ToWide(const BasicString<CharT>& value)
    {
        return ConvertString<WString::CharacterType>(value);
    }

    template <typename CharT>
    /// <summary>
    /// 严格校验：整串都能解码成合法码点才返回 true
    ///
    /// 与 ConvertString 的"宽容"口径相反，用于边界检查（例如验证外部输入、
    /// 或者在解码前先判断要不要走严格路径）。
    /// </summary>
    /// <param name="text">输入文本（UTF-8 编码）。</param>
    /// <param name="length">长度（元素个数或字节数）。</param>
    /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
    [[nodiscard]] inline bool IsValidString(const CharT* text, SizeType length) noexcept
    {
        if (text == nullptr)
        {
            return length == 0;
        }
        SizeType index = 0;
        while (index < length)
        {
            UInt32 codePoint = 0;
            const SizeType consumed = DecodeCodePoint(text + index, length - index, codePoint);
            if (consumed == 0)
            {
                return false;
            }
            if (codePoint == ReplacementCodePoint)
            {
                // 输入里本来就写的 U+FFFD 是合法的；只有解码失败才会"变成"它，
                // 所以这里要单独判断一次原始序列是否真的编码了 U+FFFD。
                const bool genuineReplacement =
                    (sizeof(CharT) == 1)
                        ? (consumed == 3 &&
                           static_cast<unsigned char>(text[index]) == 0xEF &&
                           static_cast<unsigned char>(text[index + 1]) == 0xBF &&
                           static_cast<unsigned char>(text[index + 2]) == 0xBD)
                        : (static_cast<UInt32>(text[index]) == ReplacementCodePoint);
                if (!genuineReplacement)
                {
                    return false;
                }
            }
            index += consumed;
        }
        return true;
    }

    template <typename CharT>
    /// <summary>判断 <c>IsValidString</c> 描述的条件是否成立。</summary>
    /// <param name="value">要写入、比较或匹配的值。</param>
    /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
    [[nodiscard]] inline bool IsValidString(const BasicString<CharT>& value) noexcept
    {
        return IsValidString(value.Data(), value.Length());
    }
}  // namespace ASL::Unicode
