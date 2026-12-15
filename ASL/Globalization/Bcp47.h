#pragma once

// ============================================================================
//  ASL/Globalization/Bcp47.h
//  BCP 47 语言标签解析与规范化（常规语法）
//
//  背景
//  --------------------------------------------------------------------------
//  HTTP Accept-Language、Content-Language、Open Graph、ICU 配置都使用
//  BCP 47 标签，例如 `zh-Hans-CN`、`sl-rozaj-biske`、`en-US-x-twain`。
//  本模块按 RFC 5646 的常规产生式解析并输出规范大小写：
//    language（2-8 alpha，小写）、extlang（最多 3×3 alpha）、
//    script（4 alpha，首字母大写）、region（2 alpha 或 3 数字，大写）、
//    variants（5-8 alnum 或数字开头的 4 位）、
//    extensions（单例 + 若干 2-8 alnum）、privateuse（x + 1-8 alnum）。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 只支持常规语法；grandfathered / 已废弃标签（如 i-klingon）会被拒绝；
//  * 重复的 variant 或 extension 单例视为非法；
//  * 大小写不敏感解析，Format 输出规范大小写；
//  * Canonicalize 对非法标签返回空字符串；
//  * 不做注册表校验（不检查语言/地区是否真实存在）。
// ============================================================================

#include "../Core/Types.h"

#include <cctype>
#include <cstddef>
#include <string>
#include <utility>
#include <vector>

namespace ASL::Globalization
{
    /// <summary>解析后的语言标签。</summary>
    struct LanguageTag final
    {
        /// <summary>主语言（小写）。</summary>
        std::string Language;
        /// <summary>扩展语言（每个 3 alpha，小写）。</summary>
        std::vector<std::string> Extlang;
        /// <summary>文字（4 alpha，规范为首字母大写）。</summary>
        std::string Script;
        /// <summary>地区（2 alpha 或 3 数字，规范为大写）。</summary>
        std::string Region;
        /// <summary>变体（小写）。</summary>
        std::vector<std::string> Variants;
        /// <summary>扩展：单例 + 子标签。</summary>
        std::vector<std::pair<char, std::vector<std::string>>> Extensions;
        /// <summary>私有子标签（小写）。</summary>
        std::vector<std::string> PrivateUse;
    };

    /// <summary>BCP 47 工具。</summary>
    class Bcp47 final
    {
    public:
        /// <summary>构造 <c>Bcp47</c>：按参数初始化实例。</summary>
        Bcp47() = delete;

        /// <summary>解析标签；失败返回 false 且 tag 不变。</summary>
        [[nodiscard]] static bool Parse(const std::string& text, LanguageTag& tag)
        {
            LanguageTag result;
            std::vector<std::string> subtags;
            if (!Split(text, subtags))
            {
                return false;
            }
            SizeType index = 0;
            if (subtags[index].size() == 1 && Lower(subtags[index]) == "x")
            {
                ++index;
                if (!ParsePrivateUse(subtags, index, result.PrivateUse)
                    || index != subtags.size())
                {
                    return false;
                }
                tag = std::move(result);
                return true;
            }
            if (!IsAlpha(subtags[index]) || subtags[index].size() < 2
                || subtags[index].size() > 8)
            {
                return false;
            }
            result.Language = Lower(subtags[index++]);

            // extlang：主语言为 2-3 alpha 时最多 3 个 3 alpha。
            while (index < subtags.size() && result.Extlang.size() < 3
                   && subtags[index].size() == 3 && IsAlpha(subtags[index])
                   && result.Language.size() <= 3)
            {
                result.Extlang.push_back(Lower(subtags[index++]));
            }
            // script
            if (index < subtags.size() && subtags[index].size() == 4
                && IsAlpha(subtags[index]))
            {
                result.Script = Title(subtags[index++]);
            }
            // region
            if (index < subtags.size())
            {
                const std::string& candidate = subtags[index];
                if ((candidate.size() == 2 && IsAlpha(candidate))
                    || (candidate.size() == 3 && IsDigit(candidate)))
                {
                    result.Region = Upper(candidate);
                    ++index;
                }
            }
            // variants
            while (index < subtags.size() && IsVariant(subtags[index]))
            {
                const std::string variant = Lower(subtags[index]);
                for (const std::string& existing : result.Variants)
                {
                    if (existing == variant)
                    {
                        return false;
                    }
                }
                result.Variants.push_back(variant);
                ++index;
            }
            // extensions
            while (index < subtags.size() && subtags[index].size() == 1
                   && IsAlnum(subtags[index])
                   && Lower(subtags[index]) != "x")
            {
                const char singleton = Lower(subtags[index])[0];
                for (const auto& existing : result.Extensions)
                {
                    if (existing.first == singleton)
                    {
                        return false;
                    }
                }
                ++index;
                std::vector<std::string> parts;
                while (index < subtags.size()
                       && subtags[index].size() >= 2
                       && subtags[index].size() <= 8
                       && IsAlnum(subtags[index]))
                {
                    parts.push_back(Lower(subtags[index++]));
                }
                if (parts.empty())
                {
                    return false;
                }
                result.Extensions.emplace_back(singleton, std::move(parts));
            }
            // privateuse
            if (index < subtags.size() && subtags[index].size() == 1
                && Lower(subtags[index]) == "x")
            {
                ++index;
                if (!ParsePrivateUse(subtags, index, result.PrivateUse))
                {
                    return false;
                }
            }
            if (index != subtags.size())
            {
                return false;
            }
            tag = std::move(result);
            return true;
        }

