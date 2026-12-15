// ============================================================================
//  第 255 轮：GPU 栅栏跟踪（1 文件 / 8 能力，本体 Graphics/Compute）
//  oracle：tools/round255_oracle.py
//  提交值必须单调；滞后值 = 最后提交 - GPU 已完成。
// ============================================================================
#include "../ASL/Graphics/Compute/FenceTracker.h"

void TestRound255()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体255 / 栅栏语义对拍");
    for (const auto& c : Ft255Cases)
    {
        FenceTracker tracker;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: tracker.Submit(static_cast<UInt64>(op.a)); break;
            case 1: tracker.Complete(static_cast<UInt64>(op.a)); break;
            case 2: got = tracker.IsReady(static_cast<UInt64>(op.a)) ? 1 : 0; break;
            case 3: got = static_cast<Int64>(tracker.PendingCount()); break;
            case 4: got = static_cast<Int64>(tracker.Lag()); break;
            case 5: got = static_cast<Int64>(tracker.LastSubmitted()); break;
            case 6: got = static_cast<Int64>(tracker.LastCompleted()); break;
            default: got = tracker.IsStalled(static_cast<UInt64>(op.a)) ? 1 : 0; break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体255 / 单调提交与停滞判定");
    {
        FenceTracker tracker;
        CHECK(tracker.LastSubmitted() == 0);
        CHECK(tracker.Lag() == 0);
        CHECK(!tracker.IsStalled(0));

        tracker.Submit(10);
        tracker.Submit(10);       // 重复提交被忽略
        tracker.Submit(5);        // 回退被忽略
        CHECK(tracker.LastSubmitted() == 10);
        CHECK(tracker.PendingCount() == 1);
        CHECK(tracker.IsStalled(5));
        CHECK(!tracker.IsReady(10));

        tracker.Complete(10);
        CHECK(tracker.IsReady(10));
        CHECK(tracker.IsReady(5));
        CHECK(!tracker.IsReady(11));
        CHECK(tracker.PendingCount() == 0);
        CHECK(tracker.Lag() == 0);
        CHECK(!tracker.IsStalled(0));

        // 完成值只前进不后退
        tracker.Complete(3);
        CHECK(tracker.LastCompleted() == 10);
        tracker.ClearPending();
        CHECK(tracker.LastSubmitted() == 0);
        CHECK(tracker.LastCompleted() == 10);
    }
}
