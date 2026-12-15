#pragma once

// ============================================================================
//  ASL/Imaging/Analysis.h
//  图像分析 —— 连通域、包围盒、矩、模板匹配
//
//  能力边界
//  --------------------------------------------------------------------------
//    连通域：4/8 邻接标记（显式栈遍历，深图也不会爆栈），同时累计面积、
//            包围盒、质心；标签从 1 开始，0 表示背景，组件顺序即扫描顺序；
//    形状：非零包围盒、二值矩 / 中心矩、Hu 的 7 个不变矩（平移/旋转/缩放不敏感）；
//    匹配：归一化互相关（NCC）模板匹配，对线性亮度变化免疫；
//    统计：均值与标准差、非零计数。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 连通域用「扫描 + 泛洪」而不是两遍并查集：实现短、标签天然按扫描顺序，
//     代价是多一次邻域访问，但避免了并查集的路径压缩与标签重映射两处易错点；
//  2. 遍历一律用显式栈，图像再大也不会因为递归深度触发栈溢出；
//  3. 矩的计算把「二值模式」与「灰度加权模式」分开，binary=true 时每个前景像素
//     权重为 1（与 OpenCV 的 moments 对二值图的行为一致），否则用 v/255 加权。
// ============================================================================

#include "ImageBuffer.h"

