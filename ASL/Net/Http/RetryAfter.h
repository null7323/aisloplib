#pragma once

// ============================================================================
//  ASL/Net/Http/RetryAfter.h
//  RFC 9110 §10.2.3 Retry-After 头部解析
//
//  为什么需要
//  --------------------------------------------------------------------------
//    RetryPolicy / CircuitBreaker 决定「要不要重试、退避多久」，但服务端已经
//    在 429 / 503 的 Retry-After 里明确告诉客户端该等多久。忽略它要么过早
//    重试继续被限流，要么一律固定退避浪费时间。本模块把头部值规整成
//    「相对当前时刻的毫秒数」，可以直接喂给 RetryPolicy 的 InitialDelayMs。
//
//  支持的三种 HTTP-date（RFC 9110 §5.6.7）
//  --------------------------------------------------------------------------
//    IMF-fixdate   Sun, 06 Nov 1994 08:49:37 GMT     （首选格式）
//    RFC 850       Sunday, 06-Nov-94 08:49:37 GMT   （历史格式）
//    asctime       Sun Nov  6 08:49:37 1994         （历史格式）
//
//  语义约定
//  --------------------------------------------------------------------------
//    * delta-seconds 只接受非负十进制整数（不允许 +/-、小数、空白夹杂）；
//    * HTTP-date 一律按 GMT/UTC 解释；两位年份 50..99 → 19xx，00..49 → 20xx；
//    * 星期名只做格式容错（不校验与日期是否吻合），月名取前三个字母；
//    * 已经过期的日期返回 0 毫秒，不会给出负延迟；
//    * HTTP-date 的解析委托同目录的 HttpDate.h（Retry-After / If-Modified-Since /
//      Expires / Date 共用一套规则），本头只处理 delta-seconds 与延迟换算；
//    * 所有解析失败路径返回 false，不抛异常；Parse 版本抛 ArgumentException。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../String.h"
#include "../../Time/DateOnly.h"
#include "../../Time/DateTime.h"
#include "../../Time/TimeSpan.h"
#include "HttpDate.h"

#include <limits>
#include <string>

namespace ASL::Net::Http
{
    /// <summary>解析后的 Retry-After 值。</summary>
    struct HttpRetryAfter
    {
        /// <summary>true 表示 delta-seconds，false 表示 HTTP-date。</summary>
        bool IsDeltaSeconds = false;
        /// <summary>delta-seconds 模式下的秒数。</summary>
        UInt64 DeltaSeconds = 0;
        /// <summary>HTTP-date 模式下的绝对时刻（Unix 秒，UTC）。</summary>
        Int64 AtUnixSeconds = 0;

        /// <summary>相对给定时刻还需要等待的毫秒数。</summary>
        /// <param name="nowUtc">当前 UTC 时刻（delta-seconds 模式下被忽略）。</param>
        /// <returns>非负毫秒数；溢出时钳到 Int64 上限。</returns>
        [[nodiscard]] UInt64 DelayMs(const Time::DateTime& nowUtc) const noexcept
        {
            constexpr UInt64 cap = static_cast<UInt64>(std::numeric_limits<Int64>::max());
            UInt64 seconds = 0;
            if (IsDeltaSeconds)
            {
                seconds = DeltaSeconds;
            }
            else
            {
                const Int64 remaining = AtUnixSeconds - nowUtc.ToUnixTimeSeconds();
                seconds = remaining <= 0 ? 0u : static_cast<UInt64>(remaining);
            }
            return seconds > cap / 1000u ? cap : seconds * 1000u;
        }

        /// <summary>相对给定时刻还需要等待的时间跨度。</summary>
        /// <param name="nowUtc">当前 UTC 时刻。</param>
        /// <returns>非负 TimeSpan。</returns>
        [[nodiscard]] Time::TimeSpan Delay(const Time::DateTime& nowUtc) const noexcept
        {
            const UInt64 milliseconds = DelayMs(nowUtc);
            constexpr UInt64 cap = static_cast<UInt64>(std::numeric_limits<Int64>::max());
            return Time::TimeSpan::FromMilliseconds(
                static_cast<Int64>(milliseconds > cap ? cap : milliseconds));
        }
    };

