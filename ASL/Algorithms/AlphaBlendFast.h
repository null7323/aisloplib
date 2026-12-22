// ASL/Algorithms/AlphaBlendFast.h
// alpha 混合
#ifndef ASL_ALGORITHMS_ALPHABLENDEFAST_H
#define ASL_ALGORITHMS_ALPHABLENDEFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>RGBA 像素的 source-over 混合。</summary>
    /// <remarks>
    /// 恒定 alpha 版本先把系数摊到 0..255，再用 (src * a + dst * (255 - a) + 127) / 255
    /// 做一次四舍五入；结果 alpha 一律置 255，因为混合后画面已不透明。
    /// 逐像素 alpha 版本直接读源像素的 alpha 通道，适合叠加已预乘或直通的图层。
    /// </remarks>
    class AlphaBlendFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        AlphaBlendFast() = delete;
        /// <summary>用恒定 alpha 混合单个像素。</summary>
        /// <param name="destination">目标像素，4 字节，会被改写。</param>
        /// <param name="source">源像素，4 字节。</param>
        /// <param name="alpha">混合系数，0 表示全取目标，255 表示全取源。</param>
        static void Blend8888(Byte* destination, const Byte* source, Byte alpha) noexcept
        {
            if (destination == nullptr || source == nullptr) { return; }
            const UInt32 weight = alpha;
            for (SizeType channel = 0; channel < 3; ++channel)
            {
                const UInt32 blended = static_cast<UInt32>(source[channel]) * weight +
                                       static_cast<UInt32>(destination[channel]) *
                                           (255u - weight);
                destination[channel] = static_cast<Byte>((blended + 127u) / 255u);
            }
            destination[3] = 255;
        }
        /// <summary>用恒定 alpha 混合一串像素。</summary>
        /// <param name="destination">目标像素数组，会被改写。</param>
        /// <param name="source">源像素数组。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <param name="alpha">混合系数，0..255。</param>
        /// <returns>混合的像素个数；指针为空时返回 0。</returns>
        static SizeType BlendArray(Byte* destination, const Byte* source, SizeType pixelCount,
                                   Byte alpha) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                Blend8888(destination + index * 4, source + index * 4, alpha);
            }
            return pixelCount;
        }
        /// <summary>按每像素 alpha 混合。</summary>
        /// <param name="destination">目标像素数组，会被改写。</param>
        /// <param name="source">源像素数组，alpha 通道参与计算。</param>
        /// <param name="pixelCount">像素个数。</param>
        /// <returns>混合的像素个数；指针为空时返回 0。</returns>
        static SizeType BlendOver(Byte* destination, const Byte* source,
                                  SizeType pixelCount) noexcept
        {
            if (destination == nullptr || source == nullptr) { return 0; }
            for (SizeType index = 0; index < pixelCount; ++index)
            {
                Blend8888(destination + index * 4, source + index * 4, source[index * 4 + 3]);
            }
            return pixelCount;
        }
    };
}
#endif  // ASL_ALGORITHMS_ALPHABLENDEFAST_H
