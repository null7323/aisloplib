#pragma once

// ============================================================================
//  ASL/Imaging/Morphology.h
//  形态学高级算子 —— 结构元构造、形态学梯度、顶帽 / 黑帽、精确距离变换
//
//  能力边界
//  --------------------------------------------------------------------------
//    * MakeStructuringElement：矩形 / 十字 / 椭圆三种结构元；
//    * MorphologyGradient：膨胀 - 腐蚀，得到"边缘厚度"，比 Sobel 更抗噪；
//    * TopHat（原图 - 开）与 BlackHat（闭 - 原图），分别提取亮细节与暗细节；
//    * DistanceTransform：每个前景像素到最近背景像素的**精确**欧氏距离
//      （Felzenszwalb 的抛物线下包络算法，O(N)，不是棋盘/倒角近似）。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 距离变换输出 FloatImage（真实距离，含小数），而不是 8 位量化值 ——
//     量化会让骨架化、分水岭这类后续处理出现台阶；
//  2. 平方距离在整数域累加，只有最后开方才引入浮点，因此 5×5 以内的
//     距离值与手算完全一致（sqrt(2)、sqrt(5) 都能逐位对上）；
//  3. 顶帽/黑帽直接用 Processing.h 的 Erode/Dilate，不重复实现形态学核心。
// ============================================================================

#include "Processing.h"

