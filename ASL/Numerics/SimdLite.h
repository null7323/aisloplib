#pragma once

// ============================================================================
//  ASL/Numerics/SimdLite.h
//  轻量 SIMD 内核：float32 / float64 的逐元素运算、点积、归约与开方
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Numerics 目前只有标量数学与位运算，信号处理、图形学、机器学习预处理里
//  最常见的「大数组逐元素乘加」没有可移植的加速层。本文件用 x86 SSE2
//  内联函数实现 4×float / 2×double 内核，其他平台自动退回标量；不引入
//  运行时类型、不分配内存、不改变调用方数据布局。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  * 对外只暴露「数组进、数组出」的函数，不暴露 __m128，避免 ABI 与平台头
//    泄漏到调用方；
//  * 小数组（<4 / <2）直接走标量尾部，不做特殊分支预测；
//  * 没有 AVX 运行时分派：SSE2 是 x64 基线，收益已足够，且避免 cpuid 与
//    编译单元之间的指令集不一致；
//  * 点积/归约的加法顺序与标量不同，浮点结果允许按误差比较。
//
//  边界
//  --------------------------------------------------------------------------
//  指针为空或 count == 0 时：逐元素函数不写输出，Dot/Sum 返回 0，
//  Min/Max 返回 fallback；不支持就地别名以外的重叠语义（输入与输出可相同，
//  逐元素实现按元素读取后再写入）。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>

#if defined(_M_X64) || defined(__x86_64__) || defined(__SSE2__) \
    || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#define ASL_SIMD_HAS_SSE2 1
#include <emmintrin.h>
#endif

