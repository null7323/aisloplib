// ============================================================================
//  第 248 轮：帧图编译（1 文件 / 11 能力，本体 Graphics/Compute）
//  oracle：tools/round248_oracle.py
//  把"依赖序 → 生命周期 → 别名 → 屏障"串成一次 Compile()。
// ============================================================================
#include "../ASL/Graphics/Compute/FrameGraph.h"

void TestRound248()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体248 / 编译结果对拍");
    for (const auto& c : Fg248Cases)
    {
        FrameGraph graph;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0: got = graph.AddResource(static_cast<UInt64>(op.a),
                                            static_cast<UInt64>(op.b),
                                            op.c != 0); break;
            case 1: got = graph.AddPass(static_cast<UInt32>(op.a),
                                        static_cast<UInt32>(op.b)); break;
            case 2: got = graph.Compile() ? 1 : 0; break;
            case 3: got = graph.IsCompiled()
                        ? static_cast<Int64>(graph.BarrierCount()) : 0; break;
            case 4: got = static_cast<Int64>(graph.PeakBytes()); break;
            case 5: got = (graph.IsCompiled() && op.a < graph.ResourceCount())
                        ? static_cast<Int64>(graph.OffsetOf(static_cast<UInt32>(op.a)))
                        : -1; break;
            case 6: got = (graph.IsCompiled() && op.a < graph.PassCount())
                        ? static_cast<Int64>(graph.OrderAt(static_cast<UInt32>(op.a)))
                        : -1; break;
            case 7: got = (graph.IsCompiled() && op.a < graph.ResourceCount())
                        ? static_cast<Int64>(graph.FirstUse(static_cast<UInt32>(op.a)))
                        : -1; break;
            case 8: got = (graph.IsCompiled() && op.a < graph.ResourceCount())
                        ? static_cast<Int64>(graph.LastUse(static_cast<UInt32>(op.a)))
                        : -1; break;
            default: got = static_cast<Int64>(graph.PassCount()); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体248 / 串行链、别名与常驻资源");
    {
        // r0 → r1 → r2 串行：三者生命周期互不重叠，可全部复用偏移 0
        FrameGraph chain;
        CHECK(chain.AddResource(256, 16) == 0);
        CHECK(chain.AddResource(256, 16) == 1);
        CHECK(chain.AddResource(256, 16) == 2);
        CHECK(chain.AddPass(0, 1) == 0);      // 写 r0
        CHECK(chain.AddPass(1, 2) == 1);      // 读 r0 写 r1
        CHECK(chain.AddPass(2, 4) == 2);      // 读 r1 写 r2
        CHECK(chain.Compile());
        CHECK(chain.OrderAt(0) == 0);
        CHECK(chain.OrderAt(1) == 1);
        CHECK(chain.OrderAt(2) == 2);
        // 生命周期：r0=[0,1]、r1=[1,2]、r2=[2,2]。相邻两者都在同一个 pass 交接，
        // 必然重叠，所以 r1 只能独占 256；而 r2 与 r0 不相交，可以回到偏移 0。
        CHECK(chain.OffsetOf(0) == 0);
        CHECK(chain.OffsetOf(1) == 256);
        CHECK(chain.OffsetOf(2) == 0);
        CHECK(chain.PeakBytes() == 512);
        CHECK(chain.BarrierCount() == 2);
        CHECK(chain.FirstUse(0) == 0 && chain.LastUse(0) == 1);
        CHECK(chain.FirstUse(2) == 2 && chain.LastUse(2) == 2);

        // 生命周期完全不相交时才复用：两个 pass 各写各的，互不读取
        FrameGraph disjoint;
        CHECK(disjoint.AddResource(256, 16) == 0);
        CHECK(disjoint.AddResource(256, 16) == 1);
        CHECK(disjoint.AddPass(0, 1) == 0);
        CHECK(disjoint.AddPass(0, 2) == 1);
        CHECK(disjoint.Compile());
        CHECK(disjoint.FirstUse(0) == 0 && disjoint.LastUse(0) == 0);
        CHECK(disjoint.FirstUse(1) == 1 && disjoint.LastUse(1) == 1);
        CHECK(disjoint.OffsetOf(0) == 0);
        CHECK(disjoint.OffsetOf(1) == 0);     // 生命周期不重叠 → 复用
        CHECK(disjoint.PeakBytes() == 256);

        // 常驻资源贯穿整帧，跨度过大不与任何东西复用
        FrameGraph persistent;
        CHECK(persistent.AddResource(128, 16, true) == 0);
        CHECK(persistent.AddResource(128, 16, false) == 1);
        CHECK(persistent.AddPass(0, 1) == 0);
        CHECK(persistent.AddPass(0, 2) == 1);
        CHECK(persistent.Compile());
        CHECK(persistent.FirstUse(0) == 0);
        CHECK(persistent.LastUse(0) == 1);
        CHECK(persistent.PeakBytes() == 256);
        CHECK(persistent.OffsetOf(0) != persistent.OffsetOf(1));

        // 成环：Compile 返回 false，且不留下半成品结果
        FrameGraph cyclic;
        CHECK(cyclic.AddResource(64, 16) == 0);
        CHECK(cyclic.AddResource(64, 16) == 1);
        CHECK(cyclic.AddPass(1, 2) == 0);
        CHECK(cyclic.AddPass(2, 1) == 1);
        CHECK(!cyclic.Compile());
        CHECK(!cyclic.IsCompiled());
        CHECK(cyclic.PeakBytes() == 0);
    }
}
