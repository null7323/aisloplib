#pragma once

// ============================================================================
//  ASL/Numerics/ImageProcessingFilter.h
//  图像处理滤波器：IntegralImage / AdaptiveThreshold / BlockConvolution / ImageFilters / Stencil / ConnectedComponents
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  六种算法都在二维/三维数组上做局部邻域运算：自适应阈值、块卷积、常用滤波、积分图、三维模板、连通分量。
//  共享「行优先 + 显式边界处理 + 输出由调用方提供」的前提。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"
#include "SignalKernels.h"

#include <emmintrin.h>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_IMAGEFILTERS_SSE2 1
#else
#define ASL_IMAGEFILTERS_SSE2 0
#endif

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_STENCIL_SSE2 1
#else
#define ASL_STENCIL_SSE2 0
#endif

namespace ASL::Numerics
{
    // ========================================================================
    //  //  ASL/Numerics/IntegralImage.h
    //  //  积分图（summed-area table）：和表、平方和表、矩形查询
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  自适应阈值、Haar 特征、盒式滤波、局部均值/方差都要「任意矩形内像素之和」。
    //  //  逐次求和是 O(面积)，积分图把它变成 4 次加减——与矩形大小无关。平方和表
    //  //  再往前一步：用 sum 与 sum-of-squares 就能 O(1) 算出局部方差。
    //  //
    //  //  规则
    //  //  * 表尺寸 (width+1) × (height+1)，第 0 行/列全为 0，便于统一边界；
    //  //  * S(x, y) = 原图 [0,x) × [0,y) 的和；
    //  //  * BoxSum(x0,y0,x1,y1) 为半开区间 [x0,x1) × [y0,y1)，越界自动夹取；
    //  //  * 方差用「E[x²] − E[x]²」计算，面积非 0 时有效。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、宽高为 0 时不写输出；查询越界按夹取处理，空矩形返回 0。
    // ========================================================================


    /// <summary>积分图内核。</summary>
    class IntegralImage final
    {
    public:
        /// <summary>构造 <c>IntegralImage</c>：按参数初始化实例。</summary>
        IntegralImage() = delete;

        /// <summary>表所需的 Float64 个数。</summary>
        [[nodiscard]] static constexpr SizeType TableSize(SizeType width,
                                                           SizeType height) noexcept
        {
            return (width + 1) * (height + 1);
        }

        /// <summary>构建和表（table 需 (w+1)*(h+1) 个元素）。</summary>
        static void Build(const Float32* image, SizeType width, SizeType height,
                           Float64* table) noexcept
        {
            if (image == nullptr || table == nullptr || width == 0 || height == 0) { return; }
            const SizeType stride = width + 1;
            for (SizeType i = 0; i < stride * (height + 1); ++i) { table[i] = 0.0; }
            for (SizeType y = 0; y < height; ++y)
            {
                Float64 rowSum = 0.0;
                for (SizeType x = 0; x < width; ++x)
                {
                    rowSum += static_cast<Float64>(image[y * width + x]);
                    table[(y + 1) * stride + (x + 1)] = table[y * stride + (x + 1)] + rowSum;
                }
            }
        }

        /// <summary>构建平方和表。</summary>
        static void BuildSquared(const Float32* image, SizeType width, SizeType height,
                                  Float64* table) noexcept
        {
            if (image == nullptr || table == nullptr || width == 0 || height == 0) { return; }
            const SizeType stride = width + 1;
            for (SizeType i = 0; i < stride * (height + 1); ++i) { table[i] = 0.0; }
            for (SizeType y = 0; y < height; ++y)
            {
                Float64 rowSum = 0.0;
                for (SizeType x = 0; x < width; ++x)
                {
                    const Float64 value = static_cast<Float64>(image[y * width + x]);
                    rowSum += value * value;
                    table[(y + 1) * stride + (x + 1)] = table[y * stride + (x + 1)] + rowSum;
                }
            }
        }

        /// <summary>半开矩形 [x0,x1) × [y0,y1) 的和。</summary>
        [[nodiscard]] static Float64 BoxSum(const Float64* table, SizeType width,
                                              SizeType height, SizeType x0, SizeType y0,
                                              SizeType x1, SizeType y1) noexcept
        {
            if (table == nullptr) { return 0.0; }
            if (x0 > width) { x0 = width; }
            if (y0 > height) { y0 = height; }
            if (x1 > width) { x1 = width; }
            if (y1 > height) { y1 = height; }
            if (x0 >= x1 || y0 >= y1) { return 0.0; }
            const SizeType stride = width + 1;
            return table[y1 * stride + x1] - table[y0 * stride + x1]
                - table[y1 * stride + x0] + table[y0 * stride + x0];
        }

