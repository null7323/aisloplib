// ============================================================================
//  bench/ASL_TransposeBenchmark.cpp
//  矩阵转置：朴素 / 分块 / SSE2 4×4 / 分块 + SSE2
//
//  用法：./build.sh transposebench
//
//  说明
//  --------------------------------------------------------------------------
//  * 2048×2048 Float32（16 MB），写入同尺寸输出；
//  * 本 TU 由 build.sh 关闭自动向量化，标量基线保持真标量；
//  * 先校验结果一致，再计时；每项 3 遍取最小值；
//  * 只用于同机相对比较。
// ============================================================================

#include "../ASL/Numerics/TransposeKernels.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace ASL;
using namespace ASL::Numerics;

namespace
{
    using Clock = std::chrono::high_resolution_clock;

    std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    template <typename Function>
    double BestMilliseconds(Function&& function, int repetitions)
    {
        double best = 1.0e300;
        for (int i = 0; i < repetitions; ++i)
        {
            const std::uint64_t begin = NowNanoseconds();
            function();
            const std::uint64_t end = NowNanoseconds();
            const double milliseconds = static_cast<double>(end - begin) / 1.0e6;
            if (milliseconds < best) { best = milliseconds; }
        }
        return best;
    }
}  // namespace

int main()
{
    constexpr SizeType Rows = 2048;
    constexpr SizeType Cols = 2048;
    std::vector<Float32> input(Rows * Cols);
    for (SizeType i = 0; i < input.size(); ++i)
    {
        input[i] = static_cast<Float32>(static_cast<Int32>(i % 1009u) - 504) * 0.01f;
    }
    std::vector<Float32> scalar(Cols * Rows);
    std::vector<Float32> blocked(Cols * Rows);
    std::vector<Float32> simd(Cols * Rows);
    std::vector<Float32> blockedSimd(Cols * Rows);

    TransposeKernels::Scalar(input.data(), Rows, Cols, scalar.data());
    TransposeKernels::Blocked(input.data(), Rows, Cols, blocked.data(), 32);
    TransposeKernels::Simd(input.data(), Rows, Cols, simd.data());
    TransposeKernels::BlockedSimd(input.data(), Rows, Cols, blockedSimd.data(), 32);
    for (SizeType i = 0; i < scalar.size(); i += 4099)
    {
        if (blocked[i] != scalar[i] || simd[i] != scalar[i] || blockedSimd[i] != scalar[i])
        {
            std::printf("[transposebench] 结果不一致：%zu\n", static_cast<size_t>(i));
            return 1;
        }
    }

    const double scalarMs = BestMilliseconds([&]()
    {
        TransposeKernels::Scalar(input.data(), Rows, Cols, scalar.data());
    }, 3);
    const double blockedMs = BestMilliseconds([&]()
    {
        TransposeKernels::Blocked(input.data(), Rows, Cols, blocked.data(), 32);
    }, 3);
    const double simdMs = BestMilliseconds([&]()
    {
        TransposeKernels::Simd(input.data(), Rows, Cols, simd.data());
    }, 3);
    const double blockedSimdMs = BestMilliseconds([&]()
    {
        TransposeKernels::BlockedSimd(input.data(), Rows, Cols, blockedSimd.data(), 32);
    }, 3);

    const double bytes = static_cast<double>(Rows * Cols) * sizeof(Float32) * 2.0;
    const auto bandwidth = [bytes](double milliseconds) -> double
    {
        return bytes / (milliseconds * 1.0e6);
    };

    std::printf("ASL 矩阵转置基准（%zux%zu Float32）\n",
                static_cast<size_t>(Rows), static_cast<size_t>(Cols));
    std::printf("--------------------------------------------------------------\n");
    std::printf("朴素             : %9.3f ms  %6.2f GB/s   基线\n",
                scalarMs, bandwidth(scalarMs));
    std::printf("分块 32          : %9.3f ms  %6.2f GB/s   加速 %5.2fx\n",
                blockedMs, bandwidth(blockedMs),
                blockedMs > 0.0 ? scalarMs / blockedMs : 0.0);
    std::printf("SSE2 4x4         : %9.3f ms  %6.2f GB/s   加速 %5.2fx\n",
                simdMs, bandwidth(simdMs), simdMs > 0.0 ? scalarMs / simdMs : 0.0);
    std::printf("分块 + SSE2      : %9.3f ms  %6.2f GB/s   加速 %5.2fx\n",
                blockedSimdMs, bandwidth(blockedSimdMs),
                blockedSimdMs > 0.0 ? scalarMs / blockedSimdMs : 0.0);
    std::printf("--------------------------------------------------------------\n");
    std::printf("SSE2 可用：%s\n", TransposeKernels::SimdAvailable() ? "是" : "否");
    return 0;
}
