// ============================================================================
//  bench/ASL_RayBenchmark.cpp
//  Möller-Trumbore 射线三角形 vs 平面 + 重心坐标朴素实现
//
//  用法：./build.sh raybench
//
//  说明
//  --------------------------------------------------------------------------
//  * 32×32 网格 → 2048 个三角形；8192 条平行主射线；
//  * 两种实现都做全量遍历取最近命中，只比较求交本身的开销；
//  * 先逐条校验最近三角形与距离，再计时；
//  * 每项跑 3 遍取最小值，只用于同机相对比较。
// ============================================================================

#include "../ASL/Graphics/RayIntersection.h"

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

    /// <summary>平面 + 重心坐标朴素求交（与库实现独立）。</summary>
    bool RayTriangleNaive(const Float32 origin[3], const Float32 direction[3],
                          const Float32 v0[3], const Float32 v1[3], const Float32 v2[3],
                          Float32 maxDistance, Float32& distance)
    {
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
        const Float32 u = (d11 * d20 - d01 * d21) * inverse;
        const Float32 v = (d00 * d21 - d01 * d20) * inverse;
        if (u < 0.0f || v < 0.0f || u + v > 1.0f)
        {
            return false;
        }
        distance = t;
        return true;
    }
}  // namespace

int main()
{
    constexpr UInt32 Grid = 32;
    constexpr Float32 Spacing = 0.5f;
    constexpr Float32 Half = (Grid - 1) * Spacing * 0.5f;

    std::vector<Float32> vertices;
    vertices.reserve(Grid * Grid * 3);
    for (UInt32 y = 0; y < Grid; ++y)
    {
        for (UInt32 x = 0; x < Grid; ++x)
        {
            vertices.push_back(static_cast<Float32>(x) * Spacing - Half);
            vertices.push_back(static_cast<Float32>(y) * Spacing - Half);
            vertices.push_back(static_cast<Float32>((x + y) % 5) * 0.1f);
        }
    }
    const auto vertex = [&vertices, Grid](UInt32 x, UInt32 y, UInt32 axis) -> Float32
    {
        return vertices[(y * Grid + x) * 3 + axis];
    };

    constexpr UInt32 TrianglesPerCell = 2;
    const UInt32 triangleCount = (Grid - 1) * (Grid - 1) * TrianglesPerCell;
    std::vector<UInt32> triangleIndices;
    triangleIndices.reserve(triangleCount * 3);
    std::vector<Float32> triangleData;
    triangleData.reserve(triangleCount * 9);
    for (UInt32 y = 0; y + 1 < Grid; ++y)
    {
        for (UInt32 x = 0; x + 1 < Grid; ++x)
        {
            const UInt32 i00 = y * Grid + x;
            const UInt32 i10 = y * Grid + x + 1;
            const UInt32 i01 = (y + 1) * Grid + x;
            const UInt32 i11 = (y + 1) * Grid + x + 1;
            const UInt32 cells[2][3] = {{i00, i10, i11}, {i00, i11, i01}};
            for (const auto& cell : cells)
            {
                for (UInt32 k = 0; k < 3; ++k)
                {
                    triangleIndices.push_back(cell[k]);
                    const UInt32 index = cell[k];
                    triangleData.push_back(vertices[index * 3]);
                    triangleData.push_back(vertices[index * 3 + 1]);
                    triangleData.push_back(vertices[index * 3 + 2]);
                }
            }
        }
    }
    (void)vertex;

    constexpr UInt32 RaysPerAxis = 128;   // 16384 条
    std::vector<Float32> origins;
    std::vector<Float32> directions;
    for (UInt32 y = 0; y < RaysPerAxis; ++y)
    {
        for (UInt32 x = 0; x < RaysPerAxis; ++x)
        {
            const Float32 px = static_cast<Float32>(x) / (RaysPerAxis - 1) * 32.0f - 16.0f;
            const Float32 py = static_cast<Float32>(y) / (RaysPerAxis - 1) * 32.0f - 16.0f;
            origins.push_back(px);
            origins.push_back(py);
            origins.push_back(10.0f);
            directions.push_back(0.02f);
            directions.push_back(-0.01f);
            directions.push_back(-1.0f);
        }
    }
    const UInt32 rayCount = static_cast<UInt32>(origins.size() / 3);

    const auto trace = [&](bool useLibrary, std::vector<UInt32>& bestTriangles,
                           std::vector<Float32>& bestDistances)
    {
        bestTriangles.assign(rayCount, 0xFFFFFFFFu);
        bestDistances.assign(rayCount, 0.0f);
        for (UInt32 ray = 0; ray < rayCount; ++ray)
        {
            Float32 bestDistance = 1000.0f;
            UInt32 bestTriangle = 0xFFFFFFFFu;
            for (UInt32 triangle = 0; triangle < triangleCount; ++triangle)
            {
                const SizeType base = static_cast<SizeType>(triangle) * 9;
                Float32 distance = 0.0f;
                bool hit = false;
                if (useLibrary)
                {
                    Float32 u = 0.0f;
                    Float32 v = 0.0f;
                    hit = RayIntersection::RayTriangle(
                        &origins[ray * 3], &directions[ray * 3],
                        &triangleData[base], &triangleData[base + 3], &triangleData[base + 6],
                        bestDistance, false, distance, u, v);
                }
                else
                {
                    hit = RayTriangleNaive(
                        &origins[ray * 3], &directions[ray * 3],
                        &triangleData[base], &triangleData[base + 3], &triangleData[base + 6],
                        bestDistance, distance);
                }
                if (hit && distance < bestDistance)
                {
                    bestDistance = distance;
                    bestTriangle = triangle;
                }
            }
            bestDistances[ray] = bestDistance;
            bestTriangles[ray] = bestTriangle;
        }
    };

    std::vector<UInt32> libraryTriangles;
    std::vector<Float32> libraryDistances;
    std::vector<UInt32> naiveTriangles;
    std::vector<Float32> naiveDistances;
    trace(true, libraryTriangles, libraryDistances);
    trace(false, naiveTriangles, naiveDistances);
    SizeType hits = 0;
    for (UInt32 ray = 0; ray < rayCount; ++ray)
    {
        if (libraryTriangles[ray] != naiveTriangles[ray])
        {
            std::printf("[raybench] 最近三角形不一致：ray %u\n", ray);
            return 1;
        }
        if (libraryTriangles[ray] != 0xFFFFFFFFu)
        {
            ++hits;
            if (std::fabs(libraryDistances[ray] - naiveDistances[ray]) > 1.0e-4f)
            {
                std::printf("[raybench] 距离不一致：ray %u\n", ray);
                return 1;
            }
        }
    }

    const double libraryMs = BestMilliseconds([&]()
    {
        trace(true, libraryTriangles, libraryDistances);
    }, 3);
    const double naiveMs = BestMilliseconds([&]()
    {
        trace(false, naiveTriangles, naiveDistances);
    }, 3);

    std::printf("ASL 射线三角形基准（2048 三角形，%u 条射线，命中 %zu）\n",
                rayCount, static_cast<size_t>(hits));
    std::printf("--------------------------------------------------------------\n");
    std::printf("平面 + 重心坐标朴素实现 : %9.3f ms   基线\n", naiveMs);
    std::printf("Möller-Trumbore         : %9.3f ms   加速 %6.2fx\n",
                libraryMs, libraryMs > 0.0 ? naiveMs / libraryMs : 0.0);
    std::printf("--------------------------------------------------------------\n");
    return 0;
}
