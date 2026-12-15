#pragma once

// ============================================================================
//  ASL/Globalization/Punycode.h
//  Punycode（RFC 3492）与 IDN 域名转换（RFC 3490 / IDNA2008 简化版）
//
//    * Punycode —— 单个标签的双向编解码：
//                     Encode：UTF-8 标签 → 纯 ASCII punycode（不含 xn-- 前缀）
//                     Decode：punycode ASCII → UTF-8 标签
//    * IdnMapping —— 域名级转换（对应 .NET System.Globalization.IdnMapping）：
//                     GetAscii：逐标签 Punycode + "xn--" 前缀
//                     GetUnicode：把 xn-- 标签解码回 Unicode
//
//  算法完全按 RFC 3492 实现（base=36、tmin=1、tmax=26、skew=38、damp=700、
//  初始 bias=72、初始 n=0x80），测试向量取自 RFC 3492 第 7.1 节。
//  标签长度限制与 STD3 字符校验由 Globalization::IdnMapping（StringInfo.h）
//  在域名层负责；这里只做算法本体，便于单元测试与复用。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../String.h"
#include "../Text/Unicode.h"

#include <cstring>

namespace ASL::Globalization
{
    // ========================================================================
    //  Punycode —— RFC 3492 单标签编解码
    // ========================================================================
    /// <summary>类型 <c>Punycode</c>：职责与用法见下列公开成员。</summary>
    class Punycode final
    {
    public:
        /// <summary>ACE 前缀（ASCII Compatible Encoding）。</summary>
        static constexpr const char* AcePrefix = "xn--";
        /// <summary>base 参数。</summary>
        static constexpr UInt32 Base = 36;
        /// <summary>tmin 参数。</summary>
        static constexpr UInt32 Tmin = 1;
        /// <summary>tmax 参数。</summary>
        static constexpr UInt32 Tmax = 26;
        /// <summary>skew 参数。</summary>
        static constexpr UInt32 Skew = 38;
        /// <summary>damp 参数（首个 adapt 用）。</summary>
        static constexpr UInt32 Damp = 700;
        /// <summary>初始 bias。</summary>
        static constexpr UInt32 InitialBias = 72;
        /// <summary>初始 n（第一个非 ASCII 码点）。</summary>
        static constexpr UInt32 InitialN = 0x80u;

        /// <summary>构造 <c>Punycode</c>：按参数初始化实例。</summary>
        Punycode() = delete;

        /// <summary>bias 适配函数（RFC 3492 6.1）。</summary>
        /// <param name="delta">累积 delta。</param>
        /// <param name="pointCount">已输出码点数。</param>
        /// <param name="firstTime">是否第一次（用 damp）。</param>
        /// <returns>新的 bias。</returns>
        [[nodiscard]] static UInt32 Adapt(UInt32 delta, SizeType pointCount,
                                          bool firstTime) noexcept
        {
            delta = firstTime ? delta / Damp : delta / 2u;
            delta += delta / static_cast<UInt32>(pointCount);
            UInt32 k = 0;
            while (delta > ((Base - Tmin) * Tmax) / 2u)
            {
                delta /= Base - Tmin;
                k += Base;
            }
            return k + (((Base - Tmin + 1u) * delta) / (delta + Skew));
        }

        /// <summary>把 0..35 编码为 punycode 字符（0..25 → a..z，26..35 → 0..9）。</summary>
        /// <param name="value">数字值。</param>
        /// <returns>对应字符。</returns>
        [[nodiscard]] static char DigitChar(UInt32 value) noexcept
        {
            return value < 26u ? static_cast<char>('a' + value)
                               : static_cast<char>('0' + value - 26u);
        }

        /// <summary>解码一个 punycode 字符（大小写不敏感）；非法返回 false。</summary>
        /// <param name="character">字符。</param>
        /// <param name="value">输出数字值。</param>
        /// <returns>是否合法。</returns>
        [[nodiscard]] static bool TryDigitValue(char character, UInt32& value) noexcept
        {
            if (character >= 'a' && character <= 'z')
            {
                value = static_cast<UInt32>(character - 'a');
                return true;
            }
            if (character >= 'A' && character <= 'Z')
            {
                value = static_cast<UInt32>(character - 'A');
                return true;
            }
            if (character >= '0' && character <= '9')
            {
                value = static_cast<UInt32>(character - '0') + 26u;
                return true;
            }
            return false;
        }