#include <cmath>
#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>结构元形状。</summary>
    enum class MorphologyShape : UInt8
    {
        /// <summary>全矩形（所有元素都为 1）。</summary>
        Rectangle = 0,
        /// <summary>十字（只保留中心行与中心列）。</summary>
        Cross,
        /// <summary>内接椭圆。</summary>
        Ellipse
    };

    /// <summary>构造结构元（非零即属于邻域）。</summary>
    /// <param name="shape">形状。</param>
    /// <param name="width">宽，偶数会向上取奇。</param>
    /// <param name="height">高，偶数会向上取奇。</param>
    /// <returns>结构元；参数为 0 时返回空图。</returns>
    [[nodiscard]] inline GrayImage MakeStructuringElement(MorphologyShape shape, SizeType width,
                                                          SizeType height)
    {
        GrayImage result;
        if (width == 0 || height == 0)
        {
            return result;
        }
        // 奇数尺寸才有明确的中心，偶数一律补成奇数（与 OpenCV 的约束一致）
        const SizeType actualWidth = (width % 2) == 0 ? width + 1 : width;
        const SizeType actualHeight = (height % 2) == 0 ? height + 1 : height;
        result.Create(actualWidth, actualHeight, 0);
        const SizeType centerX = actualWidth / 2;
        const SizeType centerY = actualHeight / 2;
        for (SizeType y = 0; y < actualHeight; ++y)
        {
            for (SizeType x = 0; x < actualWidth; ++x)
            {
                bool inside = true;
                switch (shape)
                {
                    case MorphologyShape::Cross:
                        inside = (x == centerX) || (y == centerY);
                        break;
                    case MorphologyShape::Ellipse:
                    {
                        // 半径取尺寸的一半（而不是"中心到边缘的下标差"），
                        // 这样椭圆恰好内接于 宽×高 的外接矩形：5×5 得到 21 个元素、
                        // 3×3 得到全部 9 个 —— 几何意义上的内接圆确实覆盖了 3×3 的四个角
                        const Float64 radiusX = static_cast<Float64>(actualWidth) / 2.0;
                        const Float64 radiusY = static_cast<Float64>(actualHeight) / 2.0;
                        const Float64 dx = (static_cast<Float64>(x) -
                                            static_cast<Float64>(centerX)) / radiusX;
                        const Float64 dy = (static_cast<Float64>(y) -
                                            static_cast<Float64>(centerY)) / radiusY;
                        inside = (dx * dx + dy * dy) <= 1.0 + 1e-9;
                        break;
                    }
                    default:
                        inside = true;
                        break;
                }
                result.At(x, y) = inside ? 255 : 0;
            }
        }
        return result;
    }

    namespace MorphologyDetail
    {
        /// <summary>逐像素做 <c>a - b</c>，负值夹到 0。</summary>
        /// <param name="a">被减图。</param>
        /// <param name="b">减数图。</param>
        /// <returns>差值图；尺寸不一致时返回空图。</returns>
        [[nodiscard]] inline GrayImage Subtract(const GrayImage& a, const GrayImage& b)
        {
            GrayImage result;
            if (a.IsEmpty() || !a.SameSize(b))
            {
                return result;
            }
            result.Create(a.Width(), a.Height());
            const SizeType total = a.Count();
            for (SizeType index = 0; index < total; ++index)
            {
                const int difference = static_cast<int>(a.Data()[index]) -
                                       static_cast<int>(b.Data()[index]);
                result.Data()[index] = difference > 0 ? static_cast<UInt8>(difference) : 0;
            }
            return result;
        }

        /// <summary>按位取反（<c>255 - v</c>），把背景变成前景。</summary>
        /// <param name="source">源图。</param>
        /// <returns>取反结果。</returns>
        [[nodiscard]] inline GrayImage Invert(const GrayImage& source)
        {
            GrayImage result;
            if (source.IsEmpty())
            {
                return result;
            }
            result.Create(source.Width(), source.Height());
            const SizeType total = source.Count();
            for (SizeType index = 0; index < total; ++index)
            {
                result.Data()[index] = static_cast<UInt8>(255 - source.Data()[index]);
            }
            return result;
        }

        /// <summary>逐像素求交（都非零才为 255）。</summary>
        /// <param name="a">图 a。</param>
        /// <param name="b">图 b。</param>
        /// <returns>交集图；尺寸不一致时返回空图。</returns>
        [[nodiscard]] inline GrayImage Intersect(const GrayImage& a, const GrayImage& b)
        {
            GrayImage result;
            if (a.IsEmpty() || !a.SameSize(b))
            {
                return result;
            }
            result.Create(a.Width(), a.Height());
            const SizeType total = a.Count();
            for (SizeType index = 0; index < total; ++index)
            {
                result.Data()[index] =
                    (a.Data()[index] != 0 && b.Data()[index] != 0) ? 255 : 0;
            }
            return result;
        }
    }  // namespace MorphologyDetail

    /// <summary>形态学梯度：膨胀减腐蚀。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">结构元半径。</param>
    /// <returns>梯度图。</returns>
    [[nodiscard]] inline GrayImage MorphologyGradient(const GrayImage& source, SizeType radius = 1)
    {
        return MorphologyDetail::Subtract(Dilate(source, radius), Erode(source, radius));
    }

    /// <summary>顶帽变换：原图减去开运算结果，突出比周围亮的细节。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">结构元半径，应大于待提取细节的尺度。</param>
    /// <returns>顶帽结果。</returns>
    [[nodiscard]] inline GrayImage TopHat(const GrayImage& source, SizeType radius = 1)
    {
        return MorphologyDetail::Subtract(source, Open(source, radius));
    }

    /// <summary>黑帽变换：闭运算结果减去原图，突出比周围暗的细节。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">结构元半径。</param>
    /// <returns>黑帽结果。</returns>
    [[nodiscard]] inline GrayImage BlackHat(const GrayImage& source, SizeType radius = 1)
    {
        return MorphologyDetail::Subtract(Close(source, radius), source);
    }

    /// <summary>击中击不中变换（形状检测）。</summary>
    /// <param name="source">二值源图。</param>
    /// <param name="foregroundKernel">前景核：非零处要求源图为前景。</param>
    /// <param name="backgroundKernel">背景核：非零处要求源图为背景。</param>
    /// <returns>命中位置为 255 的二值图；核为空时返回原图。</returns>
    /// <remarks>
    /// 两个核尺寸应相同；前景核与背景核在同一位置同时非零是矛盾的，
    /// 该位置永远不会命中（结果自然为 0，不需要特殊处理）。
    /// </remarks>
    [[nodiscard]] inline GrayImage HitOrMiss(const GrayImage& source,
                                             const GrayImage& foregroundKernel,
                                             const GrayImage& backgroundKernel)
    {
        if (source.IsEmpty() || foregroundKernel.IsEmpty() || backgroundKernel.IsEmpty())
        {
            return source;
        }
        // 前景核腐蚀后仍为 255 → 核内每个要求前景的位置确实都是前景；
        // 背景核腐蚀的是取反图 → 核内要求背景的位置确实都是背景
        const GrayImage hit = Erode(source, foregroundKernel);
        const GrayImage miss = Erode(MorphologyDetail::Invert(source), backgroundKernel);
        return MorphologyDetail::Intersect(hit, miss);
    }

    /// <summary>Zhang-Suen 细化（骨架提取）。</summary>
    /// <param name="source">二值图（非零即前景）。</param>
    /// <param name="maxIterations">最大迭代轮数，0 表示直到收敛（内部上限 1000）。</param>
    /// <returns>骨架图（0/255）；空图返回空。</returns>
    /// <remarks>
    /// 每轮分两个子步：子步 1 删除东南向边界点，子步 2 删除西北向边界点。
    /// 两个子步的条件互补，因此不会把一条直线整条吃掉——这是 Zhang-Suen
    /// 相对朴素细化的关键，也是实现里最容易写反的地方。
    /// </remarks>
    [[nodiscard]] inline GrayImage Skeleton(const GrayImage& source, SizeType maxIterations = 0)
    {
        GrayImage result;
        if (source.IsEmpty())
        {
            return result;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        result.Create(width, height, 0);
        const SizeType total = width * height;
        for (SizeType index = 0; index < total; ++index)
        {
            result.Data()[index] = source.Data()[index] != 0 ? 255 : 0;
        }
        if (width < 3 || height < 3)
        {
            return result;
        }
        std::vector<UInt8> remove(total, 0);
        const SizeType limit = maxIterations == 0 ? 1000 : maxIterations;
        bool changed = true;
        SizeType iteration = 0;
        while (changed && iteration < limit)
        {
            changed = false;
            for (Int32 step = 0; step < 2; ++step)
            {
                std::fill(remove.begin(), remove.end(), static_cast<UInt8>(0));
                for (SizeType y = 1; y + 1 < height; ++y)
                {
                    for (SizeType x = 1; x + 1 < width; ++x)
                    {
                        if (result.At(x, y) == 0)
                        {
                            continue;
                        }
                        // 从正上方开始顺时针：P2(北) P3(东北) ... P9(西北)
                        const bool p2 = result.At(x, y - 1) != 0;
                        const bool p3 = result.At(x + 1, y - 1) != 0;
                        const bool p4 = result.At(x + 1, y) != 0;
                        const bool p5 = result.At(x + 1, y + 1) != 0;
                        const bool p6 = result.At(x, y + 1) != 0;
                        const bool p7 = result.At(x - 1, y + 1) != 0;
                        const bool p8 = result.At(x - 1, y) != 0;
                        const bool p9 = result.At(x - 1, y - 1) != 0;

                        const Int32 neighbours = static_cast<Int32>(p2) + static_cast<Int32>(p3) +
                                                 static_cast<Int32>(p4) + static_cast<Int32>(p5) +
                                                 static_cast<Int32>(p6) + static_cast<Int32>(p7) +
                                                 static_cast<Int32>(p8) + static_cast<Int32>(p9);
                        if (neighbours < 2 || neighbours > 6)
                        {
                            continue;
                        }
                        const bool sequence[9] = {p2, p3, p4, p5, p6, p7, p8, p9, p2};
                        Int32 transitions = 0;
                        for (Int32 index = 0; index < 8; ++index)
                        {
                            if (!sequence[index] && sequence[index + 1])
                            {
                                ++transitions;
                            }
                        }
                        if (transitions != 1)
                        {
                            continue;
                        }
                        if (step == 0)
                        {
                            if (p2 && p4 && p6) { continue; }
                            if (p4 && p6 && p8) { continue; }
                        }
                        else
                        {
                            if (p2 && p4 && p8) { continue; }
                            if (p2 && p6 && p8) { continue; }
                        }
                        remove[y * width + x] = 1;
                        changed = true;
                    }
                }
                for (SizeType index = 0; index < total; ++index)
                {
                    if (remove[index] != 0)
                    {
                        result.Data()[index] = 0;
                    }
                }
            }
            ++iteration;
        }
        return result;
    }

    /// <summary>精确欧氏距离变换（前景到最近背景的平方距离开方）。</summary>
    /// <param name="binary">二值图，非零为前景。</param>
    /// <returns>距离图；背景像素距离为 0，空图返回空。</returns>
    [[nodiscard]] inline FloatImage DistanceTransform(const GrayImage& binary)
    {
        FloatImage result;
        if (binary.IsEmpty())
        {
            return result;
        }
        const SizeType width = binary.Width();
        const SizeType height = binary.Height();
        const Float64 infinity = 1e20;

        // 代价图：背景 0、前景无穷大；随后分别沿列、沿行做一维下包络变换
        std::vector<Float64> cost(width * height, infinity);
        for (SizeType index = 0; index < width * height; ++index)
        {
            if (binary.Data()[index] == 0)
            {
                cost[index] = 0.0;
            }
        }

        const SizeType longest = width > height ? width : height;
        std::vector<Float64> source(longest, 0.0);
        std::vector<Float64> output(longest, 0.0);
        std::vector<SizeType> parabola(longest, 0);
        std::vector<Float64> boundary(longest + 1, 0.0);

        // 一维距离变换：d[q] = min_p ((q - p)^2 + f[p])
        // 抛物线下包络：v 记录抛物线顶点，z 记录相邻抛物线的交点位置
        auto transform1D = [&](SizeType count) {
            SizeType k = 0;
            parabola[0] = 0;
            boundary[0] = -infinity;   // 保证下面的 while 一定在 k == 0 处停下
            boundary[1] = infinity;
            for (SizeType q = 1; q < count; ++q)
            {
                const Float64 qSquare = static_cast<Float64>(q) * static_cast<Float64>(q);
                Float64 intersection = 0.0;
                for (;;)
                {
                    const Float64 vertex = static_cast<Float64>(parabola[k]);
                    intersection = ((source[q] + qSquare) - (source[parabola[k]] + vertex * vertex)) /
                                   (2.0 * static_cast<Float64>(q) - 2.0 * vertex);
                    if (intersection > boundary[k])
                    {
                        break;
                    }
                    --k;
                }
                ++k;
                parabola[k] = q;
                boundary[k] = intersection;
                boundary[k + 1] = infinity;
            }
            k = 0;
            for (SizeType q = 0; q < count; ++q)
            {
                while (boundary[k + 1] < static_cast<Float64>(q))
                {
                    ++k;
                }
                const Float64 delta = static_cast<Float64>(q) -
                                      static_cast<Float64>(parabola[k]);
                output[q] = delta * delta + source[parabola[k]];
            }
        };

        // 先按列
        for (SizeType x = 0; x < width; ++x)
        {
            for (SizeType y = 0; y < height; ++y)
            {
                source[y] = cost[y * width + x];
            }
            transform1D(height);
            for (SizeType y = 0; y < height; ++y)
            {
                cost[y * width + x] = output[y];
            }
        }
        // 再按行
        for (SizeType y = 0; y < height; ++y)
        {
            for (SizeType x = 0; x < width; ++x)
            {
                source[x] = cost[y * width + x];
            }
            transform1D(width);
            for (SizeType x = 0; x < width; ++x)
            {
                cost[y * width + x] = output[x];
            }
        }

        result.Create(width, height);
        for (SizeType index = 0; index < width * height; ++index)
        {
            result.Data()[index] = static_cast<Float32>(std::sqrt(cost[index]));
        }
        return result;
    }
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
