// ============================================================================
//  ASL/Net/HttpLanguage.h
//  Accept-Language 协商：q 值解析与最佳匹配选择
// ============================================================================
#ifndef ASL_NET_HTTPLANGUAGE_H
#define ASL_NET_HTTPLANGUAGE_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>Accept-Language 语言标签协商工具。</summary>
    class HttpLanguage final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HttpLanguage() = delete;

        /// <summary>从 Accept-Language 中选出最匹配的支持语言。</summary>
        /// <param name="acceptLanguage">Accept-Language 头文本。</param>
        /// <param name="supported">支持的语言标签数组。</param>
        /// <param name="supportedCount">支持语言数量。</param>
        /// <param name="matched">输出命中的支持语言标签。</param>
        /// <returns>找到 q&gt;0 的匹配返回 true。</returns>
        [[nodiscard]] static bool Best(StringView acceptLanguage,
                                       const StringView* supported,
                                       SizeType supportedCount, String& matched)
        {
            matched.Clear();
            if (supported == nullptr || supportedCount == 0) { return false; }
            bool found = false;
            Float64 bestQ = 0.0;
            SizeType position = 0;
            const SizeType acceptLanguageLength = acceptLanguage.Length();
            while (position < acceptLanguageLength)
            {
                SizeType end = position;
                while (end < acceptLanguage.Length() && acceptLanguage[end] != ',') { ++end; }
                const StringView item = Trim(acceptLanguage.SubString(position, end - position));
                position = end < acceptLanguage.Length() ? end + 1 : end;
                if (item.IsEmpty()) { continue; }
                SizeType semicolon = item.Length();
                for (SizeType i = 0; i < item.Length(); ++i)
                {
                    if (item[i] == ';') { semicolon = i; break; }
                }
                const StringView tag = Trim(item.SubString(0, semicolon));
                Float64 quality = 1.0;
                bool valid = true;
                if (semicolon < item.Length())
                {
                    const StringView parameter = Trim(item.SubString(semicolon + 1));
                    if (parameter.Length() >= 2 &&
                        (parameter[0] == 'q' || parameter[0] == 'Q') &&
                        parameter[1] == '=')
                    {
                        quality = ParseQuality(parameter.SubString(2), valid);
                    }
                }
                if (!valid || quality <= 0.0 || tag.IsEmpty()) { continue; }
                for (SizeType index = 0; index < supportedCount; ++index)
                {
                    if (!Matches(tag, supported[index])) { continue; }
                    if (!found || quality > bestQ)
                    {
                        found = true;
                        bestQ = quality;
                        matched = String(supported[index]);
                    }
                    break;
                }
            }
            return found;
        }

    private:
        /// <summary>解析 q 值（0..1）。</summary>
        /// <param name="text">数值文本。</param>
        /// <param name="valid">输出是否合法。</param>
        /// <returns>q 值。</returns>
        [[nodiscard]] static Float64 ParseQuality(StringView text, bool& valid) noexcept
        {
            valid = false;
            if (text.IsEmpty()) { return 0.0; }
            Float64 value = 0.0;
            SizeType position = 0;
            bool digits = false;
            while (position < text.Length() && text[position] >= '0' && text[position] <= '9')
            {
                value = value * 10.0 + static_cast<Float64>(text[position] - '0');
                ++position;
                digits = true;
            }
            if (position < text.Length() && text[position] == '.')
            {
                ++position;
                Float64 scale = 0.1;
                while (position < text.Length() && text[position] >= '0' &&
                       text[position] <= '9')
                {
                    value += static_cast<Float64>(text[position] - '0') * scale;
                    scale *= 0.1;
                    ++position;
                    digits = true;
                }
            }
            if (!digits || position != text.Length() || value < 0.0 || value > 1.0)
            {
                return 0.0;
            }
            valid = true;
            return value;
        }

        /// <summary>语言标签匹配（完全相等或主语言前缀）。</summary>
        /// <param name="accepted">Accept 条目标签。</param>
        /// <param name="supported">支持的语言标签。</param>
        /// <returns>匹配返回 true。</returns>
        [[nodiscard]] static bool Matches(StringView accepted, StringView supported) noexcept
        {
            if (EqualsIgnoreCase(accepted, supported)) { return true; }
            if (accepted.Length() > supported.Length() &&
                accepted[supported.Length()] == '-' &&
                EqualsIgnoreCase(accepted.SubString(0, supported.Length()), supported))
            {
                return true;
            }
            if (supported.Length() > accepted.Length() &&
                supported[accepted.Length()] == '-' &&
                EqualsIgnoreCase(accepted, supported.SubString(0, accepted.Length())))
            {
                return true;
            }
            return false;
        }

        /// <summary>去除首尾空格与制表符。</summary>
        /// <param name="text">输入文本。</param>
        /// <returns>裁剪后的视图。</returns>
        [[nodiscard]] static StringView Trim(StringView text) noexcept
        {
            SizeType start = 0;
            SizeType end = text.Length();
            while (start < end && (text[start] == ' ' || text[start] == '\t')) { ++start; }
            while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t')) { --end; }
            return text.SubString(start, end - start);
        }

        /// <summary>ASCII 大小写不敏感比较。</summary>
        /// <param name="left">左文本。</param>
        /// <param name="right">右文本。</param>
        /// <returns>忽略大小写一致返回 true。</returns>
        [[nodiscard]] static bool EqualsIgnoreCase(StringView left,
                                                     StringView right) noexcept
        {
            if (left.Length() != right.Length()) { return false; }
            const SizeType leftLength = left.Length();
            for (SizeType i = 0; i < leftLength; ++i)
            {
                char a = left[i];
                char b = right[i];
                if (a >= 'A' && a <= 'Z') { a = static_cast<char>(a - 'A' + 'a'); }
                if (b >= 'A' && b <= 'Z') { b = static_cast<char>(b - 'A' + 'a'); }
                if (a != b) { return false; }
            }
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_HTTPLANGUAGE_H
