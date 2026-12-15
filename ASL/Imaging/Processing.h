#pragma once

// ============================================================================
//  ASL/Imaging/Processing.h
//  图像处理算子 —— 对标 OpenCV 的常用滤波 / 几何 / 阈值 / 形态学集合
//
//  能力边界
//  --------------------------------------------------------------------------
//    几何：Resize（最近邻 / 双线性 / 面积平均）、FlipHorizontal / FlipVertical、
//          Transpose、Rotate90、Crop；
//    滤波：通用卷积、可分离卷积、BoxBlur、GaussianBlur、MedianBlur、
//          Sobel / Scharr 梯度、Canny 边缘；
//    阈值：全局阈值、Otsu 自动阈值、自适应均值阈值；
//    形态学：腐蚀 / 膨胀 / 开 / 闭（方形结构元走可分离快路径，任意核走通用路径）；
//    统计：直方图、直方图均衡、归一化、积分图、MinMax / Mean。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 全部是**自由函数 + 纯输入输出**，没有隐藏状态，方便逐个算子做差分测试；
//  2. 边界处理显式给出三种策略（Zero / Replicate / Reflect），不像 OpenCV
//     那样依赖一个全局默认值 —— 边界行为不同是图像算法最常见的"结果不一致"来源；
//  3. 中间结果走 FloatImage，避免 8 位往返量化把梯度算成台阶；
//  4. 卷积核由调用方给出且**不自动归一化**（Normalize=true 时才归一化），
//     因为边缘检测核（Sobel / Laplacian）的和本来就是 0，归一化会毁掉结果。
// ============================================================================

#include "ImageBuffer.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

#if ASL_ENABLE_DRAWING

namespace ASL::Imaging
{
    /// <summary>边界外像素的取值策略。</summary>
    enum class BorderMode : UInt8
    {
        /// <summary>越界按 0 处理（图像外是黑色）。</summary>
        Zero = 0,
        /// <summary>越界复制最近的边缘像素（OpenCV 的 BORDER_REPLICATE）。</summary>
        Replicate,
        /// <summary>越界按边缘镜像（OpenCV 的 BORDER_REFLECT）。</summary>
        Reflect
    };

    /// <summary>缩放插值方式。</summary>
    enum class InterpolationMode : UInt8
    {
        /// <summary>最近邻，最快，放大有锯齿。</summary>
        Nearest = 0,
        /// <summary>双线性，平滑但会轻微模糊。</summary>
        Bilinear,
        /// <summary>面积平均，缩小时抗混叠效果最好。</summary>
        Area
    };

    namespace Implementation
    {
        /// <summary>把可能越界的下标按策略映射到 [0, length)。</summary>
        /// <param name="index">原始下标，可为负。</param>
        /// <param name="length">该维长度，必须大于 0。</param>
        /// <param name="mode">边界策略。</param>
        /// <returns>合法下标。</returns>
        [[nodiscard]] inline SizeType BorderIndex(Int64 index, SizeType length, BorderMode mode)
        {
            if (length <= 1)
            {
                return 0;
            }
            const Int64 extent = static_cast<Int64>(length);
            if (mode == BorderMode::Zero)
            {
                if (index < 0)
                {
                    return 0;
                }
                return index >= extent ? length - 1 : static_cast<SizeType>(index);
            }
            if (mode == BorderMode::Replicate)
            {
                if (index < 0)
                {
                    return 0;
                }
                return index >= extent ? length - 1 : static_cast<SizeType>(index);
            }
            // Reflect：以边缘为轴镜像，不重复边缘像素（... 2 1 0 | 0 1 2 ...）
            Int64 value = index;
            const Int64 period = 2 * (extent - 1);
            value %= period;
            if (value < 0)
            {
                value += period;
            }
            if (value >= extent)
            {
                value = period - value;
            }
            return static_cast<SizeType>(value);
        }

        /// <summary>取像素，越界按策略处理。</summary>
        /// <param name="image">源图。</param>
        /// <param name="x">列下标，可为越界值。</param>
        /// <param name="y">行下标，可为越界值。</param>
        /// <param name="mode">边界策略。</param>
        /// <returns>像素值；Zero 策略下越界返回 0。</returns>
        [[nodiscard]] inline Float64 Sample(const GrayImage& image, Int64 x, Int64 y,
                                            BorderMode mode)
        {
            const Int64 width = static_cast<Int64>(image.Width());
            const Int64 height = static_cast<Int64>(image.Height());
            if (mode == BorderMode::Zero && (x < 0 || y < 0 || x >= width || y >= height))
            {
                return 0.0;
            }
            const SizeType sx = BorderIndex(x, image.Width(), mode);
            const SizeType sy = BorderIndex(y, image.Height(), mode);
            return static_cast<Float64>(image.At(sx, sy));
        }

        /// <summary>把浮点结果四舍五入并夹到 [0, 255]。</summary>
        /// <param name="value">浮点值。</param>
        /// <returns>8 位像素。</returns>
        [[nodiscard]] inline UInt8 Saturate(Float64 value)
        {
            if (!(value > 0.0))
            {
                return 0;
            }
            if (value >= 255.0)
            {
                return 255;
            }
            return static_cast<UInt8>(value + 0.5);
        }
    }  // namespace Implementation

