// ASL/Algorithms/Murmur3MixFast.h
// MurmurHash3 终结混合
#ifndef ASL_ALGORITHMS_MURMUR3MIXFAST_H
#define ASL_ALGORITHMS_MURMUR3MIXFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>MurmurHash3 的 fmix 终结混合函数。</summary>
    /// <remarks>
    /// 每次异或右移后接一次奇数乘法，把输入的全部比特扩散到整个字宽；
    /// 该步骤是双射，所以不同输入不会碰撞，常被用作哈希表最后的雪崩处理。
    /// </remarks>
    class Murmur3MixFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Murmur3MixFast() = delete;
        /// <summary>对 32 位哈希值做终结混合。</summary>
        /// <param name="hash">待混合的哈希值。</param>
        /// <returns>雪崩后的哈希值。</returns>
        [[nodiscard]] static UInt32 Mix32(UInt32 hash) noexcept
        {
            UInt32 mixed = hash;
            mixed ^= mixed >> 16;
            mixed *= 0x85EBCA6Bu;
            mixed ^= mixed >> 13;
            mixed *= 0xC2B2AE35u;
            mixed ^= mixed >> 16;
            return mixed;
        }
        /// <summary>对 64 位哈希值做终结混合。</summary>
        /// <param name="hash">待混合的哈希值。</param>
        /// <returns>雪崩后的哈希值。</returns>
        [[nodiscard]] static UInt64 Mix64(UInt64 hash) noexcept
        {
            UInt64 mixed = hash;
            mixed ^= mixed >> 33;
            mixed *= 0xFF51AFD7ED558CCDull;
            mixed ^= mixed >> 33;
            mixed *= 0xC4CEB9FE1A85EC53ull;
            mixed ^= mixed >> 33;
            return mixed;
        }
        /// <summary>就地混合整个数组。</summary>
        /// <param name="values">哈希值数组，原地改写。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>被改写的元素个数。</returns>
        static SizeType MixArray(UInt32* values, SizeType count) noexcept
        {
            if (values == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                values[index] = Mix32(values[index]);
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_MURMUR3MIXFAST_H