namespace ASL::Numerics
{

#if ASL_HAS_AVX2 || ASL_HAS_RUNTIME_AVX2
    ASL_AVX2_TARGET
    /// <summary>AVX2 逐元素 float32 加法内核（8 路）。</summary>
    /// <param name="a">左操作数数组。</param>
    /// <param name="b">右操作数数组。</param>
    /// <param name="output">输出数组。</param>
    /// <param name="count">元素个数。</param>
    inline void SimdLiteAddF32Avx2(const Float32* a, const Float32* b, Float32* output, SizeType count) noexcept
    {
        SizeType i = 0;
        for (; i + 8 <= count; i += 8)
        {
            _mm256_storeu_ps(output + i, _mm256_add_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
        }
        for (; i < count; ++i) { output[i] = a[i] + b[i]; }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 逐元素 float32 乘法内核（8 路）。</summary>
    /// <param name="a">左操作数数组。</param>
    /// <param name="b">右操作数数组。</param>
    /// <param name="output">输出数组。</param>
    /// <param name="count">元素个数。</param>
    inline void SimdLiteMulF32Avx2(const Float32* a, const Float32* b, Float32* output, SizeType count) noexcept
    {
        SizeType i = 0;
        for (; i + 8 <= count; i += 8)
        {
            _mm256_storeu_ps(output + i, _mm256_mul_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
        }
        for (; i < count; ++i) { output[i] = a[i] * b[i]; }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 float32 缩放内核（8 路）。</summary>
    /// <param name="input">输入数组。</param>
    /// <param name="factor">缩放系数。</param>
    /// <param name="output">输出数组。</param>
    /// <param name="count">元素个数。</param>
    inline void SimdLiteScaleF32Avx2(const Float32* input, Float32 factor, Float32* output, SizeType count) noexcept
    {
        SizeType i = 0;
        const __m256 scale = _mm256_set1_ps(factor);
        for (; i + 8 <= count; i += 8)
        {
            _mm256_storeu_ps(output + i, _mm256_mul_ps(_mm256_loadu_ps(input + i), scale));
        }
        for (; i < count; ++i) { output[i] = input[i] * factor; }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 AXPY：y = y + alpha * x（8 路）。</summary>
    /// <param name="x">输入数组。</param>
    /// <param name="alpha">乘数。</param>
    /// <param name="y">就地累加数组。</param>
    /// <param name="count">元素个数。</param>
    inline void SimdLiteAxpyF32Avx2(const Float32* x, Float32 alpha, Float32* y, SizeType count) noexcept
    {
        SizeType i = 0;
        const __m256 scale = _mm256_set1_ps(alpha);
        for (; i + 8 <= count; i += 8)
        {
            const __m256 product = _mm256_mul_ps(_mm256_loadu_ps(x + i), scale);
            _mm256_storeu_ps(y + i, _mm256_add_ps(_mm256_loadu_ps(y + i), product));
        }
        for (; i < count; ++i) { y[i] += alpha * x[i]; }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 float32 点积内核（8 路）。</summary>
    /// <param name="a">左操作数数组。</param>
    /// <param name="b">右操作数数组。</param>
    /// <param name="count">元素个数。</param>
    /// <returns>点积结果。</returns>
    inline Float32 SimdLiteDotF32Avx2(const Float32* a, const Float32* b, SizeType count) noexcept
    {
        SizeType i = 0;
        __m256 accumulator = _mm256_setzero_ps();
        for (; i + 8 <= count; i += 8)
        {
            accumulator = _mm256_add_ps(accumulator,
                _mm256_mul_ps(_mm256_loadu_ps(a + i), _mm256_loadu_ps(b + i)));
        }
        Float32 lanes[8];
        _mm256_storeu_ps(lanes, accumulator);
        Float32 total = ((lanes[0] + lanes[1]) + (lanes[2] + lanes[3])) +
                        ((lanes[4] + lanes[5]) + (lanes[6] + lanes[7]));
        for (; i < count; ++i) { total += a[i] * b[i]; }
        return total;
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 float32 求和内核（8 路）。</summary>
    /// <param name="values">输入数组。</param>
    /// <param name="count">元素个数。</param>
    /// <returns>元素总和。</returns>
    inline Float32 SimdLiteSumF32Avx2(const Float32* values, SizeType count) noexcept
    {
        SizeType i = 0;
        __m256 accumulator = _mm256_setzero_ps();
        for (; i + 8 <= count; i += 8)
        {
            accumulator = _mm256_add_ps(accumulator, _mm256_loadu_ps(values + i));
        }
        Float32 lanes[8];
        _mm256_storeu_ps(lanes, accumulator);
        Float32 total = ((lanes[0] + lanes[1]) + (lanes[2] + lanes[3])) +
                        ((lanes[4] + lanes[5]) + (lanes[6] + lanes[7]));
        for (; i < count; ++i) { total += values[i]; }
        return total;
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 float32 最小值内核（8 路）。</summary>
    /// <param name="values">输入数组。</param>
    /// <param name="count">元素个数。</param>
    /// <param name="fallback">空输入返回值。</param>
    /// <returns>最小值。</returns>
    inline Float32 SimdLiteMinF32Avx2(const Float32* values, SizeType count, Float32 fallback) noexcept
    {
        if (count < 8)
        {
            Float32 small = values[0];
            for (SizeType k = 1; k < count; ++k) { if (values[k] < small) { small = values[k]; } }
            return small;
        }
        __m256 accumulator = _mm256_loadu_ps(values);
        SizeType i = 8;
        for (; i + 8 <= count; i += 8)
        {
            accumulator = _mm256_min_ps(accumulator, _mm256_loadu_ps(values + i));
        }
        Float32 lanes[8];
        _mm256_storeu_ps(lanes, accumulator);
        Float32 result = lanes[0];
        for (int lane = 1; lane < 8; ++lane)
        {
            if (lanes[lane] < result) { result = lanes[lane]; }
        }
        for (; i < count; ++i)
        {
            if (values[i] < result) { result = values[i]; }
        }
        return result;
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 float32 最大值内核（8 路）。</summary>
    /// <param name="values">输入数组。</param>
    /// <param name="count">元素个数。</param>
    /// <param name="fallback">空输入返回值。</param>
    /// <returns>最大值。</returns>
    inline Float32 SimdLiteMaxF32Avx2(const Float32* values, SizeType count, Float32 fallback) noexcept
    {
        if (count < 8)
        {
            Float32 small = values[0];
            for (SizeType k = 1; k < count; ++k) { if (values[k] > small) { small = values[k]; } }
            return small;
        }
        __m256 accumulator = _mm256_loadu_ps(values);
        SizeType i = 8;
        for (; i + 8 <= count; i += 8)
        {
            accumulator = _mm256_max_ps(accumulator, _mm256_loadu_ps(values + i));
        }
        Float32 lanes[8];
        _mm256_storeu_ps(lanes, accumulator);
        Float32 result = lanes[0];
        for (int lane = 1; lane < 8; ++lane)
        {
            if (lanes[lane] > result) { result = lanes[lane]; }
        }
        for (; i < count; ++i)
        {
            if (values[i] > result) { result = values[i]; }
        }
        return result;
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 float32 逐元素开方内核（8 路）。</summary>
    /// <param name="input">输入数组。</param>
    /// <param name="output">输出数组。</param>
    /// <param name="count">元素个数。</param>
    inline void SimdLiteSqrtF32Avx2(const Float32* input, Float32* output, SizeType count) noexcept
    {
        SizeType i = 0;
        for (; i + 8 <= count; i += 8)
        {
            _mm256_storeu_ps(output + i, _mm256_sqrt_ps(_mm256_loadu_ps(input + i)));
        }
        for (; i < count; ++i)
        {
            output[i] = static_cast<Float32>(std::sqrt(static_cast<Float64>(input[i])));
        }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 float64 逐元素加法内核（4 路）。</summary>
    /// <param name="a">左操作数数组。</param>
    /// <param name="b">右操作数数组。</param>
    /// <param name="output">输出数组。</param>
    /// <param name="count">元素个数。</param>
    inline void SimdLiteAddF64Avx2(const Float64* a, const Float64* b, Float64* output, SizeType count) noexcept
    {
        SizeType i = 0;
        for (; i + 4 <= count; i += 4)
        {
            _mm256_storeu_pd(output + i, _mm256_add_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i)));
        }
        for (; i < count; ++i) { output[i] = a[i] + b[i]; }
    }

    ASL_AVX2_TARGET
    /// <summary>AVX2 float64 点积内核（4 路）。</summary>
    /// <param name="a">左操作数数组。</param>
    /// <param name="b">右操作数数组。</param>
    /// <param name="count">元素个数。</param>
    /// <returns>点积结果。</returns>
    inline Float64 SimdLiteDotF64Avx2(const Float64* a, const Float64* b, SizeType count) noexcept
    {
        SizeType i = 0;
        __m256d accumulator = _mm256_setzero_pd();
        for (; i + 4 <= count; i += 4)
        {
            accumulator = _mm256_add_pd(accumulator,
                _mm256_mul_pd(_mm256_loadu_pd(a + i), _mm256_loadu_pd(b + i)));
        }
        Float64 lanes[4];
        _mm256_storeu_pd(lanes, accumulator);
        Float64 total = (lanes[0] + lanes[1]) + (lanes[2] + lanes[3]);
        for (; i < count; ++i) { total += a[i] * b[i]; }
        return total;
    }
#endif

    /// <summary>轻量 SIMD 内核（SSE2 + 标量回退）。</summary>
    class SimdKernels final
    {
    public:
        /// <summary>构造 <c>SimdKernels</c>：按参数初始化实例。</summary>
        SimdKernels() = delete;

        /// <summary>当前编译单元是否启用 SSE2 内核。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#ifdef ASL_SIMD_HAS_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>逐元素加法：output = a + b。</summary>
        static void AddF32(const Float32* a, const Float32* b, Float32* output,
                           SizeType count) noexcept
        {
            if (a == nullptr || b == nullptr || output == nullptr || count == 0)
            {
                return;
            }
#if ASL_HAS_AVX2
            SimdLiteAddF32Avx2(a, b, output, count);
            return;
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                SimdLiteAddF32Avx2(a, b, output, count);
                return;
            }
#endif
            SizeType i = 0;
#ifdef ASL_SIMD_HAS_SSE2
            for (; i + 4 <= count; i += 4)
            {
                const __m128 va = _mm_loadu_ps(a + i);
                const __m128 vb = _mm_loadu_ps(b + i);
                _mm_storeu_ps(output + i, _mm_add_ps(va, vb));
            }
#endif
            for (; i < count; ++i)
            {
                output[i] = a[i] + b[i];
            }
        }

        /// <summary>逐元素乘法：output = a * b。</summary>
        static void MulF32(const Float32* a, const Float32* b, Float32* output,
                           SizeType count) noexcept
        {
            if (a == nullptr || b == nullptr || output == nullptr || count == 0)
            {
                return;
            }
#if ASL_HAS_AVX2
            SimdLiteMulF32Avx2(a, b, output, count);
            return;
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                SimdLiteMulF32Avx2(a, b, output, count);
                return;
            }
#endif
            SizeType i = 0;
#ifdef ASL_SIMD_HAS_SSE2
            for (; i + 4 <= count; i += 4)
            {
                const __m128 va = _mm_loadu_ps(a + i);
                const __m128 vb = _mm_loadu_ps(b + i);
                _mm_storeu_ps(output + i, _mm_mul_ps(va, vb));
            }
#endif
            for (; i < count; ++i)
            {
                output[i] = a[i] * b[i];
            }
        }

        /// <summary>逐元素缩放：output = input * factor。</summary>
        static void ScaleF32(const Float32* input, Float32 factor, Float32* output,
                             SizeType count) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0)
            {
                return;
            }
#if ASL_HAS_AVX2
            SimdLiteScaleF32Avx2(input, factor, output, count);
            return;
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                SimdLiteScaleF32Avx2(input, factor, output, count);
                return;
            }
#endif
            SizeType i = 0;
#ifdef ASL_SIMD_HAS_SSE2
            const __m128 vf = _mm_set1_ps(factor);
            for (; i + 4 <= count; i += 4)
            {
                _mm_storeu_ps(output + i, _mm_mul_ps(_mm_loadu_ps(input + i), vf));
            }
#endif
            for (; i < count; ++i)
            {
                output[i] = input[i] * factor;
            }
        }

        /// <summary>AXPY：y = y + alpha * x。</summary>
        static void AxpyF32(const Float32* x, Float32 alpha, Float32* y,
                           SizeType count) noexcept
        {
            if (x == nullptr || y == nullptr || count == 0)
            {
                return;
            }
#if ASL_HAS_AVX2
            SimdLiteAxpyF32Avx2(x, alpha, y, count);
            return;
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                SimdLiteAxpyF32Avx2(x, alpha, y, count);
                return;
            }
#endif
            SizeType i = 0;
#ifdef ASL_SIMD_HAS_SSE2
            const __m128 va = _mm_set1_ps(alpha);
            for (; i + 4 <= count; i += 4)
            {
                const __m128 product = _mm_mul_ps(_mm_loadu_ps(x + i), va);
                _mm_storeu_ps(y + i, _mm_add_ps(_mm_loadu_ps(y + i), product));
            }
#endif
            for (; i < count; ++i)
            {
                y[i] += alpha * x[i];
            }
        }

        /// <summary>float32 点积。</summary>
        [[nodiscard]] static Float32 DotF32(const Float32* a, const Float32* b,
                                            SizeType count) noexcept
        {
            if (a == nullptr || b == nullptr || count == 0)
            {
                return 0.0f;
            }
            SizeType i = 0;
            Float32 total = 0.0f;
#if ASL_HAS_AVX2
            return SimdLiteDotF32Avx2(a, b, count);
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return SimdLiteDotF32Avx2(a, b, count);
            }
#endif
#ifdef ASL_SIMD_HAS_SSE2
            __m128 accumulator = _mm_setzero_ps();
            for (; i + 4 <= count; i += 4)
            {
                accumulator = _mm_add_ps(accumulator,
                    _mm_mul_ps(_mm_loadu_ps(a + i), _mm_loadu_ps(b + i)));
            }
            Float32 lanes[4];
            _mm_storeu_ps(lanes, accumulator);
            total = (lanes[0] + lanes[1]) + (lanes[2] + lanes[3]);
#endif
            for (; i < count; ++i)
            {
                total += a[i] * b[i];
            }
            return total;
        }

        /// <summary>float32 求和。</summary>
        [[nodiscard]] static Float32 SumF32(const Float32* values, SizeType count) noexcept
        {
            if (values == nullptr || count == 0)
            {
                return 0.0f;
            }
            SizeType i = 0;
            Float32 total = 0.0f;
#if ASL_HAS_AVX2
            return SimdLiteSumF32Avx2(values, count);
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return SimdLiteSumF32Avx2(values, count);
            }
#endif
#ifdef ASL_SIMD_HAS_SSE2
            __m128 accumulator = _mm_setzero_ps();
            for (; i + 4 <= count; i += 4)
            {
                accumulator = _mm_add_ps(accumulator, _mm_loadu_ps(values + i));
            }
            Float32 lanes[4];
            _mm_storeu_ps(lanes, accumulator);
            total = (lanes[0] + lanes[1]) + (lanes[2] + lanes[3]);
#endif
            for (; i < count; ++i)
            {
                total += values[i];
            }
            return total;
        }

        /// <summary>float32 最小值；空输入返回 fallback。</summary>
        [[nodiscard]] static Float32 MinF32(const Float32* values, SizeType count,
                                            Float32 fallback) noexcept
        {
            if (values == nullptr || count == 0)
            {
                return fallback;
            }
            SizeType i = 0;
            Float32 result = values[0];
#if ASL_HAS_AVX2
            return SimdLiteMinF32Avx2(values, count, fallback);
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return SimdLiteMinF32Avx2(values, count, fallback);
            }
#endif
#ifdef ASL_SIMD_HAS_SSE2
            if (count >= 4)
            {
                __m128 accumulator = _mm_loadu_ps(values);
                i = 4;
                for (; i + 4 <= count; i += 4)
                {
                    accumulator = _mm_min_ps(accumulator, _mm_loadu_ps(values + i));
                }
                Float32 lanes[4];
                _mm_storeu_ps(lanes, accumulator);
                result = lanes[0];
                for (int lane = 1; lane < 4; ++lane)
                {
                    if (lanes[lane] < result) { result = lanes[lane]; }
                }
            }
#endif
            for (; i < count; ++i)
            {
                if (values[i] < result) { result = values[i]; }
            }
            return result;
        }

        /// <summary>float32 最大值；空输入返回 fallback。</summary>
        [[nodiscard]] static Float32 MaxF32(const Float32* values, SizeType count,
                                            Float32 fallback) noexcept
        {
            if (values == nullptr || count == 0)
            {
                return fallback;
            }
            SizeType i = 0;
            Float32 result = values[0];
#if ASL_HAS_AVX2
            return SimdLiteMaxF32Avx2(values, count, fallback);
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return SimdLiteMaxF32Avx2(values, count, fallback);
            }
#endif
#ifdef ASL_SIMD_HAS_SSE2
            if (count >= 4)
            {
                __m128 accumulator = _mm_loadu_ps(values);
                i = 4;
                for (; i + 4 <= count; i += 4)
                {
                    accumulator = _mm_max_ps(accumulator, _mm_loadu_ps(values + i));
                }
                Float32 lanes[4];
                _mm_storeu_ps(lanes, accumulator);
                result = lanes[0];
                for (int lane = 1; lane < 4; ++lane)
                {
                    if (lanes[lane] > result) { result = lanes[lane]; }
                }
            }
#endif
            for (; i < count; ++i)
            {
                if (values[i] > result) { result = values[i]; }
            }
            return result;
        }

