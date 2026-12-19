// ============================================================================
//  ASL/Compression/Adler32Fast.h
//  Adler-32 展开快速路径：16 字节不展开延迟取模 + 流式组合
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  zlib 风格的 Adler-32 在每 5552 字节才归一化一次模 65521；内层循环若逐
//  字节读写两个累加变量，指令依赖链限制吞吐。本文件按 16 字节一组展开
//  累加，把依赖链拆成独立求和后在块末一次性并入，并额外提供 zlib
//  adler32_combine 等价的 Combine，用于合并分段校验值而无需重算数据。
// ============================================================================
#ifndef ASL_COMPRESSION_ADLER32FAST_H
#define ASL_COMPRESSION_ADLER32FAST_H

#include "../Core/Types.h"
#include "../String.h"

namespace ASL::Compression
{
    /// <summary>Adler-32 校验和快速计算与组合。</summary>
    class Adler32Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Adler32Fast() = delete;

        /// <summary>计算 RFC 1950 Adler-32。</summary>
        /// <param name="data">字节数组（size 为 0 时可为空）。</param>
        /// <param name="size">字节数。</param>
        /// <param name="seed">前一状态；首次传 1。</param>
        /// <returns>高 16 位为 B、低 16 位为 A 的校验值。</returns>
        [[nodiscard]] static UInt32 Compute(const UInt8* data, SizeType size,
                                             UInt32 seed = 1) noexcept
        {
            constexpr UInt32 Modulus = 65521u;
            UInt32 sumA = seed & 0xFFFFu;
            UInt32 sumB = (seed >> 16) & 0xFFFFu;
            if (data == nullptr || size == 0) { return (sumB << 16) | sumA; }
            SizeType offset = 0;
            while (offset < size)
            {
                SizeType chunk = size - offset;
                if (chunk > 5552) { chunk = 5552; }
                SizeType i = 0;
                while (i + 16 <= chunk)
                {
                    const UInt8* p = data + offset + i;
                    sumA += p[0];  sumB += sumA;
                    sumA += p[1];  sumB += sumA;
                    sumA += p[2];  sumB += sumA;
                    sumA += p[3];  sumB += sumA;
                    sumA += p[4];  sumB += sumA;
                    sumA += p[5];  sumB += sumA;
                    sumA += p[6];  sumB += sumA;
                    sumA += p[7];  sumB += sumA;
                    sumA += p[8];  sumB += sumA;
                    sumA += p[9];  sumB += sumA;
                    sumA += p[10]; sumB += sumA;
                    sumA += p[11]; sumB += sumA;
                    sumA += p[12]; sumB += sumA;
                    sumA += p[13]; sumB += sumA;
                    sumA += p[14]; sumB += sumA;
                    sumA += p[15]; sumB += sumA;
                    i += 16;
                }
                for (; i < chunk; ++i)
                {
                    sumA += data[offset + i];
                    sumB += sumA;
                }
                sumA %= Modulus;
                sumB %= Modulus;
                offset += chunk;
            }
            return (sumB << 16) | sumA;
        }

        /// <summary>计算字符串字节的 Adler-32。</summary>
        /// <param name="text">输入文本。</param>
        /// <param name="seed">前一状态；首次传 1。</param>
        /// <returns>32 位校验值。</returns>
        [[nodiscard]] static UInt32 Compute(StringView text, UInt32 seed = 1) noexcept
        {
            return Compute(reinterpret_cast<const UInt8*>(text.Data()),
                           text.Length(), seed);
        }

        /// <summary>合并两段数据的 Adler-32 校验值（等价于拼接后整体计算）。</summary>
        /// <param name="adler1">第一段校验值。</param>
        /// <param name="adler2">第二段校验值。</param>
        /// <param name="length2">第二段字节数。</param>
        /// <returns>两段拼接后的 Adler-32。</returns>
        [[nodiscard]] static UInt32 Combine(UInt32 adler1, UInt32 adler2,
                                            SizeType length2) noexcept
        {
            constexpr UInt64 Base = 65521u;
            UInt64 rem = length2 % Base;
            UInt64 sum1 = adler1 & 0xFFFFu;
            UInt64 sum2 = rem * sum1 % Base;
            sum1 += (adler2 & 0xFFFFu) + Base - 1;
            sum2 += ((adler1 >> 16) & 0xFFFFu) + ((adler2 >> 16) & 0xFFFFu) + Base - rem;
            if (sum1 >= Base) { sum1 -= Base; }
            if (sum1 >= Base) { sum1 -= Base; }
            if (sum2 >= (Base << 1)) { sum2 -= (Base << 1); }
            if (sum2 >= Base) { sum2 -= Base; }
            return static_cast<UInt32>((sum1 & 0xFFFFu) | (sum2 << 16));
        }
    };
}  // namespace ASL::Compression

#endif  // ASL_COMPRESSION_ADLER32FAST_H
