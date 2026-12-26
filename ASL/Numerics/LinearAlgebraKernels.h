#pragma once

// ============================================================================
//  ASL/Numerics/LinearAlgebraKernels.h
//  线性代数内核：Matrix / MatrixMultiply / Transpose / VectorDistance / Sparse / BitPack / Quantize / Interpolation
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  这些内核原先各占一个头文件，但共享同一组前提：行优先稠密/稀疏矩阵、指针 + 步长接口、无分配、SSE2 可选加速。
//  矩阵乘、转置、距离、量化与位打包共享同一套分块与尾块处理，合并后 SSE2 探测与块尺寸规则只写一次。
//  原文件名保留为转发头，既有 include 与测试无需改动。
//
//  各内核的用途与约定见下方分节注释（保留自原文件）。
// ============================================================================

#include "../Core/Types.h"

#include <cstring>
#include <cmath>
#include <vector>

#if defined(__SSE2__) || defined(_M_X64) || (defined(_M_IX86_FP) && _M_IX86_FP >= 2)
#define ASL_MATMUL_SSE2 1
#define ASL_TRANSPOSE_SSE2 1
#define ASL_VECDIST_SSE2 1
#define ASL_QUANTIZE_SSE2 1
#define ASL_INTERP_SSE2 1
#include <emmintrin.h>
#else
#define ASL_MATMUL_SSE2 0
#define ASL_TRANSPOSE_SSE2 0
#define ASL_VECDIST_SSE2 0
#define ASL_QUANTIZE_SSE2 0
#define ASL_INTERP_SSE2 0
#endif

namespace ASL::Numerics
{
    // ========================================================================
    //  //  ASL/Numerics/MatrixKernels.h
    //  //  稠密矩阵乘法内核：朴素 / 缓存分块 / SIMD 外积 + 转置
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  图形变换、机器学习预处理、数值模拟都依赖 SGEMM 形态的矩阵乘法。标准库
    //  //  没有矩阵内核，而手写「i-j-k 三重循环」在 n 稍大时会被缓存与标量乘法拖慢。
    //  //  本文件给出三个可对拍的实现：
    //  //    * NaiveMultiply：i-k-j 顺序，已避免最差的 i-j-k 访存；
    //  //    * BlockedMultiply：i/k/j 三方向分块，提升 L1/L2 命中；
    //  //    * SimdMultiply：按 k 广播 A 的元素、沿 j 方向用 AVX2/SSE2 累加 C 行；
    //  //  F64 版本提供 AVX2/SSE2 双通道实现。全部行优先、无隐藏分配（输出由调用方提供）。
    //  //
    //  //  语义约定
    //  //  --------------------------------------------------------------------------
    //  //  * A 为 m×k，B 为 k×n，C 为 m×n，均行优先；
    //  //  * C 必须与 A/B 不重叠；函数会先清零 C 再累加，因此 C 初值无关；
    //  //  * 任一维为 0 或指针为空时直接返回（不写输出）；
    //  //  * 浮点累加顺序因实现而异，跨实现比较需按相对误差判断。
    //  //
    //  //  复杂度
    //  //  --------------------------------------------------------------------------
    //  //  时间 O(m·n·k)，额外空间 O(1)；AVX2 在 j 方向 8 路（F32）/4 路（F64），
    //  //  SSE2 在 j 方向 4 路（F32）/2 路（F64），剩余元素走标量尾部。
    // ========================================================================


    /// <summary>稠密矩阵乘法内核。</summary>
    class MatrixKernels final
    {
    public:
        /// <summary>构造 <c>MatrixKernels</c>：按参数初始化实例。</summary>
        MatrixKernels() = delete;

        /// <summary>当前编译单元是否启用 SSE2 内核。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_MATMUL_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>朴素 i-k-j 矩阵乘法。</summary>
        static void NaiveMultiply(const Float32* a, const Float32* b, Float32* output,
                                  SizeType m, SizeType n, SizeType k) noexcept
        {
            if (!Prepare(a, b, output, m, n, k))
            {
                return;
            }
            for (SizeType i = 0; i < m; ++i)
            {
                Float32* resultRow = output + i * n;
                for (SizeType inner = 0; inner < k; ++inner)
                {
                    const Float32 scale = a[i * k + inner];
                    const Float32* bRow = b + inner * n;
                    for (SizeType j = 0; j < n; ++j)
                    {
                        resultRow[j] += scale * bRow[j];
                    }
                }
            }
        }

        /// <summary>缓存分块矩阵乘法（32×32×128 块）。</summary>
        static void BlockedMultiply(const Float32* a, const Float32* b, Float32* output,
                                    SizeType m, SizeType n, SizeType k) noexcept
        {
            if (!Prepare(a, b, output, m, n, k))
            {
                return;
            }
            constexpr SizeType BlockI = 32;
            constexpr SizeType BlockJ = 64;
            constexpr SizeType BlockK = 128;
            for (SizeType ii = 0; ii < m; ii += BlockI)
            {
                const SizeType iEnd = (ii + BlockI < m) ? ii + BlockI : m;
                for (SizeType kk = 0; kk < k; kk += BlockK)
                {
                    const SizeType kEnd = (kk + BlockK < k) ? kk + BlockK : k;
                    for (SizeType jj = 0; jj < n; jj += BlockJ)
                    {
                        const SizeType jEnd = (jj + BlockJ < n) ? jj + BlockJ : n;
                        for (SizeType i = ii; i < iEnd; ++i)
                        {
                            Float32* resultRow = output + i * n;
                            for (SizeType inner = kk; inner < kEnd; ++inner)
                            {
                                const Float32 scale = a[i * k + inner];
                                const Float32* bRow = b + inner * n;
                                for (SizeType j = jj; j < jEnd; ++j)
                                {
                                    resultRow[j] += scale * bRow[j];
                                }
                            }
                        }
                    }
                }
            }
        }

        /// <summary>AVX2/SSE2 外积矩阵乘法（F32）。</summary>
        static void SimdMultiply(const Float32* a, const Float32* b, Float32* output,
                                 SizeType m, SizeType n, SizeType k) noexcept
        {
            if (!Prepare(a, b, output, m, n, k))
            {
                return;
            }
#if ASL_HAS_RUNTIME_AVX2
            if (n >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET
                {
                    for (SizeType i = 0; i < m; ++i)
                    {
                        Float32* resultRow = output + i * n;
                        for (SizeType inner = 0; inner < k; ++inner)
                        {
                            const Float32 scale = a[i * k + inner];
                            const Float32* bRow = b + inner * n;
                            SizeType j = 0;
                            const __m256 vectorScale = _mm256_set1_ps(scale);
                            for (; j + 8 <= n; j += 8)
                            {
                                const __m256 product = _mm256_mul_ps(vectorScale, _mm256_loadu_ps(bRow + j));
                                _mm256_storeu_ps(resultRow + j,
                                    _mm256_add_ps(_mm256_loadu_ps(resultRow + j), product));
                            }
                            for (; j < n; ++j) { resultRow[j] += scale * bRow[j]; }
                        }
                    }
                };
                avx2Impl();
                return;
            }
#endif
            for (SizeType i = 0; i < m; ++i)
            {
                Float32* resultRow = output + i * n;
                for (SizeType inner = 0; inner < k; ++inner)
                {
                    const Float32 scale = a[i * k + inner];
                    const Float32* bRow = b + inner * n;
                    SizeType j = 0;
#if ASL_HAS_AVX2
                    const __m256 vectorScale256 = _mm256_set1_ps(scale);
                    for (; j + 8 <= n; j += 8)
                    {
                        const __m256 product = _mm256_mul_ps(vectorScale256, _mm256_loadu_ps(bRow + j));
                        _mm256_storeu_ps(resultRow + j,
                            _mm256_add_ps(_mm256_loadu_ps(resultRow + j), product));
                    }
#endif
#if ASL_MATMUL_SSE2
                    const __m128 vectorScale = _mm_set1_ps(scale);
                    for (; j + 4 <= n; j += 4)
                    {
                        const __m128 product = _mm_mul_ps(vectorScale, _mm_loadu_ps(bRow + j));
                        _mm_storeu_ps(resultRow + j,
                                      _mm_add_ps(_mm_loadu_ps(resultRow + j), product));
                    }
#endif
                    for (; j < n; ++j)
                    {
                        resultRow[j] += scale * bRow[j];
                    }
                }
            }
        }

