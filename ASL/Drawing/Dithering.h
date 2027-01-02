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
#include <cstring>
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

        /// <summary>SoA 调色板上的最近色查找（无提前退出，便于编译器向量化）。</summary>
        /// <param name="reds">调色板红分量数组。</param>
        /// <param name="greens">调色板绿分量数组。</param>
        /// <param name="blues">调色板蓝分量数组。</param>
        /// <param name="count">调色板项数。</param>
        /// <param name="red">目标红。</param>
        /// <param name="green">目标绿。</param>
        /// <param name="blue">目标蓝。</param>
        /// <returns>最近调色板下标（并列取最小下标）。</returns>
        [[nodiscard]] static SizeType NearestSoA(const Int32* reds, const Int32* greens,
                                                 const Int32* blues, SizeType count,
                                                 Int32 red, Int32 green, Int32 blue) noexcept
        {
            Int32 bestIndex = 0;
            Int32 bestDistance = 0x7FFFFFFF;
            for (SizeType index = 0; index < count; ++index)
            {
                const Int32 dr = red - reds[index];
                const Int32 dg = green - greens[index];
                const Int32 db = blue - blues[index];
                const Int32 distance = dr * dr + dg * dg + db * db;
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    bestIndex = static_cast<Int32>(index);
                }
            }
            return static_cast<SizeType>(bestIndex);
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
        /// <remarks>帧性能要点：调色板预拆成 SoA 三分量；5-5-5 颜色缓存（未命中才做精确最近邻）；
        /// 误差扩散用 3 行滚动缓冲（Floyd 用两行、Atkinson 用三行）代替整幅图浮点缓冲；
        /// Bayer 阈值核外预计算 8×8 表。（实测 4-float/SSE2 布局因流量增 1/3 反而略慢，
        /// 保留 3-float AoS 让编译器自动向量化误差累加。）</remarks>
        static void ApplyPalette(UInt32* pixels, Int32 width, Int32 height,
                                 const Collections::List<UInt32>& palette,
                                 DitherKernel kernel)
        {
            if (pixels == nullptr || width <= 0 || height <= 0 || palette.IsEmpty())
            {
                return;
            }
            const SizeType paletteCount = palette.Count();
            // 调色板预拆成 SoA：内层距离循环只读 3 条连续 Int32 数组
            std::vector<Int32> paletteRed(paletteCount);
            std::vector<Int32> paletteGreen(paletteCount);
            std::vector<Int32> paletteBlue(paletteCount);
            for (SizeType index = 0; index < paletteCount; ++index)
            {
                const UInt32 color = palette[index];
                paletteRed[index] = Red(color);
                paletteGreen[index] = Green(color);
                paletteBlue[index] = Blue(color);
            }
            const Int32* reds = paletteRed.data();
            const Int32* greens = paletteGreen.data();
            const Int32* blues = paletteBlue.data();

            const bool diffusion = kernel == DitherKernel::FloydSteinberg ||
                                   kernel == DitherKernel::Atkinson;
            const bool atkinson = kernel == DitherKernel::Atkinson;
            const bool ordered = kernel == DitherKernel::Bayer4 ||
                                 kernel == DitherKernel::Bayer8;
            const Int32 extent = kernel == DitherKernel::Bayer4 ? 4 : 8;
            const Int32 mask = extent - 1;

            // 阈值表预计算（原实现每像素做两次整数取模 + 除法）
            Int32 thresholdTable[8][8] = {};
            if (ordered)
            {
                for (Int32 ty = 0; ty < extent; ++ty)
                {
                    for (Int32 tx = 0; tx < extent; ++tx)
                    {
                        thresholdTable[ty][tx] =
                            static_cast<Int32>(BayerThreshold(tx, ty, extent));
                    }
                }
            }

            // 5-5-5 颜色缓存：键为目标 RGB 各高 5 位（32768 格），未命中才做 256 色
            // 精确最近邻。与 Quantization::MapPixels 采用同一近似口径（并列取最小下标）。
            constexpr UInt16 CacheMiss = 0xFFFFu;
            std::vector<UInt16> colorCache(32768u, CacheMiss);

            // 误差滚动缓冲：每像素 3 个 float，三行滚动
            const SizeType stride = static_cast<SizeType>(width) * 3u;
            std::vector<Float32> errors;
            if (diffusion)
            {
                errors.assign(stride * 3u, 0.0f);
            }
            SizeType currentRow = 0u;

            for (Int32 y = 0; y < height; ++y)
            {
                UInt32* row = pixels + static_cast<SizeType>(y) * static_cast<SizeType>(width);
                Float32* current = diffusion ? errors.data() + currentRow * stride : nullptr;
                Float32* next = diffusion
                    ? errors.data() + ((currentRow + 1u) % 3u) * stride : nullptr;
                Float32* next2 = diffusion
                    ? errors.data() + ((currentRow + 2u) % 3u) * stride : nullptr;
                const bool hasNext = y + 1 < height;
                const bool hasNext2 = y + 2 < height;
                const Int32* thresholdRow = ordered ? thresholdTable[y & mask] : nullptr;

                for (Int32 x = 0; x < width; ++x)
                {
                    const UInt32 original = row[x];
                    Float32 red = static_cast<Float32>(Red(original));
                    Float32 green = static_cast<Float32>(Green(original));
                    Float32 blue = static_cast<Float32>(Blue(original));
                    const SizeType pixelOffset = static_cast<SizeType>(x) * 3u;

                    if (diffusion)
                    {
                        red += current[pixelOffset];
                        green += current[pixelOffset + 1u];
                        blue += current[pixelOffset + 2u];
                    }
                    if (ordered)
                    {
                        const Float32 threshold =
                            static_cast<Float32>(thresholdRow[x & mask]) - 127.5f;
                        red += threshold;
                        green += threshold;
                        blue += threshold;
                    }

                    const Int32 targetRed = ClampChannel(red);
                    const Int32 targetGreen = ClampChannel(green);
                    const Int32 targetBlue = ClampChannel(blue);
                    const UInt32 cacheKey = (static_cast<UInt32>(targetRed >> 3) << 10) |
                                            (static_cast<UInt32>(targetGreen >> 3) << 5) |
                                             static_cast<UInt32>(targetBlue >> 3);
                    UInt16 slot = colorCache[cacheKey];
                    if (slot == CacheMiss)
                    {
                        slot = static_cast<UInt16>(NearestSoA(reds, greens, blues, paletteCount,
                                                             targetRed, targetGreen, targetBlue));
                        colorCache[cacheKey] = slot;
                    }
                    const UInt32 picked = palette[slot];
                    row[x] = (original & 0xFF000000u) | (picked & 0x00FFFFFFu);

                    if (!diffusion)
                    {
                        continue;
                    }
                    const Float32 errorRed = red - static_cast<Float32>(Red(picked));
                    const Float32 errorGreen = green - static_cast<Float32>(Green(picked));
                    const Float32 errorBlue = blue - static_cast<Float32>(Blue(picked));
                    if (!atkinson)
                    {
                        // Floyd–Steinberg：7/16 → 右，3/16 5/16 1/16 → 下一行
                        if (x + 1 < width)
                        {
                            const SizeType base = static_cast<SizeType>(x + 1) * 3u;
                            const Float32 weight = 7.0f / 16.0f;
                            current[base] += errorRed * weight;
                            current[base + 1u] += errorGreen * weight;
                            current[base + 2u] += errorBlue * weight;
                        }
                        if (hasNext)
                        {
                            const Float32 w3 = 3.0f / 16.0f;
                            const Float32 w5 = 5.0f / 16.0f;
                            const Float32 w1 = 1.0f / 16.0f;
                            if (x > 0)
                            {
                                const SizeType base = static_cast<SizeType>(x - 1) * 3u;
                                next[base] += errorRed * w3;
                                next[base + 1u] += errorGreen * w3;
                                next[base + 2u] += errorBlue * w3;
                            }
                            const SizeType base = pixelOffset;
                            next[base] += errorRed * w5;
                            next[base + 1u] += errorGreen * w5;
                            next[base + 2u] += errorBlue * w5;
                            if (x + 1 < width)
                            {
                                const SizeType rightBase = static_cast<SizeType>(x + 1) * 3u;
                                next[rightBase] += errorRed * w1;
                                next[rightBase + 1u] += errorGreen * w1;
                                next[rightBase + 2u] += errorBlue * w1;
                            }
                        }
                    }
                    else
                    {
                        // Atkinson：六个邻居各 1/8，剩下 2/8 丢弃以保留对比度
                        const Float32 weight = 1.0f / 8.0f;
                        if (x + 1 < width)
                        {
                            const SizeType base = static_cast<SizeType>(x + 1) * 3u;
                            current[base] += errorRed * weight;
                            current[base + 1u] += errorGreen * weight;
                            current[base + 2u] += errorBlue * weight;
                        }
                        if (x + 2 < width)
                        {
                            const SizeType base = static_cast<SizeType>(x + 2) * 3u;
                            current[base] += errorRed * weight;
                            current[base + 1u] += errorGreen * weight;
                            current[base + 2u] += errorBlue * weight;
                        }
                        if (hasNext)
                        {
                            if (x > 0)
                            {
                                const SizeType base = static_cast<SizeType>(x - 1) * 3u;
                                next[base] += errorRed * weight;
                                next[base + 1u] += errorGreen * weight;
                                next[base + 2u] += errorBlue * weight;
                            }
                            const SizeType base = pixelOffset;
                            next[base] += errorRed * weight;
                            next[base + 1u] += errorGreen * weight;
                            next[base + 2u] += errorBlue * weight;
                            if (x + 1 < width)
                            {
                                const SizeType rightBase = static_cast<SizeType>(x + 1) * 3u;
                                next[rightBase] += errorRed * weight;
                                next[rightBase + 1u] += errorGreen * weight;
                                next[rightBase + 2u] += errorBlue * weight;
                            }
                        }
                        if (hasNext2)
                        {
                            next2[pixelOffset] += errorRed * weight;
                            next2[pixelOffset + 1u] += errorGreen * weight;
                            next2[pixelOffset + 2u] += errorBlue * weight;
                        }
                    }
                }
                if (diffusion)
                {
                    // 本行消费完毕，清零后作为三行后的缓冲复用
                    std::memset(static_cast<void*>(current), 0, sizeof(Float32) * stride);
                    currentRow = (currentRow + 1u) % 3u;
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
