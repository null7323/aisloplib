// ============================================================================
//  第 136 轮：多核 MESI 缓存一致性模拟器
//  每个用例的统计值都按教科书状态表（Solihin 第 7 章）逐步手工推演，
//  断言的是**精确计数**而非方向性判断——状态迁移与总线流量全锁定。
// ============================================================================
#include "../ASL/Hardware/MesiCoherence.h"

namespace Round136Detail
{
    using Hardware::MesiCoherence;
    using Hardware::MesiState;
    using Hardware::MesiStatistics;

    /// <summary>累计两个统计快照的差值（便于分步断言）。</summary>
    struct MesiDelta final
    {
        UInt64 ReadHits;
        UInt64 ReadMisses;
        UInt64 WriteHits;
        UInt64 WriteMisses;
        UInt64 BusReads;
        UInt64 BusReadExclusive;
        UInt64 BusUpgrades;
        UInt64 Writebacks;
        UInt64 Invalidations;
        UInt64 Evictions;
        UInt64 SharedTransfers;

        explicit MesiDelta(const MesiStatistics& before, const MesiStatistics& after)
            : ReadHits(after.ReadHits - before.ReadHits)
            , ReadMisses(after.ReadMisses - before.ReadMisses)
            , WriteHits(after.WriteHits - before.WriteHits)
            , WriteMisses(after.WriteMisses - before.WriteMisses)
            , BusReads(after.BusReads - before.BusReads)
            , BusReadExclusive(after.BusReadExclusive - before.BusReadExclusive)
            , BusUpgrades(after.BusUpgrades - before.BusUpgrades)
            , Writebacks(after.Writebacks - before.Writebacks)
            , Invalidations(after.Invalidations - before.Invalidations)
            , Evictions(after.Evictions - before.Evictions)
            , SharedTransfers(after.SharedTransfers - before.SharedTransfers)
        {
        }
    };

    // ------------------------------------------------------------------
    //  冷读独占 + 双核共享迁移 + S 写升级 + M 写静默
    // ------------------------------------------------------------------

    inline void TestMesiSharingAndUpgrade()
    {
        MesiCoherence mesi(2, 4);
        CHECK(mesi.CoreCount() == 2);
        CHECK(mesi.LinesPerCore() == 4);

        // (a) 冷读 → E（无其他持有者），一次 BusRd
        mesi.Read(0, 10);
        CHECK(mesi.LineState(0, 10) == MesiState::Exclusive);
        CHECK(mesi.LineState(1, 10) == MesiState::Invalid);
        CHECK(mesi.Statistics().ReadMisses == 1);
        CHECK(mesi.Statistics().BusReads == 1);
        CHECK(mesi.Statistics().ReadHits == 0);

        // (b) 第二核读同地址 → BusRd 侦听使 E→S（SharedTransfers+1），双 S
        mesi.Read(1, 10);
        CHECK(mesi.LineState(0, 10) == MesiState::Shared);
        CHECK(mesi.LineState(1, 10) == MesiState::Shared);
        CHECK(mesi.Statistics().ReadMisses == 2);
        CHECK(mesi.Statistics().SharedTransfers == 1);

        // (c) S 写命中 → BusUpgr + 远端 S 失效 → M
        mesi.Write(0, 10);
        CHECK(mesi.LineState(0, 10) == MesiState::Modified);
        CHECK(mesi.LineState(1, 10) == MesiState::Invalid);
        CHECK(mesi.Statistics().WriteHits == 1);
        CHECK(mesi.Statistics().BusUpgrades == 1);
        CHECK(mesi.Statistics().Invalidations == 1);

        // (d) M 写命中：完全静默
        mesi.Write(0, 10);
        CHECK(mesi.Statistics().WriteHits == 2);
        CHECK(mesi.Statistics().BusReadExclusive == 0);
        CHECK(mesi.Statistics().BusUpgrades == 1);
        CHECK(mesi.Statistics().Writebacks == 0);

        // (e) E 读命中：状态不变
        MesiCoherence single(2, 4);
        single.Read(0, 5);
        single.Read(0, 5);
        CHECK(single.Statistics().ReadHits == 1);
        CHECK(single.LineState(0, 5) == MesiState::Exclusive);
    }

    // ------------------------------------------------------------------
    //  BusRdX：远端 M 写回 + 失效；读缺失遇 M → 共享迁移 + 写回
    // ------------------------------------------------------------------

