// ASL/Cryptography/Mix32.h
// 32 位雪崩混合函数
#ifndef ASL_CRYPTOGRAPHY_MIX32_H
#define ASL_CRYPTOGRAPHY_MIX32_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>32 位雪崩混合函数工具。</summary>
    class Mix32 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Mix32() = delete;
        /// <summary>执行 MurmurHash3 风格的 32 位雪崩混合（fmix32）。</summary>
        /// <param name="value">输入 32 位值。</param>
        /// <returns>混合后的 32 位值。</returns>
        [[nodiscard]] static UInt32 Apply(UInt32 value)
        {
            value ^= value >> 16;
            value *= 0x85EBCA6Bu;
            value ^= value >> 13;
            value *= 0xC2B2AE35u;
            value ^= value >> 16;
            return value;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_MIX32_H
