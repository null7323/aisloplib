#pragma once

// ============================================================================
//  Extension/CaseConverter.h
//  标识符命名风格转换（camel / Pascal / snake / kebab / SCREAMING）
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    StringAlgorithms.h 提供大小写变换与切分，但「按语义把标识符拆成词」是
//    另一回事：HTTPServer 应拆成 HTTP + Server，而不是 HTTPServe + R；
//    getHTTPResponse 要拆成 get + HTTP + Response；version2Value 要拆出数字。
//    手写这类转换最容易错在连续大写缩写与数字边界上，本头把分词规则集中
//    实现一次，再由同一份词序列生成所有目标风格，保证互相转换不会漂移。
//
//  分词规则
//  --------------------------------------------------------------------------
//    * 非 ASCII 字母数字的 ASCII 字符（空格、下划线、连字符、点、斜杠等）
//      一律作为分隔符；非 ASCII 字节原样保留在词内，避免切坏 UTF-8；
//    * 小写或数字后紧跟大写 → 切分；
//    * 连续大写后紧跟小写 → 在当前大写字母前切分（缩写边界）；
//    * 字母与数字之间互相切分，连续数字算一个词；
//    * 大小写转换只作用于 ASCII 字母。
//
//  命名空间按功能命名为 ASL::Text，不带 Extension 层。
// ============================================================================

