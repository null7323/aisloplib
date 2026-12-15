// ============================================================================
//  第 278 轮：批量视锥剔除（1 文件 / 3 能力，本体 Graphics）
//  oracle：tools/round278_oracle.py
//  判定顶点取"法线非负用 Min、否则用 Max"，写反会把明显在外的盒子判可见。
// ============================================================================
#include "../ASL/Graphics/FrustumBatch.h"

void TestRound278()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics;

    CHECK_SECTION("本体278 / 批量剔除对拍");
    for (const auto& c : Fb278Cases)
    {
        FrustumPlane planes[6];
        for (int plane = 0; plane < 6; ++plane)
        {
            planes[plane] = FrustumPlane{c.planes[plane][0], c.planes[plane][1],
                                         c.planes[plane][2], c.planes[plane][3]};
        }
        BoxPacket4 boxes;
        for (int axis = 0; axis < 3; ++axis)
        {
            for (int lane = 0; lane < 4; ++lane)
            {
                boxes.Min[axis][lane] = c.mins[axis][lane];
                boxes.Max[axis][lane] = c.maxs[axis][lane];
            }
        }
        bool visible[4] = {};
        FrustumBatch::Cull4(planes, boxes, visible);
        for (int lane = 0; lane < 4; ++lane)
        {
            CHECK((visible[lane] ? 1 : 0) == c.visible[lane]);
        }
        CHECK(static_cast<int>(FrustumBatch::CountVisible(planes, boxes)) == c.count);
    }

    CHECK_SECTION("本体278 / 内外盒与空指针");
    {
        const FrustumPlane planes[6] = {
            {1, 0, 0, 1}, {-1, 0, 0, 1},
            {0, 1, 0, 1}, {0, -1, 0, 1},
            {0, 0, 1, 1}, {0, 0, -1, 1}};
        BoxPacket4 boxes;
        for (int lane = 0; lane < 4; ++lane)
        {
            boxes.Min[0][lane] = -0.25f; boxes.Max[0][lane] = 0.25f;
            boxes.Min[1][lane] = -0.25f; boxes.Max[1][lane] = 0.25f;
            boxes.Min[2][lane] = -0.25f; boxes.Max[2][lane] = 0.25f;
        }
        bool visible[4] = {};
        FrustumBatch::Cull4(planes, boxes, visible);
        for (int lane = 0; lane < 4; ++lane) { CHECK(visible[lane]); }

        // 一个角越界：仅该 lane 被剔除
        boxes.Max[0][2] = 2.0f;
        FrustumBatch::Cull4(planes, boxes, visible);
        CHECK(visible[0] && visible[1] && !visible[2] && visible[3]);
        CHECK(FrustumBatch::CountVisible(planes, boxes) == 3);

        FrustumBatch::Cull4(nullptr, boxes, visible);
        CHECK(visible[0] && visible[1] && !visible[2] && visible[3]);  // 未改写
        FrustumBatch::Cull4(planes, boxes, nullptr);
    }
}
