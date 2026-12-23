// ASL/Algorithms/DistanceKernels.h
// 向量距离与相似度内核
#ifndef ASL_ALGORITHMS_DISTANCEKERNELS_H
#define ASL_ALGORITHMS_DISTANCEKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
#include <cmath>
namespace ASL::Algorithms
{
    /// <summary>向量距离与相似度内核工具。</summary>
    class DistanceKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DistanceKernels() = delete;
        /// <summary>L1 距离（绝对值之和）。</summary>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>L1 距离。</returns>
        [[nodiscard]] static UInt64 L1(const Int32* left, const Int32* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 diff = static_cast<Int64>(left[i]) - right[i];
                total += static_cast<UInt64>(diff < 0 ? -diff : diff);
            }
            return total;
        }
        /// <summary>L2 距离平方。</summary>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>平方和。</returns>
        [[nodiscard]] static UInt64 L2Squared(const Int32* left, const Int32* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 total = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 diff = static_cast<Int64>(left[i]) - right[i];
                total += static_cast<UInt64>(diff * diff);
            }
            return total;
        }
        /// <summary>切比雪夫距离（最大绝对差）。</summary>
        /// <param name="left">左数组。</param>
        /// <param name="right">右数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>最大绝对差。</returns>
        [[nodiscard]] static UInt64 Chebyshev(const Int32* left, const Int32* right, SizeType count) noexcept
        {
            if (left == nullptr || right == nullptr) { return 0; }
            UInt64 best = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                const Int64 diff = static_cast<Int64>(left[i]) - right[i];
                const UInt64 magnitude = static_cast<UInt64>(diff < 0 ? -diff : diff);
                if (magnitude > best) { best = magnitude; }
            }
            return best;
        }
        /// <summary>计算余弦相似度。</summary>
        /// <param name="left">左向量。</param>
        /// <param name="right">右向量。</param>
        /// <param name="count">维度。</param>
        /// <param name="result">输出相似度。</param>
        /// <returns>非空且范数非零返回 true。</returns>
        [[nodiscard]] static bool Cosine(const double* left, const double* right, SizeType count,
                                         double& result) noexcept
        {
            if (left == nullptr || right == nullptr || count == 0) { return false; }
            double dot = 0.0, leftNorm = 0.0, rightNorm = 0.0;
            for (SizeType i = 0; i < count; ++i)
            {
                dot += left[i] * right[i];
                leftNorm += left[i] * left[i];
                rightNorm += right[i] * right[i];
            }
            if (leftNorm <= 0.0 || rightNorm <= 0.0) { return false; }
            result = dot / (sqrt(leftNorm) * sqrt(rightNorm));
            return true;
        }
        /// <summary>计算字节位集 Jaccard 相似度。</summary>
        /// <param name="left">左字节数组。</param>
        /// <param name="right">右字节数组。</param>
        /// <param name="length">字节数。</param>
        /// <returns>交并比；并集为空返回 1.0。</returns>
        [[nodiscard]] static double JaccardBytes(const UInt8* left, const UInt8* right,
                                                  SizeType length) noexcept
        {
            SizeType intersection = 0, unionCount = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const UInt8 a = left[i], b = right[i];
                UInt8 x = static_cast<UInt8>(a & b);
                while (x != 0) { ++intersection; x = static_cast<UInt8>(x & static_cast<UInt8>(x - 1)); }
                x = static_cast<UInt8>(a | b);
                while (x != 0) { ++unionCount; x = static_cast<UInt8>(x & static_cast<UInt8>(x - 1)); }
            }
            return unionCount == 0 ? 1.0 : static_cast<double>(intersection) / static_cast<double>(unionCount);
        }
    };
}
#endif  // ASL_ALGORITHMS_DISTANCEKERNELS_H
