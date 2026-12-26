#pragma once

// ============================================================================
//  ASL/Drawing/RasterPerfKernels.h
//  光栅像素缩放与编码内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Drawing
{
    /// <summary>光栅像素缩放与编码内核。</summary>
    class RasterPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RasterPerfKernels() = delete;

        /// <summary>就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="dst">输出前缀和数组。</param>
        /// <returns>无。</returns>
        static void RasterPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
        {
            ::ASL::KernelDetail::PrefixSum(src, length, dst);
        }

        /// <summary>把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。</summary>
        /// <param name="src">源字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="dst">输出缓冲，长度至少 2 * length。</param>
        /// <returns>无。</returns>
        static void RasterPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
        {
            ::ASL::KernelDetail::EncodeHex(src, length, dst);
        }

        /// <summary>统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType RasterPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            return ::ASL::KernelDetail::CountByte(data, length, target);
        }

    };
}
