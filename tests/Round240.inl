// ============================================================================
//  第 240 轮：GPU 派发策略（1 文件 / 4 能力，本体 Graphics/Compute）
//  oracle：tools/round240_oracle.py
//  确定性策略：1D 取建议线程数；2D 让 Y 吃满线程预算但不超过问题高度。
// ============================================================================
#include "../ASL/Graphics/Compute/DispatchPolicy.h"

void TestRound240()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    constexpr ComputeLimits defaultLimits;
    constexpr DispatchDecision oneDimensional = PlanDispatch1D(1024, 256, defaultLimits);
    static_assert(oneDimensional.LocalX == 256);
    static_assert(oneDimensional.Dispatch.GroupsX == 4);
    static_assert(!oneDimensional.NeedsBoundsCheck);
    static_assert(oneDimensional.IsValid);

    constexpr DispatchDecision twoDimensional = PlanDispatch2D(1920, 1080, 16, defaultLimits);
    static_assert(twoDimensional.LocalX == 16);
    static_assert(twoDimensional.LocalY == 64);
    static_assert(twoDimensional.Dispatch.GroupsX == 120);
    static_assert(twoDimensional.NeedsBoundsCheck);   // 1080 不是 64 的倍数

    CHECK_SECTION("本体240 / 派发决策对拍");
    for (const auto& c : DpCases)
    {
        ComputeLimits limits;
        limits.MaxThreadsPerGroup = static_cast<UInt32>(c.maxThreads);
        limits.MaxGroupsPerDimension = static_cast<UInt32>(c.maxGroups);
        const DispatchDecision decision = (c.kind == 0)
            ? PlanDispatch1D(static_cast<UInt64>(c.width), static_cast<UInt32>(c.preferred),
                             limits)
            : PlanDispatch2D(static_cast<UInt64>(c.width), static_cast<UInt64>(c.height),
                             static_cast<UInt32>(c.preferred), limits);
        CHECK(static_cast<int>(decision.LocalX) == c.localX);
        CHECK(static_cast<int>(decision.LocalY) == c.localY);
        CHECK(static_cast<int>(decision.Dispatch.GroupsX) == c.groupsX);
        CHECK(static_cast<int>(decision.Dispatch.GroupsY) == c.groupsY);
        CHECK((decision.NeedsBoundsCheck ? 1 : 0) == c.bounds);
        CHECK((decision.IsValid ? 1 : 0) == c.valid);
        CHECK(static_cast<long long>(decision.Covered) == c.covered);
    }

    CHECK_SECTION("本体240 / 边界与夹取");
    {
        ComputeLimits limits;
        limits.MaxThreadsPerGroup = 64;
        limits.MaxGroupsPerDimension = 8;

        // 建议值超过上限时夹到 64；1000/64=16 组，超过 8 组上限 → 非法但仍给出组数
        const DispatchDecision clamped = PlanDispatch1D(1000, 1024, limits);
        CHECK(clamped.LocalX == 64);
        CHECK(clamped.Dispatch.GroupsX == 16);
        CHECK(!clamped.IsValid);
        CHECK(clamped.NeedsBoundsCheck);

        // 建议值为 0 → 使用默认 256，但夹到 64
        const DispatchDecision defaulted = PlanDispatch1D(64, 0, limits);
        CHECK(defaulted.LocalX == 64);
        CHECK(!defaulted.NeedsBoundsCheck);
        CHECK(defaulted.IsValid);

        // 空问题：组数 0、非法、不越界
        const DispatchDecision empty = PlanDispatch1D(0, 0, limits);
        CHECK(empty.Dispatch.GroupsX == 0);
        CHECK(!empty.IsValid);
        CHECK(empty.Covered == 0);
        CHECK(!empty.NeedsBoundsCheck);

        // 窄高度：Y 不超过高度
        const DispatchDecision narrow = PlanDispatch2D(100, 10, 32, defaultLimits);
        CHECK(narrow.LocalX == 32);
        CHECK(narrow.LocalY == 10);
        CHECK(narrow.Dispatch.GroupsY == 1);
        CHECK(narrow.NeedsBoundsCheck);
        CHECK(narrow.Covered == 128 * 10);
    }
}
