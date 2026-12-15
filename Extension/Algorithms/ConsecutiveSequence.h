#pragma once

// ============================================================================
//  Extension/Algorithms/ConsecutiveSequence.h
//  最长连续序列：哈希集合 O(n) 求无序数组中的最长连续整数段
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  排序后再扫描是 O(n log n)，但用哈希集合只从"段起点"（n-1 不在集合中）
//  开始扩展，每个元素最多访问两次，达到 O(n)。这是哈希集合应用的经典例子。
//
//  实现要点
//  * 先把所有值放进集合（去重）；
//  * 对每个 n，仅当 n-1 不在集合中时作为起点向右扩展；
//  * 取最大段长。
//
//  边界
//  --------------------------------------------------------------------------
//  空输入返回 0；重复元素只算一次。
// ============================================================================

#include "../../ASL/Core/Types.h"

#include <unordered_set>

namespace ASL::Algorithms
{
    /// <summary>最长连续序列。</summary>
    class ConsecutiveSequence final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        ConsecutiveSequence() = delete;

        /// <summary>求最长连续整数段长度。</summary>
        /// <param name="values">整数数组。</param>
        /// <param name="count">元素数。</param>
        /// <returns>长度。</returns>
        [[nodiscard]] static SizeType Longest(const Int32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0) { return 0; }
            std::unordered_set<Int32> numbers;
            numbers.reserve(count);
            for (SizeType i = 0; i < count; ++i) { numbers.insert(values[i]); }
            SizeType best = 0;
            for (const Int32 value : numbers)
            {
                if (numbers.count(static_cast<Int32>(value - 1)) != 0) { continue; }
                Int64 current = value;
                SizeType length = 0;
                while (numbers.count(static_cast<Int32>(current)) != 0)
                {
                    ++length;
                    ++current;
                }
                if (length > best) { best = length; }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms
