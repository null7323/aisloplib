// ============================================================================
//  bench/ASL_MeshRayBenchmark.cpp
//  网格射线查询：全量三角形遍历 vs 三角形 BVH 候选筛选
//
//  用法：./build.sh meshbvhbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 64×64 顶点网格（7938 个三角形），2048 条竖直射线；
//  * 先逐条校验两种实现的最近三角形与距离一致，再计时；
//  * 每项 3 遍取最小值，只用于同机相对比较。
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
        std::printf("[meshbvhbench] 网格构建失败\n");
        return 1;
    }
    Bvh bvh;
    if (!mesh.BuildBvh(bvh))
    {
        std::printf("[meshbvhbench] BVH 构建失败\n");
        return 1;
    }

    constexpr UInt32 RaysPerAxis = 46;   // ≈2116 条
    std::vector<Float32> origins;
    std::vector<Float32> directions;
    for (UInt32 y = 0; y < RaysPerAxis; ++y)
    {
        for (UInt32 x = 0; x < RaysPerAxis; ++x)
        {
            const Float32 px = (static_cast<Float32>(x) + 0.5f) / RaysPerAxis * 2.0f
                * Half - Half;
            const Float32 py = (static_cast<Float32>(y) + 0.5f) / RaysPerAxis * 2.0f
                * Half - Half;
            origins.push_back(px);
            origins.push_back(py);
            origins.push_back(5.0f);
            directions.push_back(0.0f);
            directions.push_back(0.0f);
            directions.push_back(-1.0f);
        }
    }
    const UInt32 rayCount = static_cast<UInt32>(origins.size() / 3);

    const auto verify = [&]() -> bool
    {
        for (UInt32 ray = 0; ray < rayCount; ++ray)
        {
            UInt32 bruteTriangle = 0;
            Float32 bruteDistance = 0.0f;
            Float32 bruteU = 0.0f;
            Float32 bruteV = 0.0f;
            UInt32 fastTriangle = 0;
            Float32 fastDistance = 0.0f;
            Float32 fastU = 0.0f;
            Float32 fastV = 0.0f;
            const bool brute = mesh.IntersectRay(&origins[ray * 3], &directions[ray * 3],
                                                 100.0f, bruteTriangle, bruteDistance,
                                                 bruteU, bruteV);
            const bool fast = mesh.IntersectRayAccelerated(
                bvh, &origins[ray * 3], &directions[ray * 3], 100.0f,
                fastTriangle, fastDistance, fastU, fastV);
            if (brute != fast)
            {
                return false;
            }
            if (brute && (bruteTriangle != fastTriangle
                          || std::fabs(bruteDistance - fastDistance) > 1.0e-4f))
            {
                return false;
            }
        }
        return true;
    };
    if (!verify())
    {
        std::printf("[meshbvhbench] 加速查询与全量遍历不一致\n");
        return 1;
    }

    const double bruteMs = BestMilliseconds([&]()
    {
        for (UInt32 ray = 0; ray < rayCount; ++ray)
        {
            UInt32 triangle = 0;
            Float32 distance = 0.0f;
            Float32 u = 0.0f;
            Float32 v = 0.0f;
            (void)mesh.IntersectRay(&origins[ray * 3], &directions[ray * 3], 100.0f,
                                    triangle, distance, u, v);
        }
    }, 3);
    const double fastMs = BestMilliseconds([&]()
    {
        for (UInt32 ray = 0; ray < rayCount; ++ray)
        {
            UInt32 triangle = 0;
            Float32 distance = 0.0f;
            Float32 u = 0.0f;
            Float32 v = 0.0f;
            (void)mesh.IntersectRayAccelerated(bvh, &origins[ray * 3],
                                               &directions[ray * 3], 100.0f,
                                               triangle, distance, u, v);
        }
    }, 3);

    std::printf("ASL 网格射线基准（%zu 三角形，%u 条射线）\n",
                static_cast<size_t>(indices.size() / 3), rayCount);
    std::printf("--------------------------------------------------------------\n");
    std::printf("全量遍历          : %9.3f ms   基线\n", bruteMs);
    std::printf("三角形 BVH 候选   : %9.3f ms   加速 %6.2fx\n",
                fastMs, fastMs > 0.0 ? bruteMs / fastMs : 0.0);
    std::printf("--------------------------------------------------------------\n");
    return 0;
}
