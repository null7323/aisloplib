// ============================================================================
//  bench/ASL_MatrixBenchmark.cpp
//  稠密矩阵乘法实测：F32/F64、方阵/矩形、分块、转置 B、SIMD 与自动向量化
//
//  用法：
//      ./build.sh matrixbench                 # 标量基线 + 显式 SSE2
//      ./build.sh matrixautobench             # 保留编译器自动向量化
//      ASL_SIMD=avx2 ./build.sh matrixautobench
//
//  说明
//  --------------------------------------------------------------------------
//  * 计时只覆盖矩阵乘法；输入与转置 B 的准备在计时外，并单独报告转置成本；
//  * 所有路径在计时前与朴素 oracle 对照，输出由采样消费，避免死代码删除；
//  * 结果仅用于同机相对比较，不把理论复杂度直接当作工程收益。
// ============================================================================

#include "../ASL/Numerics/LinearAlgebraKernels.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace ASL;
using namespace ASL::Numerics;

namespace
{
    using Clock = std::chrono::steady_clock;
    volatile double benchmarkSink = 0.0;

    struct Shape final
    {
        SizeType m;
        SizeType k;
        SizeType n;
        const char* name;
    };

    [[nodiscard]] std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    template <typename TValue>
    void Consume(const std::vector<TValue>& values)
    {
        const SizeType count = static_cast<SizeType>(values.size());
        const SizeType step = count < 32 ? 1 : count / 31;
        double sum = 0.0;
        for (SizeType index = 0; index < count; index += step)
        {
            sum += static_cast<double>(values[index]);
        }
        benchmarkSink += sum;
    }

    template <typename Function, typename TValue>
    double BestMilliseconds(Function&& function, std::vector<TValue>& output, int repetitions)
    {
        double best = 1.0e300;
        for (int repetition = 0; repetition < repetitions; ++repetition)
        {
            const std::uint64_t begin = NowNanoseconds();
            function();
            const std::uint64_t end = NowNanoseconds();
            Consume(output);
            const double milliseconds = static_cast<double>(end - begin) / 1.0e6;
            best = std::min(best, milliseconds);
        }
        return best;
    }

    template <typename TValue>
    [[nodiscard]] double RelativeError(const std::vector<TValue>& expected,
                                       const std::vector<TValue>& actual)
    {
        double worst = 0.0;
        for (SizeType index = 0; index < static_cast<SizeType>(expected.size()); ++index)
        {
            const double reference = static_cast<double>(expected[index]);
            const double value = static_cast<double>(actual[index]);
            const double error = std::abs(reference - value) / (1.0 + std::abs(reference));
            worst = std::max(worst, error);
        }
        return worst;
    }

    template <typename TValue>
    void Fill(std::vector<TValue>& values, std::uint32_t seed)
    {
        for (SizeType index = 0; index < static_cast<SizeType>(values.size()); ++index)
        {
            const std::uint32_t mixed = seed + static_cast<std::uint32_t>(index * 2654435761u);
            values[index] = static_cast<TValue>(static_cast<int>(mixed % 101u) - 50) /
                            static_cast<TValue>(50);
        }
    }

    template <typename TValue>
    void Transpose(const std::vector<TValue>& input, std::vector<TValue>& output,
                   SizeType rows, SizeType columns)
    {
        for (SizeType row = 0; row < rows; ++row)
        {
            for (SizeType column = 0; column < columns; ++column)
            {
                output[column * rows + row] = input[row * columns + column];
            }
        }
    }

    template <typename TValue>
    void MultiplyTransposed(const std::vector<TValue>& a, const std::vector<TValue>& bTransposed,
                            std::vector<TValue>& output, SizeType m, SizeType k, SizeType n)
    {
        for (SizeType row = 0; row < m; ++row)
        {
            const TValue* left = a.data() + row * k;
            for (SizeType column = 0; column < n; ++column)
            {
                const TValue* right = bTransposed.data() + column * k;
                TValue sum = static_cast<TValue>(0);
                for (SizeType inner = 0; inner < k; ++inner)
                {
                    sum += left[inner] * right[inner];
                }
                output[row * n + column] = sum;
            }
        }
    }

