// ASL/Algorithms/Rgb888ToRgb565.h
// RGB888 转 RGB565
#ifndef ASL_ALGORITHMS_RGB888TORGB565_H
#define ASL_ALGORITHMS_RGB888TORGB565_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把 24 位 RGB888 像素压缩成 16 位 RGB565。</summary>
    /// <remarks>
    /// 量化采用截断（直接丢弃低位），不做事后抖动，因此与硬件寄存器的
    /// 原始行为一致；若需要更平滑的渐变，调用方可先自行加抖动再压缩。
    /// </remarks>
    class Rgb888ToRgb565 final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        Rgb888ToRgb565() = delete;
        /// <summary>把三个 8 位通道打包成一个 RGB565 像素。</summary>
        /// <param name="red">红色通道。</param>
        /// <param name="green">绿色通道。</param>
        /// <param name="blue">蓝色通道。</param>
        /// <returns>RGB565 像素值。</returns>
        [[nodiscard]] static UInt16 Pack(Byte red, Byte green, Byte blue) noexcept
        {
            const UInt16 high = static_cast<UInt16>((red >> 3) << 11);
            const UInt16 middle = static_cast<UInt16>((green >> 2) << 5);
            const UInt16 low = static_cast<UInt16>(blue >> 3);
            return static_cast<UInt16>(high | middle | low);
        }
        /// <summary>批量把 3 字节一像素的 RGB888 压成 RGB565。</summary>
        /// <param name="destination">目标缓冲，长度不小于 count。</param>
        /// <param name="source">源缓冲，长度不小于 count * 3。</param>
        /// <param name="count">像素个数。</param>
        /// <returns>转换的像素个数；指针为空时返回 0。</returns>
        static SizeType PackArray(UInt16* destination, const Byte* source, SizeType count) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                destination[index] = Pack(source[index * 3], source[index * 3 + 1],
                                          source[index * 3 + 2]);
            }
            return count;
        }
        /// <summary>把 0x00RRGGBB 形式的像素量化成 RGB565。</summary>
        /// <param name="pixel">32 位像素，低 24 位有效。</param>
        /// <returns>RGB565 像素值。</returns>
        [[nodiscard]] static UInt16 Quantize(UInt32 pixel) noexcept
        {
            return Pack(static_cast<Byte>((pixel >> 16) & 0xFFu),
                        static_cast<Byte>((pixel >> 8) & 0xFFu),
                        static_cast<Byte>(pixel & 0xFFu));
        }
    };
}
#endif  // ASL_ALGORITHMS_RGB888TORGB565_H
