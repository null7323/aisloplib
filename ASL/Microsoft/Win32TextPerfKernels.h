#pragma once

// ============================================================================
//  ASL/Microsoft/Win32TextPerfKernels.h
//  Win32 文本与数值解析内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Microsoft
{
    /// <summary>Win32 文本与数值解析内核。</summary>
    class Win32TextPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Win32TextPerfKernels() = delete;

        /// <summary>零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。</summary>
        /// <param name="text">十进制数字视图。</param>
        /// <param name="length">字符个数。</param>
        /// <param name="out">解析结果输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool Win32TextPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
        {
            return ::ASL::KernelDetail::ParseUInt32(text, length, out);
        }

        /// <summary>单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="classes">4 项输出计数。</param>
        /// <returns>无。</returns>
        static void Win32TextPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
        {
            ::ASL::KernelDetail::CountAsciiClasses(data, length, classes);
        }

        /// <summary>在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="candidates">候选字节集合。</param>
        /// <param name="count">候选个数。</param>
        /// <returns>首个命中下标；未命中返回 length。</returns>
        [[nodiscard]] static SizeType Win32TextPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
        {
            return ::ASL::KernelDetail::FindFirstInSet(data, length, candidates, count);
        }

    };
}