        /// <summary>AVX2/SSE2 外积矩阵乘法（F64）。</summary>
        static void SimdMultiplyF64(const Float64* a, const Float64* b, Float64* output,
                                    SizeType m, SizeType n, SizeType k) noexcept
        {
            if (a == nullptr || b == nullptr || output == nullptr
                || m == 0 || n == 0 || k == 0)
            {
                return;
            }
            std::memset(output, 0, sizeof(Float64) * m * n);
#if ASL_HAS_RUNTIME_AVX2
            if (n >= 4 && ::ASL::Detail::RuntimeHasAvx2())
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET
                {
                    for (SizeType i = 0; i < m; ++i)
                    {
                        Float64* resultRow = output + i * n;
                        for (SizeType inner = 0; inner < k; ++inner)
                        {
                            const Float64 scale = a[i * k + inner];
                            const Float64* bRow = b + inner * n;
                            SizeType j = 0;
                            const __m256d vectorScale = _mm256_set1_pd(scale);
                            for (; j + 4 <= n; j += 4)
                            {
                                const __m256d product = _mm256_mul_pd(vectorScale, _mm256_loadu_pd(bRow + j));
                                _mm256_storeu_pd(resultRow + j,
                                    _mm256_add_pd(_mm256_loadu_pd(resultRow + j), product));
                            }
                            for (; j < n; ++j) { resultRow[j] += scale * bRow[j]; }
                        }
                    }
                };
                avx2Impl();
                return;
            }
#endif
            for (SizeType i = 0; i < m; ++i)
            {
                Float64* resultRow = output + i * n;
                for (SizeType inner = 0; inner < k; ++inner)
                {
                    const Float64 scale = a[i * k + inner];
                    const Float64* bRow = b + inner * n;
                    SizeType j = 0;
#if ASL_HAS_AVX2
                    const __m256d vectorScale256 = _mm256_set1_pd(scale);
                    for (; j + 4 <= n; j += 4)
                    {
                        const __m256d product = _mm256_mul_pd(vectorScale256, _mm256_loadu_pd(bRow + j));
                        _mm256_storeu_pd(resultRow + j,
                            _mm256_add_pd(_mm256_loadu_pd(resultRow + j), product));
                    }
#endif
#if ASL_MATMUL_SSE2
                    const __m128d vectorScale = _mm_set1_pd(scale);
                    for (; j + 2 <= n; j += 2)
                    {
                        const __m128d product = _mm_mul_pd(vectorScale, _mm_loadu_pd(bRow + j));
                        _mm_storeu_pd(resultRow + j,
                                      _mm_add_pd(_mm_loadu_pd(resultRow + j), product));
                    }
#endif
                    for (; j < n; ++j)
                    {
                        resultRow[j] += scale * bRow[j];
                    }
                }
            }
        }

