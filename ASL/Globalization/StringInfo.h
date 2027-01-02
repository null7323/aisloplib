#pragma once

// ============================================================================
//  ASL/Globalization/StringInfo.h
//  文本元素与国际化域名（对应 System.Globalization.StringInfo / IdnMapping）
//
//  StringInfo
//  --------------------------------------------------------------------------
//  "文本元素"（text element）≈ 用户眼中的一个字：一个基字符加上它后面的
//  组合附加符、变体选择符，以及 ZWJ 连接的表情序列都算同一个元素。
//  完整的字素簇分割需要 Unicode 的 Grapheme_Cluster_Break 属性表（上千条），
//  这里实现的是覆盖日常场景的近似规则：
//    * 基字符 + 后续组合符（U+0300..U+036F、U+1AB0..U+1AFF、U+20D0..U+20FF、
//      U+FE20..U+FE2F）算一个元素；
//    * 变体选择符（U+FE00..U+FE0F、U+E0100..U+E01EF）跟随前一个元素；
//    * ZWJ（U+200D）与前后各一个码点合并（表情家庭、职业等序列）；
//    * 两个区域指示符（U+1F1E6..U+1F1FF）合成一个旗帜；
//    * CR LF 视为一个元素。
//
//  IdnMapping
//  --------------------------------------------------------------------------
//  按 RFC 3492 实现 Punycode：`中文.com` ↔ `xn--fiq228c.com`。
//  仅做编码/解码，不做 IDNA2008 的上下文规则校验（那需要 UTS#46 的完整表）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Text/Encoding.h"
#include "../Text/Unicode.h"

namespace ASL::Globalization
{
    // ========================================================================
    //  StringInfo
    // ========================================================================
    /// <summary>类型 <c>StringInfo</c>：职责与用法见下列公开成员。</summary>
    class StringInfo
    {
    private:
        /// <summary>保存 <c>textValue</c> 的状态；类型与取值范围见声明。</summary>
        String textValue;

        /// <summary>把 String 解码成码点序列（下标与字节位置一一对应，便于切片）</summary>
        struct CodePointPosition
        {
            /// <summary>保存 <c>CodePoint</c> 的状态；类型与取值范围见声明。</summary>
            UInt32 CodePoint;
            /// <summary>保存 <c>ByteOffset</c> 的状态；类型与取值范围见声明。</summary>
            SizeType ByteOffset;
            /// <summary>保存 <c>ByteLength</c> 的状态；类型与取值范围见声明。</summary>
            SizeType ByteLength;
        };

        /// <summary>提供 <c>DecodeCodePoints</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<CodePointPosition> DecodeCodePoints(const String& text)
        {
            Collections::List<CodePointPosition> points;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                UInt32 codePoint = 0;
                SizeType consumed = ::ASL::Text::Utf8Codec::DecodeUtf8(text.Data() + index, text.Length() - index,
                                                        codePoint);
                if (consumed == 0)
                {
                    codePoint = static_cast<UInt8>(text[index]);
                    consumed = 1;
                }
                points.PushBack(CodePointPosition{ codePoint, index, consumed });
                index += consumed;
            }
            return points;
        }

        /// <summary>判断 <c>IsCombiningMark</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsCombiningMark(UInt32 codePoint) noexcept
        {
            return (codePoint >= 0x0300 && codePoint <= 0x036F) ||
                   (codePoint >= 0x1AB0 && codePoint <= 0x1AFF) ||
                   (codePoint >= 0x1DC0 && codePoint <= 0x1DFF) ||
                   (codePoint >= 0x20D0 && codePoint <= 0x20FF) ||
                   (codePoint >= 0xFE20 && codePoint <= 0xFE2F);
        }

        /// <summary>附加在基字符之后的"延伸符"：变体选择符与 ZWJ</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsExtender(UInt32 codePoint) noexcept
        {
            return (codePoint >= 0xFE00 && codePoint <= 0xFE0F) ||
                   (codePoint >= 0xE0100 && codePoint <= 0xE01EF) || codePoint == 0x200D;
        }

