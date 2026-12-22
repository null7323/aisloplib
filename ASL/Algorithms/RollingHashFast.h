// ASL/Algorithms/RollingHashFast.h
// 多项式滚动哈希
#ifndef ASL_ALGORITHMS_ROLLINGHASHFAST_H
#define ASL_ALGORITHMS_ROLLINGHASHFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>多项式滚动哈希（Rabin-Karp 风格）。</summary>
    /// <remarks>
    /// 约定 h = d[0] * base^(n-1) + ... + d[n-1]，全部运算在 64 位上自然溢出取模；
    /// 滑动一个元素时先减掉头部的 base^(n-1) 贡献，再乘 base 并加上新元素，
    /// 因此每次滑动只需常数时间。base 建议取奇数大质数。
    /// </remarks>
    class RollingHashFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RollingHashFast() = delete;
        /// <summary>计算整段数据的多项式哈希。</summary>
        /// <param name="data">字节数据。</param>
        /// <param name="length">字节数。</param>
        /// <param name="base">多项式底数，应从奇数大质数中选取。</param>
        /// <returns>64 位哈希值；空指针返回 0。</returns>
        [[nodiscard]] static UInt64 Hash(const Byte* data, SizeType length, UInt64 base) noexcept
        {
            if (data == nullptr) { return 0; }
            UInt64 hash = 0;
            for (SizeType index = 0; index < length; ++index)
            {
                hash = hash * base + data[index];
            }
            return hash;
        }
        /// <summary>在已有哈希上滑出一个字节并滑入一个字节。</summary>
        /// <param name="hash">当前窗口的哈希值。</param>
        /// <param name="outgoing">离开窗口的字节。</param>
        /// <param name="incoming">进入窗口的字节。</param>
        /// <param name="leadingPower">base 的 (窗口长度 - 1) 次幂。</param>
        /// <param name="base">多项式底数，须与计算 hash 时一致。</param>
        /// <returns>滑动后的哈希值。</returns>
        [[nodiscard]] static UInt64 Roll(UInt64 hash, UInt64 outgoing, UInt64 incoming,
                                         UInt64 leadingPower, UInt64 base) noexcept
        {
            return (hash - outgoing * leadingPower) * base + incoming;
        }
        /// <summary>求底数的整数次幂（64 位自然溢出）。</summary>
        /// <param name="base">底数。</param>
        /// <param name="exponent">指数。</param>
        /// <returns>base 的 exponent 次幂。</returns>
        [[nodiscard]] static UInt64 Pow(UInt64 base, SizeType exponent) noexcept
        {
            UInt64 result = 1;
            UInt64 factor = base;
            SizeType remaining = exponent;
            while (remaining != 0)
            {
                if ((remaining & 1u) != 0) { result *= factor; }
                factor *= factor;
                remaining >>= 1;
            }
            return result;
        }
    };
}
#endif  // ASL_ALGORITHMS_ROLLINGHASHFAST_H
