#pragma once

// ============================================================================
//  ASL/Serialization/WirePerfKernels.h
//  序列化编码与解析内核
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

namespace ASL::Serialization
{
    /// <summary>序列化编码与解析内核。</summary>
    class WirePerfKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        WirePerfKernels() = delete;

        /// <summary>把字节序列编码为大写十六进制文本（查表 + 半字节展开，无格式化开销）。</summary>
        /// <param name="src">源字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="dst">输出缓冲，长度至少 2 * length。</param>
        /// <returns>无。</returns>
        static void WirePerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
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

        /// <summary>零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。</summary>
        /// <param name="text">十进制数字视图。</param>
        /// <param name="length">字符个数。</param>
        /// <param name="out">解析结果输出。</param>
        /// <returns>解析成功返回 true。</returns>
        [[nodiscard]] static bool WirePerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
        {
            if (text == nullptr || length == 0) { return false; }
            UInt32 value = 0;
            for (SizeType i = 0; i < length; ++i)
            {
                const UInt32 digit = static_cast<UInt32>(static_cast<unsigned char>(text[i]) - '0');
                if (digit > 9u || value > (0xFFFFFFFFu - digit) / 10u) { return false; }
                value = value * 10u + digit;
            }
            out = value;
            return true;
        }

        /// <summary>64 位块哈希（8 字节块读取 + 黄金比例混合，对比逐字节 FNV-1a）。</summary>
        /// <param name="data">输入字节序列。</param>
        /// <param name="length">字节个数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>64 位哈希值。</returns>
        [[nodiscard]] static UInt64 WirePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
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
