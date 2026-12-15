#pragma once

// ============================================================================
//  ASL/Text/PhoneticCodes.h
//  Soundex 与简化 Metaphone 语音编码（按读音归一化人名与英文单词）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Text/StringSimilarity.h 比较的是字形：把 "Robert" 输成 "Rupert" 时编辑距离很小，
//  但 "Pfister" 与 "Fister"、"Tymczak" 与 "Tymchak" 这类同音异形在字形上却不接近。
//  语音编码把读音相同的名字映射到同一把键，常用于联系人去重与搜索容错。
//
//  支持范围
//  --------------------------------------------------------------------------
//  * Soundex：美国标准规则（保留首字母 + 三位数字，h/w 不分隔、元音分隔重复码）；
//  * Metaphone：经典单字母规则集（ch/sh/sch/tch → X，th → 0，ph → F，
//    kn/mn 词首不发音等），压缩重复字母，输出大写键；
//  * 两个按读音比较的辅助函数。
//
//  边界说明
//  --------------------------------------------------------------------------
//  这里实现的是**简化 Metaphone**（单编码），不是 Double Metaphone 的双候选；
//  输入按 ASCII 处理，非 ASCII 字母一律忽略。语音编码只适合英文姓名/单词，
//  中文姓名请改用拼音转换后再编码。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Text
{
    /// <summary>语音编码工具：无状态，所有成员均为静态。</summary>
    class PhoneticCodes final
    {
    private:
        /// <summary>判断字符是否为 ASCII 元音。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>是 a/e/i/o/u 返回 true。</returns>
        [[nodiscard]] static bool IsVowel(char ch) noexcept
        {
            const char lower = (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
            return lower == 'a' || lower == 'e' || lower == 'i' || lower == 'o' || lower == 'u';
        }

        /// <summary>把字符转为大写 ASCII。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>大写形式；非小写字母原样返回。</returns>
        [[nodiscard]] static char Upper(char ch) noexcept
        {
            return (ch >= 'a' && ch <= 'z') ? static_cast<char>(ch - 'a' + 'A') : ch;
        }

        /// <summary>取得 Soundex 的数字码。</summary>
        /// <param name="ch">输入字符。</param>
        /// <returns>0~6 的数字码；不编码返回 0，h/w 返回 255（不分隔）。</returns>
        [[nodiscard]] static UInt32 SoundexDigit(char ch) noexcept
        {
            const char lower = (ch >= 'A' && ch <= 'Z') ? static_cast<char>(ch - 'A' + 'a') : ch;
            switch (lower)
            {
            case 'b': case 'f': case 'p': case 'v': return 1;
            case 'c': case 'g': case 'j': case 'k': case 'q': case 's': case 'x': case 'z': return 2;
            case 'd': case 't': return 3;
            case 'l': return 4;
            case 'm': case 'n': return 5;
            case 'r': return 6;
            case 'h': case 'w': return 255;   // 不编码，但也不打断相邻同码的合并
            default: return 0;                // 元音与 y 作为分隔符
            }
        }

    public:
        /// <summary>构造 <c>PhoneticCodes</c>：按参数初始化实例。</summary>
        PhoneticCodes() = delete;

        /// <summary>计算 Soundex 键。</summary>
        /// <param name="name">人名或英文词。</param>
        /// <param name="digits">保留的数字码位数，通常 3；至少 1。</param>
        /// <returns>大写首字母加数字码；空输入返回空串。</returns>
        /// <remarks>
        /// h/w 不打断重复码合并，元音与 y 会打断：这是 Tymczak → T522 与
        /// Ashcraft → A261 的关键（后者开头的 h 不额外产生码）。
        /// </remarks>
        [[nodiscard]] static String Soundex(const String& name, SizeType digits = 3) noexcept
        {
            if (name.IsEmpty())
            {
                return String();
            }
            if (digits == 0)
            {
                digits = 1;
            }

            const char first = Upper(name[0]);
            if (first < 'A' || first > 'Z')
            {
                return String();
            }
            String result;
            result += String(&first, 1);

            UInt32 previous = SoundexDigit(name[0]);
            SizeType count = 0;
            for (SizeType index = 1; index < name.Length() && count < digits; ++index)
            {
                const UInt32 digit = SoundexDigit(name[index]);
                if (digit == 255)
                {
                    continue;
                }
                if (digit != 0 && digit == previous)
                {
                    continue;
                }
                if (digit != 0)
                {
                    const char character = static_cast<char>('0' + digit);
                    result += String(&character, 1);
                    ++count;
                }
                previous = digit;   // 0（元音）会打断重复，h/w 不影响 previous
            }
            while (count < digits)
            {
                result += String("0");
                ++count;
            }
            return result;
        }

        /// <summary>计算简化 Metaphone 键。</summary>
        /// <param name="word">英文单词或人名。</param>
        /// <param name="maxLength">输出长度上限，0 表示不截断。</param>
        /// <returns>大写辅音骨架；空输入返回空串。</returns>
        /// <remarks>
        /// 按经典规则逐字符转换；元音只在词首保留，重复辅音压缩为一个。
        /// 输出长度上限用于建立固定长度的搜索键，默认不截断。
        /// </remarks>
        [[nodiscard]] static String Metaphone(const String& word, SizeType maxLength = 0) noexcept
        {
            String result;
            const SizeType length = word.Length();
            SizeType index = 0;

            while (index < length)
            {
                const char ch = Upper(word[index]);
                const bool first = result.IsEmpty();
                const char next = (index + 1 < length) ? Upper(word[index + 1]) : '\0';
                const char after = (index + 2 < length) ? Upper(word[index + 2]) : '\0';
                const bool nextVowel = IsVowel(next);

                // 双字母组合优先于单字母规则
                if (ch == 'S' && next == 'C' && after == 'H')
                {
                    result += String("X");
                    index += 3;
                    continue;
                }
                if (ch == 'T' && next == 'C' && after == 'H')
                {
                    result += String("X");
                    index += 3;
                    continue;
                }
                if ((ch == 'C' && next == 'H') || (ch == 'S' && next == 'H'))
                {
                    result += String("X");
                    index += 2;
                    continue;
                }
                if (ch == 'P' && next == 'H')
                {
                    result += String("F");
                    index += 2;
                    continue;
                }
                if (ch == 'T' && next == 'H')
                {
                    result += String("0");
                    index += 2;
                    continue;
                }
                if (ch == 'D' && next == 'G' && (nextVowel || next == 'Y'))
                {
                    result += String("J");
                    index += 2;
                    continue;
                }
                if (ch == 'K' && first && next == 'N')
                {
                    index += 1;   // kn 词首：k 不发音，n 由下一轮处理
                    continue;
                }
                if ((ch == 'M' || ch == 'P' || ch == 'G') && first && next == 'N')
                {
                    index += 1;
                    continue;
                }
                if (ch == 'W' && first && next == 'R')
                {
                    index += 1;
                    continue;
                }
                if (ch == 'G' && next == 'H')
                {
                    ++index;   // gh 不发音（词尾或辅音后）；简化版统一跳过
                    continue;
                }
                if (ch == 'W' && !nextVowel)
                {
                    ++index;
                    continue;
                }
                if (ch == 'H' && !first && !IsVowel(next))
                {
                    ++index;
                    continue;
                }
                if (ch == 'H' && first && !nextVowel)
                {
                    ++index;
                    continue;
                }

                String encoded;
                switch (ch)
                {
                case 'B': encoded = (index > 0 && Upper(word[index - 1]) == 'M') ? String() : String("P"); break;
                case 'C': encoded = (next == 'E' || next == 'I' || next == 'Y') ? String("S") : String("K"); break;
                case 'D': encoded = String("T"); break;
                case 'F': encoded = String("F"); break;
                case 'G':
                    if (next == 'E' || next == 'I' || next == 'Y') { encoded = String("J"); }
                    else { encoded = String("K"); }
                    break;
                case 'J': encoded = String("J"); break;
                case 'K': encoded = String("K"); break;
                case 'L': encoded = String("L"); break;
                case 'M': encoded = String("M"); break;
                case 'N': encoded = String("N"); break;
                case 'P': encoded = String("P"); break;
                case 'Q': encoded = String("K"); break;
                case 'R': encoded = String("R"); break;
                case 'S': encoded = String("S"); break;
                case 'T': encoded = String("T"); break;
                case 'V': encoded = String("F"); break;
                case 'X': encoded = String("KS"); break;
                case 'Z': encoded = String("S"); break;
                default:
                    if (first && IsVowel(ch))
                    {
                        result += String(&ch, 1);
                    }
                    ++index;
                    continue;
                }

                for (SizeType i = 0; i < encoded.Length(); ++i)
                {
                    const char value = encoded[i];
                    if (result.IsEmpty() || result[result.Length() - 1] != value)
                    {
                        result += String(&value, 1);
                    }
                }
                ++index;
            }

            if (maxLength != 0 && result.Length() > maxLength)
            {
                return result.SubString(0, maxLength);
            }
            return result;
        }

        /// <summary>判断两个名字的 Soundex 键是否相同。</summary>
        /// <param name="first">第一个名字。</param>
        /// <param name="second">第二个名字。</param>
        /// <returns>读音键相同返回 true；空串之间不算相同。</returns>
        [[nodiscard]] static bool SoundexEquals(const String& first, const String& second) noexcept
        {
            const String a = Soundex(first);
            const String b = Soundex(second);
            return !a.IsEmpty() && a == b;
        }

        /// <summary>判断两个词的简化 Metaphone 键是否相同。</summary>
        /// <param name="first">第一个词。</param>
        /// <param name="second">第二个词。</param>
        /// <returns>读音键相同返回 true；空串之间不算相同。</returns>
        [[nodiscard]] static bool MetaphoneEquals(const String& first, const String& second) noexcept
        {
            const String a = Metaphone(first);
            const String b = Metaphone(second);
            return !a.IsEmpty() && a == b;
        }
    };
}  // namespace ASL::Text