    template <typename TValue>
    void MultiplyNaiveIkj(const std::vector<TValue>& a, const std::vector<TValue>& b,
                          std::vector<TValue>& output, SizeType m, SizeType k, SizeType n)
    {
        std::fill(output.begin(), output.end(), static_cast<TValue>(0));
        for (SizeType row = 0; row < m; ++row)
        {
            TValue* result = output.data() + row * n;
            for (SizeType inner = 0; inner < k; ++inner)
            {
                const TValue factor = a[row * k + inner];
                const TValue* source = b.data() + inner * n;
                for (SizeType column = 0; column < n; ++column)
                {
                    result[column] += factor * source[column];
                }
            }
        }
    }

    [[nodiscard]] int Repetitions(const Shape& shape)
    {
        const double operations = static_cast<double>(shape.m) * shape.k * shape.n;
        if (operations <= 2.0e5) { return 7; }
        if (operations <= 2.0e6) { return 4; }
        if (operations <= 2.0e7) { return 2; }
        return 1;
    }

    void PrintResult(const char* implementation, double milliseconds,
                     double referenceMilliseconds, double flops)
    {
        std::printf("  %-18s %8.3f ms  %7.2f GFLOP/s  %6.2fx\n",
                    implementation, milliseconds, flops / (milliseconds * 1.0e6),
                    referenceMilliseconds / milliseconds);
    }

    void RunF32(const Shape& shape)
    {
        const SizeType aCount = shape.m * shape.k;
        const SizeType bCount = shape.k * shape.n;
        const SizeType cCount = shape.m * shape.n;
        std::vector<Float32> a(aCount);
        std::vector<Float32> b(bCount);
        std::vector<Float32> bTransposed(bCount);
        std::vector<Float32> reference(cCount);
        std::vector<Float32> output(cCount);
        Fill(a, 17u + shape.m);
        Fill(b, 43u + shape.n);
        Transpose(b, bTransposed, shape.k, shape.n);

        MatrixMultiplyKernels::MultiplyNaive(a.data(), b.data(), reference.data(),
                                             shape.m, shape.k, shape.n);
        const int repetitions = Repetitions(shape);
        const double flops = 2.0 * static_cast<double>(shape.m) * shape.k * shape.n;
        const double referenceMilliseconds = BestMilliseconds([&]()
        {
            MatrixMultiplyKernels::MultiplyNaive(a.data(), b.data(), output.data(),
                                                 shape.m, shape.k, shape.n);
        }, output, repetitions);
        std::printf("F32 %s  (%ux%ux%u), reps=%d\n", shape.name,
                    static_cast<unsigned>(shape.m), static_cast<unsigned>(shape.k),
                    static_cast<unsigned>(shape.n), repetitions);
        PrintResult("naive", referenceMilliseconds, referenceMilliseconds, flops);

        const double axpyMilliseconds = BestMilliseconds([&]()
        {
            MatrixMultiplyKernels::MultiplyAxpy(a.data(), b.data(), output.data(),
                                                shape.m, shape.k, shape.n);
        }, output, repetitions);
        std::printf("    error axpy=%.3g\n", RelativeError(reference, output));
        PrintResult("axpy-SSE2", axpyMilliseconds, referenceMilliseconds, flops);

        for (SizeType tile : {16u, 32u, 64u, 96u})
        {
            const double milliseconds = BestMilliseconds([&]()
            {
                MatrixMultiplyKernels::MultiplyTiled(a.data(), b.data(), output.data(),
                                                     shape.m, shape.k, shape.n, tile);
            }, output, repetitions);
            std::printf("    error tile%u=%.3g\n", static_cast<unsigned>(tile),
                        RelativeError(reference, output));
            char label[32];
            std::snprintf(label, sizeof(label), "tiled-%u", static_cast<unsigned>(tile));
            PrintResult(label, milliseconds, referenceMilliseconds, flops);
        }

        const double simdMilliseconds = BestMilliseconds([&]()
        {
            MatrixKernels::SimdMultiply(a.data(), b.data(), output.data(),
                                        shape.m, shape.n, shape.k);
        }, output, repetitions);
        std::printf("    error matrix-kernel=%.3g\n", RelativeError(reference, output));
        PrintResult("matrix-SIMD", simdMilliseconds, referenceMilliseconds, flops);

        const double transposedMilliseconds = BestMilliseconds([&]()
        {
            MultiplyTransposed(a, bTransposed, output, shape.m, shape.k, shape.n);
        }, output, repetitions);
        std::printf("    error transposed=%.3g\n", RelativeError(reference, output));
        PrintResult("B-transposed", transposedMilliseconds, referenceMilliseconds, flops);

        const std::uint64_t transposeBegin = NowNanoseconds();
        for (int repetition = 0; repetition < repetitions; ++repetition)
        {
            Transpose(b, bTransposed, shape.k, shape.n);
        }
        const double transposeMilliseconds = static_cast<double>(NowNanoseconds() - transposeBegin)
            / 1.0e6 / repetitions;
        std::printf("    B transpose cost: %.3f ms (amortize before choosing transposed path)\n",
                    transposeMilliseconds);
    }