        /// <summary>判断 <c>IsRegionalIndicator</c> 描述的条件是否成立。</summary>
        /// <param name="codePoint">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static bool IsRegionalIndicator(UInt32 codePoint) noexcept
        {
            return codePoint >= 0x1F1E6 && codePoint <= 0x1F1FF;
        }

        /// <summary>计算每个"文本元素"的起始字节偏移</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] static Collections::List<SizeType> ComputeElementStarts(const String& text)
        {
            Collections::List<CodePointPosition> points = DecodeCodePoints(text);
            Collections::List<SizeType> starts;
            SizeType index = 0;
            while (index < points.Count())
            {
                starts.PushBack(points[index].ByteOffset);
                UInt32 current = points[index].CodePoint;
                SizeType next = index + 1;

                // CR LF 作为一个元素
                if (current == '\r' && next < points.Count() && points[next].CodePoint == '\n')
                {
                    index = next + 1;
                    continue;
                }

                // 区域指示符成对
                if (IsRegionalIndicator(current) && next < points.Count() &&
                    IsRegionalIndicator(points[next].CodePoint))
                {
                    index = next + 1;
                    continue;
                }

                // 吃掉后续的组合符、变体选择符；ZWJ 之后紧跟的码点也属于同一元素
                // （表情家庭/职业序列就是 "基字符 ZWJ 基字符 ZWJ ..." 的形式）
                while (next < points.Count())
                {
                    UInt32 following = points[next].CodePoint;
                    if (IsCombiningMark(following) || IsExtender(following))
                    {
                        ++next;
                        continue;
                    }
                    if (next > index && points[next - 1].CodePoint == 0x200D)
                    {
                        ++next;
                        continue;
                    }
                    break;
                }
                index = next;
            }
            return starts;
        }

    public:
        /// <summary>提供 <c>StringInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        StringInfo()
        {}

        /// <summary>提供 <c>StringInfo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit StringInfo(const String& text)
            : textValue(text)
        {}

        /// <summary>设置 <c>SetText</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetText(const String& text)
        {
            textValue = text;
        }

        /// <summary>提供 <c>Text</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const String& Text() const noexcept
        {
            return textValue;
        }

        /// <summary>文本元素个数</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Int32 LengthInTextElements(const String& text)
        {
            return static_cast<Int32>(ComputeElementStarts(text).Count());
        }

        /// <summary>返回 <c>LengthInTextElements</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] Int32 LengthInTextElements() const
        {
            return LengthInTextElements(textValue);
        }

        /// <summary>每个元素的起始下标（等价于 .NET 的 ParseCombiningCharacters）</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] static Collections::List<SizeType> ParseCombiningCharacters(const String& text)
        {
            return ComputeElementStarts(text);
        }

        /// <summary>取第 index 个文本元素</summary>
        [[nodiscard]] static String GetNextTextElement(const String& text, SizeType index,
                                                       SizeType& nextIndex)
        {
            Collections::List<SizeType> starts = ComputeElementStarts(text);
            if (index >= text.Length() || starts.IsEmpty())
            {
                nextIndex = text.Length();
                return String();
            }
            for (SizeType i = 0; i < starts.Count(); ++i)
            {
                if (starts[i] == index)
                {
                    SizeType end = (i + 1 < starts.Count()) ? starts[i + 1] : text.Length();
                    nextIndex = end;
                    return String(text.Data() + index, end - index);
                }
            }
            nextIndex = index + 1;
            return String(text.Data() + index, 1);
        }

        /// <summary>获取 <c>GetNextTextElement</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <param name="index">从 0 开始的位置索引；越界行为见实现。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] static String GetNextTextElement(const String& text, SizeType index)
        {
            SizeType next = index;
            return GetNextTextElement(text, index, next);
        }

