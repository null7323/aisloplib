#pragma once

// ============================================================================
//  ASL/Numerics/Convolution.h
//  一维 / 二维卷积与盒式模糊内核（HPC）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  信号处理与图像处理都绕不开卷积：滤波、模糊、边缘检测、特征提取。这里提供
//  三条路线，让调用方按核的形状选复杂度最低的一条：
//
//    * 一维直接卷积：O(n·k)，标量版与 SSE2 版（一次算 4 个输出）；
//    * 二维直接卷积：O(w·h·kw·kh)，任意核；
//    * 可分离卷积：行列分解后 O(w·h·(kw+kh))，核可分离时远快于二维直接；
//    * 盒式模糊：积分图实现 O(w·h)，与半径无关。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 输出与输入同尺寸，越界样本按 0 处理（零填充）；
//  * 核中心取 kernelSize / 2（偶数核中心偏右），不做翻转（相关而非严格卷积）；
//  * 输出缓冲区由调用方提供，允许与输入同址；
//  * 参数非法（空指针、零尺寸）直接返回，不写输出；
//  * 可分离卷积内部按需申请一张 w×h 的临时图；结果与二维直接卷积逐点一致。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#include <emmintrin.h>
#define ASL_CONVOLUTION_SSE2 1
#else
#define ASL_CONVOLUTION_SSE2 0
#endif

namespace ASL::Numerics
{
    /// <summary>卷积内核（零填充、同尺寸输出）。</summary>
    class Convolution final
    {
    private:
        /// <summary>一维卷积标量实现（内部与回退共用）。</summary>
        static void Convolve1DScalar(const Float32* input, SizeType count,
                                     const Float32* kernel, SizeType kernelSize,
                                     Float32* output) noexcept
        {
            const SizeType center = kernelSize / 2;
            for (SizeType i = 0; i < count; ++i)
            {
                Float32 sum = 0.0f;
                for (SizeType k = 0; k < kernelSize; ++k)
                {
                    const Int64 index = static_cast<Int64>(i) + static_cast<Int64>(k)
                        - static_cast<Int64>(center);
                    if (index >= 0 && index < static_cast<Int64>(count))
                    {
                        sum += input[static_cast<SizeType>(index)] * kernel[k];
                    }
                }
                output[i] = sum;
            }
        }

