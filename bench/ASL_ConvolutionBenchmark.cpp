// ============================================================================
//  bench/ASL_ConvolutionBenchmark.cpp
//  卷积内核对比：二维直接 / 可分离（SIMD）/ 盒式积分图 / 一维 SIMD
//
//  用法：./build.sh convbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 本 TU 由 build.sh 关闭自动向量化，标量基线保持真标量；
//  * 512×512 单通道图像，9×9 可分离核（高斯形状外积）；
//  * 先校验可分离结果与二维直接一致，再计时；
//  * 每个实现跑 3 遍取最小值，只用于同机相对比较。
// ============================================================================

#include "../ASL/Numerics/Convolution.h"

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

    double Speedup(double baseline, double optimized)
    {
        return (optimized > 0.0) ? baseline / optimized : 0.0;
    }
}  // namespace

int main()
{
    constexpr SizeType Width = 512;
    constexpr SizeType Height = 512;
    constexpr SizeType KernelSize = 9;
    constexpr SizeType SignalLength = 1u << 22;   // 4,194,304

    std::vector<Float32> image(Width * Height);
    for (SizeType i = 0; i < image.size(); ++i)
    {
        const Int32 value = static_cast<Int32>((i * 37u) % 251u) - 125;
        image[i] = static_cast<Float32>(value) * 0.01f;
    }

    // 行/列核取高斯形状，外积核用于二维直接卷积对照。
    const Float32 rowKernel[KernelSize] = {1, 2, 3, 4, 5, 4, 3, 2, 1};
    const Float32 columnKernel[KernelSize] = {1, 2, 3, 4, 5, 4, 3, 2, 1};
    Float32 outerKernel[KernelSize * KernelSize] = {};
    for (SizeType y = 0; y < KernelSize; ++y)
    {
        for (SizeType x = 0; x < KernelSize; ++x)
        {
            outerKernel[y * KernelSize + x] = columnKernel[y] * rowKernel[x];
        }
    }

    std::vector<Float32> direct(Width * Height);
    std::vector<Float32> separable(Width * Height);
    std::vector<Float32> box(Width * Height);

    Convolution::Convolve2D(image.data(), Width, Height, outerKernel,
                            KernelSize, KernelSize, direct.data());
    Convolution::Convolve2DSeparable(image.data(), Width, Height, rowKernel, KernelSize,
                                     columnKernel, KernelSize, separable.data());
    Convolution::BoxBlur2D(image.data(), Width, Height, 4, box.data());

    double maxRelative = 0.0;
    for (SizeType i = 0; i < image.size(); i += 613)
    {
        const Float32 reference = direct[i];
        const Float32 diff = (separable[i] > reference)
            ? (separable[i] - reference)
            : (reference - separable[i]);
        const double relative = static_cast<double>(diff)
            / (static_cast<double>(reference < 0 ? -reference : reference) + 1.0);
        if (relative > maxRelative) { maxRelative = relative; }
    }
    if (maxRelative > 1.0e-4)
    {
        std::printf("[convbench] 可分离结果与二维直接不一致：%.6f\n", maxRelative);
        return 1;
    }

    // 盒式模糊与 9×9 均值核抽样对照。
    Float32 meanKernel[KernelSize * KernelSize];
    for (Float32& value : meanKernel) { value = 1.0f / 81.0f; }
    std::vector<Float32> mean(Width * Height);
    Convolution::Convolve2D(image.data(), Width, Height, meanKernel,
                            KernelSize, KernelSize, mean.data());
    // 只在不受边界裁减影响的内部区域比较：边缘处盒式模糊按可用像素取平均，
    // 均值核则零填充，两者语义本就不同。
    double boxRelative = 0.0;
    for (SizeType y = 5; y + 5 < Height; y += 37)
    {
        for (SizeType x = 5; x + 5 < Width; x += 41)
        {
            const SizeType i = y * Width + x;
            const Float32 reference = mean[i];
            const Float32 diff = (box[i] > reference) ? (box[i] - reference) : (reference - box[i]);
            const double relative = static_cast<double>(diff)
                / (static_cast<double>(reference < 0 ? -reference : reference) + 1.0);
            if (relative > boxRelative) { boxRelative = relative; }
        }
    }
    if (boxRelative > 1.0e-4)
    {
        std::printf("[convbench] 盒式模糊与均值核不一致：%.6f\n", boxRelative);
        return 1;
    }

    const double directMs = BestMilliseconds([&]()
    {
        Convolution::Convolve2D(image.data(), Width, Height, outerKernel,
                                KernelSize, KernelSize, direct.data());
    }, 3);
    const double separableMs = BestMilliseconds([&]()
    {
        Convolution::Convolve2DSeparable(image.data(), Width, Height, rowKernel, KernelSize,
                                         columnKernel, KernelSize, separable.data());
    }, 3);
    const double boxMs = BestMilliseconds([&]()
    {
        Convolution::BoxBlur2D(image.data(), Width, Height, 4, box.data());
    }, 3);
    const double meanMs = BestMilliseconds([&]()
    {
        Convolution::Convolve2D(image.data(), Width, Height, meanKernel,
                                KernelSize, KernelSize, mean.data());
    }, 3);

    std::vector<Float32> signal(SignalLength);
    for (SizeType i = 0; i < SignalLength; ++i)
    {
        signal[i] = static_cast<Float32>(static_cast<Int32>(i % 211u) - 105) * 0.01f;
    }
    std::vector<Float32> onePass(SignalLength);
    std::vector<Float32> onePassSimd(SignalLength);
    const double oneScalarMs = BestMilliseconds([&]()
    {
        Convolution::Convolve1D(signal.data(), SignalLength, rowKernel, KernelSize,
                                onePass.data());
    }, 3);
    const double oneSimdMs = BestMilliseconds([&]()
    {
        Convolution::Convolve1DSimd(signal.data(), SignalLength, rowKernel, KernelSize,
                                    onePassSimd.data());
    }, 3);
    double oneRelative = 0.0;
    for (SizeType i = 0; i < SignalLength; i += 4099)
    {
        const Float32 reference = onePass[i];
        const Float32 diff = (onePassSimd[i] > reference)
            ? (onePassSimd[i] - reference)
            : (reference - onePassSimd[i]);
        const double relative = static_cast<double>(diff)
            / (static_cast<double>(reference < 0 ? -reference : reference) + 1.0);
        if (relative > oneRelative) { oneRelative = relative; }
    }
    if (oneRelative > 1.0e-5)
    {
        std::printf("[convbench] 一维 SIMD 与标量不一致：%.8f\n", oneRelative);
        return 1;
    }

    std::printf("ASL 卷积基准（512x512 f32，9x9 核；一维 4M 样本）\n");
    std::printf("--------------------------------------------------------------\n");
    std::printf("二维直接 81 抽头        : %9.3f ms   基线\n", directMs);
    std::printf("可分离（横 SIMD+纵 SIMD）: %9.3f ms   加速 %6.2fx\n",
                separableMs, Speedup(directMs, separableMs));
    std::printf("盒式模糊 O(1) 半径 4     : %9.3f ms   相对均值核 %6.2fx\n",
                boxMs, Speedup(meanMs, boxMs));
    std::printf("一维标量 9 抽头          : %9.3f ms   基线\n", oneScalarMs);
    std::printf("一维 SSE2 9 抽头         : %9.3f ms   加速 %6.2fx\n",
                oneSimdMs, Speedup(oneScalarMs, oneSimdMs));
    std::printf("--------------------------------------------------------------\n");
    std::printf("SSE2 内核可用：%s，抽样最大相对误差 %.2e / 一维 %.2e\n",
                Convolution::SimdAvailable() ? "是" : "否", maxRelative, oneRelative);
    return 0;
}