        /// <summary>按文本元素切片</summary>
        [[nodiscard]] static String SubstringByTextElements(const String& text, Int32 startingIndex,
                                                            Int32 count)
        {
            Collections::List<SizeType> starts = ComputeElementStarts(text);
            if (startingIndex < 0 || count < 0 ||
                static_cast<SizeType>(startingIndex) > starts.Count())
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("startingIndex");
            }
            SizeType start = starts[static_cast<SizeType>(startingIndex)];
            SizeType endIndex = static_cast<SizeType>(startingIndex) + static_cast<SizeType>(count);
            SizeType end = endIndex >= starts.Count() ? text.Length() : starts[endIndex];
            return String(text.Data() + start, end - start);
        }

        /// <summary>提供 <c>SubstringByTextElements</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="startingIndex">其类型与用途由方法签名决定。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] String SubstringByTextElements(Int32 startingIndex, Int32 count) const
        {
            return SubstringByTextElements(textValue, startingIndex, count);
        }
    };

    // ========================================================================
    //  IdnMapping（Punycode，RFC 3492）
    // ========================================================================
    /// <summary>类型 <c>IdnMapping</c>：职责与用法见下列公开成员。</summary>
    class IdnMapping
    {
    private:
        /// <summary>保存 <c>Base</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 Base = 36;
        /// <summary>保存 <c>TMin</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 TMin = 1;
        /// <summary>保存 <c>TMax</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 TMax = 26;
        /// <summary>保存 <c>Skew</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 Skew = 38;
        /// <summary>保存 <c>Damp</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 Damp = 700;
        /// <summary>保存 <c>InitialBias</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 InitialBias = 72;
        /// <summary>保存 <c>InitialN</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr UInt32 InitialN = 128;

        /// <summary>提供 <c>EncodeDigit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="digit">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static char EncodeDigit(UInt32 digit) noexcept
        {
            // 0..25 → a..z，26..35 → 0..9
            return static_cast<char>(digit < 26 ? 'a' + digit : '0' + (digit - 26));
        }

        /// <summary>提供 <c>DecodeDigit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="character">其类型与用途由方法签名决定。</param>
        /// <param name="digit">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool DecodeDigit(char character, UInt32& digit) noexcept
        {
            if (character >= 'a' && character <= 'z')
            {
                digit = static_cast<UInt32>(character - 'a');
                return true;
            }
            if (character >= 'A' && character <= 'Z')
            {
                digit = static_cast<UInt32>(character - 'A');
                return true;
            }
            if (character >= '0' && character <= '9')
            {
                digit = static_cast<UInt32>(character - '0') + 26;
                return true;
            }
            return false;
        }

        /// <summary>提供 <c>Adapt</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="delta">增量；正负号表示方向。</param>
        /// <param name="pointCount">其类型与用途由方法签名决定。</param>
        /// <param name="firstTime">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static UInt32 Adapt(UInt32 delta, UInt32 pointCount, bool firstTime) noexcept
        {
            delta = firstTime ? delta / Damp : delta / 2;
            delta += delta / pointCount;
            UInt32 k = 0;
            while (delta > ((Base - TMin) * TMax) / 2)
            {
                delta /= Base - TMin;
                k += Base;
            }
            return k + (Base - TMin + 1) * delta / (delta + Skew);
        }

        /// <summary>把一个标签编码成 Punycode（不含 "xn--" 前缀）</summary>
        /// <param name="codePoints">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String EncodeLabel(const Collections::List<UInt32>& codePoints)
        {
            StringBuilder output;
            // 先输出所有 ASCII 码点
            for (UInt32 codePoint : codePoints)
            {
                if (codePoint < 0x80)
                {
                    output.Append(static_cast<char>(codePoint));
                }
            }
            SizeType handled = 0;
            for (UInt32 codePoint : codePoints)
            {
                if (codePoint < 0x80)
                {
                    ++handled;
                }
            }
            if (handled > 0 && handled < codePoints.Count())
            {
                output.Append('-');
            }

            UInt32 n = InitialN;
            UInt32 delta = 0;
            UInt32 bias = InitialBias;

            while (handled < codePoints.Count())
            {
                // 找下一个要编码的最小码点
                UInt32 next = 0xFFFFFFFFu;
                for (UInt32 codePoint : codePoints)
                {
                    if (codePoint >= n && codePoint < next)
                    {
                        next = codePoint;
                    }
                }
                if (next == 0xFFFFFFFFu)
                {
                    break;
                }
                UInt32 increment = (next - n) * (static_cast<UInt32>(handled) + 1);
                delta += increment;
                n = next;

                for (UInt32 codePoint : codePoints)
                {
                    if (codePoint < n)
                    {
                        ++delta;
                    }
                    if (codePoint != n)
                    {
                        continue;
                    }
                    UInt32 q = delta;
                    for (UInt32 k = Base;; k += Base)
                    {
                        UInt32 t = k <= bias ? TMin : (k >= bias + TMax ? TMax : k - bias);
                        if (q < t)
                        {
                            break;
                        }
                        UInt32 encoded = t + (q - t) % (Base - t);
                        output.Append(EncodeDigit(encoded));
                        q = (q - t) / (Base - t);
                    }
                    output.Append(EncodeDigit(q));
                    bias = Adapt(delta, static_cast<UInt32>(handled) + 1, handled == 0);
                    delta = 0;
                    ++handled;
                }
                ++delta;
                ++n;
            }
            return output.ToStringMove();
        }

        /// <summary>解码 Punycode 标签；失败返回 false</summary>
        /// <param name="label">其类型与用途由方法签名决定。</param>
        /// <param name="output">输出缓冲；成功时被写入结果。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static bool DecodeLabel(const String& label, Collections::List<UInt32>& output)
        {
            output.Clear();
            output.Reserve(label.Length());
            SizeType delimiter = InvalidIndex;
            const SizeType labelLength = label.Length();
            for (SizeType i = 0; i < labelLength; ++i)
            {
                if (label[i] == '-')
                {
                    delimiter = i;
                }
            }

            SizeType index = 0;
            if (delimiter != InvalidIndex)
            {
                for (SizeType i = 0; i < delimiter; ++i)
                {
                    output.PushBack(static_cast<UInt32>(static_cast<UInt8>(label[i])));
                }
                index = delimiter + 1;
            }

            UInt32 n = InitialN;
            UInt32 bias = InitialBias;
            UInt32 i = 0;

            while (index < label.Length())
            {
                UInt32 oldI = i;
                UInt32 w = 1;
                for (UInt32 k = Base;; k += Base)
                {
                    if (index >= label.Length())
                    {
                        return false;
                    }
                    UInt32 digit = 0;
                    if (!DecodeDigit(label[index], digit))
                    {
                        return false;
                    }
                    ++index;
                    i += digit * w;
                    UInt32 t = k <= bias ? TMin : (k >= bias + TMax ? TMax : k - bias);
                    if (digit < t)
                    {
                        break;
                    }
                    w *= Base - t;
                    if (w > 0x7FFFFFFF)
                    {
                        return false;
                    }
                }
                UInt32 count = static_cast<UInt32>(output.Count()) + 1;
                bias = Adapt(i - oldI, count, oldI == 0);
                n += i / count;
                i %= count;
                if (n > 0x10FFFF)
                {
                    return false;
                }
                output.Insert(output.Begin() + i, n);
                ++i;
            }
            return true;
        }

        /// <summary>提供 <c>CodePointsToUtf8</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="codePoints">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String CodePointsToUtf8(const Collections::List<UInt32>& codePoints)
        {
            StringBuilder builder;
            char buffer[4];
            for (UInt32 codePoint : codePoints)
            {
                SizeType written = ::ASL::Text::Utf8Codec::EncodeUtf8(codePoint, buffer);
                builder.Append(buffer, written);
            }
            return builder.ToStringMove();
        }

        /// <summary>提供 <c>Utf8ToCodePoints</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Collections::List<UInt32> Utf8ToCodePoints(const String& text)
        {
            Collections::List<UInt32> points;
            SizeType index = 0;
            const SizeType textLength = text.Length();
            while (index < textLength)
            {
                UInt32 codePoint = 0;
                SizeType consumed = ::ASL::Text::Utf8Codec::DecodeUtf8(text.Data() + index, text.Length() - index,
                                                        codePoint);
                if (consumed == 0)
                {
                    codePoint = static_cast<UInt8>(text[index]);
                    consumed = 1;
                }
                points.PushBack(codePoint);
                index += consumed;
            }
            return points;
        }

        /// <summary>判断 <c>IsAsciiOnly</c> 描述的条件是否成立。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        static bool IsAsciiOnly(const String& text) noexcept
        {
            const SizeType textLength = text.Length();
            for (SizeType i = 0; i < textLength; ++i)
            {
                if (static_cast<UInt8>(text[i]) >= 0x80)
                {
                    return false;
                }
            }
            return true;
        }

    public:
        /// <summary>提供 <c>IdnMapping</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        IdnMapping() = default;

        /// <summary>提供 <c>AllowUnassigned</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool AllowUnassigned() const noexcept
        {
            return allowUnassigned;
        }

        /// <summary>设置 <c>SetAllowUnassigned</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAllowUnassigned(bool value) noexcept
        {
            allowUnassigned = value;
        }

        /// <summary>Unicode 域名 → ASCII（IDN）形式</summary>
        /// <param name="unicode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetAscii(const String& unicode)
        {
            StringBuilder result;
            SizeType labelStart = 0;
            for (SizeType i = 0; i <= unicode.Length(); ++i)
            {
                // 分隔符只认 ASCII '.'：String 内部是 UTF-8，
                // 全角句号（U+3002）等字符需要调用方先规范化。
                bool boundary = (i == unicode.Length()) || unicode[i] == '.';
                if (!boundary)
                {
                    continue;
                }
                if (i > labelStart)
                {
                    String label(unicode.Data() + labelStart, i - labelStart);
                    if (IsAsciiOnly(label))
                    {
                        result.Append(label.CStr(), label.Length());
                    }
                    else
                    {
                        String encoded = EncodeLabel(Utf8ToCodePoints(label));
                        result.Append("xn--");
                        result.Append(encoded.CStr(), encoded.Length());
                    }
                }
                if (i < unicode.Length())
                {
                    result.Append('.');
                }
                labelStart = i + 1;
            }
            return result.ToStringMove();
        }

        /// <summary>ASCII（IDN）形式 → Unicode 域名</summary>
        /// <param name="ascii">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static String GetUnicode(const String& ascii)
        {
            StringBuilder result;
            SizeType labelStart = 0;
            for (SizeType i = 0; i <= ascii.Length(); ++i)
            {
                if (i != ascii.Length() && ascii[i] != '.')
                {
                    continue;
                }
                if (i > labelStart)
                {
                    String label(ascii.Data() + labelStart, i - labelStart);
                    bool isPunycode = label.Length() > 4 &&
                                      (label[0] == 'x' || label[0] == 'X') &&
                                      (label[1] == 'n' || label[1] == 'N') && label[2] == '-' &&
                                      label[3] == '-';
                    if (!isPunycode)
                    {
                        result.Append(label.CStr(), label.Length());
                    }
                    else
                    {
                        String encoded(label.Data() + 4, label.Length() - 4);
                        Collections::List<UInt32> codePoints;
                        if (DecodeLabel(encoded, codePoints))
                        {
                            String decoded = CodePointsToUtf8(codePoints);
                            result.Append(decoded.CStr(), decoded.Length());
                        }
                        else
                        {
                            result.Append(label.CStr(), label.Length());
                        }
                    }
                }
                if (i < ascii.Length())
                {
                    result.Append('.');
                }
                labelStart = i + 1;
            }
            return result.ToStringMove();
        }

        /// <summary>获取 <c>GetAsciiOf</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="unicode">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetAsciiOf(const String& unicode) const
        {
            return GetAscii(unicode);
        }

        /// <summary>获取 <c>GetUnicodeOf</c> 对应的值；只读，不改变对象状态。</summary>
        /// <param name="ascii">其类型与用途由方法签名决定。</param>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] String GetUnicodeOf(const String& ascii) const
        {
            return GetUnicode(ascii);
        }

    private:
        /// <summary>保存 <c>allowUnassigned</c> 的状态；类型与取值范围见声明。</summary>
        bool allowUnassigned = false;
    };
}  // namespace ASL::Globalization
