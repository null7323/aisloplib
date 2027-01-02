#pragma once

// ============================================================================
//  ASL/Time/TimeSpan.h
//  TimeSpan —— 时间间隔
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 内部只用 64 位整数 tick 表示（1 tick = 100 ns，与 .NET 一致），
//     因此加减、比较都是整数运算，没有浮点误差。
//     量程约 ±29247 年，足够覆盖任何实际场景。
//  2. 所有 From* / Total* 都是 constexpr，编译期即可算常量。
//  3. ToString 输出 .NET 风格的 "[-][d.]hh:mm:ss[.fffffff]"。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "../Collections/Span.h"
#include "DateTimeFormat.h"
#include "DateTimeParse.h"

#include <limits>

namespace ASL::Time
{
    /// <summary>类型 <c>TimeSpan</c>：职责与用法见下列公开成员。</summary>
    class TimeSpan
    {
    public:
        /// <summary>1 tick = 100 ns</summary>
        static constexpr Int64 TicksPerMicrosecond = 10;
        /// <summary>保存 <c>TicksPerMillisecond</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerMillisecond = 10000;
        /// <summary>保存 <c>TicksPerSecond</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerSecond = 10000000;
        /// <summary>保存 <c>TicksPerMinute</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerMinute = 60 * TicksPerSecond;
        /// <summary>保存 <c>TicksPerHour</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerHour = 60 * TicksPerMinute;
        /// <summary>保存 <c>TicksPerDay</c> 的状态；类型与取值范围见声明。</summary>
        static constexpr Int64 TicksPerDay = 24 * TicksPerHour;

    private:
        /// <summary>保存 <c>ticks</c> 的状态；类型与取值范围见声明。</summary>
        Int64 ticks;

    public:
        /// <summary>提供 <c>TimeSpan</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        constexpr TimeSpan() noexcept
            : ticks(0)
        {}

        /// <summary>提供 <c>TimeSpan</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="tickCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit constexpr TimeSpan(Int64 tickCount) noexcept
            : ticks(tickCount)
        {}

        // --------------------------------------------------------------------
        // 工厂方法
        // --------------------------------------------------------------------
        /// <summary>从输入构造或解析出 <c>FromTicks</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan FromTicks(Int64 value) noexcept
        {
            return TimeSpan(value);
        }

        /// <summary>从输入构造或解析出 <c>FromMicroseconds</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan FromMicroseconds(Int64 value) noexcept
        {
            return TimeSpan(value * TicksPerMicrosecond);
        }

        /// <summary>从输入构造或解析出 <c>FromMilliseconds</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan FromMilliseconds(Int64 value) noexcept
        {
            return TimeSpan(value * TicksPerMillisecond);
        }

        /// <summary>从输入构造或解析出 <c>FromSeconds</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan FromSeconds(Int64 value) noexcept
        {
            return TimeSpan(value * TicksPerSecond);
        }

        /// <summary>从输入构造或解析出 <c>FromMinutes</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan FromMinutes(Int64 value) noexcept
        {
            return TimeSpan(value * TicksPerMinute);
        }

        /// <summary>从输入构造或解析出 <c>FromHours</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan FromHours(Int64 value) noexcept
        {
            return TimeSpan(value * TicksPerHour);
        }

        /// <summary>从输入构造或解析出 <c>FromDays</c> 对应的值；非法输入的处理方式见返回值说明。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan FromDays(Int64 value) noexcept
        {
            return TimeSpan(value * TicksPerDay);
        }

        /// <summary>提供 <c>Zero</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan Zero() noexcept
        {
            return TimeSpan();
        }

        /// <summary>提供 <c>MaxValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan MaxValue() noexcept
        {
            return TimeSpan(0x7FFFFFFFFFFFFFFFll);
        }

        /// <summary>提供 <c>MinValue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static constexpr TimeSpan MinValue() noexcept
        {
            return TimeSpan(-0x7FFFFFFFFFFFFFFFll - 1);
        }

        // --------------------------------------------------------------------
        // 属性
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Ticks</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr Int64 Ticks() const noexcept
        {
            return ticks;
        }

