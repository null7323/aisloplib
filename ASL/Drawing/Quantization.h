#pragma once

// ============================================================================
//  ASL/Drawing/Quantization.h
//  调色板量化（Median Cut）——把真彩色像素降到 N 色索引图
//
//  为什么需要
//  --------------------------------------------------------------------------
//  GIF、8 位 PNG、TGA/PCX 调色板、终端配色、嵌入式 LCD 都只能显示有限的颜色。
//  直接截断高位（每个通道保留 3 位）会产生明显的色带；中位切分按颜色的实际
//  分布划分盒子，能用同样的色数覆盖更接近原图的效果。
//
//  算法
//  --------------------------------------------------------------------------
//  1. 先做直方图（颜色 → 像素数），相同颜色只保留一项，后面全部按权重计算；
//  2. 把所有颜色放进一个大盒子，反复挑"权重最大且还能切"的盒子；
//  3. 对选中盒子在**跨度最大**的通道上排序，按累计权重的一半切开；
//  4. 每个盒子用加权平均色作为代表色；
//  5. 最后把每个像素映射到最近的调色板颜色（按 RGB 欧氏距离，带 5-5-5 缓存）。
//
//  设计
//  --------------------------------------------------------------------------
//  * 颜色统一按 ARGB（0xAARRGGBB）处理；距离只看 RGB，alpha 不参与；
//  * 唯一颜色数不超过 maxColors 时直接原样输出，不做任何平均，保证无损；
//  * 结果确定：同样的输入永远得到同样的调色板顺序与索引（排序用颜色值作次序键）；
//  * maxColors 被夹到 1..256，索引类型是 UInt8；
//  * 映射用 32768 项的 5-5-5 缓存，重复颜色只算一次最近邻。
//
//  用法
//  --------------------------------------------------------------------------
//      Drawing::MedianCut::QuantizedImage result =
//          Drawing::MedianCut::Quantize(pixels, count, 256);
//      // result.Palette[i] 是 ARGB，result.Indices[j] 是第 j 个像素的调色板下标
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Features.h"
#include "../Core/Types.h"

