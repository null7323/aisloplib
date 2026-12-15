#pragma once

// ============================================================================
//  ASL/Drawing/Dithering.h
//  抖动（dithering）——把真彩色降到有限调色板时保留视觉层次
//
//  为什么需要
//  --------------------------------------------------------------------------
//  直接把每个像素映射到最近调色板色（见 Quantization.h）会在渐变处产生
//  明显的色带。抖动用地形噪声或误差扩散把这些台阶打散成网点，人眼在正常
//  观看距离下会重新"混合"出中间色。
//
//  提供的核
//  --------------------------------------------------------------------------
//    FloydSteinberg —— 经典误差扩散，7/16 → 右，3/16 5/16 1/16 → 下一行；
//                      通用性最好，细节与噪点平衡
//    Atkinson       —— 只扩散 6/8 的误差，保留 2/8 用来提高对比度；
//                      早期 Mac 的标志性观感，暗部更"实"
//    Bayer4 / Bayer8 —— 有序抖动，用固定阈值矩阵，无误差累积；
//                      适合动画（帧间稳定、不会闪烁）
//    None           —— 不抖动，纯最近色
//
//  与量化的配合
//  --------------------------------------------------------------------------
//  典型流程是先 Quantize 得到调色板，再用这里的 ApplyPalette 带抖动重映射：
//      auto quantized = MedianCut::Quantize(pixels, count, 32);
//      Dithering::ApplyPalette(pixels, width, height, quantized.Palette,
//                              DitherKernel::FloydSteinberg);
//
//  设计
//  --------------------------------------------------------------------------
//  * 输入输出都是 ARGB（0xAARRGGBB）的 UInt32 数组，就地修改，不依赖 Bitmap；
//  * alpha 原样保留，只抖动 RGB；
//  * 误差用浮点累积（Int32 累积会丢掉小误差，渐变处容易出现断层）；
//  * Bayer 矩阵用 8×8 主表，4×4 由它按 2 倍步长采样得到，保证两种尺寸一致；
//  * 所有核都是确定性的：同样的输入永远得到同样的输出。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Features.h"
#include "../Core/Types.h"

