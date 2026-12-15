#pragma once

// ============================================================================
//  Extension/Algorithms/MonotonicWindowClassics.h
//  滑动窗口进阶四件套：和 >= K 的最短子数组 / 绝对差 <= limit 的最长子数组 /
//  最多替换 K 次的最长重复字符子数组 / 最多翻转 K 个 0 的最长全 1 子数组
//
//  为什么放在 Extension
//  --------------------------------------------------------------------------
//  核心 `Algorithms/Monotonic.h` 提供的是**无状态原语**（窗口最值、下一个更大
//  元素）；这里放的是带题面语义的求解器，按项目约定物理分组到 Extension，
//  命名空间仍为 ASL::*。
//
//  实现要点
//  * ShortestSubarraySumAtLeastK：前缀和单调队列。注意值可为负，不能用普通
//    双指针收缩（窗口和不单调），必须靠"队列头部满足条件就弹出"求最短；
//  * LongestSubarrayAbsDiffLimit：同时维护最大值/最小值两个单调队列；
//  * LongestRepeatingCharReplacement：窗口合法条件为 len - maxFreq <= k，
//    maxFreq 只增不减（窗口滑动而非回退，均摊 O(n)）；
//  * MaxConsecutiveOnesIII：窗口内 0 的个数不超过 flips。
//
//  边界
//  --------------------------------------------------------------------------
//  无解返回 -1；空输入返回 0；k=0 时按不替换处理。
// ============================================================================

#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>滑动窗口进阶问题。</summary>
    class MonotonicWindowClassics final
    {
    public:
        /// <summary>静态工具类：禁止构造。</summary>
        MonotonicWindowClassics() = delete;

        /// <summary>和 >= target 的最短非空子数组长度（元素可负）。</summary>
        /// <param name="values">整数数组。</param>
        /// <param name="count">长度。</param>
        /// <param name="target">目标和。</param>
        /// <returns>最短长度；无解返回 -1。</returns>
        [[nodiscard]] static Int32 ShortestSubarraySumAtLeastK(const Int32* values, SizeType count,
                                                               Int64 target)
        {
            if (values == nullptr || count == 0) { return -1; }
            // 前缀和：prefix[i] = 前 i 个元素之和
            std::vector<Int64> prefix(count + 1, 0);
            for (SizeType i = 0; i < count; ++i) { prefix[i + 1] = prefix[i] + values[i]; }
            // 单调递增队列存下标；队头到 i 满足条件就弹出并更新答案
            std::vector<SizeType> queue;
            queue.reserve(count + 1);
            SizeType head = 0;
            SizeType best = count + 1;
            for (SizeType i = 0; i <= count; ++i)
            {
                while (head < queue.size() && prefix[i] - prefix[queue[head]] >= target)
                {
                    const SizeType length = i - queue[head];
                    if (length < best) { best = length; }
                    ++head;
                }
                while (queue.size() > head && prefix[queue.back()] >= prefix[i])
                {
                    queue.pop_back();
                }
                queue.push_back(i);
            }
            return (best <= count) ? static_cast<Int32>(best) : -1;
        }

        /// <summary>任意两元素差 &lt;= limit 的最长子数组长度。</summary>
        [[nodiscard]] static SizeType LongestSubarrayAbsDiffLimit(const Int32* values,
                                                                  SizeType count, Int64 limit)
        {
            if (values == nullptr || count == 0) { return 0; }
            // 单调递减队列维护最大值，单调递增队列维护最小值
            std::vector<SizeType> maximumQueue;
            std::vector<SizeType> minimumQueue;
            maximumQueue.reserve(count);
            minimumQueue.reserve(count);
            SizeType maximumHead = 0;
            SizeType minimumHead = 0;
            SizeType left = 0;
            SizeType best = 0;
            for (SizeType right = 0; right < count; ++right)
            {
                while (maximumQueue.size() > maximumHead
                       && values[maximumQueue.back()] <= values[right])
                {
                    maximumQueue.pop_back();
                }
                maximumQueue.push_back(right);
                while (minimumQueue.size() > minimumHead
                       && values[minimumQueue.back()] >= values[right])
                {
                    minimumQueue.pop_back();
                }
                minimumQueue.push_back(right);
                while (static_cast<Int64>(values[maximumQueue[maximumHead]])
                       - values[minimumQueue[minimumHead]] > limit)
                {
                    ++left;
                    if (maximumQueue[maximumHead] < left) { ++maximumHead; }
                    if (minimumQueue[minimumHead] < left) { ++minimumHead; }
                }
                const SizeType length = right - left + 1;
                if (length > best) { best = length; }
            }
            return best;
        }

        /// <summary>最多替换 k 个字符后，最长同字符子串长度。</summary>
        [[nodiscard]] static SizeType LongestRepeatingCharReplacement(StringView text, SizeType k)
        {
            if (text.Length() == 0) { return 0; }
            SizeType frequency[256] = {0};
            SizeType left = 0;
            SizeType best = 0;
            SizeType maximumFrequency = 0;
            for (SizeType right = 0; right < text.Length(); ++right)
            {
                const SizeType code = static_cast<unsigned char>(text[right]);
                ++frequency[code];
                if (frequency[code] > maximumFrequency) { maximumFrequency = frequency[code]; }
                // 窗口内需要替换的字符数 = 窗口长度 - 出现最多的字符数
                if (right - left + 1 - maximumFrequency > k)
                {
                    --frequency[static_cast<unsigned char>(text[left])];
                    ++left;
                }
                const SizeType length = right - left + 1;
                if (length > best) { best = length; }
            }
            return best;
        }

        /// <summary>最多翻转 flips 个 0 后的最长全 1 子数组长度。</summary>
        [[nodiscard]] static SizeType MaxConsecutiveOnesIII(const Int32* values, SizeType count,
                                                             SizeType flips)
        {
            if (values == nullptr || count == 0) { return 0; }
            SizeType left = 0;
            SizeType zeros = 0;
            SizeType best = 0;
            for (SizeType right = 0; right < count; ++right)
            {
                if (values[right] == 0) { ++zeros; }
                while (zeros > flips)
                {
                    if (values[left] == 0) { --zeros; }
                    ++left;
                }
                const SizeType length = right - left + 1;
                if (length > best) { best = length; }
            }
            return best;
        }
    };
}  // namespace ASL::Algorithms