    void RunF64(const Shape& shape)
    {
        const SizeType aCount = shape.m * shape.k;
        const SizeType bCount = shape.k * shape.n;
        const SizeType cCount = shape.m * shape.n;
        std::vector<Float64> a(aCount);
        std::vector<Float64> b(bCount);
        std::vector<Float64> bTransposed(bCount);
        std::vector<Float64> reference(cCount);
        std::vector<Float64> output(cCount);
        Fill(a, 71u + shape.m);
        Fill(b, 89u + shape.n);
        Transpose(b, bTransposed, shape.k, shape.n);
        MultiplyNaiveIkj(a, b, reference, shape.m, shape.k, shape.n);
        const int repetitions = Repetitions(shape);
        const double flops = 2.0 * static_cast<double>(shape.m) * shape.k * shape.n;
        const double referenceMilliseconds = BestMilliseconds([&]()
        {
            MultiplyNaiveIkj(a, b, output, shape.m, shape.k, shape.n);
        }, output, repetitions);
        std::printf("F64 %s  (%ux%ux%u), reps=%d\n", shape.name,
                    static_cast<unsigned>(shape.m), static_cast<unsigned>(shape.k),
                    static_cast<unsigned>(shape.n), repetitions);
        PrintResult("naive-ikj", referenceMilliseconds, referenceMilliseconds, flops);

        const double simdMilliseconds = BestMilliseconds([&]()
        {
            MatrixKernels::SimdMultiplyF64(a.data(), b.data(), output.data(),
                                           shape.m, shape.n, shape.k);
        }, output, repetitions);
        std::printf("    error f64-simd=%.3g\n", RelativeError(reference, output));
        PrintResult("F64-SSE2", simdMilliseconds, referenceMilliseconds, flops);

        const double transposedMilliseconds = BestMilliseconds([&]()
        {
            MultiplyTransposed(a, bTransposed, output, shape.m, shape.k, shape.n);
        }, output, repetitions);
        std::printf("    error transposed=%.3g\n", RelativeError(reference, output));
        PrintResult("B-transposed", transposedMilliseconds, referenceMilliseconds, flops);
    }
}

int main()
{
    const Shape shapes[] = {
        {32, 32, 32, "small-square"},
        {64, 64, 64, "medium-square"},
        {128, 128, 128, "large-square"},
        {256, 256, 256, "large-square"},
        {64, 256, 64, "tall-inner"},
        {256, 64, 256, "wide-output"}
    };
    for (const Shape& shape : shapes)
    {
        RunF32(shape);
        RunF64(shape);
    }
    std::printf("sink=%.17g\n", benchmarkSink);
    return 0;
}
