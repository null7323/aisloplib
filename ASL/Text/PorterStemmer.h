#pragma once

// ============================================================================
//  ASL/Text/PorterStemmer.h
//  Porter（1980）英文词干提取
//
//  背景
//  --------------------------------------------------------------------------
//  搜索索引、关键词聚类、文本去重需要把 "relational / relation / relations"
//  归并到同一词干。Porter 算法用 5 步后缀改写覆盖了大部分英文屈折与派生，
//  规则只依赖「词干测量值 m（VC 序列个数）」与少量字母条件，适合无词典场景。
//
//  实现约定
//  --------------------------------------------------------------------------
//  * 输入按小写 ASCII 处理（大写字母原样参与判断，调用方应先 ToLowerInvariant）；
//  * 只改写 ASCII 字母串，非字母字符会中断规则匹配（与参考实现一致）；
//  * m 的定义：词干中「元音→辅音」序列的个数；y 在词首或辅音后视为辅音；
//  * 算法是确定性的，同样的输入总得到同样的输出。
//
//  复杂度
//  --------------------------------------------------------------------------
//  每次调用 O(词长)：所有步骤只检查固定长度的后缀表。
// ============================================================================

#include "../Core/Types.h"

#include <cstddef>
#include <string>
#include <vector>

namespace ASL::Text
{
    /// <summary>Porter 英文词干提取器。</summary>
    class PorterStemmer final
    {
    public:
        /// <summary>构造 <c>PorterStemmer</c>：按参数初始化实例。</summary>
        PorterStemmer() = delete;

        /// <summary>返回 word 的词干。</summary>
        [[nodiscard]] static std::string Stem(const std::string& word)
        {
            if (word.size() < 3)
            {
                return word;
            }
            std::string result = word;
            Step1A(result);
            Step1B(result);
            Step1C(result);
            Step2(result);
            Step3(result);
            Step4(result);
            Step5A(result);
            Step5B(result);
            return result;
        }

    private:
        /// <summary>字符是否为元音。</summary>
        [[nodiscard]] static bool IsVowel(const std::string& word,
                                          SizeType index) noexcept
        {
            const char character = word[index];
            if (character == 'a' || character == 'e' || character == 'i'
                || character == 'o' || character == 'u')
            {
                return true;
            }
            if (character == 'y')
            {
                return index != 0 && !IsVowel(word, index - 1);
            }
            return false;
        }

        /// <summary>词干测量值 m = VC 序列个数。</summary>
        [[nodiscard]] static SizeType Measure(const std::string& stem) noexcept
        {
            SizeType count = 0;
            SizeType index = 0;
            const SizeType length = stem.size();
            while (index < length && !IsVowel(stem, index))
            {
                ++index;
            }
            while (index < length)
            {
                while (index < length && IsVowel(stem, index))
                {
                    ++index;
                }
                if (index >= length)
                {
                    break;
                }
                while (index < length && !IsVowel(stem, index))
                {
                    ++index;
                }
                ++count;
            }
            return count;
        }

