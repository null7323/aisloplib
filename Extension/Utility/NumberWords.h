#pragma once

// ============================================================================
//  Extension/NumberWords.h
//  整数转中文小写 / 人民币大写 / 英文数字
//
//  为什么独立成头
//  --------------------------------------------------------------------------
//    Money.h 只处理 Decimal 金额的算术与分摊，不做「金额转大写」；财务票据、
//    合同、发票都需要「壹佰贰拾叁元肆角伍分」这种写法。手写最容易错在：
//    节间零重复（一亿零一 写成 一亿零零一）、末尾零被读出来、
//    十位为 1 时读成「一十」、以及角为零分不为零时漏掉「零」。
//
//  规则
//  --------------------------------------------------------------------------
//    * 以**分**为最小单位，避免浮点误差；负数输出「负」前缀；
//    * 中文按四位分节（个 / 万 / 亿 / 万亿 / 亿亿），节内零只读一次，
//      节间零只在后面还有非零节时补一个；
//    * 10 到 19 读作「十」「十一」…，不读「一十」；
//    * 金额：整数部分 + 元；角分全零 → 「整」；角为零分非零 → 「零 X 分」；
//    * 英文按千分节，支持到 quintillion；连字符只出现在 21 到 99。
//
//  命名空间按功能命名为 ASL::Utility，不带 Extension 层。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <cstdint>
#include <string>
#include <vector>

namespace ASL::Utility
{
    /// <summary>整数转文字。</summary>
    class NumberWords final
    {
    private:
        /// <summary>中文大写数字。</summary>
        /// <param name="digit">0 到 9。</param>
        /// <returns>大写汉字。</returns>
        [[nodiscard]] static const char* UpperDigit(Int32 digit)
        {
            static const char* const digits[10] = {
                "零", "壹", "贰", "叁", "肆", "伍", "陆", "柒", "捌", "玖"};
            return digits[digit];
        }

        /// <summary>中文小写数字。</summary>
        /// <param name="digit">0 到 9。</param>
        /// <returns>小写汉字。</returns>
        [[nodiscard]] static const char* LowerDigit(Int32 digit)
        {
            static const char* const digits[10] = {
                "零", "一", "二", "三", "四", "五", "六", "七", "八", "九"};
            return digits[digit];
        }

        /// <summary>节内单位。</summary>
        /// <param name="position">0 到 3。</param>
        /// <param name="upper">是否大写。</param>
        /// <returns>单位文本。</returns>
        [[nodiscard]] static const char* UnitName(Int32 position, bool upper)
        {
            static const char* const upperUnits[4] = {"", "拾", "佰", "仟"};
            static const char* const lowerUnits[4] = {"", "十", "百", "千"};
            return upper ? upperUnits[position] : lowerUnits[position];
        }

        /// <summary>节单位。</summary>
        /// <param name="index">节下标（0 为个位节）。</param>
        /// <returns>节单位文本。</returns>
        [[nodiscard]] static const char* SectionUnit(SizeType index)
        {
            static const char* const units[5] = {"", "万", "亿", "万亿", "亿亿"};
            return index < 5 ? units[index] : "亿亿";
        }

        /// <summary>转换一个 0 到 9999 的节。</summary>
        /// <param name="section">节值。</param>
        /// <param name="upper">是否大写。</param>
        /// <returns>节文本（不含节单位）。</returns>
        [[nodiscard]] static std::string ConvertSection(Int32 section, bool upper)
        {
            static const Int32 powers[4] = {1, 10, 100, 1000};
            std::string result;
            bool pendingZero = false;
            for (Int32 position = 3; position >= 0; --position)
            {
                const Int32 digit = (section / powers[position]) % 10;
                if (digit == 0)
                {
                    if (!result.empty()) { pendingZero = true; }
                    continue;
                }
                if (pendingZero)
                {
                    result += upper ? UpperDigit(0) : LowerDigit(0);
                    pendingZero = false;
                }
                result += upper ? UpperDigit(digit) : LowerDigit(digit);
                result += UnitName(position, upper);
            }
            return result;
        }

