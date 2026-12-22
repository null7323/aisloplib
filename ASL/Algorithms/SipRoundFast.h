// ASL/Algorithms/SipRoundFast.h
// SipHash 轮函数
#ifndef ASL_ALGORITHMS_SIPROUNDFAST_H
#define ASL_ALGORITHMS_SIPROUNDFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>SipHash 的轮函数与消息异或步骤。</summary>
    /// <remarks>
    /// 一轮由两个"加法 - 旋转 - 异或"半轮组成，四个 64 位字互相搅拌；
    /// 旋转量 13/16/17/21 与 32 位的对调是 SipHash 规范的一部分，不可改动，
    /// 否则结果与标准实现不兼容。
    /// </remarks>
    class SipRoundFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SipRoundFast() = delete;
        /// <summary>执行一次完整的 SipRound。</summary>
        /// <param name="v0">状态字 v0，会被改写。</param>
        /// <param name="v1">状态字 v1，会被改写。</param>
        /// <param name="v2">状态字 v2，会被改写。</param>
        /// <param name="v3">状态字 v3，会被改写。</param>
        static void SipRound(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3) noexcept
        {
            v0 += v1;
            v1 = Rotl(v1, 13);
            v1 ^= v0;
            v0 = Rotl(v0, 32);
            v2 += v3;
            v3 = Rotl(v3, 16);
            v3 ^= v2;
            v0 += v3;
            v3 = Rotl(v3, 21);
            v3 ^= v0;
            v2 += v1;
            v1 = Rotl(v1, 17);
            v1 ^= v2;
            v2 = Rotl(v2, 32);
        }
        /// <summary>执行一轮的前半部分（两个半轮）。</summary>
        /// <param name="v0">状态字 v0，会被改写。</param>
        /// <param name="v1">状态字 v1，会被改写。</param>
        /// <param name="v2">状态字 v2，会被改写。</param>
        /// <param name="v3">状态字 v3，会被改写。</param>
        static void HalfRound(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3) noexcept
        {
            v0 += v1;
            v1 = Rotl(v1, 13);
            v1 ^= v0;
            v0 = Rotl(v0, 32);
            v2 += v3;
            v3 = Rotl(v3, 16);
            v3 ^= v2;
        }
        /// <summary>把两字消息块异或进状态。</summary>
        /// <param name="v0">状态字 v0，会被改写。</param>
        /// <param name="v1">状态字 v1，会被改写。</param>
        /// <param name="v2">状态字 v2，会被改写。</param>
        /// <param name="v3">状态字 v3，会被改写。</param>
        /// <param name="first">消息块的低 64 位。</param>
        /// <param name="second">消息块的高 64 位。</param>
        static void XorState(UInt64& v0, UInt64& v1, UInt64& v2, UInt64& v3,
                             UInt64 first, UInt64 second) noexcept
        {
            v3 ^= second;
            v2 ^= first;
            v1 ^= second;
            v0 ^= first;
        }
    private:
        static UInt64 Rotl(UInt64 value, int bits) noexcept
        {
            return (value << bits) | (value >> (64 - bits));
        }
    };
}
#endif  // ASL_ALGORITHMS_SIPROUNDFAST_H