        /// <summary>词干是否含元音。</summary>
        [[nodiscard]] static bool ContainsVowel(const std::string& stem) noexcept
        {
            for (SizeType index = 0; index < stem.size(); ++index)
            {
                if (IsVowel(stem, index))
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>是否以 suffix 结尾。</summary>
        [[nodiscard]] static bool EndsWith(const std::string& word,
                                           const char* suffix) noexcept
        {
            const SizeType length = std::char_traits<char>::length(suffix);
            return word.size() >= length
                   && word.compare(word.size() - length, length, suffix) == 0;
        }

        /// <summary>去掉末尾 length 个字符。</summary>
        static void Trim(std::string& word, SizeType length)
        {
            if (length <= word.size())
            {
                word.erase(word.size() - length);
            }
        }

        /// <summary>把 suffix 替换为 replacement（suffix 已确认匹配）。</summary>
        static void Replace(std::string& word, SizeType suffixLength,
                            const char* replacement)
        {
            Trim(word, suffixLength);
            word += replacement;
        }

        /// <summary>末尾是否为双辅音。</summary>
        [[nodiscard]] static bool EndsWithDoubleConsonant(
            const std::string& word) noexcept
        {
            const SizeType length = word.size();
            return length >= 2 && word[length - 1] == word[length - 2]
                   && !IsVowel(word, length - 1);
        }

        /// <summary>词干末尾是否为「辅-元-辅」，且最后辅音不是 w/x/y。</summary>
        [[nodiscard]] static bool EndsWithCvc(const std::string& stem) noexcept
        {
            const SizeType length = stem.size();
            if (length < 3)
            {
                return false;
            }
            const char last = stem[length - 1];
            if (last == 'w' || last == 'x' || last == 'y')
            {
                return false;
            }
            return !IsVowel(stem, length - 1) && IsVowel(stem, length - 2)
                   && !IsVowel(stem, length - 3);
        }

        /// <summary>第 1a 步：复数后缀。</summary>
        static void Step1A(std::string& word)
        {
            if (EndsWith(word, "sses"))
            {
                Trim(word, 2);
            }
            else if (EndsWith(word, "ies"))
            {
                Trim(word, 2);
            }
            else if (EndsWith(word, "ss"))
            {
            }
            else if (EndsWith(word, "s"))
            {
                if (Measure(word) > 0)
                {
                    Trim(word, 1);
                }
            }
        }

        /// <summary>第 1b 步：ed / ing。</summary>
        static void Step1B(std::string& word)
        {
            bool changed = false;
            if (EndsWith(word, "eed"))
            {
                const std::string stem = word.substr(0, word.size() - 3);
                if (Measure(stem) > 0)
                {
                    Trim(word, 1);
                }
                return;
            }
            if (EndsWith(word, "ed"))
            {
                const std::string stem = word.substr(0, word.size() - 2);
                if (ContainsVowel(stem))
                {
                    word = stem;
                    changed = true;
                }
            }
            else if (EndsWith(word, "ing"))
            {
                const std::string stem = word.substr(0, word.size() - 3);
                if (ContainsVowel(stem))
                {
                    word = stem;
                    changed = true;
                }
            }
            if (!changed)
            {
                return;
            }
            if (EndsWith(word, "at") || EndsWith(word, "bl")
                || EndsWith(word, "iz"))
            {
                word += 'e';
            }
            else if (EndsWithDoubleConsonant(word) && !EndsWith(word, "l")
                     && !EndsWith(word, "s") && !EndsWith(word, "z"))
            {
                Trim(word, 1);
            }
            else if (Measure(word) == 1 && EndsWithCvc(word))
            {
                word += 'e';
            }
        }

        /// <summary>第 1c 步：y → i。</summary>
        static void Step1C(std::string& word)
        {
            if (word.size() > 2 && word.back() == 'y'
                && ContainsVowel(word.substr(0, word.size() - 1)))
            {
                word.back() = 'i';
            }
        }

        /// <summary>第 2 步：派生后缀（m &gt; 0）。</summary>
        static void Step2(std::string& word)
        {
            struct Rule final
            {
                const char* Suffix;
                const char* Replacement;
            };
            static const Rule rules[] = {
                {"ational", "ate"}, {"tional", "tion"}, {"enci", "ence"},
                {"anci", "ance"},   {"izer", "ize"},    {"bli", "ble"},
                {"alli", "al"},     {"entli", "ent"},   {"eli", "e"},
                {"ousli", "ous"},   {"ization", "ize"}, {"ation", "ate"},
                {"ator", "ate"},    {"alism", "al"},    {"iveness", "ive"},
                {"fulness", "ful"}, {"ousness", "ous"}, {"aliti", "al"},
                {"iviti", "ive"},   {"biliti", "ble"},  {"logi", "log"}};
            for (const Rule& rule : rules)
            {
                if (!EndsWith(word, rule.Suffix))
                {
                    continue;
                }
                const SizeType suffixLength =
                    std::char_traits<char>::length(rule.Suffix);
                const std::string stem = word.substr(0, word.size() - suffixLength);
                if (Measure(stem) > 0)
                {
                    Replace(word, suffixLength, rule.Replacement);
                }
                return;
            }
        }

        /// <summary>第 3 步：更多派生后缀（m &gt; 0）。</summary>
        static void Step3(std::string& word)
        {
            struct Rule final
            {
                const char* Suffix;
                const char* Replacement;
            };
            static const Rule rules[] = {
                {"icate", "ic"}, {"ative", ""}, {"alize", "al"},
                {"iciti", "ic"}, {"ical", "ic"}, {"ful", ""}, {"ness", ""}};
            for (const Rule& rule : rules)
            {
                if (!EndsWith(word, rule.Suffix))
                {
                    continue;
                }
                const SizeType suffixLength =
                    std::char_traits<char>::length(rule.Suffix);
                const std::string stem = word.substr(0, word.size() - suffixLength);
                if (Measure(stem) > 0)
                {
                    Replace(word, suffixLength, rule.Replacement);
                }
                return;
            }
        }

        /// <summary>第 4 步：删除后缀（m &gt; 1）。</summary>
        static void Step4(std::string& word)
        {
            static const char* suffixes[] = {
                "al", "ance", "ence", "er", "ic", "able", "ible", "ant",
                "ement", "ment", "ent", "ion", "ou", "ism", "ate", "iti",
                "ous", "ive", "ize"};
            for (const char* suffix : suffixes)
            {
                if (!EndsWith(word, suffix))
                {
                    continue;
                }
                const SizeType suffixLength = std::char_traits<char>::length(suffix);
                const std::string stem = word.substr(0, word.size() - suffixLength);
                if (std::string(suffix) == "ion"
                    && !(EndsWith(stem, "s") || EndsWith(stem, "t")))
                {
                    return;
                }
                if (Measure(stem) > 1)
                {
                    Trim(word, suffixLength);
                }
                return;
            }
        }

        /// <summary>第 5a 步：删除末尾 e。</summary>
        static void Step5A(std::string& word)
        {
            if (!EndsWith(word, "e"))
            {
                return;
            }
            const std::string stem = word.substr(0, word.size() - 1);
            const SizeType measure = Measure(stem);
            if (measure > 1 || (measure == 1 && !EndsWithCvc(stem)))
            {
                Trim(word, 1);
            }
        }

        /// <summary>第 5b 步：m &gt; 1 时 ll → l。</summary>
        static void Step5B(std::string& word)
        {
            if (Measure(word) > 1 && EndsWithDoubleConsonant(word)
                && EndsWith(word, "l"))
            {
                Trim(word, 1);
            }
        }
    };
}  // namespace ASL::Text
