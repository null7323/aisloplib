// ASL/Algorithms/Deinterleave2Fast.h
// 把交错序列拆成两路
#ifndef ASL_ALGORITHMS_DEINTERLEAVE2FAST_H
#define ASL_ALGORITHMS_DEINTERLEAVE2FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把交错序列拆成两路等长序列。</summary>
    /// <remarks>
    /// 与交织互逆：偶数下标归第一路、奇数下标归第二路，符合双声道 PCM
    /// 的常见排布。长度参数指"每一路"的元素个数，交错序列长度是它的两倍，
    /// EvenCount 给出交错长度能拆出的单路长度，便于先算长度再分配。
    /// </remarks>
    class Deinterleave2Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Deinterleave2Fast() = delete;
        /// <summary>把交错序列拆成两路。</summary>
        /// <param name="first">第一路目标数组。</param>
        /// <param name="second">第二路目标数组。</param>
        /// <param name="source">交错源数组，长度不小于 2 * count。</param>
        /// <param name="count">每路的元素个数。</param>
        /// <returns>每路写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* first, Int32* second, const Int32* source,
                              SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                first[index] = source[2 * index];
                second[index] = source[2 * index + 1];
            }
            return count;
        }
        /// <summary>把两路序列交织回交错序列。</summary>
        /// <param name="destination">目标数组，长度不小于 2 * count。</param>
        /// <param name="first">第一路源数组。</param>
        /// <param name="second">第二路源数组。</param>
        /// <param name="count">每路的元素个数。</param>
        /// <returns>写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Interleave(Int32* destination, const Int32* first, const Int32* second,
                                   SizeType count) noexcept
        {
            if (destination == nullptr || first == nullptr || second == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[2 * index] = first[index];
                destination[2 * index + 1] = second[index];
            }
            return 2 * count;
        }
        /// <summary>求交错序列能拆出的单路长度。</summary>
        /// <param name="interleavedLength">交错序列的元素个数。</param>
        /// <returns>单路长度；长度不是偶数时向下取整。</returns>
        [[nodiscard]] static SizeType EvenCount(SizeType interleavedLength) noexcept
        {
            return interleavedLength / 2;
        }
    };
}
#endif  // ASL_ALGORITHMS_DEINTERLEAVE2FAST_H
