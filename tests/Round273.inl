// ============================================================================
//  第 273 轮：射线求交 / 前缀和 / 字节码度量 / 字符串贪心四题
//  oracle：tools/round273_oracle.py（字符串暴力枚举与 DP）。
//  射线与暴力平面分解对拍；前缀和与标量实现、手算向量对拍；
//  字节码度量用手工构造的 chunk 验证结构数字。
// ============================================================================
#include "../ASL/Graphics/RayIntersection.h"
#include "../ASL/Numerics/PrefixScan.h"
#include "../ASL/Scripting/BytecodeMetrics.h"
#include "../Extension/Algorithms/StringGreedyClassics.h"

#include <cmath>
#include <cstdint>
#include <vector>

namespace
{
    /// <summary>射线三角形暴力判定（平面 + 重心坐标，独立于 Möller-Trumbore）。</summary>
    bool RayTriangleBrute273(const ::ASL::Float32 origin[3], const ::ASL::Float32 direction[3],
                             const ::ASL::Float32 v0[3], const ::ASL::Float32 v1[3],
                             const ::ASL::Float32 v2[3], ::ASL::Float32 maxDistance,
                             ::ASL::Float32& distance, ::ASL::Float32& u,
                             ::ASL::Float32& v)
    {
        using ::ASL::Float32;
        const Float32 edge1[3] = {v1[0] - v0[0], v1[1] - v0[1], v1[2] - v0[2]};
        const Float32 edge2[3] = {v2[0] - v0[0], v2[1] - v0[1], v2[2] - v0[2]};
        const Float32 normal[3] = {
            edge1[1] * edge2[2] - edge1[2] * edge2[1],
            edge1[2] * edge2[0] - edge1[0] * edge2[2],
            edge1[0] * edge2[1] - edge1[1] * edge2[0]};
        const Float32 denominator = normal[0] * direction[0] + normal[1] * direction[1]
            + normal[2] * direction[2];
        if (std::fabs(denominator) < 1.0e-7f)
        {
            return false;
        }
        const Float32 offset = normal[0] * (v0[0] - origin[0])
            + normal[1] * (v0[1] - origin[1]) + normal[2] * (v0[2] - origin[2]);
        const Float32 t = offset / denominator;
        if (t < 0.0f || t > maxDistance)
        {
            return false;
        }
        const Float32 point[3] = {
            origin[0] + t * direction[0],
            origin[1] + t * direction[1],
            origin[2] + t * direction[2]};
        const Float32 relative[3] = {
            point[0] - v0[0], point[1] - v0[1], point[2] - v0[2]};
        const Float32 d00 = edge1[0] * edge1[0] + edge1[1] * edge1[1] + edge1[2] * edge1[2];
        const Float32 d01 = edge1[0] * edge2[0] + edge1[1] * edge2[1] + edge1[2] * edge2[2];
        const Float32 d11 = edge2[0] * edge2[0] + edge2[1] * edge2[1] + edge2[2] * edge2[2];
        const Float32 d20 = relative[0] * edge1[0] + relative[1] * edge1[1]
            + relative[2] * edge1[2];
        const Float32 d21 = relative[0] * edge2[0] + relative[1] * edge2[1]
            + relative[2] * edge2[2];
        const Float32 determinant = d00 * d11 - d01 * d01;
        if (std::fabs(determinant) < 1.0e-12f)
        {
            return false;
        }
        const Float32 inverse = 1.0f / determinant;
        const Float32 barycentricU = (d11 * d20 - d01 * d21) * inverse;
        const Float32 barycentricV = (d00 * d21 - d01 * d20) * inverse;
        if (barycentricU < 0.0f || barycentricV < 0.0f
            || barycentricU + barycentricV > 1.0f)
        {
            return false;
        }
        distance = t;
        u = barycentricU;
        v = barycentricV;
        return true;
    }
}  // namespace

