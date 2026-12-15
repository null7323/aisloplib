// ============================================================================
//  第 262 轮：访存合并模型（1 文件 / 5 能力，本体 Graphics/Compute）
//  oracle：tools/round262_oracle.py
//  事务数=不同缓存行数；bank 冲突=32-不同 bank 数。
// ============================================================================
#include "../ASL/Graphics/Compute/MemoryCoalescingModel.h"

void TestRound262()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    CHECK_SECTION("本体262 / 合并模型对拍");
    for (const auto& c : Mc262Cases)
    {
        UInt32 addresses[MemoryCoalescingModel::LaneCount] = {};
        for (SizeType i = 0; i < MemoryCoalescingModel::LaneCount; ++i)
        {
            addresses[i] = static_cast<UInt32>(c.addr[i]);
        }
        CoalescingResult current;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                addresses[static_cast<UInt32>(op.a)] = static_cast<UInt32>(op.b);
                break;
            case 1:
                current = MemoryCoalescingModel::Analyze(addresses,
                    static_cast<UInt32>(op.a), static_cast<UInt32>(op.b));
                got = static_cast<Int64>(current.Transactions);
                break;
            case 2: got = static_cast<Int64>(current.EfficiencyBasisPoints); break;
            case 3: got = static_cast<Int64>(current.BankConflicts); break;
            case 4: got = static_cast<Int64>(current.RequestedBytes); break;
            default: got = static_cast<Int64>(current.DistinctLines); break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体262 / 连续访问与跨步访问");
    {
        UInt32 consecutive[MemoryCoalescingModel::LaneCount]{};
        UInt32 strided[MemoryCoalescingModel::LaneCount]{};
        UInt32 same[MemoryCoalescingModel::LaneCount]{};
        for (UInt32 i = 0; i < MemoryCoalescingModel::LaneCount; ++i)
        {
            consecutive[i] = i;
            strided[i] = i * 32;
        }
        const CoalescingResult good = MemoryCoalescingModel::Analyze(consecutive, 4, 128);
        const CoalescingResult bad = MemoryCoalescingModel::Analyze(strided, 4, 128);
        const CoalescingResult flat = MemoryCoalescingModel::Analyze(same, 4, 128);
        CHECK(good.Transactions == 1);
        CHECK(good.EfficiencyBasisPoints == 10000);
        CHECK(good.BankConflicts == 0);
        CHECK(bad.Transactions == 32);
        CHECK(bad.BankConflicts == 31);      // 步长 32*4 → 所有 lane 落在同一 bank
        CHECK(flat.Transactions == 1);
        CHECK(flat.BankConflicts == 31);     // 同一 bank 被 32 个 lane 争用
        CHECK(good.RequestedBytes == 128);
        CHECK(MemoryCoalescingModel::Analyze(nullptr).Transactions == 0);
    }
}
