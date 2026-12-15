// ============================================================================
//  bench/ASL_BvhBenchmark.cpp
//  BVH 构建与射线查询对比：暴力遍历 vs 包围盒层次
//
//  用法：./build.sh bvhbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 场景为确定性随机：2048 个单位立方体，32768 条射线；
//  * 对比「暴力遍历所有盒子」与「BVH 最近命中」，只比较查询耗时；
//    构建耗时单独打印，便于判断静态场景/每帧重建的取舍；
//  * 先逐条对照暴力结果校验命中下标，再计时；
//  * 只用于同机相对比较，不作为跨平台绝对性能承诺。
// ============================================================================

#include "../ASL/Graphics/Bvh.h"

#include <chrono>
#include <cstdint>
#include <cstdio>
#include <vector>

using namespace ASL;
using namespace ASL::Graphics;

namespace
{
    using Clock = std::chrono::high_resolution_clock;

    std::uint64_t g_seed = 0x9E3779B97F4A7C15ull;

    UInt32 NextRandom()
    {
        g_seed ^= g_seed << 13;
        g_seed ^= g_seed >> 7;
        g_seed ^= g_seed << 17;
        return static_cast<UInt32>(g_seed >> 32);
    }

    Float32 NextUnit()
    {
        return static_cast<Float32>(NextRandom() % 100000u) / 100000.0f;
    }

    std::uint64_t NowNanoseconds()
    {
        return static_cast<std::uint64_t>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                Clock::now().time_since_epoch()).count());
    }

    bool IntersectBox(const BvhAabb& box, const Float32 origin[3],
                      const Float32 direction[3], Float32 limit, Float32& entry)
    {
        Float32 near = 0.0f;
        Float32 far = limit;
        for (int axis = 0; axis < 3; ++axis)
        {
            if (direction[axis] == 0.0f)
            {
                if (origin[axis] < box.Min[axis] || origin[axis] > box.Max[axis])
                {
                    return false;
                }
                continue;
            }
            const Float32 inverse = 1.0f / direction[axis];
            Float32 first = (box.Min[axis] - origin[axis]) * inverse;
            Float32 second = (box.Max[axis] - origin[axis]) * inverse;
            if (first > second)
            {
                const Float32 temporary = first;
                first = second;
                second = temporary;
            }
            if (first > near) { near = first; }
            if (second < far) { far = second; }
            if (near > far) { return false; }
        }
        entry = near;
        return true;
    }

    bool BruteForce(const std::vector<BvhAabb>& boxes, const Float32 origin[3],
                    const Float32 direction[3], UInt32& primitive, Float32& distance)
    {
        UInt32 best = Bvh::InvalidPrimitive;
        Float32 bestDistance = 1.0e30f;
        for (UInt32 i = 0; i < static_cast<UInt32>(boxes.size()); ++i)
        {
            Float32 hit = 0.0f;
            if (!IntersectBox(boxes[i], origin, direction, bestDistance, hit))
            {
                continue;
            }
            if (hit < bestDistance - 1.0e-5f || (hit <= bestDistance + 1.0e-5f && i < best))
            {
                bestDistance = hit;
                best = i;
            }
        }
        if (best == Bvh::InvalidPrimitive) { return false; }
        primitive = best;
        distance = bestDistance;
        return true;
    }
}  // namespace

