// ============================================================================
//  第 269 轮：BVH SAH 构建与 Refit（1 文件 / 4 新增能力）
//  oracle：复用 tools/round267_oracle.py 的逐盒子 slab 真值；移动盒子后的
//  Refit 结果在测试内用独立暴力求交校验。
// ============================================================================
#include "../ASL/Graphics/Bvh.h"

namespace
{
    /// <summary>参数 t 的相对误差比较。</summary>
    bool BvhNear269(::ASL::Float32 a, ::ASL::Float32 b)
    {
        const ::ASL::Float32 diff = (a > b) ? (a - b) : (b - a);
        const ::ASL::Float32 scale = (a < 0 ? -a : a) + (b < 0 ? -b : b);
        return diff <= 1e-5f * (1.0f + scale);
    }

    /// <summary>测试内暴力最近命中（独立于 BVH 的 slab 求交）。</summary>
    bool BvhBruteNearest(const ::ASL::Graphics::BvhAabb* boxes, ::ASL::UInt32 count,
                         const ::ASL::Float32 origin[3], const ::ASL::Float32 direction[3],
                         ::ASL::UInt32& primitive, ::ASL::Float32& distance)
    {
        using namespace ::ASL;
        UInt32 best = 0xFFFFFFFFu;
        Float32 bestDistance = 1.0e30f;
        for (UInt32 index = 0; index < count; ++index)
        {
            Float32 near = 0.0f;
            Float32 far = bestDistance;
            bool hit = true;
            for (int axis = 0; axis < 3; ++axis)
            {
                if (direction[axis] == 0.0f)
                {
                    if (origin[axis] < boxes[index].Min[axis] || origin[axis] > boxes[index].Max[axis])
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
            if (!hit)
            {
                continue;
            }
            if (near < bestDistance - 1.0e-5f
                || (near <= bestDistance + 1.0e-5f && index < best))
            {
                bestDistance = near;
                best = index;
            }
        }
        if (best == 0xFFFFFFFFu)
        {
            return false;
        }
        primitive = best;
        distance = bestDistance;
        return true;
    }
}  // namespace

void TestRound269()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Graphics::Bvh;
    using Graphics::BvhAabb;
    using Graphics::BvhBuildStrategy;

    CHECK_SECTION("Graphics269 / SAH 构建与中位数一致命中");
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
        Bvh sah;
        const bool built = sah.Build((c.BoxCount == 0) ? nullptr : boxes, c.BoxCount,
                                     BvhBuildStrategy::Sah);
        CHECK(built == (c.BuildOk != 0));
        if (!built)
        {
            CHECK(sah.PrimitiveCount() == 0);
            continue;
        }
        CHECK(sah.Strategy() == BvhBuildStrategy::Sah);
        CHECK(sah.PrimitiveCount() == c.BoxCount);
        CHECK(sah.NodeCount() >= 1);
        CHECK(sah.Depth() >= 1);
        for (UInt32 i = 0; i < c.RayCount && i < 8; ++i)
        {
            Float32 origin[3] = {};
            Float32 direction[3] = {};
            for (int axis = 0; axis < 3; ++axis)
            {
                origin[axis] = c.Rays[i].Origin[axis];
                direction[axis] = c.Rays[i].Direction[axis];
            }
            UInt32 primitive = Bvh::InvalidPrimitive;
            Float32 distance = -1.0f;
            const bool hit = sah.Intersect(origin, direction, 1000.0f, primitive, distance);
            const bool expected = c.ExpectedIndex[i] != Bvh::InvalidPrimitive;
            CHECK(hit == expected);
            if (hit)
            {
                CHECK(primitive == c.ExpectedIndex[i]);
            }
        }
    }

    CHECK_SECTION("Graphics269 / Refit 与动态盒子");
    {
        BvhAabb boxes[6] = {
            {{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}},
            {{2.0f, 0.0f, 0.0f}, {3.0f, 1.0f, 1.0f}},
            {{4.0f, 0.0f, 0.0f}, {5.0f, 1.0f, 1.0f}},
            {{0.0f, 2.0f, 0.0f}, {1.0f, 3.0f, 1.0f}},
            {{2.0f, 2.0f, 0.0f}, {3.0f, 3.0f, 1.0f}},
            {{4.0f, 2.0f, 0.0f}, {5.0f, 3.0f, 1.0f}},
        };
        Bvh bvh;
        CHECK(bvh.Build(boxes, 6, BvhBuildStrategy::Sah));
        const BvhAabb before = bvh.Bounds();

        // 整体平移 0.5：拓扑不变，Refit 后包围盒应扩大。
        BvhAabb moved[6] = {};
        for (UInt32 i = 0; i < 6; ++i)
        {
            for (int axis = 0; axis < 3; ++axis)
            {
                moved[i].Min[axis] = boxes[i].Min[axis] + 0.5f;
                moved[i].Max[axis] = boxes[i].Max[axis] + 0.5f;
            }
            CHECK(bvh.UpdateBox(i, moved[i]));
        }
        CHECK(!bvh.UpdateBox(6, moved[0]));
        BvhAabb invalid = {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 1.0f}};
        CHECK(!bvh.UpdateBox(0, invalid));
        CHECK(bvh.Refit());
        CHECK(bvh.Bounds().Min[0] == before.Min[0] + 0.5f);
        CHECK(bvh.Bounds().Max[0] == before.Max[0] + 0.5f);

        const Float32 rays[3][6] = {
            {-1.0f, 0.5f, 0.5f, 1.0f, 0.0f, 0.0f},
            {-1.0f, 2.5f, 0.5f, 1.0f, 0.0f, 0.0f},
            {2.5f, -1.0f, 0.5f, 0.0f, 1.0f, 0.0f},
        };
        for (int r = 0; r < 3; ++r)
        {
            UInt32 expectedPrimitive = Bvh::InvalidPrimitive;
            Float32 expectedDistance = 0.0f;
            const bool expected = BvhBruteNearest(moved, 6, rays[r], rays[r] + 3,
                                                  expectedPrimitive, expectedDistance);
            UInt32 primitive = Bvh::InvalidPrimitive;
            Float32 distance = -1.0f;
            const bool actual = bvh.Intersect(rays[r], rays[r] + 3, 1000.0f, primitive, distance);
            CHECK(actual == expected);
            if (actual)
            {
                CHECK(primitive == expectedPrimitive);
                CHECK(BvhNear269(distance, expectedDistance));
            }
        }

        // Refit 应与「用新盒子重建中位数树」给出相同命中。
        Bvh rebuilt;
        CHECK(rebuilt.Build(moved, 6));
        for (int r = 0; r < 3; ++r)
        {
            UInt32 primitiveA = Bvh::InvalidPrimitive;
            UInt32 primitiveB = Bvh::InvalidPrimitive;
            Float32 distanceA = 0.0f;
            Float32 distanceB = 0.0f;
            const bool hitA = bvh.Intersect(rays[r], rays[r] + 3, 1000.0f, primitiveA, distanceA);
            const bool hitB = rebuilt.Intersect(rays[r], rays[r] + 3, 1000.0f, primitiveB, distanceB);
            CHECK(hitA == hitB);
            if (hitA)
            {
                CHECK(primitiveA == primitiveB);
            }
        }

        Bvh empty;
        CHECK(!empty.Refit());
        CHECK(!empty.UpdateBox(0, moved[0]));
    }
}
