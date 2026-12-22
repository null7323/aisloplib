// ASL/Algorithms/XoshiroNextFast.h
// xoshiro128** 伪随机推进
#ifndef ASL_ALGORITHMS_XOSHIRONEXTFAST_H
#define ASL_ALGORITHMS_XOSHIRONEXTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>xoshiro128** 伪随机数发生器（四个 32 位字的状态）。</summary>
    /// <remarks>
    /// 输出阶段先乘 5 再旋转 7 位最后乘 9，状态更新只做异或与循环移位；
    /// 四个字不能全为 0，否则状态永远不动，种子请用 SeedFrom 生成。
    /// </remarks>
    class XoshiroNextFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XoshiroNextFast() = delete;
        /// <summary>推进状态并输出 32 位随机数。</summary>
        /// <param name="state">四个 32 位字的状态数组，会被改写。</param>
        /// <returns>32 位随机数。</returns>
        [[nodiscard]] static UInt32 Next(UInt32 (&state)[4]) noexcept
        {
            const UInt32 result = Rotl(state[1] * 5u, 7) * 9u;
            const UInt32 mix = state[1] << 9;
            state[2] ^= state[0];
            state[3] ^= state[1];
            state[1] ^= state[2];
            state[0] ^= state[3];
            state[2] ^= mix;
            state[3] = Rotl(state[3], 11);
            return result;
        }
        /// <summary>批量生成随机数。</summary>
        /// <param name="state">状态数组，会被连续推进。</param>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="count">需要生成的个数。</param>
        /// <returns>写入的个数。</returns>
        static SizeType NextArray(UInt32 (&state)[4], UInt32* destination, SizeType count) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Next(state);
            }
            return count;
        }
        /// <summary>用 splitmix64 从一个种子铺开四个状态字。</summary>
        /// <param name="state">待填充的状态数组。</param>
        /// <param name="seed">种子，任意值都可用（含 0）。</param>
        static void SeedFrom(UInt32 (&state)[4], UInt64 seed) noexcept
        {
            UInt64 mixer = seed;
            for (SizeType index = 0; index < 4; ++index)
            {
                mixer += 0x9E3779B97F4A7C15ull;
                UInt64 value = mixer;
                value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
                value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
                value ^= value >> 31;
                state[index] = static_cast<UInt32>(value ^ (value >> 32));
            }
        }
    private:
        static UInt32 Rotl(UInt32 value, int bits) noexcept
        {
            return (value << bits) | (value >> (32 - bits));
        }
    };
}
#endif  // ASL_ALGORITHMS_XOSHIRONEXTFAST_H