    inline void TestMesiBusReadExclusive()
    {
        MesiCoherence mesi(2, 4);
        mesi.Read(0, 7);    // E
        mesi.Write(0, 7);   // 静默 E→M，无总线
        CHECK(mesi.Statistics().Writebacks == 0);

        // BusRdX：core0 的 M 先写回再失效，core1 直接进 M
        mesi.Write(1, 7);
        CHECK(mesi.LineState(1, 7) == MesiState::Modified);
        CHECK(mesi.LineState(0, 7) == MesiState::Invalid);
        CHECK(mesi.Statistics().WriteMisses == 1);
        CHECK(mesi.Statistics().BusReadExclusive == 1);
        CHECK(mesi.Statistics().Writebacks == 1);
        CHECK(mesi.Statistics().Invalidations == 1);
        CHECK(mesi.Statistics().BusUpgrades == 0);

        // 读缺失遇 M：写回 + 共享迁移，双方变 S（读缺失累计含第一步冷读 → 2）
        mesi.Read(0, 7);
        CHECK(mesi.LineState(0, 7) == MesiState::Shared);
        CHECK(mesi.LineState(1, 7) == MesiState::Shared);
        CHECK(mesi.Statistics().ReadMisses == 2);
        CHECK(mesi.Statistics().BusReads == 2);
        CHECK(mesi.Statistics().Writebacks == 2);
        CHECK(mesi.Statistics().SharedTransfers == 1);

        // 双 S 后写命中：走 BusUpgr（失效对端），不再 BusRdX
        mesi.Write(1, 7);
        CHECK(mesi.Statistics().BusUpgrades == 1);
        CHECK(mesi.Statistics().BusReadExclusive == 1);
        CHECK(mesi.Statistics().Invalidations == 2);
        CHECK(mesi.LineState(0, 7) == MesiState::Invalid);
    }

    // ------------------------------------------------------------------
    //  直接映射驱逐：M 驱逐写回，E/S 驱逐静默
    // ------------------------------------------------------------------

    inline void TestMesiEviction()
    {
        MesiCoherence mesi(1, 2);
        mesi.Read(0, 0);    // 槽 0 → E
        mesi.Write(0, 0);   // 静默 → M
        CHECK(mesi.Statistics().Evictions == 0);
        CHECK(mesi.Statistics().Writebacks == 0);

        // 同槽冲突（地址 2：slot = 2 mod 2 = 0）→ 驱逐 M：写回 +1
        mesi.Read(0, 2);
        CHECK(mesi.LineState(0, 0) == MesiState::Invalid);
        CHECK(mesi.LineState(0, 2) == MesiState::Exclusive);
        CHECK(mesi.Statistics().Evictions == 1);
        CHECK(mesi.Statistics().Writebacks == 1);

        // 驱逐 E 行：静默（不写回）
        mesi.Read(0, 0);
        CHECK(mesi.LineState(0, 2) == MesiState::Invalid);
        CHECK(mesi.Statistics().Evictions == 2);
        CHECK(mesi.Statistics().Writebacks == 1);

        // 驱逐 S 行：同样静默（S 数据干净）——先造一个 S，再同槽冲突
        {
            MesiCoherence shared(2, 2);
            shared.Read(0, 0);   // E
            shared.Read(1, 0);   // 双 S
            shared.Read(0, 2);   // core0 槽 0 冲突 → 驱逐 S 行（静默）
            CHECK(shared.Statistics().Evictions == 1);
            CHECK(shared.Statistics().Writebacks == 0);
            CHECK(shared.Statistics().Invalidations == 0);
            CHECK(shared.LineState(1, 0) == MesiState::Shared);  // core1 不受影响
        }

        // 核数越界折回：单核域里 core 1 == core 0，读同地址 = 读命中
        mesi.Read(1, 0);
        CHECK(mesi.Statistics().ReadHits == 1);
    }

    // ------------------------------------------------------------------
    //  多核独立地址互不干扰 + 核数取模 + Reset
    // ------------------------------------------------------------------