#include <algorithm>
#include <utility>
#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Drawing
{
    /// <summary>中位切分量化。</summary>
    class MedianCut final
    {
    public:
        /// <summary>量化结果。</summary>
        struct QuantizedImage final
        {
            /// <summary>调色板，每项为 ARGB 颜色，顺序稳定。</summary>
            Collections::List<UInt32> Palette;
            /// <summary>与输入像素一一对应的调色板下标。</summary>
            Collections::List<UInt8> Indices;
        };

    private:
        /// <summary>直方图条目：颜色与其出现次数。</summary>
        struct Entry
        {
            /// <summary>ARGB 颜色值。</summary>
            UInt32 Color;
            /// <summary>该颜色在输入中出现的像素数。</summary>
            SizeType Count;
        };

        /// <summary>盒子：直方图数组上的半开区间，以及区间内的总像素数。</summary>
        struct Box
        {
            /// <summary>区间起点（含）。</summary>
            SizeType Begin;
            /// <summary>区间终点（不含）。</summary>
            SizeType End;
            /// <summary>区间内所有条目的像素数之和。</summary>
            SizeType Weight;
        };

        /// <summary>取红色分量。</summary>
        /// <param name="color">ARGB 颜色。</param>
        /// <returns>0 到 255。</returns>
        [[nodiscard]] static UInt32 Red(UInt32 color) noexcept { return (color >> 16) & 0xFFu; }

        /// <summary>取绿色分量。</summary>
        /// <param name="color">ARGB 颜色。</param>
        /// <returns>0 到 255。</returns>
        [[nodiscard]] static UInt32 Green(UInt32 color) noexcept { return (color >> 8) & 0xFFu; }

        /// <summary>取蓝色分量。</summary>
        /// <param name="color">ARGB 颜色。</param>
        /// <returns>0 到 255。</returns>
        [[nodiscard]] static UInt32 Blue(UInt32 color) noexcept { return color & 0xFFu; }

        /// <summary>按指定通道取值。</summary>
        /// <param name="color">ARGB 颜色。</param>
        /// <param name="channel">0=红，1=绿，2=蓝。</param>
        /// <returns>分量值。</returns>
        [[nodiscard]] static UInt32 Channel(UInt32 color, int channel) noexcept
        {
            return channel == 0 ? Red(color) : (channel == 1 ? Green(color) : Blue(color));
        }

        /// <summary>找盒子内跨度最大的通道；返回 -1 表示只有一种颜色。</summary>
        /// <param name="entries">直方图。</param>
        /// <param name="box">盒子。</param>
        /// <returns>通道下标或 -1。</returns>
        [[nodiscard]] static int LargestChannel(const std::vector<Entry>& entries, const Box& box)
        {
            UInt32 low[3] = {255, 255, 255};
            UInt32 high[3] = {0, 0, 0};
            for (SizeType index = box.Begin; index < box.End; ++index)
            {
                for (int channel = 0; channel < 3; ++channel)
                {
                    const UInt32 value = Channel(entries[index].Color, channel);
                    if (value < low[channel]) { low[channel] = value; }
                    if (value > high[channel]) { high[channel] = value; }
                }
            }
            int best = -1;
            UInt32 bestRange = 0;
            for (int channel = 0; channel < 3; ++channel)
            {
                const UInt32 range = high[channel] - low[channel];
                if (range > bestRange)
                {
                    bestRange = range;
                    best = channel;
                }
            }
            return best;
        }

        /// <summary>把像素映射到调色板，写入索引。</summary>
        /// <param name="pixels">像素数组。</param>
        /// <param name="count">像素数。</param>
        /// <param name="palette">调色板。</param>
        /// <param name="indices">输出索引列表（会被重置）。</param>
        static void MapPixels(const UInt32* pixels, SizeType count,
                              const Collections::List<UInt32>& palette,
                              Collections::List<UInt8>& indices)
        {
            indices.Clear();
            indices.Reserve(count);
            // 索引是 UInt8，调色板超过 256 项时只使用前 256 项
            const SizeType paletteCount =
                palette.Count() < 256 ? palette.Count() : static_cast<SizeType>(256);
            if (paletteCount == 0)
            {
                for (SizeType index = 0; index < count; ++index)
                {
                    indices.PushBack(0);
                }
                return;
            }

            // 5-5-5 缓存：键是各通道高 5 位，0xFFFF 表示尚未计算
            std::vector<UInt16> cache(32768, 0xFFFFu);
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 color = pixels[index];
                const UInt32 key = ((Red(color) >> 3) << 10) |
                                   ((Green(color) >> 3) << 5) |
                                   (Blue(color) >> 3);
                UInt16 slot = cache[key];
                if (slot == 0xFFFFu)
                {
                    UInt32 bestDistance = 0xFFFFFFFFu;
                    SizeType bestIndex = 0;
                    for (SizeType candidate = 0; candidate < paletteCount; ++candidate)
                    {
                        const UInt32 other = palette[candidate];
                        const Int64 dr = static_cast<Int64>(Red(color)) - static_cast<Int64>(Red(other));
                        const Int64 dg = static_cast<Int64>(Green(color)) - static_cast<Int64>(Green(other));
                        const Int64 db = static_cast<Int64>(Blue(color)) - static_cast<Int64>(Blue(other));
                        const UInt32 distance =
                            static_cast<UInt32>(dr * dr + dg * dg + db * db);
                        if (distance < bestDistance)
                        {
                            bestDistance = distance;
                            bestIndex = candidate;
                            if (distance == 0) { break; }
                        }
                    }
                    slot = static_cast<UInt16>(bestIndex);
                    cache[key] = slot;
                }
                indices.PushBack(static_cast<UInt8>(slot));
            }
        }

    public:
        /// <summary>把真彩色像素量化为不超过 <paramref name="maxColors"/> 色的索引图。</summary>
        /// <param name="pixels">ARGB 像素数组。</param>
        /// <param name="count">像素数。</param>
        /// <param name="maxColors">目标颜色数，会被夹到 1..256。</param>
        /// <returns>调色板与索引；输入为空时两者都为空。</returns>
        [[nodiscard]] static QuantizedImage Quantize(const UInt32* pixels, SizeType count,
                                                     SizeType maxColors)
        {
            QuantizedImage result;
            if (pixels == nullptr || count == 0)
            {
                return result;
            }
            SizeType target = maxColors;
            if (target < 1) { target = 1; }
            if (target > 256) { target = 256; }

            // 1. 直方图：排序后合并相同颜色
            std::vector<UInt32> sorted(pixels, pixels + count);
            std::sort(sorted.begin(), sorted.end());
            std::vector<Entry> entries;
            entries.reserve(count);
            for (SizeType index = 0; index < count;)
            {
                SizeType same = 1;
                while (index + same < count && sorted[index + same] == sorted[index])
                {
                    ++same;
                }
                entries.push_back(Entry{sorted[index], same});
                index += same;
            }

            // 2. 颜色数本来就不超限：原样输出，保证无损
            if (entries.size() <= target)
            {
                for (const Entry& entry : entries)
                {
                    result.Palette.PushBack(entry.Color);
                }
                MapPixels(pixels, count, result.Palette, result.Indices);
                return result;
            }

            // 3. 中位切分
            std::vector<Box> boxes;
            boxes.push_back(Box{0, entries.size(), count});
            while (boxes.size() < target)
            {
                // 挑权重最大且还能切的盒子
                SizeType chosen = static_cast<SizeType>(-1);
                SizeType bestWeight = 0;
                for (SizeType index = 0; index < boxes.size(); ++index)
                {
                    if (boxes[index].End - boxes[index].Begin < 2) { continue; }
                    if (boxes[index].Weight > bestWeight)
                    {
                        bestWeight = boxes[index].Weight;
                        chosen = index;
                    }
                }
                if (chosen == static_cast<SizeType>(-1))
                {
                    break;  // 所有盒子都只剩一种颜色
                }

                Box& box = boxes[chosen];
                const int channel = LargestChannel(entries, box);
                if (channel < 0)
                {
                    break;
                }
                std::sort(entries.begin() + static_cast<std::ptrdiff_t>(box.Begin),
                          entries.begin() + static_cast<std::ptrdiff_t>(box.End),
                          [channel](const Entry& left, const Entry& right)
                          {
                              const UInt32 l = Channel(left.Color, channel);
                              const UInt32 r = Channel(right.Color, channel);
                              if (l != r) { return l < r; }
                              return left.Color < right.Color;  // 保证确定性
                          });

                // 按累计权重的一半找切点，且两侧都必须非空。
                // 用 >= 而不是 >：权重相等时正好切在中位，避免把一组同色拆开。
                SizeType split = box.Begin;
                SizeType accumulated = 0;
                const SizeType half = box.Weight / 2;
                for (SizeType index = box.Begin; index < box.End - 1; ++index)
                {
                    accumulated += entries[index].Count;
                    split = index + 1;
                    if (accumulated >= half)
                    {
                        break;
                    }
                }
                if (split <= box.Begin) { split = box.Begin + 1; }
                if (split >= box.End) { split = box.End - 1; }

                SizeType leftWeight = 0;
                for (SizeType index = box.Begin; index < split; ++index)
                {
                    leftWeight += entries[index].Count;
                }
                const SizeType rightWeight = box.Weight - leftWeight;
                const Box left{box.Begin, split, leftWeight};
                const Box right{split, box.End, rightWeight};
                boxes[chosen] = left;
                boxes.push_back(right);
            }

            // 4. 每个盒子求加权平均色
            for (const Box& box : boxes)
            {
                UInt64 sumAlpha = 0;
                UInt64 sumRed = 0;
                UInt64 sumGreen = 0;
                UInt64 sumBlue = 0;
                UInt64 weight = 0;
                for (SizeType index = box.Begin; index < box.End; ++index)
                {
                    const UInt32 color = entries[index].Color;
                    const UInt64 times = entries[index].Count;
                    sumAlpha += static_cast<UInt64>((color >> 24) & 0xFFu) * times;
                    sumRed += static_cast<UInt64>(Red(color)) * times;
                    sumGreen += static_cast<UInt64>(Green(color)) * times;
                    sumBlue += static_cast<UInt64>(Blue(color)) * times;
                    weight += times;
                }
                if (weight == 0)
                {
                    result.Palette.PushBack(0);
                    continue;
                }
                const UInt32 alpha = static_cast<UInt32>(sumAlpha / weight);
                const UInt32 red = static_cast<UInt32>(sumRed / weight);
                const UInt32 green = static_cast<UInt32>(sumGreen / weight);
                const UInt32 blue = static_cast<UInt32>(sumBlue / weight);
                result.Palette.PushBack((alpha << 24) | (red << 16) | (green << 8) | blue);
            }

            MapPixels(pixels, count, result.Palette, result.Indices);
            return result;
        }

        /// <summary>把像素映射到给定调色板（不修改调色板）。</summary>
        /// <param name="pixels">ARGB 像素数组。</param>
        /// <param name="count">像素数。</param>
        /// <param name="palette">调色板，最多 256 项。</param>
        /// <param name="indices">输出索引列表（会被重置）。</param>
        static void MapToPalette(const UInt32* pixels, SizeType count,
                                 const Collections::List<UInt32>& palette,
                                 Collections::List<UInt8>& indices)
        {
            MapPixels(pixels, count, palette, indices);
        }
    };
}  // namespace ASL::Drawing

#endif  // ASL_ENABLE_DRAWING
