#pragma once

// ============================================================================
//  ASL/Imaging/Segmentation.h
//  分割与局部对比度增强 —— 多阈值 Otsu、直方图反向投影、CLAHE
//
//  能力边界
//  --------------------------------------------------------------------------
//    * OtsuMultiThreshold / ThresholdMultiOtsu：把灰度分成 N 段的多阈值 Otsu，
//      用动态规划在 256 级上求全局最优（不是贪心递归，结果与分段顺序无关）；
//    * BackProject：直方图反向投影，用目标分布的直方图给每个像素打分；
//    * AdaptiveThresholdGaussian：高斯加权的局部均值阈值（比均值版更平滑）；
//    * Clahe：限制对比度的自适应直方图均衡（分块 + 裁剪 + 双线性插值）。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 多阈值 Otsu 使用恒等式「类间方差 = Σ S_j²/W_j - S²/W」把目标函数化为
//     可加形式，因此可以 DP 求全局最优；classes=2 时与单阈值 Otsu 一致；
//  2. CLAHE 的插值必须在**相邻 4 块**的 LUT 之间做双线性，直接按像素所在块
//     取 LUT 会在块边界留下明显的方格；
//  3. 所有阈值语义与 Processing.h 的 Threshold 一致：严格大于判为更亮的一类。
// ============================================================================

#include "Morphology.h"
#include "Processing.h"