    /// <summary>缩放图像。</summary>
    /// <param name="source">源图。</param>
    /// <param name="newWidth">目标宽，必须大于 0。</param>
    /// <param name="newHeight">目标高，必须大于 0。</param>
    /// <param name="mode">插值方式。</param>
    /// <returns>缩放结果；参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage Resize(const GrayImage& source, SizeType newWidth,
                                          SizeType newHeight, InterpolationMode mode)
    {
        GrayImage result;
        if (source.IsEmpty() || newWidth == 0 || newHeight == 0)
        {
            return result;
        }
        if (newWidth == source.Width() && newHeight == source.Height())
        {
            return source;
        }
        result.Create(newWidth, newHeight);

        const Float64 scaleX = static_cast<Float64>(source.Width()) /
                               static_cast<Float64>(newWidth);
        const Float64 scaleY = static_cast<Float64>(source.Height()) /
                               static_cast<Float64>(newHeight);

        for (SizeType y = 0; y < newHeight; ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < newWidth; ++x)
            {
                if (mode == InterpolationMode::Nearest)
                {
                    const SizeType sx = static_cast<SizeType>(static_cast<Float64>(x) * scaleX);
                    const SizeType sy = static_cast<SizeType>(static_cast<Float64>(y) * scaleY);
                    row[x] = source.At(sx < source.Width() ? sx : source.Width() - 1,
                                       sy < source.Height() ? sy : source.Height() - 1);
                    continue;
                }
                if (mode == InterpolationMode::Area)
                {
                    // 目标像素覆盖的源矩形做面积平均；缩小时等价于抗混叠低通
                    Float64 fromX = static_cast<Float64>(x) * scaleX;
                    Float64 toX = static_cast<Float64>(x + 1) * scaleX;
                    Float64 fromY = static_cast<Float64>(y) * scaleY;
                    Float64 toY = static_cast<Float64>(y + 1) * scaleY;
                    if (toX > static_cast<Float64>(source.Width()))
                    {
                        toX = static_cast<Float64>(source.Width());
                    }
                    if (toY > static_cast<Float64>(source.Height()))
                    {
                        toY = static_cast<Float64>(source.Height());
                    }
                    if (toX <= fromX) { toX = fromX + 1.0; }
                    if (toY <= fromY) { toY = fromY + 1.0; }
                    const SizeType startX = static_cast<SizeType>(fromX);
                    const SizeType startY = static_cast<SizeType>(fromY);
                    const SizeType endX = std::min(static_cast<SizeType>(std::ceil(toX)),
                                                   source.Width());
                    const SizeType endY = std::min(static_cast<SizeType>(std::ceil(toY)),
                                                   source.Height());
                    Float64 sum = 0.0;
                    SizeType count = 0;
                    for (SizeType sy = startY; sy < endY; ++sy)
                    {
                        for (SizeType sx = startX; sx < endX; ++sx)
                        {
                            sum += static_cast<Float64>(source.At(sx, sy));
                            ++count;
                        }
                    }
                    row[x] = count == 0 ? 0
                                        : Implementation::Saturate(sum /
                                                                   static_cast<Float64>(count));
                    continue;
                }
                // 双线性：像素中心对齐（与 OpenCV 的 INTER_LINEAR 一致）
                Float64 fx = (static_cast<Float64>(x) + 0.5) * scaleX - 0.5;
                Float64 fy = (static_cast<Float64>(y) + 0.5) * scaleY - 0.5;
                if (fx < 0.0) { fx = 0.0; }
                if (fy < 0.0) { fy = 0.0; }
                const Float64 maxX = static_cast<Float64>(source.Width() - 1);
                const Float64 maxY = static_cast<Float64>(source.Height() - 1);
                if (fx > maxX) { fx = maxX; }
                if (fy > maxY) { fy = maxY; }
                const SizeType x0 = static_cast<SizeType>(fx);
                const SizeType y0 = static_cast<SizeType>(fy);
                const SizeType x1 = std::min(x0 + 1, source.Width() - 1);
                const SizeType y1 = std::min(y0 + 1, source.Height() - 1);
                const Float64 wx = fx - static_cast<Float64>(x0);
                const Float64 wy = fy - static_cast<Float64>(y0);
                const Float64 top = static_cast<Float64>(source.At(x0, y0)) * (1.0 - wx) +
                                    static_cast<Float64>(source.At(x1, y0)) * wx;
                const Float64 bottom = static_cast<Float64>(source.At(x0, y1)) * (1.0 - wx) +
                                       static_cast<Float64>(source.At(x1, y1)) * wx;
                row[x] = Implementation::Saturate(top * (1.0 - wy) + bottom * wy);
            }
        }
        return result;
    }

    /// <summary>通用二维卷积。</summary>
    /// <param name="source">源图。</param>
    /// <param name="kernel">行优先的 size×size 卷积核。</param>
    /// <param name="size">核边长，必须是大于 0 的奇数。</param>
    /// <param name="mode">边界策略。</param>
    /// <param name="normalize">是否按核元素和归一化（边缘检测核必须传 false）。</param>
    /// <returns>卷积结果；参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage Convolve(const GrayImage& source, const Float64* kernel,
                                            SizeType size, BorderMode mode,
                                            bool normalize = false)
    {
        GrayImage result;
        if (source.IsEmpty() || kernel == nullptr || size == 0 || (size % 2) == 0)
        {
            return result;
        }
        Float64 divisor = 1.0;
        if (normalize)
        {
            Float64 sum = 0.0;
            for (SizeType index = 0; index < size * size; ++index)
            {
                sum += kernel[index];
            }
            if (std::fabs(sum) > 1e-12)
            {
                divisor = sum;
            }
        }
        const Int64 radius = static_cast<Int64>(size / 2);
        result.Create(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                Float64 sum = 0.0;
                for (SizeType ky = 0; ky < size; ++ky)
                {
                    for (SizeType kx = 0; kx < size; ++kx)
                    {
                        const Float64 pixel = Implementation::Sample(
                            source, static_cast<Int64>(x) + static_cast<Int64>(kx) - radius,
                            static_cast<Int64>(y) + static_cast<Int64>(ky) - radius, mode);
                        sum += pixel * kernel[ky * size + kx];
                    }
                }
                row[x] = Implementation::Saturate(sum / divisor);
            }
        }
        return result;
    }

    /// <summary>可分离卷积：先横向再用同一长度的纵向核卷积。</summary>
    /// <param name="source">源图。</param>
    /// <param name="kernel">长度为 size 的一维核（横纵共用）。</param>
    /// <param name="size">核长度，必须是大于 0 的奇数。</param>
    /// <param name="mode">边界策略。</param>
    /// <param name="normalize">是否按核元素和归一化。</param>
    /// <returns>卷积结果；参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage ConvolveSeparable(const GrayImage& source,
                                                     const Float64* kernel, SizeType size,
                                                     BorderMode mode, bool normalize = true)
    {
        GrayImage result;
        if (source.IsEmpty() || kernel == nullptr || size == 0 || (size % 2) == 0)
        {
            return result;
        }
        Float64 divisor = 1.0;
        if (normalize)
        {
            Float64 sum = 0.0;
            for (SizeType index = 0; index < size; ++index)
            {
                sum += kernel[index];
            }
            if (std::fabs(sum) > 1e-12)
            {
                divisor = sum;
            }
        }
        const Int64 radius = static_cast<Int64>(size / 2);
        FloatImage horizontal(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            Float32* row = horizontal.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                Float64 sum = 0.0;
                for (SizeType k = 0; k < size; ++k)
                {
                    const Float64 pixel = Implementation::Sample(
                        source, static_cast<Int64>(x) + static_cast<Int64>(k) - radius,
                        static_cast<Int64>(y), mode);
                    sum += pixel * kernel[k];
                }
                row[x] = static_cast<Float32>(sum / divisor);
            }
        }

        result.Create(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                Float64 sum = 0.0;
                for (SizeType k = 0; k < size; ++k)
                {
                    const SizeType sy = Implementation::BorderIndex(
                        static_cast<Int64>(y) + static_cast<Int64>(k) - radius,
                        source.Height(), mode);
                    sum += static_cast<Float64>(horizontal.At(x, sy)) * kernel[k];
                }
                row[x] = Implementation::Saturate(sum / divisor);
            }
        }
        return result;
    }

    /// <summary>盒式模糊（均值滤波）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">半径，窗口边长为 2*radius+1；0 表示原图。</param>
    /// <param name="mode">边界策略。</param>
    /// <returns>模糊结果。</returns>
    [[nodiscard]] inline GrayImage BoxBlur(const GrayImage& source, SizeType radius,
                                           BorderMode mode = BorderMode::Replicate)
    {
        if (source.IsEmpty() || radius == 0)
        {
            return source;
        }
        const SizeType size = radius * 2 + 1;
        std::vector<Float64> kernel(size, 1.0 / static_cast<Float64>(size));
        return ConvolveSeparable(source, kernel.data(), size, mode, false);
    }

    /// <summary>生成归一化的高斯一维核。</summary>
    /// <param name="sigma">标准差，必须大于 0。</param>
    /// <param name="radius">输出半径（核长度为 2*radius+1）；小于 1 时按 3σ 自动取值。</param>
    /// <returns>核系数，和为 1；sigma 非法时返回空。</returns>
    [[nodiscard]] inline std::vector<Float64> GaussianKernel(Float64 sigma, Int32 radius = 0)
    {
        std::vector<Float64> kernel;
        if (!(sigma > 0.0))
        {
            return kernel;
        }
        const Int32 reach = radius > 0 ? radius
                                       : std::max(1, static_cast<Int32>(std::ceil(3.0 * sigma)));
        kernel.resize(static_cast<SizeType>(reach * 2 + 1));
        const Float64 denominator = 2.0 * sigma * sigma;
        Float64 sum = 0.0;
        for (Int32 offset = -reach; offset <= reach; ++offset)
        {
            const Float64 value = std::exp(-static_cast<Float64>(offset * offset) / denominator);
            kernel[static_cast<SizeType>(offset + reach)] = value;
            sum += value;
        }
        for (Float64& value : kernel)
        {
            value /= sum;
        }
        return kernel;
    }

    /// <summary>高斯模糊（可分离实现）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="sigma">标准差，必须大于 0。</param>
    /// <param name="mode">边界策略。</param>
    /// <returns>模糊结果；sigma 非法时返回原图。</returns>
    [[nodiscard]] inline GrayImage GaussianBlur(const GrayImage& source, Float64 sigma,
                                                BorderMode mode = BorderMode::Replicate)
    {
        if (source.IsEmpty() || !(sigma > 0.0))
        {
            return source;
        }
        const std::vector<Float64> kernel = GaussianKernel(sigma);
        return ConvolveSeparable(source, kernel.data(), kernel.size(), mode, false);
    }

    /// <summary>中值滤波（对椒盐噪声最有效）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">半径，窗口边长为 2*radius+1；0 表示原图。</param>
    /// <param name="mode">边界策略。</param>
    /// <returns>滤波结果。</returns>
    [[nodiscard]] inline GrayImage MedianBlur(const GrayImage& source, SizeType radius,
                                              BorderMode mode = BorderMode::Replicate)
    {
        if (source.IsEmpty() || radius == 0)
        {
            return source;
        }
        const SizeType size = radius * 2 + 1;
        const SizeType window = size * size;
        std::vector<UInt8> buffer(window);
        GrayImage result(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                SizeType count = 0;
                for (SizeType ky = 0; ky < size; ++ky)
                {
                    for (SizeType kx = 0; kx < size; ++kx)
                    {
                        const Float64 pixel = Implementation::Sample(
                            source,
                            static_cast<Int64>(x) + static_cast<Int64>(kx) -
                                static_cast<Int64>(radius),
                            static_cast<Int64>(y) + static_cast<Int64>(ky) -
                                static_cast<Int64>(radius),
                            mode);
                        buffer[count] = static_cast<UInt8>(pixel);
                        ++count;
                    }
                }
                const SizeType middle = count / 2;
                std::nth_element(buffer.begin(), buffer.begin() + static_cast<ptrdiff_t>(middle),
                                 buffer.begin() + static_cast<ptrdiff_t>(count));
                row[x] = buffer[middle];
            }
        }
        return result;
    }

    /// <summary>Sobel 梯度（3×3，未归一化，结果可为负）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="gradientX">水平梯度输出。</param>
    /// <param name="gradientY">垂直梯度输出。</param>
    /// <param name="mode">边界策略。</param>
    inline void Sobel(const GrayImage& source, FloatImage& gradientX, FloatImage& gradientY,
                      BorderMode mode = BorderMode::Replicate)
    {
        gradientX.Clear();
        gradientY.Clear();
        if (source.IsEmpty())
        {
            return;
        }
        static const Float64 kernelX[9] = {-1.0, 0.0, 1.0, -2.0, 0.0, 2.0, -1.0, 0.0, 1.0};
        static const Float64 kernelY[9] = {-1.0, -2.0, -1.0, 0.0, 0.0, 0.0, 1.0, 2.0, 1.0};
        gradientX.Create(source.Width(), source.Height());
        gradientY.Create(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            Float32* rowX = gradientX.Row(y);
            Float32* rowY = gradientY.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                Float64 sumX = 0.0;
                Float64 sumY = 0.0;
                for (Int64 ky = -1; ky <= 1; ++ky)
                {
                    for (Int64 kx = -1; kx <= 1; ++kx)
                    {
                        const Float64 pixel = Implementation::Sample(
                            source, static_cast<Int64>(x) + kx, static_cast<Int64>(y) + ky, mode);
                        const SizeType index =
                            static_cast<SizeType>((ky + 1) * 3 + (kx + 1));
                        sumX += pixel * kernelX[index];
                        sumY += pixel * kernelY[index];
                    }
                }
                rowX[x] = static_cast<Float32>(sumX);
                rowY[x] = static_cast<Float32>(sumY);
            }
        }
    }

    /// <summary>Scharr 梯度（3×3，比 Sobel 更精确的旋转对称近似）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="gradientX">水平梯度输出。</param>
    /// <param name="gradientY">垂直梯度输出。</param>
    /// <param name="mode">边界策略。</param>
    inline void Scharr(const GrayImage& source, FloatImage& gradientX, FloatImage& gradientY,
                       BorderMode mode = BorderMode::Replicate)
    {
        gradientX.Clear();
        gradientY.Clear();
        if (source.IsEmpty())
        {
            return;
        }
        static const Float64 kernelX[9] = {-3.0, 0.0, 3.0, -10.0, 0.0, 10.0, -3.0, 0.0, 3.0};
        static const Float64 kernelY[9] = {-3.0, -10.0, -3.0, 0.0, 0.0, 0.0, 3.0, 10.0, 3.0};
        gradientX.Create(source.Width(), source.Height());
        gradientY.Create(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            Float32* rowX = gradientX.Row(y);
            Float32* rowY = gradientY.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                Float64 sumX = 0.0;
                Float64 sumY = 0.0;
                for (Int64 ky = -1; ky <= 1; ++ky)
                {
                    for (Int64 kx = -1; kx <= 1; ++kx)
                    {
                        const Float64 pixel = Implementation::Sample(
                            source, static_cast<Int64>(x) + kx, static_cast<Int64>(y) + ky, mode);
                        const SizeType index = static_cast<SizeType>((ky + 1) * 3 + (kx + 1));
                        sumX += pixel * kernelX[index];
                        sumY += pixel * kernelY[index];
                    }
                }
                rowX[x] = static_cast<Float32>(sumX);
                rowY[x] = static_cast<Float32>(sumY);
            }
        }
    }

    /// <summary>梯度幅值图（<c>sqrt(gx² + gy²)</c>，夹到 0..255）。</summary>
    /// <param name="gradientX">水平梯度。</param>
    /// <param name="gradientY">垂直梯度。</param>
    /// <returns>幅值图；尺寸不一致时返回空图。</returns>
    [[nodiscard]] inline GrayImage GradientMagnitude(const FloatImage& gradientX,
                                                     const FloatImage& gradientY)
    {
        GrayImage result;
        if (gradientX.IsEmpty() || !gradientX.SameSize(gradientY))
        {
            return result;
        }
        result.Create(gradientX.Width(), gradientX.Height());
        const SizeType total = gradientX.Count();
        const Float32* sourceX = gradientX.Data();
        const Float32* sourceY = gradientY.Data();
        UInt8* destination = result.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            const Float64 magnitude = std::sqrt(static_cast<Float64>(sourceX[index]) *
                                                    static_cast<Float64>(sourceX[index]) +
                                                static_cast<Float64>(sourceY[index]) *
                                                    static_cast<Float64>(sourceY[index]));
            destination[index] = Implementation::Saturate(magnitude);
        }
        return result;
    }

    /// <summary>Sobel 梯度幅值（一步得到结果）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="mode">边界策略。</param>
    /// <returns>幅值图。</returns>
    [[nodiscard]] inline GrayImage SobelMagnitude(const GrayImage& source,
                                                  BorderMode mode = BorderMode::Replicate)
    {
        FloatImage gradientX;
        FloatImage gradientY;
        Sobel(source, gradientX, gradientY, mode);
        return GradientMagnitude(gradientX, gradientY);
    }

    /// <summary>全局二值化（严格大于阈值判为前景，与 OpenCV 的 THRESH_BINARY 一致）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="threshold">阈值：大于该值的像素置 255，其余置 0。</param>
    /// <param name="invert">是否反转（不大于阈值置 255）。</param>
    /// <returns>二值图。</returns>
    [[nodiscard]] inline GrayImage Threshold(const GrayImage& source, UInt8 threshold,
                                             bool invert = false)
    {
        GrayImage result;
        if (source.IsEmpty())
        {
            return result;
        }
        result.Create(source.Width(), source.Height());
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        UInt8* output = result.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            // 用严格大于而不是 >=：Otsu 返回的阈值本身就是一个真实灰度级，
            // 用 >= 会把该灰度级的像素也算成前景，双峰图像会被整片判成前景
            const bool foreground = invert ? (input[index] <= threshold)
                                           : (input[index] > threshold);
            output[index] = foreground ? 255 : 0;
        }
        return result;
    }

    /// <summary>Otsu 自动阈值（最大化类间方差）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>阈值（0..255）；空图返回 0。</returns>
    [[nodiscard]] inline UInt8 OtsuThreshold(const GrayImage& source)
    {
        if (source.IsEmpty())
        {
            return 0;
        }
        UInt64 histogram[256] = {};
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            ++histogram[input[index]];
        }
        Float64 sumAll = 0.0;
        for (SizeType level = 0; level < 256; ++level)
        {
            sumAll += static_cast<Float64>(level) * static_cast<Float64>(histogram[level]);
        }
        const Float64 count = static_cast<Float64>(total);
        Float64 sumBackground = 0.0;
        Float64 weightBackground = 0.0;
        Float64 bestVariance = -1.0;
        UInt8 bestThreshold = 0;
        for (SizeType level = 0; level < 256; ++level)
        {
            weightBackground += static_cast<Float64>(histogram[level]);
            if (weightBackground == 0.0)
            {
                continue;
            }
            const Float64 weightForeground = count - weightBackground;
            if (weightForeground <= 0.0)
            {
                break;
            }
            sumBackground += static_cast<Float64>(level) * static_cast<Float64>(histogram[level]);
            const Float64 meanBackground = sumBackground / weightBackground;
            const Float64 meanForeground = (sumAll - sumBackground) / weightForeground;
            const Float64 difference = meanBackground - meanForeground;
            const Float64 variance = weightBackground * weightForeground * difference * difference;
            if (variance > bestVariance)
            {
                bestVariance = variance;
                bestThreshold = static_cast<UInt8>(level);
            }
        }
        return bestThreshold;
    }

    /// <summary>用 Otsu 阈值做二值化。</summary>
    /// <param name="source">源图。</param>
    /// <param name="invert">是否反转。</param>
    /// <returns>二值图。</returns>
    [[nodiscard]] inline GrayImage ThresholdOtsu(const GrayImage& source, bool invert = false)
    {
        return Threshold(source, OtsuThreshold(source), invert);
    }

    /// <summary>积分图（求和面积表），尺寸为 (width+1)×(height+1)，首行首列为 0。</summary>
    /// <param name="source">源图。</param>
    /// <returns>积分图；空图返回空。</returns>
    [[nodiscard]] inline Image<UInt64> Integral(const GrayImage& source)
    {
        Image<UInt64> result;
        if (source.IsEmpty())
        {
            return result;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        result.Create(width + 1, height + 1, 0);
        for (SizeType y = 0; y < height; ++y)
        {
            UInt64 rowSum = 0;
            const UInt8* row = source.Row(y);
            for (SizeType x = 0; x < width; ++x)
            {
                rowSum += static_cast<UInt64>(row[x]);
                result.At(x + 1, y + 1) = result.At(x + 1, y) + rowSum;
            }
        }
        return result;
    }

    /// <summary>用积分图求任意矩形内的像素和（矩形按左闭右开）。</summary>
    /// <param name="integral"><see cref="Integral"/> 的结果。</param>
    /// <param name="left">左边界（含）。</param>
    /// <param name="top">上边界（含）。</param>
    /// <param name="right">右边界（不含）。</param>
    /// <param name="bottom">下边界（不含）。</param>
    /// <returns>矩形内像素和；参数越界时按积分图边界裁剪。</returns>
    [[nodiscard]] inline UInt64 IntegralSum(const Image<UInt64>& integral, SizeType left,
                                            SizeType top, SizeType right, SizeType bottom)
    {
        if (integral.IsEmpty())
        {
            return 0;
        }
        const SizeType maxX = integral.Width() - 1;
        const SizeType maxY = integral.Height() - 1;
        const SizeType x1 = std::min(left, maxX);
        const SizeType y1 = std::min(top, maxY);
        const SizeType x2 = std::min(right, maxX);
        const SizeType y2 = std::min(bottom, maxY);
        if (x2 <= x1 || y2 <= y1)
        {
            return 0;
        }
        return integral.At(x2, y2) - integral.At(x1, y2) - integral.At(x2, y1) +
               integral.At(x1, y1);
    }

    /// <summary>自适应均值阈值：像素低于「邻域均值 - 常数」时判为前景。</summary>
    /// <param name="source">源图。</param>
    /// <param name="blockSize">邻域边长，必须为正奇数（偶数会向下取奇）。</param>
    /// <param name="constant">常数偏移，越大越少像素被判为前景。</param>
    /// <param name="invert">是否反转输出。</param>
    /// <returns>二值图；参数非法时返回空图。</returns>
    [[nodiscard]] inline GrayImage AdaptiveThresholdMean(const GrayImage& source,
                                                         SizeType blockSize, Int32 constant,
                                                         bool invert = false)
    {
        GrayImage result;
        if (source.IsEmpty() || blockSize == 0)
        {
            return result;
        }
        SizeType size = blockSize;
        if ((size % 2) == 0)
        {
            --size;
        }
        if (size == 0)
        {
            size = 1;
        }
        const SizeType radius = size / 2;
        const Image<UInt64> integral = Integral(source);
        result.Create(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                const SizeType left = x > radius ? x - radius : 0;
                const SizeType top = y > radius ? y - radius : 0;
                const SizeType right = std::min(x + radius + 1, source.Width());
                const SizeType bottom = std::min(y + radius + 1, source.Height());
                const UInt64 sum = IntegralSum(integral, left, top, right, bottom);
                const UInt64 count = static_cast<UInt64>((right - left) * (bottom - top));
                const Float64 mean = count == 0 ? 0.0
                                                : static_cast<Float64>(sum) /
                                                      static_cast<Float64>(count);
                const Float64 limit = mean - static_cast<Float64>(constant);
                const bool foreground =
                    invert ? (static_cast<Float64>(source.At(x, y)) >= limit)
                           : (static_cast<Float64>(source.At(x, y)) < limit);
                row[x] = foreground ? 255 : 0;
            }
        }
        return result;
    }

    /// <summary>直方图（256 bin）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>每个灰度级的像素数；空图返回全 0。</returns>
    [[nodiscard]] inline Collections::List<SizeType> Histogram(const GrayImage& source)
    {
        Collections::List<SizeType> result;
        result.Resize(256, 0);
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            ++result[input[index]];
        }
        return result;
    }

    /// <summary>直方图均衡化（提升低对比度图像的可用动态范围）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>均衡化结果；空图返回空。</returns>
    [[nodiscard]] inline GrayImage EqualizeHist(const GrayImage& source)
    {
        GrayImage result;
        if (source.IsEmpty())
        {
            return result;
        }
        UInt64 histogram[256] = {};
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            ++histogram[input[index]];
        }
        // cdf_min 必须取「第一个非零 bin 处的累积值」，直接当成 0 会让整幅图被抬亮
        UInt64 accumulated = 0;
        UInt64 lowest = 0;
        for (SizeType level = 0; level < 256; ++level)
        {
            accumulated += histogram[level];
            if (histogram[level] != 0)
            {
                lowest = accumulated;
                break;
            }
        }
        UInt8 lookup[256] = {};
        UInt64 running = 0;
        const UInt64 denominator = static_cast<UInt64>(total) - lowest;
        for (SizeType level = 0; level < 256; ++level)
        {
            running += histogram[level];
            if (denominator == 0)
            {
                lookup[level] = static_cast<UInt8>(level);
                continue;
            }
            const UInt64 shifted = running > lowest ? running - lowest : 0;
            const UInt64 value = (shifted * 255 + denominator / 2) / denominator;
            lookup[level] = value > 255 ? 255 : static_cast<UInt8>(value);
        }
        result.Create(source.Width(), source.Height());
        UInt8* output = result.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            output[index] = lookup[input[index]];
        }
        return result;
    }

    /// <summary>线性拉伸到指定区间（按当前最小/最大值映射）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="low">目标下界。</param>
    /// <param name="high">目标上界。</param>
    /// <returns>拉伸结果；图像完全平坦时返回原图。</returns>
    [[nodiscard]] inline GrayImage Normalize(const GrayImage& source, UInt8 low = 0,
                                             UInt8 high = 255)
    {
        if (source.IsEmpty())
        {
            return source;
        }
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        UInt8 minimum = 255;
        UInt8 maximum = 0;
        for (SizeType index = 0; index < total; ++index)
        {
            minimum = std::min(minimum, input[index]);
            maximum = std::max(maximum, input[index]);
        }
        if (minimum == maximum || low >= high)
        {
            return source;
        }
        const Float64 scale = static_cast<Float64>(high - low) /
                              static_cast<Float64>(maximum - minimum);
        GrayImage result(source.Width(), source.Height());
        UInt8* output = result.Data();
        for (SizeType index = 0; index < total; ++index)
        {
            const Float64 value = static_cast<Float64>(input[index] - minimum) * scale;
            const Float64 shifted = value + static_cast<Float64>(low);
            output[index] = shifted >= 255.0 ? 255 : Implementation::Saturate(shifted);
        }
        return result;
    }

    /// <summary>方形结构元的极小值滤波，等价于腐蚀。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">半径；0 表示原图。</param>
    /// <returns>滤波结果。</returns>
    [[nodiscard]] inline GrayImage MinFilter(const GrayImage& source, SizeType radius)
    {
        if (source.IsEmpty() || radius == 0)
        {
            return source;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        GrayImage horizontal(width, height);
        for (SizeType y = 0; y < height; ++y)
        {
            const UInt8* row = source.Row(y);
            UInt8* output = horizontal.Row(y);
            for (SizeType x = 0; x < width; ++x)
            {
                const SizeType from = x > radius ? x - radius : 0;
                const SizeType to = std::min(x + radius, width - 1);
                UInt8 best = 255;
                for (SizeType k = from; k <= to; ++k)
                {
                    best = std::min(best, row[k]);
                }
                output[x] = best;
            }
        }
        GrayImage result(width, height);
        for (SizeType x = 0; x < width; ++x)
        {
            for (SizeType y = 0; y < height; ++y)
            {
                const SizeType from = y > radius ? y - radius : 0;
                const SizeType to = std::min(y + radius, height - 1);
                UInt8 best = 255;
                for (SizeType k = from; k <= to; ++k)
                {
                    best = std::min(best, horizontal.At(x, k));
                }
                result.At(x, y) = best;
            }
        }
        return result;
    }

    /// <summary>方形结构元的极大值滤波，等价于膨胀。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">半径；0 表示原图。</param>
    /// <returns>滤波结果。</returns>
    [[nodiscard]] inline GrayImage MaxFilter(const GrayImage& source, SizeType radius)
    {
        if (source.IsEmpty() || radius == 0)
        {
            return source;
        }
        const SizeType width = source.Width();
        const SizeType height = source.Height();
        GrayImage horizontal(width, height);
        for (SizeType y = 0; y < height; ++y)
        {
            const UInt8* row = source.Row(y);
            UInt8* output = horizontal.Row(y);
            for (SizeType x = 0; x < width; ++x)
            {
                const SizeType from = x > radius ? x - radius : 0;
                const SizeType to = std::min(x + radius, width - 1);
                UInt8 best = 0;
                for (SizeType k = from; k <= to; ++k)
                {
                    best = std::max(best, row[k]);
                }
                output[x] = best;
            }
        }
        GrayImage result(width, height);
        for (SizeType x = 0; x < width; ++x)
        {
            for (SizeType y = 0; y < height; ++y)
            {
                const SizeType from = y > radius ? y - radius : 0;
                const SizeType to = std::min(y + radius, height - 1);
                UInt8 best = 0;
                for (SizeType k = from; k <= to; ++k)
                {
                    best = std::max(best, horizontal.At(x, k));
                }
                result.At(x, y) = best;
            }
        }
        return result;
    }

    /// <summary>腐蚀（默认 3×3 方形结构元）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">半径；0 表示原图。</param>
    /// <returns>腐蚀结果。</returns>
    [[nodiscard]] inline GrayImage Erode(const GrayImage& source, SizeType radius = 1)
    {
        return MinFilter(source, radius);
    }

    /// <summary>膨胀（默认 3×3 方形结构元）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">半径；0 表示原图。</param>
    /// <returns>膨胀结果。</returns>
    [[nodiscard]] inline GrayImage Dilate(const GrayImage& source, SizeType radius = 1)
    {
        return MaxFilter(source, radius);
    }

    /// <summary>用任意结构元腐蚀（核非零处视为邻域）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="kernel">结构元，非零元素参与取极小。</param>
    /// <returns>腐蚀结果；结构元为空时返回原图。</returns>
    [[nodiscard]] inline GrayImage Erode(const GrayImage& source, const GrayImage& kernel)
    {
        if (source.IsEmpty() || kernel.IsEmpty())
        {
            return source;
        }
        const SizeType anchorX = kernel.Width() / 2;
        const SizeType anchorY = kernel.Height() / 2;
        GrayImage result(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                UInt8 best = 255;
                for (SizeType ky = 0; ky < kernel.Height(); ++ky)
                {
                    for (SizeType kx = 0; kx < kernel.Width(); ++kx)
                    {
                        if (kernel.At(kx, ky) == 0)
                        {
                            continue;
                        }
                        const Float64 pixel = Implementation::Sample(
                            source, static_cast<Int64>(x) + static_cast<Int64>(kx) -
                                        static_cast<Int64>(anchorX),
                            static_cast<Int64>(y) + static_cast<Int64>(ky) -
                                static_cast<Int64>(anchorY),
                            BorderMode::Replicate);
                        best = std::min(best, static_cast<UInt8>(pixel));
                    }
                }
                row[x] = best;
            }
        }
        return result;
    }

    /// <summary>用任意结构元膨胀（核非零处视为邻域）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="kernel">结构元，非零元素参与取极大。</param>
    /// <returns>膨胀结果；结构元为空时返回原图。</returns>
    [[nodiscard]] inline GrayImage Dilate(const GrayImage& source, const GrayImage& kernel)
    {
        if (source.IsEmpty() || kernel.IsEmpty())
        {
            return source;
        }
        const SizeType anchorX = kernel.Width() / 2;
        const SizeType anchorY = kernel.Height() / 2;
        GrayImage result(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            UInt8* row = result.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                UInt8 best = 0;
                for (SizeType ky = 0; ky < kernel.Height(); ++ky)
                {
                    for (SizeType kx = 0; kx < kernel.Width(); ++kx)
                    {
                        if (kernel.At(kx, ky) == 0)
                        {
                            continue;
                        }
                        const Float64 pixel = Implementation::Sample(
                            source, static_cast<Int64>(x) + static_cast<Int64>(kx) -
                                        static_cast<Int64>(anchorX),
                            static_cast<Int64>(y) + static_cast<Int64>(ky) -
                                static_cast<Int64>(anchorY),
                            BorderMode::Replicate);
                        best = std::max(best, static_cast<UInt8>(pixel));
                    }
                }
                row[x] = best;
            }
        }
        return result;
    }

    /// <summary>开运算（先腐蚀后膨胀），去掉小亮点。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">半径。</param>
    /// <returns>开运算结果。</returns>
    [[nodiscard]] inline GrayImage Open(const GrayImage& source, SizeType radius = 1)
    {
        return Dilate(Erode(source, radius), radius);
    }

    /// <summary>闭运算（先膨胀后腐蚀），填掉小孔洞。</summary>
    /// <param name="source">源图。</param>
    /// <param name="radius">半径。</param>
    /// <returns>闭运算结果。</returns>
    [[nodiscard]] inline GrayImage Close(const GrayImage& source, SizeType radius = 1)
    {
        return Erode(Dilate(source, radius), radius);
    }

    /// <summary>Canny 边缘检测（高斯平滑 + Sobel + 非极大抑制 + 双阈值滞后）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="lowThreshold">弱边缘阈值（作用于梯度幅值）。</param>
    /// <param name="highThreshold">强边缘阈值。</param>
    /// <param name="sigma">平滑用的高斯标准差。</param>
    /// <returns>边缘图（0 或 255）；阈值倒置时自动交换。</returns>
    [[nodiscard]] inline GrayImage Canny(const GrayImage& source, Float64 lowThreshold,
                                         Float64 highThreshold, Float64 sigma = 1.4)
    {
        GrayImage result;
        if (source.IsEmpty())
        {
            return result;
        }
        if (lowThreshold > highThreshold)
        {
            const Float64 temporary = lowThreshold;
            lowThreshold = highThreshold;
            highThreshold = temporary;
        }
        const GrayImage smoothed = GaussianBlur(source, sigma);
        FloatImage gradientX;
        FloatImage gradientY;
        Sobel(smoothed, gradientX, gradientY);

        const SizeType width = source.Width();
        const SizeType height = source.Height();
        const SizeType total = width * height;
        std::vector<Float32> magnitude(total, 0.0f);
        std::vector<UInt8> direction(total, 0);
        for (SizeType index = 0; index < total; ++index)
        {
            const Float64 gx = static_cast<Float64>(gradientX.Data()[index]);
            const Float64 gy = static_cast<Float64>(gradientY.Data()[index]);
            magnitude[index] = static_cast<Float32>(std::sqrt(gx * gx + gy * gy));
            Float64 angle = std::atan2(gy, gx) * 57.29577951308232;
            if (angle < 0.0)
            {
                angle += 180.0;
            }
            // 量化到 4 个方向：0=水平、1=45°、2=垂直、3=135°
            UInt8 quadrant = 0;
            if (angle >= 22.5 && angle < 67.5) { quadrant = 1; }
            else if (angle >= 67.5 && angle < 112.5) { quadrant = 2; }
            else if (angle >= 112.5 && angle < 157.5) { quadrant = 3; }
            direction[index] = quadrant;
        }

        // 非极大抑制
        std::vector<Float32> thinned(total, 0.0f);
        for (SizeType y = 1; y + 1 < height; ++y)
        {
            for (SizeType x = 1; x + 1 < width; ++x)
            {
                const SizeType index = y * width + x;
                const Float32 value = magnitude[index];
                if (value <= 0.0f)
                {
                    continue;
                }
                SizeType before = index - 1;
                SizeType after = index + 1;
                switch (direction[index])
                {
                    case 1:
                        before = index - width + 1;
                        after = index + width - 1;
                        break;
                    case 2:
                        before = index - width;
                        after = index + width;
                        break;
                    case 3:
                        before = index - width - 1;
                        after = index + width + 1;
                        break;
                    default:
                        break;
                }
                if (value >= magnitude[before] && value >= magnitude[after])
                {
                    thinned[index] = value;
                }
            }
        }

        // 双阈值 + 滞后：强边缘作种子，8 邻域内的弱边缘一并保留（显式栈，不递归）
        result.Create(width, height);
        result.Fill(0);
        std::vector<SizeType> stack;
        for (SizeType index = 0; index < total; ++index)
        {
            if (thinned[index] >= highThreshold)
            {
                stack.push_back(index);
            }
        }
        while (!stack.empty())
        {
            const SizeType index = stack.back();
            stack.pop_back();
            UInt8* pixel = result.Data() + index;
            if (*pixel == 255)
            {
                continue;
            }
            *pixel = 255;
            const SizeType x = index % width;
            const SizeType y = index / width;
            for (Int64 dy = -1; dy <= 1; ++dy)
            {
                for (Int64 dx = -1; dx <= 1; ++dx)
                {
                    if (dx == 0 && dy == 0)
                    {
                        continue;
                    }
                    const Int64 nx = static_cast<Int64>(x) + dx;
                    const Int64 ny = static_cast<Int64>(y) + dy;
                    if (nx < 0 || ny < 0 || nx >= static_cast<Int64>(width) ||
                        ny >= static_cast<Int64>(height))
                    {
                        continue;
                    }
                    const SizeType neighbour =
                        static_cast<SizeType>(ny) * width + static_cast<SizeType>(nx);
                    if (result.Data()[neighbour] != 0)
                    {
                        continue;
                    }
                    if (thinned[neighbour] >= lowThreshold)
                    {
                        stack.push_back(neighbour);
                    }
                }
            }
        }
        return result;
    }

    /// <summary>水平翻转（左右镜像）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>翻转结果。</returns>
    [[nodiscard]] inline GrayImage FlipHorizontal(const GrayImage& source)
    {
        GrayImage result;
        if (source.IsEmpty())
        {
            return result;
        }
        result.Create(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            const UInt8* row = source.Row(y);
            UInt8* output = result.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                output[x] = row[source.Width() - 1 - x];
            }
        }
        return result;
    }

    /// <summary>垂直翻转（上下镜像）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>翻转结果。</returns>
    [[nodiscard]] inline GrayImage FlipVertical(const GrayImage& source)
    {
        GrayImage result;
        if (source.IsEmpty())
        {
            return result;
        }
        result.Create(source.Width(), source.Height());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            const UInt8* row = source.Row(source.Height() - 1 - y);
            UInt8* output = result.Row(y);
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                output[x] = row[x];
            }
        }
        return result;
    }

    /// <summary>转置（宽高互换）。</summary>
    /// <param name="source">源图。</param>
    /// <returns>转置结果。</returns>
    [[nodiscard]] inline GrayImage Transpose(const GrayImage& source)
    {
        GrayImage result;
        if (source.IsEmpty())
        {
            return result;
        }
        result.Create(source.Height(), source.Width());
        for (SizeType y = 0; y < source.Height(); ++y)
        {
            for (SizeType x = 0; x < source.Width(); ++x)
            {
                result.At(y, x) = source.At(x, y);
            }
        }
        return result;
    }

    /// <summary>顺时针旋转 90° 的整数倍。</summary>
    /// <param name="source">源图。</param>
    /// <param name="times">旋转次数，按 90° 为单位取模 4。</param>
    /// <returns>旋转结果。</returns>
    [[nodiscard]] inline GrayImage Rotate90(const GrayImage& source, Int32 times)
    {
        Int32 turns = times % 4;
        if (turns < 0)
        {
            turns += 4;
        }
        GrayImage result = source;
        for (Int32 step = 0; step < turns; ++step)
        {
            // 顺时针 90° = 转置后再水平翻转
            result = FlipHorizontal(Transpose(result));
        }
        return result;
    }

    /// <summary>裁剪矩形区域（右/下边界以图像边界为限）。</summary>
    /// <param name="source">源图。</param>
    /// <param name="left">左边界（含）。</param>
    /// <param name="top">上边界（含）。</param>
    /// <param name="width">宽。</param>
    /// <param name="height">高。</param>
    /// <returns>裁剪结果；区域为空时返回空图。</returns>
    [[nodiscard]] inline GrayImage Crop(const GrayImage& source, SizeType left, SizeType top,
                                        SizeType width, SizeType height)
    {
        GrayImage result;
        if (source.IsEmpty() || width == 0 || height == 0 || left >= source.Width() ||
            top >= source.Height())
        {
            return result;
        }
        const SizeType actualWidth = std::min(width, source.Width() - left);
        const SizeType actualHeight = std::min(height, source.Height() - top);
        result.Create(actualWidth, actualHeight);
        for (SizeType y = 0; y < actualHeight; ++y)
        {
            const UInt8* row = source.Row(top + y) + left;
            UInt8* output = result.Row(y);
            for (SizeType x = 0; x < actualWidth; ++x)
            {
                output[x] = row[x];
            }
        }
        return result;
    }

    /// <summary>同时求最小与最大像素值。</summary>
    /// <param name="source">源图。</param>
    /// <param name="minimum">最小值的输出。</param>
    /// <param name="maximum">最大值的输出。</param>
    /// <returns>源图非空时 true；空图时不修改输出并返回 false。</returns>
    inline bool MinMax(const GrayImage& source, UInt8& minimum, UInt8& maximum)
    {
        if (source.IsEmpty())
        {
            return false;
        }
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        UInt8 low = 255;
        UInt8 high = 0;
        for (SizeType index = 0; index < total; ++index)
        {
            low = std::min(low, input[index]);
            high = std::max(high, input[index]);
        }
        minimum = low;
        maximum = high;
        return true;
    }

    /// <summary>像素均值。</summary>
    /// <param name="source">源图。</param>
    /// <returns>算术平均；空图返回 0。</returns>
    [[nodiscard]] inline Float64 Mean(const GrayImage& source)
    {
        if (source.IsEmpty())
        {
            return 0.0;
        }
        const SizeType total = source.Count();
        const UInt8* input = source.Data();
        UInt64 sum = 0;
        for (SizeType index = 0; index < total; ++index)
        {
            sum += input[index];
        }
        return static_cast<Float64>(sum) / static_cast<Float64>(total);
    }
}  // namespace ASL::Imaging

#endif  // ASL_ENABLE_DRAWING
