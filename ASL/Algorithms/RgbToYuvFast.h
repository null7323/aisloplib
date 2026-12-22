// ASL/Algorithms/RgbToYuvFast.h
// RGB 转 BT.601 / BT.709 的 YUV 分量
#ifndef ASL_ALGORITHMS_RGBTOYUVFAST_H
#define ASL_ALGORITHMS_RGBTOYUVFAST_H
#include "../Core/Types.h"
namespace ASL::Algorithms
{
    /// <summary>把 8 位 RGB 像素转成 YUV 三分量。</summary>
    /// <remarks>
    /// 亮度落在 0..1，色度以 0.5 为中点（即已加偏移的 U / V），
    /// 灰色像素因此得到 0.5 / 0.5 的中性色度；系数分别取 BT.601 与 BT.709。
    /// </remarks>
    class RgbToYuvFast final
    {
    public:
        /// <summary>静态类，禁止实例化。</summary>
        RgbToYuvFast() = delete;
        /// <summary>把 8 位分量归一化到 0..1。</summary>
        /// <param name="value">8 位分量。</param>
        /// <returns>归一化结果。</returns>
        [[nodiscard]] static Float32 ToFloat(Byte value) noexcept
        {
            return static_cast<Float32>(static_cast<Float64>(value) / 255.0);
        }
        /// <summary>按 BT.601 系数转换一个像素。</summary>
        /// <param name="red">红色分量，0..255。</param>
        /// <param name="green">绿色分量，0..255。</param>
        /// <param name="blue">蓝色分量，0..255。</param>
        /// <param name="luminance">输出亮度。</param>
        /// <param name="chromaU">输出 U 色度。</param>
        /// <param name="chromaV">输出 V 色度。</param>
        static void Convert601(Byte red, Byte green, Byte blue, Float32& luminance,
                               Float32& chromaU, Float32& chromaV) noexcept
        {
            const Float64 r = ToFloat(red);
            const Float64 g = ToFloat(green);
            const Float64 b = ToFloat(blue);
            luminance = static_cast<Float32>(0.299 * r + 0.587 * g + 0.114 * b);
            chromaU = static_cast<Float32>(-0.168736 * r - 0.331264 * g + 0.5 * b + 0.5);
            chromaV = static_cast<Float32>(0.5 * r - 0.418688 * g - 0.081312 * b + 0.5);
        }
        /// <summary>按 BT.709 系数转换一个像素。</summary>
        /// <param name="red">红色分量，0..255。</param>
        /// <param name="green">绿色分量，0..255。</param>
        /// <param name="blue">蓝色分量，0..255。</param>
        /// <param name="luminance">输出亮度。</param>
        /// <param name="chromaU">输出 U 色度。</param>
        /// <param name="chromaV">输出 V 色度。</param>
        static void Convert709(Byte red, Byte green, Byte blue, Float32& luminance,
                               Float32& chromaU, Float32& chromaV) noexcept
        {
            const Float64 r = ToFloat(red);
            const Float64 g = ToFloat(green);
            const Float64 b = ToFloat(blue);
            luminance = static_cast<Float32>(0.2126 * r + 0.7152 * g + 0.0722 * b);
            chromaU = static_cast<Float32>(-0.114572 * r - 0.385428 * g + 0.5 * b + 0.5);
            chromaV = static_cast<Float32>(0.5 * r - 0.454153 * g - 0.045847 * b + 0.5);
        }
    };
}
#endif  // ASL_ALGORITHMS_RGBTOYUVFAST_H
