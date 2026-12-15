#pragma once

// ============================================================================
//  Extension/Algorithms/HashPrefixClassics.h
//  哈希与前缀和四件套：两数之和 / 和为K的子数组 / 最长均衡子串 / 四数相加
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  前缀和 + 哈希表把"子数组求和"从 O(n²) 降到 O(n)，是处理区间统计的标准
//  套路；四数相加用"空间换时间"把 O(n⁴) 降到 O(n²)。这些在报表聚合、
//  风控指标计算中直接可用。
//
//  实现要点
//  * TwoSumIndices：边扫边查补数；
//  * CountSubarraysWithSum：前缀和频次表，查 sum-k 出现次数；
//  * LongestBalancedSubstring：把 0 当 -1，找相同前缀和的最远下标；
//  * CountFourSumZero：两两求和频次表，再查相反数。
//
//  边界
//  --------------------------------------------------------------------------
//  前缀和用 Int64 防溢出；子数组计数用 Int64。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <unordered_map>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>哈希与前缀和算法。</summary>
    class HashPrefixClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        HashPrefixClassics() = delete;

        /// <summary>两数之和：返回 (小下标*100 + 大下标)，无解返回 -1。</summary>
        [[nodiscard]] static Int32 TwoSumIndices(const Int32* values, SizeType count, Int32 target)
        {
            if (values == nullptr || count < 2) { return -1; }
            std::unordered_map<Int32, SizeType> seen;
            seen.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 complement = static_cast<Int64>(target) - values[i];
                if (complement < -2147483648ll || complement > 2147483647ll) { continue; }
                const auto found = seen.find(static_cast<Int32>(complement));
                if (found != seen.end())
                {
                    return static_cast<Int32>(found->second * 100 + i);
                }
                if (seen.find(values[i]) == seen.end()) { seen[values[i]] = i; }
            }
            return -1;
        }

        /// <summary>和为 target 的连续子数组个数。</summary>
        [[nodiscard]] static Int64 CountSubarraysWithSum(const Int32* values, SizeType count,
                                                         Int32 target)
        {
            if (values == nullptr || count == 0) { return 0; }
            std::unordered_map<Int64, Int64> frequency;
            frequency.reserve(count + 1);
            frequency[0] = 1;
            Int64 prefix = 0;
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                prefix += values[i];   // Int64 累加，避免 Int32 溢出
                const auto found = frequency.find(prefix - target);
                if (found != frequency.end()) { total += found->second; }
                ++frequency[prefix];
            }
            return total;
        }

        /// <summary>最长均衡子串长度（0 与 1 数量相等）。</summary>
        [[nodiscard]] static SizeType LongestBalancedSubstring(StringView text)
        {
            std::unordered_map<Int64, Int64> firstSeen;
            firstSeen.reserve(text.Length() * 2 + 1);
            firstSeen[0] = -1;
            Int64 prefix = 0;
            SizeType best = 0;
            for (SizeType i = 0; i < text.Length(); ++i)
            {
                prefix += (text[i] == '1') ? 1 : -1;
                const auto found = firstSeen.find(prefix);
                if (found == firstSeen.end())
                {
                    firstSeen[prefix] = static_cast<Int64>(i);
                }
                else
                {
                    const SizeType length = i - static_cast<SizeType>(found->second);
                    if (length > best) { best = length; }
                }
            }
            return best;
        }

        /// <summary>四数相加为 0 的组合数。</summary>
        [[nodiscard]] static Int64 CountFourSumZero(const Int32* first, const Int32* second,
                                                    const Int32* third, const Int32* fourth,
                                                    SizeType count)
        {
            if (first == nullptr || second == nullptr || third == nullptr || fourth == nullptr
                || count == 0)
            {
                return 0;
            }
            std::unordered_map<Int64, Int64> sums;
            sums.reserve(count * count * 2 + 1);
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = 0; j < count; ++j)
                {
                    ++sums[static_cast<Int64>(first[i]) + second[j]];
                }
            }
            Int64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = 0; j < count; ++j)
                {
                    const Int64 key = -(static_cast<Int64>(third[i]) + fourth[j]);
                    const auto found = sums.find(key);
                    if (found != sums.end()) { total += found->second; }
                }
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms
