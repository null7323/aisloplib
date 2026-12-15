#pragma once

// ============================================================================
//  ASL/Imaging/Features.h
//  角点检测与图像金字塔 —— 对标 cv2.cornerHarris / goodFeaturesToTrack /
//  FAST / pyrDown / pyrUp
//
//  能力边界
//  --------------------------------------------------------------------------
//    * HarrisResponse / ShiTomasiResponse：角点响应图（浮点，未归一化）；
//    * ExtractCorners：响应图 → 角点列表（非极大抑制 + 阈值 + 按强度截断）；
//    * HarrisCorners / GoodFeatures：上面两步的便捷组合；
//    * FastCorners：FAST-9 角点（16 邻域圆环上连续 9 点同向明暗），
//      可选 3×3 非极大抑制；
//    * PyrDown / PyrUp：高斯金字塔下降/上升（尺寸按 ((n+1)/2) 与 2n 变化）。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 响应图用 Float64 中间累加、Float32 输出：Harris 的 R 值量级随图像梯度
//     平方增长（可能到 1e8），用 8 位量化会直接毁掉排序；
//  2. 窗口求和走积分图（前缀和），块大小改变不会退化成 O(N·k²)；
//  3. FAST 的圆环判定用「双倍数组 + 单次扫描」找最长同号游程，
//     避免对每个起始位置重复扫描 9 个点；
//  4. PyrUp 用直接映射（偶数点 1-6-1 平滑、奇数点相邻均值）而不是
//     "插零 + 卷积"：两者数学等价，但直接映射在边界上可以用复制策略，
//     不会在图像最外一圈出现变暗。
// ============================================================================

#include "Processing.h"

