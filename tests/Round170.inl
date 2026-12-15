// ============================================================================
//  第 170 批：几何（Sutherland-Hodgman / SAT / Bezier / 凸多边形点包含）
//  oracle：tools/round170_oracle.py
//  修：Bezier 的舍入语义 —— Python round 是银行家舍入，与 C++ llround 不同，
//  oracle 改用手写"远离零四舍五入"。
// ============================================================================
void TestRound170()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    {
        CHECK_SECTION("几何170 / Sutherland-Hodgman 裁剪");
        for (const auto& c : ShClipCases)
        {
            Geometry::Point2I input[8];
            for (int i = 0; i < c.vertexCount; ++i)
            {
                input[i].X = c.xs[i];
                input[i].Y = c.ys[i];
            }
            Geometry::Point2I output[32];
            const SizeType count = Geometry::PolygonClipping::Clip(
                input, static_cast<SizeType>(c.vertexCount),
                c.clipX0, c.clipY0, c.clipX1, c.clipY1, output);
            CHECK(static_cast<int>(count) == c.expected);
        }
    }
    {
        CHECK_SECTION("几何170 / SAT 碰撞检测");
        for (const auto& c : SatBoxCases)
        {
            const Geometry::Aabb a{c.ax, c.ay, c.aw, c.ah};
            const Geometry::Aabb b{c.bx, c.by, c.bw, c.bh};
            CHECK((Geometry::SatCollision::Overlap(a, b) ? 1 : 0) == c.expected);
        }
        const Geometry::Aabb box{0, 0, 10, 10};
        CHECK(Geometry::SatCollision::OverlapCircle(box, 5, 5, 1));
        CHECK(!Geometry::SatCollision::OverlapCircle(box, 15, 5, 1));
        CHECK(Geometry::SatCollision::IntersectionArea(box, {5, 5, 10, 10}) == 25);
        CHECK(Geometry::SatCollision::IntersectionArea(box, {20, 20, 1, 1}) == 0);
    }
    {
        CHECK_SECTION("几何170 / 二次 Bezier");
        for (const auto& c : BezCases)
        {
            const auto point = Geometry::BezierCurve::EvaluateQuadratic(
                {c.x0, c.y0}, {c.x1, c.y1}, {c.x2, c.y2}, c.tNum, c.tDen);
            CHECK(point.X == c.expectedX && point.Y == c.expectedY);
        }
        // 端点性质
        const auto start = Geometry::BezierCurve::EvaluateQuadratic({1, 2}, {5, 5}, {9, 2}, 0, 1);
        CHECK(start.X == 1 && start.Y == 2);
        const auto end = Geometry::BezierCurve::EvaluateQuadratic({1, 2}, {5, 5}, {9, 2}, 1, 1);
        CHECK(end.X == 9 && end.Y == 2);
    }
    {
        CHECK_SECTION("几何170 / 凸多边形点包含");
        for (const auto& c : PtInCases)
        {
            Geometry::Point2I vertices[6];
            for (int i = 0; i < c.vertexCount; ++i)
            {
                vertices[i].X = c.xs[i];
                vertices[i].Y = c.ys[i];
            }
            CHECK((Geometry::ConvexPointContainment::Contains(
                vertices, static_cast<SizeType>(c.vertexCount), {c.px, c.py}) ? 1 : 0) == c.expected);
        }
        const Geometry::Point2I square[4] = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
        CHECK(Geometry::ConvexPointContainment::Contains(square, 4, {5, 5}));
        CHECK(!Geometry::ConvexPointContainment::Contains(square, 4, {15, 5}));
        CHECK(Geometry::ConvexPointContainment::SignedArea2(square, 4) == 200);
    }
}
