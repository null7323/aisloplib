// ============================================================================
//  bench/ASL_TopologyBenchmark.cpp
//  网格边表分组：排序扫描 vs 每出现一次线性查找
//
//  用法：./build.sh topologybench
//
//  说明
//  --------------------------------------------------------------------------
//  * 32×32 顶点网格（1922 个三角形，5766 条有向边）；
//  * 朴素法把每条边与已见唯一边表线性比较（O(E²)）；
//  * 排序法构建 (min,max,triangle) 后一次扫描分组（O(E log E)）；
//  * 先校验边界/非流形计数一致，再计时；只用于同机相对比较。
// ============================================================================

#include "../ASL/Graphics/MeshTopology.h"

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

    /// <summary>朴素分组：每条边线性查找唯一表。</summary>
    void NaiveClassify(const std::vector<UInt32>& indices,
                       SizeType& boundary, SizeType& nonManifold)
    {
        boundary = 0;
        nonManifold = 0;
        std::vector<UInt64> keys;
        std::vector<UInt32> counts;
        keys.reserve(indices.size());
        const SizeType triangles = indices.size() / 3;
        for (SizeType triangle = 0; triangle < triangles; ++triangle)
        {
            const UInt32 vertices[3] = {indices[triangle * 3], indices[triangle * 3 + 1],
                                        indices[triangle * 3 + 2]};
            for (int edge = 0; edge < 3; ++edge)
            {
                const UInt32 a = vertices[edge];
                const UInt32 b = vertices[(edge + 1) % 3];
                const UInt32 first = (a < b) ? a : b;
                const UInt32 second = (a < b) ? b : a;
                const UInt64 key = (static_cast<UInt64>(first) << 32)
                    | static_cast<UInt64>(second);
                SizeType found = keys.size();
                for (SizeType i = 0; i < keys.size(); ++i)
                {
                    if (keys[i] == key)
                    {
                        found = i;
                        break;
                    }
                }
                if (found == keys.size())
                {
                    keys.push_back(key);
                    counts.push_back(1);
                }
                else
                {
                    ++counts[found];
                }
            }
        }
        for (UInt32 count : counts)
        {
            if (count == 1) { ++boundary; }
            else if (count > 2) { ++nonManifold; }
        }
    }
}  // namespace

int main()
{
    constexpr UInt32 Grid = 32;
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

    std::vector<MeshEdge> edges;
    SizeType boundary = 0;
    SizeType nonManifold = 0;
    if (MeshTopology::BuildEdges(indices.data(), indices.size() / 3, edges) == 0
        || !MeshTopology::ClassifyEdges(edges, boundary, nonManifold))
    {
        std::printf("[topologybench] 边表构建失败\n");
        return 1;
    }
    SizeType naiveBoundary = 0;
    SizeType naiveNonManifold = 0;
    NaiveClassify(indices, naiveBoundary, naiveNonManifold);
    if (boundary != naiveBoundary || nonManifold != naiveNonManifold)
    {
        std::printf("[topologybench] 分组结果不一致：%zu/%zu vs %zu/%zu\n",
                    static_cast<size_t>(boundary), static_cast<size_t>(nonManifold),
                    static_cast<size_t>(naiveBoundary),
                    static_cast<size_t>(naiveNonManifold));
        return 1;
    }
    if (MeshTopology::CountComponents(Grid * Grid, indices.data(),
                                      indices.size() / 3) != 1u)
    {
        std::printf("[topologybench] 连通分量应为 1\n");
        return 1;
    }

    const double sortedMs = BestMilliseconds([&]()
    {
        std::vector<MeshEdge> local;
        (void)MeshTopology::BuildEdges(indices.data(), indices.size() / 3, local);
        SizeType localBoundary = 0;
        SizeType localNonManifold = 0;
        (void)MeshTopology::ClassifyEdges(local, localBoundary, localNonManifold);
    }, 3);
    const double naiveMs = BestMilliseconds([&]()
    {
        SizeType localBoundary = 0;
        SizeType localNonManifold = 0;
        NaiveClassify(indices, localBoundary, localNonManifold);
    }, 3);

    std::printf("ASL 网格拓扑基准（%u 顶点，%zu 三角形，边界 %zu）\n",
                Grid * Grid, indices.size() / 3, static_cast<size_t>(boundary));
    std::printf("--------------------------------------------------------------\n");
    std::printf("线性查找 O(E²)    : %9.3f ms   基线\n", naiveMs);
    std::printf("排序扫描 O(E logE): %9.3f ms   加速 %6.2fx\n",
                sortedMs, sortedMs > 0.0 ? naiveMs / sortedMs : 0.0);
    std::printf("--------------------------------------------------------------\n");
    return 0;
}
