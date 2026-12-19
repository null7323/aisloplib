// ============================================================================
//  ASL/Algorithms/PrefixSumFast.h
//  前缀和快速路径：含/不含原位计算 + O(1) 区间求和
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  前缀和把多次区间求和从 O(长度) 降为一次减法，广泛用于统计、积分图像
//  与分桶查询。本文件提供包含式（out[i] 为前 i+1 项和）与排除式
//  （out[0]=0、out[i+1] 为前 i+1 项和）单遍线性计算、原位版本及区间和
//  查询，模板对 32/64 位有符号与无符号整数同样适用。
// ============================================================================
#ifndef ASL_ALGORITHMS_PREFIXSUMFAST_H
#define ASL_ALGORITHMS_PREFIXSUMFAST_H

#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>连续数组前缀和计算工具。</summary>
    class PrefixSumFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PrefixSumFast() = delete;

        /// <summary>计算包含式前缀和（out[i] = sum(in[0..i])）。</summary>
        /// <typeparam name="T">整数类型。</typeparam>
        /// <param name="input">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，至少容纳 count 个元素（可与 input 相同）。</param>
        template <typename T>
        static void Inclusive(const T* input, SizeType count, T* output) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0) { return; }
            T running = T(0);
            for (SizeType i = 0; i < count; ++i)
            {
                running += input[i];
                output[i] = running;
            }
        }

        /// <summary>计算排除式前缀和（out[0]=0，out[i+1] 为前 i+1 项和）。</summary>
        /// <typeparam name="T">整数类型。</typeparam>
        /// <param name="input">输入数组。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="output">输出数组，至少容纳 count+1 个元素（不可与 input 同址）。</param>
        template <typename T>
        static void Exclusive(const T* input, SizeType count, T* output) noexcept
        {
            if (output == nullptr) { return; }
            T running = T(0);
            output[0] = running;
            if (input == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i)
            {
                running += input[i];
                output[i + 1] = running;
            }
        }

        /// <summary>原地把数组变为包含式前缀和。</summary>
        /// <typeparam name="T">整数类型。</typeparam>
        /// <param name="data">待变换数组（就地修改）。</param>
        /// <param name="count">元素个数。</param>
        template <typename T>
        static void InclusiveInPlace(T* data, SizeType count) noexcept
        {
            if (data == nullptr || count < 2) { return; }
            for (SizeType i = 1; i < count; ++i)
            {
                data[i] += data[i - 1];
            }
        }

        /// <summary>用排除式前缀和查询半开区间 [begin, end) 的元素和。</summary>
        /// <typeparam name="T">整数类型。</typeparam>
        /// <param name="exclusivePrefix">长度为 count+1 的排除式前缀和数组。</param>
        /// <param name="begin">区间起点（含），须不大于 end。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <returns>区间元素之和；benign 顺序下等于 prefix[end] - prefix[begin]。</returns>
        template <typename T>
        [[nodiscard]] static T RangeSum(const T* exclusivePrefix,
                                         SizeType begin, SizeType end) noexcept
        {
            if (exclusivePrefix == nullptr || end <= begin) { return T(0); }
            return exclusivePrefix[end] - exclusivePrefix[begin];
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_PREFIXSUMFAST_H
