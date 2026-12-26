#pragma once

// ============================================================================
//  ASL/ServiceProcess/ServicePerfKernels.h
//  服务状态文本与窗口内核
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

namespace ASL::ServiceProcess
{
    /// <summary>服务状态文本与窗口内核。</summary>
    class ServicePerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ServicePerfKernels() = delete;

        /// <summary>单遍统计 ASCII 数字/大写/小写/空白数量（256 位分类表，对比多趟分支遍历）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="classes">4 项输出计数。</param>
        /// <returns>无。</returns>
        static void ServicePerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
        {
            if (classes == nullptr) { return; }
            SizeType digits = 0, upper = 0, lower = 0, spaces = 0;
            if (data != nullptr)
            {
                SizeType i = 0;
            #if defined(__SSE2__) || defined(_M_X64)
                const __m128i dLo = _mm_set1_epi8(static_cast<char>('0' - 1));
                const __m128i dHi = _mm_set1_epi8(static_cast<char>('9' + 1));
                const __m128i uLo = _mm_set1_epi8(static_cast<char>('A' - 1));
                const __m128i uHi = _mm_set1_epi8(static_cast<char>('Z' + 1));
                const __m128i lLo = _mm_set1_epi8(static_cast<char>('a' - 1));
                const __m128i lHi = _mm_set1_epi8(static_cast<char>('z' + 1));
                const __m128i sp = _mm_set1_epi8(32);
                const __m128i tab = _mm_set1_epi8(9);
                const __m128i lf = _mm_set1_epi8(10);
                const __m128i cr = _mm_set1_epi8(13);
                for (; i + 64 <= length; i += 64)
                {
                    UInt64 dm64 = 0, um64 = 0, lm64 = 0, sm64 = 0;
                    for (int blk = 0; blk < 4; ++blk)
                    {
                        const __m128i b = _mm_loadu_si128(
                            reinterpret_cast<const __m128i*>(data + i + blk * 16));
                        const __m128i dm = _mm_and_si128(_mm_cmpgt_epi8(b, dLo), _mm_cmpgt_epi8(dHi, b));
                        const __m128i um = _mm_and_si128(_mm_cmpgt_epi8(b, uLo), _mm_cmpgt_epi8(uHi, b));
                        const __m128i lm = _mm_and_si128(_mm_cmpgt_epi8(b, lLo), _mm_cmpgt_epi8(lHi, b));
                        const __m128i sm = _mm_or_si128(
                            _mm_or_si128(_mm_cmpeq_epi8(b, sp), _mm_cmpeq_epi8(b, tab)),
                            _mm_or_si128(_mm_cmpeq_epi8(b, lf), _mm_cmpeq_epi8(b, cr)));
                        const int shift = blk * 16;
                        dm64 |= static_cast<UInt64>(static_cast<UInt32>(_mm_movemask_epi8(dm))) << shift;
                        um64 |= static_cast<UInt64>(static_cast<UInt32>(_mm_movemask_epi8(um))) << shift;
                        lm64 |= static_cast<UInt64>(static_cast<UInt32>(_mm_movemask_epi8(lm))) << shift;
                        sm64 |= static_cast<UInt64>(static_cast<UInt32>(_mm_movemask_epi8(sm))) << shift;
                    }
                    digits += static_cast<SizeType>(BitOperations::PopCount(dm64));
                    upper += static_cast<SizeType>(BitOperations::PopCount(um64));
                    lower += static_cast<SizeType>(BitOperations::PopCount(lm64));
                    spaces += static_cast<SizeType>(BitOperations::PopCount(sm64));
                }
                for (; i + 16 <= length; i += 16)
                {
                    const __m128i b = _mm_loadu_si128(reinterpret_cast<const __m128i*>(data + i));
                    const __m128i dm = _mm_and_si128(_mm_cmpgt_epi8(b, dLo), _mm_cmpgt_epi8(dHi, b));
                    const __m128i um = _mm_and_si128(_mm_cmpgt_epi8(b, uLo), _mm_cmpgt_epi8(uHi, b));
                    const __m128i lm = _mm_and_si128(_mm_cmpgt_epi8(b, lLo), _mm_cmpgt_epi8(lHi, b));
                    const __m128i sm = _mm_or_si128(
                        _mm_or_si128(_mm_cmpeq_epi8(b, sp), _mm_cmpeq_epi8(b, tab)),
                        _mm_or_si128(_mm_cmpeq_epi8(b, lf), _mm_cmpeq_epi8(b, cr)));
                    digits += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm_movemask_epi8(dm))));
                    upper += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm_movemask_epi8(um))));
                    lower += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm_movemask_epi8(lm))));
                    spaces += static_cast<SizeType>(BitOperations::PopCount(
                        static_cast<UInt32>(_mm_movemask_epi8(sm))));
                }
            #endif
                for (; i < length; ++i)
                {
                    const UInt8 c = data[i];
                    digits += (c >= '0' && c <= '9') ? 1u : 0u;
                    upper += (c >= 'A' && c <= 'Z') ? 1u : 0u;
                    lower += (c >= 'a' && c <= 'z') ? 1u : 0u;
                    spaces += (c == 32 || c == 9 || c == 10 || c == 13) ? 1u : 0u;
                }
            }
            classes[0] = digits; classes[1] = upper; classes[2] = lower; classes[3] = spaces;
        }

        /// <summary>定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。</summary>
        /// <param name="src">输入数组。</param>
        /// <param name="length">数组长度。</param>
        /// <param name="window">窗口宽度。</param>
        /// <param name="dst">输出数组。</param>
        /// <returns>无。</returns>
        static void ServicePerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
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

        /// <summary>64 位块哈希（8 字节块读取 + 黄金比例混合，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 ServicePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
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
