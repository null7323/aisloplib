#pragma once

// ============================================================================
//  ASL/Gui/LayoutPerfKernels.h
//  布局数值窗口与缩放内核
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

namespace ASL::Gui
{
    /// <summary>布局数值窗口与缩放内核。</summary>
    class LayoutPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        LayoutPerfKernels() = delete;

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void LayoutPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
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

        /// <summary>就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="dst">输出前缀和数组。</param>
        /// <returns>无。</returns>
        static void LayoutPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
        {
            if (src == nullptr || dst == nullptr || length == 0) { return; }
            double acc = 0.0;
            for (SizeType i = 0; i < length; ++i)
            {
                acc += src[i];
                dst[i] = acc;
            }
        }

        /// <summary>64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。</summary>
        /// <param name="value">输入 64 位字。</param>
        /// <returns>尾部连续零位个数；输入 0 返回 64。</returns>
        [[nodiscard]] static int LayoutPerfKernelsTrailingZeros64(UInt64 value) noexcept
        {
            if (value == 0) { return 64; }
            static constexpr int table[64] = {
                0, 1, 48, 2, 57, 49, 28, 3, 61, 58, 50, 42, 38, 29, 17, 4,
                62, 55, 59, 36, 53, 51, 43, 22, 45, 39, 33, 30, 24, 18, 12, 5,
                63, 47, 56, 27, 60, 41, 37, 16, 54, 35, 52, 21, 44, 32, 23, 11,
                46, 26, 40, 15, 34, 20, 31, 10, 25, 14, 19, 9, 13, 8, 7, 6};
            return table[((value & (~value + 1ull)) * 0x03F79D71B4CB0A89ull) >> 58];
        }

    };
}
