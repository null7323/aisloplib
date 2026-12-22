// ASL/Algorithms/HammingDistanceFast.h
// 汉明距离，按位统计差异个数
#ifndef ASL_ALGORITHMS_HAMMINGDISTANCEFAST_H
#define ASL_ALGORITHMS_HAMMINGDISTANCEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>统计两组等长数据的汉明距离。</summary>
    /// <remarks>
    /// 逐单元异或后统计置位个数，因此长度比较短的序列也能安全调用；
    /// 两个指针任一为空时返回 0，而不是抛异常，便于做流式校验。
    /// </remarks>
    class HammingDistanceFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        HammingDistanceFast() = delete;
        /// <summary>统计两个字节序列之间不同的位数。</summary>
        /// <param name="first">第一组数据。</param>
        /// <param name="second">第二组数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>不同位的个数；指针为空时返回 0。</returns>
        [[nodiscard]] static SizeType Bytes(const Byte* first, const Byte* second,
                                           SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr) { return 0; }
            SizeType distance = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt64 mixed = static_cast<UInt64>(first[index] ^ second[index]);
                distance += static_cast<SizeType>(Bits(mixed));
            }
            return distance;
        }
        /// <summary>统计两个 64 位字序列之间不同的位数。</summary>
        /// <param name="first">第一组数据。</param>
        /// <param name="second">第二组数据。</param>
        /// <param name="count">字的个数。</param>
        /// <returns>不同位的个数；指针为空时返回 0。</returns>
        [[nodiscard]] static SizeType Words(const UInt64* first, const UInt64* second,
                                            SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr) { return 0; }
            SizeType distance = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                distance += static_cast<SizeType>(Bits(first[index] ^ second[index]));
            }
            return distance;
        }
        /// <summary>统计两个字节序列之间取值不同的字节个数。</summary>
        /// <param name="first">第一组数据。</param>
        /// <param name="second">第二组数据。</param>
        /// <param name="count">字节数。</param>
        /// <returns>不同字节的个数；指针为空时返回 0。</returns>
        [[nodiscard]] static SizeType CountDiffering(const Byte* first, const Byte* second,
                                                     SizeType count) noexcept
        {
            if (first == nullptr || second == nullptr) { return 0; }
            SizeType differing = 0;
            for (SizeType index = 0; index < count; ++index)
            {
                if (first[index] != second[index]) { ++differing; }
            }
            return differing;
        }
    private:
        static int Bits(UInt64 value) noexcept
        {
            int count = 0;
            while (value != 0)
            {
                value &= value - 1;
                ++count;
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_HAMMINGDISTANCEFAST_H
