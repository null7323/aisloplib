// ============================================================================
//  ASL/Algorithms/HistogramFast.h
//  256 桶字节直方图快速路径：单遍统计、前缀累计、众数与区间计数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  字节分布分析、编码检测与压缩基线都需要对任意缓冲区做 256 值直方图。
//  通用哈希表计数会产生大量散列与分配；本文件直接使用调用方提供的 256
//  项计数数组，单遍累加后给出累计前缀、众数、区间 [lo,hi] 计数、不同值
//  个数与香农熵，适合对热路径文本/二进制快速摸底。
// ============================================================================
#ifndef ASL_ALGORITHMS_HISTOGRAMFAST_H
#define ASL_ALGORITHMS_HISTOGRAMFAST_H

#include "../Core/Types.h"
#include "../String.h"

#include <cmath>

namespace ASL::Algorithms
{
    /// <summary>256 桶字节直方图统计工具。</summary>
    class HistogramFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HistogramFast() = delete;

        /// <summary>统计字节数组出现次数，覆盖写入 256 项计数。</summary>
        /// <param name="data">字节数组首指针（可为空，此时 count 须为 0）。</param>
        /// <param name="count">字节数。</param>
        /// <param name="histogram">调用方提供的 256 项计数数组。</param>
        static void Build(const UInt8* data, SizeType count,
                           SizeType* histogram) noexcept
        {
            if (histogram == nullptr) { return; }
            for (SizeType i = 0; i < 256; ++i) { histogram[i] = 0; }
            if (data == nullptr) { return; }
            for (SizeType i = 0; i < count; ++i) { ++histogram[data[i]]; }
        }

        /// <summary>统计字符串字节的出现次数。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="histogram">调用方提供的 256 项计数数组。</param>
        static void Build(StringView text, SizeType* histogram) noexcept
        {
            Build(reinterpret_cast<const UInt8*>(text.Data()), text.Length(), histogram);
        }

        /// <summary>计算包含式前缀和：prefix[i] 为字节 0..i 的总数。</summary>
        /// <param name="histogram">256 项计数数组。</param>
        /// <param name="prefix">256 项前缀输出数组。</param>
        static void Prefix(const SizeType* histogram, SizeType* prefix) noexcept
        {
            if (histogram == nullptr || prefix == nullptr) { return; }
            SizeType running = 0;
            for (SizeType i = 0; i < 256; ++i)
            {
                running += histogram[i];
                prefix[i] = running;
            }
        }

        /// <summary>求出现次数最多的字节（并列取较小值）。</summary>
        /// <param name="histogram">256 项计数数组。</param>
        /// <param name="outCount">可选：写入该字节的出现次数。</param>
        /// <returns>众数字节；所有计数为 0 时返回 0。</returns>
        [[nodiscard]] static UInt8 Mode(const SizeType* histogram,
                                         SizeType* outCount = nullptr) noexcept
        {
            UInt8 mode = 0;
            SizeType best = 0;
            if (histogram != nullptr)
            {
                for (SizeType i = 0; i < 256; ++i)
                {
                    if (histogram[i] > best)
                    {
                        best = histogram[i];
                        mode = static_cast<UInt8>(i);
                    }
                }
            }
            if (outCount != nullptr) { *outCount = best; }
            return mode;
        }

        /// <summary>统计值落在闭区间 [low, high] 的字节数，使用前缀数组 O(1) 查询。</summary>
        /// <param name="prefix">Prefix 产生的 256 项前缀数组。</param>
        /// <param name="low">下界字节（含）。</param>
        /// <param name="high">上界字节（含）。</param>
        /// <returns>区间计数；low &gt; high 或空指针返回 0。</returns>
        [[nodiscard]] static SizeType CountRange(const SizeType* prefix,
                                                  UInt8 low, UInt8 high) noexcept
        {
            if (prefix == nullptr || low > high) { return 0; }
            return prefix[high] - (low == 0 ? 0 : prefix[low - 1]);
        }

        /// <summary>统计出现次数非零的字节种类数。</summary>
        /// <param name="histogram">256 项计数数组。</param>
        /// <returns>不同字节值个数。</returns>
        [[nodiscard]] static SizeType DistinctCount(const SizeType* histogram) noexcept
        {
            SizeType distinct = 0;
            if (histogram == nullptr) { return 0; }
            for (SizeType i = 0; i < 256; ++i)
            {
                if (histogram[i] != 0) { ++distinct; }
            }
            return distinct;
        }

        /// <summary>按直方图计算以 2 为底的香农熵（单位 bit/字节）。</summary>
        /// <param name="histogram">256 项计数数组。</param>
        /// <param name="total">字节总数（通常为 Prefix 的最后一项）。</param>
        /// <returns>熵值；total 为 0 返回 0。</returns>
        [[nodiscard]] static double EntropyBits(const SizeType* histogram,
                                                  SizeType total) noexcept
        {
            if (histogram == nullptr || total == 0) { return 0.0; }
            const double denominator = static_cast<double>(total);
            double entropy = 0.0;
            for (SizeType i = 0; i < 256; ++i)
            {
                if (histogram[i] == 0) { continue; }
                const double probability = static_cast<double>(histogram[i]) / denominator;
                entropy -= probability * std::log2(probability);
            }
            return entropy;
        }
    };
}  // namespace ASL::Algorithms

#endif  // ASL_ALGORITHMS_HISTOGRAMFAST_H
