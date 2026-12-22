// ASL/Algorithms/CopyStridedFast.h
// 跨步拷贝
#ifndef ASL_ALGORITHMS_COPYSTRIDEDFAST_H
#define ASL_ALGORITHMS_COPYSTRIDEDFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>在带步长的数组之间拷贝元素。</summary>
    /// <remarks>
    /// 步长以元素为单位，1 表示紧邻、2 表示隔一个取一个；
    /// 抽取（源步长大于目标步长）与铺开（源步长小于目标步长）用同一套接口，
    /// 因此交错格式与平面格式之间的搬移不必写两份循环。步长为 0 视为非法，
    /// 因为那会让所有元素落到同一个位置，几乎总是调用方的错误。
    /// </remarks>
    class CopyStridedFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        CopyStridedFast() = delete;
        /// <summary>按各自步长正向拷贝元素。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="destinationStride">目标步长（元素为单位），必须大于 0。</param>
        /// <param name="source">源数组。</param>
        /// <param name="sourceStride">源步长（元素为单位），必须大于 0。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>拷贝的元素个数；参数非法时返回 0。</returns>
        static SizeType Copy(Int32* destination, SizeType destinationStride, const Int32* source,
                             SizeType sourceStride, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (destinationStride == 0 || sourceStride == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index * destinationStride] = source[index * sourceStride];
            }
            return count;
        }
        /// <summary>按各自步长反向拷贝元素。</summary>
        /// <param name="destination">目标数组。</param>
        /// <param name="destinationStride">目标步长（元素为单位），必须大于 0。</param>
        /// <param name="source">源数组。</param>
        /// <param name="sourceStride">源步长（元素为单位），必须大于 0。</param>
        /// <param name="count">元素个数。</param>
        /// <returns>拷贝的元素个数；参数非法时返回 0。</returns>
        static SizeType CopyReverse(Int32* destination, SizeType destinationStride,
                                    const Int32* source, SizeType sourceStride,
                                    SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (destinationStride == 0 || sourceStride == 0 || count == 0) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index * destinationStride] =
                    source[(count - 1 - index) * sourceStride];
            }
            return count;
        }
        /// <summary>求按步长排布的 count 个元素跨越的字节数。</summary>
        /// <param name="count">元素个数。</param>
        /// <param name="elementSize">单元素字节数。</param>
        /// <param name="stride">步长（字节为单位）。</param>
        /// <returns>从首元素起点到末元素终点所需的字节数；count 为 0 时返回 0。</returns>
        [[nodiscard]] static SizeType StrideBytes(SizeType count, SizeType elementSize,
                                                   SizeType stride) noexcept
        {
            if (count == 0) { return 0; }
            return (count - 1) * stride + elementSize;
        }
    };
}
#endif  // ASL_ALGORITHMS_COPYSTRIDEDFAST_H