#include <algorithm>
#include <cmath>
#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>单个连通区域的统计信息。</summary>
    struct ComponentStats final
    {
        /// <summary>标签（1 起，与 <c>Labels</c> 中的值一致）。</summary>
        SizeType Label = 0;
        /// <summary>像素个数。</summary>
        SizeType Area = 0;
        /// <summary>包围盒左边界（含）。</summary>
        SizeType Left = 0;
        /// <summary>包围盒上边界（含）。</summary>
        SizeType Top = 0;
        /// <summary>包围盒右边界（含）。</summary>
        SizeType Right = 0;
        /// <summary>包围盒下边界（含）。</summary>
        SizeType Bottom = 0;
        /// <summary>质心横坐标（像素中心为整数坐标）。</summary>
        Float64 CentroidX = 0.0;
        /// <summary>质心纵坐标。</summary>
        Float64 CentroidY = 0.0;

        /// <summary>包围盒宽（像素个数）。</summary>
        /// <returns>Right - Left + 1。</returns>
        [[nodiscard]] SizeType Width() const noexcept { return Right - Left + 1; }

        /// <summary>包围盒高（像素个数）。</summary>
        /// <returns>Bottom - Top + 1。</returns>
        [[nodiscard]] SizeType Height() const noexcept { return Bottom - Top + 1; }
    };

    /// <summary>连通域标记结果。</summary>
    struct ComponentResult final
    {
        /// <summary>标签图：0 为背景，1..N 对应 <c>Components[N-1]</c>。</summary>
        Image<UInt32> Labels;
        /// <summary>按扫描顺序排列的组件统计。</summary>
        Collections::List<ComponentStats> Components;

        /// <summary>组件个数。</summary>
        /// <returns>Components 的长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return Components.Count(); }
    };

    /// <summary>连通域标记（输入按「非零即前景」处理）。</summary>
    /// <param name="binary">二值图（任意非零值都算前景）。</param>
    /// <param name="eightConnectivity">true 用 8 邻接，false 用 4 邻接。</param>
    /// <returns>标签图与组件统计；空输入返回空结果。</returns>
    [[nodiscard]] inline ComponentResult ConnectedComponents(const GrayImage& binary,
                                                             bool eightConnectivity = true)
    {
        ComponentResult result;
        if (binary.IsEmpty())
        {
            return result;
        }
        const SizeType width = binary.Width();
        const SizeType height = binary.Height();
        const SizeType total = width * height;
        result.Labels.Create(width, height, 0);

        UInt32* labels = result.Labels.Data();
        const UInt8* input = binary.Data();
        std::vector<SizeType> stack;

        // 8 邻接与 4 邻接的偏移表；8 邻接必须排除自身（dx == 0 && dy == 0）
        static const Int32 offsetX8[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
        static const Int32 offsetY8[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
        static const Int32 offsetX4[4] = {0, -1, 1, 0};
        static const Int32 offsetY4[4] = {-1, 0, 0, 1};
        const Int32* offsetX = eightConnectivity ? offsetX8 : offsetX4;
        const Int32* offsetY = eightConnectivity ? offsetY8 : offsetY4;
        const SizeType neighbours = eightConnectivity ? 8 : 4;

        UInt32 nextLabel = 0;
        for (SizeType seed = 0; seed < total; ++seed)
        {
            if (input[seed] == 0 || labels[seed] != 0)
            {
                continue;
            }
            ++nextLabel;
            ComponentStats stats;
            stats.Label = nextLabel;
            stats.Left = seed % width;
            stats.Right = stats.Left;
            stats.Top = seed / width;
            stats.Bottom = stats.Top;
            Float64 sumX = 0.0;
            Float64 sumY = 0.0;

            stack.clear();
            stack.push_back(seed);
            labels[seed] = nextLabel;
            while (!stack.empty())
            {
                const SizeType index = stack.back();
                stack.pop_back();
                const SizeType x = index % width;
                const SizeType y = index / width;
                ++stats.Area;
                sumX += static_cast<Float64>(x);
                sumY += static_cast<Float64>(y);
                stats.Left = std::min(stats.Left, x);
                stats.Right = std::max(stats.Right, x);
                stats.Top = std::min(stats.Top, y);
                stats.Bottom = std::max(stats.Bottom, y);

                for (SizeType k = 0; k < neighbours; ++k)
                {
                    const Int64 nx = static_cast<Int64>(x) + offsetX[k];
                    const Int64 ny = static_cast<Int64>(y) + offsetY[k];
                    if (nx < 0 || ny < 0 || nx >= static_cast<Int64>(width) ||
                        ny >= static_cast<Int64>(height))
                    {
                        continue;
                    }
                    const SizeType neighbour =
                        static_cast<SizeType>(ny) * width + static_cast<SizeType>(nx);
                    if (input[neighbour] == 0 || labels[neighbour] != 0)
                    {
                        continue;
                    }
                    labels[neighbour] = nextLabel;
                    stack.push_back(neighbour);
                }
            }

            const Float64 area = static_cast<Float64>(stats.Area);
            stats.CentroidX = sumX / area;
            stats.CentroidY = sumY / area;
            result.Components.PushBack(stats);
        }
        return result;
    }

    /// <summary>包围盒（右/下边界为闭区间）。</summary>
    struct BoundingBox final
    {
        /// <summary>左边界（含）。</summary>
        SizeType Left = 0;
        /// <summary>上边界（含）。</summary>
        SizeType Top = 0;
        /// <summary>右边界（含）。</summary>
        SizeType Right = 0;
        /// <summary>下边界（含）。</summary>
        SizeType Bottom = 0;
        /// <summary>是否存在非零像素。</summary>
        bool Valid = false;
    };

    /// <summary>求所有非零像素的包围盒。</summary>
    /// <param name="source">源图。</param>
    /// <returns>包围盒；没有非零像素时 <c>Valid</c> 为 false。</returns>
    [[nodiscard]] inline BoundingBox NonZeroBounds(const GrayImage& source)
    {
        BoundingBox box;
        if (source.IsEmpty())
        {
            return box;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        const UInt8* input = source.Data();
        for (SizeType y = 0; y < height; ++y)
        {
            for (SizeType x = 0; x < width; ++x)
            {
                if (input[y * width + x] == 0)
                {
                    continue;
                }
                if (!box.Valid)
                {
                    box.Valid = true;
                    box.Left = x;
                    box.Right = x;
                    box.Top = y;
                    box.Bottom = y;
                    continue;
                }
                box.Left = std::min(box.Left, x);
                box.Right = std::max(box.Right, x);
                box.Top = std::min(box.Top, y);
                box.Bottom = std::max(box.Bottom, y);
            }
        }
        return box;
    }

    /// <summary>非零像素个数。</summary>
    /// <param name="source">源图。</param>
    /// <returns>非零像素数。</returns>
    [[nodiscard]] inline SizeType CountNonZero(const GrayImage& source)
    {
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        SizeType count = 0;
        for (SizeType index = 0; index < total; ++index)
        {
            if (input[index] != 0)
            {
                ++count;
            }
        }
        return count;
    }

    /// <summary>图像矩（空间矩 + 中心矩）。</summary>
    struct Moments final
    {
        /// <summary>零阶矩（权重和）。</summary>
        Float64 M00 = 0.0;
        /// <summary>一阶矩 x。</summary>
        Float64 M10 = 0.0;
        /// <summary>一阶矩 y。</summary>
        Float64 M01 = 0.0;
        /// <summary>二阶中心矩 xx。</summary>
        Float64 Mu20 = 0.0;
        /// <summary>二阶中心矩 yy。</summary>
        Float64 Mu02 = 0.0;
        /// <summary>二阶中心矩 xy。</summary>
        Float64 Mu11 = 0.0;
        /// <summary>质心 x。</summary>
        Float64 CentroidX = 0.0;
        /// <summary>质心 y。</summary>
        Float64 CentroidY = 0.0;
    };

    /// <summary>计算图像矩。</summary>
    /// <param name="source">源图。</param>
    /// <param name="binary">true 时每个非零像素权重为 1，false 时用 v/255 加权。</param>
    /// <returns>矩；空图或权重和为 0 时各字段为 0。</returns>
    [[nodiscard]] inline Moments ComputeMoments(const GrayImage& source, bool binary = true)
    {
        Moments moments;
        if (source.IsEmpty())
        {
            return moments;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        const UInt8* input = source.Data();
        for (SizeType y = 0; y < height; ++y)
        {
            const Float64 fy = static_cast<Float64>(y);
            for (SizeType x = 0; x < width; ++x)
            {
                const UInt8 value = input[y * width + x];
                if (value == 0)
                {
                    continue;
                }
                const Float64 weight = binary ? 1.0
                                              : static_cast<Float64>(value) / 255.0;
                const Float64 fx = static_cast<Float64>(x);
                moments.M00 += weight;
                moments.M10 += weight * fx;
                moments.M01 += weight * fy;
            }
        }
        if (moments.M00 <= 0.0)
        {
            return moments;
        }
        moments.CentroidX = moments.M10 / moments.M00;
        moments.CentroidY = moments.M01 / moments.M00;
        for (SizeType y = 0; y < height; ++y)
        {
            const Float64 dy = static_cast<Float64>(y) - moments.CentroidY;
            for (SizeType x = 0; x < width; ++x)
            {
                const UInt8 value = input[y * width + x];
                if (value == 0)
                {
                    continue;
                }
                const Float64 weight = binary ? 1.0
                                              : static_cast<Float64>(value) / 255.0;
                const Float64 dx = static_cast<Float64>(x) - moments.CentroidX;
                moments.Mu20 += weight * dx * dx;
                moments.Mu02 += weight * dy * dy;
                moments.Mu11 += weight * dx * dy;
            }
        }
        return moments;
    }

    /// <summary>Hu 的 7 个不变矩（对平移、旋转、缩放不敏感）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>长度 7 的列表；空图或零阶矩为 0 时返回全 0。</returns>
    [[nodiscard]] inline Collections::List<Float64> HuMoments(const GrayImage& source)
    {
        Collections::List<Float64> result;
        result.Resize(7, 0.0);
        if (source.IsEmpty())
        {
            return result;
        }
        // 先算到三阶中心矩，再做归一化
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        const UInt8* input = source.Data();
        const Moments base = ComputeMoments(source, true);
        if (base.M00 <= 0.0)
        {
            return result;
        }
        Float64 mu20 = 0.0;
        Float64 mu02 = 0.0;
        Float64 mu11 = 0.0;
        Float64 mu30 = 0.0;
        Float64 mu03 = 0.0;
        Float64 mu21 = 0.0;
        Float64 mu12 = 0.0;
        for (SizeType y = 0; y < height; ++y)
        {
            const Float64 dy = static_cast<Float64>(y) - base.CentroidY;
            for (SizeType x = 0; x < width; ++x)
            {
                if (input[y * width + x] == 0)
                {
                    continue;
                }
                const Float64 dx = static_cast<Float64>(x) - base.CentroidX;
                mu20 += dx * dx;
                mu02 += dy * dy;
                mu11 += dx * dy;
                mu30 += dx * dx * dx;
                mu03 += dy * dy * dy;
                mu21 += dx * dx * dy;
                mu12 += dx * dy * dy;
            }
        }
        // 归一化：eta_pq = mu_pq / m00^(1 + (p+q)/2)
        const Float64 m00 = base.M00;
        auto normalize = [m00](Float64 value, Int32 p, Int32 q) {
            const Float64 exponent = 1.0 + static_cast<Float64>(p + q) / 2.0;
            return value / std::pow(m00, exponent);
        };
        const Float64 n20 = normalize(mu20, 2, 0);
        const Float64 n02 = normalize(mu02, 0, 2);
        const Float64 n11 = normalize(mu11, 1, 1);
        const Float64 n30 = normalize(mu30, 3, 0);
        const Float64 n03 = normalize(mu03, 0, 3);
        const Float64 n21 = normalize(mu21, 2, 1);
        const Float64 n12 = normalize(mu12, 1, 2);

        result[0] = n20 + n02;
        result[1] = (n20 - n02) * (n20 - n02) + 4.0 * n11 * n11;
        result[2] = (n30 - 3.0 * n12) * (n30 - 3.0 * n12) +
                    (3.0 * n21 - n03) * (3.0 * n21 - n03);
        result[3] = (n30 + n12) * (n30 + n12) + (n21 + n03) * (n21 + n03);
        result[4] = (n30 - 3.0 * n12) * (n30 + n12) *
                        ((n30 + n12) * (n30 + n12) - 3.0 * (n21 + n03) * (n21 + n03)) +
                    (3.0 * n21 - n03) * (n21 + n03) *
                        (3.0 * (n30 + n12) * (n30 + n12) - (n21 + n03) * (n21 + n03));
        result[5] = (n20 - n02) * ((n30 + n12) * (n30 + n12) -
                                   (n21 + n03) * (n21 + n03)) +
                    4.0 * n11 * (n30 + n12) * (n21 + n03);
        result[6] = (3.0 * n21 - n03) * (n30 + n12) *
                        ((n30 + n12) * (n30 + n12) - 3.0 * (n21 + n03) * (n21 + n03)) +
                    (3.0 * n12 - n30) * (n21 + n03) *
                        (3.0 * (n30 + n12) * (n30 + n12) - (n21 + n03) * (n21 + n03));
        return result;
    }

    /// <summary>均值与标准差（总体标准差，除以 N）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="mean">均值输出。</param>
    /// <param name="standardDeviation">标准差输出。</param>
    /// <returns>源图非空时 true。</returns>
    inline bool MeanStdDev(const GrayImage& source, Float64& mean, Float64& standardDeviation)
    {
        if (source.IsEmpty())
        {
            return false;
        }
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        Float64 sum = 0.0;
        for (SizeType index = 0; index < total; ++index)
        {
            sum += static_cast<Float64>(input[index]);
        }
        const Float64 average = sum / static_cast<Float64>(total);
        Float64 variance = 0.0;
        for (SizeType index = 0; index < total; ++index)
        {
            const Float64 delta = static_cast<Float64>(input[index]) - average;
            variance += delta * delta;
        }
        mean = average;
        standardDeviation = std::sqrt(variance / static_cast<Float64>(total));
        return true;
    }

    /// <summary>归一化互相关（NCC）模板匹配。</summary>
    /// <param name="image">被搜索的图像。</param>
    /// <param name="pattern">模板，尺寸不得大于图像。</param>
    /// <param name="bestX">最佳位置左上角横坐标。</param>
    /// <param name="bestY">最佳位置左上角纵坐标。</param>
    /// <param name="bestScore">最佳得分（-1..1，1 表示完全一致）。</param>
    /// <returns>找到可用位置时 true；尺寸非法或模板方差为 0 时 false。</returns>
    [[nodiscard]] inline bool TemplateMatch(const GrayImage& image, const GrayImage& pattern,
                                            SizeType& bestX, SizeType& bestY,
                                            Float64& bestScore)
    {
        bestX = 0;
        bestY = 0;
        bestScore = -1.0;
        if (image.IsEmpty() || pattern.IsEmpty() || pattern.Width() > image.Width() ||
            pattern.Height() > image.Height())
        {
            return false;
        }
        const SizeType templateWidth = pattern.Width();
        const SizeType templateHeight = pattern.Height();
        const SizeType templateCount = templateWidth * templateHeight;

        // 模板的均值与去均值后的平方和只算一次
        Float64 templateMean = 0.0;
        for (SizeType index = 0; index < templateCount; ++index)
        {
            templateMean += static_cast<Float64>(pattern.Data()[index]);
        }
        templateMean /= static_cast<Float64>(templateCount);
        std::vector<Float64> centred(templateCount, 0.0);
        Float64 templateEnergy = 0.0;
        for (SizeType index = 0; index < templateCount; ++index)
        {
            centred[index] = static_cast<Float64>(pattern.Data()[index]) - templateMean;
            templateEnergy += centred[index] * centred[index];
        }
        if (templateEnergy <= 1e-12)
        {
            return false;   // 常量模板没有可匹配的结构
        }

        bool found = false;
        for (SizeType y = 0; y + templateHeight <= image.Height(); ++y)
        {
            for (SizeType x = 0; x + templateWidth <= image.Width(); ++x)
            {
                Float64 imageMean = 0.0;
                for (SizeType ty = 0; ty < templateHeight; ++ty)
                {
                    const UInt8* row = image.Row(y + ty) + x;
                    for (SizeType tx = 0; tx < templateWidth; ++tx)
                    {
                        imageMean += static_cast<Float64>(row[tx]);
                    }
                }
                imageMean /= static_cast<Float64>(templateCount);

                Float64 covariance = 0.0;
                Float64 imageEnergy = 0.0;
                for (SizeType ty = 0; ty < templateHeight; ++ty)
                {
                    const UInt8* row = image.Row(y + ty) + x;
                    for (SizeType tx = 0; tx < templateWidth; ++tx)
                    {
                        const Float64 value =
                            static_cast<Float64>(row[tx]) - imageMean;
                        covariance += value * centred[ty * templateWidth + tx];
                        imageEnergy += value * value;
                    }
                }
                if (imageEnergy <= 1e-12)
                {
                    continue;   // 该窗口是常量，相关性无定义
                }
                const Float64 score = covariance / std::sqrt(imageEnergy * templateEnergy);
                if (score > bestScore)
                {
                    bestScore = score;
                    bestX = x;
                    bestY = y;
                    found = true;
                }
            }
        }
        return found;
    }
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
