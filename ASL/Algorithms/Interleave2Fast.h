// ASL/Algorithms/Interleave2Fast.h
// 两路数据交织成一个序列
#ifndef ASL_ALGORITHMS_INTERLEAVE2FAST_H
#define ASL_ALGORITHMS_INTERLEAVE2FAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把两路同长序列交织成一个交错序列。</summary>
    /// <remarks>
    /// 交错结果的布局是"先第一路、再第二路"逐个交替，即下标 2i 来自第一路、
    /// 2i+1 来自第二路，与常见的双声道 PCM 排布一致。
    /// 长度由两路的元素个数决定，因此 CheckLength 只做一次乘法校验，
    /// 不会因为长度不匹配而写入越界。
    /// </remarks>
    class Interleave2Fast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Interleave2Fast() = delete;
        /// <summary>把两路序列交织写入目标数组。</summary>
        /// <param name="destination">目标数组，长度不小于 2 * count。</param>
        /// <param name="first">第一路源数组（落到偶数下标）。</param>
        /// <param name="second">第二路源数组（落到奇数下标）。</param>
        /// <param name="count">每路的元素个数。</param>
        /// <returns>写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Apply(Int32* destination, const Int32* first, const Int32* second,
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
        /// <summary>把交错序列拆回两路。</summary>
        /// <param name="first">第一路目标数组。</param>
        /// <param name="second">第二路目标数组。</param>
        /// <param name="source">交错源数组。</param>
        /// <param name="count">每路的元素个数。</param>
        /// <returns>每路写入的元素个数；参数为空时返回 0。</returns>
        static SizeType Deinterleave(Int32* first, Int32* second, const Int32* source,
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
        /// <summary>校验交错序列长度与单路长度是否匹配。</summary>
        /// <param name="interleavedLength">交错序列的元素个数。</param>
        /// <param name="perChannelLength">单路的元素个数。</param>
        /// <returns>恰好为 2 倍时返回 true；单路长度为 0 返回 false。</returns>
        [[nodiscard]] static bool CheckLength(SizeType interleavedLength,
                                              SizeType perChannelLength) noexcept
        {
            if (perChannelLength == 0) { return false; }
            return interleavedLength == 2 * perChannelLength;
        }
    };
}
#endif  // ASL_ALGORITHMS_INTERLEAVE2FAST_H
