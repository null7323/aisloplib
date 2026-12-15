// ============================================================================
//  bench/ASL_BvhPacketBenchmark.cpp
//  BVH 4 路射线包 vs 逐条求交
//
//  用法：./build.sh bvhpacketbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 场景为 16×16×8 的 2048 个单位立方体网格；
//  * 相干包：64×64 主射线，每包 4 条相邻像素（共享大部分节点）；
//  * 非相干包：随机起点与随机方向，用来观察共享遍历的适用边界；
//  * 先逐通道对照 Intersect 的最近命中，再计时；
//  * 只用于同机相对比较。
// ============================================================================

#include "../ASL/Graphics/Bvh.h"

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

    std::uint64_t g_seed = 0x2545F4914F6CDD1Dull;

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

    bool SameHit(const BvhHit& hit, UInt32 primitive, Float32 distance, bool expectedHit)
    {
        if (!expectedHit)
        {
            return hit.Primitive == 0xFFFFFFFFu;
        }
        return hit.Primitive == primitive
            && std::fabs(hit.Distance - distance) <= 1.0e-6f;
    }
}  // namespace

int main()
{
    constexpr UInt32 GridX = 16;
    constexpr UInt32 GridY = 16;
    constexpr UInt32 GridZ = 8;
    constexpr Float32 Spacing = 2.5f;
    constexpr Float32 HalfExtent = 0.9f;

    std::vector<BvhAabb> boxes(GridX * GridY * GridZ);
    SizeType boxIndex = 0;
    for (UInt32 z = 0; z < GridZ; ++z)
    {
        for (UInt32 y = 0; y < GridY; ++y)
        {
            for (UInt32 x = 0; x < GridX; ++x)
            {
                BvhAabb& box = boxes[boxIndex++];
                const Float32 cx = (static_cast<Float32>(x) - (GridX - 1) * 0.5f) * Spacing;
                const Float32 cy = (static_cast<Float32>(y) - (GridY - 1) * 0.5f) * Spacing;
                const Float32 cz = static_cast<Float32>(z) * Spacing;
                box.Min[0] = cx - HalfExtent;
                box.Min[1] = cy - HalfExtent;
                box.Min[2] = cz - HalfExtent;
                box.Max[0] = cx + HalfExtent;
                box.Max[1] = cy + HalfExtent;
                box.Max[2] = cz + HalfExtent;
            }
        }
    }

    Bvh bvh;
    if (!bvh.Build(boxes.data(), boxes.size()))
    {
        std::printf("[bvhpacketbench] BVH 构建失败\n");
        return 1;
    }

    constexpr UInt32 Pixels = 64;
    std::vector<BvhRayPacket> coherent;
    coherent.reserve(Pixels * Pixels);
    for (UInt32 py = 0; py < Pixels; ++py)
    {
        for (UInt32 px = 0; px < Pixels; ++px)
        {
            BvhRayPacket packet;
            packet.Count = 4;
            for (UInt32 lane = 0; lane < 4; ++lane)
            {
                const Float32 x = (static_cast<Float32>(px) - (Pixels - 1) * 0.5f) * 0.55f
                    + static_cast<Float32>(lane) * 0.12f;
                const Float32 y = (static_cast<Float32>(py) - (Pixels - 1) * 0.5f) * 0.55f;
                packet.Origin[0][lane] = x;
                packet.Origin[1][lane] = y;
                packet.Origin[2][lane] = -30.0f;
                packet.Direction[2][lane] = 1.0f;
                packet.MaxDistance[lane] = 100.0f;
            }
            coherent.push_back(packet);
        }
    }

    constexpr UInt32 RandomPackets = 4096;
    std::vector<BvhRayPacket> scattered;
    scattered.reserve(RandomPackets);
    for (UInt32 i = 0; i < RandomPackets; ++i)
    {
        BvhRayPacket packet;
        packet.Count = 4;
        for (UInt32 lane = 0; lane < 4; ++lane)
        {
            packet.Origin[0][lane] = (NextUnit() - 0.5f) * 40.0f;
            packet.Origin[1][lane] = (NextUnit() - 0.5f) * 40.0f;
            packet.Origin[2][lane] = (NextUnit() - 0.5f) * 40.0f;
            Float32 dx = NextUnit() - 0.5f;
            Float32 dy = NextUnit() - 0.5f;
            Float32 dz = NextUnit() - 0.5f;
            if (dx == 0.0f && dy == 0.0f && dz == 0.0f)
            {
                dz = 1.0f;
            }
            packet.Direction[0][lane] = dx;
            packet.Direction[1][lane] = dy;
            packet.Direction[2][lane] = dz;
            packet.MaxDistance[lane] = 100.0f;
        }
        scattered.push_back(packet);
    }

    // 逐通道校验，确保包遍历与单条遍历给出相同的最近命中。
    const auto verify = [&](const std::vector<BvhRayPacket>& packets) -> bool
    {
        for (const BvhRayPacket& packet : packets)
        {
            BvhHit hits[4];
            const UInt8 mask = bvh.IntersectPacket(packet, hits);
            for (UInt32 lane = 0; lane < packet.Count; ++lane)
            {
                Float32 origin[3] = {};
                Float32 direction[3] = {};
                for (int axis = 0; axis < 3; ++axis)
                {
                    origin[axis] = packet.Origin[axis][lane];
                    direction[axis] = packet.Direction[axis][lane];
                }
                UInt32 primitive = 0xFFFFFFFFu;
                Float32 distance = 0.0f;
                const bool expected = bvh.Intersect(origin, direction,
                                                    packet.MaxDistance[lane],
                                                    primitive, distance);
                const bool actual = (mask & (1u << lane)) != 0;
                if (actual != expected || !SameHit(hits[lane], primitive, distance, expected))
                {
                    return false;
                }
            }
        }
        return true;
    };

    if (!verify(coherent) || !verify(scattered))
    {
        std::printf("[bvhpacketbench] 包遍历结果与逐条求交不一致\n");
        return 1;
    }

    const auto countHits = [&](const std::vector<BvhRayPacket>& packets) -> std::uint64_t
    {
        std::uint64_t hits = 0;
        for (const BvhRayPacket& packet : packets)
        {
            BvhHit results[4];
            const UInt8 mask = bvh.IntersectPacket(packet, results);
            for (UInt32 lane = 0; lane < 4; ++lane)
            {
                if ((mask & (1u << lane)) != 0) { ++hits; }
            }
        }
        return hits;
    };

    const auto scalarMs = [&](const std::vector<BvhRayPacket>& packets)
    {
        return BestMilliseconds([&]()
        {
            std::uint64_t checksum = 0;
            for (const BvhRayPacket& packet : packets)
            {
                for (UInt32 lane = 0; lane < packet.Count; ++lane)
                {
                    Float32 origin[3] = {};
                    Float32 direction[3] = {};
                    for (int axis = 0; axis < 3; ++axis)
                    {
                        origin[axis] = packet.Origin[axis][lane];
                        direction[axis] = packet.Direction[axis][lane];
                    }
                    UInt32 primitive = 0xFFFFFFFFu;
                    Float32 distance = 0.0f;
                    if (bvh.Intersect(origin, direction, packet.MaxDistance[lane],
                                      primitive, distance))
                    {
                        checksum += primitive + static_cast<std::uint64_t>(distance);
                    }
                }
            }
            if (checksum == 0xFFFFFFFFFFFFFFFFull)
            {
                std::printf(" ");
            }
        }, 3);
    };

    const auto packetMs = [&](const std::vector<BvhRayPacket>& packets)
    {
        return BestMilliseconds([&]()
        {
            std::uint64_t checksum = 0;
            for (const BvhRayPacket& packet : packets)
            {
                BvhHit results[4];
                const UInt8 mask = bvh.IntersectPacket(packet, results);
                for (UInt32 lane = 0; lane < 4; ++lane)
                {
                    if ((mask & (1u << lane)) != 0)
                    {
                        checksum += results[lane].Primitive
                            + static_cast<std::uint64_t>(results[lane].Distance);
                    }
                }
            }
            if (checksum == 0xFFFFFFFFFFFFFFFFull)
            {
                std::printf(" ");
            }
        }, 3);
    };

    const std::uint64_t coherentHits = countHits(coherent);
    const std::uint64_t scatteredHits = countHits(scattered);

    const double coherentScalar = scalarMs(coherent);
    const double coherentPacket = packetMs(coherent);
    const double scatteredScalar = scalarMs(scattered);
    const double scatteredPacket = packetMs(scattered);

    std::printf("ASL BVH 射线包基准（2048 盒，每组 4096 包 / 16384 条射线）\n");
    std::printf("--------------------------------------------------------------\n");
    std::printf("相干包（64x64 主射线，命中 %llu）\n",
                static_cast<unsigned long long>(coherentHits));
    std::printf("  逐条 Intersect     : %9.3f ms   基线\n", coherentScalar);
    std::printf("  4 路 IntersectPacket: %9.3f ms   加速 %6.2fx\n",
                coherentPacket, coherentPacket > 0.0 ? coherentScalar / coherentPacket : 0.0);
    std::printf("非相干包（随机起点/方向，命中 %llu）\n",
                static_cast<unsigned long long>(scatteredHits));
    std::printf("  逐条 Intersect     : %9.3f ms   基线\n", scatteredScalar);
    std::printf("  4 路 IntersectPacket: %9.3f ms   加速 %6.2fx\n",
                scatteredPacket, scatteredPacket > 0.0 ? scatteredScalar / scatteredPacket : 0.0);
    std::printf("--------------------------------------------------------------\n");
    return 0;
}
