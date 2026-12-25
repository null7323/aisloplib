// ASL/Imaging/ColorMixLite.h
// RGB 颜色混合
#ifndef ASL_IMAGING_COLORMIXLITE_H
#define ASL_IMAGING_COLORMIXLITE_H
#include "../Core/Types.h"
#include "../String.h"
namespace ASL::Imaging
{
    /// <summary>RGB 颜色混合。</summary>
    class ColorMixLite final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        ColorMixLite() = delete;
        /// <summary>按权重混合单通道（weight 为 0 到 256，近似线性插值）。</summary>
        /// <param name="left">左侧通道。</param>
        /// <param name="right">右侧通道。</param>
        /// <param name="weight">右侧权重，0 到 256。</param>
        /// <returns>混合结果。</returns>
        [[nodiscard]] static UInt8 Channel(UInt8 left, UInt8 right, UInt32 weight) noexcept
        {
            return static_cast<UInt8>((static_cast<UInt32>(left) * (256u - weight) + static_cast<UInt32>(right) * weight) >> 8);
        }
        /// <summary>混合两个 0xRRGGBB 打包颜色。</summary>
        /// <param name="a">左侧颜色。</param>
        /// <param name="b">右侧颜色。</param>
        /// <param name="weight">右侧权重，0 到 256。</param>
        /// <returns>混合后的打包颜色。</returns>
        [[nodiscard]] static UInt32 Packed(UInt32 a, UInt32 b, UInt32 weight) noexcept
        {
                UInt32 result = 0;
                for (int shift = 0; shift < 24; shift += 8)
                {
                    const UInt8 c = Channel(static_cast<UInt8>((a >> shift) & 0xFFu),
                                            static_cast<UInt8>((b >> shift) & 0xFFu), weight);
                    result |= static_cast<UInt32>(c) << shift;
                }
                return result;
        }
        /// <summary>按比例缩放打包颜色（factor 为 0 到 256）。</summary>
        /// <param name="rgb">打包颜色。</param>
        /// <param name="factor">缩放系数。</param>
        /// <returns>缩放后的颜色。</returns>
        [[nodiscard]] static UInt32 Scale(UInt32 rgb, UInt32 factor) noexcept
        {
            return Packed(0u, rgb, factor);
        }
        /// <summary>按位反转 24 位 RGB 颜色。</summary>
        /// <param name="rgb">打包颜色。</param>
        /// <returns>反色。</returns>
        [[nodiscard]] static UInt32 Invert(UInt32 rgb) noexcept
        {
            return (~rgb) & 0xFFFFFFu;
        }
    };
}
#endif  // ASL_IMAGING_COLORMIXLITE_H
