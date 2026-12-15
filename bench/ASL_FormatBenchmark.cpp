// ============================================================================
//  ASL_FormatBenchmark.cpp
//  String::Format 的吞吐基准（验证"逐字符 Append"改成"整段 Append"的效果）
//
//  每组跑固定次数，输出 ns/op 与 Mops/s。数字格式化是日志 / 报表类代码的
//  热点，每次 Append 都会做一次容量检查，位数多时这部分开销不可忽略。
// ============================================================================

#include "ASL/Text/StringFormat.h"
#include "ASL/Diagnostics/Stopwatch.h"

#include <cstdio>

using namespace ASL;

namespace
{
    using Stopwatch = Diagnostics::Stopwatch;

    constexpr int kIterations = 1000000;
    UInt64 gSink = 0;

    template <typename Body>
    void Measure(const char* name, Body body)
    {
        for (int i = 0; i < 1000; ++i) { body(); }   // 预热
        Stopwatch watch = Stopwatch::StartNew();
        for (int i = 0; i < kIterations; ++i)
        {
            body();
        }
        watch.Stop();
        const double totalMs = watch.Elapsed().TotalMilliseconds();
        std::printf("%-34s %8.2f ns/op  %7.2f Mops/s\n", name, totalMs * 1e6 / kIterations,
                    kIterations / (totalMs * 1e3));
    }
}  // namespace

int main()
{
    std::printf("String::Format benchmark (%d iterations)\n", kIterations);
    std::printf("------------------------------------------------------------\n");

    int counter = 0;
    Measure("int {0}", [&]
    {
        gSink += String::Format("{0}", counter++).Length();
    });
    Measure("int {0,8}", [&]
    {
        gSink += String::Format("[{0,8}]", counter++).Length();
    });
    Measure("int {0:D6}", [&]
    {
        gSink += String::Format("{0:D6}", counter++).Length();
    });
    Measure("int {0:X8}", [&]
    {
        gSink += String::Format("{0:X8}", counter++).Length();
    });
    Measure("long {0:N0}", [&]
    {
        gSink += String::Format("{0:N0}", 1234567890123ll + counter++).Length();
    });
    Measure("double {0:F3}", [&]
    {
        gSink += String::Format("{0:F3}", 1234.5678 + counter++).Length();
    });
    Measure("double {0:P1}", [&]
    {
        gSink += String::Format("{0:P1}", 0.1234 + counter++ * 1e-9).Length();
    });
    Measure("mixed 3 args", [&]
    {
        gSink += String::Format("{0}-{1:F2}-{2:D3}", counter++, 3.14159, 7).Length();
    });
    Measure("AppendFormat reuse", [&]
    {
        StringBuilder builder(64);
        builder.AppendFormat("{0:N2}", 12345.678 + counter++);
        gSink += builder.Length();
    });

    std::printf("------------------------------------------------------------\n");
    std::printf("sink=%llu\n", static_cast<unsigned long long>(gSink));
    return 0;
}
