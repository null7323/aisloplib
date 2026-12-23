// ASL/Cryptography/HashMixKernels.h
// 哈希混合与状态推进内核
#ifndef ASL_CRYPTOGRAPHY_HASHMIXKERNELS_H
#define ASL_CRYPTOGRAPHY_HASHMIXKERNELS_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>哈希混合与状态推进内核工具。</summary>
    class HashMixKernels final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HashMixKernels() = delete;
        /// <summary>推进 SplitMix64 状态并返回混合值。</summary>
        /// <param name="state">状态引用。</param>
        /// <returns>64 位伪随机输出。</returns>
        [[nodiscard]] static UInt64 SplitMix64(UInt64& state) noexcept
        {
            state += 0x9E3779B97F4A7C15ull;
            UInt64 value = state;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            return value ^ (value >> 31);
        }
        /// <summary>计算 FNV-1a 64 位哈希。</summary>
        /// <param name="data">输入字节。</param>
        /// <param name="length">字节数。</param>
        /// <returns>哈希值。</returns>
        [[nodiscard]] static UInt64 Fnv1a64(const UInt8* data, SizeType length) noexcept
        {
            UInt64 hash = 14695981039346656037ull;
            if (data == nullptr) { return hash; }
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= data[i];
                hash *= 1099511628211ull;
            }
            return hash;
        }
        /// <summary>Thomas Wang 32 位整数混合函数。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>混合后的值。</returns>
        [[nodiscard]] static UInt32 Wang32(UInt32 value) noexcept
        {
            value = (value ^ 61u) ^ (value >> 16);
            value += value << 3;
            value ^= value >> 4;
            value *= 0x27D4EB2Du;
            value ^= value >> 15;
            return value;
        }
        /// <summary>把两个哈希值组合为一个。</summary>
        /// <param name="seed">种子哈希。</param>
        /// <param name="value">附加哈希。</param>
        /// <returns>组合结果。</returns>
        [[nodiscard]] static UInt64 Combine(UInt64 seed, UInt64 value) noexcept
        {
            return seed ^ (value + 0x9E3779B97F4A7C15ull + (seed << 6) + (seed >> 2));
        }
        /// <summary>循环左移后乘以奇常数混合。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="rotation">移位量（按 64 取模）。</param>
        /// <returns>混合结果。</returns>
        [[nodiscard]] static UInt64 RotateMix(UInt64 value, UInt32 rotation) noexcept
        {
            const UInt32 shift = rotation & 63u;
            const UInt64 rotated = shift == 0 ? value
                                             : ((value << shift) | (value >> (64u - shift)));
            return rotated * 0x9E3779B97F4A7C15ull;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_HASHMIXKERNELS_H
