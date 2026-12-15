// ============================================================================
//  第 243 轮：GPU 内核图（1 文件 / 6 能力，本体 Graphics/Compute）
//  oracle：tools/round243_oracle.py
//  依赖边由读写掩码推导：RAW / WAW / WAR 三类。
// ============================================================================
#include "../ASL/Graphics/Compute/KernelGraph.h"

#include <string>

namespace
{
    [[nodiscard]] std::string Round243Name(Int32 index)
    {
        return "p" + std::to_string(index);
    }
}

void TestRound243()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体243 / 依赖图对拍");
    for (const auto& c : KgCases)
    {
        KernelGraph graph;
        std::vector<SizeType> order;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                got = graph.AddPass(StringView(Round243Name(op.a)),
                                    static_cast<UInt32>(op.a),
                                    static_cast<UInt32>(op.b)) ? 1 : 0;
                break;
            case 1: got = graph.BuildOrder(order) ? 1 : 0; break;
            case 2:
                got = (op.a < static_cast<Int32>(order.size()))
                    ? static_cast<Int64>(order[static_cast<SizeType>(op.a)]) : -1;
                break;
            case 3: got = graph.HasCycle() ? 1 : 0; break;
            case 4: got = static_cast<Int64>(graph.BarrierCount(order)); break;
            case 5: got = static_cast<Int64>(graph.PassCount()); break;
            case 6: got = static_cast<Int64>(graph.ReadsOf(static_cast<SizeType>(op.a))); break;
            default: got = static_cast<Int64>(graph.WritesOf(static_cast<SizeType>(op.a))); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体243 / 重名、成环与空图");
    {
        KernelGraph graph;
        CHECK(graph.AddPass(StringView("a"), 0, 1));
        CHECK(!graph.AddPass(StringView("a"), 0, 2));   // 重名拒绝
        CHECK(!graph.AddPass(StringView(""), 0, 1));    // 空名拒绝
        CHECK(graph.PassCount() == 1);
        CHECK(!graph.HasCycle());

        KernelGraph cyclic;
        CHECK(cyclic.AddPass(StringView("writeX"), 0, 1));
        CHECK(cyclic.AddPass(StringView("writeY"), 2, 4));
        CHECK(cyclic.AddPass(StringView("readXwriteY"), 1, 4));
        CHECK(cyclic.HasCycle());
        std::vector<SizeType> untouched = {99};
        CHECK(!cyclic.BuildOrder(untouched));
        CHECK(untouched.size() == 1 && untouched[0] == 99);

        KernelGraph empty;
        std::vector<SizeType> emptyOrder;
        CHECK(empty.BuildOrder(emptyOrder));
        CHECK(emptyOrder.empty());
        CHECK(empty.BarrierCount(emptyOrder) == 0);
    }
}
