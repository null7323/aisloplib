// ============================================================================
//  第 270 轮：BVH 遮挡查询 + 网格连通经典题（2 文件 / 5 能力）
//  oracle：tools/round270_oracle.py（网格 BFS/DFS）；BVH any-hit 复用
//  tools/round267_oracle.py 的最近命中向量，并用测试内暴力判定遮挡。
// ============================================================================
#include "../ASL/Graphics/Bvh.h"
#include "../Extension/Algorithms/GridComponentClassics.h"

namespace
{
    /// <summary>测试内暴力遮挡判定（独立 slab）。</summary>
    bool BvhAnyBrute(const ::ASL::Graphics::BvhAabb* boxes, ::ASL::UInt32 count,
                     const ::ASL::Float32 origin[3], const ::ASL::Float32 direction[3],
                     ::ASL::Float32 limit)
    {
        using namespace ::ASL;
        if (direction[0] == 0.0f && direction[1] == 0.0f && direction[2] == 0.0f)
        {
            return false;   // 退化射线由 C++ 判为非法
        }
        for (UInt32 index = 0; index < count; ++index)
        {
            Float32 near = 0.0f;
            Float32 far = limit;
            bool hit = true;
            for (int axis = 0; axis < 3; ++axis)
            {
                if (direction[axis] == 0.0f)
                {
                    if (origin[axis] < boxes[index].Min[axis]
                        || origin[axis] > boxes[index].Max[axis])
                    {
                        hit = false;
                        break;
                    }
                    continue;
                }
                const Float32 inverse = 1.0f / direction[axis];
                Float32 first = (boxes[index].Min[axis] - origin[axis]) * inverse;
                Float32 second = (boxes[index].Max[axis] - origin[axis]) * inverse;
                if (first > second)
                {
                    const Float32 temporary = first;
                    first = second;
                    second = temporary;
                }
                if (first > near) { near = first; }
                if (second < far) { far = second; }
                if (near > far)
                {
                    hit = false;
                    break;
                }
            }
            if (hit)
            {
                return true;
            }
        }
        return false;
    }
}  // namespace

void TestRound270()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Graphics::Bvh;
    using Graphics::BvhAabb;
    using Algorithms::GridComponentClassics;

    CHECK_SECTION("Graphics270 / BVH 遮挡查询");
    for (const auto& c : Round267Cases)
    {
        BvhAabb boxes[8] = {};
        for (UInt32 i = 0; i < c.BoxCount && i < 8; ++i)
        {
            for (int axis = 0; axis < 3; ++axis)
            {
                boxes[i].Min[axis] = c.Boxes[i].Min[axis];
                boxes[i].Max[axis] = c.Boxes[i].Max[axis];
            }
        }
        Bvh bvh;
        const bool built = bvh.Build((c.BoxCount == 0) ? nullptr : boxes, c.BoxCount);
        CHECK(built == (c.BuildOk != 0));
        if (!built)
        {
            continue;
        }
        for (UInt32 i = 0; i < c.RayCount && i < 8; ++i)
        {
            Float32 origin[3] = {};
            Float32 direction[3] = {};
            for (int axis = 0; axis < 3; ++axis)
            {
                origin[axis] = c.Rays[i].Origin[axis];
                direction[axis] = c.Rays[i].Direction[axis];
            }
            const bool expected = c.ExpectedIndex[i] != Bvh::InvalidPrimitive;
            CHECK(bvh.IntersectAny(origin, direction, 1000.0f) == expected);
            // 短距离：与暴力逐个盒子判定一致
            const bool limited = BvhAnyBrute(boxes, c.BoxCount, origin, direction, 0.5f);
            CHECK(bvh.IntersectAny(origin, direction, 0.5f) == limited);
        }
    }
    {
        Bvh empty;
        const Float32 origin[3] = {0.0f, 0.0f, 0.0f};
        const Float32 forward[3] = {1.0f, 0.0f, 0.0f};
        const Float32 zero[3] = {0.0f, 0.0f, 0.0f};
        CHECK(!empty.IntersectAny(origin, forward, 10.0f));
        const BvhAabb single = {{0.0f, 0.0f, 0.0f}, {2.0f, 2.0f, 2.0f}};
        Bvh bvh;
        CHECK(bvh.Build(&single, 1));
        CHECK(bvh.IntersectAny(origin, forward, 10.0f));
        CHECK(!bvh.IntersectAny(origin, forward, -1.0f));
        CHECK(!bvh.IntersectAny(origin, zero, 10.0f));
        CHECK(!bvh.IntersectAny(nullptr, forward, 10.0f));
        CHECK(!bvh.IntersectAny(origin, nullptr, 10.0f));
    }

    CHECK_SECTION("扩展270 / 腐烂橘子");
    for (const auto& c : Round270OrangeCases)
    {
        Int32 grid[64] = {};
        for (UInt32 i = 0; i < c.Rows * c.Cols && i < 64; ++i) { grid[i] = c.Grid[i]; }
        CHECK(GridComponentClassics::RottingOranges(
                  c.Rows == 0 ? nullptr : grid, c.Rows, c.Cols) == c.Expected);
    }

    CHECK_SECTION("扩展270 / 最短桥");
    for (const auto& c : Round270BridgeCases)
    {
        Int32 grid[64] = {};
        for (UInt32 i = 0; i < c.Rows * c.Cols && i < 64; ++i) { grid[i] = c.Grid[i]; }
        CHECK(GridComponentClassics::ShortestBridge(
                  c.Rows == 0 ? nullptr : grid, c.Rows, c.Cols) == c.Expected);
    }

    CHECK_SECTION("扩展270 / 太平洋大西洋");
    for (const auto& c : Round270OceanCases)
    {
        Int32 grid[64] = {};
        for (UInt32 i = 0; i < c.Rows * c.Cols && i < 64; ++i) { grid[i] = c.Grid[i]; }
        CHECK(static_cast<long long>(GridComponentClassics::PacificAtlantic(
                  c.Rows == 0 ? nullptr : grid, c.Rows, c.Cols)) == c.Expected);
    }

    CHECK_SECTION("扩展270 / 最大岛屿面积");
    for (const auto& c : Round270AreaCases)
    {
        Int32 grid[64] = {};
        for (UInt32 i = 0; i < c.Rows * c.Cols && i < 64; ++i) { grid[i] = c.Grid[i]; }
        CHECK(static_cast<long long>(GridComponentClassics::MaxIslandArea(
                  c.Rows == 0 ? nullptr : grid, c.Rows, c.Cols)) == c.Expected);
    }
    {
        CHECK(GridComponentClassics::RottingOranges(nullptr, 3, 3) == 0);
        CHECK(GridComponentClassics::ShortestBridge(nullptr, 3, 3) == -1);
        CHECK(GridComponentClassics::PacificAtlantic(nullptr, 3, 3) == 0);
        CHECK(GridComponentClassics::MaxIslandArea(nullptr, 3, 3) == 0);
    }
}