#include "../../ASL/Collections/List.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>目标命名风格。</summary>
    enum class NamingStyle : UInt8
    {
        /// <summary>camelCase。</summary>
        Camel,
        /// <summary>PascalCase。</summary>
        Pascal,
        /// <summary>snake_case。</summary>
        Snake,
        /// <summary>kebab-case。</summary>
        Kebab,
        /// <summary>SCREAMING_SNAKE_CASE。</summary>
        ScreamingSnake
    };

    /// <summary>标识符命名风格转换。</summary>
    class CaseConverter final
    {
    private:
        /// <summary>String 转 std::string。</summary>
        /// <param name="text">文本。</param>
        /// <returns>字节串。</returns>
        [[nodiscard]] static std::string ToStd(const String& text)
        {
            return std::string(text.Data(), text.Length());
        }

        /// <summary>std::string 转 String。</summary>
        /// <param name="text">文本。</param>
        /// <returns>String。</returns>
        [[nodiscard]] static String MakeString(const std::string& text)
        {
            return String(text.data(), text.size());
        }

        /// <summary>是否 ASCII 大写字母。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsUpper(char c) noexcept
        {
            return c >= 'A' && c <= 'Z';
        }

        /// <summary>是否 ASCII 小写字母。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsLower(char c) noexcept
        {
            return c >= 'a' && c <= 'z';
        }

        /// <summary>是否 ASCII 数字。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsDigit(char c) noexcept
        {
            return c >= '0' && c <= '9';
        }

        /// <summary>是否 ASCII 非字母数字（分隔符）。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是时 true。</returns>
        [[nodiscard]] static bool IsSeparator(char c) noexcept
        {
            return !(IsUpper(c) || IsLower(c) || IsDigit(c));
        }

        /// <summary>全部 ASCII 字母转小写。</summary>
        /// <param name="text">文本。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static std::string Lower(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (IsUpper(c)) { c = static_cast<char>(c - 'A' + 'a'); }
            }
            return result;
        }

        /// <summary>全部 ASCII 字母转大写。</summary>
        /// <param name="text">文本。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static std::string Upper(const std::string& text)
        {
            std::string result = text;
            for (char& c : result)
            {
                if (IsLower(c)) { c = static_cast<char>(c - 'a' + 'A'); }
            }
            return result;
        }

        /// <summary>首字母大写、其余小写。</summary>
        /// <param name="text">文本。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static std::string Capitalize(const std::string& text)
        {
            std::string result = Lower(text);
            if (!result.empty() && IsLower(result[0]))
            {
                result[0] = static_cast<char>(result[0] - 'a' + 'A');
            }
            return result;
        }

        /// <summary>按语义把标识符拆成词。</summary>
        /// <param name="text">原文。</param>
        /// <returns>词序列。</returns>
        [[nodiscard]] static std::vector<std::string> SplitWords(const std::string& text)
        {
            std::vector<std::string> words;
            std::string current;
            auto flush = [&words, &current]()
            {
                if (!current.empty())
                {
                    words.push_back(current);
                    current.clear();
                }
            };
            for (std::string::size_type i = 0; i < text.size(); ++i)
            {
                const unsigned char byte = static_cast<unsigned char>(text[i]);
                const char c = text[i];
                if (byte < 0x80 && IsSeparator(c)) { flush(); continue; }
                if (IsDigit(c))
                {
                    if (!current.empty() && !IsDigit(current.back())) { flush(); }
                    current += c;
                    continue;
                }
                if (IsUpper(c))
                {
                    if (!current.empty())
                    {
                        const char previous = current.back();
                        if (IsLower(previous) || IsDigit(previous)) { flush(); }
                        else if (IsUpper(previous))
                        {
                            // 连续大写后紧跟小写：缩写在此结束
                            if (i + 1 < text.size() && IsLower(text[i + 1])) { flush(); }
                        }
                        else
                        {
                            // 前一个字节属于多字节 UTF-8 字符：其后的 ASCII 大写
                            // 必须视为新词开头，否则 Capitalize 会把它降为小写，
                            // 使 ToCamelCase 不幂等（例如 éABC）。
                            flush();
                        }
                    }
                    current += c;
                    continue;
                }
                current += c;
            }
            flush();
            return words;
        }

    public:
        /// <summary>把标识符拆成词序列。</summary>
        /// <param name="text">原文。</param>
        /// <returns>词列表。</returns>
        [[nodiscard]] static Collections::List<String> Split(const String& text)
        {
            const std::vector<std::string> words = SplitWords(ToStd(text));
            Collections::List<String> result;
            for (const std::string& word : words) { result.Add(MakeString(word)); }
            return result;
        }

        /// <summary>转换为指定命名风格。</summary>
        /// <param name="text">原文。</param>
        /// <param name="style">目标风格。</param>
        /// <returns>转换结果；无词时返回空串。</returns>
        [[nodiscard]] static String Convert(const String& text, NamingStyle style)
        {
            const std::vector<std::string> words = SplitWords(ToStd(text));
            std::string result;
            for (SizeType i = 0; i < words.size(); ++i)
            {
                if (i > 0 && (style == NamingStyle::Snake ||
                              style == NamingStyle::ScreamingSnake)) { result += '_'; }
                if (i > 0 && style == NamingStyle::Kebab) { result += '-'; }
                switch (style)
                {
                    case NamingStyle::Camel:
                        result += i == 0 ? Lower(words[static_cast<SizeType>(i)])
                                         : Capitalize(words[static_cast<SizeType>(i)]);
                        break;
                    case NamingStyle::Pascal:
                        result += Capitalize(words[static_cast<SizeType>(i)]);
                        break;
                    case NamingStyle::ScreamingSnake:
                        result += Upper(words[static_cast<SizeType>(i)]);
                        break;
                    case NamingStyle::Snake:
                    case NamingStyle::Kebab:
                    default:
                        result += Lower(words[static_cast<SizeType>(i)]);
                        break;
                }
            }
            return MakeString(result);
        }

        /// <summary>转 camelCase。</summary>
        /// <param name="text">原文。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String ToCamelCase(const String& text)
        {
            return Convert(text, NamingStyle::Camel);
        }

        /// <summary>转 PascalCase。</summary>
        /// <param name="text">原文。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String ToPascalCase(const String& text)
        {
            return Convert(text, NamingStyle::Pascal);
        }

        /// <summary>转 snake_case。</summary>
        /// <param name="text">原文。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String ToSnakeCase(const String& text)
        {
            return Convert(text, NamingStyle::Snake);
        }

        /// <summary>转 kebab-case。</summary>
        /// <param name="text">原文。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String ToKebabCase(const String& text)
        {
            return Convert(text, NamingStyle::Kebab);
        }

        /// <summary>转 SCREAMING_SNAKE_CASE。</summary>
        /// <param name="text">原文。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String ToScreamingSnakeCase(const String& text)
        {
            return Convert(text, NamingStyle::ScreamingSnake);
        }

        /// <summary>转空格分隔的 Title Case。</summary>
        /// <param name="text">原文。</param>
        /// <returns>结果。</returns>
        [[nodiscard]] static String ToTitleCase(const String& text)
        {
            const std::vector<std::string> words = SplitWords(ToStd(text));
            std::string result;
            for (SizeType i = 0; i < words.size(); ++i)
            {
                if (i > 0) { result += ' '; }
                result += Capitalize(words[static_cast<SizeType>(i)]);
            }
            return MakeString(result);
        }
    };
}  // namespace ASL::Text
