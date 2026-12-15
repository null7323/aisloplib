// ============================================================================
//  bench/ASL_SimdBenchmark.cpp
//  SIMD 内核吞吐对比：标量（禁用自动向量化）vs SimdKernels
//
//  用法：./build.sh simdbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 标量基线用 -fno-vectorize -fno-slp-vectorize 编译，避免编译器把基线
//    自动向量化后抹掉差距；
//  * 每个场景跑 12 遍取最小值，抑制频率抖动；
//  * 先校验 SIMD 与标量结果一致，再计时；
//  * 结果只用于同一台机器上的相对比较，不作为跨平台绝对性能承诺。
// ============================================================================

#include "../ASL/Numerics/SimdLite.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace ASL;
using namespace ASL::Numerics;

namespace
{
    using Clock = std::chrono::high_resolution_clock;

    volatile Float32 g_sink = 0.0f;

    std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

#if defined(__clang__)
    __attribute__((noinline))
#endif
    void ScalarAddF32(const Float32* a, const Float32* b, Float32* output, SizeType count)
    {
        for (SizeType i = 0; i < count; ++i)
        {
            output[i] = a[i] + b[i];
        }
    }

#if defined(__clang__)
    __attribute__((noinline))
#endif
    Float32 ScalarDotF32(const Float32* a, const Float32* b, SizeType count)
    {
        Float32 total = 0.0f;
        for (SizeType i = 0; i < count; ++i)
        {
            total += a[i] * b[i];
        }
        return total;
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
    constexpr SizeType Count = 1u << 22;   // 419 万个 float
    std::vector<Float32> a(Count);
    std::vector<Float32> b(Count);
    std::vector<Float32> output(Count);
    for (SizeType i = 0; i < Count; ++i)
    {
        a[i] = static_cast<Float32>(static_cast<Int32>(i % 1000) - 500) / 250.0f;
        b[i] = static_cast<Float32>(static_cast<Int32>((i * 7) % 1000) - 500) / 333.0f;
    }

    // 先校验正确性（点积按相对误差）。
    ScalarAddF32(a.data(), b.data(), output.data(), Count);
    for (SizeType i = 0; i < Count; i += 4099)
    {
        if (output[i] != a[i] + b[i])
        {
            std::printf("ADD correctness failed at %zu\n", static_cast<size_t>(i));
            return 1;
        }
    }
    SimdKernels::AddF32(a.data(), b.data(), output.data(), Count);
    for (SizeType i = 0; i < Count; i += 4099)
    {
        if (output[i] != a[i] + b[i])
        {
            std::printf("SIMD add correctness failed at %zu\n", static_cast<size_t>(i));
            return 1;
        }
    }
    const Float32 scalarDot = ScalarDotF32(a.data(), b.data(), Count);
    const Float32 simdDot = SimdKernels::DotF32(a.data(), b.data(), Count);
    // 4M 项浮点点积存在大量抵消，SIMD 的 4 路部分和与标量逐个累加会产生
    // 可观但合理的舍入差；这里只做 1% 量级的粗校验，严格误差由单测覆盖。
    const Float32 dotScale = (scalarDot < 0 ? -scalarDot : scalarDot) + 1.0f;
    if ((simdDot - scalarDot) > 1.0e-2f * dotScale || (scalarDot - simdDot) > 1.0e-2f * dotScale)
    {
        std::printf("dot mismatch scalar=%f simd=%f\n", scalarDot, simdDot);
        return 1;
    }

    constexpr int Repetitions = 12;
    const double scalarAddMs = BestMilliseconds([&]()
    {
        ScalarAddF32(a.data(), b.data(), output.data(), Count);
        g_sink = output[0];
    }, Repetitions);
    const double simdAddMs = BestMilliseconds([&]()
    {
        SimdKernels::AddF32(a.data(), b.data(), output.data(), Count);
        g_sink = output[0];
    }, Repetitions);
    const double scalarDotMs = BestMilliseconds([&]()
    {
        g_sink = ScalarDotF32(a.data(), b.data(), Count);
    }, Repetitions);
    const double simdDotMs = BestMilliseconds([&]()
    {
        g_sink = SimdKernels::DotF32(a.data(), b.data(), Count);
    }, Repetitions);

    const double addBytes = static_cast<double>(Count) * 3.0 * 4.0;
    const double dotFlops = static_cast<double>(Count) * 2.0;
    std::printf("N=%zu  repetitions=%d\n", static_cast<size_t>(Count), Repetitions);
    std::printf("add f32 : scalar %8.3f ms (%6.2f GB/s) | simd %8.3f ms (%6.2f GB/s) | %5.2fx\n",
                scalarAddMs, addBytes / (scalarAddMs * 1.0e6),
                simdAddMs, addBytes / (simdAddMs * 1.0e6), scalarAddMs / simdAddMs);
    std::printf("dot f32 : scalar %8.3f ms (%6.2f GFLOP/s) | simd %8.3f ms (%6.2f GFLOP/s) | %5.2fx\n",
                scalarDotMs, dotFlops / (scalarDotMs * 1.0e6),
                simdDotMs, dotFlops / (simdDotMs * 1.0e6), scalarDotMs / simdDotMs);
    std::printf("checksum: scalarDot=%.6f simdDot=%.6f sink=%f\n", scalarDot, simdDot, g_sink);
    return 0;
}
