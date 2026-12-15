// ============================================================================
//  第 313 轮：CSR 转置 / 网格拓扑（边表 / 边界 / 非流形 / 连通分量）
//  测试内用显式转置矩阵与朴素分组语义对拍。
// ============================================================================
#include "../ASL/Numerics/SparseKernels.h"
#include "../ASL/Graphics/MeshTopology.h"

#include <cmath>
#include <vector>

void TestRound313()
{
    using namespace ::ASL;
    using Numerics::SparseKernels;
    using Graphics::MeshTopology;
    using Graphics::MeshEdge;

    CHECK_SECTION("Numerics313 / CSR 转置结构与 SpMV 等价");
    {
        const Float64 values[6] = {1.0, 2.0, 3.0, 4.0, 5.0, -1.0};
        const UInt32 columns[6] = {1, 3, 0, 2, 4, 1};
        const UInt64 rowPtr[5] = {0, 2, 2, 5, 6};
        std::vector<Float64> transposedValues;
        std::vector<UInt32> transposedColumns;
        std::vector<UInt64> transposedRowPtr;
        CHECK(SparseKernels::TransposeCsr(values, columns, rowPtr, 4, 5,
                                          transposedValues, transposedColumns,
                                          transposedRowPtr));
        CHECK(transposedValues.size() == 6u);
        CHECK(transposedColumns.size() == 6u);
        CHECK(transposedRowPtr.size() == 6u);
        const UInt64 expectedRowPtr[6] = {0, 1, 3, 4, 5, 6};
        for (int i = 0; i < 6; ++i)
        {
            CHECK(transposedRowPtr[static_cast<SizeType>(i)]
                  == expectedRowPtr[static_cast<SizeType>(i)]);
        }
        // A^T 的行 1 来自原矩阵列 1：原 (0,1)=1、(3,1)=-1，按行升序。
        CHECK(transposedValues[1] == 1.0);
        CHECK(transposedColumns[1] == 0u);
        CHECK(transposedValues[2] == -1.0);
        CHECK(transposedColumns[2] == 3u);

        UInt64 nnz = 0;
        CHECK(SparseKernels::NonZeros(transposedRowPtr.data(), 5, nnz));
        CHECK(nnz == 6ull);

        const Float64 x[4] = {1.0, 2.0, 3.0, 4.0};
        Float64 direct[5] = {};
        Float64 materialized[5] = {};
        CHECK(SparseKernels::SpMVTranspose(values, columns, rowPtr, 4, 5, x, direct));
        CHECK(SparseKernels::SpMV(transposedValues.data(), transposedColumns.data(),
                                  transposedRowPtr.data(), 5, 4, x, materialized));
        for (int i = 0; i < 5; ++i)
        {
            CHECK(std::fabs(direct[i] - materialized[i]) <= 1.0e-12);
        }

        // 非法列号：失败且输出清空。
        const UInt32 badColumns[6] = {1, 5, 0, 2, 4, 1};
        CHECK(!SparseKernels::TransposeCsr(values, badColumns, rowPtr, 4, 5,
                                           transposedValues, transposedColumns,
                                           transposedRowPtr));
        CHECK(transposedValues.empty());
        CHECK(transposedColumns.empty());
        CHECK(transposedRowPtr.empty());
        CHECK(!SparseKernels::TransposeCsr(nullptr, columns, rowPtr, 4, 5,
                                           transposedValues, transposedColumns,
                                           transposedRowPtr));
        CHECK(!SparseKernels::TransposeCsr(values, columns, rowPtr, 0, 5,
                                           transposedValues, transposedColumns,
                                           transposedRowPtr));
    }

    CHECK_SECTION("Graphics313 / 边表、边界边与连通分量");
    {
        // 4×4 顶点网格：9 个四边形 → 18 个三角形。
        constexpr UInt32 Grid = 4;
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
        std::vector<MeshEdge> edges;
        CHECK(MeshTopology::BuildEdges(indices, cursor / 3, edges) == cursor);
        CHECK(edges.size() == cursor);
        // 边表有序。
        for (SizeType i = 1; i < edges.size(); ++i)
        {
            const bool ordered = edges[i - 1].First < edges[i].First
                || (edges[i - 1].First == edges[i].First
                    && (edges[i - 1].Second < edges[i].Second
                        || (edges[i - 1].Second == edges[i].Second
                            && edges[i - 1].Triangle <= edges[i].Triangle)));
            CHECK(ordered);
        }
        SizeType boundary = 0;
        SizeType nonManifold = 0;
        CHECK(MeshTopology::ClassifyEdges(edges, boundary, nonManifold));
        CHECK(boundary == 12u);          // 4×4 网格周长 12 条边
        CHECK(nonManifold == 0u);
        CHECK(MeshTopology::CountComponents(Grid * Grid, indices, cursor / 3) == 1u);
    }

    CHECK_SECTION("Graphics313 / 非流形边与多连通分量");
    {
        // 三个三角形共享无向边 (0,1)。
        const UInt32 shared[9] = {0, 1, 2, 0, 1, 3, 1, 0, 4};
        std::vector<MeshEdge> edges;
        CHECK(MeshTopology::BuildEdges(shared, 3, edges) == 9u);
        SizeType boundary = 0;
        SizeType nonManifold = 0;
        CHECK(MeshTopology::ClassifyEdges(edges, boundary, nonManifold));
        CHECK(nonManifold == 1u);
        CHECK(boundary == 6u);
        CHECK(MeshTopology::CountComponents(5, shared, 3) == 1u);

        // 网格 + 一个完全独立的三角形（顶点 16..18）。
        constexpr UInt32 Grid = 3;
        UInt32 indices[(Grid - 1) * (Grid - 1) * 6 + 3] = {};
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
        indices[cursor++] = 16;
        indices[cursor++] = 17;
        indices[cursor++] = 18;
        CHECK(MeshTopology::CountComponents(19, indices, cursor / 3) == 2u);

        // 非法输入。
        std::vector<MeshEdge> emptyEdges;
        CHECK(MeshTopology::BuildEdges(nullptr, 3, emptyEdges) == 0u);
        CHECK(emptyEdges.empty());
        CHECK(!MeshTopology::ClassifyEdges(emptyEdges, boundary, nonManifold));
        const UInt32 badIndex[3] = {0, 1, 99};
        CHECK(MeshTopology::CountComponents(3, badIndex, 1) == 0u);
        CHECK(MeshTopology::CountComponents(0, indices, 1) == 0u);
    }
}
