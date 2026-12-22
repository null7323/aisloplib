// ASL/Algorithms/RepeatBlockFast.h
// 把一小段数据块重复展开
#ifndef ASL_ALGORITHMS_REPEATBLOCKFAST_H
#define ASL_ALGORITHMS_REPEATBLOCKFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把源数据块重复展开成更长的序列。</summary>
    /// <remarks>
    /// Repeat 负责整数倍展开，目标长度由块长乘重复次数决定；
    /// RepeatToFit 负责"填满给定长度"，最后一次重复可以只写一半。
    /// 两者都按"读下标对块长取模"的顺序前进，所以目标与源是同一块内存
    /// 也能正确展开（写指针始终不小于读指针所覆盖的区域）。
    /// </remarks>
    class RepeatBlockFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RepeatBlockFast() = delete;
        /// <summary>把源块连续重复若干次。</summary>
        /// <param name="destination">目标数组，长度不小于 blockLength * count。</param>
        /// <param name="source">源块起始地址。</param>
        /// <param name="blockLength">块长，必须大于 0。</param>
        /// <param name="count">重复次数。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType Repeat(Int32* destination, const Int32* source, SizeType blockLength,
                                SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr || blockLength == 0) { return 0; }
            const SizeType total = blockLength * count;
            for (SizeType index = 0; index < total; ++index)
            {
                destination[index] = source[index % blockLength];
            }
            return total;
        }
        /// <summary>重复源块直到填满目标长度。</summary>
        /// <param name="destination">目标数组，可与源相同。</param>
        /// <param name="destinationCount">目标元素个数。</param>
        /// <param name="source">源块起始地址。</param>
        /// <param name="blockLength">块长，必须大于 0。</param>
        /// <returns>写入的元素个数；参数非法时返回 0。</returns>
        static SizeType RepeatToFit(Int32* destination, SizeType destinationCount,
                                     const Int32* source, SizeType blockLength) noexcept
        {
            if (destination == nullptr || source == nullptr || blockLength == 0) { return 0; }
            for (SizeType index = 0; index < destinationCount; ++index)
            {
                destination[index] = source[index % blockLength];
            }
            return destinationCount;
        }
        /// <summary>求覆盖目标长度所需的重复次数。</summary>
        /// <param name="blockLength">块长，必须大于 0。</param>
        /// <param name="targetLength">目标长度。</param>
        /// <returns>向上取整的重复次数；块长为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType CountFor(SizeType blockLength, SizeType targetLength) noexcept
        {
            if (blockLength == 0) { return 0; }
            const SizeType whole = targetLength / blockLength;
            return targetLength % blockLength == 0 ? whole : whole + 1;
        }
    };
}
#endif  // ASL_ALGORITHMS_REPEATBLOCKFAST_H