        /// <summary>矩形均值。</summary>
        [[nodiscard]] static Float32 BoxMean(const Float64* table, SizeType width,
                                              SizeType height, SizeType x0, SizeType y0,
                                              SizeType x1, SizeType y1) noexcept
        {
            if (x0 > width) { x0 = width; }
            if (y0 > height) { y0 = height; }
            if (x1 > width) { x1 = width; }
            if (y1 > height) { y1 = height; }
            if (x0 >= x1 || y0 >= y1) { return 0.0f; }
            const Float64 area = static_cast<Float64>((x1 - x0)) * static_cast<Float64>(y1 - y0);
            return static_cast<Float32>(
                BoxSum(table, width, height, x0, y0, x1, y1) / area);
        }

        /// <summary>矩形方差（E[x²] − E[x]²）。</summary>
        [[nodiscard]] static Float32 BoxVariance(const Float64* sumTable,
                                                   const Float64* squaredTable,
                                                   SizeType width, SizeType height,
                                                   SizeType x0, SizeType y0,
                                                   SizeType x1, SizeType y1) noexcept
        {
            if (sumTable == nullptr || squaredTable == nullptr) { return 0.0f; }
            if (x0 > width) { x0 = width; }
            if (y0 > height) { y0 = height; }
            if (x1 > width) { x1 = width; }
            if (y1 > height) { y1 = height; }
            if (x0 >= x1 || y0 >= y1) { return 0.0f; }
            const Float64 area = static_cast<Float64>(x1 - x0) * static_cast<Float64>(y1 - y0);
            const Float64 sum = BoxSum(sumTable, width, height, x0, y0, x1, y1);
            const Float64 squared = BoxSum(squaredTable, width, height, x0, y0, x1, y1);
            const Float64 mean = sum / area;
            const Float64 variance = squared / area - mean * mean;
            return static_cast<Float32>((variance < 0.0) ? 0.0 : variance);
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/AdaptiveThreshold.h
    //  //  二值化：Otsu 全局阈值 + 积分图的局部均值阈值
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  文档扫描、缺陷检测、细胞分割都靠二值化。全局阈值（Otsu）在光照均匀时又快
    //  //  又稳；光照不均时必须用局部阈值——逐像素算邻域均值代价高，积分图能把它压
    //  //  到常数时间。本模块把两种都给出，并固定 Otsu 的并列处理（取最小的 t）。
    //  //
    //  //  规则
    //  //  * Otsu：在 256 级直方图上最大化类间方差 wB·wF·(mB−mF)²，并列取最小阈值；
    //  //  * 局部均值：窗口边长 window（奇数，内部按 window/2 取半径），边缘按夹取；
    //  //  * 判据 pixel > mean + offset 输出 255，否则 0；
    //  //  * 输入图像为 Float32（0..255 量级），输出 UInt8 掩码。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、宽高为 0 时返回 false；window 小于 1 按 1 处理；全常数图像的
    //  //  Otsu 返回 0（无分割意义，但仍确定）。积分图由调用方提供：早期版本用固定
    //  //  4096 的栈表，1024² 图像会超出上限而静默不处理，已改为显式传参。
    // ========================================================================


    /// <summary>自适应阈值内核。</summary>
    class AdaptiveThreshold final
    {
    public:
        /// <summary>构造 <c>AdaptiveThreshold</c>：按参数初始化实例。</summary>
        AdaptiveThreshold() = delete;

        /// <summary>Otsu 全局阈值（UInt8 灰度直方图）。</summary>
        [[nodiscard]] static UInt8 Otsu(const UInt8* pixels, SizeType count) noexcept
        {
            if (pixels == nullptr || count == 0) { return 0; }
            UInt32 histogram[256] = {};
            for (SizeType i = 0; i < count; ++i) { ++histogram[pixels[i]]; }
            Float64 totalSum = 0.0;
            for (UInt32 value = 0; value < 256; ++value)
            {
                totalSum += static_cast<Float64>(value) * histogram[value];
            }
            Float64 best = -1.0;
            UInt8 threshold = 0;
            Float64 backgroundSum = 0.0;
            UInt32 backgroundCount = 0;
            for (UInt32 value = 0; value < 256; ++value)
            {
                backgroundCount += histogram[value];
                if (backgroundCount == 0) { continue; }
                const UInt32 foregroundCount = static_cast<UInt32>(count) - backgroundCount;
                if (foregroundCount == 0) { break; }
                backgroundSum += static_cast<Float64>(value) * histogram[value];
                const Float64 meanBackground = backgroundSum / backgroundCount;
                const Float64 meanForeground =
                    (totalSum - backgroundSum) / foregroundCount;
                const Float64 delta = meanBackground - meanForeground;
                const Float64 between = static_cast<Float64>(backgroundCount)
                    * foregroundCount * delta * delta;
                if (between > best)
                {
                    best = between;
                    threshold = static_cast<UInt8>(value);
                }
            }
            return threshold;
        }

        /// <summary>局部均值阈值（积分图加速，表由调用方提供）。</summary>
        /// <returns>参数非法或表容量不足时返回 false。</returns>
        [[nodiscard]] static bool LocalMean(const Float32* image, SizeType width,
                                             SizeType height, SizeType window,
                                             Float32 offset, UInt8* binary,
                                             Float64* table,
                                             SizeType tableFloats) noexcept
        {
            if (image == nullptr || binary == nullptr || table == nullptr
                || width == 0 || height == 0)
            {
                return false;
            }
            const SizeType tableSize = IntegralImage::TableSize(width, height);
            if (tableFloats < tableSize) { return false; }
            IntegralImage::Build(image, width, height, table);
            const SizeType half = ((window < 1) ? 1 : window) / 2;
            for (SizeType y = 0; y < height; ++y)
            {
                const SizeType y0 = (y > half) ? (y - half) : 0;
                const SizeType y1 = (y + half + 1 < height) ? (y + half + 1) : height;
                for (SizeType x = 0; x < width; ++x)
                {
                    const SizeType x0 = (x > half) ? (x - half) : 0;
                    const SizeType x1 = (x + half + 1 < width) ? (x + half + 1) : width;
                    const Float64 area = static_cast<Float64>(x1 - x0)
                        * static_cast<Float64>(y1 - y0);
                    const Float64 sum = IntegralImage::BoxSum(table, width, height,
                                                               x0, y0, x1, y1);
                    const Float64 mean = sum / area;
                    binary[y * width + x] = (static_cast<Float64>(image[y * width + x])
                        > mean + static_cast<Float64>(offset)) ? 255 : 0;
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/BlockConvolution.h
    //  //  重叠保留（overlap-save）分块卷积
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  FftConvolution 用重叠相加，块与块的结果要相加；重叠保留则换个思路：
    //  //  每块多取 kernelLength−1 个历史样本，FFT 后取后半段直接作为输出，
    //  //  省掉累加与清零，适合流式处理（每来一块就出一块）。两者数学等价，
    //  //  本模块用来与 FftConvolution 互相印证。
    //  //
    //  //  规则
    //  //  * 块大小必须是 2 的幂，FFT 长度为 2×块大小；
    //  //  * 每块取 [pos−kernelLength+1, pos+blockSize) 共 2×blockSize 个样本，
    //  //    不足处在最前面补零；
    //  //  * 核谱只算一次；每块 IFFT 后丢掉前 blockSize 个样本（含循环卷积污染）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、块大小非 2 的幂或 scratch 不足时返回 false；
    //  //  输出长度 = signalLength + kernelLength − 1。
    // ========================================================================


    /// <summary>重叠保留卷积。</summary>
    class BlockConvolution final
    {
    public:
        /// <summary>构造 <c>BlockConvolution</c>：按参数初始化实例。</summary>
        BlockConvolution() = delete;

        /// <summary>输出长度。</summary>
        [[nodiscard]] static constexpr SizeType OutputLength(SizeType signalLength,
                                                              SizeType kernelLength) noexcept
        {
            if (signalLength == 0 || kernelLength == 0) { return 0; }
            return signalLength + kernelLength - 1;
        }

        /// <summary>所需 scratch 的 float 数（4 个 FFT 长度）。</summary>
        [[nodiscard]] static constexpr SizeType RequiredScratch(SizeType blockSize) noexcept
        {
            return blockSize * 8;
        }

        /// <summary>分块卷积。</summary>
        [[nodiscard]] static bool Convolve(const Float32* signal, SizeType signalLength,
                                            const Float32* kernel, SizeType kernelLength,
                                            SizeType blockSize, Float32* output,
                                            SizeType outputCapacity, Float32* scratch,
                                            SizeType scratchFloats) noexcept
        {
            const SizeType outputLength = OutputLength(signalLength, kernelLength);
            if (signal == nullptr || kernel == nullptr || output == nullptr
                || scratch == nullptr || outputLength == 0)
            {
                return false;
            }
            if (outputCapacity < outputLength) { return false; }
            if (blockSize < 2 || !FftKernels::IsPowerOfTwo(blockSize)) { return false; }
            if (kernelLength > blockSize + 1) { return false; }
            const SizeType fftLength = blockSize * 2;
            if (scratchFloats < RequiredScratch(blockSize)) { return false; }

            Float32* kernelReal = scratch;
            Float32* kernelImag = scratch + fftLength;
            Float32* blockReal = scratch + fftLength * 2;
            Float32* blockImag = scratch + fftLength * 3;

            for (SizeType i = 0; i < outputLength; ++i) { output[i] = 0.0f; }

            for (SizeType i = 0; i < fftLength; ++i)
            {
                kernelReal[i] = (i < kernelLength) ? kernel[i] : 0.0f;
                kernelImag[i] = 0.0f;
            }
            if (!FftKernels::Forward(kernelReal, kernelImag, fftLength)) { return false; }

            for (SizeType start = 0; start < outputLength; start += blockSize)
            {
                // 历史样本放在前 blockSize 个位置，当前块放在后 blockSize 个
                const Int64 historyStart = static_cast<Int64>(start)
                    - static_cast<Int64>(blockSize);
                for (SizeType i = 0; i < fftLength; ++i)
                {
                    const Int64 index = historyStart + static_cast<Int64>(i);
                    blockReal[i] = (index >= 0 && index < static_cast<Int64>(signalLength))
                        ? signal[static_cast<SizeType>(index)] : 0.0f;
                    blockImag[i] = 0.0f;
                }
                if (!FftKernels::Forward(blockReal, blockImag, fftLength)) { return false; }
                for (SizeType i = 0; i < fftLength; ++i)
                {
                    const Float32 real = blockReal[i] * kernelReal[i]
                        - blockImag[i] * kernelImag[i];
                    const Float32 imag = blockReal[i] * kernelImag[i]
                        + blockImag[i] * kernelReal[i];
                    blockReal[i] = real;
                    blockImag[i] = imag;
                }
                if (!FftKernels::Inverse(blockReal, blockImag, fftLength)) { return false; }
                for (SizeType i = 0; i < blockSize; ++i)
                {
                    const SizeType position = start + i;
                    if (position >= outputLength) { break; }
                    output[position] = blockReal[blockSize + i];
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/ImageFilters.h
    //  //  图像滤波内核：可分离盒式模糊（滑动窗口）+ 3x3 卷积（SSE2 4 列并行）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  模糊、锐化、边缘检测在预处理里到处都是。直接按模板卷积是 O(9N)，盒式模糊
    //  //  用"可分离 + 滑动窗口"可以降到 O(N)，与半径无关；3x3 通用卷积则可以用
    //  //  SSE2 一次算 4 个相邻像素，把乘法和加法吞吐提上来。
    //  //
    //  //  两种实现都只操作调用方提供的缓冲，不分配、不依赖任何图像库：
    //  //  * BlurSeparable(src, dst, width, height, radius, scratch)
    //  //    水平滑动窗口写入 scratch，再垂直滑动窗口写入 dst；边界 clamp；
    //  //  * Convolve3x3 / Convolve3x3Simd：每行从最左非边界列开始，4 列一组用
    //  //    SSE2 累加，余下列走标量；边界列单独按 clamp 处理。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空、尺寸为 0、radius 为 0 时直接返回；scratch 至少 width*height 个
    //  //  float；SSE2 不可用时 Simd 版本自动退回标量版本。
    // ========================================================================


    /// <summary>图像滤波内核。</summary>
    class ImageFilters final
    {
    public:
        /// <summary>构造 <c>ImageFilters</c>：按参数初始化实例。</summary>
        ImageFilters() = delete;

        /// <summary>当前编译单元是否启用 SSE2 卷积。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_IMAGEFILTERS_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>可分离盒式模糊：水平滑动窗口 + 垂直滑动窗口。</summary>
        static void BlurSeparable(const Float32* src, Float32* dst, SizeType width,
                                   SizeType height, SizeType radius,
                                   Float32* scratch) noexcept
        {
            if (src == nullptr || dst == nullptr || scratch == nullptr
                || width == 0 || height == 0 || radius == 0)
            {
                return;
            }
            const SizeType window = radius * 2 + 1;
            // 水平：滑动窗口，O(width) 而非 O(width*radius)
            for (SizeType y = 0; y < height; ++y)
            {
                const Float32* row = src + y * width;
                Float32* output = scratch + y * width;
                Float32 sum = 0.0f;
                for (Int64 delta = -static_cast<Int64>(radius);
                     delta <= static_cast<Int64>(radius); ++delta)
                {
                    const SizeType x = Clamp(static_cast<Int64>(delta), 0,
                                             static_cast<Int64>(width) - 1);
                    sum += row[x];
                }
                const Float32 divisor = static_cast<Float32>(window);
                for (SizeType x = 0; x < width; ++x)
                {
                    output[x] = sum / divisor;
                    const Int64 outgoing = static_cast<Int64>(x) - static_cast<Int64>(radius);
                    const Int64 incoming = static_cast<Int64>(x) + static_cast<Int64>(radius) + 1;
                    const SizeType removeIndex = Clamp(outgoing, 0,
                        static_cast<Int64>(width) - 1);
                    const SizeType addIndex = Clamp(incoming, 0,
                        static_cast<Int64>(width) - 1);
                    sum += row[addIndex] - row[removeIndex];
                }
            }
            // 垂直：同样用滑动窗口
            for (SizeType x = 0; x < width; ++x)
            {
                Float32 sum = 0.0f;
                for (Int64 delta = -static_cast<Int64>(radius);
                     delta <= static_cast<Int64>(radius); ++delta)
                {
                    const SizeType y = Clamp(static_cast<Int64>(delta), 0,
                                             static_cast<Int64>(height) - 1);
                    sum += scratch[y * width + x];
                }
                const Float32 divisor = static_cast<Float32>(window);
                for (SizeType y = 0; y < height; ++y)
                {
                    dst[y * width + x] = sum / divisor;
                    const Int64 outgoing = static_cast<Int64>(y) - static_cast<Int64>(radius);
                    const Int64 incoming = static_cast<Int64>(y) + static_cast<Int64>(radius) + 1;
                    const SizeType removeIndex = Clamp(outgoing, 0,
                        static_cast<Int64>(height) - 1);
                    const SizeType addIndex = Clamp(incoming, 0,
                        static_cast<Int64>(height) - 1);
                    sum += scratch[addIndex * width + x]
                        - scratch[removeIndex * width + x];
                }
            }
        }

        /// <summary>标量 3x3 卷积（边界 clamp）。</summary>
        static void Convolve3x3(const Float32* src, Float32* dst, SizeType width,
                                 SizeType height, const Float32* kernel) noexcept
        {
            if (src == nullptr || dst == nullptr || kernel == nullptr
                || width == 0 || height == 0)
            {
                return;
            }
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType x = 0; x < width; ++x)
                {
                    dst[y * width + x] = ConvolvePixel(src, width, height,
                                                        kernel, x, y);
                }
            }
        }

        /// <summary>SSE2 3x3 卷积：4 个相邻像素一组，余下走标量。</summary>
        static void Convolve3x3Simd(const Float32* src, Float32* dst, SizeType width,
                                     SizeType height, const Float32* kernel) noexcept
        {
            if (src == nullptr || dst == nullptr || kernel == nullptr
                || width == 0 || height == 0)
            {
                return;
            }
            for (SizeType y = 0; y < height; ++y)
            {
                SizeType x = 0;
#if ASL_IMAGEFILTERS_SSE2
                // 只有内部行能用连续三行指针；顶/底行必须 clamp，走标量。
                // 列方向同理：第 0 列是左边界，SIMD 从 1 开始，
                // 且最后一列要读到 x+4（3x3 模板右邻），所以条件是 x+5<=width。
                if (y > 0 && y + 1 < height && width >= 6)
                {
                    dst[y * width] = ConvolvePixel(src, width, height, kernel, 0, y);
                    x = 1;
                    for (; x + 5 <= width; x += 4)
                    {
                        __m128 accumulator = _mm_setzero_ps();
                        for (SizeType ky = 0; ky < 3; ++ky)
                        {
                            const Float32* row = src + (y + ky - 1) * width;
                            for (SizeType kx = 0; kx < 3; ++kx)
                            {
                                const __m128 pixels = _mm_loadu_ps(row + x + kx - 1);
                                const __m128 weights = _mm_set1_ps(kernel[ky * 3 + kx]);
                                accumulator = _mm_add_ps(accumulator,
                                                         _mm_mul_ps(pixels, weights));
                            }
                        }
                        _mm_storeu_ps(dst + y * width + x, accumulator);
                    }
                }
#endif
                for (; x < width; ++x)
                {
                    dst[y * width + x] = ConvolvePixel(src, width, height,
                                                        kernel, x, y);
                }
            }
        }

    private:
        /// <summary>把有符号下标夹到 [0, limit]。</summary>
        [[nodiscard]] static SizeType Clamp(Int64 value, Int64 low, Int64 high) noexcept
        {
            if (value < low) { return static_cast<SizeType>(low); }
            if (value > high) { return static_cast<SizeType>(high); }
            return static_cast<SizeType>(value);
        }

        /// <summary>单像素卷积（边界 clamp）。</summary>
        [[nodiscard]] static Float32 ConvolvePixel(const Float32* src, SizeType width,
                                                    SizeType height, const Float32* kernel,
                                                    SizeType x, SizeType y) noexcept
        {
            Float32 sum = 0.0f;
            for (SizeType ky = 0; ky < 3; ++ky)
            {
                const SizeType yy = Clamp(static_cast<Int64>(y) + static_cast<Int64>(ky) - 1,
                                          0, static_cast<Int64>(height) - 1);
                for (SizeType kx = 0; kx < 3; ++kx)
                {
                    const SizeType xx = Clamp(static_cast<Int64>(x) + static_cast<Int64>(kx) - 1,
                                              0, static_cast<Int64>(width) - 1);
                    sum += src[yy * width + xx] * kernel[ky * 3 + kx];
                }
            }
            return sum;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/Stencil.h
    //  //  三维 7 点模板计算：朴素 / SSE2 / 缓存分块 / 分块+SSE2
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  Jacobi 迭代、热传导、泊松求解、三维卷积的核心都是同一条模板：
    //  //
    //  //      out[x,y,z] = center·in[x,y,z] + neighbor·Σ(六个邻居)
    //  //
    //  //  越界邻居按 0 处理。朴素实现每条指令带 6 次边界判断；SSE2 版本沿 x 轴
    //  //  一次推进 4 个输出，把 7 次加载压成 7 条向量加载；分块版本按 z/y/x 三维
    //  //  瓦片重排循环，改善跨 z 层的缓存复用。
    //  //
    //  //  约定
    //  //  --------------------------------------------------------------------------
    //  //  * 输入输出均为行优先、同尺寸；允许同一块内存先读后写（逐元素计算，
    //  //    但邻居在写入后会被覆盖，因此**迭代场景必须双缓冲**）；
    //  //  * 输出缓冲区由调用方提供，不能与输入重叠；
    //  //  * 维度为 0 或空指针直接返回，不写输出；
    //  //  * 瓦片尺寸为 0 时按 1 处理（退化为逐点循环）。
    // ========================================================================


    /// <summary>三维 7 点模板内核。</summary>
    class Stencil final
    {
    private:
        /// <summary>单点标量计算（带边界判断）。</summary>
        [[nodiscard]] static Float32 ScalarAt(const Float32* input, SizeType width,
                                              SizeType height, SizeType depth,
                                              SizeType x, SizeType y, SizeType z,
                                              Float32 center, Float32 neighbor) noexcept
        {
            const SizeType slice = width * height;
            const SizeType index = z * slice + y * width + x;
            Float32 sum = center * input[index];
            sum += (x > 0) ? neighbor * input[index - 1] : 0.0f;
            sum += (x + 1 < width) ? neighbor * input[index + 1] : 0.0f;
            sum += (y > 0) ? neighbor * input[index - width] : 0.0f;
            sum += (y + 1 < height) ? neighbor * input[index + width] : 0.0f;
            sum += (z > 0) ? neighbor * input[index - slice] : 0.0f;
            sum += (z + 1 < depth) ? neighbor * input[index + slice] : 0.0f;
            return sum;
        }

        /// <summary>一整行（x 方向）标量计算。</summary>
        static void RowScalar(const Float32* input, SizeType width, SizeType height,
                              SizeType depth, SizeType y, SizeType z,
                              Float32 center, Float32 neighbor, Float32* output) noexcept
        {
            const SizeType slice = width * height;
            const SizeType rowStart = z * slice + y * width;
            for (SizeType x = 0; x < width; ++x)
            {
                output[rowStart + x] = ScalarAt(input, width, height, depth, x, y, z,
                                                center, neighbor);
            }
        }

        /// <summary>一整行向量化计算（非内部行自动回退标量）。</summary>
        static void RowSimd(const Float32* input, SizeType width, SizeType height,
                            SizeType depth, SizeType y, SizeType z,
                            Float32 center, Float32 neighbor, Float32* output) noexcept
        {
#if ASL_STENCIL_SSE2
            const SizeType slice = width * height;
            const SizeType rowStart = z * slice + y * width;
            const bool interiorRow = (y > 0 && y + 1 < height && z > 0 && z + 1 < depth);
            if (!interiorRow || width < 6)
            {
                RowScalar(input, width, height, depth, y, z, center, neighbor, output);
                return;
            }
            output[rowStart] = ScalarAt(input, width, height, depth, 0, y, z,
                                        center, neighbor);
            const __m128 centerWeight = _mm_set1_ps(center);
            const __m128 neighborWeight = _mm_set1_ps(neighbor);
            SizeType x = 1;
            for (; x + 4 <= width - 1; x += 4)
            {
                const Float32* base = input + rowStart + x;
                __m128 sum = _mm_mul_ps(_mm_loadu_ps(base), centerWeight);
                __m128 neighbors = _mm_loadu_ps(base - 1);
                neighbors = _mm_add_ps(neighbors, _mm_loadu_ps(base + 1));
                neighbors = _mm_add_ps(neighbors, _mm_loadu_ps(base - width));
                neighbors = _mm_add_ps(neighbors, _mm_loadu_ps(base + width));
                neighbors = _mm_add_ps(neighbors, _mm_loadu_ps(base - slice));
                neighbors = _mm_add_ps(neighbors, _mm_loadu_ps(base + slice));
                sum = _mm_add_ps(sum, _mm_mul_ps(neighbors, neighborWeight));
                _mm_storeu_ps(output + rowStart + x, sum);
            }
            for (; x < width; ++x)
            {
                output[rowStart + x] = ScalarAt(input, width, height, depth, x, y, z,
                                                center, neighbor);
            }
#else
            RowScalar(input, width, height, depth, y, z, center, neighbor, output);
#endif
        }

        /// <summary>路由到行计算函数。</summary>
        using RowFunction = void (*)(const Float32*, SizeType, SizeType, SizeType,
                                     SizeType, SizeType, Float32, Float32, Float32*);

        /// <summary>通用循环（可选分块）。</summary>
        static void Run(const Float32* input, SizeType width, SizeType height, SizeType depth,
                        Float32 center, Float32 neighbor, Float32* output,
                        SizeType tileZ, SizeType tileY, RowFunction row) noexcept
        {
            if (input == nullptr || output == nullptr || width == 0 || height == 0
                || depth == 0)
            {
                return;
            }
            if (tileZ == 0) { tileZ = 1; }
            if (tileY == 0) { tileY = 1; }
            for (SizeType zBegin = 0; zBegin < depth; zBegin += tileZ)
            {
                const SizeType zEnd = (zBegin + tileZ < depth) ? zBegin + tileZ : depth;
                for (SizeType yBegin = 0; yBegin < height; yBegin += tileY)
                {
                    const SizeType yEnd = (yBegin + tileY < height) ? yBegin + tileY : height;
                    for (SizeType z = zBegin; z < zEnd; ++z)
                    {
                        for (SizeType y = yBegin; y < yEnd; ++y)
                        {
                            row(input, width, height, depth, y, z, center, neighbor, output);
                        }
                    }
                }
            }
        }

        /// <summary>默认瓦片尺寸（按 128³ 实测调优）。</summary>
        static constexpr SizeType DefaultTile = 8;

    public:
        /// <summary>构造 <c>Stencil</c>：按参数初始化实例。</summary>
        Stencil() = delete;

        /// <summary>SSE2 是否可用。</summary>
        [[nodiscard]] static bool SimdAvailable() noexcept
        {
#if ASL_STENCIL_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>朴素实现（全量边界判断）。</summary>
        static void Stencil7(const Float32* input, SizeType width, SizeType height,
                             SizeType depth, Float32 center, Float32 neighbor,
                             Float32* output) noexcept
        {
            Run(input, width, height, depth, center, neighbor, output,
                depth, height, &RowScalar);
        }

        /// <summary>SSE2 实现（边界行回退标量）。</summary>
        static void Stencil7Simd(const Float32* input, SizeType width, SizeType height,
                                 SizeType depth, Float32 center, Float32 neighbor,
                                 Float32* output) noexcept
        {
            Run(input, width, height, depth, center, neighbor, output,
                depth, height, &RowSimd);
        }

        /// <summary>缓存分块标量实现。</summary>
        static void Stencil7Tiled(const Float32* input, SizeType width, SizeType height,
                                  SizeType depth, Float32 center, Float32 neighbor,
                                  Float32* output,
                                  SizeType tileZ = DefaultTile,
                                  SizeType tileY = DefaultTile) noexcept
        {
            Run(input, width, height, depth, center, neighbor, output,
                tileZ, tileY, &RowScalar);
        }

        /// <summary>缓存分块 + SSE2 实现。</summary>
        static void Stencil7TiledSimd(const Float32* input, SizeType width, SizeType height,
                                      SizeType depth, Float32 center, Float32 neighbor,
                                      Float32* output,
                                      SizeType tileZ = DefaultTile,
                                      SizeType tileY = DefaultTile) noexcept
        {
            Run(input, width, height, depth, center, neighbor, output,
                tileZ, tileY, &RowSimd);
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/ConnectedComponents.h
    //  //  二值连通域标记：两遍扫描 + 并查集，另给分量统计
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  分割之后要按连通块做过滤（去噪点、取最大块、算包围盒）。逐像素 BFS 需要
    //  //  队列且顺序不稳定；两遍扫描 + 并查集只需一趟标记、一趟合并，输出标签按
    //  //  出现顺序重排，结果与扫描方向一一对应，便于复现和比对。
    //  //
    //  //  规则
    //  //  * 4 连通看上、左；8 连通再加上左上、右上；
    //  //  * 首次出现的邻域为空时新建标签，否则取邻域最小标签并合并；
    //  //  * 第二遍用并查集根覆盖标签，再按「首次出现顺序」重新编号为 1..N；
    //  //  * 背景（mask 为 0）标签恒为 0。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  像素数上限 4096（内部并查集定长）；宽高为 0 或指针为空返回 0；
    //  //  统计数组容量不足时只写前 capacity 个分量。
    // ========================================================================


    /// <summary>连通域统计。</summary>
    struct ComponentStats final
    {
        /// <summary>像素数。</summary>
        SizeType Area = 0;
        /// <summary>最小 X。</summary>
        UInt32 MinX = 0;
        /// <summary>最小 Y。</summary>
        UInt32 MinY = 0;
        /// <summary>最大 X。</summary>
        UInt32 MaxX = 0;
        /// <summary>最大 Y。</summary>
        UInt32 MaxY = 0;
    };

    /// <summary>连通域标记内核。</summary>
    class ConnectedComponents final
    {
    public:
        /// <summary>支持的像素数上限。</summary>
        static constexpr SizeType MaximumPixels = 4096;

        /// <summary>构造 <c>ConnectedComponents</c>：按参数初始化实例。</summary>
        ConnectedComponents() = delete;

        /// <summary>标记连通域，返回分量数（标签从 1 开始）。</summary>
        [[nodiscard]] static SizeType Label(const UInt8* mask, SizeType width,
                                             SizeType height, UInt32* labels,
                                             bool eightConnected) noexcept
        {
            if (mask == nullptr || labels == nullptr || width == 0 || height == 0)
            {
                return 0;
            }
            const SizeType pixels = width * height;
            if (pixels > MaximumPixels) { return 0; }

            UInt32 parent[MaximumPixels + 1] = {};
            for (SizeType i = 0; i <= pixels; ++i) { parent[i] = static_cast<UInt32>(i); }
            UInt32 next = 1;
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType x = 0; x < width; ++x)
                {
                    const SizeType index = y * width + x;
                    labels[index] = 0;
                    if (mask[index] == 0) { continue; }
                    UInt32 best = 0;
                    UInt32 candidates[4] = {};
                    SizeType candidateCount = 0;
                    if (x > 0 && labels[index - 1] != 0)
                    {
                        candidates[candidateCount++] = labels[index - 1];
                    }
                    if (y > 0 && labels[index - width] != 0)
                    {
                        candidates[candidateCount++] = labels[index - width];
                    }
                    if (eightConnected && x > 0 && y > 0
                        && labels[index - width - 1] != 0)
                    {
                        candidates[candidateCount++] = labels[index - width - 1];
                    }
                    if (eightConnected && x + 1 < width && y > 0
                        && labels[index - width + 1] != 0)
                    {
                        candidates[candidateCount++] = labels[index - width + 1];
                    }
                    if (candidateCount == 0)
                    {
                        labels[index] = next;
                        parent[next] = next;
                        ++next;
                        continue;
                    }
                    best = candidates[0];
                    for (SizeType i = 1; i < candidateCount; ++i)
                    {
                        if (candidates[i] < best) { best = candidates[i]; }
                    }
                    labels[index] = best;
                    for (SizeType i = 0; i < candidateCount; ++i)
                    {
                        const UInt32 other = Find(parent, candidates[i]);
                        const UInt32 root = Find(parent, best);
                        if (other == root) { continue; }
                        if (other < root) { parent[root] = other; }
                        else { parent[other] = root; }
                    }
                }
            }
            // 第二遍：根覆盖 + 按出现顺序重编号
            UInt32 mapping[MaximumPixels + 1] = {};
            UInt32 componentCount = 0;
            for (SizeType i = 0; i < pixels; ++i)
            {
                if (labels[i] == 0) { continue; }
                const UInt32 root = Find(parent, labels[i]);
                if (mapping[root] == 0)
                {
                    mapping[root] = ++componentCount;
                }
                labels[i] = mapping[root];
            }
            return componentCount;
        }

        /// <summary>收集每个分量的面积与包围盒。</summary>
        static SizeType Collect(const UInt32* labels, SizeType width, SizeType height,
                                 ComponentStats* stats, SizeType capacity) noexcept
        {
            if (labels == nullptr || stats == nullptr || capacity == 0) { return 0; }
            const SizeType pixels = width * height;
            for (SizeType i = 0; i < capacity; ++i) { stats[i] = ComponentStats{}; }
            UInt32 seen = 0;
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType x = 0; x < width; ++x)
                {
                    const UInt32 label = labels[y * width + x];
                    if (label == 0 || label > capacity) { continue; }
                    ComponentStats& entry = stats[label - 1];
                    if (entry.Area == 0)
                    {
                        entry.MinX = static_cast<UInt32>(x);
                        entry.MaxX = static_cast<UInt32>(x);
                        entry.MinY = static_cast<UInt32>(y);
                        entry.MaxY = static_cast<UInt32>(y);
                    }
                    else
                    {
                        if (x < entry.MinX) { entry.MinX = static_cast<UInt32>(x); }
                        if (x > entry.MaxX) { entry.MaxX = static_cast<UInt32>(x); }
                        if (y < entry.MinY) { entry.MinY = static_cast<UInt32>(y); }
                        if (y > entry.MaxY) { entry.MaxY = static_cast<UInt32>(y); }
                    }
                    ++entry.Area;
                    (void)seen;
                }
            }
            SizeType count = 0;
            for (SizeType i = 0; i < capacity; ++i)
            {
                if (stats[i].Area != 0) { ++count; }
            }
            return count;
        }

    private:
        /// <summary>并查集查找（路径压缩）。</summary>
        [[nodiscard]] static UInt32 Find(UInt32* parent, UInt32 value) noexcept
        {
            while (parent[value] != value)
            {
                parent[value] = parent[parent[value]];
                value = parent[value];
            }
            return value;
        }
    };

}  // namespace ASL::Numerics