        /// <summary>按规范大小写输出。</summary>
        [[nodiscard]] static std::string Format(const LanguageTag& tag)
        {
            std::vector<std::string> parts;
            if (!tag.Language.empty())
            {
                parts.push_back(Lower(tag.Language));
            }
            for (const std::string& extlang : tag.Extlang)
            {
                parts.push_back(Lower(extlang));
            }
            if (!tag.Script.empty())
            {
                parts.push_back(Title(tag.Script));
            }
            if (!tag.Region.empty())
            {
                parts.push_back(Upper(tag.Region));
            }
            for (const std::string& variant : tag.Variants)
            {
                parts.push_back(Lower(variant));
            }
            for (const auto& extension : tag.Extensions)
            {
                parts.emplace_back(1, extension.first);
                for (const std::string& value : extension.second)
                {
                    parts.push_back(Lower(value));
                }
            }
            if (!tag.PrivateUse.empty())
            {
                parts.emplace_back("x");
                for (const std::string& value : tag.PrivateUse)
                {
                    parts.push_back(Lower(value));
                }
            }
            std::string text;
            for (SizeType index = 0; index < parts.size(); ++index)
            {
                if (index != 0)
                {
                    text.push_back('-');
                }
                text += parts[index];
            }
            return text;
        }

        /// <summary>解析并按规范大小写重写；非法返回空串。</summary>
        [[nodiscard]] static std::string Canonicalize(const std::string& text)
        {
            LanguageTag tag;
            if (!Parse(text, tag))
            {
                return std::string();
            }
            return Format(tag);
        }

        /// <summary>语法是否合法。</summary>
        [[nodiscard]] static bool IsValid(const std::string& text)
        {
            LanguageTag tag;
            return Parse(text, tag);
        }

    private:
        /// <summary>按 '-' 切分并做基本校验。</summary>
        [[nodiscard]] static bool Split(const std::string& text,
                                        std::vector<std::string>& subtags)
        {
            subtags.clear();
            if (text.empty() || text.size() > 256)
            {
                return false;
            }
            SizeType start = 0;
            for (SizeType index = 0; index <= text.size(); ++index)
            {
                if (index == text.size() || text[index] == '-')
                {
                    if (index == start)
                    {
                        return false;
                    }
                    subtags.push_back(text.substr(start, index - start));
                    start = index + 1;
                }
            }
            if (subtags.size() > 64)
            {
                return false;
            }
            for (const std::string& subtag : subtags)
            {
                if (!IsAlnum(subtag))
                {
                    return false;
                }
            }
            return true;
        }

        /// <summary>私有子标签：至少一个 1-8 alnum。</summary>
        [[nodiscard]] static bool ParsePrivateUse(
            const std::vector<std::string>& subtags, SizeType& index,
            std::vector<std::string>& output)
        {
            while (index < subtags.size() && subtags[index].size() >= 1
                   && subtags[index].size() <= 8 && IsAlnum(subtags[index]))
            {
                output.push_back(Lower(subtags[index++]));
            }
            return !output.empty();
        }

        /// <summary>变体：5-8 alnum，或数字开头的 4 位 alnum。</summary>
        [[nodiscard]] static bool IsVariant(const std::string& subtag) noexcept
        {
            if (!IsAlnum(subtag))
            {
                return false;
            }
            if (subtag.size() >= 5 && subtag.size() <= 8)
            {
                return true;
            }
            return subtag.size() == 4 && subtag[0] >= '0' && subtag[0] <= '9';
        }

        [[nodiscard]] static bool IsAlpha(const std::string& text) noexcept
        {
            for (const char character : text)
            {
                if (std::isalpha(static_cast<unsigned char>(character)) == 0)
                {
                    return false;
                }
            }
            return !text.empty();
        }

        [[nodiscard]] static bool IsDigit(const std::string& text) noexcept
        {
            for (const char character : text)
            {
                if (std::isdigit(static_cast<unsigned char>(character)) == 0)
                {
                    return false;
                }
            }
            return !text.empty();
        }

        [[nodiscard]] static bool IsAlnum(const std::string& text) noexcept
        {
            for (const char character : text)
            {
                if (std::isalnum(static_cast<unsigned char>(character)) == 0)
                {
                    return false;
                }
            }
            return !text.empty();
        }

        [[nodiscard]] static std::string Lower(const std::string& text)
        {
            std::string result = text;
            for (char& character : result)
            {
                character = static_cast<char>(
                    std::tolower(static_cast<unsigned char>(character)));
            }
            return result;
        }

        [[nodiscard]] static std::string Upper(const std::string& text)
        {
            std::string result = text;
            for (char& character : result)
            {
                character = static_cast<char>(
                    std::toupper(static_cast<unsigned char>(character)));
            }
            return result;
        }

        /// <summary>首字母大写、其余小写。</summary>
        [[nodiscard]] static std::string Title(const std::string& text)
        {
            std::string result = Lower(text);
            if (!result.empty())
            {
                result[0] = static_cast<char>(
                    std::toupper(static_cast<unsigned char>(result[0])));
            }
            return result;
        }
    };
}  // namespace ASL::Globalization
