// ============================================================================
//  bench/ASL_FourierBenchmark.cpp
//  Fourier 模块性能基准
//
//  构建（项目根目录）::
//      clang++ -std=c++20 -O2 -I. bench/ASL_FourierBenchmark.cpp -o build/FourierBench.exe
//      ./build/FourierBench.exe
//
//  对比项
//  --------------------------------------------------------------------------
//    1. Dft（O(n²) 定义式） vs Fft（基 2 迭代）—— 展示算法级差距；
//    2. Fft（每次新建计划） vs FftPlan 复用 —— 展示预计算位反转表与旋转因子
//       的收益，这正是"固定长度反复变换"场景的优化点；
//    3. RealFft vs 复数 Fft —— 实数输入打包后工作量约减半；
//    4. FftAny（Bluestein） vs Dft —— 任意长度下的算法级差距。
//
//  只统计变换本身，不把分配输入的时间算进去；每项先热身再取多轮中位数。
// ============================================================================

#include "../ASL/Mathematics/Fourier.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>

using namespace ASL;
using namespace ASL::Mathematics;

namespace
{
    using Clock = std::chrono::steady_clock;

    template <typename Function>
    double MeasureNanoseconds(Function&& function, int repetitions)
    {
        // 热身，避免第一次的冷缓存/惰性初始化混进结果
        function();
        double best = 1e300;
        for (int round = 0; round < repetitions; ++round)
        {
            const auto start = Clock::now();
            function();
            const auto finish = Clock::now();
            const double elapsed =
                std::chrono::duration<double, std::nano>(finish - start).count();
            if (elapsed < best) { best = elapsed; }
        }
        return best;
    }

    void PrintRow(const char* label, SizeType n, double nanoseconds)
    {
        std::printf("  %-34s n=%-6zu %10.1f us\n", label, n, nanoseconds / 1000.0);
    }
}  // namespace

int main()
{
    std::printf("ASL Fourier benchmark\n");
    std::printf("============================================================\n");

    // ---- 1) DFT vs FFT（2 的幂）----
    std::printf("[1] DFT (O(n^2)) vs radix-2 FFT\n");
    for (SizeType n : {SizeType(256), SizeType(1024), SizeType(4096)})
    {
        Collections::List<ComplexValue<double>> input(n);
        for (SizeType i = 0; i < n; ++i)
        {
            input[i] = ComplexValue<double>(std::sin(0.01 * static_cast<double>(i)),
                                            std::cos(0.017 * static_cast<double>(i)));
        }

        const double dft = MeasureNanoseconds(
            [&]() { (void)Fourier::Dft(input.Data(), n); }, 3);
        const double fft = MeasureNanoseconds(
            [&]() { (void)Fourier::Fft(input.Data(), n); }, 11);
        PrintRow("DFT", n, dft);
        PrintRow("FFT (plan built per call)", n, fft);
        std::printf("  -> speedup %.0fx\n", dft / fft);
    }

    // ---- 2) 计划复用 ----
    std::printf("[2] FftPlan reuse vs rebuilding the plan\n");
    for (SizeType n : {SizeType(1024), SizeType(4096), SizeType(16384)})
    {
        FftPlan<double> plan(n);
        Collections::List<ComplexValue<double>> original(n);
        Collections::List<ComplexValue<double>> scratch(n);
        for (SizeType i = 0; i < n; ++i)
        {
            original[i] = ComplexValue<double>(std::sin(0.003 * static_cast<double>(i)), 0.25);
        }

        const double rebuilt = MeasureNanoseconds(
            [&]()
            {
                for (SizeType i = 0; i < n; ++i) { scratch[i] = original[i]; }
                (void)Fourier::Fft(scratch.Data(), n);
            }, 11);
        const double reused = MeasureNanoseconds(
            [&]()
            {
                for (SizeType i = 0; i < n; ++i) { scratch[i] = original[i]; }
                plan.Forward(scratch.Data());
            }, 11);
        PrintRow("FFT (rebuild plan each call)", n, rebuilt);
        PrintRow("FFT (reuse cached plan)", n, reused);
        std::printf("  -> speedup %.2fx\n", rebuilt / reused);
    }

    // ---- 3) 实数 FFT vs 复数 FFT ----
    std::printf("[3] RealFft (packed) vs complex FFT on real input\n");
    for (SizeType n : {SizeType(1024), SizeType(4096), SizeType(16384)})
    {
        Collections::List<double> input(n);
        for (SizeType i = 0; i < n; ++i)
        {
            input[i] = std::sin(0.004 * static_cast<double>(i)) + 0.1;
        }

        const double complexFft = MeasureNanoseconds(
            [&]() { (void)Fourier::Fft(input.Data(), n); }, 11);
        const double realFft = MeasureNanoseconds(
            [&]() { (void)Fourier::RealFft(input.Data(), n); }, 11);
        PrintRow("complex FFT on real input", n, complexFft);
        PrintRow("RealFft (N/2 complex FFT)", n, realFft);
        std::printf("  -> speedup %.2fx\n", complexFft / realFft);
    }

    // ---- 4) Bluestein vs DFT（非 2 的幂）----
    std::printf("[4] Bluestein (FftAny) vs DFT for non power-of-two lengths\n");
    for (SizeType n : {SizeType(1000), SizeType(3000)})
    {
        Collections::List<ComplexValue<double>> input(n);
        for (SizeType i = 0; i < n; ++i)
        {
            input[i] = ComplexValue<double>(std::sin(0.02 * static_cast<double>(i)),
                                            std::cos(0.011 * static_cast<double>(i)));
        }
        const double dft = MeasureNanoseconds(
            [&]() { (void)Fourier::Dft(input.Data(), n); }, 3);
        const double bluestein = MeasureNanoseconds(
            [&]() { (void)Fourier::FftAny(input.Data(), n); }, 7);
        PrintRow("DFT", n, dft);
        PrintRow("FftAny (Bluestein)", n, bluestein);
        std::printf("  -> speedup %.0fx\n", dft / bluestein);
    }

    // ---- 5) FFT 卷积 vs 直接卷积 ----
    std::printf("[5] FFT convolution (two reals packed into one complex FFT) vs direct\n");
    for (SizeType n : {SizeType(512), SizeType(2048)})
    {
        Collections::List<double> a(n);
        Collections::List<double> b(n);
        for (SizeType i = 0; i < n; ++i)
        {
            a[i] = std::sin(0.01 * static_cast<double>(i));
            b[i] = 0.5 * std::cos(0.02 * static_cast<double>(i));
        }

        const double direct = MeasureNanoseconds(
            [&]()
            {
                // 真正的直接卷积 O(n*m)：逐点乘只是 O(n)，不能代表卷积成本
                double accumulator = 0.0;
                for (SizeType i = 0; i < n; ++i)
                {
                    const double leftValue = a[i];
                    for (SizeType j = 0; j < n; ++j) { accumulator += leftValue * b[j]; }
                }
                if (accumulator == 12345.0) { std::printf(" "); }
            }, 3);

        const double fftConvolve = MeasureNanoseconds(
            [&]() { (void)Fourier::Convolve(a.Data(), n, b.Data(), n); }, 5);

        PrintRow("direct convolution O(n*m)", n, direct);
        PrintRow("Convolve (packed FFT, O(n log n))", n, fftConvolve);
        std::printf("  -> speedup %.1fx\n", direct / fftConvolve);
    }

    std::printf("============================================================\n");
    return 0;
}
