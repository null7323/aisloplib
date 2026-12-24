// ASL/Cryptography/DigestMixKernels.h
// 32/64 位雪崩混合与摘要内核
#ifndef ASL_CRYPTOGRAPHY_DIGESTMIXKERNELS_H
#define ASL_CRYPTOGRAPHY_DIGESTMIXKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>32/64 位雪崩混合与摘要内核内核。</summary>
    class DigestMixKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        DigestMixKernels() = delete;
        /// <summary>32 位雪崩混合。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="seed">混合种子。</param>
        /// <returns>混合结果。</returns>
        [[nodiscard]] static UInt32 Mix32(UInt32 value, UInt32 seed) noexcept
        {
            UInt32 x = value ^ seed;
            x ^= x >> 16;
            x *= 0x7FEB352Du;
            x ^= x >> 15;
            x *= 0x846CA68Bu;
            return x ^ (x >> 16);
        }
        /// <summary>64 位 SplitMix 风格混合。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="seed">混合种子。</param>
        /// <returns>混合结果。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 value, UInt64 seed) noexcept
        {
            UInt64 x = value ^ seed;
            x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
            x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
            return x ^ (x >> 31);
        }
        /// <summary>对字节流执行 32 位混合摘要。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <param name="seed">初始种子。</param>
        /// <returns>32 位摘要。</returns>
        [[nodiscard]] static UInt32 Avalanche(const UInt8* data, SizeType length, UInt32 seed = 0u) noexcept
        {
            UInt32 state = 0x811C9DC5u ^ seed;
            for (SizeType i = 0; i < length; ++i)
            {
                state ^= data[i];
                state *= 0x01000193u;
            }
            return Mix32(state, seed);
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_DIGESTMIXKERNELS_H
