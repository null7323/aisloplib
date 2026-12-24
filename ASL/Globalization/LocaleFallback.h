#pragma once

/// <summary>
/// ASL/Globalization/LocaleFallback.h —— BCP-47 风格语言标签的回退链生成与解析。
/// </summary>
/// <remarks>
/// 设计要点
/// ---------------------------------------------------------------------------
/// 1. Chain 把 tag 按 '-' 逐段截断，逐段做大小写标准化后依次丢弃末段，
///    得到从最具体到最笼统的候选链，末项是可配置的 finalTag（默认 "und"）。
/// 2. 空段（连续 '-' 产生的空串）与重复段（大小写标准化后相等的子段）被忽略。
/// 3. 大小写标准化规则：首段（语言）全小写；4 个 ASCII 字母的子段（脚本）
///    首字母大写、其余小写；其余子段（地区或其数字写法）全大写。
/// 4. Resolve 按链的先后顺序，在 available 中做 OrdinalIgnoreCase 匹配，
///    返回第一个命中的链项；全部落空时返回空 String。
/// </remarks>

#include "../Core/Types.h"
#include "../String.h"
#include "../Collections/List.h"

namespace ASL::Globalization
{
    /// <summary>
    /// LocaleFallback —— BCP-47 风格语言标签的回退链生成与解析。
    /// </summary>
    class LocaleFallback final
    {
    private:
        /// <summary>把 ASCII 大写字母折成小写；非 ASCII 字母原样返回。</summary>
        /// <param name="value">待折叠的字符。</param>
        /// <returns>折叠后的字符。</returns>
        [[nodiscard]] static char LowerAscii(char value) noexcept
        {
            return (value >= 'A' && value <= 'Z')
                       ? static_cast<char>(value + ('a' - 'A'))
                       : value;
        }

        /// <summary>把 ASCII 小写字母折成大写；非 ASCII 字母原样返回。</summary>
        /// <param name="value">待折叠的字符。</param>
        /// <returns>折叠后的字符。</returns>
        [[nodiscard]] static char UpperAscii(char value) noexcept
        {
            return (value >= 'a' && value <= 'z')
                       ? static_cast<char>(value - ('a' - 'A'))
                       : value;
        }

        /// <summary>是否为一个 ASCII 字母。</summary>
        /// <param name="value">待判定的字符。</param>
        /// <returns>是字母则为 true。</returns>
        [[nodiscard]] static bool IsAsciiLetter(char value) noexcept
        {
            return (value >= 'a' && value <= 'z') || (value >= 'A' && value <= 'Z');
        }

        /// <summary>
        /// 对单个子段做大小写标准化。
        /// </summary>
        /// <param name="segment">源子段（中间不能含 '-'）。</param>
        /// <param name="language">该子段是否为语言段（首段）。</param>
        /// <returns>标准化后的子段。</returns>
        [[nodiscard]] static String NormalizeSegment(StringView segment, bool language)
        {
            bool script = false;
            if (!language && segment.Length() == 4)
            {
                script = true;
                const SizeType segmentLength = segment.Length();
                for (SizeType i = 0; i < segmentLength; ++i)
                {
                    if (!IsAsciiLetter(segment[i]))
                    {
                        script = false;
                        break;
                    }
                }
            }

            Collections::List<char> buffer;
            const SizeType segmentLength = segment.Length();
            for (SizeType i = 0; i < segmentLength; ++i)
            {
                char current = segment[i];
                if (language || script)
                {
                    current = (script && i == 0) ? UpperAscii(current) : LowerAscii(current);
                }
                else
                {
                    current = UpperAscii(current);
                }
                buffer.Add(current);
            }
            return String(buffer.Data(), buffer.Count());
        }

        /// <summary>用 '-' 连接 parts 的前 count 项。</summary>
        /// <param name="parts">子段列表。</param>
        /// <param name="count">要连接的前缀长度（至少为 1）。</param>
        /// <returns>连接后的字符串。</returns>
        [[nodiscard]] static String Join(const Collections::List<String>& parts, SizeType count)
        {
            Collections::List<char> buffer;
            for (SizeType i = 0; i < count; ++i)
            {
                if (i != 0)
                {
                    buffer.Add('-');
                }
                const String& part = parts[i];
                for (SizeType j = 0; j < part.Length(); ++j)
                {
                    buffer.Add(part[j]);
                }
            }
            return String(buffer.Data(), buffer.Count());
        }

    public:
        /// <summary>
        /// 生成 BCP-47 标签的回退链：逐级丢弃末段，再附上 finalTag。
        /// </summary>
        /// <param name="tag">
        /// BCP-47 风格标签，如 "zh-Hans-CN"。按 '-' 逐段截断；空段与
        /// 标准化后重复的子段会被忽略。传入空串时结果只有 {finalTag}。
        /// </param>
        /// <param name="finalTag">回退链末项，默认 "und"。</param>
        /// <returns>去重后的回退链，最具体的项在前。</returns>
        [[nodiscard]] static Collections::List<String> Chain(
            StringView tag, StringView finalTag = StringView("und"))
        {
            Collections::List<String> segments;

            SizeType start = 0;
            while (start <= tag.Length())
            {
                const SizeType relativeDash = tag.SubView(start).IndexOf('-');
                const SizeType length = (relativeDash == StringView::NPos)
                                            ? (tag.Length() - start)
                                            : relativeDash;
                const StringView piece = tag.SubView(start, length);

                if (!piece.IsEmpty())
                {
                    const bool language = segments.IsEmpty();
                    String normalized = NormalizeSegment(piece, language);

                    bool duplicate = false;
                    for (SizeType i = 0; i < segments.Count(); ++i)
                    {
                        if (String::Equals(segments[i], normalized,
                                           StringComparison::OrdinalIgnoreCase))
                        {
                            duplicate = true;
                            break;
                        }
                    }
                    if (!duplicate)
                    {
                        segments.Add(static_cast<String&&>(normalized));
                    }
                }

                if (relativeDash == StringView::NPos)
                {
                    break;
                }
                start += relativeDash + 1;
            }

            Collections::List<String> chain;
            for (SizeType count = segments.Count(); count >= 1; --count)
            {
                chain.Add(Join(segments, count));
            }

            String tail(finalTag);
            for (SizeType i = 0; i < chain.Count(); ++i)
            {
                if (String::Equals(chain[i], tail, StringComparison::OrdinalIgnoreCase))
                {
                    return chain;
                }
            }
            chain.Add(static_cast<String&&>(tail));
            return chain;
        }

        /// <summary>
        /// 从回退链中挑出第一个存在于 available 的项（OrdinalIgnoreCase 匹配）。
        /// </summary>
        /// <param name="tag">待解析的 BCP-47 风格标签。</param>
        /// <param name="available">可用标签集合；匹配不区分大小写。</param>
        /// <param name="finalTag">回退链末项，默认 "und"。</param>
        /// <returns>第一个命中的链项；没有任何命中时返回空串。</returns>
        [[nodiscard]] static String Resolve(
            StringView tag,
            const Collections::List<String>& available,
            StringView finalTag = StringView("und"))
        {
            const Collections::List<String> chain = Chain(tag, finalTag);
            for (SizeType i = 0; i < chain.Count(); ++i)
            {
                for (SizeType j = 0; j < available.Count(); ++j)
                {
                    if (String::Equals(chain[i], available[j],
                                       StringComparison::OrdinalIgnoreCase))
                    {
                        return chain[i];
                    }
                }
            }
            return String();
        }
    };
}