    /// <summary>Retry-After 头部解析器。</summary>
    class HttpRetryAfterParser final
    {
    private:
        /// <summary>字符是否为空白。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是空白时 true。</returns>
        [[nodiscard]] static bool IsSpace(char c) noexcept
        {
            return c == ' ' || c == '\t' || c == '\r' || c == '\n';
        }

        /// <summary>字符是否为数字。</summary>
        /// <param name="c">字符。</param>
        /// <returns>是数字时 true。</returns>
        [[nodiscard]] static bool IsDigit(char c) noexcept
        {
            return c >= '0' && c <= '9';
        }

        /// <summary>去掉首尾空白，返回字节串视图（指针 + 长度）。</summary>
        /// <param name="data">输入字节串。</param>
        /// <param name="length">输入长度。</param>
        /// <param name="start">输出起点。</param>
        /// <param name="end">输出终点（开区间）。</param>
        static void Trim(const char* data, SizeType length, SizeType& start,
                         SizeType& end) noexcept
        {
            start = 0;
            end = length;
            while (start < end && IsSpace(data[start])) { ++start; }
            while (end > start && IsSpace(data[end - 1])) { --end; }
        }

        /// <summary>解析无符号十进制整数（不含符号、不含空白）。</summary>
        /// <param name="token">数字串。</param>
        /// <param name="value">输出值。</param>
        /// <param name="limit">允许的最大值位数约束。</param>
        /// <returns>全部为数字且未溢出时 true。</returns>
        [[nodiscard]] static bool ParseUnsigned(const std::string& token, UInt64& value,
                                                UInt64 limit) noexcept
        {
            if (token.empty()) { return false; }
            UInt64 result = 0;
            for (const char c : token)
            {
                if (!IsDigit(c)) { return false; }
                const UInt64 digit = static_cast<UInt64>(c - '0');
                if (result > (limit - digit) / 10u) { return false; }
                result = result * 10u + digit;
            }
            value = result;
            return true;
        }

        /// <summary>核心解析（字节层面，不分配 String）。</summary>
        /// <param name="data">输入字节串。</param>
        /// <param name="length">输入长度。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool ParseBytes(const char* data, SizeType length,
                                            HttpRetryAfter& result)
        {
            result = HttpRetryAfter();
            if (data == nullptr || length == 0) { return false; }
            SizeType start = 0;
            SizeType end = 0;
            Trim(data, length, start, end);
            if (start == end) { return false; }

            bool allDigits = true;
            for (SizeType i = start; i < end; ++i)
            {
                if (!IsDigit(data[i])) { allDigits = false; break; }
            }
            if (allDigits)
            {
                const std::string token(data + start, end - start);
                UInt64 seconds = 0;
                if (!ParseUnsigned(token, seconds,
                                   static_cast<UInt64>(std::numeric_limits<Int64>::max()) / 1000u))
                {
                    return false;
                }
                result.IsDeltaSeconds = true;
                result.DeltaSeconds = seconds;
                return true;
            }

            Int64 at = 0;
            const String candidate(data + start, end - start);
            if (!HttpDate::TryParseUnixSeconds(candidate, at)) { return false; }
            result.IsDeltaSeconds = false;
            result.AtUnixSeconds = at;
            return true;
        }

    public:
        /// <summary>解析字符串视图。</summary>
        /// <param name="text">头部值。</param>
        /// <param name="result">输出结果（失败时不修改语义，重置为空值）。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryParse(StringView text, HttpRetryAfter& result)
        {
            return ParseBytes(text.Data(), text.Length(), result);
        }

        /// <summary>解析 String。</summary>
        /// <param name="text">头部值。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>解析成功时 true。</returns>
        [[nodiscard]] static bool TryParse(const String& text, HttpRetryAfter& result)
        {
            return ParseBytes(text.Data(), text.Length(), result);
        }

        /// <summary>解析字符串视图，失败抛 ArgumentException。</summary>
        /// <param name="text">头部值。</param>
        /// <returns>解析结果。</returns>
        [[nodiscard]] static HttpRetryAfter Parse(StringView text)
        {
            HttpRetryAfter result;
            if (!TryParse(text, result))
            {
                Runtime::ThrowHelpers::ThrowArgument("invalid Retry-After header value", "text");
            }
            return result;
        }
    };
}
