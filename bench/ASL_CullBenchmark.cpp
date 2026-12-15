// ============================================================================
//  bench/ASL_CullBenchmark.cpp
//  视锥剔除：逐盒测试 vs BVH 层次剔除
//
//  用法：./build.sh cullbench
//
//  说明
//  --------------------------------------------------------------------------
//  * 2048 个盒子按 16×16×8 网格铺开，单位视锥（identity 矩阵）只覆盖中心；
//  * 两种方法都先校验可见集合一致，再各自计时 100 遍；
//  * 只用于同机相对比较。
// ============================================================================

#include "../ASL/Graphics/Frustum.h"

#include <chrono>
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
    constexpr UInt32 GridX = 16;
    constexpr UInt32 GridY = 16;
    constexpr UInt32 GridZ = 8;
    constexpr Float32 Spacing = 2.5f;
    constexpr Float32 HalfExtent = 0.9f;

    std::vector<BvhAabb> boxes(GridX * GridY * GridZ);
    SizeType index = 0;
    for (UInt32 z = 0; z < GridZ; ++z)
    {
        for (UInt32 y = 0; y < GridY; ++y)
        {
            for (UInt32 x = 0; x < GridX; ++x)
            {
                BvhAabb& box = boxes[index++];
                const Float32 cx = (static_cast<Float32>(x) - (GridX - 1) * 0.5f) * Spacing;
                const Float32 cy = (static_cast<Float32>(y) - (GridY - 1) * 0.5f) * Spacing;
                const Float32 cz = (static_cast<Float32>(z) - (GridZ - 1) * 0.5f) * Spacing;
                box.Min[0] = cx - HalfExtent;
                box.Min[1] = cy - HalfExtent;
                box.Min[2] = cz - HalfExtent;
                box.Max[0] = cx + HalfExtent;
                box.Max[1] = cy + HalfExtent;
                box.Max[2] = cz + HalfExtent;
            }
        }
    }

    const Float32 identity[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1};
    Frustum frustum;
    if (!frustum.BuildFromViewProjection(identity))
    {
        std::printf("[cullbench] 视锥构建失败\n");
        return 1;
    }
    Bvh bvh;
    if (!bvh.Build(boxes.data(), boxes.size()))
    {
        std::printf("[cullbench] BVH 构建失败\n");
        return 1;
    }

    std::vector<UInt32> flat(boxes.size());
    std::vector<UInt32> tree(boxes.size());
    const SizeType flatCount = frustum.CullAabbs(boxes.data(), boxes.size(),
                                                 flat.data(), flat.size());
    const SizeType treeCount = CullBvh(bvh, frustum, tree.data(), tree.size());
    if (flatCount != treeCount)
    {
        std::printf("[cullbench] 可见数量不一致：%zu vs %zu\n",
                    static_cast<size_t>(flatCount), static_cast<size_t>(treeCount));
        return 1;
    }
    std::vector<bool> mask(boxes.size(), false);
    for (SizeType i = 0; i < flatCount; ++i) { mask[flat[i]] = true; }
    for (SizeType i = 0; i < treeCount; ++i)
    {
        if (!mask[tree[i]])
        {
            std::printf("[cullbench] 可见集合不一致\n");
            return 1;
        }
    }

    const double flatMs = BestMilliseconds([&]()
    {
        (void)frustum.CullAabbs(boxes.data(), boxes.size(), flat.data(), flat.size());
    }, 100);
    const double treeMs = BestMilliseconds([&]()
    {
        (void)CullBvh(bvh, frustum, tree.data(), tree.size());
    }, 100);

    std::printf("ASL 视锥剔除基准（2048 盒，可见 %zu，100 遍最小值）\n",
                static_cast<size_t>(flatCount));
    std::printf("--------------------------------------------------------------\n");
    std::printf("逐盒 CullAabbs   : %9.4f ms   基线\n", flatMs);
    std::printf("BVH  CullBvh     : %9.4f ms   加速 %6.2fx\n",
                treeMs, treeMs > 0.0 ? flatMs / treeMs : 0.0);
    std::printf("--------------------------------------------------------------\n");
    return 0;
}
