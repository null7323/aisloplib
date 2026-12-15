// ============================================================================
//  第 272 轮：表达式编译器 / CSR 稀疏内核 / 视锥剔除 / 数组扫描经典题
//  oracle：tools/round272_oracle.py（表达式求值与四道数组题）。
//  稀疏内核与视锥用测试内独立实现（稠密矩阵 / 角点裁剪空间判定）对拍。
// ============================================================================
#include "../ASL/CodeDom/ExpressionCompiler.h"
#include "../ASL/Numerics/SparseKernels.h"
#include "../ASL/Graphics/Frustum.h"
#include "../Extension/Algorithms/ArraySweepClassics.h"

#include <cmath>

namespace
{
    /// <summary>浮点近似比较（相对 + 绝对）。</summary>
    bool NearlyEqual272(double actual, double expected, double tolerance = 1.0e-12)
    {
        const double difference = std::fabs(actual - expected);
        const double scale = 1.0 + std::fabs(expected);
        return difference <= tolerance * scale;
    }

    /// <summary>角点裁剪空间判定（视锥测试的独立 oracle）。</summary>
    ::ASL::Graphics::FrustumContainment CornerContainment272(
        const ::ASL::Float32* matrix, const ::ASL::Graphics::BvhAabb& box, bool& nearBoundary)
    {
        using ::ASL::Graphics::FrustumContainment;
        nearBoundary = false;
        bool allInside = true;
        bool anyOutsidePlane = false;
        for (int plane = 0; plane < 6; ++plane)
        {
            bool allOutside = true;
            for (int corner = 0; corner < 8; ++corner)
            {
                const ::ASL::Float32 x = (corner & 1) ? box.Max[0] : box.Min[0];
                const ::ASL::Float32 y = (corner & 2) ? box.Max[1] : box.Min[1];
                const ::ASL::Float32 z = (corner & 4) ? box.Max[2] : box.Min[2];
                const ::ASL::Float32 cx = matrix[0] * x + matrix[1] * y + matrix[2] * z + matrix[3];
                const ::ASL::Float32 cy = matrix[4] * x + matrix[5] * y + matrix[6] * z + matrix[7];
                const ::ASL::Float32 cz = matrix[8] * x + matrix[9] * y + matrix[10] * z + matrix[11];
                const ::ASL::Float32 cw = matrix[12] * x + matrix[13] * y + matrix[14] * z
                    + matrix[15];
                ::ASL::Float32 values[6] = {cx + cw, cw - cx, cy + cw, cw - cy, cz + cw, cw - cz};
                const ::ASL::Float32 value = values[plane];
                if (std::fabs(value) < 1.0e-4f)
                {
                    nearBoundary = true;
                }
                if (value >= 0.0f)
                {
                    allOutside = false;
                }
                if (value < 0.0f)
                {
                    allInside = false;
                }
            }
            if (allOutside)
            {
                anyOutsidePlane = true;
            }
        }
        if (anyOutsidePlane)
        {
            return FrustumContainment::Outside;
        }
        return allInside ? FrustumContainment::Inside : FrustumContainment::Intersecting;
    }

    /// <summary>行优先透视矩阵（列向量约定，OpenGL 裁剪空间）。</summary>
    void MakePerspective272(::ASL::Float32* matrix, ::ASL::Float32 f, ::ASL::Float32 aspect,
                            ::ASL::Float32 nearPlane, ::ASL::Float32 farPlane)
    {
        for (int i = 0; i < 16; ++i) { matrix[i] = 0.0f; }
        matrix[0] = f / aspect;
        matrix[5] = f;
        matrix[10] = (farPlane + nearPlane) / (nearPlane - farPlane);
        matrix[11] = (2.0f * farPlane * nearPlane) / (nearPlane - farPlane);
        matrix[14] = -1.0f;
    }
}  // namespace

