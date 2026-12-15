// ============================================================================
//  第 311 轮：字节码压缩 / 三地址 IR / 三维模板 / 三角网格
//  测试内独立参考实现：不可达标记、标量 7 点模板、逐顶点法线扫描。
// ============================================================================
#include "../ASL/Scripting/ChunkCompactor.h"
#include "../ASL/CodeDom/IrBuilder.h"
#include "../ASL/Numerics/Stencil.h"
#include "../ASL/Graphics/TriangleMesh.h"

#include <cmath>
#include <vector>

namespace
{
    /// <summary>标量 7 点模板参考实现。</summary>
    ::ASL::Float32 StencilReference311(const ::ASL::Float32* input, ::ASL::SizeType width,
                                       ::ASL::SizeType height, ::ASL::SizeType depth,
                                       ::ASL::SizeType x, ::ASL::SizeType y,
                                       ::ASL::SizeType z, ::ASL::Float32 center,
                                       ::ASL::Float32 neighbor)
    {
        const ::ASL::SizeType slice = width * height;
        const ::ASL::SizeType index = z * slice + y * width + x;
        ::ASL::Float32 sum = center * input[index];
        if (x > 0) { sum += neighbor * input[index - 1]; }
        if (x + 1 < width) { sum += neighbor * input[index + 1]; }
        if (y > 0) { sum += neighbor * input[index - width]; }
        if (y + 1 < height) { sum += neighbor * input[index + width]; }
        if (z > 0) { sum += neighbor * input[index - slice]; }
        if (z + 1 < depth) { sum += neighbor * input[index + slice]; }
        return sum;
    }

    /// <summary>逐顶点扫描全部三角形的朴素顶点法线（面积加权）。</summary>
    void NaiveVertexNormals311(const ::ASL::Float32* positions, ::ASL::SizeType vertexCount,
                               const ::ASL::UInt32* indices, ::ASL::SizeType triangleCount,
                               ::ASL::Float32* normals)
    {
        using namespace ::ASL;
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            Float64 x = 0.0;
            Float64 y = 0.0;
            Float64 z = 0.0;
            for (SizeType triangle = 0; triangle < triangleCount; ++triangle)
            {
                const SizeType base = triangle * 3;
                if (indices[base] != vertex && indices[base + 1] != vertex
                    && indices[base + 2] != vertex)
                {
                    continue;
                }
                const Float32* p0 = positions + indices[base] * 3;
                const Float32* p1 = positions + indices[base + 1] * 3;
                const Float32* p2 = positions + indices[base + 2] * 3;
                const Float64 e1[3] = {p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]};
                const Float64 e2[3] = {p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]};
                x += e1[1] * e2[2] - e1[2] * e2[1];
                y += e1[2] * e2[0] - e1[0] * e2[2];
                z += e1[0] * e2[1] - e1[1] * e2[0];
            }
            const Float64 length = std::sqrt(x * x + y * y + z * z);
            if (length > 0.0)
            {
                normals[vertex * 3] = static_cast<Float32>(x / length);
                normals[vertex * 3 + 1] = static_cast<Float32>(y / length);
                normals[vertex * 3 + 2] = static_cast<Float32>(z / length);
            }
            else
            {
                normals[vertex * 3] = 0.0f;
                normals[vertex * 3 + 1] = 0.0f;
                normals[vertex * 3 + 2] = 0.0f;
            }
        }
    }
}  // namespace

