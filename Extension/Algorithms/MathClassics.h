#pragma once

// ============================================================================
//  Extension/Algorithms/MathClassics.h
//  数学六件套：整数反转 / Excel 列名 / 阶乘尾零 / 快乐数 / 整数平方根 / 质数计数
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  这类题目看似简单，但每题都有一个"差一点就错"的边界：反转的溢出、列名
//  的 1 基与 0 基换算、尾零只数 5 的幂、快乐数的环检测、平方根的溢出乘法、
//  筛法的起点 i*i。本文件把它们写对，并用 Python 逐项对拍。
//
//  实现要点
//  * ReverseInteger：逐位弹出并**在乘法前**判溢出；
//  * ColumnName / ColumnNumber：1 基与 0 基的偏移；
//  * TrailingZeroes：累加 n/5 + n/25 + ...；
//  * IsHappy：集合检测环，或快慢指针；
//  * IntegerSqrt：二分，比较用除法或 Int64 避免 m*m 溢出；
//  * CountPrimes：埃氏筛，从 i*i 起划。
//
//  边界
//  --------------------------------------------------------------------------
//  反转溢出返回 0；负数不是快乐数/质数；n<2 的平方根按定义返回 n。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>数学类经典算法。</summary>
    class MathClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        MathClassics() = delete;

        /// <summary>反转整数；溢出返回 0。</summary>
        [[nodiscard]] static Int32 ReverseInteger(Int32 value) noexcept
        {
            const bool negative = value < 0;
            // 用 Int64 承接绝对值，避免 INT_MIN 取反溢出
            Int64 magnitude = negative ? -static_cast<Int64>(value) : value;
            Int64 result = 0;
            while (magnitude > 0)
            {
                const Int64 digit = magnitude % 10;
                // 在乘加之前判断，避免先溢出再检查
                if (result > (2147483647ll - digit) / 10) { return 0; }
                result = result * 10 + digit;
                magnitude /= 10;
            }
            if (negative) { result = -result; }
            if (result < -2147483648ll || result > 2147483647ll) { return 0; }
            return static_cast<Int32>(result);
        }

        /// <summary>列号转 Excel 列名（1 -> A）。</summary>
        [[nodiscard]] static String ColumnName(Int32 number)
        {
            String result;
            Int64 value = number;
            while (value > 0)
            {
                value -= 1;   // 转为 0 基
                const Int32 remainder = static_cast<Int32>(value % 26);
                result.Append(static_cast<char>('A' + remainder));
                value /= 26;
            }
            // 上面的追加是低位在前，需要反转
            String output;
            for (SizeType i = result.Length(); i > 0; --i) { output.Append(result[i - 1]); }
            return output;
        }

        /// <summary>Excel 列名转列号（A -> 1）。</summary>
        [[nodiscard]] static Int32 ColumnNumber(StringView name) noexcept
        {
            Int64 value = 0;
            for (SizeType i = 0; i < name.Length(); ++i)
            {
                const char c = name[i];
                if (c < 'A' || c > 'Z') { return 0; }
                value = value * 26 + (c - 'A' + 1);
                if (value > 2147483647ll) { return 0; }
            }
            return static_cast<Int32>(value);
        }

        /// <summary>n! 末尾零的个数。</summary>
        [[nodiscard]] static Int32 TrailingZeroes(Int32 n) noexcept
        {
            Int32 count = 0;
            Int64 value = n;
            while (value >= 5)
            {
                value /= 5;
                count += static_cast<Int32>(value);
            }
            return count;
        }

        /// <summary>是否快乐数。</summary>
        [[nodiscard]] static bool IsHappy(Int32 n) noexcept
        {
            // 快慢指针，避免额外集合
            auto next = [](Int64 value) -> Int64
            {
                Int64 sum = 0;
                while (value > 0)
                {
                    const Int64 digit = value % 10;
                    sum += digit * digit;
                    value /= 10;
                }
                return sum;
            };
            Int64 slow = n;
            Int64 fast = next(n);
            while (fast != 1 && slow != fast)
            {
                slow = next(slow);
                fast = next(next(fast));
            }
            return fast == 1;
        }

        /// <summary>整数平方根（向下取整）。</summary>
        [[nodiscard]] static Int32 IntegerSqrt(Int32 n) noexcept
        {
            if (n < 2) { return n; }
            Int64 low = 1;
            Int64 high = n / 2;
            Int64 answer = 0;
            while (low <= high)
            {
                const Int64 middle = low + (high - low) / 2;
                const Int64 square = middle * middle;   // middle <= n/2 <= 2^30，平方不溢出 Int64
                if (square <= n)
                {
                    answer = middle;
                    low = middle + 1;
                }
                else
                {
                    high = middle - 1;
                }
            }
            return static_cast<Int32>(answer);
        }

        /// <summary>小于 n 的质数个数。</summary>
        [[nodiscard]] static SizeType CountPrimes(Int32 n)
        {
            if (n < 3) { return 0; }
            std::vector<UInt8> composite(static_cast<SizeType>(n), 0);
            SizeType count = 0;
            for (Int64 candidate = 2; candidate < n; ++candidate)
            {
                if (composite[static_cast<SizeType>(candidate)] != 0) { continue; }
                ++count;
                // 从 candidate*candidate 起划，注意 Int64 防溢出
                for (Int64 multiple = candidate * candidate; multiple < n; multiple += candidate)
                {
                    composite[static_cast<SizeType>(multiple)] = 1;
                }
            }
            return count;
        }
    };
}  // namespace ASL::Algorithms
