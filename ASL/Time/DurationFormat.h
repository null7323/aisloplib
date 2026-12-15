#pragma once

// ============================================================================
//  ASL/Time/DurationFormat.h
//  时长格式化：毫秒 -> "1h02m03.456s" 可读形式
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Time/ 下有 Duration/Stopwatch 等时间量类型，但没有面向人的可读格式化。
//  日志耗时、基准报告、进度条都需要统一格式。本文件实现确定规则，可用
//  Python 独立对拍。
//
//  实现要点
//  * 按小时/分/秒/毫秒分层，从最大的非零单位开始显示；
//  * 低单位零填充（分钟 2 位、秒 2 位、毫秒 3 位）；
//  * 负数加前导 '-'；无小时不显示 h 段，无分钟不显示 m 段。
//
//  边界
//  --------------------------------------------------------------------------
//  0 毫秒输出 "0.000s"；非常大（>24h）仍按小时累计，不转天。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Time
{
    /// <summary>时长格式化器。</summary>
    class DurationFormat final
    {
    private:
        /// <summary>追加两位补零。</summary>
        static void AppendTwoDigits(String& output, UInt64 value)
        {
            output.Append(static_cast<char>('0' + (value / 10) % 10));
            output.Append(static_cast<char>('0' + value % 10));
        }

        /// <summary>追加三位补零。</summary>
        static void AppendThreeDigits(String& output, UInt64 value)
        {
            output.Append(static_cast<char>('0' + (value / 100) % 10));
            output.Append(static_cast<char>('0' + (value / 10) % 10));
            output.Append(static_cast<char>('0' + value % 10));
        }

    public:
        /// <summary>构造 <c>DurationFormat</c>：按参数初始化实例。</summary>
        DurationFormat() = delete;

        /// <summary>格式化毫秒时长。</summary>
        /// <param name="milliseconds">毫秒数（可为负）。</param>
        /// <returns>可读时长。</returns>
        [[nodiscard]] static String Format(Int64 milliseconds)
        {
            const bool negative = milliseconds < 0;
            UInt64 remaining = negative
                ? static_cast<UInt64>(-(milliseconds + 1)) + 1ull
                : static_cast<UInt64>(milliseconds);
            const UInt64 hours = remaining / 3600000ull;
            remaining %= 3600000ull;
            const UInt64 minutes = remaining / 60000ull;
            remaining %= 60000ull;
            const UInt64 seconds = remaining / 1000ull;
            const UInt64 millis = remaining % 1000ull;

            String output;
            if (negative) { output.Append('-'); }
            if (hours > 0)
            {
                // 小时不补零
                UInt64 value = hours;
                char digits[20];
                int count = 0;
                while (value > 0 && count < 20)
                {
                    digits[count++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
                while (count > 0) { output.Append(digits[--count]); }
                output.Append('h');
                AppendTwoDigits(output, minutes);
                output.Append('m');
                AppendTwoDigits(output, seconds);
                output.Append('.');
                AppendThreeDigits(output, millis);
                output.Append('s');
            }
            else if (minutes > 0)
            {
                UInt64 value = minutes;
                char digits[20];
                int count = 0;
                while (value > 0 && count < 20)
                {
                    digits[count++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
                while (count > 0) { output.Append(digits[--count]); }
                output.Append('m');
                AppendTwoDigits(output, seconds);
                output.Append('.');
                AppendThreeDigits(output, millis);
                output.Append('s');
            }
            else
            {
                UInt64 value = seconds;
                char digits[20];
                int count = 0;
                if (value == 0) { digits[count++] = '0'; }
                while (value > 0 && count < 20)
                {
                    digits[count++] = static_cast<char>('0' + (value % 10));
                    value /= 10;
                }
                while (count > 0) { output.Append(digits[--count]); }
                output.Append('.');
                AppendThreeDigits(output, millis);
                output.Append('s');
            }
            return output;
        }
    };
}  // namespace ASL::Time
