// ============================================================================
//  ASL_SpanUtilsBenchmark.cpp
//  MemoryExtensions 序列工具的吞吐对比（用于验证优化是否真的划算）
//
//  只测：SequenceEqual / CopyTo / Count / ToLowerInvariant / CommonPrefixLength。
//  每轮迭代会翻转缓冲区里一个字节再翻回来，避免编译器把纯函数调用提到循环外
//  （否则 SequenceEqual 会测出"无穷大 GB/s"）。
// ============================================================================

#include "ASL/Buffers/MemoryExtensions.h"
#include "ASL/Diagnostics/Stopwatch.h"

#include <cstdio>
#include <cstring>
#include <vector>

using namespace ASL;

namespace
{
    using Stopwatch = Diagnostics::Stopwatch;

    constexpr SizeType kLargeBytes = 8u * 1024u * 1024u;   // 超出 LLC，测带宽
    constexpr SizeType kSmallBytes = 256u * 1024u;         // 落在 L2，测指令吞吐
    constexpr int kRepetitions = 20;

    std::vector<char> gLeft;
    std::vector<char> gRight;
    std::vector<char> gDestination;
    bool gResult = false;
    SizeType gCount = 0;
    SizeType gFlipIndex = 0;

    void Touch()
    {
        gRight[gFlipIndex] = static_cast<char>(gRight[gFlipIndex] ^ 1);
        gRight[gFlipIndex] = static_cast<char>(gRight[gFlipIndex] ^ 1);
        gFlipIndex = (gFlipIndex + 4099) % gRight.size();
    }

    void Measure(const char* name, SizeType bytes, void (*body)())
    {
        Touch();
        body();  // 预热
        Stopwatch watch = Stopwatch::StartNew();
        for (int i = 0; i < kRepetitions; ++i)
        {
            Touch();
            body();
        }
        watch.Stop();
        const double totalSeconds = watch.Elapsed().TotalSeconds();
        const double perOp = totalSeconds / kRepetitions;
        const double gigabytesPerSecond =
            (static_cast<double>(bytes) * kRepetitions) / (1024.0 * 1024.0 * 1024.0) / totalSeconds;
        std::printf("%-34s %9.4f ms/op  %7.2f GB/s\n", name, perOp * 1000.0, gigabytesPerSecond);
    }

    void BodySequenceEqual()
    {
        gResult = MemoryExtensions::SequenceEqual(
            Collections::Span<const char>(gLeft.data(), gLeft.size()),
            Collections::Span<const char>(gRight.data(), gRight.size()));
    }

    void BodyCopyTo()
    {
        gResult = MemoryExtensions::CopyTo(
            Collections::Span<const char>(gLeft.data(), gLeft.size()),
            Collections::Span<char>(gDestination.data(), gDestination.size()));
    }

    void BodyCount()
    {
        gCount = MemoryExtensions::Count(
            Collections::Span<const char>(gLeft.data(), gLeft.size()), static_cast<char>('x'));
    }

    void BodyToLower()
    {
        gResult = MemoryExtensions::ToLowerInvariant(
            Collections::Span<const char>(gLeft.data(), gLeft.size()),
            Collections::Span<char>(gDestination.data(), gDestination.size()));
    }

    void BodyCommonPrefix()
    {
        gCount = MemoryExtensions::CommonPrefixLength(
            Collections::Span<const char>(gLeft.data(), gLeft.size()),
            Collections::Span<const char>(gRight.data(), gRight.size()));
    }

    void RunSize(const char* label, SizeType bytes)
    {
        const char* pattern = "The quick brown fox jumps over the lazy dog. x ";
        const SizeType patternLength = std::strlen(pattern);

        gLeft.assign(bytes, 0);
        gRight.assign(bytes, 0);
        gDestination.assign(bytes, 0);
        for (SizeType i = 0; i < bytes; ++i)
        {
            gLeft[i] = pattern[i % patternLength];
        }
        std::memcpy(gRight.data(), gLeft.data(), bytes);
        gFlipIndex = 0;

        std::printf("\n[%s, %zu KB]\n", label, bytes / 1024);
        Measure("SequenceEqual (equal)", bytes, BodySequenceEqual);
        Measure("CopyTo", bytes, BodyCopyTo);
        Measure("Count('x')", bytes, BodyCount);
        Measure("ToLowerInvariant", bytes, BodyToLower);
        Measure("CommonPrefixLength (full)", bytes, BodyCommonPrefix);
        std::printf("  sink: result=%d count=%zu\n", static_cast<int>(gResult), gCount);
    }
}  // namespace

int main()
{
    std::printf("MemoryExtensions benchmark (%d reps)\n", kRepetitions);
    std::printf("------------------------------------------------------------");
    RunSize("8 MB / DRAM-bound", kLargeBytes);
    RunSize("256 KB / L2-resident", kSmallBytes);
    std::printf("------------------------------------------------------------\n");
    return 0;
}
