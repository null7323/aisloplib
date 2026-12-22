// ASL/Algorithms/YuvToRgbFast.h
// YUV 转 RGB
#ifndef ASL_ALGORITHMS_YUVTORGBFAST_H
#define ASL_ALGORITHMS_YUVTORGBFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>按 BT.601 / BT.709 把 YUV 三元组转成 RGB。</summary>
    /// <remarks>
    /// 使用 10 位小数的定点系数做整数运算，避免逐像素浮点开销：
    /// U、V 先减去 128 换成有符号偏移，乘系数后右移 10 位再叠到 Y 上；
    /// 两套系数分别对应标清与高清的标准矩阵，取色不当会出现明显色偏。
    /// </remarks>
    class YuvToRgbFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        YuvToRgbFast() = delete;
        /// <summary>按 BT.601 系数批量转换。</summary>
        /// <param name="destination">目标缓冲，长度不小于 pixelCount * 3。</param>
        /// <param name="source">源数据，每像素 Y、U、V 三个字节。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>转换的像素个数；指针为空时返回 0。</returns>
        static SizeType BT601(Byte* destination, const Byte* source, SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const Int32 luminance = source[index * 3];
                const Int32 u = static_cast<Int32>(source[index * 3 + 1]) - 128;
                const Int32 v = static_cast<Int32>(source[index * 3 + 2]) - 128;
                destination[index * 3] = Clamp(luminance + ((1436 * v + 512) >> 10));
                destination[index * 3 + 1] =
                    Clamp(luminance - ((352 * u + 731 * v + 512) >> 10));
                destination[index * 3 + 2] = Clamp(luminance + ((1815 * u + 512) >> 10));
            }
            return pixelCount;
        }
        /// <summary>按 BT.709 系数批量转换。</summary>
        /// <param name="destination">目标缓冲，长度不小于 pixelCount * 3。</param>
        /// <param name="source">源数据，每像素 Y、U、V 三个字节。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>转换的像素个数；指针为空时返回 0。</returns>
        static SizeType BT709(Byte* destination, const Byte* source, SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const Int32 luminance = source[index * 3];
                const Int32 u = static_cast<Int32>(source[index * 3 + 1]) - 128;
                const Int32 v = static_cast<Int32>(source[index * 3 + 2]) - 128;
                destination[index * 3] = Clamp(luminance + ((1613 * v + 512) >> 10));
                destination[index * 3 + 1] =
                    Clamp(luminance - ((192 * u + 479 * v + 512) >> 10));
                destination[index * 3 + 2] = Clamp(luminance + ((1900 * u + 512) >> 10));
            }
            return pixelCount;
        }
        /// <summary>把可能超界的通道值钳到 0..255。</summary>
        /// <param name="value">通道计算值。</param>
        /// <returns>钳位后的字节。</returns>
        [[nodiscard]] static Byte Clamp(Int32 value) noexcept
        {
            if (value < 0) { return 0; }
            if (value > 255) { return 255; }
            return static_cast<Byte>(value);
        }
    };
}
#endif  // ASL_ALGORITHMS_YUVTORGBFAST_H
