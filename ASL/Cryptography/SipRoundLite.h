// ASL/Cryptography/SipRoundLite.h
// SipHash 单轮变换工具
#ifndef ASL_CRYPTOGRAPHY_SIPROUNDLITE_H
#define ASL_CRYPTOGRAPHY_SIPROUNDLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Cryptography
{
    /// <summary>SipHash 单轮变换工具内核。</summary>
    class SipRoundLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SipRoundLite() = delete;
        /// <summary>执行一轮 SipHash 状态变换。</summary>
        /// <param name="v0">状态字 0（输入输出）。</param>
        /// <param name="v1">状态字 1（输入输出）。</param>
        /// <param name="v2">状态字 2（输入输出）。</param>
        /// <param name="v3">状态字 3（输入输出）。</param>
        /// <returns>无返回值。</returns>
        static void SipRound(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3) noexcept
        {
            v0 += v1; v1 = (v1 << 13) | (v1 >> 51); v1 ^= v0;
            v0 = (v0 << 32) | (v0 >> 32);
            v2 += v3; v3 = (v3 << 16) | (v3 >> 48); v3 ^= v2;
            v0 += v3; v3 = (v3 << 21) | (v3 >> 43); v3 ^= v0;
            v2 += v1; v1 = (v1 << 17) | (v1 >> 47); v1 ^= v2;
            v2 = (v2 << 32) | (v2 >> 32);
        }
        /// <summary>对单个 64 位消息字执行 2+4+2 轮 SipHash。</summary>
        /// <param name="k0">密钥字 0。</param>
        /// <param name="k1">密钥字 1。</param>
        /// <param name="word">消息字。</param>
        /// <returns>64 位摘要。</returns>
        [[nodiscard]] static UInt64 DigestBlock(UInt64 k0, UInt64 k1, UInt64 word) noexcept
        {
            const UInt64 c = 0x736F6D6570736575ull;
            const UInt64 d = 0x646F72616E646F6Dull;
            const UInt64 e = 0x6C7967656E657261ull;
            const UInt64 f = 0x7465646279746573ull;
            UInt64 v0 = k0 ^ c, v1 = k1 ^ d, v2 = k0 ^ e, v3 = k1 ^ f;
            v3 ^= word;
            SipRound(v0, v1, v2, v3); SipRound(v0, v1, v2, v3);
            v0 ^= word;
            v2 ^= 0xFFull;
            SipRound(v0, v1, v2, v3); SipRound(v0, v1, v2, v3);
            SipRound(v0, v1, v2, v3); SipRound(v0, v1, v2, v3);
            return v0 ^ v1 ^ v2 ^ v3;
        }
    };
}
#endif  // ASL_CRYPTOGRAPHY_SIPROUNDLITE_H