        /// <summary>二维直接卷积标量实现。</summary>
        static void Convolve2DScalar(const Float32* input, SizeType width, SizeType height,
                                     const Float32* kernel, SizeType kernelWidth,
                                     SizeType kernelHeight, Float32* output) noexcept
        {
            const SizeType centerX = kernelWidth / 2;
            const SizeType centerY = kernelHeight / 2;
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType x = 0; x < width; ++x)
                {
                    Float32 sum = 0.0f;
                    for (SizeType ky = 0; ky < kernelHeight; ++ky)
                    {
                        const Int64 sy = static_cast<Int64>(y) + static_cast<Int64>(ky)
                            - static_cast<Int64>(centerY);
                        if (sy < 0 || sy >= static_cast<Int64>(height))
                        {
                            continue;
                        }
                        const Float32* row = input + static_cast<SizeType>(sy) * width;
                        const Float32* kernelRow = kernel + ky * kernelWidth;
                        for (SizeType kx = 0; kx < kernelWidth; ++kx)
                        {
                            const Int64 sx = static_cast<Int64>(x) + static_cast<Int64>(kx)
                                - static_cast<Int64>(centerX);
                            if (sx >= 0 && sx < static_cast<Int64>(width))
                            {
                                sum += row[static_cast<SizeType>(sx)] * kernelRow[kx];
                            }
                        }
                    }
                    output[y * width + x] = sum;
                }
            }
        }

        /// <summary>校验卷积参数。</summary>
        [[nodiscard]] static bool Valid(const Float32* input, const Float32* kernel,
                                        const Float32* output) noexcept
        {
            return input != nullptr && kernel != nullptr && output != nullptr;
        }

    public:
        /// <summary>是否启用 SSE2 一维卷积路径。</summary>
        [[nodiscard]] static bool SimdAvailable() noexcept
        {
#if ASL_CONVOLUTION_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>一维卷积（标量）。</summary>
        static void Convolve1D(const Float32* input, SizeType count,
                               const Float32* kernel, SizeType kernelSize,
                               Float32* output) noexcept
        {
            if (!Valid(input, kernel, output) || count == 0 || kernelSize == 0)
            {
                return;
            }
            Convolve1DScalar(input, count, kernel, kernelSize, output);
        }

        /// <summary>一维卷积（SSE2 加速，尾部与边界自动回退标量）。</summary>
        static void Convolve1DSimd(const Float32* input, SizeType count,
                                   const Float32* kernel, SizeType kernelSize,
                                   Float32* output) noexcept
        {
            if (!Valid(input, kernel, output) || count == 0 || kernelSize == 0)
            {
                return;
            }
#if ASL_CONVOLUTION_SSE2
            const SizeType center = kernelSize / 2;
            const SizeType interiorBegin = center;
            const SizeType interiorEnd = (count > kernelSize - 1 - center)
                ? count - (kernelSize - 1 - center)
                : 0;
            // 边界先按标量算。
            const SizeType headEnd = (interiorBegin < count) ? interiorBegin : count;
            for (SizeType i = 0; i < headEnd; ++i)
            {
                Float32 sum = 0.0f;
                for (SizeType k = 0; k < kernelSize; ++k)
                {
                    const Int64 index = static_cast<Int64>(i) + static_cast<Int64>(k)
                        - static_cast<Int64>(center);
                    if (index >= 0 && index < static_cast<Int64>(count))
                    {
                        sum += input[static_cast<SizeType>(index)] * kernel[k];
                    }
                }
                output[i] = sum;
            }
            SizeType i = interiorBegin;
            for (; i + 4 <= interiorEnd; i += 4)
            {
                __m128 accumulator = _mm_setzero_ps();
                for (SizeType k = 0; k < kernelSize; ++k)
                {
                    const __m128 values = _mm_loadu_ps(input + i + k - center);
                    const __m128 weight = _mm_set1_ps(kernel[k]);
                    accumulator = _mm_add_ps(accumulator, _mm_mul_ps(values, weight));
                }
                _mm_storeu_ps(output + i, accumulator);
            }
            for (; i < count; ++i)
            {
                Float32 sum = 0.0f;
                for (SizeType k = 0; k < kernelSize; ++k)
                {
                    const Int64 index = static_cast<Int64>(i) + static_cast<Int64>(k)
                        - static_cast<Int64>(center);
                    if (index >= 0 && index < static_cast<Int64>(count))
                    {
                        sum += input[static_cast<SizeType>(index)] * kernel[k];
                    }
                }
                output[i] = sum;
            }
#else
            Convolve1DScalar(input, count, kernel, kernelSize, output);
#endif
        }

        /// <summary>二维直接卷积（任意核）。</summary>
        static void Convolve2D(const Float32* input, SizeType width, SizeType height,
                               const Float32* kernel, SizeType kernelWidth,
                               SizeType kernelHeight, Float32* output) noexcept
        {
            if (!Valid(input, kernel, output) || width == 0 || height == 0
                || kernelWidth == 0 || kernelHeight == 0)
            {
                return;
            }
            Convolve2DScalar(input, width, height, kernel, kernelWidth, kernelHeight, output);
        }

        /// <summary>可分离二维卷积：先横向 rowKernel，再纵向 columnKernel。</summary>
        /// <remarks>
        /// 结果等价于用 outer(rowKernel, columnKernel) 做二维直接卷积（zero padding、
        /// 中心取 size/2）。内部临时图按 width×height 申请一次。
        /// </remarks>
        static void Convolve2DSeparable(const Float32* input, SizeType width, SizeType height,
                                        const Float32* rowKernel, SizeType rowSize,
                                        const Float32* columnKernel, SizeType columnSize,
                                        Float32* output)
        {
            if (!Valid(input, rowKernel, output) || columnKernel == nullptr
                || width == 0 || height == 0 || rowSize == 0 || columnSize == 0)
            {
                return;
            }
            std::vector<Float32> horizontal(static_cast<SizeType>(width) * height);
            for (SizeType y = 0; y < height; ++y)
            {
                Convolve1DSimd(input + y * width, width, rowKernel, rowSize,
                               horizontal.data() + y * width);
            }

            const SizeType centerY = columnSize / 2;
#if ASL_CONVOLUTION_SSE2
            for (SizeType y = 0; y < height; ++y)
            {
                Float32* outRow = output + y * width;
                // 纵向核的零填充边界行按标量处理。
                SizeType interiorBegin = centerY;
                if (interiorBegin > height)
                {
                    interiorBegin = height;
                }
                const SizeType interiorEnd = (height > columnSize - 1 - centerY)
                    ? height - (columnSize - 1 - centerY)
                    : 0;
                if (y < interiorBegin || y >= interiorEnd)
                {
                    for (SizeType x = 0; x < width; ++x)
                    {
                        Float32 sum = 0.0f;
                        for (SizeType t = 0; t < columnSize; ++t)
                        {
                            const Int64 sy = static_cast<Int64>(y) + static_cast<Int64>(t)
                                - static_cast<Int64>(centerY);
                            if (sy >= 0 && sy < static_cast<Int64>(height))
                            {
                                sum += horizontal[static_cast<SizeType>(sy) * width + x]
                                    * columnKernel[t];
                            }
                        }
                        outRow[x] = sum;
                    }
                    continue;
                }
                SizeType x = 0;
                for (; x + 4 <= width; x += 4)
                {
                    __m128 accumulator = _mm_setzero_ps();
                    for (SizeType t = 0; t < columnSize; ++t)
                    {
                        const Int64 sy = static_cast<Int64>(y) + static_cast<Int64>(t)
                            - static_cast<Int64>(centerY);
                        if (sy < 0 || sy >= static_cast<Int64>(height))
                        {
                            continue;
                        }
                        const Float32* row = horizontal.data()
                            + static_cast<SizeType>(sy) * width + x;
                        accumulator = _mm_add_ps(accumulator,
                            _mm_mul_ps(_mm_loadu_ps(row), _mm_set1_ps(columnKernel[t])));
                    }
                    _mm_storeu_ps(outRow + x, accumulator);
                }
                for (; x < width; ++x)
                {
                    Float32 sum = 0.0f;
                    for (SizeType t = 0; t < columnSize; ++t)
                    {
                        const Int64 sy = static_cast<Int64>(y) + static_cast<Int64>(t)
                            - static_cast<Int64>(centerY);
                        if (sy >= 0 && sy < static_cast<Int64>(height))
                        {
                            sum += horizontal[static_cast<SizeType>(sy) * width + x]
                                * columnKernel[t];
                        }
                    }
                    outRow[x] = sum;
                }
            }
#else
            for (SizeType y = 0; y < height; ++y)
            {
                for (SizeType x = 0; x < width; ++x)
                {
                    Float32 sum = 0.0f;
                    for (SizeType t = 0; t < columnSize; ++t)
                    {
                        const Int64 sy = static_cast<Int64>(y) + static_cast<Int64>(t)
                            - static_cast<Int64>(centerY);
                        if (sy >= 0 && sy < static_cast<Int64>(height))
                        {
                            sum += horizontal[static_cast<SizeType>(sy) * width + x]
                                * columnKernel[t];
                        }
                    }
                    output[y * width + x] = sum;
                }
            }
#endif
        }

        /// <summary>盒式模糊：窗口半径 radius，边界按可用像素数取平均。</summary>
        /// <remarks>积分图实现，复杂度 O(width×height)，与半径无关。</remarks>
        static void BoxBlur2D(const Float32* input, SizeType width, SizeType height,
                              UInt32 radius, Float32* output)
        {
            if (input == nullptr || output == nullptr || width == 0 || height == 0)
            {
                return;
            }
            const SizeType stride = width + 1;
            const SizeType rows = height + 1;
            std::vector<Float64> integral(stride * rows, 0.0);
            for (SizeType y = 0; y < height; ++y)
            {
                Float64 rowSum = 0.0;
                for (SizeType x = 0; x < width; ++x)
                {
                    rowSum += static_cast<Float64>(input[y * width + x]);
                    integral[(y + 1) * stride + (x + 1)] =
                        integral[y * stride + (x + 1)] + rowSum;
                }
            }
            const Int64 r = static_cast<Int64>(radius);
            for (SizeType y = 0; y < height; ++y)
            {
                const Int64 top = (static_cast<Int64>(y) - r < 0) ? 0 : static_cast<Int64>(y) - r;
                const Int64 bottom = (static_cast<Int64>(y) + r >= static_cast<Int64>(height))
                    ? static_cast<Int64>(height) - 1
                    : static_cast<Int64>(y) + r;
                for (SizeType x = 0; x < width; ++x)
                {
                    const Int64 left = (static_cast<Int64>(x) - r < 0) ? 0 : static_cast<Int64>(x) - r;
                    const Int64 right = (static_cast<Int64>(x) + r >= static_cast<Int64>(width))
                        ? static_cast<Int64>(width) - 1
                        : static_cast<Int64>(x) + r;
                    const Float64 sum = integral[static_cast<SizeType>(bottom + 1) * stride
                                                 + static_cast<SizeType>(right + 1)]
                        - integral[static_cast<SizeType>(top) * stride
                                   + static_cast<SizeType>(right + 1)]
                        - integral[static_cast<SizeType>(bottom + 1) * stride
                                   + static_cast<SizeType>(left)]
                        + integral[static_cast<SizeType>(top) * stride
                                   + static_cast<SizeType>(left)];
                    const Int64 area = (bottom - top + 1) * (right - left + 1);
                    output[y * width + x] = static_cast<Float32>(sum / static_cast<Float64>(area));
                }
            }
        }
    };
}  // namespace ASL::Numerics