        /// <summary>float32 逐元素开方：output = sqrt(input)。</summary>
        static void SqrtF32(const Float32* input, Float32* output, SizeType count) noexcept
        {
            if (input == nullptr || output == nullptr || count == 0)
            {
                return;
            }
#if ASL_HAS_AVX2
            SimdLiteSqrtF32Avx2(input, output, count);
            return;
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                SimdLiteSqrtF32Avx2(input, output, count);
                return;
            }
#endif
            SizeType i = 0;
#ifdef ASL_SIMD_HAS_SSE2
            for (; i + 4 <= count; i += 4)
            {
                _mm_storeu_ps(output + i, _mm_sqrt_ps(_mm_loadu_ps(input + i)));
            }
#endif
            for (; i < count; ++i)
            {
                output[i] = static_cast<Float32>(std::sqrt(static_cast<Float64>(input[i])));
            }
        }

        /// <summary>逐元素加法：output = a + b（float64）。</summary>
        static void AddF64(const Float64* a, const Float64* b, Float64* output,
                           SizeType count) noexcept
        {
            if (a == nullptr || b == nullptr || output == nullptr || count == 0)
            {
                return;
            }
#if ASL_HAS_AVX2
            SimdLiteAddF64Avx2(a, b, output, count);
            return;
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 4 && ::ASL::Detail::RuntimeHasAvx2())
            {
                SimdLiteAddF64Avx2(a, b, output, count);
                return;
            }
