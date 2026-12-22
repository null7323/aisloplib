// ASL/Cryptography/Mix64.h
// 64 位雪崩混合
#ifndef ASL_CRYPTOGRAPHY_MIX64_H
#define ASL_CRYPTOGRAPHY_MIX64_H
#include "../Core/Types.h"
namespace ASL::Cryptography
{
    /// <summary>splitmix64 风格的 64 位雪崩混合。</summary>
    /// <remarks>
    /// 两次乘加 + 三次移位异或即可让单个输入位的改变扩散到全部输出位，
    /// 常用于把顺序 ID 打散成均匀分布的哈希值（非加密用途）。
    /// </remarks>
    class Mix64 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Mix64() = delete;
        /// <summary>混合一个 64 位值。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>混合后的值。</returns>
        [[nodiscard]] static UInt64 Mix(UInt64 value) noexcept
        {
            value += 0x9E3779B97F4A7C15ull;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            return value ^ (value >> 31);
        }
        /// <summary>带种子的混合。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="seed">种子。</param>
        /// <returns>混合后的值。</returns>
        [[nodiscard]] static UInt64 MixWithSeed(UInt64 value, UInt64 seed) noexcept
        {
            return Mix(value ^ Mix(seed));
        }
        /// <summary>把 32 位值扩散为 32 位（乘加 + 异或移位）。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>混合后的 32 位值。</returns>
        [[nodiscard]] static UInt32 Avalanche32(UInt32 value) noexcept
        {
            value ^= value >> 16;
            value *= 0x7FEB352Du;
            value ^= value >> 15;
            value *= 0x846CA68Bu;
            value ^= value >> 16;
            return value;
        }
        /// <summary>映射到区间 [0, range)。</summary>
        /// <param name="value">输入值。</param>
        /// <param name="range">区间上界（为 0 返回 0）。</param>
        /// <returns>映射结果。</returns>
        [[nodiscard]] static UInt64 Bounded(UInt64 value, UInt64 range) noexcept
        {
            if (range == 0) { return 0; }
            return Mix(value) % range;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_MIX64_H
