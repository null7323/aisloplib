// ============================================================================
//  bench/ASL_MeshBenchmark.cpp
//  顶点法线：逐顶点扫描所有三角形 vs 一次遍历累加
//
//  用法：./build.sh meshbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 64×64 顶点网格，约 7900 个三角形；
//  * 朴素法：每个顶点重新扫描全部三角形（O(V×F)）；
//  * 累加法：一次遍历三角形，把面积加权法线加到三个顶点（O(V+F)）；
//  * 先抽样校验结果一致，再计时；只用于同机相对比较。
// ============================================================================

#include "../ASL/Graphics/TriangleMesh.h"

#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace ASL;
using namespace ASL::Graphics;

namespace
{
    using Clock = std::chrono::high_resolution_clock;

    std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    template <typename Function>
    double BestMilliseconds(Function&& function, int repetitions)
    {
        double best = 1.0e300;
        for (int i = 0; i < repetitions; ++i)
        {
            const std::uint64_t begin = NowNanoseconds();
            function();
            const std::uint64_t end = NowNanoseconds();
            const double milliseconds = static_cast<double>(end - begin) / 1.0e6;
            if (milliseconds < best) { best = milliseconds; }
        }
        return best;
    }

    /// <summary>逐顶点扫描全部三角形的朴素法线。</summary>
    void NaiveVertexNormals(const std::vector<Float32>& positions,
                            const std::vector<UInt32>& indices,
                            SizeType vertexCount, std::vector<Float32>& normals)
    {
        normals.assign(vertexCount * 3, 0.0f);
        const SizeType triangles = indices.size() / 3;
        for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
        {
            Float64 x = 0.0;
            Float64 y = 0.0;
            Float64 z = 0.0;
            for (SizeType triangle = 0; triangle < triangles; ++triangle)
            {
                const SizeType base = triangle * 3;
                if (indices[base] != vertex && indices[base + 1] != vertex
                    && indices[base + 2] != vertex)
                {
                    continue;
                }
                const Float32* p0 = positions.data() + indices[base] * 3;
                const Float32* p1 = positions.data() + indices[base + 1] * 3;
                const Float32* p2 = positions.data() + indices[base + 2] * 3;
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
        }
    }
}  // namespace

int main()
{
    constexpr UInt32 Grid = 64;
    constexpr Float32 Spacing = 0.125f;
    constexpr Float32 Half = (Grid - 1) * Spacing * 0.5f;

    std::vector<Float32> positions(Grid * Grid * 3);
    for (UInt32 y = 0; y < Grid; ++y)
    {
        for (UInt32 x = 0; x < Grid; ++x)
        {
            const SizeType index = (y * Grid + x) * 3;
            positions[index] = static_cast<Float32>(x) * Spacing - Half;
            positions[index + 1] = static_cast<Float32>(y) * Spacing - Half;
            // 轻微起伏，避免所有面法线完全共线导致退化判断失真。
            positions[index + 2] = std::sin(static_cast<Float32>(x) * 0.3f)
                * std::cos(static_cast<Float32>(y) * 0.2f) * 0.1f;
        }
    }
    std::vector<UInt32> indices;
    indices.reserve((Grid - 1) * (Grid - 1) * 6);
    for (UInt32 y = 0; y + 1 < Grid; ++y)
    {
        for (UInt32 x = 0; x + 1 < Grid; ++x)
        {
            const UInt32 i00 = y * Grid + x;
            const UInt32 i10 = y * Grid + x + 1;
            const UInt32 i01 = (y + 1) * Grid + x;
            const UInt32 i11 = (y + 1) * Grid + x + 1;
            indices.push_back(i00);
            indices.push_back(i10);
            indices.push_back(i11);
            indices.push_back(i00);
            indices.push_back(i11);
            indices.push_back(i01);
        }
    }

    TriangleMesh mesh;
    if (!mesh.Build(positions.data(), Grid * Grid, indices.data(), indices.size()))
    {
        std::printf("[meshbench] 网格构建失败\n");
        return 1;
    }

    std::vector<Float32> reference;
    std::vector<Float32> actual(Grid * Grid * 3);
    NaiveVertexNormals(positions, indices, Grid * Grid, reference);
    const SizeType degenerate = mesh.ComputeVertexNormals(actual.data());
    if (degenerate != 0)
    {
        std::printf("[meshbench] 出现退化顶点：%zu\n", static_cast<size_t>(degenerate));
        return 1;
    }
    double maxDifference = 0.0;
    for (SizeType i = 0; i < actual.size(); ++i)
    {
        const double difference = std::fabs(static_cast<double>(actual[i] - reference[i]));
        if (difference > maxDifference) { maxDifference = difference; }
    }
    if (maxDifference > 1.0e-4)
    {
        std::printf("[meshbench] 法线不一致：%.2e\n", maxDifference);
        return 1;
    }

    const double naiveMs = BestMilliseconds([&]()
    {
        NaiveVertexNormals(positions, indices, Grid * Grid, reference);
    }, 20);
    const double actualMs = BestMilliseconds([&]()
    {
        (void)mesh.ComputeVertexNormals(actual.data());
    }, 20);

    std::printf("ASL 顶点法线基准（%u 顶点，%zu 三角形）\n",
                Grid * Grid, static_cast<size_t>(indices.size() / 3));
    std::printf("--------------------------------------------------------------\n");
    std::printf("逐顶点扫描 O(V×F) : %9.3f ms   基线\n", naiveMs);
    std::printf("累加 O(V+F)       : %9.3f ms   加速 %7.1fx\n",
                actualMs, actualMs > 0.0 ? naiveMs / actualMs : 0.0);
    std::printf("最大法线差 %.2e\n", maxDifference);
    std::printf("--------------------------------------------------------------\n");
    return 0;
}