#include <algorithm>
#include <cmath>
#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>角点（整数坐标 + 响应强度）。</summary>
    struct Corner final
    {
        /// <summary>列下标。</summary>
        SizeType X = 0;
        /// <summary>行下标。</summary>
        SizeType Y = 0;
        /// <summary>响应强度（Harris 的 R 或 FAST 的弧上梯度绝对值之和）。</summary>
        Float64 Response = 0.0;
    };

    namespace FeatureDetail
    {
        /// <summary>从积分图取矩形和（左闭右开）。</summary>
        /// <param name="prefix">(w+1)×(h+1) 的前缀和。</param>
        /// <param name="width">图像宽。</param>
        /// <param name="left">左边界。</param>
        /// <param name="top">上边界。</param>
        /// <param name="right">右边界（不含）。</param>
        /// <param name="bottom">下边界（不含）。</param>
        /// <returns>矩形内的和。</returns>
        [[nodiscard]] inline Float64 RectSum(const std::vector<Float64>& prefix, SizeType width,
                                             SizeType left, SizeType top, SizeType right,
                                             SizeType bottom)
        {
            const SizeType stride = width + 1;
            return prefix[bottom * stride + right] - prefix[top * stride + right] -
                   prefix[bottom * stride + left] + prefix[top * stride + left];
        }

        /// <summary>构造乘积的前缀和（用于块窗口求和）。</summary>
        /// <param name="gradientX">水平梯度。</param>
        /// <param name="gradientY">垂直梯度。</param>
        /// <param name="xx">输出 xx 前缀和。</param>
        /// <param name="yy">输出 yy 前缀和。</param>
        /// <param name="xy">输出 xy 前缀和。</param>
        inline void BuildProductSums(const FloatImage& gradientX, const FloatImage& gradientY,
                                     std::vector<Float64>& xx, std::vector<Float64>& yy,
                                     std::vector<Float64>& xy)
        {
            const SizeType width = gradientX.Width();
            const SizeType height = gradientX.Height();
            const SizeType stride = width + 1;
            xx.assign(stride * (height + 1), 0.0);
            yy.assign(stride * (height + 1), 0.0);
            xy.assign(stride * (height + 1), 0.0);
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType x = 0; x < width; ++x)
                {
                    const Float64 ix = static_cast<Float64>(gradientX.At(x, y));
                    const Float64 iy = static_cast<Float64>(gradientY.At(x, y));
                    const SizeType current = (y + 1) * stride + (x + 1);
                    const SizeType above = y * stride + (x + 1);
                    const SizeType leftIndex = (y + 1) * stride + x;
                    const SizeType corner = y * stride + x;
                    xx[current] = ix * ix + xx[above] + xx[leftIndex] - xx[corner];
                    yy[current] = iy * iy + yy[above] + yy[leftIndex] - yy[corner];
                    xy[current] = ix * iy + xy[above] + xy[leftIndex] - xy[corner];
                }
            }
        }

        /// <summary>沿一个方向做 2 倍扩张（偶数点 1-6-1，奇数点相邻均值）。</summary>
        /// <param name="source">源数据。</param>
        /// <param name="count">源长度。</param>
        /// <param name="output">输出，长度为 2*count。</param>
        inline void ExpandAxis(const Float64* source, SizeType count, Float64* output)
        {
            for (SizeType index = 0; index < count * 2; ++index)
            {
                const SizeType base = index / 2;
                if ((index % 2) == 0)
                {
                    const Float64 previous =
                        static_cast<Float64>(source[base > 0 ? base - 1 : 0]);
                    const Float64 current = static_cast<Float64>(source[base]);
                    const Float64 next =
                        static_cast<Float64>(source[base + 1 < count ? base + 1 : count - 1]);
                    output[index] = (previous + 6.0 * current + next) / 8.0;
                }
                else
                {
                    const Float64 current = static_cast<Float64>(source[base]);
                    const Float64 next =
                        static_cast<Float64>(source[base + 1 < count ? base + 1 : count - 1]);
                    output[index] = (current + next) / 2.0;
                }
            }
        }
    }  // namespace FeatureDetail

    /// <summary>Harris 角点响应图：<c>R = det(M) - k·trace(M)²</c>。</summary>
    /// <param name="source">源图。</param>
    /// <param name="blockSize">窗口边长（奇数化向上取整），常用 3 或 5。</param>
    /// <param name="k">经验系数，常用 0.04~0.06。</param>
    /// <param name="mode">Sobel 的边界策略。</param>
    /// <returns>响应图（可能为负）；空图返回空。</returns>
    [[nodiscard]] inline FloatImage HarrisResponse(const GrayImage& source,
                                                   SizeType blockSize = 3,
                                                   Float64 k = 0.04,
                                                   BorderMode mode = BorderMode::Replicate)
    {
        FloatImage response;
        if (source.IsEmpty())
        {
            return response;
        }
        if (blockSize < 1)
        {
            blockSize = 1;
        }
        FloatImage gradientX;
        FloatImage gradientY;
        Sobel(source, gradientX, gradientY, mode);

        std::vector<Float64> xx;
        std::vector<Float64> yy;
        std::vector<Float64> xy;
        FeatureDetail::BuildProductSums(gradientX, gradientY, xx, yy, xy);

        const SizeType width = source.Width();
        const SizeType height = source.Height();
        const SizeType radius = blockSize / 2;
        response.Create(width, height);
        for (SizeType y = 0; y < height; ++y)
        {
            const SizeType top = y > radius ? y - radius : 0;
            const SizeType bottom = std::min(y + radius + 1, height);
            for (SizeType x = 0; x < width; ++x)
            {
                const SizeType left = x > radius ? x - radius : 0;
                const SizeType right = std::min(x + radius + 1, width);
                const Float64 sxx = FeatureDetail::RectSum(xx, width, left, top, right, bottom);
                const Float64 syy = FeatureDetail::RectSum(yy, width, left, top, right, bottom);
                const Float64 sxy = FeatureDetail::RectSum(xy, width, left, top, right, bottom);
                const Float64 determinant = sxx * syy - sxy * sxy;
                const Float64 trace = sxx + syy;
                response.At(x, y) = static_cast<Float32>(determinant - k * trace * trace);
            }
        }
        return response;
    }

    /// <summary>Shi-Tomasi 响应图：<c>R = min(λ1, λ2)</c>。</summary>
    /// <param name="source">源图。</param>
    /// <param name="blockSize">窗口边长。</param>
    /// <param name="mode">Sobel 的边界策略。</param>
    /// <returns>响应图（非负）；空图返回空。</returns>
    [[nodiscard]] inline FloatImage ShiTomasiResponse(const GrayImage& source,
                                                      SizeType blockSize = 3,
                                                      BorderMode mode = BorderMode::Replicate)
    {
        FloatImage response;
        if (source.IsEmpty())
        {
            return response;
        }
        if (blockSize < 1)
        {
            blockSize = 1;
        }
        FloatImage gradientX;
        FloatImage gradientY;
        Sobel(source, gradientX, gradientY, mode);

        std::vector<Float64> xx;
        std::vector<Float64> yy;
        std::vector<Float64> xy;
        FeatureDetail::BuildProductSums(gradientX, gradientY, xx, yy, xy);

        const SizeType width = source.Width();
        const SizeType height = source.Height();
        const SizeType radius = blockSize / 2;
        response.Create(width, height);
        for (SizeType y = 0; y < height; ++y)
        {
            const SizeType top = y > radius ? y - radius : 0;
            const SizeType bottom = std::min(y + radius + 1, height);
            for (SizeType x = 0; x < width; ++x)
            {
                const SizeType left = x > radius ? x - radius : 0;
                const SizeType right = std::min(x + radius + 1, width);
                const Float64 sxx = FeatureDetail::RectSum(xx, width, left, top, right, bottom);
                const Float64 syy = FeatureDetail::RectSum(yy, width, left, top, right, bottom);
                const Float64 sxy = FeatureDetail::RectSum(xy, width, left, top, right, bottom);
                // min(λ1, λ2) = trace/2 - sqrt(((sxx - syy)/2)² + sxy²)，
                // 直接求特征值比 det/trace 稳定（接近退化时不会出现负数噪声）
                const Float64 half = (sxx + syy) / 2.0;
                const Float64 difference = (sxx - syy) / 2.0;
                const Float64 root = std::sqrt(difference * difference + sxy * sxy);
                response.At(x, y) = static_cast<Float32>(half - root);
            }
        }
        return response;
    }

    /// <summary>从响应图提取角点（非极大抑制 + 阈值 + 按强度截断）。</summary>
    /// <param name="response">响应图。</param>
    /// <param name="radius">抑制半径：窗口边长为 2*radius+1。</param>
    /// <param name="threshold">阈值（严格大于才算候选）。</param>
    /// <param name="maxCorners">最多返回多少个，0 表示不限制。</param>
    /// <returns>按响应强度降序排列的角点。</returns>
    [[nodiscard]] inline Collections::List<Corner> ExtractCorners(const FloatImage& response,
                                                                  SizeType radius,
                                                                  Float64 threshold,
                                                                  SizeType maxCorners = 0)
    {
        Collections::List<Corner> corners;
        if (response.IsEmpty())
        {
            return corners;
        }
        const SizeType width = response.Width();
        const SizeType height = response.Height();
        std::vector<Corner> found;
        for (SizeType y = 0; y < height; ++y)
        {
            for (SizeType x = 0; x < width; ++x)
            {
                const Float64 value = static_cast<Float64>(response.At(x, y));
                if (!(value > threshold))
                {
                    continue;
                }
                bool isMaximum = true;
                const SizeType top = y > radius ? y - radius : 0;
                const SizeType bottom = std::min(y + radius + 1, height);
                const SizeType left = x > radius ? x - radius : 0;
                const SizeType right = std::min(x + radius + 1, width);
                for (SizeType ny = top; ny < bottom && isMaximum; ++ny)
                {
                    for (SizeType nx = left; nx < right; ++nx)
                    {
                        if (nx == x && ny == y)
                        {
                            continue;
                        }
                        if (static_cast<Float64>(response.At(nx, ny)) > value)
                        {
                            isMaximum = false;
                            break;
                        }
                    }
                }
                if (isMaximum)
                {
                    Corner corner;
                    corner.X = x;
                    corner.Y = y;
                    corner.Response = value;
                    found.push_back(corner);
                }
            }
        }
        std::sort(found.begin(), found.end(), [](const Corner& first, const Corner& second) {
            return first.Response > second.Response;
        });
        if (maxCorners > 0 && found.size() > maxCorners)
        {
            found.resize(maxCorners);
        }
        for (SizeType index = 0; index < found.size(); ++index)
        {
            corners.PushBack(found[index]);
        }
        return corners;
    }

    /// <summary>Harris 角点（响应 + 提取一步到位）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="blockSize">窗口边长。</param>
    /// <param name="k">Harris 经验系数。</param>
    /// <param name="radius">非极大抑制半径。</param>
    /// <param name="threshold">响应阈值。</param>
    /// <param name="maxCorners">最多返回多少个，0 表示不限制。</param>
    /// <returns>角点列表（按强度降序）。</returns>
    [[nodiscard]] inline Collections::List<Corner> HarrisCorners(const GrayImage& source,
                                                                 SizeType blockSize = 3,
                                                                 Float64 k = 0.04,
                                                                 SizeType radius = 2,
                                                                 Float64 threshold = 1e-4,
                                                                 SizeType maxCorners = 0)
    {
        return ExtractCorners(HarrisResponse(source, blockSize, k), radius, threshold,
                              maxCorners);
    }

    /// <summary>FAST-9 角点检测。</summary>
    /// <param name="source">源图。</param>
    /// <param name="threshold">与中心像素的灰度差阈值（建议 10~30）。</param>
    /// <param name="nonMaxSuppression">是否做 3×3 非极大抑制。</param>
    /// <returns>角点列表（按强度降序）。</returns>
    [[nodiscard]] inline Collections::List<Corner> FastCorners(const GrayImage& source,
                                                               UInt8 threshold = 20,
                                                               bool nonMaxSuppression = true)
    {
        Collections::List<Corner> corners;
        if (source.IsEmpty() || source.Width() < 7 || source.Height() < 7)
        {
            return corners;
        }
        // 半径 3 的 Bresenham 圆，从正上方开始顺时针
        static const Int32 offsetX[16] = {0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3, -3, -3, -2, -1};
        static const Int32 offsetY[16] = {-3, -3, -2, -1, 0, 1, 2, 3, 3, 3, 2, 1, 0, -1, -2, -3};
        const SizeType width = source.Width();
        const SizeType height = source.Height();

        std::vector<Float64> score(width * height, 0.0);
        for (SizeType y = 3; y + 3 < height; ++y)
        {
            for (SizeType x = 3; x + 3 < width; ++x)
            {
                const Int32 center = static_cast<Int32>(source.At(x, y));
                const Int32 high = center + static_cast<Int32>(threshold);
                const Int32 low = center - static_cast<Int32>(threshold);
                // 双倍数组把圆环首尾接起来，一次扫描即可找到最长同号游程
                Int32 state[32] = {};
                Int32 samples[16] = {};
                for (Int32 index = 0; index < 16; ++index)
                {
                    // 偏移是 -3..3，必须先按有符号相加再转 SizeType：
                    // 写成 (offset + 3) 会把采样点整体挪 3 个像素并越界
                    const Int64 sampleX = static_cast<Int64>(x) + offsetX[index];
                    const Int64 sampleY = static_cast<Int64>(y) + offsetY[index];
                    const Int32 value = static_cast<Int32>(
                        source.At(static_cast<SizeType>(sampleX), static_cast<SizeType>(sampleY)));
                    samples[index] = value;
                    state[index] = value > high ? 1 : (value < low ? -1 : 0);
                }
                for (Int32 index = 0; index < 16; ++index)
                {
                    state[16 + index] = state[index];
                }
                Int32 run = 0;
                Int32 sign = 0;
                Int32 bestStart = -1;
                Int32 bestLength = 0;
                for (Int32 index = 0; index < 32; ++index)
                {
                    if (state[index] == 0)
                    {
                        run = 0;
                        sign = 0;
                        continue;
                    }
                    if (state[index] == sign)
                    {
                        ++run;
                    }
                    else
                    {
                        sign = state[index];
                        run = 1;
                    }
                    // 游程起点必须落在前 16 个位置，否则会在镜像区重复统计
                    if (run >= 9 && (index - run + 1) < 16 && run > bestLength)
                    {
                        bestLength = run;
                        bestStart = index - run + 1;
                    }
                }
                if (bestStart < 0)
                {
                    continue;
                }
                Float64 strength = 0.0;
                for (Int32 index = bestStart; index < bestStart + bestLength; ++index)
                {
                    const Float64 difference =
                        static_cast<Float64>(samples[index % 16]) - static_cast<Float64>(center);
                    strength += std::fabs(difference);
                }
                score[y * width + x] = strength;
            }
        }

        std::vector<Corner> found;
        for (SizeType y = 3; y + 3 < height; ++y)
        {
            for (SizeType x = 3; x + 3 < width; ++x)
            {
                const Float64 value = score[y * width + x];
                if (value <= 0.0)
                {
                    continue;
                }
                if (nonMaxSuppression)
                {
                    bool isMaximum = true;
                    for (SizeType ny = y - 1; ny <= y + 1 && isMaximum; ++ny)
                    {
                        for (SizeType nx = x - 1; nx <= x + 1; ++nx)
                        {
                            if (nx == x && ny == y)
                            {
                                continue;
                            }
                            if (score[ny * width + nx] > value)
                            {
                                isMaximum = false;
                                break;
                            }
                        }
                    }
                    if (!isMaximum)
                    {
                        continue;
                    }
                }
                Corner corner;
                corner.X = x;
                corner.Y = y;
                corner.Response = value;
                found.push_back(corner);
            }
        }
        std::sort(found.begin(), found.end(), [](const Corner& first, const Corner& second) {
            return first.Response > second.Response;
        });
        for (SizeType index = 0; index < found.size(); ++index)
        {
            corners.PushBack(found[index]);
        }
        return corners;
    }

    /// <summary>高斯金字塔下降（先 5 抽头平滑，再隔行隔列取样）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>尺寸为 <c>((w+1)/2, (h+1)/2)</c> 的缩小图。</returns>
    [[nodiscard]] inline GrayImage PyrDown(const GrayImage& source)
    {
        if (source.IsEmpty())
        {
            return source;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        // 5 抽头高斯 [1 4 6 4 1]/16（与 cv2.pyrDown 同核）
        const Float64 kernel[5] = {1.0 / 16.0, 4.0 / 16.0, 6.0 / 16.0, 4.0 / 16.0, 1.0 / 16.0};
        const GrayImage smoothed =
            ConvolveSeparable(source, kernel, 5, BorderMode::Reflect, false);
        const SizeType outputWidth = (width + 1) / 2;
        const SizeType outputHeight = (height + 1) / 2;
        GrayImage result(outputWidth, outputHeight);
        for (SizeType y = 0; y < outputHeight; ++y)
        {
            const SizeType sourceY = std::min(y * 2, height - 1);
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < outputWidth; ++x)
            {
                const SizeType sourceX = std::min(x * 2, width - 1);
                row[x] = smoothed.At(sourceX, sourceY);
            }
        }
        return result;
    }

    /// <summary>高斯金字塔上升（每个方向放大 2 倍）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>尺寸为 <c>(2w, 2h)</c> 的放大图。</returns>
    [[nodiscard]] inline GrayImage PyrUp(const GrayImage& source)
    {
        GrayImage result;
        if (source.IsEmpty())
        {
            return result;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        // 先横向扩张
        std::vector<Float64> row(width, 0.0);
        std::vector<Float64> expanded(width * 2, 0.0);
        // 中间结果用浮点保存，两次扩张的舍入误差不会叠加成台阶
        FloatImage horizontal(width * 2, height);
        for (SizeType y = 0; y < height; ++y)
        {
            for (SizeType x = 0; x < width; ++x)
            {
                row[x] = static_cast<Float64>(source.At(x, y));
            }
            FeatureDetail::ExpandAxis(row.data(), width, expanded.data());
            Float32* line = horizontal.Row(y);
            for (SizeType x = 0; x < width * 2; ++x)
            {
                line[x] = static_cast<Float32>(expanded[x]);
            }
        }
        // 再纵向扩张
        std::vector<Float64> column(height, 0.0);
        std::vector<Float64> grown(height * 2, 0.0);
        result.Create(width * 2, height * 2);
        for (SizeType x = 0; x < width * 2; ++x)
        {
            for (SizeType y = 0; y < height; ++y)
            {
                column[y] = static_cast<Float64>(horizontal.At(x, y));
            }
            FeatureDetail::ExpandAxis(column.data(), height, grown.data());
            for (SizeType y = 0; y < height * 2; ++y)
            {
                result.At(x, y) = Implementation::Saturate(grown[y]);
            }
        }
        return result;
    }
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