#include <cmath>
#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>抖动核。</summary>
    enum class DitherKernel : UInt8
    {
        /// <summary>不抖动，直接取最近色。</summary>
        None = 0,
        /// <summary>Floyd–Steinberg 误差扩散。</summary>
        FloydSteinberg = 1,
        /// <summary>Atkinson 误差扩散（只扩散 6/8）。</summary>
        Atkinson = 2,
        /// <summary>4×4 Bayer 有序抖动。</summary>
        Bayer4 = 3,
        /// <summary>8×8 Bayer 有序抖动。</summary>
        Bayer8 = 4
    };

    /// <summary>抖动的实现。</summary>
    class Dithering final
    {
    private:
        /// <summary>8×8 Bayer 矩阵（值 0..63）。</summary>
        static constexpr UInt8 Bayer8Matrix[64] = {
             0, 32,  8, 40,  2, 34, 10, 42,
            48, 16, 56, 24, 50, 18, 58, 26,
            12, 44,  4, 36, 14, 46,  6, 38,
            60, 28, 52, 20, 62, 30, 54, 22,
             3, 35, 11, 43,  1, 33,  9, 41,
            51, 19, 59, 27, 49, 17, 57, 25,
            15, 47,  7, 39, 13, 45,  5, 37,
            63, 31, 55, 23, 61, 29, 53, 21
        };

        /// <summary>取红色分量。</summary>
        /// <param name="color">ARGB 颜色。</param>
        /// <returns>0 到 255。</returns>
        [[nodiscard]] static Int32 Red(UInt32 color) noexcept
        {
            return static_cast<Int32>((color >> 16) & 0xFFu);
        }

        /// <summary>取绿色分量。</summary>
        /// <param name="color">ARGB 颜色。</param>
        /// <returns>0 到 255。</returns>
        [[nodiscard]] static Int32 Green(UInt32 color) noexcept
        {
            return static_cast<Int32>((color >> 8) & 0xFFu);
        }

        /// <summary>取蓝色分量。</summary>
        /// <param name="color">ARGB 颜色。</param>
        /// <returns>0 到 255。</returns>
        [[nodiscard]] static Int32 Blue(UInt32 color) noexcept
        {
            return static_cast<Int32>(color & 0xFFu);
        }

        /// <summary>把浮点通道夹到 0..255 并四舍五入。</summary>
        /// <param name="value">输入值。</param>
        /// <returns>0 到 255。</returns>
        [[nodiscard]] static Int32 ClampChannel(Float32 value) noexcept
        {
            if (!(value > 0.0f)) { return 0; }          // 同时挡住 NaN
            if (value >= 255.0f) { return 255; }
            return static_cast<Int32>(value + 0.5f);
        }

        /// <summary>在调色板中找 RGB 欧氏距离最近的颜色。</summary>
        /// <param name="palette">调色板。</param>
        /// <param name="red">红分量。</param>
        /// <param name="green">绿分量。</param>
        /// <param name="blue">蓝分量。</param>
        /// <returns>调色板下标。</returns>
        [[nodiscard]] static SizeType Nearest(const Collections::List<UInt32>& palette,
                                              Int32 red, Int32 green, Int32 blue) noexcept
        {
            SizeType best = 0;
            Int64 bestDistance = -1;   // -1 表示还没有候选
            const SizeType count = palette.Count();
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 color = palette[index];
                const Int64 dr = static_cast<Int64>(red) - Red(color);
                const Int64 dg = static_cast<Int64>(green) - Green(color);
                const Int64 db = static_cast<Int64>(blue) - Blue(color);
                const Int64 distance = dr * dr + dg * dg + db * db;
                if (bestDistance < 0 || distance < bestDistance)
                {
                    bestDistance = distance;
                    best = index;
                    if (distance == 0) { break; }
                }
            }
            return best;
        }

        /// <summary>把误差按权重加到误差缓冲的某个位置（越界自动忽略）。</summary>
        /// <param name="errors">误差缓冲，长度为 width*height*3。</param>
        /// <param name="width">图像宽度。</param>
        /// <param name="height">图像高度。</param>
        /// <param name="x">目标列。</param>
        /// <param name="y">目标行。</param>
        /// <param name="errorRed">红色误差。</param>
        /// <param name="errorGreen">绿色误差。</param>
        /// <param name="errorBlue">蓝色误差。</param>
        /// <param name="weight">权重。</param>
        static void Spread(std::vector<Float32>& errors, Int32 width, Int32 height,
                           Int32 x, Int32 y, Float32 errorRed, Float32 errorGreen,
                           Float32 errorBlue, Float32 weight)
        {
            if (x < 0 || x >= width || y < 0 || y >= height)
            {
                return;
            }
            const SizeType base =
                (static_cast<SizeType>(y) * static_cast<SizeType>(width) +
                 static_cast<SizeType>(x)) * 3u;
            errors[base] += errorRed * weight;
            errors[base + 1] += errorGreen * weight;
            errors[base + 2] += errorBlue * weight;
        }

    public:
        /// <summary>Bayer 阈值矩阵在 (x, y) 处的归一化阈值。</summary>
        /// <param name="x">列坐标（负值按周期取模）。</param>
        /// <param name="y">行坐标（负值按周期取模）。</param>
        /// <param name="size">矩阵边长，只接受 4 或 8（其他值按 8 处理）。</param>
        /// <returns>0 到 255 的阈值。</returns>
        [[nodiscard]] static UInt32 BayerThreshold(Int32 x, Int32 y, Int32 size) noexcept
        {
            const Int32 extent = size == 4 ? 4 : 8;
            Int32 mx = x % extent;
            Int32 my = y % extent;
            if (mx < 0) { mx += extent; }
            if (my < 0) { my += extent; }
            // 4×4 矩阵就是 8×8 矩阵的左上 4×4 除以 4：
            // B8[0][1]=32 → B4[0][1]=8，B8[1][0]=48 → B4[1][0]=12，逐项成立
            const Int32 raw = Bayer8Matrix[my * 8 + mx];
            const Int32 levels = extent * extent;
            const Int32 scale = 64 / levels;   // 8×8 为 1，4×4 为 4
            // 归一化到 0..255：矩阵只有 levels 个台阶，取每档中点
            return static_cast<UInt32>(
                (static_cast<Int64>(raw / scale) * 255 + levels / 2) / levels);
        }

        /// <summary>把像素抖动映射到调色板（就地修改，保留 alpha）。</summary>
        /// <param name="pixels">ARGB 像素数组，长度至少 width*height。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="palette">调色板，不能为空。</param>
        /// <param name="kernel">抖动核。</param>
        static void ApplyPalette(UInt32* pixels, Int32 width, Int32 height,
                                 const Collections::List<UInt32>& palette,
                                 DitherKernel kernel)
        {
            if (pixels == nullptr || width <= 0 || height <= 0 || palette.IsEmpty())
            {
                return;
            }
            const bool diffusion = kernel == DitherKernel::FloydSteinberg ||
                                   kernel == DitherKernel::Atkinson;
            const bool ordered = kernel == DitherKernel::Bayer4 ||
                                 kernel == DitherKernel::Bayer8;
            const Int32 bayerSize = kernel == DitherKernel::Bayer4 ? 4 : 8;

            std::vector<Float32> errors;
            if (diffusion)
            {
                errors.assign(static_cast<SizeType>(width) * static_cast<SizeType>(height) * 3u,
                              0.0f);
            }

            for (Int32 y = 0; y < height; ++y)
            {
                for (Int32 x = 0; x < width; ++x)
                {
                    const SizeType index =
                        static_cast<SizeType>(y) * static_cast<SizeType>(width) +
                        static_cast<SizeType>(x);
                    const UInt32 original = pixels[index];
                    Float32 red = static_cast<Float32>(Red(original));
                    Float32 green = static_cast<Float32>(Green(original));
                    Float32 blue = static_cast<Float32>(Blue(original));

                    if (diffusion)
                    {
                        const SizeType base = index * 3u;
                        red += errors[base];
                        green += errors[base + 1];
                        blue += errors[base + 2];
                    }
                    if (ordered)
                    {
                        // 有序抖动：用阈值偏移代替误差扩散，帧间稳定
                        const Float32 threshold =
                            static_cast<Float32>(BayerThreshold(x, y, bayerSize)) - 127.5f;
                        red += threshold;
                        green += threshold;
                        blue += threshold;
                    }

                    const Int32 targetRed = ClampChannel(red);
                    const Int32 targetGreen = ClampChannel(green);
                    const Int32 targetBlue = ClampChannel(blue);
                    const SizeType chosen = Nearest(palette, targetRed, targetGreen, targetBlue);
                    const UInt32 picked = palette[chosen];
                    // 保留原像素的 alpha
                    pixels[index] = (original & 0xFF000000u) | (picked & 0x00FFFFFFu);

                    if (!diffusion)
                    {
                        continue;
                    }
                    // 误差用"含累计误差的浮点值 - 实际输出值"，这样小误差不会丢失
                    const Float32 errorRed = red - static_cast<Float32>(Red(picked));
                    const Float32 errorGreen = green - static_cast<Float32>(Green(picked));
                    const Float32 errorBlue = blue - static_cast<Float32>(Blue(picked));

                    if (kernel == DitherKernel::FloydSteinberg)
                    {
                        Spread(errors, width, height, x + 1, y, errorRed, errorGreen,
                               errorBlue, 7.0f / 16.0f);
                        Spread(errors, width, height, x - 1, y + 1, errorRed, errorGreen,
                               errorBlue, 3.0f / 16.0f);
                        Spread(errors, width, height, x, y + 1, errorRed, errorGreen,
                               errorBlue, 5.0f / 16.0f);
                        Spread(errors, width, height, x + 1, y + 1, errorRed, errorGreen,
                               errorBlue, 1.0f / 16.0f);
                    }
                    else
                    {
                        // Atkinson：六个邻居各 1/8，剩下 2/8 丢弃以提高对比度
                        const Float32 weight = 1.0f / 8.0f;
                        Spread(errors, width, height, x + 1, y, errorRed, errorGreen,
                               errorBlue, weight);
                        Spread(errors, width, height, x + 2, y, errorRed, errorGreen,
                               errorBlue, weight);
                        Spread(errors, width, height, x - 1, y + 1, errorRed, errorGreen,
                               errorBlue, weight);
                        Spread(errors, width, height, x, y + 1, errorRed, errorGreen,
                               errorBlue, weight);
                        Spread(errors, width, height, x + 1, y + 1, errorRed, errorGreen,
                               errorBlue, weight);
                        Spread(errors, width, height, x, y + 2, errorRed, errorGreen,
                               errorBlue, weight);
                    }
                }
            }
        }

        /// <summary>把像素抖动成两色（常用于 1 位掩码、传真、电子墨水屏）。</summary>
        /// <param name="pixels">ARGB 像素数组。</param>
        /// <param name="width">宽度。</param>
        /// <param name="height">高度。</param>
        /// <param name="dark">暗色（例如 0xFF000000）。</param>
        /// <param name="light">亮色（例如 0xFFFFFFFF）。</param>
        /// <param name="kernel">抖动核。</param>
        static void ToMonochrome(UInt32* pixels, Int32 width, Int32 height,
                                 UInt32 dark, UInt32 light, DitherKernel kernel)
        {
            Collections::List<UInt32> palette;
            palette.PushBack(dark);
            palette.PushBack(light);
            ApplyPalette(pixels, width, height, palette, kernel);
        }
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
