// ============================================================================
//  bench/ASL_PolyBenchmark.cpp
//  多项式求值：标量 Horner vs 4 点 SSE2
//
//  用法：./build.sh polybench
//
//  说明
//  --------------------------------------------------------------------------
//  * 16 项系数（15 次），4M 个等距 x；
//  * 本 TU 由 build.sh 关闭自动向量化，标量基线保持真标量；
//  * 先抽样校验，再计时；每项跑 3 遍取最小值；
//  * 只用于同机相对比较。
// ============================================================================

#include "../ASL/Numerics/Polynomial.h"

#include <chrono>
#include <cmath>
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
    constexpr SizeType Count = 1u << 22;
    constexpr SizeType Terms = 16;

    Float64 coefficients[Terms] = {};
    for (SizeType i = 0; i < Terms; ++i)
    {
        coefficients[i] = static_cast<Float64>(static_cast<Int32>(i % 9) - 4) * 0.125;
    }
    std::vector<Float64> points(Count);
    for (SizeType i = 0; i < Count; ++i)
    {
        points[i] = static_cast<Float64>(i % 4096u) / 2048.0 - 1.0;
    }
    std::vector<Float64> scalar(Count);
    std::vector<Float64> simd(Count);

    const double scalarMs = BestMilliseconds([&]()
    {
        for (SizeType i = 0; i < Count; ++i)
        {
            scalar[i] = Polynomial::EvaluateHorner(coefficients, Terms, points[i]);
        }
    }, 3);
    const double simdMs = BestMilliseconds([&]()
    {
        for (SizeType i = 0; i + 4 <= Count; i += 4)
        {
            Polynomial::Evaluate4Simd(coefficients, Terms, points.data() + i,
                                      simd.data() + i);
        }
    }, 3);

    double maxRelative = 0.0;
    for (SizeType i = 0; i < Count; i += 4099)
    {
        const Float64 reference = scalar[i];
        const Float64 difference = (simd[i] > reference) ? (simd[i] - reference)
                                                         : (reference - simd[i]);
        const double relative = static_cast<double>(difference)
            / (static_cast<double>(reference < 0 ? -reference : reference) + 1.0);
        if (relative > maxRelative) { maxRelative = relative; }
    }
    if (maxRelative > 1.0e-10)
    {
        std::printf("[polybench] SIMD 与标量不一致：%.3e\n", maxRelative);
        return 1;
    }

    const double scalarGflops = 2.0 * static_cast<double>(Count)
        * static_cast<double>(Terms) / (scalarMs * 1.0e6);
    const double simdGflops = 2.0 * static_cast<double>(Count)
        * static_cast<double>(Terms) / (simdMs * 1.0e6);

    std::printf("ASL 多项式基准（15 次，%zu 个点）\n", static_cast<size_t>(Count));
    std::printf("--------------------------------------------------------------\n");
    std::printf("标量 Horner      : %9.3f ms  %6.2f GFLOP/s   基线\n",
                scalarMs, scalarGflops);
    std::printf("4 点 SSE2        : %9.3f ms  %6.2f GFLOP/s   加速 %5.2fx\n",
                simdMs, simdGflops, simdMs > 0.0 ? scalarMs / simdMs : 0.0);
    std::printf("--------------------------------------------------------------\n");
    std::printf("SSE2 可用：%s，抽样最大相对误差 %.2e\n",
                Polynomial::SimdAvailable() ? "是" : "否", maxRelative);
    return 0;
}