#include <cmath>
#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>多阈值 Otsu：把灰度分成 <paramref name="classes"/> 段。</summary>
    /// <param name="source">源图。</param>
    /// <param name="classes">段数，至少为 2。</param>
    /// <returns>classes-1 个阈值（升序）；无法分段时返回空列表。</returns>
    [[nodiscard]] inline Collections::List<UInt8> OtsuMultiThreshold(const GrayImage& source,
                                                                     SizeType classes)
    {
        Collections::List<UInt8> thresholds;
        if (source.IsEmpty() || classes < 2)
        {
            return thresholds;
        }
        if (classes > 128)
        {
            classes = 128;   // 256 级最多切出 128 段非空区间
        }
        // 前缀权重与前缀灰度和
        Float64 weight[256] = {};
        Float64 sum[256] = {};
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        Float64 runningWeight = 0.0;
        Float64 runningSum = 0.0;
        SizeType bins[256] = {};
        for (SizeType index = 0; index < total; ++index)
        {
            ++bins[input[index]];
        }
        for (SizeType level = 0; level < 256; ++level)
        {
            runningWeight += static_cast<Float64>(bins[level]);
            runningSum += static_cast<Float64>(level) * static_cast<Float64>(bins[level]);
            weight[level] = runningWeight;
            sum[level] = runningSum;
        }
        // 区间 [a, b] 的 S²/W；权重为 0 时返回负无穷（该切分不可行）
        auto segmentScore = [&](SizeType from, SizeType to) -> Float64 {
            const Float64 w = from == 0 ? weight[to] : weight[to] - weight[from - 1];
            if (w <= 0.0)
            {
                return -1e300;
            }
            const Float64 s = from == 0 ? sum[to] : sum[to] - sum[from - 1];
            return s * s / w;
        };

        const Float64 negative = -1e300;
        std::vector<std::vector<Float64>> best(classes + 1, std::vector<Float64>(256, negative));
        std::vector<std::vector<Int32>> cut(classes + 1, std::vector<Int32>(256, -1));

        for (SizeType level = 0; level < 256; ++level)
        {
            best[1][level] = segmentScore(0, level);
        }
        for (SizeType group = 2; group <= classes; ++group)
        {
            for (SizeType level = 0; level < 256; ++level)
            {
                // 最后一段是 [split + 1, level]，split 至少留出 group-1 个非空段
                for (SizeType split = group - 2; split < level; ++split)
                {
                    const Float64 previous = best[group - 1][split];
                    if (previous <= negative)
                    {
                        continue;
                    }
                    const Float64 score = previous + segmentScore(split + 1, level);
                    if (score > best[group][level])
                    {
                        best[group][level] = score;
                        cut[group][level] = static_cast<Int32>(split);
                    }
                }
            }
        }
        if (best[classes][255] <= negative)
        {
            return thresholds;   // 非空级数不够分段
        }
        // 回溯出每段的右端点
        std::vector<UInt8> ends(classes - 1, 0);
        SizeType level = 255;
        for (SizeType group = classes; group > 1; --group)
        {
            const Int32 split = cut[group][level];
            if (split < 0)
            {
                return Collections::List<UInt8>();
            }
            ends[group - 2] = static_cast<UInt8>(split);
            level = static_cast<SizeType>(split);
        }
        for (SizeType index = 0; index < ends.size(); ++index)
        {
            thresholds.PushBack(ends[index]);
        }
        return thresholds;
    }

    /// <summary>按多阈值给像素打上分段标签。</summary>
    /// <param name="source">源图。</param>
    /// <param name="thresholds">升序阈值表（<see cref="OtsuMultiThreshold"/> 的输出）。</param>
    /// <returns>标签图（0 表示最暗一段，依次递增）；阈值为空时返回空图。</returns>
    [[nodiscard]] inline GrayImage ThresholdMultiOtsu(const GrayImage& source,
                                                      const Collections::List<UInt8>& thresholds)
    {
        GrayImage result;
        if (source.IsEmpty() || thresholds.IsEmpty())
        {
            return result;
        }
        result.Create(source.Width(), source.Height());
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            UInt8 label = 0;
            for (SizeType t = 0; t < thresholds.Count(); ++t)
            {
                if (input[index] > thresholds[t])
                {
                    ++label;
                }
                else
                {
                    break;
                }
            }
            result.Data()[index] = label;
        }
        return result;
    }

    /// <summary>直方图反向投影：用目标直方图给每个像素打分。</summary>
    /// <param name="source">源图。</param>
    /// <param name="histogram">256 bin 的直方图（通常来自目标区域）。</param>
    /// <param name="normalize">是否按直方图峰值归一化到 255。</param>
    /// <returns>概率图；直方图长度不为 256 时返回空图。</returns>
    [[nodiscard]] inline GrayImage BackProject(const GrayImage& source,
                                               const Collections::List<SizeType>& histogram,
                                               bool normalize = true)
    {
        GrayImage result;
        if (source.IsEmpty() || histogram.Count() != 256)
        {
            return result;
        }
        Float64 peak = 0.0;
        for (SizeType level = 0; level < 256; ++level)
        {
            const Float64 value = static_cast<Float64>(histogram[level]);
            if (value > peak)
            {
                peak = value;
            }
        }
        const Float64 scale = (normalize && peak > 0.0) ? 255.0 / peak : 1.0;
        result.Create(source.Width(), source.Height());
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            const Float64 value = static_cast<Float64>(histogram[input[index]]) * scale;
            result.Data()[index] = Implementation::Saturate(value);
        }
        return result;
    }

    /// <summary>高斯加权的自适应阈值（局部均值由高斯核给出）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="blockSize">邻域边长，偶数会向下取奇。</param>
    /// <param name="constant">常数偏移，越大前景越少。</param>
    /// <param name="invert">是否反转输出。</param>
    /// <returns>二值图；参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage AdaptiveThresholdGaussian(const GrayImage& source,
                                                             SizeType blockSize, Int32 constant,
                                                             bool invert = false)
    {
        GrayImage result;
        if (source.IsEmpty() || blockSize < 3)
        {
            return result;
        }
        SizeType size = blockSize;
        if ((size % 2) == 0)
        {
            --size;
        }
        // OpenCV 用这个经验公式把窗口尺寸换算成高斯 sigma
        const Float64 sigma = 0.3 * ((static_cast<Float64>(size) - 1.0) * 0.5 - 1.0) + 0.8;
        const GrayImage localMean = GaussianBlur(source, sigma);
        result.Create(source.Width(), source.Height());
        const SizeType total = source.Count();
        for (SizeType index = 0; index < total; ++index)
        {
            const Float64 value = static_cast<Float64>(source.Data()[index]);
            const Float64 limit = static_cast<Float64>(localMean.Data()[index]) -
                                  static_cast<Float64>(constant);
            const bool foreground = invert ? (value >= limit) : (value < limit);
            result.Data()[index] = foreground ? 255 : 0;
        }
        return result;
    }

    /// <summary>限制对比度的自适应直方图均衡（CLAHE）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="clipLimit">对比度限制倍数，常用 2.0~4.0；越大越接近普通均衡。</param>
    /// <param name="tilesX">水平分块数，至少为 1。</param>
    /// <param name="tilesY">垂直分块数，至少为 1。</param>
    /// <returns>增强结果；参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage Clahe(const GrayImage& source, Float64 clipLimit = 2.0,
                                         SizeType tilesX = 8, SizeType tilesY = 8)
    {
        GrayImage result;
        if (source.IsEmpty() || tilesX == 0 || tilesY == 0)
        {
            return result;
        }
        if (!(clipLimit > 0.0))
        {
            clipLimit = 2.0;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        if (tilesX > width)
        {
            tilesX = width;
        }
        if (tilesY > height)
        {
            tilesY = height;
        }
        const SizeType tileWidth = (width + tilesX - 1) / tilesX;
        const SizeType tileHeight = (height + tilesY - 1) / tilesY;

        // 每块的 LUT
        std::vector<UInt8> lookup(tilesX * tilesY * 256, 0);
        for (SizeType tileY = 0; tileY < tilesY; ++tileY)
        {
            for (SizeType tileX = 0; tileX < tilesX; ++tileX)
            {
                const SizeType left = tileX * tileWidth;
                const SizeType top = tileY * tileHeight;
                const SizeType right = std::min(left + tileWidth, width);
                const SizeType bottom = std::min(top + tileHeight, height);
                const SizeType area = (right - left) * (bottom - top);
                if (area == 0)
                {
                    continue;
                }
                SizeType histogram[256] = {};
                for (SizeType y = top; y < bottom; ++y)
                {
                    const UInt8* row = source.Row(y);
                    for (SizeType x = left; x < right; ++x)
                    {
                        ++histogram[row[x]];
                    }
                }
                // 裁剪：超过上限的部分收集起来再均匀摊回所有 bin
                const SizeType limit = std::max<SizeType>(
                    1, static_cast<SizeType>(clipLimit * static_cast<Float64>(area) / 256.0));
                SizeType excess = 0;
                for (SizeType level = 0; level < 256; ++level)
                {
                    if (histogram[level] > limit)
                    {
                        excess += histogram[level] - limit;
                        histogram[level] = limit;
                    }
                }
                const SizeType share = excess / 256;
                const SizeType remainder = excess % 256;
                for (SizeType level = 0; level < 256; ++level)
                {
                    histogram[level] += share;
                }
                for (SizeType level = 0; level < remainder; ++level)
                {
                    ++histogram[level];
                }
                // 累积分布 → LUT
                SizeType accumulated = 0;
                UInt8* lut = lookup.data() + (tileY * tilesX + tileX) * 256;
                for (SizeType level = 0; level < 256; ++level)
                {
                    accumulated += histogram[level];
                    const SizeType scaled = (accumulated * 255 + area / 2) / area;
                    lut[level] = scaled > 255 ? 255 : static_cast<UInt8>(scaled);
                }
            }
        }

        result.Create(width, height);
        for (SizeType y = 0; y < height; ++y)
        {
            UInt8* row = result.Row(y);
            // 像素落在哪两块之间：以块中心为锚点
            const Float64 gy = (static_cast<Float64>(y) + 0.5) /
                                   static_cast<Float64>(tileHeight) - 0.5;
            const Float64 clampedY = gy < 0.0 ? 0.0 : gy;
            SizeType y0 = static_cast<SizeType>(clampedY);
            if (y0 >= tilesY) { y0 = tilesY - 1; }
            const SizeType y1 = y0 + 1 < tilesY ? y0 + 1 : tilesY - 1;
            Float64 fy = clampedY - static_cast<Float64>(y0);
            if (fy < 0.0) { fy = 0.0; }
            if (fy > 1.0) { fy = 1.0; }
            for (SizeType x = 0; x < width; ++x)
            {
                const Float64 gx = (static_cast<Float64>(x) + 0.5) /
                                       static_cast<Float64>(tileWidth) - 0.5;
                const Float64 clampedX = gx < 0.0 ? 0.0 : gx;
                SizeType x0 = static_cast<SizeType>(clampedX);
                if (x0 >= tilesX) { x0 = tilesX - 1; }
                const SizeType x1 = x0 + 1 < tilesX ? x0 + 1 : tilesX - 1;
                Float64 fx = clampedX - static_cast<Float64>(x0);
                if (fx < 0.0) { fx = 0.0; }
                if (fx > 1.0) { fx = 1.0; }

                const UInt8 value = source.At(x, y);
                const Float64 topLeft =
                    static_cast<Float64>(lookup[(y0 * tilesX + x0) * 256 + value]);
                const Float64 topRight =
                    static_cast<Float64>(lookup[(y0 * tilesX + x1) * 256 + value]);
                const Float64 bottomLeft =
                    static_cast<Float64>(lookup[(y1 * tilesX + x0) * 256 + value]);
                const Float64 bottomRight =
                    static_cast<Float64>(lookup[(y1 * tilesX + x1) * 256 + value]);
                const Float64 top = topLeft * (1.0 - fx) + topRight * fx;
                const Float64 bottom = bottomLeft * (1.0 - fx) + bottomRight * fx;
                row[x] = Implementation::Saturate(top * (1.0 - fy) + bottom * fy);
            }
        }
        return result;
    }
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