        /// <summary>把 UTF-8 标签编码为 punycode ASCII（不带 xn-- 前缀）。</summary>
        /// <param name="utf8Text">UTF-8 编码的标签文本。</param>
        /// <param name="output">输出 ASCII 文本；失败时不修改。</param>
        /// <returns>输入含非法 UTF-8 时 false。</returns>
        [[nodiscard]] static bool TryEncode(const StringView& utf8Text, String& output)
        {
            // 第一步：把 UTF-8 拆成码点表（同时校验合法性）
            Collections::List<UInt32> codePoints;
            const Byte* bytes = reinterpret_cast<const Byte*>(utf8Text.Data());
            SizeType index = 0;
            while (index < utf8Text.Length())
            {
                SizeType consumed = 0;
                const Text::Rune rune = Text::Rune::DecodeUtf8(bytes + index,
                                                               utf8Text.Length() - index,
                                                               consumed);
                if (consumed == 0)
                {
                    return false;
                }
                codePoints.PushBack(rune.Value);
                index += consumed;
            }

            String result;
            // 基本（ASCII）码点直接抄过去
            SizeType basicCount = 0;
            for (SizeType i = 0; i < codePoints.Count(); ++i)
            {
                if (codePoints[i] < InitialN)
                {
                    result.Append(static_cast<char>(codePoints[i]));
                    ++basicCount;
                }
            }
            const bool hasNonBasic = basicCount < codePoints.Count();
            if (hasNonBasic && basicCount > 0)
            {
                result.Append('-');
            }

            // 泛化变长整数编码（RFC 3492 6.3）
            UInt32 n = InitialN;
            UInt32 delta = 0;
            UInt32 bias = InitialBias;
            SizeType handled = basicCount;
            while (handled < codePoints.Count())
            {
                // 所有未处理码点里 >= n 的最小值
                UInt32 minimum = 0x110000u;
                for (SizeType i = 0; i < codePoints.Count(); ++i)
                {
                    if (codePoints[i] >= n && codePoints[i] < minimum)
                    {
                        minimum = codePoints[i];
                    }
                }
                // delta 溢出保护：码点最多 0x110000 个候选，delta 有界
                const UInt64 delta64 =
                    static_cast<UInt64>(delta) +
                    static_cast<UInt64>(minimum - n) * static_cast<UInt64>(handled + 1u);
                if (delta64 > 0xFFFFFFFFull)
                {
                    return false;
                }
                delta = static_cast<UInt32>(delta64);
                n = minimum;

                for (SizeType i = 0; i < codePoints.Count(); ++i)
                {
                    const UInt32 current = codePoints[i];
                    if (current < n)
                    {
                        ++delta;
                        continue;
                    }
                    if (current > n)
                    {
                        continue;
                    }
                    // 编码 delta（阈值序列 t(k)）
                    UInt64 q = delta;
                    bool overflow = false;
                    for (UInt64 k = Base;; k += Base)
                    {
                        UInt32 threshold =
                            (k <= bias) ? Tmin
                                        : ((k >= bias + Tmax) ? Tmax
                                                              : static_cast<UInt32>(k - bias));
                        if (q < threshold)
                        {
                            result.Append(DigitChar(static_cast<UInt32>(q)));
                            break;
                        }
                        // RFC 3492：输出 digit(t + (q-t) % (base-t))，再令 q = (q-t) / (base-t)
                        const UInt64 divisor = Base - threshold;
                        const UInt64 remainder = (q - threshold) % divisor;
                        result.Append(DigitChar(threshold + static_cast<UInt32>(remainder)));
                        q = (q - threshold) / divisor;
                        if (q > 0xFFFFFFFFull)
                        {
                            overflow = true;
                            break;
                        }
                    }
                    if (overflow)
                    {
                        return false;
                    }
                    bias = Adapt(delta, handled + 1u, handled == basicCount);
                    delta = 0;
                    ++handled;
                }
                ++delta;
                ++n;
            }

            output = std::move(result);
            return true;
        }

        /// <summary>把 UTF-8 标签编码为 punycode；非法输入返回空串。</summary>
        /// <param name="utf8Text">UTF-8 编码的标签文本。</param>
        /// <returns>ASCII punycode 文本（不含 xn-- 前缀）；失败时为空。</returns>
        [[nodiscard]] static String Encode(const StringView& utf8Text)
        {
            String result;
            if (!TryEncode(utf8Text, result))
            {
                return String();
            }
            return result;
        }