#endif
            SizeType i = 0;
#ifdef ASL_SIMD_HAS_SSE2
            for (; i + 2 <= count; i += 2)
            {
                const __m128d va = _mm_loadu_pd(a + i);
                const __m128d vb = _mm_loadu_pd(b + i);
                _mm_storeu_pd(output + i, _mm_add_pd(va, vb));
            }
#endif
            for (; i < count; ++i)
            {
                output[i] = a[i] + b[i];
            }
        }

        /// <summary>float64 点积。</summary>
        [[nodiscard]] static Float64 DotF64(const Float64* a, const Float64* b,
                                            SizeType count) noexcept
        {
            if (a == nullptr || b == nullptr || count == 0)
            {
                return 0.0;
            }
            SizeType i = 0;
            Float64 total = 0.0;
#if ASL_HAS_AVX2
            return SimdLiteDotF64Avx2(a, b, count);
#elif ASL_HAS_RUNTIME_AVX2
            if (count >= 4 && ::ASL::Detail::RuntimeHasAvx2())
            {
                return SimdLiteDotF64Avx2(a, b, count);
            }
#endif
#ifdef ASL_SIMD_HAS_SSE2
            __m128d accumulator = _mm_setzero_pd();
            for (; i + 2 <= count; i += 2)
            {
                accumulator = _mm_add_pd(accumulator,
                    _mm_mul_pd(_mm_loadu_pd(a + i), _mm_loadu_pd(b + i)));
            }
            Float64 lanes[2];
            _mm_storeu_pd(lanes, accumulator);
            total = lanes[0] + lanes[1];
#endif
            for (; i < count; ++i)
            {
                total += a[i] * b[i];
            }
            return total;
        }
    };
}  // namespace ASL::Numerics
