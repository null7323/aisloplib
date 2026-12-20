// ============================================================================
//  ASL/Algorithms/KadaneFast.h
//  最大/最小连续子段和快速路径：单遍状态更新并记录区间端点
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  股票收益、信号能量与性能采样常求连续区间的最大或最小累积和。分治
//  实现常数较大；本文件使用 Kadane 状态机：每个位置比较"接续前段"与
//  "从当前重新开始"，同时维护最优区间起止，时间 O(n)、空间 O(1)，并
//  正确处理全负数与空输入边界。
// ============================================================================
#ifndef ASL_ALGORITHMS_KADANEFAST_H
#define ASL_ALGORITHMS_KADANEFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>最大与最小连续子段和计算工具。</summary>
    class KadaneFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        KadaneFast() = delete;

        /// <summary>计算最大连续子段和。</summary>
        /// <typeparam name="T">支持加法与大于比较的有符号数值类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大子段和；空序列或空指针返回 T{}。</returns>
        template <typename T>
        [[nodiscard]] static T MaxSum(const T* data, SizeType count)
        {
            if (data == nullptr || count == 0) { return T{}; }
            T current = data[0];
            T best = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (current + data[i] > data[i]) { current = current + data[i]; }
                else { current = data[i]; }
                if (current > best) { best = current; }
            }
            return best;
        }

        /// <summary>计算最大连续子段和并输出区间 [begin, end)。</summary>
        /// <typeparam name="T">支持加法与大于比较的有符号数值类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="begin">成功时写入起始下标。</param>
        /// <param name="end">成功时写入结束下标（不含）。</param>
        /// <returns>最大子段和；空序列返回 T{} 且区间为 [0,0)。</returns>
        template <typename T>
        [[nodiscard]] static T MaxRange(const T* data, SizeType count,
                                          SizeType& begin, SizeType& end)
        {
            begin = 0;
            end = 0;
            if (data == nullptr || count == 0) { return T{}; }
            T current = data[0];
            T best = data[0];
            SizeType currentBegin = 0;
            SizeType bestBegin = 0;
            SizeType bestEnd = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (current + data[i] > data[i])
                {
                    current = current + data[i];
                }
                else
                {
                    current = data[i];
                    currentBegin = i;
                }
                if (current > best)
                {
                    best = current;
                    bestBegin = currentBegin;
                    bestEnd = i + 1;
                }
            }
            begin = bestBegin;
            end = bestEnd;
            return best;
        }

        /// <summary>计算最小连续子段和。</summary>
        /// <typeparam name="T">支持加法与小于比较的有符号数值类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最小子段和；空序列或空指针返回 T{}。</returns>
        template <typename T>
        [[nodiscard]] static T MinSum(const T* data, SizeType count)
        {
            if (data == nullptr || count == 0) { return T{}; }
            T current = data[0];
            T best = data[0];
            for (SizeType i = 1; i < count; ++i)
            {
                if (current + data[i] < data[i]) { current = current + data[i]; }
                else { current = data[i]; }
                if (current < best) { best = current; }
            }
            return best;
        }

        /// <summary>计算最小连续子段和并输出区间 [begin, end)。</summary>
        /// <typeparam name="T">支持加法与小于比较的有符号数值类型。</typeparam>
        /// <param name="data">序列首地址。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="begin">成功时写入起始下标。</param>
        /// <param name="end">成功时写入结束下标（不含）。</param>
        /// <returns>最小子段和；空序列返回 T{} 且区间为 [0,0)。</returns>
        template <typename T>
        [[nodiscard]] static T MinRange(const T* data, SizeType count,
                                          SizeType& begin, SizeType& end)
        {
            begin = 0;
            end = 0;
            if (data == nullptr || count == 0) { return T{}; }
            T current = data[0];
            T best = data[0];
            SizeType currentBegin = 0;
            SizeType bestBegin = 0;
            SizeType bestEnd = 1;
            for (SizeType i = 1; i < count; ++i)
            {
                if (current + data[i] < data[i])
                {
                    current = current + data[i];
                }
                else
                {
                    current = data[i];
                    currentBegin = i;
                }
                if (current < best)
                {
                    best = current;
                    bestBegin = currentBegin;
                    bestEnd = i + 1;
                }
            }
            begin = bestBegin;
            end = bestEnd;
            return best;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_KADANEFAST_H
