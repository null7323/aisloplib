// ============================================================================
//  第 252 轮：资源状态与屏障规划（1 文件 / 8 能力，本体 Graphics/Compute）
//  oracle：tools/round252_oracle.py
//  只读→写入却没有屏障，单独记为"冒险"，这是最容易漏的一类。
// ============================================================================
#include "../ASL/Graphics/Compute/BarrierPlanner.h"

void TestRound252()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体252 / 屏障语义对拍");
    for (const auto& c : Bp252Cases)
    {
        BarrierPlanner planner;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                planner.SetState(static_cast<UInt32>(op.a),
                                 static_cast<ResourceState>(op.b));
                break;
            case 1: got = planner.RequiresBarrier(static_cast<UInt32>(op.a),
                        static_cast<ResourceState>(op.b)) ? 1 : 0; break;
            case 2: planner.Apply(static_cast<UInt32>(op.a),
                                  static_cast<ResourceState>(op.b)); break;
            case 3: got = static_cast<Int64>(planner.BarrierCount()); break;
            case 4: got = static_cast<Int64>(planner.RedundantCount()); break;
            case 5: got = static_cast<Int64>(static_cast<UInt8>(
                        planner.StateOf(static_cast<UInt32>(op.a)))); break;
            default: got = static_cast<Int64>(planner.HazardCount()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体252 / 冒险、冗余与重置");
    {
        BarrierPlanner planner;
        // 典型帧：SRV 读取 → UAV 写入（必须屏障）→ 回到 SRV
        planner.SetState(0, ResourceState::ShaderRead);
        CHECK(planner.RequiresBarrier(0, ResourceState::UnorderedAccess));
        CHECK(planner.HazardCount() == 1);
        planner.Apply(0, ResourceState::UnorderedAccess);
        CHECK(planner.BarrierCount() == 1);
        CHECK(planner.StateOf(0) == ResourceState::UnorderedAccess);

        // 同一状态再提交 → 冗余而不是屏障
        planner.Apply(0, ResourceState::UnorderedAccess);
        CHECK(planner.BarrierCount() == 1);
        CHECK(planner.RedundantCount() == 1);

        // 只读内部迁移（Common → ShaderRead）不算冒险
        planner.SetState(1, ResourceState::Common);
        CHECK(planner.RequiresBarrier(1, ResourceState::ShaderRead));
        CHECK(planner.HazardCount() == 1);
        planner.Apply(1, ResourceState::ShaderRead);
        CHECK(planner.BarrierCount() == 2);

        // 越界资源不计数、不越界
        CHECK(!planner.RequiresBarrier(99, ResourceState::RenderTarget));
        planner.Apply(99, ResourceState::RenderTarget);
        CHECK(planner.BarrierCount() == 2);
        CHECK(planner.StateOf(99) == ResourceState::Common);

        planner.Reset();
        CHECK(planner.BarrierCount() == 0);
        CHECK(planner.RedundantCount() == 0);
        CHECK(planner.HazardCount() == 0);
        CHECK(planner.StateOf(0) == ResourceState::Common);

        // 状态分类
        CHECK(IsReadOnlyState(ResourceState::ShaderRead));
        CHECK(IsReadOnlyState(ResourceState::CopySource));
        CHECK(!IsReadOnlyState(ResourceState::CopyDest));
        CHECK(!IsReadOnlyState(ResourceState::DepthWrite));
    }
}
