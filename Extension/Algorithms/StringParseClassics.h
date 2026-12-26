#pragma once

// ============================================================================
//  Extension/Algorithms/StringParseClassics.h
//  字符串解析五件套：转整数(atoi) / 外观数列 / 字符串相乘 / 最短回文 / 游程压缩
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  这五个是带明确题面语义的解析/变换问题，按项目约定物理分组到 Extension，
//  命名空间仍为 ASL::*。其中最短回文复用核心 `StringMatching::PrefixFunction`，
//  不在本地重复实现 KMP 前缀递推。
//
//  实现要点
//  * ParseInteger：跳前导空格 → 符号 → 数字；**累加过程中就饱和**，避免
//    超长数字把 Int64 也撑爆；无数字时 ok=false；
//  * CountAndSay：逐轮游程编码，n=1 返回 "1"；
//  * MultiplyStrings：竖式乘法，结果数组长度 len(a)+len(b)，最后去前导零；
//  * ShortestPalindromeLength：s + 哨兵 + reverse(s) 的前缀函数，末位即最长
//    回文前缀长度，答案 = n + (n - 该长度)；
//  * CompressLength：游程编码后若不变短则保留原长度（LC 443 语义）。
//
//  边界
//  --------------------------------------------------------------------------
//  空串：atoi 返回 0 且 ok=false；其余返回 0 / "0"；越界统一钳制到 Int32 边界。
// ============================================================================

#include "../../ASL/Algorithms/AdvancedStringAlgorithms.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>字符串解析与变换问题。</summary>
    class StringParseClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        StringParseClassics() = delete;

        /// <summary>按 atoi 规则解析整数（越界钳制）。</summary>
        /// <param name="text">输入串。</param>
        /// <param name="ok">解析是否至少读到一个数字（可为 nullptr）。</param>
        [[nodiscard]] static Int32 ParseInteger(StringView text, bool* ok = nullptr) noexcept
        {
            if (ok != nullptr) { *ok = false; }
            SizeType position = 0;
            while (position < text.Length() && text[position] == ' ') { ++position; }
            bool negative = false;
            if (position < text.Length() && (text[position] == '+' || text[position] == '-'))
            {
                negative = (text[position] == '-');
                ++position;
            }
            if (position >= text.Length()
                || text[position] < '0' || text[position] > '9')
            {
                return 0;   // 没有数字：无效输入
            }
            if (ok != nullptr) { *ok = true; }
            Int64 value = 0;
            while (position < text.Length() && text[position] >= '0' && text[position] <= '9')
            {
                value = value * 10 + (text[position] - '0');
                // 立刻饱和，防止超长输入把 Int64 也乘溢出
                if (value > 2147483648ll) { value = 2147483648ll; }
                ++position;
            }
            if (negative) { value = -value; }
            if (value < -2147483648ll) { return -2147483647 - 1; }
            if (value > 2147483647ll) { return 2147483647; }
            return static_cast<Int32>(value);
        }

        /// <summary>外观数列第 n 项（n 从 1 起）。</summary>
        [[nodiscard]] static String CountAndSay(SizeType n)
        {
            String current("1");
            if (n <= 1) { return current; }
            for (SizeType round = 1; round < n; ++round)
            {
                String next;
                SizeType index = 0;
                while (index < current.Length())
                {
                    SizeType end = index;
                    while (end < current.Length() && current[end] == current[index]) { ++end; }
                    const SizeType run = end - index;
                    // 游程长度可能多位
                    char digits[24];
                    SizeType count = 0;
                    SizeType value = run;
                    do
                    {
                        digits[count++] = static_cast<char>('0' + value % 10);
                        value /= 10;
                    }
                    while (value > 0);
                    for (SizeType i = count; i-- > 0; ) { next.Append(digits[i]); }
                    next.Append(current[index]);
                    index = end;
                }
                current = std::move(next);
            }
            return current;
        }

        /// <summary>两个非负整数字符串相乘。</summary>
        [[nodiscard]] static String MultiplyStrings(StringView first, StringView second)
        {
            if (first.Length() == 0 || second.Length() == 0) { return String("0"); }
            // 先判零，避免输出 "000"
            auto isZero = [](StringView text) -> bool
            {
                for (SizeType i = 0; i < text.Length(); ++i)
                {
                    if (text[i] != '0') { return false; }
                }
                return true;
            };
            if (isZero(first) || isZero(second)) { return String("0"); }
            std::vector<Int32> digits(first.Length() + second.Length(), 0);
            for (SizeType i = first.Length(); i-- > 0; )
            {
                for (SizeType j = second.Length(); j-- > 0; )
                {
                    const Int32 product = (first[i] - '0') * (second[j] - '0')
                        + digits[i + j + 1];
                    digits[i + j + 1] = product % 10;
                    digits[i + j] += product / 10;
                }
            }
            String result;
            SizeType start = 0;
            while (start + 1 < digits.size() && digits[start] == 0) { ++start; }
            for (SizeType i = start; i < digits.size(); ++i)
            {
                result.Append(static_cast<char>('0' + digits[i]));
            }
            return result;
        }

        /// <summary>在字符串前补字符使其成为回文，返回最短回文长度。</summary>
        [[nodiscard]] static SizeType ShortestPalindromeLength(StringView text)
        {
            const SizeType length = text.Length();
            if (length == 0) { return 0; }
            // 构造 s + 哨兵 + reverse(s)，末位前缀函数即最长回文前缀
            String combined(text);
            combined.Append('\x01');
            for (SizeType i = length; i-- > 0; ) { combined.Append(text[i]); }
            std::vector<SizeType> prefix(combined.Length(), 0);
            StringMatching::PrefixFunction(StringView(combined), prefix.data());
            const SizeType matched = prefix.back();
            return length + (length - matched);
        }

        /// <summary>游程压缩后的长度（压缩不变短则返回原长）。</summary>
        [[nodiscard]] static SizeType CompressLength(StringView text) noexcept
        {
            const SizeType length = text.Length();
            if (length == 0) { return 0; }
            SizeType compressed = 0;
            SizeType index = 0;
            while (index < length)
            {
                SizeType end = index;
                while (end < length && text[end] == text[index]) { ++end; }
                ++compressed;                 // 字符本身
                SizeType run = end - index;
                while (run >= 10)             // 计数的位数
                {
                    ++compressed;
                    run /= 10;
                }
                if (end - index > 1) { ++compressed; }
                index = end;
            }
            return (compressed < length) ? compressed : length;
        }
    };
}  // namespace ASL::Algorithms
