// ============================================================================
//  第 232 轮：GPU 工作负载规划（1 文件 / 7 能力，本体 Graphics/Compute）
//  oracle：tools/round232_oracle.py
//  全部 constexpr 整数运算；不分配、不查表、不调用驱动。
// ============================================================================
#include "../ASL/Graphics/Compute/WorkloadPlanner.h"

void TestRound232()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    constexpr TilePlan compileTimeTile = Tile1D(1000, 64);
    static_assert(compileTimeTile.TileCount == 16);
    static_assert(compileTimeTile.TailSize == 40);
    static_assert(compileTimeTile.LastTileStart == 960);
    static_assert(NextPowerOfTwo(1000) == 1024);
    static_assert(ReductionLevels(1024) == 10);
    static_assert(ScanSteps(1000) == 10);
    static_assert(MaxGroupsPerSM(256, 2048, 128, 65536) == 8);
    static_assert(OccupancyBasisPoints(512, 2048) == 2500);

    CHECK_SECTION("本体232 / 规划结果对拍");
    for (const auto& c : WpCases)
    {
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
            {
                const TilePlan plan = Tile1D(static_cast<UInt64>(op.a),
                                             static_cast<UInt32>(op.b));
                got = static_cast<Int64>(plan.TileCount) * 1000 + plan.TailSize;
                break;
            }
            case 1: got = ReductionLevels(static_cast<UInt64>(op.a)); break;
            case 2: got = static_cast<Int64>(NextPowerOfTwo(static_cast<UInt64>(op.a))); break;
            case 3: got = ScanSteps(static_cast<UInt64>(op.a)); break;
            case 4:
                got = MaxGroupsPerSM(static_cast<UInt32>(op.a), static_cast<UInt32>(op.b),
                                     static_cast<UInt64>(op.c), static_cast<UInt64>(op.d));
                break;
            case 5:
                got = OccupancyBasisPoints(static_cast<UInt32>(op.a),
                                           static_cast<UInt32>(op.b));
                break;
            default:
                got = static_cast<Int64>(TransferMicroseconds(static_cast<UInt64>(op.a),
                                                              static_cast<UInt32>(op.b)));
                break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体232 / 零值与溢出边界");
    {
        const TilePlan empty = Tile1D(0, 64);
        CHECK(empty.TileCount == 0 && empty.TailSize == 0);
        CHECK(Tile1D(100, 0).TileCount == 0);
        CHECK(NextPowerOfTwo(0) == 1);
        CHECK(NextPowerOfTwo(1) == 1);
        CHECK(ReductionLevels(0) == 0);
        CHECK(ScanSteps(0) == 0);
        CHECK(MaxGroupsPerSM(0, 2048, 0, 65536) == 0);
        CHECK(OccupancyBasisPoints(100, 0) == 0);
        CHECK(TransferMicroseconds(1000, 0) == 0);
        CHECK(NextPowerOfTwo(0xFFFFFFFFFFFFFFFEull) != 0);
    }
}
