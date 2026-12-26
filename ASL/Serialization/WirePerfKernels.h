#pragma once

// ============================================================================
//  ASL/Serialization/WirePerfKernels.h
//  序列化编码与解析内核
//  硬件感知 / 算法优化内核：与同语义参考实现逐项对拍，避免 *Fast 命名。
// ============================================================================

#include "../Core/PerfKernelCommon.h"

namespace ASL::Serialization
{
    /// <summary>序列化编码与解析内核。</summary>
    class WirePerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WirePerfKernels() = delete;

        /// <summary>把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。</summary>
        /// <param name="src">源字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="dst">输出缓冲，长度至少 2 * length。</param>
        /// <returns>无。</returns>
        static void WirePerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
        {
            ::ASL::KernelDetail::EncodeHex(src, length, dst);
        }

        /// <summary>零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。</summary>
        /// <param name="text">十进制数字视图。</param>
        /// <param name="length">字符个数。</param>
        /// <param name="out">解析结果输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool WirePerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
        {
            return ::ASL::KernelDetail::ParseUInt32(text, length, out);
        }

        /// <summary>64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 WirePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
        {
            return ::ASL::KernelDetail::Hash64(data, length, seed);
        }

    };
}
