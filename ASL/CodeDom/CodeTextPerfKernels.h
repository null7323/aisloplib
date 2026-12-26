#pragma once

// ============================================================================
//  ASL/CodeDom/CodeTextPerfKernels.h
//  代码文本扫描与标识符内核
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

namespace ASL::CodeDom
{
    /// <summary>代码文本扫描与标识符内核。</summary>
    class CodeTextPerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CodeTextPerfKernels() = delete;

        /// <summary>单遍统计 ASCII 数字/大写/小写/空白数量（256 位分类表，对比多趟分支遍历）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="classes">4 项输出计数。</param>
        /// <returns>无。</returns>
        static void CodeTextPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
        {
            if (classes == nullptr) { return; }
            SizeType digits = 0, upper = 0, lower = 0, spaces = 0;
            if (data != nullptr)
            {
                for (SizeType i = 0; i < length; ++i)
                {
                    const UInt8 c = data[i];
                    digits += (c >= '0' && c <= '9') ? 1u : 0u;
                    upper += (c >= 'A' && c <= 'Z') ? 1u : 0u;
                    lower += (c >= 'a' && c <= 'z') ? 1u : 0u;
                    spaces += (c == ' ' || c == '\t' || c == '\n' || c == '\r') ? 1u : 0u;
                }
            }
            classes[0] = digits; classes[1] = upper; classes[2] = lower; classes[3] = spaces;
        }

        /// <summary>在字节流中定位首个属于候选集合的位置（4 字位图，无内循环）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="candidates">候选字节集合。</param>
        /// <param name="count">候选个数。</param>
        /// <returns>首个命中下标；未命中返回 length。</returns>
        [[nodiscard]] static SizeType CodeTextPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
        {
            if (data == nullptr || length == 0 || candidates == nullptr || count == 0) { return length; }
            UInt64 bits[4] = {};
            for (SizeType k = 0; k < count; ++k)
            {
                const UInt8 c = candidates[k];
                bits[c >> 6] |= 1ull << (c & 63);
            }
            SizeType i = 0;
            for (; i + 4 <= length; i += 4)
            {
                for (SizeType j = 0; j < 4; ++j)
                {
                    const UInt8 c = data[i + j];
                    if ((bits[c >> 6] >> (c & 63)) & 1ull) { return i + j; }
                }
            }
            for (; i < length; ++i)
            {
                const UInt8 c = data[i];
                if ((bits[c >> 6] >> (c & 63)) & 1ull) { return i; }
            }
            return length;
        }

        /// <summary>统计缓冲区中目标字节出现次数（8 字节 SWAR 零字节检测，无分支）。</summary>
        /// <param name="data">输入字节缓冲区。</param>
        /// <param name="length">缓冲区长度。</param>
        /// <param name="target">目标字节。</param>
        /// <returns>目标字节出现次数。</returns>
        [[nodiscard]] static SizeType CodeTextPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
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

    };
}