void TestRound272()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using CodeDom::CompiledExpression;
    using CodeDom::ExpressionDiagnostic;
    using CodeDom::ExpressionInstruction;
    using CodeDom::ExpressionOpCode;
    using Numerics::SparseKernels;
    using Graphics::Frustum;
    using Graphics::FrustumContainment;
    using Graphics::BvhAabb;
    using Algorithms::ArraySweepClassics;

    CHECK_SECTION("CodeDom272 / 表达式求值（Python eval 对拍）");
    {
        const StringView names[3] = {StringView("x"), StringView("y"), StringView("z")};
        for (const auto& c : Round272ExpressionCases)
        {
            CompiledExpression compiled;
            ExpressionDiagnostic diagnostic;
            const bool ok = CompiledExpression::Compile(
                StringView(c.Text), names, 3, compiled, diagnostic);
            CHECK(ok);
            if (!ok)
            {
                continue;
            }
            CHECK(compiled.VariableCount() == 3);
            const Float64 values[3] = {c.X, c.Y, c.Z};
            Float64 result = 0.0;
            CHECK(compiled.Evaluate(values, 3, result, diagnostic));
            CHECK(NearlyEqual272(result, c.Expected));
            CHECK(compiled.MaxStackDepth() >= 1);
            CHECK(!compiled.Instructions().empty());
        }
    }

    CHECK_SECTION("CodeDom272 / 常量折叠与指令序列");
    {
        CompiledExpression compiled;
        ExpressionDiagnostic diagnostic;
        CHECK(CompiledExpression::Compile(StringView("2*3+4"), nullptr, 0, compiled, diagnostic));
        CHECK(compiled.Instructions().size() == 1u);
        CHECK(compiled.Instructions()[0].Op == ExpressionOpCode::PushConstant);
        CHECK(compiled.Constants().size() == 1u);
        CHECK(NearlyEqual272(compiled.Constants()[0], 10.0));
        CHECK(compiled.MaxStackDepth() == 1u);
        Float64 result = 0.0;
        CHECK(compiled.Evaluate(nullptr, 0, result, diagnostic));
        CHECK(NearlyEqual272(result, 10.0));

        const StringView names[1] = {StringView("x")};
        CHECK(CompiledExpression::Compile(StringView("x+1"), names, 1, compiled, diagnostic));
        CHECK(compiled.Instructions().size() == 3u);
        CHECK(compiled.Instructions()[0].Op == ExpressionOpCode::LoadVariable);
        CHECK(compiled.Instructions()[0].Operand == 0u);
        CHECK(compiled.Instructions()[1].Op == ExpressionOpCode::PushConstant);
        CHECK(compiled.Instructions()[2].Op == ExpressionOpCode::Add);
        CHECK(compiled.MaxStackDepth() == 2u);

        // 括号内的常量子树先折叠，但变量部分保留。
        CHECK(CompiledExpression::Compile(StringView("x*(1+2)"), names, 1, compiled, diagnostic));
        CHECK(compiled.Instructions().size() == 3u);
        CHECK(compiled.Constants().size() == 1u);
        CHECK(NearlyEqual272(compiled.Constants()[0], 3.0));
        const Float64 two = 2.0;
        CHECK(compiled.Evaluate(&two, 1, result, diagnostic));
        CHECK(NearlyEqual272(result, 6.0));

        // 常量池去重：1 出现三次只保留一份。
        CHECK(CompiledExpression::Compile(StringView("x+1+1+1"), names, 1, compiled, diagnostic));
        CHECK(compiled.Constants().size() == 1u);
        CHECK(NearlyEqual272(compiled.Constants()[0], 1.0));

        // 一元加号不产生指令，取模按 fmod。
        CHECK(CompiledExpression::Compile(StringView("+7%4"), nullptr, 0, compiled, diagnostic));
        CHECK(compiled.Instructions().size() == 1u);
        CHECK(compiled.Evaluate(nullptr, 0, result, diagnostic));
        CHECK(NearlyEqual272(result, 3.0));

        // 注释按空白处理。
        CHECK(CompiledExpression::Compile(StringView("2 /* two */ * 3"), nullptr, 0,
                                          compiled, diagnostic));
        CHECK(NearlyEqual272(compiled.Constants()[0], 6.0));
    }

    CHECK_SECTION("CodeDom272 / 编译与求值错误路径");
    {
        CompiledExpression compiled;
        ExpressionDiagnostic diagnostic;
        CHECK(!CompiledExpression::Compile(StringView(""), nullptr, 0, compiled, diagnostic));
        CHECK(diagnostic.Message.Length() > 0);

        CHECK(!CompiledExpression::Compile(StringView("q+1"), nullptr, 0, compiled, diagnostic));
        CHECK(StringView(diagnostic.Message) == StringView("未知变量"));

        CHECK(!CompiledExpression::Compile(StringView("(1+2"), nullptr, 0, compiled, diagnostic));
        CHECK(!CompiledExpression::Compile(StringView("1+2)"), nullptr, 0, compiled, diagnostic));
        CHECK(!CompiledExpression::Compile(StringView("1 2"), nullptr, 0, compiled, diagnostic));
        CHECK(!CompiledExpression::Compile(StringView("$"), nullptr, 0, compiled, diagnostic));

        // 常量除零在编译期拒绝。
        CHECK(!CompiledExpression::Compile(StringView("1/0"), nullptr, 0, compiled, diagnostic));
        CHECK(diagnostic.Message.Length() > 0);

        // 运行时除零。
        const StringView names[1] = {StringView("x")};
        CHECK(CompiledExpression::Compile(StringView("10/x"), names, 1, compiled, diagnostic));
        Float64 result = 0.0;
        const Float64 zero = 0.0;
        CHECK(!compiled.Evaluate(&zero, 1, result, diagnostic));
        CHECK(diagnostic.Message.Length() > 0);
        const Float64 five = 5.0;
        CHECK(compiled.Evaluate(&five, 1, result, diagnostic));
        CHECK(NearlyEqual272(result, 2.0));

        // 变量值不足。
        CHECK(!compiled.Evaluate(nullptr, 0, result, diagnostic));

        // 嵌套过深。
        String deep;
        for (int i = 0; i < 200; ++i) { deep.Append('('); }
        deep.Append("1");
        for (int i = 0; i < 200; ++i) { deep.Append(')'); }
        CHECK(!CompiledExpression::Compile(StringView(deep), nullptr, 0, compiled, diagnostic));

        // 节点过多。
        String lengthy;
        for (int i = 0; i < 1200; ++i)
        {
            if (i != 0) { lengthy.Append('+'); }
            lengthy.Append('1');
        }
        CHECK(!CompiledExpression::Compile(StringView(lengthy), nullptr, 0, compiled, diagnostic));
        CHECK(diagnostic.Message.Length() > 0);
    }

    CHECK_SECTION("Numerics272 / CSR SpMV 与转置");
    {
        const Float64 values[6] = {1.0, 2.0, 3.0, 4.0, 5.0, -1.0};
        const UInt32 columns[6] = {1, 3, 0, 2, 4, 1};
        const UInt64 rowPtr[5] = {0, 2, 2, 5, 6};
        const Float64 x[5] = {1.0, 2.0, 3.0, 4.0, 5.0};
        Float64 y[4] = {};
        CHECK(SparseKernels::SpMV(values, columns, rowPtr, 4, 5, x, y));
        CHECK(NearlyEqual272(y[0], 10.0));
        CHECK(NearlyEqual272(y[1], 0.0));
        CHECK(NearlyEqual272(y[2], 40.0));
        CHECK(NearlyEqual272(y[3], -2.0));

        const Float64 rowVector[4] = {1.0, 2.0, 3.0, 4.0};
        Float64 transposed[5] = {};
        CHECK(SparseKernels::SpMVTranspose(values, columns, rowPtr, 4, 5,
                                           rowVector, transposed));
        CHECK(NearlyEqual272(transposed[0], 9.0));
        CHECK(NearlyEqual272(transposed[1], -3.0));
        CHECK(NearlyEqual272(transposed[2], 12.0));
        CHECK(NearlyEqual272(transposed[3], 2.0));
        CHECK(NearlyEqual272(transposed[4], 15.0));

        UInt64 nnz = 0;
        CHECK(SparseKernels::NonZeros(rowPtr, 4, nnz));
        CHECK(nnz == 6ull);
        CHECK(!SparseKernels::NonZeros(nullptr, 4, nnz));

        // 非法结构：列号越界、rowPtr 回退、空指针。
        const UInt32 badColumns[6] = {1, 5, 0, 2, 4, 1};
        CHECK(!SparseKernels::SpMV(values, badColumns, rowPtr, 4, 5, x, y));
        const UInt64 badRowPtr[5] = {0, 3, 2, 5, 6};
        CHECK(!SparseKernels::SpMV(values, columns, badRowPtr, 4, 5, x, y));
        CHECK(!SparseKernels::SpMV(nullptr, columns, rowPtr, 4, 5, x, y));
        CHECK(!SparseKernels::SpMV(values, columns, rowPtr, 4, 5, nullptr, y));
        CHECK(!SparseKernels::SpMV(values, columns, rowPtr, 4, 5, x, nullptr));
        CHECK(!SparseKernels::SpMV(values, columns, rowPtr, 0, 5, x, y));
    }

    CHECK_SECTION("Numerics272 / 稀疏×稠密");
    {
        const Float64 values[6] = {1.0, 2.0, 3.0, 4.0, 5.0, -1.0};
        const UInt32 columns[6] = {1, 3, 0, 2, 4, 1};
        const UInt64 rowPtr[5] = {0, 2, 2, 5, 6};
        const Float64 dense[10] = {
            1.0, 0.0,
            0.0, 1.0,
            2.0, 0.0,
            0.0, 2.0,
            3.0, 0.0};
        Float64 output[8] = {};
        CHECK(SparseKernels::SpMM(values, columns, rowPtr, 4, 5, dense, 2, output));
        CHECK(NearlyEqual272(output[0], 0.0));
        CHECK(NearlyEqual272(output[1], 5.0));
        CHECK(NearlyEqual272(output[2], 0.0));
        CHECK(NearlyEqual272(output[3], 0.0));
        CHECK(NearlyEqual272(output[4], 26.0));
        CHECK(NearlyEqual272(output[5], 0.0));
        CHECK(NearlyEqual272(output[6], 0.0));
        CHECK(NearlyEqual272(output[7], -1.0));
        CHECK(!SparseKernels::SpMM(values, columns, rowPtr, 4, 5, nullptr, 2, output));
        CHECK(!SparseKernels::SpMM(values, columns, rowPtr, 4, 5, dense, 0, output));
    }

    CHECK_SECTION("Numerics272 / 稀疏 vs 稠密随机对拍");
    {
        // 固定 LC G 生成 7×6 稀疏度约 1/3 的矩阵，分别走 CSR 与稠密参考。
        std::uint64_t seed = 0x9E3779B97F4A7C15ull;
        const auto next = [&seed]() -> UInt32
        {
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 17;
            return static_cast<UInt32>(seed >> 32);
        };
        constexpr SizeType Rows = 7;
        constexpr SizeType Cols = 6;
        constexpr SizeType DenseColumns = 3;
        Float64 denseMatrix[Rows * Cols] = {};
        Float64 values[Rows * Cols] = {};
        UInt32 columns[Rows * Cols] = {};
        UInt64 rowPtr[Rows + 1] = {};
        SizeType nnz = 0;
        for (SizeType row = 0; row < Rows; ++row)
        {
            rowPtr[row] = nnz;
            for (SizeType column = 0; column < Cols; ++column)
            {
                if (next() % 3u == 0)
                {
                    const Float64 value = static_cast<Float64>(next() % 21u) - 10.0;
                    denseMatrix[row * Cols + column] = value;
                    values[nnz] = value;
                    columns[nnz] = static_cast<UInt32>(column);
                    ++nnz;
                }
            }
        }
        rowPtr[Rows] = nnz;

        Float64 x[Cols] = {};
        for (SizeType i = 0; i < Cols; ++i)
        {
            x[i] = static_cast<Float64>(next() % 11u) - 5.0;
        }
        Float64 y[Rows] = {};
        CHECK(SparseKernels::SpMV(values, columns, rowPtr, Rows, Cols, x, y));
        for (SizeType row = 0; row < Rows; ++row)
        {
            Float64 reference = 0.0;
            for (SizeType column = 0; column < Cols; ++column)
            {
                reference += denseMatrix[row * Cols + column] * x[column];
            }
            CHECK(NearlyEqual272(y[row], reference));
        }

        Float64 transposed[Cols] = {};
        Float64 rowVector[Rows] = {};
        for (SizeType i = 0; i < Rows; ++i) { rowVector[i] = static_cast<Float64>(i) - 3.0; }
        CHECK(SparseKernels::SpMVTranspose(values, columns, rowPtr, Rows, Cols,
                                           rowVector, transposed));
        for (SizeType column = 0; column < Cols; ++column)
        {
            Float64 reference = 0.0;
            for (SizeType row = 0; row < Rows; ++row)
            {
                reference += denseMatrix[row * Cols + column] * rowVector[row];
            }
            CHECK(NearlyEqual272(transposed[column], reference));
        }

        Float64 denseB[Cols * DenseColumns] = {};
        for (SizeType i = 0; i < Cols * DenseColumns; ++i)
        {
            denseB[i] = static_cast<Float64>(next() % 9u) - 4.0;
        }
        Float64 product[Rows * DenseColumns] = {};
        CHECK(SparseKernels::SpMM(values, columns, rowPtr, Rows, Cols,
                                  denseB, DenseColumns, product));
        for (SizeType row = 0; row < Rows; ++row)
        {
            for (SizeType j = 0; j < DenseColumns; ++j)
            {
                Float64 reference = 0.0;
                for (SizeType column = 0; column < Cols; ++column)
                {
                    reference += denseMatrix[row * Cols + column]
                        * denseB[column * DenseColumns + j];
                }
                CHECK(NearlyEqual272(product[row * DenseColumns + j], reference));
            }
        }
    }

    CHECK_SECTION("Graphics272 / 视锥：单位矩阵与基本分类");
    {
        const Float32 identity[16] = {
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1};
        Frustum frustum;
        CHECK(frustum.BuildFromViewProjection(identity));
        CHECK(frustum.IsValid());
        for (SizeType i = 0; i < 6; ++i)
        {
            const Float32 length = std::sqrt(frustum.Plane(i).A * frustum.Plane(i).A
                                             + frustum.Plane(i).B * frustum.Plane(i).B
                                             + frustum.Plane(i).C * frustum.Plane(i).C);
            CHECK(std::fabs(length - 1.0f) <= 1.0e-5f);
        }
        BvhAabb inside = {{-0.5f, -0.5f, -0.5f}, {0.5f, 0.5f, 0.5f}};
        BvhAabb outside = {{2.0f, -0.5f, -0.5f}, {3.0f, 0.5f, 0.5f}};
        BvhAabb crossing = {{0.5f, -0.5f, -0.5f}, {1.5f, 0.5f, 0.5f}};
        CHECK(frustum.TestAabb(inside) == FrustumContainment::Inside);
        CHECK(frustum.TestAabb(outside) == FrustumContainment::Outside);
        CHECK(frustum.TestAabb(crossing) == FrustumContainment::Intersecting);
        CHECK(frustum.IntersectsAabb(crossing));
        CHECK(!frustum.IntersectsAabb(outside));

        const Float32 origin[3] = {0.0f, 0.0f, 0.0f};
        const Float32 farAway[3] = {2.0f, 0.0f, 0.0f};
        CHECK(frustum.TestSphere(origin, 0.1f) == FrustumContainment::Inside);
        CHECK(frustum.TestSphere(farAway, 0.5f) == FrustumContainment::Outside);
        CHECK(frustum.TestSphere(farAway, 1.5f) == FrustumContainment::Intersecting);
        CHECK(frustum.TestSphere(nullptr, 1.0f) == FrustumContainment::Outside);

        // 批量剔除与容量截断。
        const BvhAabb boxes[3] = {inside, outside, crossing};
        UInt32 visible[3] = {};
        CHECK(frustum.CullAabbs(boxes, 3, visible, 3) == 2);
        CHECK(visible[0] == 0u);
        CHECK(visible[1] == 2u);
        UInt32 onlyOne[1] = {};
        CHECK(frustum.CullAabbs(boxes, 3, onlyOne, 1) == 1u);
        CHECK(onlyOne[0] == 0u);
        CHECK(frustum.CullAabbs(boxes, 3, nullptr, 3) == 0);
        CHECK(frustum.CullAabbs(nullptr, 3, visible, 3) == 0);
    }

    CHECK_SECTION("Graphics272 / 视锥：透视矩阵与角点 oracle 对拍");
    {
        Float32 perspective[16];
        MakePerspective272(perspective, 1.0f, 1.5f, 1.0f, 100.0f);
        Frustum frustum;
        CHECK(frustum.BuildFromViewProjection(perspective));

        // 相机前方 / 身后 / 远处 / 侧边。
        BvhAabb inFront = {{-0.5f, -0.5f, -6.5f}, {0.5f, 0.5f, -5.5f}};
        BvhAabb behind = {{-0.5f, -0.5f, 5.5f}, {0.5f, 0.5f, 6.5f}};
        BvhAabb tooFar = {{-0.5f, -0.5f, -101.5f}, {0.5f, 0.5f, -100.5f}};
        BvhAabb side = {{40.0f, -0.5f, -5.5f}, {41.0f, 0.5f, -4.5f}};
        CHECK(frustum.TestAabb(inFront) == FrustumContainment::Inside);
        CHECK(frustum.TestAabb(behind) == FrustumContainment::Outside);
        CHECK(frustum.TestAabb(tooFar) == FrustumContainment::Outside);
        CHECK(frustum.TestAabb(side) == FrustumContainment::Outside);

        // 随机盒子与角点裁剪空间判定逐一对拍；跳过贴边样本。
        std::uint64_t seed = 0x2545F4914F6CDD1Dull;
        const auto nextUnit = [&seed]() -> Float32
        {
            seed ^= seed << 13;
            seed ^= seed >> 7;
            seed ^= seed << 17;
            return static_cast<Float32>(seed >> 32) / 4294967296.0f;
        };
        SizeType compared = 0;
        SizeType mismatches = 0;
        for (int i = 0; i < 300; ++i)
        {
            BvhAabb box;
            for (int axis = 0; axis < 3; ++axis)
            {
                const Float32 center = (nextUnit() - 0.5f) * 30.0f;
                const Float32 extent = 0.05f + nextUnit() * 2.0f;
                box.Min[axis] = center - extent;
                box.Max[axis] = center + extent;
            }
            bool nearBoundary = false;
            const FrustumContainment expected = CornerContainment272(perspective, box, nearBoundary);
            if (nearBoundary)
            {
                continue;
            }
            ++compared;
            if (frustum.TestAabb(box) != expected)
            {
                ++mismatches;
            }
        }
        CHECK(compared > 200u);
        CHECK(mismatches == 0u);

        // 退化矩阵构建失败后所有查询安全返回 Outside。
        const Float32 zeros[16] = {};
        Frustum invalid;
        CHECK(!invalid.BuildFromViewProjection(zeros));
        CHECK(!invalid.IsValid());
        CHECK(invalid.TestAabb(inFront) == FrustumContainment::Outside);
        CHECK(!invalid.IntersectsAabb(inFront));
        const Float32 center[3] = {0.0f, 0.0f, 0.0f};
        CHECK(invalid.TestSphere(center, 1.0f) == FrustumContainment::Outside);
        CHECK(invalid.Plane(0).A == 0.0f);
        CHECK(!invalid.BuildFromViewProjection(nullptr));
    }

    CHECK_SECTION("扩展272 / 最短无序子数组");
    for (const auto& c : Round272UnsortedCases)
    {
        Int32 values[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i) { values[i] = c.Values[i]; }
        CHECK(static_cast<long long>(ArraySweepClassics::ShortestUnsortedSubarray(
                  c.Count == 0 ? nullptr : values, c.Count)) == c.Expected);
    }

    CHECK_SECTION("扩展272 / 最多分块");
    for (const auto& c : Round272ChunksCases)
    {
        Int32 values[32] = {};
        for (UInt32 i = 0; i < c.Count && i < 32; ++i) { values[i] = c.Values[i]; }
        CHECK(static_cast<long long>(ArraySweepClassics::MaxChunksToSorted(
                  c.Count == 0 ? nullptr : values, c.Count)) == c.Expected);
    }

    CHECK_SECTION("扩展272 / 拼车");
    for (const auto& c : Round272CarCases)
    {
        Int32 trips[48] = {};
        for (UInt32 i = 0; i < c.Count * 3 && i < 48; ++i) { trips[i] = c.Trips[i]; }
        CHECK(ArraySweepClassics::CarPooling(
                  c.Count == 0 ? nullptr : trips, c.Count, c.Capacity) == (c.Expected != 0));
    }

    CHECK_SECTION("扩展272 / 最少加油");
    for (const auto& c : Round272RefuelCases)
    {
        Int32 stations[32] = {};
        for (UInt32 i = 0; i < c.Count * 2 && i < 32; ++i) { stations[i] = c.Stations[i]; }
        CHECK(ArraySweepClassics::MinRefuelStops(
                  c.Count == 0 ? nullptr : stations, c.Count,
                  c.StartFuel, c.Target) == c.Expected);
    }
}
