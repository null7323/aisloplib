// ASL/Cryptography/MurmurFinalizerLite.h
// MurmurHash3 终结混合工具
#ifndef ASL_CRYPTOGRAPHY_MURMURFINALIZERLITE_H
#define ASL_CRYPTOGRAPHY_MURMURFINALIZERLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>MurmurHash3 终结混合工具内核。</summary>
    class MurmurFinalizerLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        MurmurFinalizerLite() = delete;
        /// <summary>32 位 Murmur3 终结混合。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>混合结果。</returns>
        [[nodiscard]] static UInt32 Fmix32(UInt32 value) noexcept
        {
            value ^= value >> 16;
            value *= 0x85EBCA6Bu;
            value ^= value >> 13;
            value *= 0xC2B2AE35u;
            return value ^ (value >> 16);
        }
        /// <summary>64 位 Murmur3 终结混合。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>混合结果。</returns>
        [[nodiscard]] static UInt64 Fmix64(UInt64 value) noexcept
        {
            value ^= value >> 33;
            value *= 0xFF51AFD7ED558CCDull;
            value ^= value >> 33;
            value *= 0xC4CEB9FE1A85EC53ull;
            return value ^ (value >> 33);
        }
        /// <summary>按 4 字节块计算 Murmur3 风格 32 位摘要。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>32 位摘要。</returns>
        [[nodiscard]] static UInt32 HashBytes(const UInt8* data, SizeType length, UInt32 seed = 0u) noexcept
        {
            UInt32 h = seed;
            SizeType i = 0;
            for (; i + 4 <= length; i += 4)
            {
                const UInt32 k = static_cast<UInt32>(data[i]) |
                                 (static_cast<UInt32>(data[i + 1]) << 8) |
                                 (static_cast<UInt32>(data[i + 2]) << 16) |
                                 (static_cast<UInt32>(data[i + 3]) << 24);
                h ^= k * 0xCC9E2D51u;
                h = (h << 15) | (h >> 17);
                h = h * 0x1B873593u + 0xE6546B64u;
            }
            UInt32 tail = 0;
            for (SizeType k = 0; i + k < length; ++k) { tail |= static_cast<UInt32>(data[i + k]) << (8 * k); }
            if (tail != 0) { h ^= tail * 0xCC9E2D51u; }
            return Fmix32(h ^ static_cast<UInt32>(length));
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_MURMURFINALIZERLITE_H
