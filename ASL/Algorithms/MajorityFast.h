// ============================================================================
//  ASL/Algorithms/MajorityFast.h
//  多数元素查找：Boyer-Moore 投票 + 二次确认，严格超过一半才返回
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  投票、日志去重与共识统计常需判断某值是否占严格多数。用哈希表计数会
//  引入分配与哈希开销；Boyer-Moore 投票只需一次线性扫描与 O(1) 空间找出
//  候选，再用第二次扫描确认其出现次数确实大于 n/2，避免无多数时误报。
// ============================================================================
#ifndef ASL_ALGORITHMS_MAJORITYFAST_H
#define ASL_ALGORITHMS_MAJORITYFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>Boyer-Moore 多数元素候选与确认工具。</summary>
    class MajorityFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MajorityFast() = delete;

        /// <summary>通过投票得到多数候选（不保证真的过半）。</summary>
        /// <typeparam name="T">支持相等比较与默认构造的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="candidate">非空时写入候选值。</param>
        /// <returns>序列非空返回 true；空指针或空序列返回 false。</returns>
        template <typename T>
        [[nodiscard]] static bool Candidate(const T* data, SizeType count,
                                              T& candidate)
        {
            if (data == nullptr || count == 0) { return false; }
            T current = data[0];
            SizeType balance = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (balance == 0)
                {
                    current = data[i];
                    balance = 1;
                }
                else if (data[i] == current) { ++balance; }
                else { --balance; }
            }
            candidate = current;
            return true;
        }

        /// <summary>统计指定值在序列中出现次数。</summary>
        /// <typeparam name="T">支持相等比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">待统计值。</param>
        /// <returns>出现次数；空指针返回 0。</returns>
        template <typename T>
        [[nodiscard]] static SizeType Count(const T* data, SizeType count,
                                              const T& value) noexcept
        {
            if (data == nullptr) { return 0; }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] == value) { ++total; }
            }
            return total;
        }

        /// <summary>判断指定值是否严格超过元素总数的一半。</summary>
        /// <typeparam name="T">支持相等比较的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">待判断值。</param>
        /// <returns>出现次数大于 count/2 返回 true。</returns>
        template <typename T>
        [[nodiscard]] static bool IsMajority(const T* data, SizeType count,
                                               const T& value) noexcept
        {
            if (count == 0) { return false; }
            return Count(data, count, value) * 2 > count;
        }

        /// <summary>查找严格多数元素并返回其出现次数。</summary>
        /// <typeparam name="T">支持相等比较与默认构造的类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="result">找到时写入多数元素。</param>
        /// <param name="frequency">找到时写入出现次数。</param>
        /// <returns>存在严格多数返回 true；否则返回 false 且输出不变。</returns>
        template <typename T>
        [[nodiscard]] static bool Find(const T* data, SizeType count,
                                         T& result, SizeType& frequency)
        {
            if (data == nullptr || count == 0) { return false; }
            T candidate{};
            if (!Candidate(data, count, candidate)) { return false; }
            const SizeType occurrences = Count(data, count, candidate);
            if (occurrences * 2 <= count) { return false; }
            result = candidate;
            frequency = occurrences;
            return true;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_MAJORITYFAST_H
