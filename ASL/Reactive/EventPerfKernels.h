#pragma once

// ============================================================================
//  ASL/Reactive/EventPerfKernels.h
//  事件缓冲扫描与窗口内核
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

namespace ASL::Reactive
{
    /// <summary>事件缓冲扫描与窗口内核。</summary>
    class EventPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        EventPerfKernels() = delete;

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void EventPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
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

        /// <summary>统计缓冲区中目标字节出现次数（8 字节 SWAR 零字节检测，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType EventPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
        {
            if (data == nullptr || length == 0) { return 0; }
            const UInt64 broadcast = 0x0101010101010101ull * static_cast<UInt64>(target);
            const UInt64 sevens = 0x7F7F7F7F7F7F7F7Full;
            const UInt64 high = 0x8080808080808080ull;
            SizeType count = 0;
            SizeType i = 0;
            for (; i + 8 <= length; i += 8)
            {
                UInt64 word;
                std::memcpy(&word, data + i, 8);
                const UInt64 x = word ^ broadcast;
                const UInt64 zero = ~(((x & sevens) + sevens) | x) & high;
                const UInt64 ones = (zero >> 7) & 0x0101010101010101ull;
                count += static_cast<SizeType>((ones * 0x0101010101010101ull) >> 56);
            }
            for (; i < length; ++i) { count += data[i] == target ? 1u : 0u; }
            return count;
        }

        /// <summary>64 位块哈希（8 字节块读取 + 黄金比例混合，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 EventPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
        {
            UInt64 h = seed ^ (static_cast<UInt64>(length) * 0x9E3779B97F4A7C15ull);
            SizeType i = 0;
            if (data != nullptr)
            {
                for (; i + 8 <= length; i += 8)
                {
                    UInt64 word;
                    std::memcpy(&word, data + i, 8);
                    h ^= word;
                    h *= 0xBF58476D1CE4E5B9ull;
                    h ^= h >> 31;
                }
                for (; i < length; ++i)
                {
                    h ^= static_cast<UInt64>(data[i]);
                    h *= 0x94D049BB133111EBull;
                }
            }
            h ^= h >> 33;
            h *= 0xFF51AFD7ED558CCDull;
            h ^= h >> 33;
            return h;
        }

    };
}