        /// <summary>把 punycode ASCII 标签解码为 UTF-8。</summary>
        /// <param name="ascii">punycode 文本（不含 xn-- 前缀）。</param>
        /// <param name="output">输出 UTF-8 文本；失败时不修改。</param>
        /// <returns>格式非法（非法字符 / 溢出 / 非法码点）时 false。</returns>
        [[nodiscard]] static bool TryDecode(const StringView& ascii, String& output)
        {
            if (ascii.IsEmpty())
            {
                return false;
            }

            // 定位最后一个 '-' 之前的基本码点部分（RFC 3492：分隔符本身要跳过）
            SizeType basicLength = 0;
            bool hasDelimiter = false;
            for (SizeType i = ascii.Length(); i > 0; --i)
            {
                if (ascii[i - 1] == '-')
                {
                    basicLength = i - 1;
                    hasDelimiter = true;
                    break;
                }
            }

            Collections::List<UInt32> codePoints;
            for (SizeType i = 0; i < basicLength; ++i)
            {
                const unsigned char current = static_cast<unsigned char>(ascii[i]);
                if (current >= 0x80u)
                {
                    return false;   // 基本段必须是 ASCII
                }
                codePoints.PushBack(current);
            }

            UInt32 n = InitialN;
            UInt64 i = 0;
            UInt32 bias = InitialBias;
            // 无分隔符时从 0 开始；有分隔符时跳过分隔符本身
            SizeType position = hasDelimiter ? (basicLength + 1) : 0;
            while (position < ascii.Length())
            {
                const UInt64 oldI = i;
                UInt64 weight = 1;
                for (UInt64 k = Base;; k += Base)
                {
                    if (position >= ascii.Length())
                    {
                        return false;
                    }
                    UInt32 digit = 0;
                    if (!TryDigitValue(ascii[position++], digit))
                    {
                        return false;
                    }
                    i += static_cast<UInt64>(digit) * weight;
                    if (i > 0x7FFFFFFFFFull)
                    {
                        return false;   // i 溢出保护（留足 0x10FFFF*pointCount 余量）
                    }
                    const UInt64 k64 = k;
                    const UInt32 threshold =
                        (k64 <= bias) ? Tmin
                                      : ((k64 >= bias + Tmax) ? Tmax
                                                              : static_cast<UInt32>(k64 - bias));
                    if (digit < threshold)
                    {
                        break;
                    }
                    weight *= (Base - threshold);
                    if (weight > 0x7FFFFFFFFFull)
                    {
                        return false;
                    }
                }
                const SizeType outCount = codePoints.Count() + 1u;
                bias = Adapt(static_cast<UInt32>(i - oldI), outCount, oldI == 0);
                // n += i / outCount（带溢出检查）；i %= outCount
                const UInt64 advance = i / static_cast<UInt64>(outCount);
                if (advance > 0x110000ull || n + static_cast<UInt32>(advance) > 0x10FFFFu)
                {
                    return false;
                }
                n += static_cast<UInt32>(advance);
                i %= static_cast<UInt64>(outCount);
                if (!Text::Rune::IsValidCodePoint(n))
                {
                    return false;   // 代理区与越界码点都拒绝
                }
                codePoints.Insert(static_cast<Int32>(i), n);
                i += 1;
            }

            // 码点表 → UTF-8
            String result;
            char encoded[4];
            for (SizeType index = 0; index < codePoints.Count(); ++index)
            {
                const SizeType written = Text::Utf8Codec::EncodeUtf8(codePoints[index], encoded);
                if (written == 0)
                {
                    return false;
                }
                result.Append(encoded, written);
            }
            output = std::move(result);
            return true;
        }

        /// <summary>把 punycode ASCII 标签解码为 UTF-8；非法输入返回空串。</summary>
        /// <param name="ascii">punycode 文本（不含 xn-- 前缀）。</param>
        /// <returns>UTF-8 文本；失败时为空。</returns>
        [[nodiscard]] static String Decode(const StringView& ascii)
        {
            String result;
            if (!TryDecode(ascii, result))
            {
                return String();
            }
            return result;
        }
    };

}  // namespace ASL::Globalization
