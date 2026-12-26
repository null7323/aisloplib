#pragma once

// ============================================================================
//  ASL/OSLibrary/SysInfoPerfKernels.h
//  系统信息文本分类内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::OSLibrary
{
    /// <summary>系统信息文本分类内核。</summary>
    class SysInfoPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SysInfoPerfKernels() = delete;

        /// <summary>单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="classes">4 项输出计数。</param>
        /// <returns>无。</returns>
        static void SysInfoPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
        {
            ::ASL::KernelDetail::CountAsciiClasses(data, length, classes);
        }

        /// <summary>零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。</summary>
        /// <param name="text">十进制数字视图。</param>
        /// <param name="length">字符个数。</param>
        /// <param name="out">解析结果输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool SysInfoPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
        {
            return ::ASL::KernelDetail::ParseUInt32(text, length, out);
        }

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 SysInfoPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
        {
            return ::ASL::KernelDetail::Hash64(data, length, seed);
        }

    };
}
