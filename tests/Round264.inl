// ============================================================================
//  第 264 轮：确定性队列调度（1 文件 / 6 能力，本体 Graphics/Compute）
//  oracle：tools/round264_oracle.py
//  就绪任务按优先级降序，同优先级按注册序；成环返回 false。
// ============================================================================
#include "../ASL/Graphics/Compute/QueueScheduler.h"

void TestRound264()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体264 / 调度语义对拍");
    for (const auto& c : Qs264Cases)
    {
        QueueScheduler scheduler;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                got = scheduler.Add(static_cast<UInt32>(op.a), static_cast<UInt32>(op.b),
                                    static_cast<UInt32>(op.c)) ? 1 : 0;
                break;
            case 1:
                got = scheduler.Schedule()
                    ? static_cast<Int64>(scheduler.ScheduledCount()) : 0;
                break;
            case 2:
            {
                const UInt32 index = scheduler.OrderAt(static_cast<SizeType>(op.a));
                got = (index == QueueScheduler::NoDependency) ? -1 : static_cast<Int64>(index);
                break;
            }
            case 3: got = static_cast<Int64>(scheduler.TotalCost()); break;
            case 4: got = static_cast<Int64>(scheduler.SkipCount()); break;
            default:
            {
                const UInt32 index = scheduler.HighestPriorityIndex();
                got = (index == QueueScheduler::NoDependency) ? -1 : static_cast<Int64>(index);
                break;
            }
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体264 / 优先级、依赖与成环");
    {
        QueueScheduler scheduler;
        CHECK(scheduler.Add(1, QueueScheduler::NoDependency, 10));  // 0
        CHECK(scheduler.Add(5, QueueScheduler::NoDependency, 20));  // 1
        CHECK(scheduler.Add(1, QueueScheduler::NoDependency, 30));  // 2
        CHECK(scheduler.Add(2, 0, 40));                              // 3，依赖 0
        CHECK(scheduler.HighestPriorityIndex() == 1);
        CHECK(scheduler.Schedule());
        CHECK(scheduler.OrderAt(0) == 1);   // 优先级 5
        CHECK(scheduler.OrderAt(1) == 0);   // 同优先级，注册序
        CHECK(scheduler.OrderAt(2) == 3);   // 依赖满足后跃到 p2 之前
        CHECK(scheduler.OrderAt(3) == 2);
        CHECK(scheduler.TotalCost() == 100);
        CHECK(scheduler.SkipCount() > 0);   // 任务 3 在前几轮被跳过

        QueueScheduler cyclic;
        CHECK(cyclic.Add(1, 0, 1));   // 依赖自己 → 无就绪任务
        CHECK(!cyclic.Schedule());          // 自依赖 → 无就绪任务
        CHECK(cyclic.ScheduledCount() == 0);
        CHECK(cyclic.OrderAt(0) == QueueScheduler::NoDependency);

        QueueScheduler empty;
        CHECK(empty.Schedule());
        CHECK(empty.ScheduledCount() == 0);
        CHECK(empty.HighestPriorityIndex() == QueueScheduler::NoDependency);
    }
}