void TestRound273()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Graphics::RayIntersection;
    using Numerics::PrefixScan;
    using Scripting::BytecodeMetrics;
    using Scripting::BytecodeMetricsReport;
    using Scripting::Instruction;
    using Scripting::OpCode;
    using Scripting::ScriptChunk;
    using Scripting::ScriptSwitchTable;
    using Algorithms::StringGreedyClassics;

    CHECK_SECTION("Graphics273 / 射线三角形");
    {
        const Float32 v0[3] = {0.0f, 0.0f, 0.0f};
        const Float32 v1[3] = {1.0f, 0.0f, 0.0f};
        const Float32 v2[3] = {0.0f, 1.0f, 0.0f};
        const Float32 origin[3] = {0.2f, 0.2f, 1.0f};
        const Float32 down[3] = {0.0f, 0.0f, -1.0f};
        Float32 distance = 0.0f;
        Float32 u = 0.0f;
        Float32 v = 0.0f;
        CHECK(RayIntersection::RayTriangle(origin, down, v0, v1, v2, 10.0f, false,
                                           distance, u, v));
        CHECK(std::fabs(distance - 1.0f) <= 1.0e-5f);
        CHECK(std::fabs(u - 0.2f) <= 1.0e-5f);
        CHECK(std::fabs(v - 0.2f) <= 1.0e-5f);

        // 命中点在三角形外、平行射线、超出最大距离。
        const Float32 outside[3] = {0.9f, 0.9f, 1.0f};
        CHECK(!RayIntersection::RayTriangle(outside, down, v0, v1, v2, 10.0f, false,
                                            distance, u, v));
        const Float32 sideways[3] = {1.0f, 0.0f, 0.0f};
        CHECK(!RayIntersection::RayTriangle(origin, sideways, v0, v1, v2, 10.0f, false,
                                            distance, u, v));
        CHECK(!RayIntersection::RayTriangle(origin, down, v0, v1, v2, 0.5f, false,
                                            distance, u, v));

        // 背面剔除：反向绕序在 cull=true 时拒绝，cull=false 命中。
        CHECK(!RayIntersection::RayTriangle(origin, down, v0, v2, v1, 10.0f, true,
                                            distance, u, v));
        CHECK(RayIntersection::RayTriangle(origin, down, v0, v2, v1, 10.0f, false,
                                           distance, u, v));

        // 退化三角形与全零方向。
        const Float32 collinear[3] = {2.0f, 0.0f, 0.0f};
        CHECK(!RayIntersection::RayTriangle(origin, down, v0, v1, collinear, 10.0f, false,
                                            distance, u, v));
        const Float32 zero[3] = {0.0f, 0.0f, 0.0f};
        CHECK(!RayIntersection::RayTriangle(origin, zero, v0, v1, v2, 10.0f, false,
                                            distance, u, v));
    }

    CHECK_SECTION("Graphics273 / 球体 / 平面 / 方向计算");
    {
        const Float32 center[3] = {0.0f, 0.0f, 0.0f};
        const Float32 origin[3] = {-2.0f, 0.0f, 0.0f};
        const Float32 forward[3] = {1.0f, 0.0f, 0.0f};
        Float32 distance = 0.0f;
        CHECK(RayIntersection::RaySphere(origin, forward, center, 1.0f, 10.0f, distance));
        CHECK(std::fabs(distance - 1.0f) <= 1.0e-5f);
        CHECK(!RayIntersection::RaySphere(origin, forward, center, 1.0f, 0.5f, distance));
        const Float32 missOrigin[3] = {-2.0f, 3.0f, 0.0f};
        CHECK(!RayIntersection::RaySphere(missOrigin, forward, center, 1.0f, 10.0f, distance));
        const Float32 inside[3] = {0.0f, 0.0f, 0.0f};
        CHECK(RayIntersection::RaySphere(inside, forward, center, 1.0f, 10.0f, distance));
        CHECK(std::fabs(distance - 1.0f) <= 1.0e-5f);

        const Float32 normal[3] = {0.0f, 0.0f, 1.0f};
        const Float32 above[3] = {0.0f, 0.0f, 2.0f};
        const Float32 down[3] = {0.0f, 0.0f, -1.0f};
        CHECK(RayIntersection::RayPlane(above, down, normal, 0.0f, 10.0f, distance));
        CHECK(std::fabs(distance - 2.0f) <= 1.0e-5f);
        CHECK(RayIntersection::RayPlane(above, down, normal, 1.0f, 10.0f, distance));
        CHECK(std::fabs(distance - 1.0f) <= 1.0e-5f);
        const Float32 parallel[3] = {1.0f, 0.0f, 0.0f};
        CHECK(!RayIntersection::RayPlane(above, parallel, normal, 0.0f, 10.0f, distance));

        const Float32 incoming[3] = {1.0f, -1.0f, 0.0f};
        const Float32 up[3] = {0.0f, 1.0f, 0.0f};
        Float32 reflected[3] = {};
        RayIntersection::Reflect(incoming, up, reflected);
        CHECK(std::fabs(reflected[0] - 1.0f) <= 1.0e-6f);
        CHECK(std::fabs(reflected[1] - 1.0f) <= 1.0e-6f);
        CHECK(std::fabs(reflected[2]) <= 1.0e-6f);

        const Float32 straightDown[3] = {0.0f, -1.0f, 0.0f};
        const Float32 straightUp[3] = {0.0f, 1.0f, 0.0f};
        Float32 refracted[3] = {};
        CHECK(RayIntersection::Refract(straightDown, straightUp, 1.0f, refracted));
        CHECK(std::fabs(refracted[1] + 1.0f) <= 1.0e-6f);
        const Float32 grazing[3] = {0.9f, -0.4358899f, 0.0f};
        CHECK(!RayIntersection::Refract(grazing, straightUp, 2.0f, refracted));
        CHECK(!RayIntersection::Refract(straightDown, straightUp, 0.0f, refracted));

        CHECK(std::fabs(RayIntersection::SchlickFresnel(1.0f, 0.04f) - 0.04f) <= 1.0e-6f);
        CHECK(std::fabs(RayIntersection::SchlickFresnel(0.0f, 0.04f) - 1.0f) <= 1.0e-6f);
        CHECK(RayIntersection::SchlickFresnel(0.5f, 0.04f) > 0.04f);
        CHECK(RayIntersection::SchlickFresnel(0.5f, 0.04f) < 1.0f);

        const Float32 v0[3] = {0.0f, 0.0f, 0.0f};
        const Float32 v1[3] = {1.0f, 0.0f, 0.0f};
        const Float32 v2[3] = {0.0f, 1.0f, 0.0f};
        Float32 triangleNormal[3] = {};
        CHECK(RayIntersection::TriangleNormal(v0, v1, v2, triangleNormal));
        CHECK(std::fabs(triangleNormal[0]) <= 1.0e-6f);
        CHECK(std::fabs(triangleNormal[1]) <= 1.0e-6f);
        CHECK(std::fabs(triangleNormal[2] - 1.0f) <= 1.0e-6f);
        const Float32 degenerate[3] = {2.0f, 0.0f, 0.0f};
        CHECK(!RayIntersection::TriangleNormal(v0, v1, degenerate, triangleNormal));
    }

    CHECK_SECTION("Graphics273 / 随机三角形与暴力实现对照");
    {
        std::uint64_t seed = 0xA24BAED4963EE407ull;
        const auto nextUnit = [&seed]() -> Float32
        {
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 17;
            return static_cast<Float32>(seed >> 32) / 4294967296.0f;
        };
        SizeType hits = 0;
        SizeType misses = 0;
        SizeType mismatches = 0;
        for (int i = 0; i < 400; ++i)
        {
            const Float32 v0[3] = {(nextUnit() - 0.5f) * 4.0f,
                                   (nextUnit() - 0.5f) * 4.0f, 0.0f};
            const Float32 v1[3] = {(nextUnit() - 0.5f) * 4.0f,
                                   (nextUnit() - 0.5f) * 4.0f, 0.0f};
            const Float32 v2[3] = {(nextUnit() - 0.5f) * 4.0f,
                                   (nextUnit() - 0.5f) * 4.0f, 0.0f};
            const Float32 origin[3] = {(nextUnit() - 0.5f) * 3.0f,
                                       (nextUnit() - 0.5f) * 3.0f, 1.0f};
            const Float32 direction[3] = {(nextUnit() - 0.5f) * 0.2f,
                                          (nextUnit() - 0.5f) * 0.2f, -1.0f};
            Float32 actualDistance = 0.0f;
            Float32 actualU = 0.0f;
            Float32 actualV = 0.0f;
            Float32 expectedDistance = 0.0f;
            Float32 expectedU = 0.0f;
            Float32 expectedV = 0.0f;
            const bool actual = RayIntersection::RayTriangle(
                origin, direction, v0, v1, v2, 10.0f, false,
                actualDistance, actualU, actualV);
            const bool expected = RayTriangleBrute273(
                origin, direction, v0, v1, v2, 10.0f, expectedDistance, expectedU, expectedV);
            if (actual != expected)
            {
                ++mismatches;
                continue;
            }
            if (actual)
            {
                ++hits;
                CHECK(std::fabs(actualDistance - expectedDistance) <= 1.0e-4f);
                CHECK(std::fabs(actualU - expectedU) <= 1.0e-4f);
                CHECK(std::fabs(actualV - expectedV) <= 1.0e-4f);
            }
            else
            {
                ++misses;
            }
        }
        CHECK(hits > 20u);
        CHECK(misses > 20u);
        CHECK(mismatches == 0u);
    }

    CHECK_SECTION("Numerics273 / 前缀和长度与同址");
    {
        const Float32 samples[9] = {1.0f, -2.0f, 3.0f, 0.5f, 4.0f, -1.0f, 2.5f, 0.0f, 7.0f};
        const SizeType sizes[7] = {1, 2, 3, 4, 5, 8, 9};
        for (SizeType size : sizes)
        {
            Float32 inclusive[9] = {};
            Float32 inclusiveSimd[9] = {};
            Float32 exclusive[9] = {};
            Float32 exclusiveSimd[9] = {};
            PrefixScan::InclusiveScan(samples, size, inclusive);
            PrefixScan::InclusiveScanSimd(samples, size, inclusiveSimd);
            PrefixScan::ExclusiveScan(samples, size, exclusive);
            PrefixScan::ExclusiveScanSimd(samples, size, exclusiveSimd);
            Float32 running = 0.0f;
            for (SizeType i = 0; i < size; ++i)
            {
                running += samples[i];
                CHECK(std::fabs(inclusive[i] - running) <= 1.0e-5f);
                CHECK(std::fabs(inclusiveSimd[i] - running) <= 1.0e-5f);
                CHECK(std::fabs(exclusive[i] - (running - samples[i])) <= 1.0e-5f);
                CHECK(std::fabs(exclusiveSimd[i] - (running - samples[i])) <= 1.0e-5f);
            }
        }

        // 同址扫描与分离缓冲结果一致。
        Float32 inPlace[9] = {1.0f, -2.0f, 3.0f, 0.5f, 4.0f, -1.0f, 2.5f, 0.0f, 7.0f};
        Float32 separate[9] = {};
        PrefixScan::InclusiveScanSimd(inPlace, 9, separate);
        PrefixScan::InclusiveScanSimd(inPlace, 9, inPlace);
        for (SizeType i = 0; i < 9; ++i)
        {
            CHECK(std::fabs(inPlace[i] - separate[i]) <= 1.0e-5f);
        }
        Float32 exclusiveInPlace[9] = {1.0f, -2.0f, 3.0f, 0.5f, 4.0f, -1.0f, 2.5f, 0.0f, 7.0f};
        Float32 exclusiveSeparate[9] = {};
        PrefixScan::ExclusiveScanSimd(exclusiveInPlace, 9, exclusiveSeparate);
        PrefixScan::ExclusiveScanSimd(exclusiveInPlace, 9, exclusiveInPlace);
        for (SizeType i = 0; i < 9; ++i)
        {
            CHECK(std::fabs(exclusiveInPlace[i] - exclusiveSeparate[i]) <= 1.0e-5f);
        }

        CHECK(PrefixScan::SimdAvailable());
    }

    CHECK_SECTION("Numerics273 / 积分图与窗口和");
    {
        const Float32 image[9] = {1, 2, 3, 4, 5, 6, 7, 8, 9};
        Float64 table[16] = {};
        CHECK(PrefixScan::SummedAreaTable(image, 3, 3, table));
        Float64 sum = 0.0;
        CHECK(PrefixScan::WindowSum(table, 3, 3, 0, 0, 2, 2, sum));
        CHECK(std::fabs(sum - 45.0) <= 1.0e-6);
        CHECK(PrefixScan::WindowSum(table, 3, 3, 1, 1, 1, 1, sum));
        CHECK(std::fabs(sum - 5.0) <= 1.0e-6);
        CHECK(PrefixScan::WindowSum(table, 3, 3, 1, 0, 2, 1, sum));
        CHECK(std::fabs(sum - 16.0) <= 1.0e-6);
        CHECK(!PrefixScan::WindowSum(table, 3, 3, 2, 0, 1, 1, sum));
        CHECK(!PrefixScan::WindowSum(table, 3, 3, 0, 0, 3, 1, sum));
        CHECK(!PrefixScan::SummedAreaTable(nullptr, 3, 3, table));
        CHECK(!PrefixScan::SummedAreaTable(image, 0, 3, table));
    }

    CHECK_SECTION("Scripting273 / 字节码度量：分支与不可达");
    {
        ScriptChunk chunk;
        chunk.Code.push_back(Instruction{OpCode::Constant, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::JumpIfFalse, 5, 0});
        chunk.Code.push_back(Instruction{OpCode::Constant, 1, 0});
        chunk.Code.push_back(Instruction{OpCode::Jump, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::Halt, 0, 0});

        BytecodeMetricsReport report;
        CHECK(BytecodeMetrics::Analyze(chunk, report));
        CHECK(report.InstructionCount == 7u);
        CHECK(report.BasicBlockCount == 5u);
        CHECK(report.BranchCount == 2u);
        CHECK(report.BackEdgeCount == 1u);
        CHECK(report.UnreachableCount == 2u);
        CHECK(report.Histogram[static_cast<SizeType>(OpCode::Constant)] == 2u);
        CHECK(report.Histogram[static_cast<SizeType>(OpCode::Halt)] == 3u);
        CHECK(BytecodeMetrics::IsJump(OpCode::JumpIfFalse));
        CHECK(BytecodeMetrics::IsJump(OpCode::Jump));
        CHECK(!BytecodeMetrics::IsJump(OpCode::Halt));

        // switch 分派：目标 0 形成回边，默认目标 3。
        ScriptChunk switched;
        switched.Code.push_back(Instruction{OpCode::Constant, 0, 0});
        switched.Code.push_back(Instruction{OpCode::SwitchJump, 0, 0});
        switched.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        switched.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        ScriptSwitchTable table;
        table.Targets.push_back(0);
        table.DefaultTarget = 3;
        switched.SwitchTables.push_back(table);
        CHECK(BytecodeMetrics::Analyze(switched, report));
        CHECK(report.InstructionCount == 4u);
        CHECK(report.BasicBlockCount == 3u);
        CHECK(report.BranchCount == 1u);
        CHECK(report.BackEdgeCount == 1u);
        CHECK(report.UnreachableCount == 0u);

        // 空块与非法目标。
        ScriptChunk empty;
        CHECK(!BytecodeMetrics::Analyze(empty, report));
        ScriptChunk invalid;
        invalid.Code.push_back(Instruction{OpCode::Jump, 99, 0});
        CHECK(!BytecodeMetrics::Analyze(invalid, report));
        ScriptChunk invalidSwitch;
        invalidSwitch.Code.push_back(Instruction{OpCode::SwitchJump, 0, 0});
        invalidSwitch.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        CHECK(!BytecodeMetrics::Analyze(invalidSwitch, report));
    }

    CHECK_SECTION("扩展273 / 划分字母区间");
    for (const auto& c : Round273PartitionCases)
    {
        CHECK(static_cast<long long>(StringGreedyClassics::PartitionLabels(
                  StringView(c.Text))) == c.Expected);
    }

    CHECK_SECTION("扩展273 / 替换后的最长重复字符");
    for (const auto& c : Round273ReplacementCases)
    {
        CHECK(static_cast<long long>(StringGreedyClassics::LongestRepeatingCharacterReplacement(
                  StringView(c.Text), c.K)) == c.Expected);
    }

    CHECK_SECTION("扩展273 / 最小窗口子序列");
    for (const auto& c : Round273WindowCases)
    {
        CHECK(static_cast<long long>(StringGreedyClassics::MinimumWindowSubsequence(
                  StringView(c.Source), StringView(c.Pattern))) == c.Expected);
    }

    CHECK_SECTION("扩展273 / 有效括号字符串");
    for (const auto& c : Round273ParenCases)
    {
        CHECK(StringGreedyClassics::ValidParenthesisString(StringView(c.Text))
              == (c.Expected != 0));
    }
}
