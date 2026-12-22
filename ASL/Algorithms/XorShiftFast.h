// ASL/Algorithms/XorShiftFast.h
// xorshift 伪随机推进
#ifndef ASL_ALGORITHMS_XORSHIFTFAST_H
#define ASL_ALGORITHMS_XORSHIFTFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>32 / 64 位 xorshift 伪随机数发生器。</summary>
    /// <remarks>
    /// 状态由调用方持有，推进时只做三次"异或 + 移位"，无乘法无查表；
    /// 状态为 0 会永远停在 0，因此种子必须非零（调用方负责保证）。
    /// </remarks>
    class XorShiftFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        XorShiftFast() = delete;
        /// <summary>推进 32 位状态并返回新值。</summary>
        /// <param name="state">当前状态，会被改写；不可为 0。</param>
        /// <returns>推进后的状态值，也即本次随机数。</returns>
        [[nodiscard]] static UInt32 Next(UInt32& state) noexcept
        {
            UInt32 value = state;
            value ^= value << 13;
            value ^= value >> 17;
            value ^= value << 5;
            state = value;
            return value;
        }
        /// <summary>推进 64 位状态并返回新值。</summary>
        /// <param name="state">当前状态，会被改写；不可为 0。</param>
        /// <returns>推进后的状态值，也即本次随机数。</returns>
        [[nodiscard]] static UInt64 Next64(UInt64& state) noexcept
        {
            UInt64 value = state;
            value ^= value << 13;
            value ^= value >> 7;
            value ^= value << 17;
            state = value;
            return value;
        }
        /// <summary>批量生成随机数。</summary>
        /// <param name="state">当前状态，会被连续推进。</param>
        /// <param name="destination">输出数组，长度不小于 count。</param>
        /// <param name="count">需要生成的个数。</param>
        /// <returns>写入的个数。</returns>
        static SizeType NextArray(UInt32& state, UInt32* destination, SizeType count) noexcept
        {
            if (destination == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Next(state);
            }
            return count;
        }
        /// <summary>把状态向前跳 steps 步。</summary>
        /// <param name="state">当前状态，会被推进 steps 次。</param>
        /// <param name="steps">推进的步数。</param>
        /// <returns>推进后的状态。</returns>
        static UInt32 Jump(UInt32& state, SizeType steps) noexcept
        {
            for (SizeType step = 0; step < steps; ++step)
            {
                static_cast<void>(Next(state));
            }
            return state;
        }
    };
}
#endif  // ASL_ALGORITHMS_XORSHIFTFAST_H
