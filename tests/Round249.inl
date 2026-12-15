// ============================================================================
//  第 249 轮：Roofline 性能模型（1 文件 / 6 能力，本体 Graphics/Compute）
//  oracle：tools/round249_oracle.py
//  下界取"算力耗时"与"带宽耗时"的较大值；两者相等判为 Balanced。
// ============================================================================
#include "../ASL/Graphics/Compute/RooflineModel.h"

void TestRound249()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics::Compute;

    constexpr RooflineResult compileTime = AnalyzeRoofline(1000000, 4000000, 10, 1000);
    static_assert(compileTime.ComputeMicroseconds == 100);
    static_assert(compileTime.MemoryMicroseconds == 4);
    static_assert(compileTime.MinimumMicroseconds == 100);   // 取较大值
    static_assert(compileTime.Bound == Bottleneck::Compute);
    static_assert(compileTime.ArithmeticIntensityMilli == 250);   // 0.25 FLOP/Byte
    static_assert(RidgePointMilli(10, 1000) == 10);

    CHECK_SECTION("本体249 / 模型语义对拍");
    for (const auto& c : Rf249Cases)
    {
        RooflineResult current;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            Int64 got = 0;
            switch (op.kind)
            {
            case 0:
                current = AnalyzeRoofline(static_cast<UInt64>(op.a),
                                          static_cast<UInt64>(op.b),
                                          static_cast<UInt32>(op.c),
                                          static_cast<UInt32>(op.d));
                break;
            case 1: got = static_cast<Int64>(current.ComputeMicroseconds); break;
            case 2: got = static_cast<Int64>(current.MemoryMicroseconds); break;
            case 3: got = static_cast<Int64>(current.MinimumMicroseconds); break;
            case 4: got = static_cast<Int64>(static_cast<UInt8>(current.Bound)); break;
            case 5: got = static_cast<Int64>(current.ArithmeticIntensityMilli); break;
            default:
                got = static_cast<Int64>(SpeedOfLightBasisPoints(
                    current.MinimumMicroseconds, static_cast<UInt64>(op.a)));
                break;
            }
            CHECK(got == op.expected);
        }
    }

    CHECK_SECTION("本体249 / 拐点与达成率");
    {
        // 高算术强度 → 算力受限；低算术强度 → 带宽受限
        const RooflineResult computeHeavy = AnalyzeRoofline(10000000, 1000, 10, 1000);
        CHECK(computeHeavy.Bound == Bottleneck::Compute);
        const RooflineResult memoryHeavy = AnalyzeRoofline(1000, 10000000, 10, 1000);
        CHECK(memoryHeavy.Bound == Bottleneck::Memory);

        // 达成率：下界 100、实测 400 → 25%
        CHECK(SpeedOfLightBasisPoints(100, 400) == 2500);
        CHECK(SpeedOfLightBasisPoints(100, 100) == 10000);
        CHECK(SpeedOfLightBasisPoints(100, 0) == 0);      // 实测为 0 不做除法

        // 零速率与零字节：不 UB，算术强度为 0
        const RooflineResult zeroRate = AnalyzeRoofline(100, 100, 0, 0);
        CHECK(zeroRate.ComputeMicroseconds == 0);
        CHECK(zeroRate.MemoryMicroseconds == 0);
        CHECK(zeroRate.Bound == Bottleneck::Balanced);
        const RooflineResult zeroBytes = AnalyzeRoofline(1000, 0, 10, 100);
        CHECK(zeroBytes.ArithmeticIntensityMilli == 0);
        CHECK(RidgePointMilli(10, 0) == 0);
    }
}
