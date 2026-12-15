// ============================================================================
//  第 312 轮：矩阵转置 / 三角形 BVH 射线 / IR 校验
//  测试内以朴素转置、全量网格遍历与手工 IR 为独立参考。
// ============================================================================
#include "../ASL/Numerics/TransposeKernels.h"
#include "../ASL/Graphics/TriangleMesh.h"
#include "../ASL/CodeDom/IrVerifier.h"

#include <cmath>
#include <vector>

void TestRound312()
{
    using namespace ::ASL;
    using Numerics::TransposeKernels;
    using Graphics::TriangleMesh;
    using Graphics::Bvh;
    using CodeDom::IrBuilder;
    using CodeDom::IrInstruction;
    using CodeDom::IrOpCode;
    using CodeDom::IrVerifier;
    using CodeDom::IrVerificationReport;

    CHECK_SECTION("Numerics312 / 转置四种实现一致");
    {
        const SizeType rowCases[5] = {1, 2, 3, 4, 5};
        const SizeType colCases[5] = {1, 7, 5, 4, 3};
        for (SizeType c = 0; c < 5; ++c)
        {
            const SizeType rows = rowCases[c];
            const SizeType cols = colCases[c];
            Float32 input[35] = {};
            for (SizeType i = 0; i < rows * cols; ++i)
            {
                input[i] = static_cast<Float32>(static_cast<Int32>(i) - 5) * 0.5f;
            }
            Float32 scalar[35] = {};
            Float32 blocked[35] = {};
            Float32 simd[35] = {};
            Float32 blockedSimd[35] = {};
            TransposeKernels::Scalar(input, rows, cols, scalar);
            TransposeKernels::Blocked(input, rows, cols, blocked, 2);
            TransposeKernels::Simd(input, rows, cols, simd);
            TransposeKernels::BlockedSimd(input, rows, cols, blockedSimd, 2);
            for (SizeType i = 0; i < rows * cols; ++i)
            {
                const SizeType row = i / cols;
                const SizeType column = i % cols;
                const SizeType transposed = column * rows + row;
                CHECK(scalar[transposed] == input[i]);
                CHECK(blocked[transposed] == input[i]);
                CHECK(simd[transposed] == input[i]);
                CHECK(blockedSimd[transposed] == input[i]);
            }
        }
        CHECK(TransposeKernels::SimdAvailable());

        Float32 sentinel[9] = {9, 9, 9, 9, 9, 9, 9, 9, 9};
        TransposeKernels::Scalar(nullptr, 3, 3, sentinel);
        TransposeKernels::Simd(sentinel, 0, 3, sentinel);
        CHECK(sentinel[0] == 9.0f);
    }

    CHECK_SECTION("Graphics312 / 三角形 BVH 与全量遍历一致");
    {
        constexpr UInt32 Grid = 6;
        Float32 positions[Grid * Grid * 3] = {};
        for (UInt32 y = 0; y < Grid; ++y)
        {
            for (UInt32 x = 0; x < Grid; ++x)
            {
                const SizeType index = (y * Grid + x) * 3;
                positions[index] = static_cast<Float32>(x) * 0.4f - 1.0f;
                positions[index + 1] = static_cast<Float32>(y) * 0.4f - 1.0f;
                positions[index + 2] = static_cast<Float32>((x * 3 + y * 5) % 4) * 0.2f;
            }
        }
        UInt32 indices[(Grid - 1) * (Grid - 1) * 6] = {};
        SizeType cursor = 0;
        for (UInt32 y = 0; y + 1 < Grid; ++y)
        {
            for (UInt32 x = 0; x + 1 < Grid; ++x)
            {
                const UInt32 i00 = y * Grid + x;
                const UInt32 i10 = y * Grid + x + 1;
                const UInt32 i01 = (y + 1) * Grid + x;
                const UInt32 i11 = (y + 1) * Grid + x + 1;
                indices[cursor++] = i00;
                indices[cursor++] = i10;
                indices[cursor++] = i11;
                indices[cursor++] = i00;
                indices[cursor++] = i11;
                indices[cursor++] = i01;
            }
        }
        TriangleMesh mesh;
        CHECK(mesh.Build(positions, Grid * Grid, indices, cursor));
        Bvh bvh;
        CHECK(mesh.BuildBvh(bvh));
        CHECK(bvh.PrimitiveCount() == mesh.TriangleCount());

        std::uint64_t seed = 0x9E3779B97F4A7C15ull;
        const auto nextUnit = [&seed]() -> Float32
        {
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 17;
            return static_cast<Float32>(seed >> 32) / 4294967296.0f;
        };
        SizeType hits = 0;
        for (int i = 0; i < 200; ++i)
        {
            const Float32 origin[3] = {(nextUnit() - 0.5f) * 4.0f,
                                       (nextUnit() - 0.5f) * 4.0f, 3.0f};
            const Float32 direction[3] = {(nextUnit() - 0.5f) * 0.3f,
                                          (nextUnit() - 0.5f) * 0.3f, -1.0f};
            const Float32 limit = (i % 3 == 0) ? 2.0f : 10.0f;
            UInt32 bruteTriangle = 0;
            Float32 bruteDistance = 0.0f;
            Float32 bruteU = 0.0f;
            Float32 bruteV = 0.0f;
            UInt32 fastTriangle = 0;
            Float32 fastDistance = 0.0f;
            Float32 fastU = 0.0f;
            Float32 fastV = 0.0f;
            const bool brute = mesh.IntersectRay(origin, direction, limit, bruteTriangle,
                                                 bruteDistance, bruteU, bruteV);
            const bool fast = mesh.IntersectRayAccelerated(
                bvh, origin, direction, limit, fastTriangle, fastDistance, fastU, fastV);
            CHECK(brute == fast);
            if (brute)
            {
                ++hits;
                CHECK(bruteTriangle == fastTriangle);
                CHECK(std::fabs(bruteDistance - fastDistance) <= 1.0e-5f);
                CHECK(std::fabs(bruteU - fastU) <= 1.0e-5f);
                CHECK(std::fabs(bruteV - fastV) <= 1.0e-5f);
            }
        }
        CHECK(hits > 20u);

        // 顺序不一致的 BVH 拒绝使用。
        Bvh wrong;
        UInt32 triangle = 0;
        Float32 distance = 0.0f;
        Float32 u = 0.0f;
        Float32 v = 0.0f;
        const Float32 origin[3] = {0.0f, 0.0f, 3.0f};
        const Float32 down[3] = {0.0f, 0.0f, -1.0f};
        CHECK(!mesh.IntersectRayAccelerated(wrong, origin, down, 10.0f, triangle,
                                            distance, u, v));
        CHECK(!mesh.IntersectRayAccelerated(bvh, nullptr, down, 10.0f, triangle,
                                            distance, u, v));
        CHECK(!mesh.IntersectRayAccelerated(bvh, origin, down, -1.0f, triangle,
                                            distance, u, v));

        TriangleMesh empty;
        Bvh emptyBvh;
        CHECK(!empty.BuildBvh(emptyBvh));
    }

    CHECK_SECTION("CodeDom312 / IR 校验：合法与非法");
    {
        // 手工 IR：避免构造器把常量加法折叠掉而改变指令形状。
        std::vector<IrInstruction> instructions(4);
        instructions[0].Op = IrOpCode::Constant;
        instructions[0].Destination = 0;
        instructions[0].Immediate = 2.0;
        instructions[1].Op = IrOpCode::Constant;
        instructions[1].Destination = 1;
        instructions[1].Immediate = 3.0;
        instructions[2].Op = IrOpCode::Add;
        instructions[2].Destination = 2;
        instructions[2].Left = 0;
        instructions[2].Right = 1;
        instructions[3].Op = IrOpCode::Return;
        instructions[3].Left = 2;
        const SizeType valueCount = 3;
        IrVerificationReport report;
        CHECK(IrVerifier::Verify(instructions, valueCount, report));
        CHECK(report.Ok);
        CHECK(report.Message.Length() == 0);
        CHECK(IrVerifier::CountBasicBlocks(instructions) == 1u);

        // 操作数越界。
        std::vector<IrInstruction> badOperand = instructions;
        badOperand[2].Left = 999;
        CHECK(!IrVerifier::Verify(badOperand, valueCount, report));
        CHECK(!report.Ok);
        CHECK(report.InvalidIndex == 2u);

        // 重复定义。
        std::vector<IrInstruction> duplicate = instructions;
        duplicate[1].Destination = duplicate[0].Destination;
        CHECK(!IrVerifier::Verify(duplicate, valueCount, report));

        // 未知操作码。
        std::vector<IrInstruction> badOpcode = instructions;
        badOpcode[0].Op = static_cast<IrOpCode>(200);
        CHECK(!IrVerifier::Verify(badOpcode, valueCount, report));

        // 跳转目标越界。
        IrBuilder flow;
        const UInt32 condition = flow.EmitConstant(1.0);
        const SizeType branch = flow.EmitBranchIfTrue(condition);
        CHECK(flow.PatchJump(branch, flow.EmitCount()));
        std::vector<IrInstruction> badTarget = flow.Instructions();
        badTarget[branch].Target = 99;
        CHECK(!IrVerifier::Verify(badTarget, flow.ValueCount(), report));
        CHECK(IrVerifier::Verify(flow.Instructions(), flow.ValueCount(), report));
        CHECK(IrVerifier::CountBasicBlocks(flow.Instructions()) == 1u);

        // 终止指令后开新块。
        IrBuilder blocks;
        const UInt32 constant = blocks.EmitConstant(0.0);
        blocks.EmitReturn(constant);
        const SizeType jump = blocks.EmitJump();
        CHECK(blocks.PatchJump(jump, 0));
        CHECK(IrVerifier::CountBasicBlocks(blocks.Instructions()) == 2u);
        CHECK(IrVerifier::Verify(blocks.Instructions(), blocks.ValueCount(), report));
    }
}
