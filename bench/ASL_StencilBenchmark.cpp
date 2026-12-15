// ============================================================================
//  bench/ASL_StencilBenchmark.cpp
//  三维 7 点模板：朴素 / SSE2 / 分块 / 分块 + SSE2
//
//  用法：./build.sh stencilbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 128³ Float32（8 MB），越界邻居按 0；
//  * 本 TU 由 build.sh 关闭自动向量化，标量基线保持真标量；
//  * 先抽样校验 SIMD 与标量一致，再计时；每项 5 遍取最小值；
//  * 只用于同机相对比较。
// ============================================================================

#include "../ASL/Numerics/Stencil.h"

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
    constexpr SizeType Size = 128;
    constexpr Float32 Center = -6.0f;
    constexpr Float32 Neighbor = 1.0f;

    std::vector<Float32> input(Size * Size * Size);
    for (SizeType i = 0; i < input.size(); ++i)
    {
        input[i] = static_cast<Float32>(static_cast<Int32>(i % 101u) - 50) * 0.01f;
    }
    std::vector<Float32> naive(input.size());
    std::vector<Float32> simd(input.size());
    std::vector<Float32> tiled(input.size());
    std::vector<Float32> tiledSimd(input.size());

    Stencil::Stencil7(input.data(), Size, Size, Size, Center, Neighbor, naive.data());
    Stencil::Stencil7Simd(input.data(), Size, Size, Size, Center, Neighbor, simd.data());
    Stencil::Stencil7Tiled(input.data(), Size, Size, Size, Center, Neighbor, tiled.data());
    Stencil::Stencil7TiledSimd(input.data(), Size, Size, Size, Center, Neighbor,
                               tiledSimd.data());

    double maxRelative = 0.0;
    for (SizeType i = 0; i < input.size(); i += 4099)
    {
        const Float32 reference = naive[i];
        const auto relativeOf = [reference](Float32 value) -> double
        {
            const Float32 difference = (value > reference) ? (value - reference)
                                                           : (reference - value);
            return static_cast<double>(difference)
                / (static_cast<double>(reference < 0 ? -reference : reference) + 1.0);
        };
        const double relative = relativeOf(simd[i]);
        if (relative > maxRelative) { maxRelative = relative; }
        if (relativeOf(tiled[i]) > maxRelative) { maxRelative = relativeOf(tiled[i]); }
        if (relativeOf(tiledSimd[i]) > maxRelative) { maxRelative = relativeOf(tiledSimd[i]); }
    }
    if (maxRelative > 1.0e-5)
    {
        std::printf("[stencilbench] 实现之间不一致：%.2e\n", maxRelative);
        return 1;
    }

    const double naiveMs = BestMilliseconds([&]()
    {
        Stencil::Stencil7(input.data(), Size, Size, Size, Center, Neighbor, naive.data());
    }, 5);
    const double simdMs = BestMilliseconds([&]()
    {
        Stencil::Stencil7Simd(input.data(), Size, Size, Size, Center, Neighbor, simd.data());
    }, 5);
    const double tiledMs = BestMilliseconds([&]()
    {
        Stencil::Stencil7Tiled(input.data(), Size, Size, Size, Center, Neighbor, tiled.data());
    }, 5);
    const double tiledSimdMs = BestMilliseconds([&]()
    {
        Stencil::Stencil7TiledSimd(input.data(), Size, Size, Size, Center, Neighbor,
                                   tiledSimd.data());
    }, 5);

    const double cells = static_cast<double>(Size * Size * Size);
    const auto gflops = [cells](double milliseconds) -> double
    {
        return 7.0 * 2.0 * cells / (milliseconds * 1.0e6);
    };

    std::printf("ASL 三维模板基准（128³，7 点，越界补零）\n");
    std::printf("--------------------------------------------------------------\n");
    std::printf("朴素标量        : %9.3f ms  %6.2f GFLOP/s   基线\n",
                naiveMs, gflops(naiveMs));
    std::printf("SSE2            : %9.3f ms  %6.2f GFLOP/s   加速 %5.2fx\n",
                simdMs, gflops(simdMs), simdMs > 0.0 ? naiveMs / simdMs : 0.0);
    std::printf("分块 8x8         : %9.3f ms  %6.2f GFLOP/s   加速 %5.2fx\n",
                tiledMs, gflops(tiledMs), tiledMs > 0.0 ? naiveMs / tiledMs : 0.0);
    std::printf("分块 + SSE2      : %9.3f ms  %6.2f GFLOP/s   加速 %5.2fx\n",
                tiledSimdMs, gflops(tiledSimdMs),
                tiledSimdMs > 0.0 ? naiveMs / tiledSimdMs : 0.0);
    std::printf("--------------------------------------------------------------\n");
    std::printf("SSE2 可用：%s，抽样最大相对误差 %.2e\n",
                Stencil::SimdAvailable() ? "是" : "否", maxRelative);
    return 0;
}