int main()
{
    constexpr UInt32 BoxCount = 2048;
    constexpr UInt32 RayCount = 32768;
    constexpr Float32 Extent = 64.0f;

    std::vector<BvhAabb> boxes(BoxCount);
    for (UInt32 i = 0; i < BoxCount; ++i)
    {
        const Float32 x = NextUnit() * Extent;
        const Float32 y = NextUnit() * Extent;
        const Float32 z = NextUnit() * Extent;
        boxes[i].Min[0] = x; boxes[i].Min[1] = y; boxes[i].Min[2] = z;
        boxes[i].Max[0] = x + 1.0f; boxes[i].Max[1] = y + 1.0f; boxes[i].Max[2] = z + 1.0f;
    }
    std::vector<Float32> origins(static_cast<size_t>(RayCount) * 3);
    std::vector<Float32> directions(static_cast<size_t>(RayCount) * 3);
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        const Float32 ox = NextUnit() * Extent;
        const Float32 oy = NextUnit() * Extent;
        const Float32 oz = NextUnit() * Extent;
        const Float32 dx = NextUnit() * 2.0f - 1.0f;
        const Float32 dy = NextUnit() * 2.0f - 1.0f;
        const Float32 dz = NextUnit() * 2.0f - 1.0f;
        origins[i * 3] = ox; origins[i * 3 + 1] = oy; origins[i * 3 + 2] = oz;
        directions[i * 3] = dx; directions[i * 3 + 1] = dy; directions[i * 3 + 2] = dz;
    }

    Bvh bvh;
    const std::uint64_t buildBegin = NowNanoseconds();
    if (!bvh.Build(boxes.data(), boxes.size()))
    {
        std::printf("BVH build failed\n");
        return 1;
    }
    const std::uint64_t buildEnd = NowNanoseconds();

    // 校验：全部射线与暴力结果一致。
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        UInt32 expectedPrimitive = Bvh::InvalidPrimitive;
        Float32 expectedDistance = 0.0f;
        const bool expected = BruteForce(boxes, origins.data() + i * 3,
                                         directions.data() + i * 3,
                                         expectedPrimitive, expectedDistance);
        UInt32 actualPrimitive = Bvh::InvalidPrimitive;
        Float32 actualDistance = 0.0f;
        const bool actual = bvh.Intersect(origins.data() + i * 3, directions.data() + i * 3,
                                          1.0e30f, actualPrimitive, actualDistance);
        if (actual != expected || (actual && actualPrimitive != expectedPrimitive))
        {
            std::printf("mismatch ray %u expected=%d/%u actual=%d/%u\n", i,
                        expected ? 1 : 0, expectedPrimitive, actual ? 1 : 0, actualPrimitive);
            return 1;
        }
    }

    const std::uint64_t bruteBegin = NowNanoseconds();
    std::uint32_t sink = 0;
    std::uint32_t bruteHits = 0;
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        UInt32 primitive = Bvh::InvalidPrimitive;
        Float32 distance = 0.0f;
        if (BruteForce(boxes, origins.data() + i * 3, directions.data() + i * 3,
                       primitive, distance))
        {
            sink ^= primitive;
            ++bruteHits;
        }
    }
    const std::uint64_t bruteEnd = NowNanoseconds();

    const std::uint64_t bvhBegin = NowNanoseconds();
    std::uint32_t bvhHits = 0;
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        UInt32 primitive = Bvh::InvalidPrimitive;
        Float32 distance = 0.0f;
        if (bvh.Intersect(origins.data() + i * 3, directions.data() + i * 3,
                          1.0e30f, primitive, distance))
        {
            sink ^= primitive;
            ++bvhHits;
        }
    }
    const std::uint64_t bvhEnd = NowNanoseconds();

    // SAH 构建与查询。
    Bvh sah;
    const std::uint64_t sahBuildBegin = NowNanoseconds();
    if (!sah.Build(boxes.data(), boxes.size(), BvhBuildStrategy::Sah))
    {
        std::printf("SAH build failed\n");
        return 1;
    }
    const std::uint64_t sahBuildEnd = NowNanoseconds();
    for (UInt32 i = 0; i < RayCount; i += 17)
    {
        UInt32 expectedPrimitive = Bvh::InvalidPrimitive;
        Float32 expectedDistance = 0.0f;
        const bool expected = BruteForce(boxes, origins.data() + i * 3,
                                         directions.data() + i * 3,
                                         expectedPrimitive, expectedDistance);
        UInt32 actualPrimitive = Bvh::InvalidPrimitive;
        Float32 actualDistance = 0.0f;
        const bool actual = sah.Intersect(origins.data() + i * 3, directions.data() + i * 3,
                                          1.0e30f, actualPrimitive, actualDistance);
        if (actual != expected || (actual && actualPrimitive != expectedPrimitive))
        {
            std::printf("SAH mismatch ray %u\n", i);
            return 1;
        }
    }
    const std::uint64_t sahQueryBegin = NowNanoseconds();
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        UInt32 primitive = Bvh::InvalidPrimitive;
        Float32 distance = 0.0f;
        if (sah.Intersect(origins.data() + i * 3, directions.data() + i * 3,
                          1.0e30f, primitive, distance))
        {
            sink ^= primitive;
        }
    }
    const std::uint64_t sahQueryEnd = NowNanoseconds();

    // 遮挡查询 vs 最近命中（同一距离上限 8）。
    std::uint32_t anyHits = 0;
    std::uint32_t closestHits = 0;
    const std::uint64_t closestBegin = NowNanoseconds();
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        UInt32 primitive = Bvh::InvalidPrimitive;
        Float32 distance = 0.0f;
        if (sah.Intersect(origins.data() + i * 3, directions.data() + i * 3,
                          8.0f, primitive, distance))
        {
            ++closestHits;
        }
    }
    const std::uint64_t closestEnd = NowNanoseconds();
    const std::uint64_t anyBegin = NowNanoseconds();
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        if (sah.IntersectAny(origins.data() + i * 3, directions.data() + i * 3, 8.0f))
        {
            ++anyHits;
        }
    }
    const std::uint64_t anyEnd = NowNanoseconds();
    if (anyHits != closestHits)
    {
        std::printf("any/closest mismatch: %u vs %u\n", anyHits, closestHits);
        return 1;
    }

    // 动态盒子：整体扩张 0.05，Refit vs 重建。
    std::vector<BvhAabb> dynamicBoxes = boxes;
    for (BvhAabb& box : dynamicBoxes)
    {
        for (int axis = 0; axis < 3; ++axis)
        {
            box.Min[axis] -= 0.05f;
            box.Max[axis] += 0.05f;
        }
    }
    const std::uint64_t refitBegin = NowNanoseconds();
    for (UInt32 i = 0; i < BoxCount; ++i)
    {
        if (!sah.UpdateBox(i, dynamicBoxes[i]))
        {
            std::printf("UpdateBox failed\n");
            return 1;
        }
    }
    if (!sah.Refit())
    {
        std::printf("Refit failed\n");
        return 1;
    }
    const std::uint64_t refitEnd = NowNanoseconds();
    const std::uint64_t refitQueryBegin = NowNanoseconds();
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        UInt32 primitive = Bvh::InvalidPrimitive;
        Float32 distance = 0.0f;
        if (sah.Intersect(origins.data() + i * 3, directions.data() + i * 3,
                          1.0e30f, primitive, distance))
        {
            sink ^= primitive;
        }
    }
    const std::uint64_t refitQueryEnd = NowNanoseconds();

    Bvh rebuilt;
    const std::uint64_t rebuildBegin = NowNanoseconds();
    if (!rebuilt.Build(dynamicBoxes.data(), dynamicBoxes.size(), BvhBuildStrategy::Sah))
    {
        std::printf("rebuild failed\n");
        return 1;
    }
    const std::uint64_t rebuildEnd = NowNanoseconds();
    const std::uint64_t rebuildQueryBegin = NowNanoseconds();
    for (UInt32 i = 0; i < RayCount; ++i)
    {
        UInt32 primitive = Bvh::InvalidPrimitive;
        Float32 distance = 0.0f;
        if (rebuilt.Intersect(origins.data() + i * 3, directions.data() + i * 3,
                              1.0e30f, primitive, distance))
        {
            sink ^= primitive;
        }
    }
    const std::uint64_t rebuildQueryEnd = NowNanoseconds();

    const double buildMs = static_cast<double>(buildEnd - buildBegin) / 1.0e6;
    const double bruteMs = static_cast<double>(bruteEnd - bruteBegin) / 1.0e6;
    const double bvhMs = static_cast<double>(bvhEnd - bvhBegin) / 1.0e6;
    const double sahBuildMs = static_cast<double>(sahBuildEnd - sahBuildBegin) / 1.0e6;
    const double sahQueryMs = static_cast<double>(sahQueryEnd - sahQueryBegin) / 1.0e6;
    const double closestMs = static_cast<double>(closestEnd - closestBegin) / 1.0e6;
    const double anyMs = static_cast<double>(anyEnd - anyBegin) / 1.0e6;
    const double refitMs = static_cast<double>(refitEnd - refitBegin) / 1.0e6;
    const double refitQueryMs = static_cast<double>(refitQueryEnd - refitQueryBegin) / 1.0e6;
    const double rebuildMs = static_cast<double>(rebuildEnd - rebuildBegin) / 1.0e6;
    const double rebuildQueryMs = static_cast<double>(rebuildQueryEnd - rebuildQueryBegin) / 1.0e6;
    std::printf("boxes=%u rays=%u nodes=%zu depth=%zu hits=%u/%u\n", BoxCount, RayCount,
                bvh.NodeCount(), bvh.Depth(), bruteHits, bvhHits);
    std::printf("median  build %8.3f ms | query %7.3f ms | brute %7.3f ms | %6.2fx\n",
                buildMs, bvhMs, bruteMs, bruteMs / bvhMs);
    std::printf("sah     build %8.3f ms | query %7.3f ms | %6.2fx vs median\n",
                sahBuildMs, sahQueryMs, bvhMs / sahQueryMs);
    std::printf("occlusion: closest %7.3f ms | any %7.3f ms | %5.2fx (hits=%u)\n",
                closestMs, anyMs, closestMs / anyMs, anyHits);
    std::printf("dynamic : refit %6.3f ms + query %7.3f ms | rebuild %6.3f ms + query %7.3f ms\n",
                refitMs, refitQueryMs, rebuildMs, rebuildQueryMs);
    std::printf("refit vs rebuild: update %.2fx faster (sink=%u)\n",
                rebuildMs / (refitMs > 0.0 ? refitMs : 1.0e-6), sink);
    return 0;
}