        /// <summary>矩阵转置。</summary>
        static void Transpose(const Float32* input, SizeType rows, SizeType cols,
                              Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || rows == 0 || cols == 0)
            {
                return;
            }
            for (SizeType r = 0; r < rows; ++r)
            {
                for (SizeType c = 0; c < cols; ++c)
                {
                    output[c * rows + r] = input[r * cols + c];
                }
            }
        }

    private:
        /// <summary>公共前置：校验并清零输出。</summary>
        [[nodiscard]] static bool Prepare(const Float32* a, const Float32* b, Float32* output,
                                          SizeType m, SizeType n, SizeType k) noexcept
        {
            if (a == nullptr || b == nullptr || output == nullptr
                || m == 0 || n == 0 || k == 0)
            {
                return false;
            }
            std::memset(output, 0, sizeof(Float32) * m * n);
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/MatrixMultiplyKernels.h
    //  //  稠密矩阵乘内核：朴素三循环 / 分块 / SSE2 axpy
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  MatrixKernels 已有小矩阵代数运算，但缺少"大矩阵乘"的缓存友好与 SIMD 版本。
    //  //  朴素写法每次乘加都要重新扫一遍 B 的整行；axpy 形式把「一行 C += 标量 × 一行 B」
    //  //  变成 SSE2 一次 4 个 float 的乘加，分块则让 B 的同一批行在缓存里被反复使用。
    //  //
    //  //  规则
    //  //  * 行主序，C = A(m×k) × B(k×n)，输出覆盖 C 的前 m*n 项；
    //  //  * MultiplyAxpy 用 SSE2 广播 a[i][p] 后按 4 列推进 C 的第 i 行；
    //  //  * MultiplyTiled 按 tile 划分 i/j，k 维保持连续访问；内层 j 也走 SSE2；
    //  //  * 三种实现结果一致（浮点累加顺序不同，按误差比较）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  任一指针为空、尺寸为 0 时不写输出；n 不是 4 的倍数时尾部走标量。
    // ========================================================================


    /// <summary>稠密矩阵乘内核。</summary>
    class MatrixMultiplyKernels final
    {
    public:
        /// <summary>构造 <c>MatrixMultiplyKernels</c>：按参数初始化实例。</summary>
        MatrixMultiplyKernels() = delete;

        /// <summary>当前编译单元是否启用 SSE2 axpy。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_MATMUL_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>朴素三循环。</summary>
        static void MultiplyNaive(const Float32* a, const Float32* b, Float32* c,
                                   SizeType m, SizeType k, SizeType n) noexcept
        {
            if (a == nullptr || b == nullptr || c == nullptr) { return; }
            for (SizeType i = 0; i < m; ++i)
            {
                for (SizeType j = 0; j < n; ++j)
                {
                    Float32 sum = 0.0f;
                    for (SizeType p = 0; p < k; ++p)
                    {
                        sum += a[i * k + p] * b[p * n + j];
                    }
                    c[i * n + j] = sum;
                }
            }
        }

        /// <summary>AVX2/SSE2 axpy 形式：一行 C += 标量 × 一行 B。</summary>
        static void MultiplyAxpy(const Float32* a, const Float32* b, Float32* c,
                                  SizeType m, SizeType k, SizeType n) noexcept
        {
            if (a == nullptr || b == nullptr || c == nullptr) { return; }
#if ASL_HAS_RUNTIME_AVX2
            if (n >= 8 && ::ASL::Detail::RuntimeHasAvx2())
            {
                auto avx2Impl = [&]() ASL_AVX2_TARGET
                {
                    for (SizeType i = 0; i < m; ++i)
                    {
                        Float32* row = c + i * n;
                        for (SizeType j = 0; j < n; ++j) { row[j] = 0.0f; }
                        for (SizeType p = 0; p < k; ++p)
                        {
                            const Float32 factor = a[i * k + p];
                            const Float32* source = b + p * n;
                            SizeType j = 0;
                            const __m256 scale = _mm256_set1_ps(factor);
                            for (; j + 8 <= n; j += 8)
                            {
                                const __m256 target = _mm256_loadu_ps(row + j);
                                const __m256 source8 = _mm256_loadu_ps(source + j);
                                _mm256_storeu_ps(row + j,
                                    _mm256_add_ps(target, _mm256_mul_ps(source8, scale)));
                            }
                            for (; j < n; ++j) { row[j] += source[j] * factor; }
                        }
                    }
                };
                avx2Impl();
                return;
            }
#endif
            for (SizeType i = 0; i < m; ++i)
            {
                Float32* row = c + i * n;
                for (SizeType j = 0; j < n; ++j) { row[j] = 0.0f; }
                for (SizeType p = 0; p < k; ++p)
                {
                    const Float32 factor = a[i * k + p];
                    const Float32* source = b + p * n;
                    SizeType j = 0;
#if ASL_HAS_AVX2
                    const __m256 scale256 = _mm256_set1_ps(factor);
                    for (; j + 8 <= n; j += 8)
                    {
                        const __m256 target = _mm256_loadu_ps(row + j);
                        const __m256 source8 = _mm256_loadu_ps(source + j);
                        _mm256_storeu_ps(row + j,
                            _mm256_add_ps(target, _mm256_mul_ps(source8, scale256)));
                    }
#endif
#if ASL_MATMUL_SSE2
                    const __m128 scale = _mm_set1_ps(factor);
                    for (; j + 4 <= n; j += 4)
                    {
                        const __m128 target = _mm_loadu_ps(row + j);
                        const __m128 source4 = _mm_loadu_ps(source + j);
                        _mm_storeu_ps(row + j,
                            _mm_add_ps(target, _mm_mul_ps(source4, scale)));
                    }
#endif
                    for (; j < n; ++j) { row[j] += source[j] * factor; }
                }
            }
        }

        /// <summary>分块形式：按 tile 划分 i/j，提高 B 行复用。</summary>
        static void MultiplyTiled(const Float32* a, const Float32* b, Float32* c,
                                   SizeType m, SizeType k, SizeType n,
                                   SizeType tile = 32) noexcept
        {
            if (a == nullptr || b == nullptr || c == nullptr) { return; }
            const SizeType block = (tile == 0) ? 32 : tile;
            for (SizeType i = 0; i < m; ++i)
            {
                for (SizeType j = 0; j < n; ++j) { c[i * n + j] = 0.0f; }
            }
            for (SizeType ii = 0; ii < m; ii += block)
            {
                const SizeType iEnd = (ii + block < m) ? (ii + block) : m;
                for (SizeType jj = 0; jj < n; jj += block)
                {
                    const SizeType jEnd = (jj + block < n) ? (jj + block) : n;
                    for (SizeType p = 0; p < k; ++p)
                    {
                        const Float32* source = b + p * n;
                        for (SizeType i = ii; i < iEnd; ++i)
                        {
                            const Float32 factor = a[i * k + p];
                            Float32* row = c + i * n;
                            SizeType j = jj;
#if ASL_HAS_AVX2
                            const __m256 scale256 = _mm256_set1_ps(factor);
                            for (; j + 8 <= jEnd; j += 8)
                            {
                                const __m256 target = _mm256_loadu_ps(row + j);
                                const __m256 source8 = _mm256_loadu_ps(source + j);
                                _mm256_storeu_ps(row + j,
                                    _mm256_add_ps(target, _mm256_mul_ps(source8, scale256)));
                            }
#endif
#if ASL_MATMUL_SSE2
                            const __m128 scale = _mm_set1_ps(factor);
                            for (; j + 4 <= jEnd; j += 4)
                            {
                                const __m128 target = _mm_loadu_ps(row + j);
                                const __m128 source4 = _mm_loadu_ps(source + j);
                                _mm_storeu_ps(row + j,
                                    _mm_add_ps(target, _mm_mul_ps(source4, scale)));
                            }
#endif
                            for (; j < jEnd; ++j)
                            {
                                row[j] += source[j] * factor;
                            }
                        }
                    }
                }
            }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/TransposeKernels.h
    //  //  稠密矩阵转置：朴素 / 缓存分块 / SSE2 4×4 / 分块 + SSE2
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  行优先矩阵转置的朴素实现按列写输出，每一步都跨 rows 个元素，缓存命中率极差。
    //  //  分块把读写都限制在块内，SSE2 一次处理 4×4 子块，两者叠加能同时降低缓存
    //  //  缺失与指令数。矩阵乘、图像旋转、FFT 重排都会用到这条内核。
    //  //
    //  //  约定
    //  //  --------------------------------------------------------------------------
    //  //  * 输入 rows × cols 行优先，输出 cols × rows 行优先；
    //  //  * 输出不能与输入重叠；
    //  //  * 块尺寸为 0 时按 1 处理；
    //  //  * SSE2 不可用时 Simd 版本自动退回标量。
    // ========================================================================


    /// <summary>矩阵转置内核。</summary>
    class TransposeKernels final
    {
    private:
        /// <summary>4×4 子块（块内转置后写回）。</summary>
        static void Block4x4(const Float32* input, SizeType rows, SizeType cols,
                             SizeType row, SizeType column, Float32* output) noexcept
        {
#if ASL_TRANSPOSE_SSE2
            const __m128 row0 = _mm_loadu_ps(input + row * cols + column);
            const __m128 row1 = _mm_loadu_ps(input + (row + 1) * cols + column);
            const __m128 row2 = _mm_loadu_ps(input + (row + 2) * cols + column);
            const __m128 row3 = _mm_loadu_ps(input + (row + 3) * cols + column);
            const __m128 t0 = _mm_unpacklo_ps(row0, row1);
            const __m128 t1 = _mm_unpackhi_ps(row0, row1);
            const __m128 t2 = _mm_unpacklo_ps(row2, row3);
            const __m128 t3 = _mm_unpackhi_ps(row2, row3);
            const __m128 o0 = _mm_movelh_ps(t0, t2);
            const __m128 o1 = _mm_movehl_ps(t2, t0);
            const __m128 o2 = _mm_movelh_ps(t1, t3);
            const __m128 o3 = _mm_movehl_ps(t3, t1);
            _mm_storeu_ps(output + (column + 0) * rows + row, o0);
            _mm_storeu_ps(output + (column + 1) * rows + row, o1);
            _mm_storeu_ps(output + (column + 2) * rows + row, o2);
            _mm_storeu_ps(output + (column + 3) * rows + row, o3);
#else
            for (SizeType i = 0; i < 4; ++i)
            {
                for (SizeType j = 0; j < 4; ++j)
                {
                    output[(column + j) * rows + (row + i)] =
                        input[(row + i) * cols + (column + j)];
                }
            }
#endif
        }

    public:
        /// <summary>构造 <c>TransposeKernels</c>：按参数初始化实例。</summary>
        TransposeKernels() = delete;

        /// <summary>SSE2 是否可用。</summary>
        [[nodiscard]] static bool SimdAvailable() noexcept
        {
#if ASL_TRANSPOSE_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>朴素转置。</summary>
        static void Scalar(const Float32* input, SizeType rows, SizeType cols,
                           Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || rows == 0 || cols == 0)
            {
                return;
            }
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < cols; ++column)
                {
                    output[column * rows + row] = input[row * cols + column];
                }
            }
        }

        /// <summary>缓存分块转置。</summary>
        static void Blocked(const Float32* input, SizeType rows, SizeType cols,
                            Float32* output, SizeType block = 32) noexcept
        {
            if (input == nullptr || output == nullptr || rows == 0 || cols == 0)
            {
                return;
            }
            if (block == 0) { block = 1; }
            for (SizeType rowBegin = 0; rowBegin < rows; rowBegin += block)
            {
                const SizeType rowEnd = (rowBegin + block < rows) ? rowBegin + block : rows;
                for (SizeType columnBegin = 0; columnBegin < cols; columnBegin += block)
                {
                    const SizeType columnEnd = (columnBegin + block < cols)
                        ? columnBegin + block
                        : cols;
                    for (SizeType row = rowBegin; row < rowEnd; ++row)
                    {
                        for (SizeType column = columnBegin; column < columnEnd; ++column)
                        {
                            output[column * rows + row] = input[row * cols + column];
                        }
                    }
                }
            }
        }

        /// <summary>SSE2 4×4 转置（边缘标量）。</summary>
        static void Simd(const Float32* input, SizeType rows, SizeType cols,
                         Float32* output) noexcept
        {
            if (input == nullptr || output == nullptr || rows == 0 || cols == 0)
            {
                return;
            }
            const SizeType rowBlocks = rows - rows % 4;
            const SizeType columnBlocks = cols - cols % 4;
            for (SizeType row = 0; row < rowBlocks; row += 4)
            {
                for (SizeType column = 0; column < columnBlocks; column += 4)
                {
                    Block4x4(input, rows, cols, row, column, output);
                }
                for (SizeType column = columnBlocks; column < cols; ++column)
                {
                    for (SizeType i = 0; i < 4; ++i)
                    {
                        output[column * rows + (row + i)] = input[(row + i) * cols + column];
                    }
                }
            }
            for (SizeType row = rowBlocks; row < rows; ++row)
            {
                for (SizeType column = 0; column < cols; ++column)
                {
                    output[column * rows + row] = input[row * cols + column];
                }
            }
        }

        /// <summary>分块 + SSE2 转置。</summary>
        static void BlockedSimd(const Float32* input, SizeType rows, SizeType cols,
                                Float32* output, SizeType block = 32) noexcept
        {
            if (input == nullptr || output == nullptr || rows == 0 || cols == 0)
            {
                return;
            }
            if (block == 0) { block = 1; }
            for (SizeType rowBegin = 0; rowBegin < rows; rowBegin += block)
            {
                const SizeType rowEnd = (rowBegin + block < rows) ? rowBegin + block : rows;
                for (SizeType columnBegin = 0; columnBegin < cols; columnBegin += block)
                {
                    const SizeType columnEnd = (columnBegin + block < cols)
                        ? columnBegin + block
                        : cols;
                    SizeType row = rowBegin;
                    for (; row + 4 <= rowEnd; row += 4)
                    {
                        SizeType column = columnBegin;
                        for (; column + 4 <= columnEnd; column += 4)
                        {
                            Block4x4(input, rows, cols, row, column, output);
                        }
                        for (; column < columnEnd; ++column)
                        {
                            for (SizeType i = 0; i < 4; ++i)
                            {
                                output[column * rows + (row + i)] =
                                    input[(row + i) * cols + column];
                            }
                        }
                    }
                    for (; row < rowEnd; ++row)
                    {
                        for (SizeType column = columnBegin; column < columnEnd; ++column)
                        {
                            output[column * rows + row] = input[row * cols + column];
                        }
                    }
                }
            }
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/VectorDistanceKernels.h
    //  //  向量距离内核：点积 / 平方 L2 / L1 / 余弦相似度 / 最近邻（SSE2）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  近邻搜索、聚类、检索都压在这几个距离上。它们本身很短（几十到上千维），
    //  //  标量写法是简单的循环，但批量调用时这就是热点：用 SSE2 一次处理 4 个
    //  //  float，并把「点积」和「平方 L2」都做成单遍累加，可以把常数因子砍掉。
    //  //
    //  //  规则
    //  //  * Dot / SquaredL2 / L1 对 dims 逐元素累加，尾部标量补齐；
    //  //  * CosineSimilarity = dot / (|a| * |b|)，任一向量范数为 0 时返回 0；
    //  //  * NearestNeighbor 返回平方 L2 最小的行下标（并列取靠前者）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空或 dims 为 0 时各度量返回 0；rows 为 0 时最近邻返回 InvalidIndex。
    // ========================================================================


    /// <summary>向量距离内核。</summary>
    class VectorDistanceKernels final
    {
    public:
        /// <summary>最近邻失败返回值。</summary>
        static constexpr SizeType InvalidIndex = static_cast<SizeType>(-1);

        /// <summary>构造 <c>VectorDistanceKernels</c>：按参数初始化实例。</summary>
        VectorDistanceKernels() = delete;

        /// <summary>当前编译单元是否启用 SSE2。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_VECDIST_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>点积。</summary>
        [[nodiscard]] static Float32 Dot(const Float32* a, const Float32* b,
                                          SizeType dims) noexcept
        {
            if (a == nullptr || b == nullptr || dims == 0) { return 0.0f; }
            Float32 total = 0.0f;
            SizeType i = 0;
#if ASL_VECDIST_SSE2
            __m128 accumulator = _mm_setzero_ps();
            for (; i + 4 <= dims; i += 4)
            {
                accumulator = _mm_add_ps(accumulator,
                    _mm_mul_ps(_mm_loadu_ps(a + i), _mm_loadu_ps(b + i)));
            }
            alignas(16) Float32 lanes[4]{};
            _mm_store_ps(lanes, accumulator);
            total = lanes[0] + lanes[1] + lanes[2] + lanes[3];
#endif
            for (; i < dims; ++i) { total += a[i] * b[i]; }
            return total;
        }

        /// <summary>平方欧氏距离。</summary>
        [[nodiscard]] static Float32 SquaredL2(const Float32* a, const Float32* b,
                                                SizeType dims) noexcept
        {
            if (a == nullptr || b == nullptr || dims == 0) { return 0.0f; }
            Float32 total = 0.0f;
            SizeType i = 0;
#if ASL_VECDIST_SSE2
            __m128 accumulator = _mm_setzero_ps();
            for (; i + 4 <= dims; i += 4)
            {
                const __m128 delta = _mm_sub_ps(_mm_loadu_ps(a + i), _mm_loadu_ps(b + i));
                accumulator = _mm_add_ps(accumulator, _mm_mul_ps(delta, delta));
            }
            alignas(16) Float32 lanes[4]{};
            _mm_store_ps(lanes, accumulator);
            total = lanes[0] + lanes[1] + lanes[2] + lanes[3];
#endif
            for (; i < dims; ++i)
            {
                const Float32 delta = a[i] - b[i];
                total += delta * delta;
            }
            return total;
        }

        /// <summary>曼哈顿距离。</summary>
        [[nodiscard]] static Float32 L1(const Float32* a, const Float32* b,
                                         SizeType dims) noexcept
        {
            if (a == nullptr || b == nullptr || dims == 0) { return 0.0f; }
            Float32 total = 0.0f;
            for (SizeType i = 0; i < dims; ++i)
            {
                const Float32 delta = a[i] - b[i];
                total += (delta < 0.0f) ? -delta : delta;
            }
            return total;
        }

        /// <summary>余弦相似度（任一向量范数为 0 时返回 0）。</summary>
        [[nodiscard]] static Float32 CosineSimilarity(const Float32* a, const Float32* b,
                                                       SizeType dims) noexcept
        {
            if (a == nullptr || b == nullptr || dims == 0) { return 0.0f; }
            const Float32 dot = Dot(a, b, dims);
            const Float32 normA = Dot(a, a, dims);
            const Float32 normB = Dot(b, b, dims);
            if (normA <= 0.0f || normB <= 0.0f) { return 0.0f; }
            return dot / std::sqrt(normA * normB);
        }

        /// <summary>在 rows×dims 数据集中找平方 L2 最小的行（并列取靠前）。</summary>
        [[nodiscard]] static SizeType NearestNeighbor(const Float32* query,
                                                        const Float32* dataset,
                                                        SizeType rows, SizeType dims) noexcept
        {
            if (query == nullptr || dataset == nullptr || rows == 0 || dims == 0)
            {
                return InvalidIndex;
            }
            SizeType best = 0;
            Float32 bestDistance = SquaredL2(query, dataset, dims);
            for (SizeType row = 1; row < rows; ++row)
            {
                const Float32 distance = SquaredL2(query, dataset + row * dims, dims);
                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = row;
                }
            }
            return best;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/SparseKernels.h
    //  //  CSR 稀疏矩阵内核：SpMV / 转置 SpMV / 稀疏×稠密
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  Mathematics/SparseLinearSystems 提供的是“求解”（CG / Jacobi / Gauss-Seidel），
    //  //  但迭代求解器每步都要做一次 y = A x。把矩阵向量乘单独做成零分配的 CSR 内核，
    //  //  可以同时服务求解器、图算法与机器学习特征变换。
    //  //
    //  //  存储约定
    //  //  --------------------------------------------------------------------------
    //  //  * 行优先 CSR：rowPtr 长度 rows + 1，rowPtr[0] = 0，rowPtr 单调不减；
    //  //  * 第 r 行的非零元在 values[rowPtr[r] .. rowPtr[r+1])，列号在 colIndices 同区间；
    //  //  * 列号必须落在 [0, cols)，否则视为非法输入；
    //  //  * 所有入口先校验结构（O(nnz)），非法返回 false 且不写输出；
    //  //  * 输出缓冲区由调用方提供，不允许与输入重叠（x 与 y 也不能同址）。
    //  //
    //  //  复杂度
    //  //  --------------------------------------------------------------------------
    //  //  * SpMV：O(nnz)，与矩阵维数无关；
    //  //  * SpMVTranspose：O(nnz)，随机写 y；
    //  //  * SpMM：O(nnz × denseColumns)，按行累加稠密结果。
    // ========================================================================


    /// <summary>CSR 稀疏矩阵内核。</summary>
    class SparseKernels final
    {
    private:
        /// <summary>校验 CSR 结构（不检查向量参数）。</summary>
        [[nodiscard]] static bool ValidateStructure(const Float64* values,
                                                    const UInt32* colIndices,
                                                    const UInt64* rowPtr, SizeType rows,
                                                    SizeType cols) noexcept
        {
            if (values == nullptr || colIndices == nullptr || rowPtr == nullptr
                || rows == 0 || cols == 0)
            {
                return false;
            }
            if (rowPtr[0] != 0)
            {
                return false;
            }
            for (SizeType row = 0; row < rows; ++row)
            {
                if (rowPtr[row + 1] < rowPtr[row])
                {
                    return false;
                }
                const UInt64 begin = rowPtr[row];
                const UInt64 end = rowPtr[row + 1];
                if (end > 0xFFFFFFFFull)
                {
                    return false;
                }
                for (UInt64 index = begin; index < end; ++index)
                {
                    if (colIndices[static_cast<SizeType>(index)] >= cols)
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>校验 CSR 结构与向量参数。</summary>
        [[nodiscard]] static bool Validate(const Float64* values, const UInt32* colIndices,
                                           const UInt64* rowPtr, SizeType rows, SizeType cols,
                                           const Float64* vector) noexcept
        {
            return vector != nullptr && ValidateStructure(values, colIndices, rowPtr,
                                                          rows, cols);
        }

    public:
        /// <summary>构造 <c>SparseKernels</c>：按参数初始化实例。</summary>
        SparseKernels() = delete;

        /// <summary>构造 A^T 的 CSR（值、列号、行偏移）。</summary>
        /// <param name="values">A 的非零元。</param>
        /// <param name="colIndices">A 的列号。</param>
        /// <param name="rowPtr">A 的行偏移（rows + 1 项）。</param>
        /// <param name="rows">A 的行数。</param>
        /// <param name="cols">A 的列数（转置后的行数）。</param>
        /// <param name="transposedValues">输出 A^T 的值。</param>
        /// <param name="transposedColumns">输出 A^T 的列号。</param>
        /// <param name="transposedRowPtr">输出 A^T 的行偏移（cols + 1 项）。</param>
        /// <returns>结构合法返回 true；失败时输出被清空。</returns>
        /// <remarks>
        /// 计数排序实现：O(rows + cols + nnz)，同一列内按原行号升序，结果确定。
        /// </remarks>
        [[nodiscard]] static bool TransposeCsr(const Float64* values,
                                               const UInt32* colIndices,
                                               const UInt64* rowPtr, SizeType rows,
                                               SizeType cols,
                                               std::vector<Float64>& transposedValues,
                                               std::vector<UInt32>& transposedColumns,
                                               std::vector<UInt64>& transposedRowPtr)
        {
            transposedValues.clear();
            transposedColumns.clear();
            transposedRowPtr.clear();
            if (!ValidateStructure(values, colIndices, rowPtr, rows, cols))
            {
                return false;
            }
            const UInt64 nnz = rowPtr[rows];
            std::vector<UInt64> counts(cols, 0);
            for (UInt64 index = 0; index < nnz; ++index)
            {
                ++counts[colIndices[static_cast<SizeType>(index)]];
            }
            transposedRowPtr.assign(cols + 1, 0);
            for (SizeType column = 0; column < cols; ++column)
            {
                transposedRowPtr[column + 1] = transposedRowPtr[column] + counts[column];
            }
            transposedValues.resize(static_cast<SizeType>(nnz));
            transposedColumns.resize(static_cast<SizeType>(nnz));
            std::vector<UInt64> cursor = transposedRowPtr;
            for (SizeType row = 0; row < rows; ++row)
            {
                for (UInt64 index = rowPtr[row]; index < rowPtr[row + 1]; ++index)
                {
                    const UInt32 column = colIndices[static_cast<SizeType>(index)];
                    const UInt64 target = cursor[column]++;
                    transposedValues[static_cast<SizeType>(target)] =
                        values[static_cast<SizeType>(index)];
                    transposedColumns[static_cast<SizeType>(target)] =
                        static_cast<UInt32>(row);
                }
            }
            return true;
        }

        /// <summary>非零元个数（rowPtr[rows]）。</summary>
        [[nodiscard]] static bool NonZeros(const UInt64* rowPtr, SizeType rows,
                                           UInt64& nnz) noexcept
        {
            if (rowPtr == nullptr || rows == 0)
            {
                return false;
            }
            nnz = rowPtr[rows];
            return true;
        }

        /// <summary>y = A x。</summary>
        /// <param name="values">非零元值。</param>
        /// <param name="colIndices">列号。</param>
        /// <param name="rowPtr">行偏移（rows + 1 项）。</param>
        /// <param name="rows">行数。</param>
        /// <param name="cols">列数。</param>
        /// <param name="x">输入向量（cols 项）。</param>
        /// <param name="y">输出向量（rows 项）。</param>
        /// <returns>成功返回 true；结构非法返回 false。</returns>
        [[nodiscard]] static bool SpMV(const Float64* values, const UInt32* colIndices,
                                       const UInt64* rowPtr, SizeType rows, SizeType cols,
                                       const Float64* x, Float64* y) noexcept
        {
            if (y == nullptr || !Validate(values, colIndices, rowPtr, rows, cols, x))
            {
                return false;
            }
            for (SizeType row = 0; row < rows; ++row)
            {
                Float64 sum = 0.0;
                const UInt64 begin = rowPtr[row];
                const UInt64 end = rowPtr[row + 1];
                for (UInt64 index = begin; index < end; ++index)
                {
                    const SizeType at = static_cast<SizeType>(index);
                    sum += values[at] * x[colIndices[at]];
                }
                y[row] = sum;
            }
            return true;
        }

        /// <summary>y = A^T x。</summary>
        /// <param name="values">非零元值。</param>
        /// <param name="colIndices">列号。</param>
        /// <param name="rowPtr">行偏移（rows + 1 项）。</param>
        /// <param name="rows">A 的行数。</param>
        /// <param name="cols">A 的列数（输出长度）。</param>
        /// <param name="x">输入向量（rows 项）。</param>
        /// <param name="y">输出向量（cols 项）。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SpMVTranspose(const Float64* values, const UInt32* colIndices,
                                                const UInt64* rowPtr, SizeType rows, SizeType cols,
                                                const Float64* x, Float64* y) noexcept
        {
            if (y == nullptr || !Validate(values, colIndices, rowPtr, rows, cols, x))
            {
                return false;
            }
            for (SizeType column = 0; column < cols; ++column)
            {
                y[column] = 0.0;
            }
            for (SizeType row = 0; row < rows; ++row)
            {
                const Float64 scale = x[row];
                const UInt64 begin = rowPtr[row];
                const UInt64 end = rowPtr[row + 1];
                for (UInt64 index = begin; index < end; ++index)
                {
                    const SizeType at = static_cast<SizeType>(index);
                    y[colIndices[at]] += values[at] * scale;
                }
            }
            return true;
        }

        /// <summary>C = A × B（B 稠密、行优先）。</summary>
        /// <param name="values">A 的非零元值。</param>
        /// <param name="colIndices">A 的列号。</param>
        /// <param name="rowPtr">A 的行偏移。</param>
        /// <param name="rows">A 的行数。</param>
        /// <param name="cols">A 的列数（等于 B 的行数）。</param>
        /// <param name="dense">B，行优先，cols × denseColumns。</param>
        /// <param name="denseColumns">B 的列数。</param>
        /// <param name="output">C，行优先，rows × denseColumns。</param>
        /// <returns>成功返回 true。</returns>
        [[nodiscard]] static bool SpMM(const Float64* values, const UInt32* colIndices,
                                       const UInt64* rowPtr, SizeType rows, SizeType cols,
                                       const Float64* dense, SizeType denseColumns,
                                       Float64* output) noexcept
        {
            if (dense == nullptr || output == nullptr || denseColumns == 0
                || !Validate(values, colIndices, rowPtr, rows, cols, dense))
            {
                return false;
            }
            for (SizeType row = 0; row < rows; ++row)
            {
                Float64* outRow = output + row * denseColumns;
                for (SizeType column = 0; column < denseColumns; ++column)
                {
                    outRow[column] = 0.0;
                }
                const UInt64 begin = rowPtr[row];
                const UInt64 end = rowPtr[row + 1];
                for (UInt64 index = begin; index < end; ++index)
                {
                    const SizeType at = static_cast<SizeType>(index);
                    const Float64 scale = values[at];
                    const Float64* denseRow = dense + static_cast<SizeType>(colIndices[at]) * denseColumns;
                    for (SizeType column = 0; column < denseColumns; ++column)
                    {
                        outRow[column] += scale * denseRow[column];
                    }
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/BitPackKernels.h
    //  //  位压缩内核：定宽位打包/解包（LSB-first）、popcount 与 rank
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  量化后的索引、稀疏位图、压缩列存都要把「每项 n 位」紧密写进字节流。
    //  //  手写位移很容易在跨字节边界上错位，而且解包时没法验证。本模块把 LSB-first
    //  //  位流固定下来：Pack 写入调用方缓冲（先清零），Unpack 逐位还原，另提供
    //  //  popcount 与 rank（位图前缀计数）用于稀疏检索。
    //  //
    //  //  规则
    //  //  * PackedBytes(count, bits) = ceil(count * bits / 8)；
    //  //  * 打包时先清零整个输出区，再按「值低位在前」顺序写入；
    //  //  * 解包时超出数据长度的位按 0 处理；
    //  //  * Rank(data, bitIndex) 统计前 bitIndex 位里 1 的个数。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  bits 为 0 或 > 32 时 Pack/Unpack 不写；指针为空时所有函数安全返回 0。
    // ========================================================================


    /// <summary>位压缩内核。</summary>
    class BitPackKernels final
    {
    public:
        /// <summary>构造 <c>BitPackKernels</c>：按参数初始化实例。</summary>
        BitPackKernels() = delete;

        /// <summary>定宽打包所需字节数。</summary>
        [[nodiscard]] static constexpr SizeType PackedBytes(SizeType count,
                                                            UInt32 bits) noexcept
        {
            return static_cast<SizeType>((static_cast<UInt64>(count) * bits + 7) / 8);
        }

        /// <summary>打包：先清零输出区，再写入 LSB-first 位流。</summary>
        static void Pack(const UInt32* values, SizeType count, UInt32 bits,
                          unsigned char* output) noexcept
        {
            if (values == nullptr || output == nullptr || bits == 0 || bits > 32) { return; }
            const SizeType total = PackedBytes(count, bits);
            for (SizeType i = 0; i < total; ++i) { output[i] = 0; }
            for (SizeType index = 0; index < count; ++index)
            {
                const UInt32 mask = (bits == 32) ? 0xFFFFFFFFu : ((1u << bits) - 1u);
                UInt32 value = values[index] & mask;
                for (UInt32 bit = 0; bit < bits; ++bit)
                {
                    if (((value >> bit) & 1u) == 0) { continue; }
                    const UInt64 position = static_cast<UInt64>(index) * bits + bit;
                    output[position / 8] =
                        static_cast<unsigned char>(output[position / 8]
                                                   | (1u << (position % 8)));
                }
            }
        }

        /// <summary>解包：按 LSB-first 还原 count 项。</summary>
        static void Unpack(const unsigned char* data, SizeType count, UInt32 bits,
                            UInt32* output) noexcept
        {
            if (data == nullptr || output == nullptr || bits == 0 || bits > 32) { return; }
            const SizeType total = PackedBytes(count, bits);
            for (SizeType index = 0; index < count; ++index)
            {
                UInt32 value = 0;
                for (UInt32 bit = 0; bit < bits; ++bit)
                {
                    const UInt64 position = static_cast<UInt64>(index) * bits + bit;
                    const SizeType byte = static_cast<SizeType>(position / 8);
                    if (byte >= total) { continue; }
                    if (((data[byte] >> (position % 8)) & 1u) != 0)
                    {
                        value |= (1u << bit);
                    }
                }
                output[index] = value;
            }
        }

        /// <summary>统计整个缓冲里 1 的个数。</summary>
        [[nodiscard]] static UInt32 PopCount(const unsigned char* data,
                                              SizeType bytes) noexcept
        {
            if (data == nullptr) { return 0; }
            UInt32 total = 0;
            for (SizeType i = 0; i < bytes; ++i)
            {
                unsigned char value = data[i];
                while (value != 0)
                {
                    value = static_cast<unsigned char>(value & (value - 1));
                    ++total;
                }
            }
            return total;
        }

        /// <summary>前 bitIndex 位里 1 的个数。</summary>
        [[nodiscard]] static UInt32 Rank(const unsigned char* data, SizeType bytes,
                                          SizeType bitIndex) noexcept
        {
            if (data == nullptr || bitIndex == 0) { return 0; }
            UInt32 total = 0;
            const SizeType fullBytes = bitIndex / 8;
            for (SizeType i = 0; i < fullBytes && i < bytes; ++i)
            {
                unsigned char value = data[i];
                while (value != 0)
                {
                    value = static_cast<unsigned char>(value & (value - 1));
                    ++total;
                }
            }
            const UInt32 remaining = static_cast<UInt32>(bitIndex % 8);
            if (remaining != 0 && fullBytes < bytes)
            {
                const unsigned char tail = static_cast<unsigned char>(
                    data[fullBytes] & ((1u << remaining) - 1u));
                unsigned char value = tail;
                while (value != 0)
                {
                    value = static_cast<unsigned char>(value & (value - 1));
                    ++total;
                }
            }
            return total;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/QuantizeKernels.h
    //  //  量化内核：int8 对称量化、反量化、参数计算与 SSE2 批量打包
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  推理预处理常见"浮点数组 → int8 → 计算 → 反量化"。标量写法每个值都要一次
    //  //  浮点转整数和一次夹取，代价不低；SSE2 可以一次把 16 个 float 转成 16 个
    //  //  int8（两段 packs 指令自带饱和），省掉显式分支。
    //  //
    //  //  规则
    //  //  * ComputeScale(min,max) = (max-min)/255，区间为空或非有限时返回 1；
    //  //  * Quantize = 四舍五入 x/scale 后夹到 [-128,127]（zero point 固定 0）；
    //  //  * Dequantize = value * scale；
    //  //  * 批量版本优先走 SSE2（16 个一组），尾部与无 SSE2 时走标量。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  指针为空或 count 为 0 时直接返回；scale 为 0 或 NaN 时 Quantize/Dequantize 按 1 处理，
    //  //  避免除零与 NaN 传播。
    // ========================================================================


    /// <summary>量化内核。</summary>
    class QuantizeKernels final
    {
    public:
        /// <summary>构造 <c>QuantizeKernels</c>：按参数初始化实例。</summary>
        QuantizeKernels() = delete;

        /// <summary>当前编译单元是否启用 SSE2 批量转换。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_QUANTIZE_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>由范围计算 int8 量化步长。</summary>
        [[nodiscard]] static Float32 ComputeScale(Float32 minimum, Float32 maximum) noexcept
        {
            const Float32 low = (minimum < maximum) ? minimum : maximum;
            const Float32 high = (minimum < maximum) ? maximum : minimum;
            const Float32 span = high - low;
            if (!std::isfinite(span) || span <= 0.0f) { return 1.0f; }
            return span / 255.0f;
        }

        /// <summary>标量量化（round + clamp）。</summary>
        [[nodiscard]] static Int8 Quantize(Float32 value, Float32 scale) noexcept
        {
            const Float32 safeScale = ValidScale(scale);
            Int64 rounded = static_cast<Int64>(std::nearbyint(value / safeScale));
            if (rounded < -128) { rounded = -128; }
            if (rounded > 127) { rounded = 127; }
            return static_cast<Int8>(static_cast<Int32>(rounded));
        }

        /// <summary>反量化。</summary>
        [[nodiscard]] static Float32 Dequantize(Int8 value, Float32 scale) noexcept
        {
            return static_cast<Float32>(value) * ValidScale(scale);
        }

        /// <summary>批量量化（SSE2 16 个一组）。</summary>
        static void QuantizeBatch(const Float32* src, Int8* dst, SizeType count,
                                   Float32 scale) noexcept
        {
            if (src == nullptr || dst == nullptr || count == 0) { return; }
            const Float32 safeScale = ValidScale(scale);
            const Float32 inverse = 1.0f / safeScale;
            SizeType i = 0;
#if ASL_QUANTIZE_SSE2
            const __m128 inv = _mm_set1_ps(inverse);
            for (; i + 16 <= count; i += 16)
            {
                const __m128 v0 = _mm_mul_ps(_mm_loadu_ps(src + i), inv);
                const __m128 v1 = _mm_mul_ps(_mm_loadu_ps(src + i + 4), inv);
                const __m128 v2 = _mm_mul_ps(_mm_loadu_ps(src + i + 8), inv);
                const __m128 v3 = _mm_mul_ps(_mm_loadu_ps(src + i + 12), inv);
                const __m128i d0 = _mm_cvtps_epi32(v0);
                const __m128i d1 = _mm_cvtps_epi32(v1);
                const __m128i d2 = _mm_cvtps_epi32(v2);
                const __m128i d3 = _mm_cvtps_epi32(v3);
                const __m128i words0 = _mm_packs_epi32(d0, d1);
                const __m128i words1 = _mm_packs_epi32(d2, d3);
                const __m128i bytes = _mm_packs_epi16(words0, words1);
                _mm_storeu_si128(reinterpret_cast<__m128i*>(dst + i), bytes);
            }
#endif
            for (; i < count; ++i)
            {
                dst[i] = Quantize(src[i], safeScale);
            }
        }

        /// <summary>批量反量化（SSE2 4 个一组）。</summary>
        static void DequantizeBatch(const Int8* src, Float32* dst, SizeType count,
                                     Float32 scale) noexcept
        {
            if (src == nullptr || dst == nullptr || count == 0) { return; }
            const Float32 safeScale = ValidScale(scale);
            SizeType i = 0;
#if ASL_QUANTIZE_SSE2
            const __m128 factor = _mm_set1_ps(safeScale);
            for (; i + 4 <= count; i += 4)
            {
                const __m128i bytes = _mm_cvtsi32_si128(
                    *reinterpret_cast<const Int32*>(src + i));
                const __m128i words = _mm_unpacklo_epi8(bytes, bytes);
                const __m128i dwords = _mm_unpacklo_epi16(words, words);
                const __m128 values = _mm_cvtepi32_ps(
                    _mm_srai_epi32(_mm_slli_epi32(dwords, 24), 24));
                _mm_storeu_ps(dst + i, _mm_mul_ps(values, factor));
            }
#endif
            for (; i < count; ++i)
            {
                dst[i] = Dequantize(src[i], safeScale);
            }
        }

    private:
        /// <summary>scale 非法时按 1 处理。</summary>
        [[nodiscard]] static Float32 ValidScale(Float32 scale) noexcept
        {
            return (std::isfinite(scale) && scale > 0.0f) ? scale : 1.0f;
        }
    };

    // ========================================================================
    //  //  ASL/Numerics/InterpolationKernels.h
    //  //  插值内核：lerp / smoothstep / 双线性采样 / Catmull-Rom
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  动画混合、纹理采样、曲线插值都离不开这几条公式。它们本身很短，但边界语义
    //  //  （t 越界、采样坐标越界、edge0 == edge1）很容易写得各家不同。本模块把语义
    //  //  固定成与常见图形库一致的一套，并提供 SSE2 的数组 lerp。
    //  //
    //  //  规则
    //  //  * Lerp 不夹取 t（允许外插）；Smoothstep 把 t 夹到 [0,1]；
    //  //  * Bilinear 采样坐标先夹到 [0, width-1] / [0, height-1]，边缘按 clamp 复制；
    //  //  * Catmull-Rom 用标准 -0.5/1.5/-1.5/0.5 系数形式。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  图像宽高为 0 或指针为空时 Bilinear 返回 0；数组 lerp 计数为 0 时不写输出。
    // ========================================================================


    /// <summary>插值内核。</summary>
    class InterpolationKernels final
    {
    public:
        /// <summary>构造 <c>InterpolationKernels</c>：按参数初始化实例。</summary>
        InterpolationKernels() = delete;

        /// <summary>当前编译单元是否启用 SSE2。</summary>
        [[nodiscard]] static constexpr bool HasSse2() noexcept
        {
#if ASL_INTERP_SSE2
            return true;
#else
            return false;
#endif
        }

        /// <summary>线性插值（允许外插）。</summary>
        [[nodiscard]] static constexpr Float32 Lerp(Float32 a, Float32 b,
                                                     Float32 t) noexcept
        {
            return a + (b - a) * t;
        }

        /// <summary>数组线性插值。</summary>
        static void LerpArray(const Float32* a, const Float32* b, Float32 t,
                               Float32* output, SizeType count) noexcept
        {
            if (a == nullptr || b == nullptr || output == nullptr || count == 0) { return; }
            SizeType i = 0;
#if ASL_INTERP_SSE2
            const __m128 factor = _mm_set1_ps(t);
            for (; i + 4 <= count; i += 4)
            {
                const __m128 va = _mm_loadu_ps(a + i);
                const __m128 vb = _mm_loadu_ps(b + i);
                _mm_storeu_ps(output + i,
                    _mm_add_ps(va, _mm_mul_ps(_mm_sub_ps(vb, va), factor)));
            }
#endif
            for (; i < count; ++i)
            {
                output[i] = a[i] + (b[i] - a[i]) * t;
            }
        }

        /// <summary>smoothstep：edge0 == edge1 时退化为阶跃。</summary>
        [[nodiscard]] static Float32 Smoothstep(Float32 edge0, Float32 edge1,
                                                 Float32 x) noexcept
        {
            if (edge1 == edge0)
            {
                return (x < edge0) ? 0.0f : 1.0f;
            }
            Float32 t = (x - edge0) / (edge1 - edge0);
            if (t < 0.0f) { t = 0.0f; }
            if (t > 1.0f) { t = 1.0f; }
            return t * t * (3.0f - 2.0f * t);
        }

        /// <summary>双线性采样（坐标夹到图像内，边缘 clamp）。</summary>
        [[nodiscard]] static Float32 Bilinear(const Float32* image, SizeType width,
                                               SizeType height, Float32 x,
                                               Float32 y) noexcept
        {
            if (image == nullptr || width == 0 || height == 0) { return 0.0f; }
            const Float32 maxX = static_cast<Float32>(width - 1);
            const Float32 maxY = static_cast<Float32>(height - 1);
            if (x < 0.0f) { x = 0.0f; }
            if (y < 0.0f) { y = 0.0f; }
            if (x > maxX) { x = maxX; }
            if (y > maxY) { y = maxY; }
            const SizeType x0 = static_cast<SizeType>(x);
            const SizeType y0 = static_cast<SizeType>(y);
            const SizeType x1 = (x0 + 1 < width) ? (x0 + 1) : x0;
            const SizeType y1 = (y0 + 1 < height) ? (y0 + 1) : y0;
            const Float32 fx = x - static_cast<Float32>(x0);
            const Float32 fy = y - static_cast<Float32>(y0);
            const Float32 topLeft = image[y0 * width + x0];
            const Float32 topRight = image[y0 * width + x1];
            const Float32 bottomLeft = image[y1 * width + x0];
            const Float32 bottomRight = image[y1 * width + x1];
            const Float32 top = topLeft + (topRight - topLeft) * fx;
            const Float32 bottom = bottomLeft + (bottomRight - bottomLeft) * fx;
            return top + (bottom - top) * fy;
        }

        /// <summary>Catmull-Rom 样条（标准系数形式）。</summary>
        [[nodiscard]] static Float32 CatmullRom(Float32 p0, Float32 p1, Float32 p2,
                                                 Float32 p3, Float32 t) noexcept
        {
            const Float32 t2 = t * t;
            const Float32 t3 = t2 * t;
            return 0.5f * ((2.0f * p1)
                + (-p0 + p2) * t
                + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * t2
                + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * t3);
        }
    };

}  // namespace ASL::Numerics
