// ============================================================================
//  第 241 轮：GPU 归约 / 扫描 / 直方图规划（1 文件 / 3 规划，本体 Graphics/Compute）
//  oracle：tools/round241_oracle.py
// ============================================================================
#include "../ASL/Graphics/Compute/ReductionPlan.h"

void TestRound241()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    constexpr ReductionPlan compileTimeReduction = PlanReduction(1024, 256, 4);
    static_assert(compileTimeReduction.Threads == 256);
    static_assert(compileTimeReduction.Groups == 1);
    static_assert(compileTimeReduction.Stages == 1);
    static_assert(!compileTimeReduction.NeedsSecondPass);
    static_assert(PlanScan(1000, 256, 4).PaddedElements == 1024);

    CHECK_SECTION("本体241 / 归约规划");
    for (const auto& c : RedCases)
    {
        const ReductionPlan plan = PlanReduction(static_cast<UInt64>(c.elements),
                                                 static_cast<UInt32>(c.tpg),
                                                 static_cast<UInt32>(c.ipt));
        CHECK(static_cast<long long>(plan.Threads) == c.threads);
        CHECK(static_cast<long long>(plan.Groups) == c.groups);
        CHECK(static_cast<int>(plan.Stages) == c.stages);
        CHECK(static_cast<long long>(plan.SharedBytes) == c.shared);
        CHECK((plan.NeedsSecondPass ? 1 : 0) == c.secondPass);
    }

    CHECK_SECTION("本体241 / 扫描规划");
    for (const auto& c : ScanCases)
    {
        const ScanPlan plan = PlanScan(static_cast<UInt64>(c.elements),
                                       static_cast<UInt32>(c.tpg),
                                       static_cast<UInt32>(c.ipt));
        CHECK(static_cast<long long>(plan.PaddedElements) == c.padded);
        CHECK(static_cast<long long>(plan.Groups) == c.groups);
        CHECK(static_cast<int>(plan.LookbackLevels) == c.levels);
        CHECK(static_cast<long long>(plan.TempBytes) == c.tempBytes);
        CHECK((plan.RequiresLookback ? 1 : 0) == c.lookback);
    }

    CHECK_SECTION("本体241 / 直方图与零尺寸");
    for (const auto& c : HistCases)
    {
        const HistogramPlan plan = PlanHistogram(static_cast<UInt32>(c.bins),
                                                 static_cast<UInt32>(c.groups),
                                                 static_cast<UInt64>(c.limit));
        CHECK(static_cast<long long>(plan.SharedBytesPerGroup) == c.shared);
        CHECK((plan.FitsSharedMemory ? 1 : 0) == c.fits);
    }
    {
        const ReductionPlan empty = PlanReduction(0, 256, 4);
        CHECK(empty.Threads == 0 && empty.Groups == 0 && empty.Stages == 0);
        CHECK(empty.SharedBytes == 1024);          // 共享内存按组大小固定
        CHECK(!empty.NeedsSecondPass);

        const ReductionPlan badGroup = PlanReduction(1000, 0, 4);
        CHECK(badGroup.Threads == 0);

        const ScanPlan emptyScan = PlanScan(0, 256, 4);
        CHECK(emptyScan.PaddedElements == 0 && emptyScan.Groups == 0);
        CHECK(emptyScan.TempBytes == 16);

        const HistogramPlan emptyHistogram = PlanHistogram(0, 1, 0);
        CHECK(emptyHistogram.SharedBytesPerGroup == 0);
        CHECK(emptyHistogram.FitsSharedMemory);
    }
}
