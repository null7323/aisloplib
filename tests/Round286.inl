// ============================================================================
//  第 286 轮：批量碰撞检测（1 文件 / 4 能力，本体 Graphics）
//  oracle：tools/round286_oracle.py
//  相切一律算相交（<=）。
// ============================================================================
#include "../ASL/Graphics/CollisionKernels.h"

void TestRound286()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Graphics;

    CHECK_SECTION("本体286 / 三类批量判定对拍");
    for (const auto& c : Cl286Cases)
    {
        SpherePacket4 sphereA;
        SpherePacket4 sphereB;
        BoxPacket4 boxA;
        BoxPacket4 boxB;
        for (int axis = 0; axis < 3; ++axis)
        {
            for (int lane = 0; lane < 4; ++lane)
            {
                sphereA.Center[axis][lane] = c.centerA[axis][lane];
                sphereB.Center[axis][lane] = c.centerB[axis][lane];
                boxA.Min[axis][lane] = c.minA[axis][lane];
                boxA.Max[axis][lane] = c.maxA[axis][lane];
                boxB.Min[axis][lane] = c.minB[axis][lane];
                boxB.Max[axis][lane] = c.maxB[axis][lane];
            }
        }
        for (int lane = 0; lane < 4; ++lane)
        {
            sphereA.Radius[lane] = c.radiusA[lane];
            sphereB.Radius[lane] = c.radiusB[lane];
        }
        bool sphereSphere[4] = {};
        bool aabbAabb[4] = {};
        bool sphereAabb[4] = {};
        CollisionKernels::SphereSphere(sphereA, sphereB, sphereSphere);
        CollisionKernels::AabbAabb(boxA, boxB, aabbAabb);
        CollisionKernels::SphereAabb(sphereA, boxB, sphereAabb);
        for (int lane = 0; lane < 4; ++lane)
        {
            CHECK((sphereSphere[lane] ? 1 : 0) == c.sphereSphere[lane]);
            CHECK((aabbAabb[lane] ? 1 : 0) == c.aabbAabb[lane]);
            CHECK((sphereAabb[lane] ? 1 : 0) == c.sphereAabb[lane]);
        }
    }

    CHECK_SECTION("本体286 / 相切、分离与空指针");
    {
        SpherePacket4 left;
        SpherePacket4 right;
        for (int lane = 0; lane < 4; ++lane)
        {
            left.Center[0][lane] = 0.0f; left.Center[1][lane] = 0.0f;
            left.Center[2][lane] = 0.0f; left.Radius[lane] = 1.0f;
            right.Center[0][lane] = 2.0f; right.Center[1][lane] = 0.0f;
            right.Center[2][lane] = 0.0f; right.Radius[lane] = 1.0f;
        }
        bool hit[4] = {};
        CollisionKernels::SphereSphere(left, right, hit);
        for (int lane = 0; lane < 4; ++lane) { CHECK(hit[lane]); }   // 相切算相交

        right.Center[0][1] = 2.001f;
        CollisionKernels::SphereSphere(left, right, hit);
        CHECK(hit[0] && !hit[1]);

        BoxPacket4 box;
        for (int axis = 0; axis < 3; ++axis)
        {
            for (int lane = 0; lane < 4; ++lane)
            {
                box.Min[axis][lane] = 0.0f;
                box.Max[axis][lane] = 1.0f;
            }
        }
        CollisionKernels::SphereAabb(left, box, hit);
        CHECK(hit[0]);   // 原点在盒角上，距离 0

        CollisionKernels::SphereSphere(left, right, nullptr);
        CollisionKernels::AabbAabb(box, box, nullptr);
        CollisionKernels::SphereAabb(left, box, nullptr);
    }
}
