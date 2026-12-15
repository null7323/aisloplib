// ============================================================================
//  第 256 轮：GPU 时间戳分析（1 文件 / 9 能力，本体 Graphics/Compute）
//  oracle：tools/round256_oracle.py
//  固定 8 样本环形窗口，中位数取排序后 samples[count/2]（偶数取偏大）。
// ============================================================================
#include "../ASL/Graphics/Compute/TimestampProfiler.h"

void TestRound256()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体256 / 时间戳统计对拍");
    for (const auto& c : Tp256Cases)
    {
        TimestampProfiler profiler;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: profiler.Begin(static_cast<UInt64>(op.a)); break;
            case 1: profiler.End(static_cast<UInt64>(op.a)); break;
            case 2: got = static_cast<Int64>(profiler.SampleCount()); break;
            case 3: got = static_cast<Int64>(profiler.TotalNanoseconds()); break;
            case 4: got = static_cast<Int64>(profiler.MinMicroseconds()); break;
            case 5: got = static_cast<Int64>(profiler.MaxMicroseconds()); break;
            case 6: got = static_cast<Int64>(profiler.MedianMicroseconds()); break;
            case 7: got = static_cast<Int64>(profiler.AverageMicroseconds()); break;
            default: got = static_cast<Int64>(profiler.WrapCount()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体256 / 空窗口、倒置时间戳与回绕");
    {
        TimestampProfiler profiler;
        CHECK(profiler.SampleCount() == 0);
        CHECK(profiler.TotalNanoseconds() == 0);
        CHECK(profiler.MinMicroseconds() == 0);
        CHECK(profiler.MaxMicroseconds() == 0);
        CHECK(profiler.MedianMicroseconds() == 0);
        CHECK(profiler.AverageMicroseconds() == 0);

        // 未 Begin 的 End 被忽略；End 早于 Begin 记 0 样本
        profiler.End(100);
        CHECK(profiler.SampleCount() == 0);
        profiler.Begin(100);
        profiler.End(50);
        CHECK(profiler.SampleCount() == 1);
        CHECK(profiler.TotalNanoseconds() == 0);

        // 灌满窗口并回绕：容量恒定，覆盖计数递增
        profiler.Reset();
        for (UInt64 i = 0; i < TimestampProfiler::Capacity + 3; ++i)
        {
            profiler.Begin(i * 1000);
            profiler.End(i * 1000 + (i + 1) * 1000);
        }
        CHECK(profiler.SampleCount() == TimestampProfiler::Capacity);
        CHECK(profiler.WrapCount() == 3);
        CHECK(profiler.MinMicroseconds() == 4);
        CHECK(profiler.MaxMicroseconds() == 11);
    }
}
