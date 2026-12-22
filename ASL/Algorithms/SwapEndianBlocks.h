// ASL/Algorithms/SwapEndianBlocks.h
// 字节序翻转
#ifndef ASL_ALGORITHMS_SWAPENDIANBLOCKS_H
#define ASL_ALGORITHMS_SWAPENDIANBLOCKS_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按元素宽度翻转字节序。</summary>
    /// <remarks>
    /// 单个值的翻转靠移位与掩码完成，不依赖主机字节序本身；
    /// 批量版本按 elementWidth 分组处理，可以和原始缓冲重叠使用。
    /// </remarks>
    class SwapEndianBlocks final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        SwapEndianBlocks() = delete;
        /// <summary>翻转 16 位整数的两个字节。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>高低字节对调后的值。</returns>
        [[nodiscard]] static UInt16 U16(UInt16 value) noexcept
        {
            return static_cast<UInt16>((value >> 8) | (value << 8));
        }
        /// <summary>翻转 32 位整数的字节序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节顺序颠倒后的值。</returns>
        [[nodiscard]] static UInt32 U32(UInt32 value) noexcept
        {
            UInt32 swapped = ((value & 0x00FF00FFu) << 8) | ((value & 0xFF00FF00u) >> 8);
            swapped = (swapped << 16) | (swapped >> 16);
            return swapped;
        }
        /// <summary>翻转 64 位整数的字节序。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>字节顺序颠倒后的值。</returns>
        [[nodiscard]] static UInt64 U64(UInt64 value) noexcept
        {
            UInt64 swapped = ((value & 0x00FF00FF00FF00FFull) << 8) |
                             ((value & 0xFF00FF00FF00FF00ull) >> 8);
            swapped = ((swapped & 0x0000FFFF0000FFFFull) << 16) |
                      ((swapped & 0xFFFF0000FFFF0000ull) >> 16);
            return (swapped << 32) | (swapped >> 32);
        }
        /// <summary>按固定宽度批量翻转字节序。</summary>
        /// <param name="destination">目标缓冲，长度不小于 count * elementWidth。</param>
        /// <param name="source">源缓冲，长度不小于 count * elementWidth。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="elementWidth">每个元素的字节数，取值 1..8。</param>
        /// <returns>处理的元素个数；参数非法时返回 0。</returns>
        static SizeType Array(Byte* destination, const Byte* source, SizeType count,
                              SizeType elementWidth) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            if (elementWidth == 0 || elementWidth > 8) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const SizeType offset = index * elementWidth;
                for (SizeType byte = 0; byte < elementWidth; ++byte)
                {
                    destination[offset + byte] = source[offset + elementWidth - 1 - byte];
                }
            }
            return count;
        }
    };
}
#endif  // ASL_ALGORITHMS_SWAPENDIANBLOCKS_H