void TestRound311()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Scripting::ChunkCompactor;
    using Scripting::ChunkCompactionReport;
    using Scripting::Instruction;
    using Scripting::OpCode;
    using Scripting::ScriptChunk;
    using Scripting::ScriptModule;
    using Scripting::ScriptSwitchTable;
    using CodeDom::IrBuilder;
    using CodeDom::IrOpCode;
    using Numerics::Stencil;
    using Graphics::TriangleMesh;

    CHECK_SECTION("Scripting311 / 字节码压缩：分支与不可达");
    {
        ScriptChunk chunk;
        chunk.Code.push_back(Instruction{OpCode::Constant, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::JumpIfFalse, 5, 0});
        chunk.Code.push_back(Instruction{OpCode::Constant, 1, 0});
        chunk.Code.push_back(Instruction{OpCode::Jump, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::Halt, 0, 0});

        ChunkCompactionReport report;
        CHECK(ChunkCompactor::Compact(chunk, report));
        CHECK(report.Before == 7u);
        CHECK(report.After == 5u);
        CHECK(report.Removed == 2u);
        CHECK(chunk.Code.size() == 5u);
        CHECK(chunk.Code[0].Op == OpCode::Constant);
        CHECK(chunk.Code[1].Op == OpCode::JumpIfFalse);
        CHECK(chunk.Code[1].A == 4);
        CHECK(chunk.Code[2].Op == OpCode::Constant);
        CHECK(chunk.Code[3].Op == OpCode::Jump);
        CHECK(chunk.Code[3].A == 0);
        CHECK(chunk.Code[4].Op == OpCode::Halt);

        CHECK(ChunkCompactor::Compact(chunk, report));
        CHECK(report.Removed == 0u);
        CHECK(chunk.Code.size() == 5u);
    }

    CHECK_SECTION("Scripting311 / 字节码压缩：switch 表与末尾目标");
    {
        ScriptChunk chunk;
        chunk.Code.push_back(Instruction{OpCode::Constant, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::Jump, 3, 0});
        chunk.Code.push_back(Instruction{OpCode::Halt, 0, 0});      // 不可达
        chunk.Code.push_back(Instruction{OpCode::SwitchJump, 0, 0});
        chunk.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        ScriptSwitchTable table;
        table.Targets.push_back(0);
        table.Targets.push_back(4);
        table.DefaultTarget = 4;
        chunk.SwitchTables.push_back(table);

        ChunkCompactionReport report;
        CHECK(ChunkCompactor::Compact(chunk, report));
        CHECK(report.Removed == 1u);
        CHECK(chunk.Code.size() == 4u);
        CHECK(chunk.Code[1].Op == OpCode::Jump);
        CHECK(chunk.Code[1].A == 2);
        CHECK(chunk.Code[2].Op == OpCode::SwitchJump);
        CHECK(chunk.SwitchTables[0].Targets[0] == 0);
        CHECK(chunk.SwitchTables[0].Targets[1] == 3);
        CHECK(chunk.SwitchTables[0].DefaultTarget == 3);

        ScriptChunk tail;
        tail.Code.push_back(Instruction{OpCode::Jump, 3, 0});
        tail.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        tail.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        CHECK(ChunkCompactor::Compact(tail, report));
        CHECK(tail.Code.size() == 1u);
        CHECK(tail.Code[0].A == 1);

        ScriptChunk noDefault;
        noDefault.Code.push_back(Instruction{OpCode::Constant, 0, 0});
        noDefault.Code.push_back(Instruction{OpCode::SwitchJump, 0, 0});
        noDefault.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        ScriptSwitchTable noDefaultTable;
        noDefaultTable.Targets.push_back(0);
        noDefaultTable.DefaultTarget = -1;
        noDefault.SwitchTables.push_back(noDefaultTable);
        CHECK(ChunkCompactor::Compact(noDefault, report));
        CHECK(report.Removed == 0u);
        CHECK(noDefault.SwitchTables[0].DefaultTarget == -1);

        ScriptChunk invalid;
        invalid.Code.push_back(Instruction{OpCode::Jump, 99, 0});
        const SizeType before = invalid.Code.size();
        CHECK(!ChunkCompactor::Compact(invalid, report));
        CHECK(invalid.Code.size() == before);
    }

    CHECK_SECTION("Scripting311 / 模块级压缩");
    {
        ScriptModule module;
        module.Success = true;
        ScriptChunk first;
        first.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        first.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        ScriptChunk second;
        second.Code.push_back(Instruction{OpCode::Jump, 2, 0});
        second.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        second.Code.push_back(Instruction{OpCode::Halt, 0, 0});
        module.Chunks.push_back(first);
        module.Chunks.push_back(second);
        SizeType removed = 0;
        CHECK(ChunkCompactor::CompactModule(module, removed));
        CHECK(removed == 2u);
        CHECK(module.Chunks[0].Code.size() == 1u);
        CHECK(module.Chunks[1].Code.size() == 2u);
        CHECK(module.Chunks[1].Code[0].A == 1);
    }

    CHECK_SECTION("CodeDom311 / IR 常量折叠与文本化");
    {
        IrBuilder builder;
        const UInt32 two = builder.EmitConstant(2.0);
        const UInt32 three = builder.EmitConstant(3.0);
        const UInt32 product = builder.EmitBinary(IrOpCode::Multiply, two, three);
        Float64 folded = 0.0;
        CHECK(builder.TryGetConstant(product, folded));
        CHECK(std::fabs(folded - 6.0) <= 1.0e-12);
        CHECK(builder.EmitCount() == 3u);
        builder.EmitReturn(product);
        CHECK(builder.EmitCount() == 4u);
        CHECK(builder.EmitCopy(product) == product);
        CHECK(builder.EmitCopy(999) == IrBuilder::InvalidValue);

        IrBuilder divide;
        const UInt32 one = divide.EmitConstant(1.0);
        const UInt32 zero = divide.EmitConstant(0.0);
        const UInt32 quotient = divide.EmitBinary(IrOpCode::Divide, one, zero);
        Float64 value = 0.0;
        CHECK(!divide.TryGetConstant(quotient, value));
        CHECK(divide.Instructions().back().Op == IrOpCode::Divide);

        const UInt32 negated = divide.EmitNegate(one);
        CHECK(divide.TryGetConstant(negated, value));
        CHECK(std::fabs(value + 1.0) <= 1.0e-12);

        const String dump = divide.Dump();
        CHECK(dump.Length() > 0);
        CHECK(StringView(dump).IndexOf(StringView("div")) != StringView::NPos);
    }

    CHECK_SECTION("CodeDom311 / IR 死代码删除与回填");
    {
        IrBuilder builder;
        (void)builder.EmitConstant(7.0);
        const UInt32 used = builder.EmitConstant(2.0);
        const UInt32 square = builder.EmitBinary(IrOpCode::Multiply, used, used);
        builder.EmitReturn(square);
        const SizeType removed = builder.EliminateDeadCode();
        CHECK(removed == 2u);
        CHECK(builder.Instructions()[0].Op == IrOpCode::Nop);
        CHECK(builder.Instructions()[1].Op == IrOpCode::Nop);
        CHECK(builder.Instructions()[2].Op == IrOpCode::Constant);
        CHECK(builder.EliminateDeadCode() == 0u);

        IrBuilder flow;
        const UInt32 condition = flow.EmitConstant(1.0);
        const SizeType branch = flow.EmitBranchIfTrue(condition);
        const SizeType jump = flow.EmitJump();
        const SizeType target = flow.EmitCount();
        CHECK(flow.PatchJump(branch, target));
        CHECK(flow.PatchJump(jump, target));
        CHECK(flow.Instructions()[branch].Target == static_cast<Int32>(target));
        CHECK(!flow.PatchJump(0, target));
        CHECK(!flow.PatchJump(branch, target + 1));
        CHECK(flow.EmitBranchIfTrue(IrBuilder::InvalidValue)
              == static_cast<SizeType>(-1));

        const String text = flow.Dump();
        CHECK(StringView(text).IndexOf(StringView("btrue")) != StringView::NPos);
        CHECK(StringView(text).IndexOf(StringView("jmp")) != StringView::NPos);
    }

    CHECK_SECTION("Numerics311 / 三维模板四种实现一致");
    {
        constexpr SizeType Width = 5;
        constexpr SizeType Height = 4;
        constexpr SizeType Depth = 3;
        constexpr Float32 Center = -6.0f;
        constexpr Float32 Neighbor = 1.0f;
        Float32 input[Width * Height * Depth] = {};
        for (SizeType i = 0; i < Width * Height * Depth; ++i)
        {
            input[i] = static_cast<Float32>(static_cast<Int32>(i) - 10) * 0.25f;
        }
        Float32 scalar[Width * Height * Depth] = {};
        Float32 simd[Width * Height * Depth] = {};
        Float32 tiled[Width * Height * Depth] = {};
        Float32 tiledSimd[Width * Height * Depth] = {};
        Stencil::Stencil7(input, Width, Height, Depth, Center, Neighbor, scalar);
        Stencil::Stencil7Simd(input, Width, Height, Depth, Center, Neighbor, simd);
        Stencil::Stencil7Tiled(input, Width, Height, Depth, Center, Neighbor, tiled);
        Stencil::Stencil7TiledSimd(input, Width, Height, Depth, Center, Neighbor, tiledSimd);
        for (SizeType z = 0; z < Depth; ++z)
        {
            for (SizeType y = 0; y < Height; ++y)
            {
                for (SizeType x = 0; x < Width; ++x)
                {
                    const SizeType index = z * Width * Height + y * Width + x;
                    const Float32 expected = StencilReference311(
                        input, Width, Height, Depth, x, y, z, Center, Neighbor);
                    CHECK(std::fabs(scalar[index] - expected) <= 1.0e-5f);
                    CHECK(std::fabs(simd[index] - expected) <= 1.0e-5f);
                    CHECK(std::fabs(tiled[index] - expected) <= 1.0e-5f);
                    CHECK(std::fabs(tiledSimd[index] - expected) <= 1.0e-5f);
                }
            }
        }
        CHECK(Stencil::SimdAvailable());

        Float32 sentinel[4] = {9, 9, 9, 9};
        Stencil::Stencil7(nullptr, 2, 2, 1, 1.0f, 1.0f, sentinel);
        Stencil::Stencil7Simd(input, 0, 2, 1, 1.0f, 1.0f, sentinel);
        Stencil::Stencil7TiledSimd(input, 0, 2, 1, 1.0f, 1.0f, sentinel, 0, 0);
        CHECK(sentinel[0] == 9.0f);
        CHECK(sentinel[3] == 9.0f);
    }

    CHECK_SECTION("Graphics311 / 三角网格构建与法线");
    {
        const Float32 positions[9] = {
            0.0f, 0.0f, 0.0f,
            1.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f};
        const UInt32 indices[3] = {0, 1, 2};
        TriangleMesh mesh;
        CHECK(mesh.Build(positions, 3, indices, 3));
        CHECK(mesh.IsValid());
        CHECK(mesh.VertexCount() == 3u);
        CHECK(mesh.TriangleCount() == 1u);
        CHECK(std::fabs(mesh.Bounds().Min[0]) <= 1.0e-6f);
        CHECK(std::fabs(mesh.Bounds().Max[0] - 1.0f) <= 1.0e-6f);

        Float32 faceNormal[3] = {};
        CHECK(mesh.ComputeFaceNormals(faceNormal) == 0u);
        CHECK(std::fabs(faceNormal[2] - 1.0f) <= 1.0e-6f);

        Float32 vertexNormals[9] = {};
        CHECK(mesh.ComputeVertexNormals(vertexNormals) == 0u);
        for (int vertex = 0; vertex < 3; ++vertex)
        {
            CHECK(std::fabs(vertexNormals[vertex * 3]) <= 1.0e-6f);
            CHECK(std::fabs(vertexNormals[vertex * 3 + 1]) <= 1.0e-6f);
            CHECK(std::fabs(vertexNormals[vertex * 3 + 2] - 1.0f) <= 1.0e-6f);
        }

        const Float32 origin[3] = {0.2f, 0.2f, 1.0f};
        const Float32 direction[3] = {0.0f, 0.0f, -1.0f};
        UInt32 triangle = 0;
        Float32 distance = 0.0f;
        Float32 u = 0.0f;
        Float32 v = 0.0f;
        CHECK(mesh.IntersectRay(origin, direction, 10.0f, triangle, distance, u, v));
        CHECK(triangle == 0u);
        CHECK(std::fabs(distance - 1.0f) <= 1.0e-5f);
        CHECK(std::fabs(u - 0.2f) <= 1.0e-5f);
        CHECK(std::fabs(v - 0.2f) <= 1.0e-5f);
        CHECK(!mesh.IntersectRay(origin, direction, 0.5f, triangle, distance, u, v));
        const Float32 sideways[3] = {1.0f, 0.0f, 0.0f};
        CHECK(!mesh.IntersectRay(origin, sideways, 10.0f, triangle, distance, u, v));
    }

    CHECK_SECTION("Graphics311 / 退化三角形与非法输入");
    {
        const Float32 collinear[9] = {
            0.0f, 0.0f, 0.0f,
            1.0f, 0.0f, 0.0f,
            2.0f, 0.0f, 0.0f};
        const UInt32 indices[3] = {0, 1, 2};
        TriangleMesh mesh;
        CHECK(mesh.Build(collinear, 3, indices, 3));
        Float32 face[3] = {1.0f, 1.0f, 1.0f};
        CHECK(mesh.ComputeFaceNormals(face) == 1u);
        CHECK(face[0] == 0.0f);
        CHECK(face[1] == 0.0f);
        CHECK(face[2] == 0.0f);
        Float32 vertices[9] = {};
        CHECK(mesh.ComputeVertexNormals(vertices) == 3u);
        for (Float32 value : vertices) { CHECK(value == 0.0f); }

        const Float32 positions[9] = {
            0.0f, 0.0f, 0.0f,
            1.0f, 0.0f, 0.0f,
            0.0f, 1.0f, 0.0f};
        TriangleMesh invalid;
        const UInt32 badIndex[3] = {0, 1, 3};
        CHECK(!invalid.Build(positions, 3, badIndex, 3));
        CHECK(!invalid.IsValid());
        CHECK(!invalid.Build(positions, 3, indices, 2));
        CHECK(!invalid.Build(nullptr, 3, indices, 3));
        CHECK(!invalid.Build(positions, 0, indices, 3));
        CHECK(invalid.ComputeFaceNormals(nullptr) == 0u);
        const Float32 origin[3] = {0.0f, 0.0f, 1.0f};
        const Float32 down[3] = {0.0f, 0.0f, -1.0f};
        UInt32 triangle = 0;
        Float32 distance = 0.0f;
        Float32 u = 0.0f;
        Float32 v = 0.0f;
        CHECK(!invalid.IntersectRay(origin, down, 10.0f, triangle, distance, u, v));
    }

    CHECK_SECTION("Graphics311 / 网格顶点法线与扫描逐点一致");
    {
        constexpr UInt32 Grid = 5;
        Float32 positions[Grid * Grid * 3] = {};
        for (UInt32 y = 0; y < Grid; ++y)
        {
            for (UInt32 x = 0; x < Grid; ++x)
            {
                const SizeType index = (y * Grid + x) * 3;
                positions[index] = static_cast<Float32>(x) * 0.5f;
                positions[index + 1] = static_cast<Float32>(y) * 0.5f;
                positions[index + 2] = static_cast<Float32>((x + y) % 3) * 0.1f;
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
        Float32 expected[Grid * Grid * 3] = {};
        Float32 actual[Grid * Grid * 3] = {};
        NaiveVertexNormals311(positions, Grid * Grid, indices, cursor / 3, expected);
        CHECK(mesh.ComputeVertexNormals(actual) == 0u);
        for (SizeType i = 0; i < Grid * Grid * 3; ++i)
        {
            CHECK(std::fabs(actual[i] - expected[i]) <= 1.0e-4f);
        }
    }
}