        /// <summary>提供 <c>TotalDays</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr double TotalDays() const noexcept
        {
            return static_cast<double>(ticks) / static_cast<double>(TicksPerDay);
        }

        /// <summary>提供 <c>TotalHours</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr double TotalHours() const noexcept
        {
            return static_cast<double>(ticks) / static_cast<double>(TicksPerHour);
        }

        /// <summary>提供 <c>TotalMinutes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr double TotalMinutes() const noexcept
        {
            return static_cast<double>(ticks) / static_cast<double>(TicksPerMinute);
        }

        /// <summary>提供 <c>TotalSeconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr double TotalSeconds() const noexcept
        {
            return static_cast<double>(ticks) / static_cast<double>(TicksPerSecond);
        }

        /// <summary>提供 <c>TotalMilliseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr double TotalMilliseconds() const noexcept
        {
            return static_cast<double>(ticks) / static_cast<double>(TicksPerMillisecond);
        }

        /// <summary>提供 <c>TotalMicroseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] constexpr double TotalMicroseconds() const noexcept
        {
            return static_cast<double>(ticks) / static_cast<double>(TicksPerMicrosecond);
        }

        /// <summary>提供 <c>Days</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr int Days() const noexcept
        {
            return static_cast<int>(ticks / TicksPerDay);
        }

        /// <summary>提供 <c>Hours</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr int Hours() const noexcept
        {
            return static_cast<int>((ticks / TicksPerHour) % 24);
        }

        /// <summary>提供 <c>Minutes</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr int Minutes() const noexcept
        {
            return static_cast<int>((ticks / TicksPerMinute) % 60);
        }

        /// <summary>提供 <c>Seconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr int Seconds() const noexcept
        {
            return static_cast<int>((ticks / TicksPerSecond) % 60);
        }

        /// <summary>提供 <c>Milliseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr int Milliseconds() const noexcept
        {
            return static_cast<int>((ticks / TicksPerMillisecond) % 1000);
        }

        /// <summary>提供 <c>Microseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr int Microseconds() const noexcept
        {
            return static_cast<int>((ticks / TicksPerMicrosecond) % 1000);
        }

        /// <summary>判断 <c>IsZero</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsZero() const noexcept
        {
            return ticks == 0;
        }

        /// <summary>判断 <c>IsNegative</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] constexpr bool IsNegative() const noexcept
        {
            return ticks < 0;
        }

        /// <summary>提供 <c>Duration</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr TimeSpan Duration() const noexcept
        {
            return TimeSpan(ticks < 0 ? -ticks : ticks);
        }

        /// <summary>提供 <c>Negate</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] constexpr TimeSpan Negate() const noexcept
        {
            return TimeSpan(-ticks);
        }