    inline void TestMesiIndependenceAndReset()
    {
        MesiCoherence mesi(4, 8);
        // 4 核各自读不同地址 → 各自独占 E，4 次 BusRd、无侦听副作用
        mesi.Read(0, 0);
        mesi.Read(1, 1);
        mesi.Read(2, 2);
        mesi.Read(3, 3);
        CHECK(mesi.Statistics().ReadMisses == 4);
        CHECK(mesi.Statistics().BusReads == 4);
        CHECK(mesi.Statistics().SharedTransfers == 0);
        CHECK(mesi.Statistics().Invalidations == 0);
        CHECK(mesi.LineState(0, 0) == MesiState::Exclusive);
        CHECK(mesi.LineState(3, 3) == MesiState::Exclusive);

        // 核编号越界按模折回：core 4 == core 0，读同一地址 = 读命中
        mesi.Read(4, 0);
        CHECK(mesi.Statistics().ReadHits == 1);
        CHECK(mesi.Statistics().ReadMisses == 4);

        // Reset：状态/统计全清
        mesi.Reset(2, 16);
        CHECK(mesi.CoreCount() == 2);
        CHECK(mesi.LinesPerCore() == 16);
        CHECK(mesi.Statistics().ReadMisses == 0);
        CHECK(mesi.LineState(0, 0) == MesiState::Invalid);
        mesi.Read(0, 0);
        CHECK(mesi.LineState(0, 0) == MesiState::Exclusive);
        CHECK(mesi.Statistics().ReadMisses == 1);
    }

    // ------------------------------------------------------------------
    //  长访存序列的累计统计（混合场景一次锁定）
    // ------------------------------------------------------------------

    inline void TestMesiMixedSequence()
    {
        MesiCoherence mesi(3, 4);
        // 三核轮流访问同一地址 100，逐步按状态表推演：
        // 1. R0 → 冷读 miss，BusRd，无人持有 → E
        // 2. R1 → miss，BusRd，core0 E→S（共享迁移）→ 双 S
        // 3. W2 → core2 冷写 miss，BusRdX，使 core0/core1 的 S 失效 → M
        // 4. R0 → core0 已失效，miss，BusRd，core2 M→S（写回+共享迁移）→ 双 S
        // 5. W2 → core2 S 写命中，BusUpgr，使 core0 的 S 失效 → M
        // 6. R1 → miss，BusRd，core2 M→S（写回+共享迁移）→ core1/core2 双 S
        mesi.Read(0, 100);
        mesi.Read(1, 100);
        mesi.Write(2, 100);
        mesi.Read(0, 100);
        mesi.Write(2, 100);
        mesi.Read(1, 100);

        CHECK(mesi.Statistics().ReadMisses == 4);   // 步骤 1/2/4/6
        CHECK(mesi.Statistics().ReadHits == 0);     // 全程没有读命中
        CHECK(mesi.Statistics().WriteMisses == 1);  // 步骤 3
        CHECK(mesi.Statistics().WriteHits == 1);    // 步骤 5（S 写命中走升级）
        CHECK(mesi.Statistics().BusReads == 4);     // 每次读缺失一个
        CHECK(mesi.Statistics().BusReadExclusive == 1);  // 仅步骤 3
        CHECK(mesi.Statistics().BusUpgrades == 1);  // 仅步骤 5
        // 写回：步骤 4 使 core2 的 M 写回、步骤 6 使 core2 的 M 写回 → 2
        CHECK(mesi.Statistics().Writebacks == 2);
        // 失效：步骤 3 失效 core0/core1 两个 S（2）+ 步骤 5 失效 core0（1）→ 3
        CHECK(mesi.Statistics().Invalidations == 3);
        // 共享迁移：步骤 2（E→S）+ 步骤 4（M→S）+ 步骤 6（M→S）→ 3
        CHECK(mesi.Statistics().SharedTransfers == 3);
        // 终态：步骤 6 后 core1 与 core2 都是 S，core0 在步骤 5 被失效
        CHECK(mesi.LineState(1, 100) == MesiState::Shared);
        CHECK(mesi.LineState(2, 100) == MesiState::Shared);
        CHECK(mesi.LineState(0, 100) == MesiState::Invalid);
    }
}

/// <summary>
/// 第 136 轮测试入口：MESI 缓存一致性（共享/升级/BusRdX/驱逐/复位/长序列）。
/// </summary>
inline void TestRound136()
{
    Round136Detail::TestMesiSharingAndUpgrade();
    Round136Detail::TestMesiBusReadExclusive();
    Round136Detail::TestMesiEviction();
    Round136Detail::TestMesiIndependenceAndReset();
    Round136Detail::TestMesiMixedSequence();
}
