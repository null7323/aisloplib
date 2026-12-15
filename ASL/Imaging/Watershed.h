#pragma once

// ============================================================================
//  ASL/Imaging/Watershed.h
//  基于优先淹没的分水岭分割 —— 对标 cv2.watershed
//
//  算法（Meyer 淹没）
//  --------------------------------------------------------------------------
//    1. 以 markers 中大于 0 的像素为各盆地的种子，标签 0 表示未标记；
//    2. 把种子邻域按「高度图」的灰度值放入 256 个桶，从低到高逐级淹没；
//    3. 若某未标记像素的 8 邻域只出现一种标签，则并入该盆地并把它的
//       未标记邻居继续入桶；若出现两种及以上标签，则标记为分水岭线 -1。
//
//  设计要点
//  --------------------------------------------------------------------------
//    * 高度图通常传梯度幅值（SobelMagnitude），盆地内部低、边界高；
//    * 桶内可能在处理过程中继续追加（邻居高度等于当前级），因此用游标
//      动态遍历而不是固定长度循环；邻居高度低于当前级时钳到当前级，
//      保证淹没顺序不回退；
//    * 输出与输入同尺寸，种子标签保持原值，分水岭线为 -1，始终为 0 的
//      像素表示与任何种子都不连通。
// ============================================================================

#include "Features.h"
#include "ImageBuffer.h"

#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>由种子点构造标记图。</summary>
    /// <param name="width">图像宽。</param>
    /// <param name="height">图像高。</param>
    /// <param name="seeds">种子点列表，第 i 个点的标签为 i+1。</param>
    /// <returns>标记图；越界种子被忽略。</returns>
    [[nodiscard]] inline Image<Int32> MakeMarkers(
        SizeType width, SizeType height, const Collections::List<Corner>& seeds)
    {
        Image<Int32> markers(width, height, 0);
        for (SizeType index = 0; index < seeds.Count(); ++index)
        {
            const Corner& seed = seeds[index];
            if (seed.X < width && seed.Y < height)
            {
                markers.At(seed.X, seed.Y) = static_cast<Int32>(index + 1);
            }
        }
        return markers;
    }

    /// <summary>分水岭分割。</summary>
    /// <param name="heights">高度图（通常为梯度幅值）。</param>
    /// <param name="markers">初始标记图，正数标签为种子，0 为未标记。</param>
    /// <returns>标签图；分水岭线为 -1，尺寸不符或空图返回空图像。</returns>
    [[nodiscard]] inline Image<Int32> Watershed(const GrayImage& heights,
                                                const Image<Int32>& markers)
    {
        Image<Int32> empty;
        if (heights.IsEmpty() || markers.IsEmpty() ||
            heights.Width() != markers.Width() || heights.Height() != markers.Height())
        {
            return empty;
        }
        const SizeType width = heights.Width();
        const SizeType height = heights.Height();
        const SizeType total = width * height;
        Image<Int32> labels = markers;

        std::vector<std::vector<SizeType>> buckets(256);
        static const Int32 offsetX[8] = { -1, 0, 1, -1, 1, -1, 0, 1 };
        static const Int32 offsetY[8] = { -1, -1, -1, 0, 0, 1, 1, 1 };

        auto Enqueue = [&](SizeType x, SizeType y, UInt8 minimumLevel)
        {
            const SizeType index = y * width + x;
            if (labels.Data()[index] != 0)
            {
                return;
            }
            const Byte value = heights.Data()[index];
            const UInt8 level = value < minimumLevel ? minimumLevel : value;
            buckets[level].push_back(index);
        };

        auto EnqueueNeighbors = [&](SizeType x, SizeType y, UInt8 minimumLevel)
        {
            for (SizeType k = 0; k < 8; ++k)
            {
                const Int64 nx = static_cast<Int64>(x) + offsetX[k];
                const Int64 ny = static_cast<Int64>(y) + offsetY[k];
                if (nx < 0 || ny < 0 || nx >= static_cast<Int64>(width) ||
                    ny >= static_cast<Int64>(height))
                {
                    continue;
                }
                Enqueue(static_cast<SizeType>(nx), static_cast<SizeType>(ny), minimumLevel);
            }
        };

        for (SizeType y = 0; y < height; ++y)
        {
            for (SizeType x = 0; x < width; ++x)
            {
                if (labels.At(x, y) > 0)
                {
                    EnqueueNeighbors(x, y, 0);
                }
            }
        }

        for (SizeType level = 0; level < 256; ++level)
        {
            std::vector<SizeType>& bucket = buckets[level];
            // 同一级处理中可能继续向当前桶追加（邻居高度相同），用游标动态遍历
            for (SizeType cursor = 0; cursor < bucket.size(); ++cursor)
            {
                const SizeType index = bucket[cursor];
                if (index >= total || labels.Data()[index] != 0)
                {
                    continue;
                }
                const SizeType x = index % width;
                const SizeType y = index / width;
                Int32 foundLabel = 0;
                bool conflict = false;
                for (SizeType k = 0; k < 8; ++k)
                {
                    const Int64 nx = static_cast<Int64>(x) + offsetX[k];
                    const Int64 ny = static_cast<Int64>(y) + offsetY[k];
                    if (nx < 0 || ny < 0 || nx >= static_cast<Int64>(width) ||
                        ny >= static_cast<Int64>(height))
                    {
                        continue;
                    }
                    const Int32 neighbor = labels.At(static_cast<SizeType>(nx),
                                                     static_cast<SizeType>(ny));
                    if (neighbor > 0)
                    {
                        if (foundLabel == 0)
                        {
                            foundLabel = neighbor;
                        }
                        else if (foundLabel != neighbor)
                        {
                            conflict = true;
                            break;
                        }
                    }
                }
                if (conflict)
                {
                    labels.Data()[index] = -1;
                    continue;
                }
                if (foundLabel == 0)
                {
                    continue;
                }
                labels.Data()[index] = foundLabel;
                EnqueueNeighbors(x, y, static_cast<UInt8>(level));
            }
        }
        return labels;
    }
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
