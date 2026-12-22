// ASL/Algorithms/ParityFoldFast.h
// 奇偶位折叠
#ifndef ASL_ALGORITHMS_PARITYFOLDFAST_H
#define ASL_ALGORITHMS_PARITYFOLDFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>用折叠法求置位个数的奇偶性。</summary>
    /// <remarks>
    /// 反复把高半段异或到低半段，64 位只需六次就能把全部信息压到最低位；
    /// 最后 4 位一次性查 0x6996 这张 16 项奇偶表，避免逐个比特累加。
    /// </remarks>
    class ParityFoldFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ParityFoldFast() = delete;
        /// <summary>判断 32 位整数的置位个数是否为奇数。</summary>
        /// <param name="value">待判断的值。</param>
        /// <returns>置位个数为奇数返回 true。</returns>
        [[nodiscard]] static bool Parity32(UInt32 value) noexcept
        {
            UInt32 folded = value;
            folded ^= folded >> 16;
            folded ^= folded >> 8;
            folded ^= folded >> 4;
            return ((0x6996u >> (folded & 0x0Fu)) & 1u) != 0;
        }
        /// <summary>判断 64 位整数的置位个数是否为奇数。</summary>
        /// <param name="value">待判断的值。</param>
        /// <returns>置位个数为奇数返回 true。</returns>
        [[nodiscard]] static bool Parity64(UInt64 value) noexcept
        {
            UInt64 folded = value;
            folded ^= folded >> 32;
            folded ^= folded >> 16;
            folded ^= folded >> 8;
            folded ^= folded >> 4;
            return ((0x6996u >> static_cast<UInt32>(folded & 0x0Fu)) & 1u) != 0;
        }
        /// <summary>统计置位个数为奇数的元素个数。</summary>
        /// <param name="values">数组。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>奇校验成立（置位个数为奇数）的元素个数。</returns>
        [[nodiscard]] static SizeType ParityArray(const UInt32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            SizeType odd = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (Parity32(values[index])) { ++odd; }
            }
            return odd;
        }
    };
}
#endif  // ASL_ALGORITHMS_PARITYFOLDFAST_H
