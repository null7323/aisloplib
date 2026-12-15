// ============================================================================
//  第 267 轮：Graphics BVH（1 文件 / 5 能力）
//  oracle：tools/round267_oracle.py（逐盒子 slab 求交 + 最近 t，并列取小下标）
//  覆盖中位数分割构建、最近命中、平行/退化方向、盒内起点与非法输入。
// ============================================================================
#include "../ASL/Graphics/Bvh.h"

namespace
{
    /// <summary>参数 t 的相对误差比较。</summary>
    bool BvhNear(::ASL::Float32 a, ::ASL::Float32 b)
    {
        const ::ASL::Float32 diff = (a > b) ? (a - b) : (b - a);
        const ::ASL::Float32 scale = (a < 0 ? -a : a) + (b < 0 ? -b : b);
        return diff <= 1e-4f * (1.0f + scale);
    }
}  // namespace

void TestRound267()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Graphics::Bvh;
    using Graphics::BvhAabb;

    CHECK_SECTION("Graphics267 / BVH 最近命中");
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
            CHECK(bvh.PrimitiveCount() == 0);
            CHECK(bvh.NodeCount() == 0);
            CHECK(bvh.Depth() == 0);
            continue;
        }
        CHECK(bvh.PrimitiveCount() == c.BoxCount);
        CHECK(bvh.NodeCount() >= 1);
        CHECK(bvh.Depth() >= 1);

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
            const bool hit = bvh.Intersect(origin, direction, 1000.0f, primitive, distance);
            const bool expected = c.ExpectedIndex[i] != Bvh::InvalidPrimitive;
            CHECK(hit == expected);
            if (hit)
            {
                CHECK(primitive == c.ExpectedIndex[i]);
                CHECK(BvhNear(distance, c.ExpectedDistance[i]));
            }
        }
    }

    CHECK_SECTION("Graphics267 / BVH 构建与查询边界");
    {
        Bvh empty;
        CHECK(!empty.Build(nullptr, 0));
        CHECK(!empty.Build(nullptr, 3));
        const Float32 origin[3] = {0.0f, 0.0f, 0.0f};
        const Float32 forward[3] = {1.0f, 0.0f, 0.0f};
        UInt32 primitive = Bvh::InvalidPrimitive;
        Float32 distance = 0.0f;
        CHECK(!empty.Intersect(origin, forward, 10.0f, primitive, distance));
        CHECK(empty.Depth() == 0 && empty.NodeCount() == 0);

        const BvhAabb single = {{0.0f, 0.0f, 0.0f}, {2.0f, 2.0f, 2.0f}};
        Bvh bvh;
        CHECK(bvh.Build(&single, 1));
        CHECK(bvh.PrimitiveCount() == 1);
        CHECK(bvh.NodeCount() == 1);
        CHECK(bvh.Depth() == 1);
        CHECK(bvh.Intersect(origin, forward, 10.0f, primitive, distance));
        CHECK(primitive == 0);
        CHECK(distance == 0.0f);   // 起点在盒内

        const Float32 outside[3] = {-1.0f, 5.0f, 0.0f};
        CHECK(!bvh.Intersect(outside, forward, 10.0f, primitive, distance));

        const Float32 tooShort[3] = {-1.0f, 1.0f, 1.0f};
        CHECK(!bvh.Intersect(tooShort, forward, 0.5f, primitive, distance));

        const Float32 zero[3] = {0.0f, 0.0f, 0.0f};
        CHECK(!bvh.Intersect(origin, zero, 10.0f, primitive, distance));
        CHECK(!bvh.Intersect(nullptr, forward, 10.0f, primitive, distance));
        CHECK(!bvh.Intersect(origin, nullptr, 10.0f, primitive, distance));
        CHECK(!bvh.Intersect(origin, forward, -1.0f, primitive, distance));

        // 失败构建必须清空旧状态
        Bvh reused;
        CHECK(reused.Build(&single, 1));
        CHECK(!reused.Build(nullptr, 2));
        CHECK(reused.PrimitiveCount() == 0 && reused.NodeCount() == 0);
    }
}
