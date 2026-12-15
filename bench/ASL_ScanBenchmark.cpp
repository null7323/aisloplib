// ============================================================================
//  bench/ASL_ScanBenchmark.cpp
//  前缀和：标量顺序扫描 vs SSE2 块内 Hillis-Steele 扫描
//
//  用法：./build.sh scanbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 16M 个 Float32，inclusive 与 exclusive 各测一轮；
//  * 本 TU 由 build.sh 关闭自动向量化，标量基线保持真标量；
//  * 先抽样校验（SIMD 与标量的浮点结合顺序不同，允许 1e-4 相对误差）；
//  * 每项跑 3 遍取最小值，只用于同机相对比较。
// ============================================================================

#include "../ASL/Numerics/PrefixScan.h"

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

    double BandwidthGigabytesPerSecond(double milliseconds, SizeType count)
    {
        if (milliseconds <= 0.0) { return 0.0; }
        const double bytes = static_cast<double>(count) * sizeof(Float32) * 2.0;
        return bytes / (milliseconds * 1.0e6);
    }
}  // namespace

int main()
{
    constexpr SizeType Count = 1u << 24;
    std::vector<Float32> input(Count);
    for (SizeType i = 0; i < Count; ++i)
    {
        input[i] = static_cast<Float32>(static_cast<Int32>(i % 19u) - 9) * 0.01f;
    }
    std::vector<Float32> scalar(Count);
    std::vector<Float32> simd(Count);

    PrefixScan::InclusiveScan(input.data(), Count, scalar.data());
    PrefixScan::InclusiveScanSimd(input.data(), Count, simd.data());
    double maxRelative = 0.0;
    for (SizeType i = 0; i < Count; i += 104729)
    {
        const Float32 reference = scalar[i];
        const Float32 difference = (simd[i] > reference) ? (simd[i] - reference)
                                                         : (reference - simd[i]);
        const double relative = static_cast<double>(difference)
            / (static_cast<double>(reference < 0 ? -reference : reference) + 1.0);
        if (relative > maxRelative) { maxRelative = relative; }
    }
    if (maxRelative > 1.0e-4)
    {
        std::printf("[scanbench] inclusive SIMD 与标量不一致：%.6f\n", maxRelative);
        return 1;
    }

    const double inclusiveScalar = BestMilliseconds([&]()
    {
        PrefixScan::InclusiveScan(input.data(), Count, scalar.data());
    }, 3);
    const double inclusiveSimd = BestMilliseconds([&]()
    {
        PrefixScan::InclusiveScanSimd(input.data(), Count, simd.data());
    }, 3);
    const double exclusiveScalar = BestMilliseconds([&]()
    {
        PrefixScan::ExclusiveScan(input.data(), Count, scalar.data());
    }, 3);
    const double exclusiveSimd = BestMilliseconds([&]()
    {
        PrefixScan::ExclusiveScanSimd(input.data(), Count, simd.data());
    }, 3);

    std::printf("ASL 前缀和基准（%zu 个 Float32，inclusive / exclusive）\n",
                static_cast<size_t>(Count));
    std::printf("--------------------------------------------------------------\n");
    std::printf("inclusive 标量       : %9.3f ms  %6.2f GB/s   基线\n",
                inclusiveScalar, BandwidthGigabytesPerSecond(inclusiveScalar, Count));
    std::printf("inclusive SSE2       : %9.3f ms  %6.2f GB/s   加速 %5.2fx\n",
                inclusiveSimd, BandwidthGigabytesPerSecond(inclusiveSimd, Count),
                inclusiveSimd > 0.0 ? inclusiveScalar / inclusiveSimd : 0.0);
    std::printf("exclusive 标量       : %9.3f ms  %6.2f GB/s   基线\n",
                exclusiveScalar, BandwidthGigabytesPerSecond(exclusiveScalar, Count));
    std::printf("exclusive SSE2       : %9.3f ms  %6.2f GB/s   加速 %5.2fx\n",
                exclusiveSimd, BandwidthGigabytesPerSecond(exclusiveSimd, Count),
                exclusiveSimd > 0.0 ? exclusiveScalar / exclusiveSimd : 0.0);
    std::printf("--------------------------------------------------------------\n");
    std::printf("SSE2 可用：%s，抽样最大相对误差 %.2e\n",
                PrefixScan::SimdAvailable() ? "是" : "否", maxRelative);
    return 0;
}
