// ASL/Algorithms/RgbaPremultiplyFast.h
// 预乘 alpha
#ifndef ASL_ALGORITHMS_RGBAPREMULTIPLYFAST_H
#define ASL_ALGORITHMS_RGBAPREMULTIPLYFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>RGBA 像素的预乘与反预乘。</summary>
    /// <remarks>
    /// 预乘后颜色通道都乘上了 alpha，叠加时可以直接相加而无需每像素一次乘法；
    /// 除法用 +127 做四舍五入，反预乘对 alpha 为 0 的像素返回全 0，
    /// 并把超过 255 的结果钳住，避免系数放大后溢出。
    /// </remarks>
    class RgbaPremultiplyFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RgbaPremultiplyFast() = delete;
        /// <summary>把源像素预乘 alpha 后写入目标。</summary>
        /// <param name="destination">目标缓冲，长度不小于 pixelCount * 4。</param>
        /// <param name="source">源 RGBA 像素。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>处理的像素个数；指针为空时返回 0。</returns>
        static SizeType Premultiply(Byte* destination, const Byte* source,
                                    SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const SizeType offset = index * 4;
                const UInt32 alpha = source[offset + 3];
                for (SizeType channel = 0; channel < 3; ++channel)
                {
                    const UInt32 value = source[offset + channel];
                    destination[offset + channel] =
                        static_cast<Byte>((value * alpha + 127u) / 255u);
                }
                destination[offset + 3] = static_cast<Byte>(alpha);
            }
            return pixelCount;
        }
        /// <summary>把预乘像素还原成直通像素。</summary>
        /// <param name="destination">目标缓冲，长度不小于 pixelCount * 4。</param>
        /// <param name="source">预乘后的 RGBA 像素。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>处理的像素个数；指针为空时返回 0。</returns>
        static SizeType Unpremultiply(Byte* destination, const Byte* source,
                                      SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const SizeType offset = index * 4;
                const UInt32 alpha = source[offset + 3];
                for (SizeType channel = 0; channel < 3; ++channel)
                {
                    const UInt32 value = source[offset + channel];
                    const UInt32 restored =
                        alpha == 0 ? 0 : (value * 255u + alpha / 2u) / alpha;
                    destination[offset + channel] =
                        static_cast<Byte>(restored > 255u ? 255u : restored);
                }
                destination[offset + 3] = static_cast<Byte>(alpha);
            }
            return pixelCount;
        }
        /// <summary>就地预乘。</summary>
        /// <param name="pixels">RGBA 像素数组，会被改写。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>处理的像素个数；指针为空时返回 0。</returns>
        static SizeType Array(Byte* pixels, SizeType pixelCount) noexcept
        {
            if (pixels == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                const SizeType offset = index * 4;
                const UInt32 alpha = pixels[offset + 3];
                for (SizeType channel = 0; channel < 3; ++channel)
                {
                    const UInt32 value = pixels[offset + channel];
                    pixels[offset + channel] =
                        static_cast<Byte>((value * alpha + 127u) / 255u);
                }
            }
            return pixelCount;
        }
    };
}
#endif  // ASL_ALGORITHMS_RGBAPREMULTIPLYFAST_H
