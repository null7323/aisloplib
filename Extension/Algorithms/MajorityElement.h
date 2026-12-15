#pragma once

// ============================================================================
//  Extension/Algorithms/MajorityElement.h
//  多数元素：出现次数统计、严格过半元素、出现超过三分之一的两个元素
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `Algorithms/Frequency.h` 一类的接口需要先建哈希表，而「出现次数严格超过
//  n/2 或 n/3 的元素」有 Boyer–Moore 投票法的线性时间常数空间解法。投票法
//  只给出候选，必须再扫一遍验证，否则候选可能并不达标；这一步常被漏掉，
//  于是同一份输入在不同实现上给出不同结论。本文件把「候选 + 复核」写死，
//  并明确「超过」是严格大于，不是大于等于。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * `FindMajority` 要求出现次数 **严格大于** `count / 2`；
//  * `FindMajorityThird` 要求出现次数 **严格大于** `count / 3`，最多两个，
//    结果按数值升序写入 `values[0..返回个数)`；返回 0 表示没有；
//  * 输入为空、指针为空（`count > 0`）或输出指针为空时，函数返回失败值，
//    不写入任何输出；
//  * `CountOccurrences` 对空输入返回 0。
//
//  溢出约定
//  --------------------------------------------------------------------------
//  计数累加使用 `SizeType`，`count` 本身已是可表示的最大规模，不会溢出。
//
//  复杂度
//  --------------------------------------------------------------------------
//  全部接口时间 O(n)，额外空间 O(1)。
// ============================================================================

#include "../../ASL/Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>多数元素（投票法）求解器。</summary>
    class MajorityElement final
    {
    public:
        /// <summary>统计某个值在数组中的出现次数。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">要统计的值。</param>
        /// <returns>出现次数；空输入返回 0。</returns>
        [[nodiscard]] static SizeType CountOccurrences(const Int64* data, SizeType count,
                                                       Int64 value) noexcept
        {
            if (data == nullptr)
            {
                return 0;
            }
            SizeType total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (data[i] == value)
                {
                    ++total;
                }
            }
            return total;
        }

        /// <summary>查找出现次数严格超过一半的元素。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="value">输出多数元素；失败时保持不变。</param>
        /// <returns>存在严格过半元素返回 true。</returns>
        [[nodiscard]] static bool FindMajority(const Int64* data, SizeType count,
                                               Int64& value) noexcept
        {
            if (data == nullptr || count == 0)
            {
                return false;
            }

            // Boyer–Moore：成对抵消后剩下的只可能是多数元素的候选。
            Int64 candidate = data[0];
            SizeType balance = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (balance == 0)
                {
                    candidate = data[i];
                    balance = 1;
                }
                else if (data[i] == candidate)
                {
                    ++balance;
                }
                else
                {
                    --balance;
                }
            }

            // 候选未必真的过半，必须复核。
            if (CountOccurrences(data, count, candidate) <= count / 2)
            {
                return false;
            }
            value = candidate;
            return true;
        }

        /// <summary>查找所有出现次数严格超过三分之一的元素。</summary>
        /// <param name="data">元素数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="values">输出缓冲区，至少容纳 2 个元素；按升序写入。</param>
        /// <returns>写入的元素个数（0..2）；失败返回 0。</returns>
        [[nodiscard]] static UInt32 FindMajorityThird(const Int64* data, SizeType count,
                                                      Int64* values) noexcept
        {
            if (data == nullptr || count == 0 || values == nullptr)
            {
                return 0;
            }

            // 双候选投票：两个计数器各自抵消，剩下的候选至多两个。
            Int64 first = data[0];
            Int64 second = data[0];
            SizeType firstCount = 0;
            SizeType secondCount = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 current = data[i];
                if (firstCount > 0 && current == first)
                {
                    ++firstCount;
                }
                else if (secondCount > 0 && current == second)
                {
                    ++secondCount;
                }
                else if (firstCount == 0)
                {
                    first = current;
                    firstCount = 1;
                }
                else if (secondCount == 0)
                {
                    second = current;
                    secondCount = 1;
                }
                else
                {
                    --firstCount;
                    --secondCount;
                }
            }

            // 两个候选都要复核，且严格大于 count / 3。
            Int64 found[2] = {};
            UInt32 total = 0;
            const SizeType threshold = count / 3;
            if (CountOccurrences(data, count, first) > threshold)
            {
                found[total++] = first;
            }
            if (second != first && CountOccurrences(data, count, second) > threshold)
            {
                found[total++] = second;
            }
            if (total == 2 && found[0] > found[1])
            {
                const Int64 swap = found[0];
                found[0] = found[1];
                found[1] = swap;
            }
            for (UInt32 i = 0; i < total; ++i)
            {
                values[i] = found[i];
            }
            return total;
        }
    };
}  // namespace ASL::Algorithms
