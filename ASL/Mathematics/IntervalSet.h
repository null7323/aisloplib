#pragma once

// ============================================================================
//  ASL/Mathematics/IntervalSet.h
//  IntervalSet<T> —— 自动合并的半开区间集合
//
//  语义
//  --------------------------------------------------------------------------
//    * 区间一律是 [Start, End)，空区间（Start >= End）不允许；
//    * 内部始终维护「按 Start 升序 + 两两不相交且不相邻」的规范形式：
//      相交或首尾相接（前一个 End == 后一个 Start）的区间会被立刻合并；
//    * T 只需支持 &lt; / &lt;= / &gt; / &gt;= 比较；CoveredLength 额外要求
//      算术类型（支持 0 初始化与 +/-）。整数、浮点、时间刻度都能用。
//
//  典型用途：空闲时间段、内存/文件块范围、IP 段、覆盖率统计、权限掩码。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    /// <summary>半开区间集合 [Start, End)。</summary>
    /// <typeparam name="T">端点类型。</typeparam>
    template <typename T>
    class IntervalSet final
    {
    public:
        /// <summary>单个区间。</summary>
        struct Interval
        {
            /// <summary>下界（包含）。</summary>
            T Start;
            /// <summary>上界（不包含）。</summary>
            T End;
        };

    private:
        /// <summary>规范化后的区间序列。</summary>
        std::vector<Interval> items_;

        /// <summary>检查半开区间参数是否合法。</summary>
        /// <param name="start">下界。</param>
        /// <param name="end">上界。</param>
        static void RequireValid(T start, T end)
        {
            if (!(start < end))
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("start/end");
            }
        }

        static void AppendNormalized(std::vector<Interval>& output, T start, T end)
        {
            if (start >= end) { return; }
            if (!output.empty() && output.back().End >= start)
            {
                if (output.back().End < end) { output.back().End = end; }
                return;
            }
            output.push_back(Interval{start, end});
        }

    public:
        /// <summary>构造空集合。</summary>
        IntervalSet() = default;

        /// <summary>是否为空。</summary>
        /// <returns>为空时 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return items_.empty(); }

        /// <summary>规范区间个数。</summary>
        /// <returns>个数。</returns>
        [[nodiscard]] SizeType IntervalCount() const noexcept { return items_.size(); }

        /// <summary>规范区间序列（只读）。</summary>
        /// <returns>区间列表。</returns>
        [[nodiscard]] const std::vector<Interval>& Intervals() const noexcept { return items_; }

        /// <summary>清空集合。</summary>
        void Clear() noexcept { items_.clear(); }

        /// <summary>加入区间，自动合并重叠与相邻区间。</summary>
        /// <param name="start">下界（包含）。</param>
        /// <param name="end">上界（不包含）。</param>
        void Add(T start, T end)
        {
            RequireValid(start, end);
            if (items_.empty() || items_.back().End < start)
            {
                items_.push_back(Interval{start, end});
                return;
            }
            auto first = std::lower_bound(items_.begin(), items_.end(), start,
                [](const Interval& item, const T& value) { return item.End < value; });
            if (first != items_.begin() && (first - 1)->End >= start) { --first; }
            T mergedStart = start;
            T mergedEnd = end;
            auto last = first;
            while (last != items_.end() && last->Start <= mergedEnd)
            {
                if (last->Start < mergedStart) { mergedStart = last->Start; }
                if (mergedEnd < last->End) { mergedEnd = last->End; }
                ++last;
            }
            if (first == last)
            {
                items_.insert(first, Interval{mergedStart, mergedEnd});
            }
            else
            {
                *first = Interval{mergedStart, mergedEnd};
                items_.erase(first + 1, last);
            }
        }

        /// <summary>移除区间，必要时把原区间切成两段。</summary>
        /// <param name="start">下界（包含）。</param>
        /// <param name="end">上界（不包含）。</param>
        void Remove(T start, T end)
        {
            RequireValid(start, end);
            auto first = std::lower_bound(items_.begin(), items_.end(), start,
                [](const Interval& item, const T& value) { return item.End <= value; });
            auto current = first;
            while (current != items_.end() && current->Start < end)
            {
                const Interval original = *current;
                if (original.Start < start && end < original.End)
                {
                    current->End = start;
                    current = items_.insert(current + 1, Interval{end, original.End});
                    ++current;
                    continue;
                }
                if (original.Start < start)
                {
                    current->End = start;
                    ++current;
                    continue;
                }
                if (end < original.End)
                {
                    current->Start = end;
                    break;
                }
                current = items_.erase(current);
            }
        }

        /// <summary>点是否落在某个区间内。</summary>
        /// <param name="value">待查值。</param>
        /// <returns>被覆盖时 true。</returns>
        [[nodiscard]] bool Contains(T value) const
        {
            auto current = std::upper_bound(items_.begin(), items_.end(), value,
                [](const T& value, const Interval& item) { return value < item.Start; });
            if (current == items_.begin()) { return false; }
            --current;
            return value < current->End;
        }

        /// <summary>区间 [start, end) 是否被完整覆盖。</summary>
        /// <param name="start">下界。</param>
        /// <param name="end">上界。</param>
        /// <returns>完整覆盖时 true。</returns>
        [[nodiscard]] bool Contains(T start, T end) const
        {
            RequireValid(start, end);
            T cursor = start;
            for (const Interval& current : items_)
            {
                if (current.End <= cursor) { continue; }
                if (current.Start > cursor) { return false; }
                if (current.End >= end) { return true; }
                cursor = current.End;
            }
            return false;
        }

        /// <summary>是否与 [start, end) 有交集。</summary>
        /// <param name="start">下界。</param>
        /// <param name="end">上界。</param>
        /// <returns>有交集时 true。</returns>
        [[nodiscard]] bool Overlaps(T start, T end) const
        {
            RequireValid(start, end);
            for (const Interval& current : items_)
            {
                if (current.Start >= end) { return false; }
                if (current.Start < end && start < current.End) { return true; }
            }
            return false;
        }

        /// <summary>所有区间的总长度（要求 T 为算术类型）。</summary>
        /// <returns>总长度。</returns>
        [[nodiscard]] T CoveredLength() const
        {
            T total = T(0);
            for (const Interval& current : items_)
            {
                total = total + (current.End - current.Start);
            }
            return total;
        }

        /// <summary>取 [lower, upper) 内未被覆盖的部分。</summary>
        /// <param name="lower">补集下界。</param>
        /// <param name="upper">补集上界。</param>
        /// <returns>补集。</returns>
        [[nodiscard]] IntervalSet Complement(T lower, T upper) const
        {
            RequireValid(lower, upper);
            IntervalSet result;
            T cursor = lower;
            for (const Interval& current : items_)
            {
                if (current.End <= cursor) { continue; }
                if (current.Start >= upper) { break; }
                if (cursor < current.Start)
                {
                    AppendNormalized(result.items_, cursor,
                                     current.Start < upper ? current.Start : upper);
                }
                if (current.End > cursor) { cursor = current.End; }
                if (cursor >= upper) { return result; }
            }
            if (cursor < upper) { AppendNormalized(result.items_, cursor, upper); }
            return result;
        }

        /// <summary>并集。</summary>
        /// <param name="first">集合 A。</param>
        /// <param name="second">集合 B。</param>
        /// <returns>并集。</returns>
        [[nodiscard]] static IntervalSet Union(const IntervalSet& first,
                                               const IntervalSet& second)
        {
            IntervalSet result;
            result.items_.reserve(first.items_.size() + second.items_.size());
            SizeType left = 0;
            SizeType right = 0;
            while (left < first.items_.size() || right < second.items_.size())
            {
                const Interval next = right >= second.items_.size() ||
                                      (left < first.items_.size() &&
                                       first.items_[left].Start <= second.items_[right].Start)
                                          ? first.items_[left++] : second.items_[right++];
                AppendNormalized(result.items_, next.Start, next.End);
            }
            return result;
        }

        /// <summary>交集。</summary>
        /// <param name="first">集合 A。</param>
        /// <param name="second">集合 B。</param>
        /// <returns>交集。</returns>
        [[nodiscard]] static IntervalSet Intersection(const IntervalSet& first,
                                                      const IntervalSet& second)
        {
            IntervalSet result;
            result.items_.reserve((std::min)(first.items_.size(), second.items_.size()));
            SizeType left = 0;
            SizeType right = 0;
            while (left < first.items_.size() && right < second.items_.size())
            {
                const Interval& a = first.items_[left];
                const Interval& b = second.items_[right];
                const T start = a.Start > b.Start ? a.Start : b.Start;
                const T end = a.End < b.End ? a.End : b.End;
                AppendNormalized(result.items_, start, end);
                if (a.End < b.End) { ++left; }
                else { ++right; }
            }
            return result;
        }

        /// <summary>差集 first - second。</summary>
        /// <param name="first">被减集合。</param>
        /// <param name="second">要移除的集合。</param>
        /// <returns>差集。</returns>
        [[nodiscard]] static IntervalSet Difference(const IntervalSet& first,
                                                    const IntervalSet& second)
        {
            IntervalSet result;
            result.items_.reserve(first.items_.size());
            SizeType right = 0;
            for (const Interval& source : first.items_)
            {
                T cursor = source.Start;
                while (right < second.items_.size() && second.items_[right].End <= cursor)
                {
                    ++right;
                }
                SizeType probe = right;
                while (probe < second.items_.size() && second.items_[probe].Start < source.End)
                {
                    const Interval& removed = second.items_[probe];
                    if (cursor < removed.Start)
                    {
                        AppendNormalized(result.items_, cursor,
                                         removed.Start < source.End ? removed.Start : source.End);
                    }
                    if (removed.End > cursor) { cursor = removed.End; }
                    if (cursor >= source.End) { break; }
                    ++probe;
                }
                if (cursor < source.End) { AppendNormalized(result.items_, cursor, source.End); }
            }
            return result;
        }
    };
}
