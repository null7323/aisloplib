#pragma once

// ============================================================================
//  ASL/Text/SecretMasking.h
//  SecretMasking —— 日志 / 工单 / 前端展示场景的敏感信息脱敏
//
//  能力
//  --------------------------------------------------------------------------
//    * Apply      —— 一次扫描文本，按选项脱敏邮箱、中国大陆手机号、银行卡号
//                   以及 Bearer / token 凭据；命中区间互不重叠，按原文顺序落盘。
//    * MaskEmail  —— 单独脱敏一个邮箱地址。
//
//  约定
//  --------------------------------------------------------------------------
//    * 全程 ASCII 逐字符扫描，不使用正则表达式；
//    * 空串与没有任何命中的输入原样返回；
//    * 已脱敏文本（含 '*' 的片段、已替换为掩码的凭据）不会被二次处理；
//    * 数字类（手机 / 卡号）掩码按 4 位展示宽度输出，由选项 Mask 补齐得到，
//      默认 Mask 为 "***" 时等价于 "****"，与"保留前3后4 / 只留后4"的
//      常见展示形式一致；邮箱与 Bearer / token 直接使用选项 Mask 原文。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>敏感信息脱敏工具；所有入口都是静态函数，无状态且线程安全。</summary>
    class SecretMasking final
    {
    private:
        /// <summary>判断字符是否为 ASCII 字母或数字。</summary>
        /// <param name="ch">待判断的字符。</param>
        /// <returns>是字母或数字时为 true。</returns>
        [[nodiscard]] static bool IsAsciiAlnum(char ch) noexcept
        {
            return (ch >= '0' && ch <= '9')
                || (ch >= 'a' && ch <= 'z')
                || (ch >= 'A' && ch <= 'Z');
        }

        /// <summary>判断字符是否可作为邮箱本地部分（at 之前）的组成字符。</summary>
        /// <param name="ch">待判断的字符。</param>
        /// <returns>允许时为 true。</returns>
        [[nodiscard]] static bool IsLocalChar(char ch) noexcept
        {
            return IsAsciiAlnum(ch)
                || ch == '.' || ch == '_' || ch == '%' || ch == '+' || ch == '-';
        }

        /// <summary>判断字符是否可作为邮箱域名的组成字符。</summary>
        /// <param name="ch">待判断的字符。</param>
        /// <returns>允许时为 true。</returns>
        [[nodiscard]] static bool IsDomainChar(char ch) noexcept
        {
            return IsAsciiAlnum(ch) || ch == '.' || ch == '-';
        }

        /// <summary>判断字符是否可作为 Bearer / token 凭据值的组成字符。</summary>
        /// <param name="ch">待判断的字符。</param>
        /// <returns>允许时为 true。</returns>
        /// <remarks>覆盖 base64 / base64url / JWT 常见字符；不含空白与逗号、引号等标点，便于在混合文本中截断。</remarks>
        [[nodiscard]] static bool IsTokenChar(char ch) noexcept
        {
            return IsAsciiAlnum(ch)
                || ch == '.' || ch == '_' || ch == '-' || ch == '+'
                || ch == '/' || ch == '=' || ch == '~';
        }

        /// <summary>ASCII 大小写不敏感的单字符比较。</summary>
        /// <param name="left">左侧字符。</param>
        /// <param name="right">右侧字符。</param>
        /// <returns>忽略大小写后相等时为 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(char left, char right) noexcept
        {
            if (left >= 'A' && left <= 'Z')
            {
                left = static_cast<char>(left - 'A' + 'a');
            }
            if (right >= 'A' && right <= 'Z')
            {
                right = static_cast<char>(right - 'A' + 'a');
            }
            return left == right;
        }

        /// <summary>检查视图在指定下标处是否以给定 ASCII 文本开头（大小写不敏感）。</summary>
        /// <param name="text">源视图。</param>
        /// <param name="position">起始下标。</param>
        /// <param name="pattern">待匹配文本。</param>
        /// <returns>匹配时为 true。</returns>
        [[nodiscard]] static bool StartsWithIgnoreCase(StringView text, SizeType position, StringView pattern) noexcept
        {
            if (position > text.Length() || pattern.Length() > text.Length() - position)
            {
                return false;
            }
            const SizeType patternLength = pattern.Length();
            for (SizeType index = 0; index < patternLength; ++index)
            {
                if (!EqualsIgnoreCase(text[position + index], pattern[index]))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>校验域名：必须含一个点，点两侧非空且首尾为字母或数字。</summary>
        /// <param name="domain">待校验域名。</param>
        /// <returns>可视为域名时为 true。</returns>
        [[nodiscard]] static bool IsValidDomain(StringView domain) noexcept
        {
            const SizeType length = domain.Length();
            if (length < 3 || !IsAsciiAlnum(domain[0]) || !IsAsciiAlnum(domain[length - 1]))
            {
                return false;
            }
            bool hasDot = false;
            for (SizeType index = 1; index + 1 < length; ++index)
            {
                if (domain[index] == '.')
                {
                    if (!IsAsciiAlnum(domain[index - 1]) || !IsAsciiAlnum(domain[index + 1]))
                    {
                        return false;
                    }
                    hasDot = true;
                }
            }
            return hasDot;
        }

        /// <summary>生成数字类脱敏使用的定宽（4 字符）掩码。</summary>
        /// <param name="mask">调用方指定的掩码。</param>
        /// <returns>长度不足 4 时以掩码末字符补齐；已满足 4 则原样使用。</returns>
        [[nodiscard]] static String NumericMask(StringView mask)
        {
            if (mask.Length() >= 4)
            {
                return String(mask);
            }
            String result(mask);
            const char fill = mask.IsEmpty() ? '*' : mask[mask.Length() - 1];
            while (result.Length() < 4)
            {
                result.Append(fill);
            }
            return result;
        }

        /// <summary>判断凭据值是否已经是掩码，避免二次处理。</summary>
        /// <param name="value">原文中的凭据值。</param>
        /// <param name="mask">当前选项掩码。</param>
        /// <returns>值等于掩码或全为星号时为 true。</returns>
        [[nodiscard]] static bool IsAlreadyMasked(StringView value, StringView mask) noexcept
        {
            if (value.IsEmpty())
            {
                return false;
            }
            if (value.Length() == mask.Length())
            {
                bool equal = true;
                const SizeType valueLength = value.Length();
                for (SizeType index = 0; index < valueLength; ++index)
                {
                    if (value[index] != mask[index])
                    {
                        equal = false;
                        break;
                    }
                }
                if (equal)
                {
                    return true;
                }
            }
            const SizeType valueLength = value.Length();
            for (SizeType index = 0; index < valueLength; ++index)
            {
                if (value[index] != '*')
                {
                    return false;
                }
            }
            return true;
        }

    public:
        /// <summary>脱敏选项；默认开启全部类别，掩码为三个星号。</summary>
        struct Options final
        {
            /// <summary>替换敏感片段所用的掩码文本，默认 "***"。</summary>
            String Mask = String("***");
            /// <summary>是否脱敏邮箱，默认开启。</summary>
            bool MaskEmail = true;
            /// <summary>是否脱敏中国大陆手机号（1 开头、第二位 3 至 9、共 11 位数字）。</summary>
            bool MaskPhone = true;
            /// <summary>是否脱敏 13 至 19 位银行卡号；不强制 Luhn 校验。</summary>
            bool MaskCard = true;
            /// <summary>是否脱敏 Bearer 与 token 形式的凭据，默认开启。</summary>
            bool MaskBearerToken = true;
        };

        /// <summary>对整段文本应用脱敏，返回新字符串，不修改入参。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="options">脱敏选项；省略时全部类别开启、掩码为三个星号。</param>
        /// <returns>脱敏后的字符串；空串或无命中时内容与原串一致。</returns>
        [[nodiscard]] static String Apply(StringView text, const Options& options);

        /// <summary>单独脱敏一个邮箱地址：保留本地部分首字符与完整域名。</summary>
        /// <param name="email">邮箱地址。</param>
        /// <param name="mask">替换本地部分其余字符的掩码，默认 "***"。</param>
        /// <returns>脱敏后的邮箱；不构成合法邮箱时原样返回。</returns>
        [[nodiscard]] static String MaskEmail(StringView email, StringView mask = StringView("***"))
        {
            if (email.IsEmpty())
            {
                return String();
            }

            const SizeType length = email.Length();
            const char* data = email.Data();
            SizeType at = length;
            for (SizeType index = 0; index < length; ++index)
            {
                if (data[index] == '@')
                {
                    at = index;
                    break;
                }
                if (!IsLocalChar(data[index]))
                {
                    return String(email);
                }
            }
            if (at == length || at == 0 || at + 1 >= length)
            {
                return String(email);
            }

            SizeType end = at + 1;
            while (end < length && IsDomainChar(data[end]))
            {
                ++end;
            }
            if (end != length)
            {
                return String(email);
            }
            const StringView domain(data + at + 1, end - at - 1);
            if (!IsValidDomain(domain))
            {
                return String(email);
            }

            StringBuilder output;
            output.Append(data[0]);
            output.Append(mask);
            output.Append(data + at, length - at);
            return output.ToString();
        }
    };

    /// <summary>对整段文本应用脱敏，返回新字符串，不修改入参。</summary>
    /// <param name="text">输入文本。</param>
    /// <param name="options">脱敏选项；省略时全部类别开启、掩码为三个星号。</param>
    /// <returns>脱敏后的字符串；空串或无命中时内容与原串一致。</returns>
    /// <remarks>默认实参置于类外定义：嵌套聚合类的默认成员初始化器不能在该类体作用域内被默认实参求值。</remarks>
    [[nodiscard]] inline String SecretMasking::Apply(StringView text, const Options& options = {})
    {
        StringBuilder output;
        if (text.IsEmpty())
        {
            return output.ToString();
        }

        const SizeType length = text.Length();
        const char* data = text.Data();
        const String numericMask = NumericMask(options.Mask);
        SizeType index = 0;

        while (index < length)
        {
            // Bearer xxx / token=xxx
            if (options.MaskBearerToken
                && (index == 0 || (!IsAsciiAlnum(data[index - 1]) && data[index - 1] != '_')))
            {
                bool matched = false;
                if (StartsWithIgnoreCase(text, index, StringView("Bearer")))
                {
                    SizeType cursor = index + 6;
                    if (cursor < length && (data[cursor] == ' ' || data[cursor] == '\t'))
                    {
                        while (cursor < length && (data[cursor] == ' ' || data[cursor] == '\t'))
                        {
                            ++cursor;
                        }
                        SizeType end = cursor;
                        while (end < length && IsTokenChar(data[end]))
                        {
                            ++end;
                        }
                        if (end > cursor)
                        {
                            const StringView value(data + cursor, end - cursor);
                            if (IsAlreadyMasked(value, options.Mask))
                            {
                                output.Append(data + index, end - index);
                            }
                            else
                            {
                                output.Append("Bearer ");
                                output.Append(options.Mask);
                            }
                            index = end;
                            matched = true;
                        }
                    }
                }
                if (matched)
                {
                    continue;
                }

                if (StartsWithIgnoreCase(text, index, StringView("token=")))
                {
                    SizeType cursor = index + 6;
                    SizeType end = cursor;
                    while (end < length && IsTokenChar(data[end]))
                    {
                        ++end;
                    }
                    if (end > cursor)
                    {
                        const StringView value(data + cursor, end - cursor);
                        if (IsAlreadyMasked(value, options.Mask))
                        {
                            output.Append(data + index, end - index);
                        }
                        else
                        {
                            output.Append("token=");
                            output.Append(options.Mask);
                        }
                        index = end;
                        continue;
                    }
                }
            }

            // 手机号 / 银行卡号：必须是完整且独立的连续数字串
            if (data[index] >= '0' && data[index] <= '9')
            {
                SizeType end = index + 1;
                while (end < length && data[end] >= '0' && data[end] <= '9')
                {
                    ++end;
                }
                const SizeType digits = end - index;

                // 纯数字本地部分的邮箱（如 12345@example.com）优先按邮箱处理
                if (options.MaskEmail && end < length && data[end] == '@')
                {
                    SizeType domainEnd = end + 1;
                    while (domainEnd < length && IsDomainChar(data[domainEnd]))
                    {
                        ++domainEnd;
                    }
                    const StringView domain(data + end + 1, domainEnd - end - 1);
                    if (IsValidDomain(domain))
                    {
                        output.Append(data[index]);
                        output.Append(options.Mask);
                        output.Append(data + end, domainEnd - end);
                        index = domainEnd;
                        continue;
                    }
                }

                if (options.MaskPhone && digits == 11
                    && data[index] == '1' && data[index + 1] >= '3' && data[index + 1] <= '9')
                {
                    output.Append(data + index, 3);
                    output.Append(numericMask);
                    output.Append(data + index + 7, 4);
                }
                else if (options.MaskCard && digits >= 13 && digits <= 19)
                {
                    output.Append(numericMask);
                    output.Append(data + end - 4, 4);
                }
                else
                {
                    output.Append(data + index, digits);
                }
                index = end;
                continue;
            }

            // 邮箱：本地部分首字符 + 掩码 + 完整域名
            if (options.MaskEmail && IsLocalChar(data[index]))
            {
                SizeType at = index + 1;
                while (at < length && IsLocalChar(data[at]))
                {
                    ++at;
                }
                if (at < length && data[at] == '@')
                {
                    SizeType end = at + 1;
                    while (end < length && IsDomainChar(data[end]))
                    {
                        ++end;
                    }
                    const StringView domain(data + at + 1, end - at - 1);
                    if (IsValidDomain(domain))
                    {
                        output.Append(data[index]);
                        output.Append(options.Mask);
                        output.Append(data + at, end - at);
                        index = end;
                        continue;
                    }
                }
                output.Append(data + index, at - index);
                index = at;
                continue;
            }

            output.Append(data[index]);
            ++index;
        }

        return output.ToString();
    }
}
