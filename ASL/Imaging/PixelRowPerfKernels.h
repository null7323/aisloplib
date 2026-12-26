#pragma once

// ============================================================================
//  ASL/Imaging/PixelRowPerfKernels.h
//  像素行处理与编码内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/Types.h"
#include "../String.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#if defined(__SSE2__) || defined(_M_X64)
#include <emmintrin.h>
#endif

namespace ASL::Imaging
{
    /// <summary>像素行处理与编码内核。</summary>
    class PixelRowPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        PixelRowPerfKernels() = delete;

        /// <summary>就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="dst">输出前缀和数组。</param>
        /// <returns>无。</returns>
        static void PixelRowPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
        {
            if (src == nullptr || dst == nullptr || length == 0) { return; }
            double acc = 0.0;
            for (SizeType i = 0; i < length; ++i)
            {
                acc += src[i];
                dst[i] = acc;
            }
        }

        /// <summary>把字节序列编码为大写十六进制文本（查表 + 半字节展开，无格式化开销）。</summary>
        /// <param name="src">源字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="dst">输出缓冲，长度至少 2 * length。</param>
        /// <returns>无。</returns>
        static void PixelRowPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
        {
            if (src == nullptr || dst == nullptr || length == 0) { return; }
            static constexpr char digits[17] = "0123456789ABCDEF";
            for (SizeType i = 0; i < length; ++i)
            {
                const UInt8 b = src[i];
                dst[2 * i] = digits[b >> 4];
                dst[2 * i + 1] = digits[b & 15];
            }
        }

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void PixelRowPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
        {
            if (src == nullptr || dst == nullptr || length == 0 || window == 0) { return; }
            double acc = 0.0;
            SizeType i = 0;
            for (; i < window && i < length; ++i)
            {
                acc += src[i];
                dst[i] = acc;
            }
            for (; i < length; ++i)
            {
                acc += src[i] - src[i - window];
                dst[i] = acc;
            }
        }

    };
}
