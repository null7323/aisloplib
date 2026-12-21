// ============================================================================
//  ASL/Net/PortRangeFast.h
//  端口范围列表：解析 "80,443,8000-8080" 并做成员判定
// ============================================================================
#ifndef ASL_NET_PORTRANGEFAST_H
#define ASL_NET_PORTRANGEFAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Net
{
    /// <summary>端口范围列表校验与成员判定（逗号分隔，支持 a-b 区间）。</summary>
    class PortRangeFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PortRangeFast() = delete;

        /// <summary>判断端口是否落在列表任一范围内。</summary>
        /// <param name="spec">端口范围列表，例如 "80,443,8000-8080"。</param>
        /// <param name="port">待判定端口。</param>
        /// <returns>规范合法且命中返回 true；规范非法返回 false。</returns>
        [[nodiscard]] static bool Contains(StringView spec, UInt16 port) noexcept
        {
            bool valid = false;
            const bool matched = Scan(spec, port, valid);
            return matched && valid;
        }

        /// <summary>校验端口范围列表语法。</summary>
        /// <param name="spec">端口范围列表。</param>
        /// <param name="rangeCount">可选输出：范围段数量。</param>
        /// <returns>至少一段且全部合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(StringView spec,
                                          SizeType* rangeCount = nullptr) noexcept
        {
            if (spec.IsEmpty()) { return false; }
            SizeType count = 0;
            SizeType start = 0;
            while (start <= spec.Length())
            {
                SizeType end = start;
                while (end < spec.Length() && spec[end] != ',') { ++end; }
                UInt16 low = 0;
                UInt16 high = 0;
                if (!ParseRange(spec.SubString(start, end - start), low, high)) { return false; }
                ++count;
                if (end >= spec.Length()) { break; }
                start = end + 1;
            }
            if (rangeCount != nullptr) { *rangeCount = count; }
            return count != 0;
        }

        /// <summary>统计实际覆盖的端口数量（重叠区间会重复计数）。</summary>
        /// <param name="spec">端口范围列表。</param>
        /// <returns>各段长度之和；非法返回 0。</returns>
        [[nodiscard]] static SizeType CoveredCount(StringView spec) noexcept
        {
            if (!IsValid(spec)) { return 0; }
            SizeType total = 0;
            SizeType start = 0;
            while (start <= spec.Length())
            {
                SizeType end = start;
                while (end < spec.Length() && spec[end] != ',') { ++end; }
                UInt16 low = 0;
                UInt16 high = 0;
                if (ParseRange(spec.SubString(start, end - start), low, high))
                {
                    total += static_cast<SizeType>(high - low) + 1;
                }
                if (end >= spec.Length()) { break; }
                start = end + 1;
            }
            return total;
        }

        /// <summary>解析单个范围段 "a" 或 "a-b"。</summary>
        /// <param name="token">范围段（允许两侧 ASCII 空白）。</param>
        /// <param name="low">输出下界。</param>
        /// <param name="high">输出上界。</param>
        /// <returns>格式合法且 low &lt;= high 返回 true。</returns>
        [[nodiscard]] static bool ParseRange(StringView token, UInt16& low,
                                             UInt16& high) noexcept
        {
            SizeType start = 0;
            SizeType end = token.Length();
            while (start < end && (token[start] == ' ' || token[start] == '\t')) { ++start; }
            while (end > start && (token[end - 1] == ' ' || token[end - 1] == '\t')) { --end; }
            if (start == end) { return false; }
            SizeType dash = InvalidIndex;
            for (SizeType index = start; index < end; ++index)
            {
                if (token[index] != '-') { continue; }
                if (dash != InvalidIndex) { return false; }
                dash = index;
            }
            UInt16 first = 0;
            if (dash == InvalidIndex)
            {
                if (!ParsePort(token, start, end, first)) { return false; }
                low = first;
                high = first;
                return true;
            }
            SizeType leftEnd = dash;
            while (leftEnd > start && (token[leftEnd - 1] == ' ' || token[leftEnd - 1] == '\t'))
            {
                --leftEnd;
            }
            SizeType rightStart = dash + 1;
            while (rightStart < end && (token[rightStart] == ' ' || token[rightStart] == '\t'))
            {
                ++rightStart;
            }
            UInt16 second = 0;
            if (!ParsePort(token, start, leftEnd, first) ||
                !ParsePort(token, rightStart, end, second))
            {
                return false;
            }
            if (first > second) { return false; }
            low = first;
            high = second;
            return true;
        }

    private:
        /// <summary>扫描列表：命中任一范围时返回 true，并报告是否全部合法。</summary>
        /// <param name="spec">范围列表。</param>
        /// <param name="port">待查端口。</param>
        /// <param name="valid">输出：语法是否合法。</param>
        /// <returns>端口命中任一合法段返回 true。</returns>
        [[nodiscard]] static bool Scan(StringView spec, UInt16 port,
                                       bool& valid) noexcept
        {
            valid = false;
            if (spec.IsEmpty()) { return false; }
            bool matched = false;
            bool allValid = true;
            SizeType start = 0;
            while (start <= spec.Length())
            {
                SizeType end = start;
                while (end < spec.Length() && spec[end] != ',') { ++end; }
                UInt16 low = 0;
                UInt16 high = 0;
                if (!ParseRange(spec.SubString(start, end - start), low, high))
                {
                    allValid = false;
                }
                else if (port >= low && port <= high)
                {
                    matched = true;
                }
                if (end >= spec.Length()) { break; }
                start = end + 1;
            }
            valid = allValid;
            return matched;
        }

        /// <summary>解析十进制端口。</summary>
        /// <param name="text">文本。</param>
        /// <param name="start">起点。</param>
        /// <param name="end">终点（不含）。</param>
        /// <param name="port">输出端口。</param>
        /// <returns>非空纯数字且不超过 65535 返回 true。</returns>
        [[nodiscard]] static bool ParsePort(StringView text, SizeType start,
                                            SizeType end, UInt16& port) noexcept
        {
            if (start >= end) { return false; }
            UInt32 value = 0;
            for (SizeType index = start; index < end; ++index)
            {
                const char ch = text[index];
                if (ch < '0' || ch > '9') { return false; }
                value = value * 10u + static_cast<UInt32>(ch - '0');
                if (value > 65535u) { return false; }
            }
            port = static_cast<UInt16>(value);
            return true;
        }
    };
}  // namespace ASL::Net

#endif  // ASL_NET_PORTRANGEFAST_H