        /// <summary>转换非负整数（不带符号）。</summary>
        /// <param name="value">非负整数。</param>
        /// <param name="upper">是否大写。</param>
        /// <returns>中文数字。</returns>
        [[nodiscard]] static std::string ConvertInteger(Int64 value, bool upper)
        {
            if (value == 0) { return upper ? "零" : "零"; }
            if (!upper && value >= 10 && value < 20)
            {
                std::string result = "十";
                if (value > 10) { result += LowerDigit(static_cast<Int32>(value - 10)); }
                return result;
            }
            std::vector<Int32> sections;
            while (value > 0)
            {
                sections.push_back(static_cast<Int32>(value % 10000));
                value /= 10000;
            }
            std::string result;
            bool pendingZero = false;
            for (Int32 index = static_cast<Int32>(sections.size()) - 1; index >= 0; --index)
            {
                const Int32 section = sections[static_cast<std::size_t>(index)];
                if (section == 0)
                {
                    if (!result.empty()) { pendingZero = true; }
                    continue;
                }
                bool addedZero = false;
                if (pendingZero)
                {
                    result += upper ? UpperDigit(0) : LowerDigit(0);
                    pendingZero = false;
                    addedZero = true;
                }
                if (!addedZero && !result.empty() && section < 1000)
                {
                    result += upper ? UpperDigit(0) : LowerDigit(0);
                }
                result += ConvertSection(section, upper);
                result += SectionUnit(static_cast<SizeType>(index));
            }
            return result;
        }

        /// <summary>0 到 999 的英文。</summary>
        /// <param name="value">数值。</param>
        /// <returns>英文文本。</returns>
        [[nodiscard]] static std::string EnglishHundreds(Int32 value)
        {
            static const char* const ones[20] = {
                "", "one", "two", "three", "four", "five", "six", "seven", "eight",
                "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen",
                "sixteen", "seventeen", "eighteen", "nineteen"};
            static const char* const tens[10] = {
                "", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy",
                "eighty", "ninety"};
            std::string result;
            if (value >= 100)
            {
                result += ones[value / 100];
                result += " hundred";
                value %= 100;
                if (value != 0) { result += ' '; }
            }
            if (value >= 20)
            {
                result += tens[value / 10];
                if (value % 10 != 0)
                {
                    result += '-';
                    result += ones[value % 10];
                }
            }
            else if (value > 0)
            {
                result += ones[value];
            }
            return result;
        }

    public:
        /// <summary>整数转中文小写。</summary>
        /// <param name="value">整数。</param>
        /// <returns>中文数字。</returns>
        [[nodiscard]] static String ToChinese(Int64 value)
        {
            if (value == 0) { return String("零"); }
            const bool negative = value < 0;
            const Int64 magnitude = negative ? -value : value;
            std::string result;
            if (negative) { result += "负"; }
            result += ConvertInteger(magnitude, false);
            return String(result.data(), result.size());
        }

        /// <summary>以分为单位的人民币大写金额。</summary>
        /// <param name="cents">金额（分），可为负。</param>
        /// <returns>形如 壹佰贰拾叁元肆角伍分 的文本。</returns>
        [[nodiscard]] static String ToChineseUpperCents(Int64 cents)
        {
            if (cents == 0) { return String("零元整"); }
            const bool negative = cents < 0;
            const Int64 magnitude = negative ? -cents : cents;
            const Int64 yuan = magnitude / 100;
            const Int32 jiao = static_cast<Int32>((magnitude / 10) % 10);
            const Int32 fen = static_cast<Int32>(magnitude % 10);
            std::string result;
            if (negative) { result += "负"; }
            result += ConvertInteger(yuan, true);
            result += "元";
            if (jiao == 0 && fen == 0) { result += "整"; }
            else
            {
                if (jiao == 0) { result += UpperDigit(0); }
                else
                {
                    result += UpperDigit(jiao);
                    result += "角";
                }
                if (fen > 0)
                {
                    result += UpperDigit(fen);
                    result += "分";
                }
            }
            return String(result.data(), result.size());
        }

        /// <summary>整数转英文。</summary>
        /// <param name="value">整数。</param>
        /// <returns>英文数字。</returns>
        [[nodiscard]] static String ToEnglish(Int64 value)
        {
            if (value == 0) { return String("zero"); }
            static const char* const scales[7] = {
                "", " thousand", " million", " billion", " trillion", " quadrillion",
                " quintillion"};
            const bool negative = value < 0;
            const Int64 magnitude = negative ? -value : value;
            std::vector<Int32> parts;
            Int64 remaining = magnitude;
            while (remaining > 0)
            {
                parts.push_back(static_cast<Int32>(remaining % 1000));
                remaining /= 1000;
            }
            std::string result;
            for (Int32 index = static_cast<Int32>(parts.size()) - 1; index >= 0; --index)
            {
                const Int32 part = parts[static_cast<std::size_t>(index)];
                if (part == 0) { continue; }
                if (!result.empty()) { result += ' '; }
                result += EnglishHundreds(part);
                result += scales[index < 7 ? index : 6];
            }
            if (negative) { result = "negative " + result; }
            return String(result.data(), result.size());
        }
    };
}  // namespace ASL::Utility