        // --------------------------------------------------------------------
        // 运算
        // --------------------------------------------------------------------
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr TimeSpan operator+(const TimeSpan& other) const noexcept
        {
            return TimeSpan(ticks + other.ticks);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr TimeSpan operator-(const TimeSpan& other) const noexcept
        {
            return TimeSpan(ticks - other.ticks);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr TimeSpan operator-() const noexcept
        {
            return TimeSpan(-ticks);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr TimeSpan& operator+=(const TimeSpan& other) noexcept
        {
            ticks += other.ticks;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        constexpr TimeSpan& operator-=(const TimeSpan& other) noexcept
        {
            ticks -= other.ticks;
            return *this;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="factor">输入参数 <c>factor</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr TimeSpan operator*(Int64 factor) const noexcept
        {
            return TimeSpan(ticks * factor);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="divisor">输入参数 <c>divisor</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr TimeSpan operator/(Int64 divisor) const noexcept
        {
            return divisor == 0 ? TimeSpan() : TimeSpan(ticks / divisor);
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator==(const TimeSpan& other) const noexcept
        {
            return ticks == other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator!=(const TimeSpan& other) const noexcept
        {
            return ticks != other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<(const TimeSpan& other) const noexcept
        {
            return ticks < other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator<=(const TimeSpan& other) const noexcept
        {
            return ticks <= other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>(const TimeSpan& other) const noexcept
        {
            return ticks > other.ticks;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] constexpr bool operator>=(const TimeSpan& other) const noexcept
        {
            return ticks >= other.ticks;
        }

        // --------------------------------------------------------------------
        //  成员函数形态（对应 TimeSpan.Add / Subtract / Compare / CompareTo …）
        //
        //  运算符版本已经有了；这些同名成员是给"按 .NET 文档写的代码"用的，
        //  语义完全一致，因此直接转发到运算符，不重复写 tick 运算。
        // --------------------------------------------------------------------
        /// <summary>相加（对应 <c>TimeSpan.Add</c>）。</summary>
        /// <param name="other">要加的时间间隔。</param>
        /// <returns>和。</returns>
        [[nodiscard]] constexpr TimeSpan Add(const TimeSpan& other) const noexcept
        {
            return TimeSpan(ticks + other.ticks);
        }

        /// <summary>相减（对应 <c>TimeSpan.Subtract</c>）。</summary>
        /// <param name="other">要减的时间间隔。</param>
        /// <returns>差。</returns>
        [[nodiscard]] constexpr TimeSpan Subtract(const TimeSpan& other) const noexcept
        {
            return TimeSpan(ticks - other.ticks);
        }

        /// <summary>比较（对应 <c>TimeSpan.Compare</c>）：-1 / 0 / 1。</summary>
        /// <param name="left">左操作数。</param>
        /// <param name="right">右操作数。</param>
        /// <returns>比较结果。</returns>
        [[nodiscard]] static constexpr Int32 Compare(const TimeSpan& left, const TimeSpan& right) noexcept
        {
            return (left.ticks < right.ticks) ? -1 : ((left.ticks > right.ticks) ? 1 : 0);
        }

        /// <summary>与另一实例比较（对应 <c>TimeSpan.CompareTo</c>）。</summary>
        /// <param name="other">另一实例。</param>
        /// <returns>-1 / 0 / 1。</returns>
        [[nodiscard]] constexpr Int32 CompareTo(const TimeSpan& other) const noexcept
        {
            return Compare(*this, other);
        }

        /// <summary>值相等（对应 <c>TimeSpan.Equals</c>）。</summary>
        /// <param name="other">另一实例。</param>
        /// <returns>相等时为 true。</returns>
        [[nodiscard]] constexpr bool Equals(const TimeSpan& other) const noexcept
        {
            return ticks == other.ticks;
        }

        /// <summary>哈希值（参与 Dictionary / HashSet 的键）。</summary>
        /// <returns>哈希值。</returns>
        [[nodiscard]] constexpr SizeType GetHashCode() const noexcept
        {
            // 高低 32 位混合：tick 的低位在"整秒/整分"场景下高度规律，
            // 直接截断会让哈希表退化
            const UInt64 bits = static_cast<UInt64>(ticks);
            return static_cast<SizeType>(bits ^ (bits >> 32));
        }

        /// <summary>乘以系数（对应 <c>TimeSpan.Multiply</c>）。</summary>
        /// <param name="factor">系数。</param>
        /// <returns>乘积。</returns>
        [[nodiscard]] constexpr TimeSpan Multiply(double factor) const noexcept
        {
            return TimeSpan(static_cast<Int64>(static_cast<double>(ticks) * factor));
        }

        /// <summary>除以系数（对应 <c>TimeSpan.Divide</c>）。</summary>
        /// <param name="divisor">除数。</param>
        /// <returns>商。</returns>
        [[nodiscard]] constexpr TimeSpan Divide(double divisor) const noexcept
        {
            return TimeSpan(static_cast<Int64>(static_cast<double>(ticks) / divisor));
        }

        /// <summary>两个时间间隔相除得到比值（对应 <c>TimeSpan.Divide(TimeSpan)</c>）。</summary>
        /// <param name="other">除数。</param>
        /// <returns>比值。</returns>
        [[nodiscard]] constexpr double Divide(const TimeSpan& other) const noexcept
        {
            return static_cast<double>(ticks) / static_cast<double>(other.ticks);
        }

        // --------------------------------------------------------------------
        // 格式化："[-][d.]hh:mm:ss[.fffffff]"
        // --------------------------------------------------------------------
        /// <summary>返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。</summary>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        [[nodiscard]] String ToString() const
        {
            // 用无符号幅度算：TimeSpan::MinValue 的 -ticks 会溢出（UB）
            const bool isNegative = ticks < 0;
            UInt64 remaining = isNegative
                ? static_cast<UInt64>(-(ticks + 1)) + 1ull
                : static_cast<UInt64>(ticks);

            const UInt64 dayPart = remaining / static_cast<UInt64>(TicksPerDay);
            const UInt64 hourPart = (remaining % static_cast<UInt64>(TicksPerDay)) / static_cast<UInt64>(TicksPerHour);
            const UInt64 minutePart = (remaining % static_cast<UInt64>(TicksPerHour)) / static_cast<UInt64>(TicksPerMinute);
            const UInt64 secondPart = (remaining % static_cast<UInt64>(TicksPerMinute)) / static_cast<UInt64>(TicksPerSecond);
            const Int64 fractionPart = static_cast<Int64>(remaining % static_cast<UInt64>(TicksPerSecond));

            StringBuilder builder;
            if (isNegative)
            {
                builder.Append('-');
            }
            if (dayPart != 0)
            {
                builder.Append(static_cast<Int64>(dayPart));
                builder.Append('.');
            }

            AppendPadded(builder, static_cast<Int64>(hourPart), 2);
            builder.Append(':');
            AppendPadded(builder, static_cast<Int64>(minutePart), 2);
            builder.Append(':');
            AppendPadded(builder, static_cast<Int64>(secondPart), 2);

            if (fractionPart != 0)
            {
                builder.Append('.');
                AppendFraction(builder, fractionPart);
            }
            return builder.ToStringMove();
        }

        // --------------------------------------------------------------------
        // 解析："[-][d.]hh:mm:ss[.fffffff]"
        //
        //  与 .NET（InvariantCulture）逐条对齐的口径：
        //    "1"                → 1 天（单个数字按天数解释）
        //    "1:2" / "23:59"    → h:m，小时必须 < 24
        //    "1:2:3"            → h:m:s；首字段 >= 24 时改按 d:h:m 解释
        //    "1:2:3:4"          → d:h:m:s，小时必须 < 24
        //    "1.02:03[:04]"     → d.h:m[:s]，'.' 之前是天数
        //    小数最多 8 位，但有效值必须 < 10^7（第 8 位用于四舍五入到 tick）
        //    '+' 号、孤立的 '.'、越界值一律判失败
        // --------------------------------------------------------------------
        /// <summary>解析时间间隔文本（指针 + 长度，零分配）。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="length">字符数。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const char* data, SizeType length, TimeSpan& result) noexcept
        {
            if (data == nullptr)
            {
                return false;
            }

            SizeType begin = 0;
            SizeType end = length;
            while (begin < end && IsParseSpace(data[begin])) { ++begin; }
            while (end > begin && IsParseSpace(data[end - 1])) { --end; }
            if (begin == end)
            {
                return false;
            }

            bool negative = false;
            if (data[begin] == '-')
            {
                negative = true;
                ++begin;
                if (begin == end)
                {
                    return false;
                }
            }
            else if (data[begin] == '+')
            {
                // .NET 的 TimeSpan 解析不接受前导 '+'（与整数解析不同）
                return false;
            }

            // ---- 分离小数部分：最后一个 ':' 之后的 '.' 才是小数点 ----
            SizeType lastColon = InvalidIndex;
            for (SizeType i = end; i > begin; --i)
            {
                if (data[i - 1] == ':')
                {
                    lastColon = i - 1;
                    break;
                }
            }

            SizeType timeEnd = end;
            UInt64 fractionTicks = 0;
            for (SizeType i = end; i > begin && lastColon != InvalidIndex; --i)
            {
                if (data[i - 1] != '.')
                {
                    continue;
                }
                const SizeType dot = i - 1;
                if (dot < lastColon)
                {
                    break;   // '.' 在天数位置，不是小数点
                }
                const SizeType digitCount = end - dot - 1;
                if (digitCount == 0 || digitCount > 16 || dot == begin || !IsParseDigit(data[dot - 1]))
                {
                    return false;
                }
                UInt64 value = 0;
                for (SizeType k = dot + 1; k < end; ++k)
                {
                    if (!IsParseDigit(data[k]))
                    {
                        return false;
                    }
                    value = value * 10 + static_cast<UInt64>(data[k] - '0');
                    // 有效位数不能超过 7（.NET 的 "00000005" 能过、"12345678" 不能过的原因）
                    if (value >= 10000000ull)
                    {
                        return false;
                    }
                }
                if (digitCount == 7)
                {
                    fractionTicks = value;
                }
                else if (digitCount < 7)
                {
                    static constexpr UInt64 scaleTable[7] = { 1000000, 100000, 10000, 1000, 100, 10, 1 };
                    fractionTicks = value * scaleTable[digitCount - 1];
                }
                else
                {
                    // 超过 7 位：多出来的位用于四舍五入到 tick（.NET 允许 8 位、9 位这类
                    // "000000049" 的输入，只要有效值仍小于 1e7）
                    UInt64 divisor = 1;
                    for (SizeType k = 7; k < digitCount; ++k)
                    {
                        divisor *= 10ull;
                    }
                    fractionTicks = (value + divisor / 2ull) / divisor;
                }
                timeEnd = dot;
                break;
            }

            // ---- 按 ':' 切分字段 ----
            SizeType fieldStart[5] = { begin, 0, 0, 0, 0 };
            SizeType fieldEnd[5] = { 0, 0, 0, 0, 0 };
            SizeType fieldCount = 0;
            for (SizeType i = begin; i <= timeEnd; ++i)
            {
                if (i == timeEnd || data[i] == ':')
                {
                    if (fieldCount >= 4)
                    {
                        return false;   // 最多 4 段
                    }
                    if (i == fieldStart[fieldCount])
                    {
                        return false;   // 空字段："::" / "1::2" / "1:"
                    }
                    fieldEnd[fieldCount] = i;
                    ++fieldCount;
                    if (i < timeEnd)
                    {
                        fieldStart[fieldCount] = i + 1;
                    }
                }
            }
            if (fieldCount == 0)
            {
                return false;
            }

            // ---- 天数分隔符 '.'（只可能出现在第一个字段里）----
            SizeType daysSeparator = InvalidIndex;
            for (SizeType i = fieldStart[0]; i < fieldEnd[0]; ++i)
            {
                if (data[i] == '.')
                {
                    if (daysSeparator != InvalidIndex)
                    {
                        return false;
                    }
                    daysSeparator = i;
                }
            }

            UInt64 days = 0;
            UInt64 hours = 0;
            UInt64 minutes = 0;
            UInt64 seconds = 0;

            if (daysSeparator != InvalidIndex)
            {
                // d.h:m[:s]：至少要有"小时 + 分钟"两段
                if (fieldCount < 2)
                {
                    return false;
                }
                if (!ParseUnsignedField(data, fieldStart[0], daysSeparator, days)
                    || !ParseUnsignedField(data, daysSeparator + 1, fieldEnd[0], hours))
                {
                    return false;
                }
                if (fieldCount == 2)
                {
                    if (!ParseUnsignedField(data, fieldStart[1], fieldEnd[1], minutes)) { return false; }
                }
                else if (fieldCount == 3)
                {
                    if (!ParseUnsignedField(data, fieldStart[1], fieldEnd[1], minutes)
                        || !ParseUnsignedField(data, fieldStart[2], fieldEnd[2], seconds))
                    {
                        return false;
                    }
                }
                else
                {
                    return false;
                }
                if (hours >= 24 || minutes >= 60 || seconds >= 60)
                {
                    return false;
                }
            }
            else if (fieldCount == 1)
            {
                if (!ParseUnsignedField(data, fieldStart[0], fieldEnd[0], days))
                {
                    return false;
                }
            }
            else if (fieldCount == 2)
            {
                if (!ParseUnsignedField(data, fieldStart[0], fieldEnd[0], hours)
                    || !ParseUnsignedField(data, fieldStart[1], fieldEnd[1], minutes))
                {
                    return false;
                }
                if (hours >= 24 || minutes >= 60)
                {
                    return false;
                }
            }
            else if (fieldCount == 3)
            {
                UInt64 first = 0;
                UInt64 second = 0;
                UInt64 third = 0;
                if (!ParseUnsignedField(data, fieldStart[0], fieldEnd[0], first)
                    || !ParseUnsignedField(data, fieldStart[1], fieldEnd[1], second)
                    || !ParseUnsignedField(data, fieldStart[2], fieldEnd[2], third))
                {
                    return false;
                }
                if (first >= 24)
                {
                    // 兼容 .NET 的旧写法 d:hh:mm（"24:00:00" 是 24 天而不是 24 小时）
                    days = first;
                    hours = second;
                    minutes = third;
                }
                else
                {
                    hours = first;
                    minutes = second;
                    seconds = third;
                }
                if (hours >= 24 || minutes >= 60 || seconds >= 60)
                {
                    return false;
                }
            }
            else if (fieldCount == 4)
            {
                if (!ParseUnsignedField(data, fieldStart[0], fieldEnd[0], days)
                    || !ParseUnsignedField(data, fieldStart[1], fieldEnd[1], hours)
                    || !ParseUnsignedField(data, fieldStart[2], fieldEnd[2], minutes)
                    || !ParseUnsignedField(data, fieldStart[3], fieldEnd[3], seconds))
                {
                    return false;
                }
                if (hours >= 24 || minutes >= 60 || seconds >= 60)
                {
                    return false;
                }
            }
            else
            {
                return false;
            }

            // ---- 累加并检查溢出 ----
            const UInt64 limit = negative
                ? static_cast<UInt64>((std::numeric_limits<Int64>::max)()) + 1ull
                : static_cast<UInt64>((std::numeric_limits<Int64>::max)());
            UInt64 total = 0;
            if (!AddScaled(total, days, static_cast<UInt64>(TicksPerDay), limit)
                || !AddScaled(total, hours, static_cast<UInt64>(TicksPerHour), limit)
                || !AddScaled(total, minutes, static_cast<UInt64>(TicksPerMinute), limit)
                || !AddScaled(total, seconds, static_cast<UInt64>(TicksPerSecond), limit))
            {
                return false;
            }
            if (total > limit - fractionTicks)
            {
                return false;
            }
            total += fractionTicks;

            result = TimeSpan(negative ? static_cast<Int64>(0ull - total) : static_cast<Int64>(total));
            return true;
        }

        /// <summary>解析时间间隔文本（视图版，零拷贝）。</summary>
        /// <param name="text">时间间隔文本。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, TimeSpan& result) noexcept
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>解析时间间隔文本（C 字符串版）。</summary>
        /// <param name="text">时间间隔文本。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const char* text, TimeSpan& result) noexcept
        {
            return text == nullptr ? false : TryParse(text, CharTraits<char>::Length(text), result);
        }

        /// <summary>解析时间间隔文本（String 版）。</summary>
        /// <param name="text">时间间隔文本。</param>
        /// <param name="result">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, TimeSpan& result) noexcept
        {
            return TryParse(text.Data(), text.Length(), result);
        }

        /// <summary>解析时间间隔文本，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">时间间隔文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static TimeSpan Parse(StringView text)
        {
            TimeSpan result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Input string was not in a correct format."));
            }
            return result;
        }

        /// <summary>解析时间间隔文本，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">时间间隔文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static TimeSpan Parse(const char* text)
        {
            TimeSpan result;
            if (!TryParse(text, result))
            {
                ASL_THROW(Runtime::FormatException,
                          String("Input string was not in a correct format."));
            }
            return result;
        }

        /// <summary>解析时间间隔文本，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">时间间隔文本。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static TimeSpan Parse(const String& text)
        {
            return Parse(text.View());
        }

        /// <summary>
        /// 按 .NET 标准/自定义格式串输出（详见 DateTimeFormat.h）。
        /// </summary>
        /// <param name="format">
        /// 格式串："c" / "g" / "G"（标准），或 "d\\:hh\\:mm" 这类自定义模式。
        /// 空串等价于 "c"。
        /// </param>
        /// <returns>格式化后的字符串。</returns>
        [[nodiscard]] String ToString(StringView format) const
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!FormatInto(buffer, format))
            {
                Runtime::ThrowHelpers::ThrowFormat();
            }
            return String(buffer.Data(), buffer.Length());
        }

        /// <summary>把格式化结果写入调用方缓冲区；空间不足或格式串非法时返回 false。</summary>
        /// <param name="destination">目标字符视图。</param>
        /// <param name="written">输出：实际写入字符数。</param>
        /// <param name="format">格式串。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] bool TryFormat(Collections::Span<char> destination, SizeType& written,
                                     StringView format) const noexcept
        {
            DateTimeFormatDetail::FormatBuffer buffer;
            if (!FormatInto(buffer, format))
            {
                written = 0;
                return false;
            }
            return DateTimeFormatDetail::TryCopyTo(buffer, destination, written);
        }

        /// <summary>
        /// 按格式串精确解析（对应 .NET 的 <c>TimeSpan.TryParseExact</c>）。
        /// </summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串，标准（c/t/T/g/G）或自定义模式。</param>
        /// <param name="out">输出：解析结果（失败时不修改）。</param>
        /// <returns>成功时为 true。</returns>
        /// <remarks>
        /// <c>c</c> / <c>t</c> / <c>T</c> / 空串走宽松解析——.NET 的实现本身就是复用
        /// <c>TimeSpan.Parse</c>，所以这里直接委托给 <see cref="TryParse(StringView, TimeSpan&amp;)"/>，
        /// 两者的接受集天然一致（例如 <c>"05:04"</c> 也算合法，秒按 0 处理）。
        /// <c>g</c> / <c>G</c> 与自定义模式则严格按格式串逐位匹配，
        /// 细节见 DateTimeParse.h 的 <c>ParseTimeSpanGeneral</c> / <c>ParseTimeSpanCustom</c>。
        /// </remarks>
        [[nodiscard]] static bool TryParseExact(StringView text, StringView format,
                                                TimeSpan& out) noexcept
        {
            // 空格式串在 TimeSpan.TryParseExact 里是**非法**的（与 ToString 不同：
            // ToString("") 会按 "c" 输出），所以这里不委托给 TryParse
            if (format.Length() == 0)
            {
                return false;
            }
            if (format.Length() == 1)
            {
                const char token = format[0];
                if (token == 'c' || token == 't' || token == 'T')
                {
                    return TryParse(text, out);
                }
            }

            DateTimeExactParseDetail::TimeSpanParseResult parsed;
            if (!DateTimeExactParseDetail::ParseTimeSpanExact(text, format, parsed))
            {
                return false;
            }

            // 用无符号累加再与 MaxValue 比：days 最大 10675199 时不会溢出 UInt64
            const UInt64 total =
                static_cast<UInt64>(parsed.days) * static_cast<UInt64>(TicksPerDay) +
                static_cast<UInt64>(parsed.hours) * static_cast<UInt64>(TicksPerHour) +
                static_cast<UInt64>(parsed.minutes) * static_cast<UInt64>(TicksPerMinute) +
                static_cast<UInt64>(parsed.seconds) * static_cast<UInt64>(TicksPerSecond) +
                static_cast<UInt64>(parsed.fractionTicks);
            // 负值可以到 -2^63（TimeSpan.MinValue），正值只到 2^63-1
            Int64 tickCount = 0;
            if (parsed.negative)
            {
                if (total > 0x8000000000000000ull)
                {
                    return false;
                }
                tickCount = static_cast<Int64>(0ull - total);
            }
            else
            {
                if (total > 0x7FFFFFFFFFFFFFFFull)
                {
                    return false;
                }
                tickCount = static_cast<Int64>(total);
            }
            out = FromTicks(tickCount);
            return true;
        }

        /// <summary>按格式串精确解析，失败抛 <c>Runtime::FormatException</c>。</summary>
        /// <param name="text">待解析文本。</param>
        /// <param name="format">格式串。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static TimeSpan ParseExact(StringView text, StringView format)
        {
            TimeSpan value;
            if (!TryParseExact(text, format, value))
            {
                ASL_THROW(Runtime::FormatException,
                          String("String was not recognized as a valid TimeSpan."));
            }
            return value;
        }

    private:
        /// <summary>把当前值按格式串写进缓冲区。</summary>
        /// <param name="buffer">输出缓冲区。</param>
        /// <param name="format">格式串。</param>
        /// <returns>格式串合法且未溢出时为 true。</returns>
        [[nodiscard]] bool FormatInto(DateTimeFormatDetail::FormatBuffer& buffer,
                                      StringView format) const noexcept
        {
            return DateTimeFormatDetail::FormatTimeSpan(buffer, format, ticks);
        }

        /// <summary>解析时视为空白的字符（与 .NET 的 Trim 口径一致：仅 ASCII 空白）。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>是空白时为 true。</returns>
        [[nodiscard]] static constexpr bool IsParseSpace(char value) noexcept
        {
            return value == ' ' || value == '\t' || value == '\r' || value == '\n' ||
                   value == '\v' || value == '\f';
        }

        /// <summary>是否为十进制数字。</summary>
        /// <param name="value">待判断字符。</param>
        /// <returns>是数字时为 true。</returns>
        [[nodiscard]] static constexpr bool IsParseDigit(char value) noexcept
        {
            return value >= '0' && value <= '9';
        }

        /// <summary>把 [begin, end) 解析成无符号整数（空段或非数字返回 false）。</summary>
        /// <param name="data">字符起始位置。</param>
        /// <param name="begin">数字起点。</param>
        /// <param name="end">数字终点（不含）。</param>
        /// <param name="value">解析结果。</param>
        /// <returns>成功时为 true。</returns>
        [[nodiscard]] static bool ParseUnsignedField(const char* data, SizeType begin, SizeType end,
                                                    UInt64& value) noexcept
        {
            if (begin >= end)
            {
                return false;
            }
            UInt64 accumulated = 0;
            for (SizeType i = begin; i < end; ++i)
            {
                if (!IsParseDigit(data[i]))
                {
                    return false;
                }
                const UInt64 digit = static_cast<UInt64>(data[i] - '0');
                if (accumulated > (1000000000000000000ull - digit) / 10ull)
                {
                    return false;   // 单段超过 1e18 一定溢出，直接判失败
                }
                accumulated = accumulated * 10 + digit;
            }
            value = accumulated;
            return true;
        }

        /// <summary>total += value * scale，溢出（超过 limit）时返回 false。</summary>
        /// <param name="total">累加器。</param>
        /// <param name="value">数量。</param>
        /// <param name="scale">单位换算。</param>
        /// <param name="limit">上限。</param>
        /// <returns>未溢出时为 true。</returns>
        [[nodiscard]] static bool AddScaled(UInt64& total, UInt64 value, UInt64 scale,
                                            UInt64 limit) noexcept
        {
            if (value == 0)
            {
                return true;
            }
            if (value > (limit - total) / scale)
            {
                return false;
            }
            total += value * scale;
            return true;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="width">宽度（元素或像素列数）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendPadded(StringBuilder& builder, Int64 value, int width)
        {
            char buffer[24];
            int length = 0;
            do
            {
                buffer[length++] = static_cast<char>('0' + (value % 10));
                value /= 10;
            } while (value != 0);

            for (int i = length; i < width; ++i)
            {
                builder.Append('0');
            }
            while (length > 0)
            {
                builder.Append(buffer[--length]);
            }
        }

        /// <summary>小数部分按 7 位输出，去掉末尾多余的 0</summary>
        /// <param name="builder">其类型与用途由方法签名决定。</param>
        /// <param name="fractionTicks">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void AppendFraction(StringBuilder& builder, Int64 fractionTicks)
        {
            char buffer[7];
            for (int i = 6; i >= 0; --i)
            {
                buffer[i] = static_cast<char>('0' + (fractionTicks % 10));
                fractionTicks /= 10;
            }
            int length = 7;
            while (length > 0 && buffer[length - 1] == '0')
            {
                --length;
            }
            for (int i = 0; i < length; ++i)
            {
                builder.Append(buffer[i]);
            }
        }
    };
}  // namespace ASL::Time

namespace ASL
{
    // 与 System.TimeSpan 对齐：类型同时以 ASL::TimeSpan 可见
    /// <summary>别名 <c>Time::TimeSpan</c>：等价于声明中的目标类型。</summary>
    using Time::TimeSpan;
}  // namespace ASL
