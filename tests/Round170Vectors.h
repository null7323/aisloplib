// 由 tools/round170_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // Sutherland-Hodgman 矩形裁剪
    struct ShClipCase { int vertexCount; int xs[8]; int ys[8]; int clipX0; int clipY0; int clipX1; int clipY1; int expected; };
    inline constexpr ShClipCase ShClipCases[] = {
        {
            3, { 14, 11, 10, 0, 0, 0, 0, 0 }, { 5, 0, 9, 0, 0, 0, 0, 0 }, 0, 0, 10, 10, 3
        },
        {
            4, { 8, 5, 11, 12, 0, 0, 0, 0 }, { 0, -1, 11, 4, 0, 0, 0, 0 }, 0, 0, 10, 10, 5
        },
        {
            4, { 7, -4, 10, 5, 0, 0, 0, 0 }, { 14, 4, -4, -1, 0, 0, 0, 0 }, 0, 0, 10, 10, 6
        },
        {
            5, { -3, 6, -1, 8, -2, 0, 0, 0 }, { -2, 13, 9, -1, 2, 0, 0, 0 }, 0, 0, 10, 10, 8
        },
    };

    // SAT AABB 碰撞
    struct SatBoxCase { int ax, ay, aw, ah; int bx, by, bw, bh; int expected; };
    inline constexpr SatBoxCase SatBoxCases[] = {
        {
            -1, 8, 8, 4, -8, 4, 4, 1, 0
        },
        {
            8, 4, 8, 4, 1, -5, 1, 7, 0
        },
        {
            3, -10, 5, 5, 4, -2, 3, 6, 0
        },
        {
            -6, -9, 2, 7, -10, 10, 8, 7, 0
        },
        {
            -9, 0, 5, 2, 0, 2, 7, 6, 0
        },
        {
            -10, 0, 1, 5, -2, -2, 2, 1, 0
        },
    };

    // 二次 Bezier 求值
    struct BezCase { int x0,y0,x1,y1,x2,y2; int tNum; int tDen; int expectedX; int expectedY; };
    inline constexpr BezCase BezCases[] = {
        {
            0, 1, 0, 8, 6, 5, 1, 2, 2, 6
        },
        {
            4, 5, 2, 5, 0, 10, 1, 2, 2, 6
        },
        {
            6, 5, 3, 4, 6, 1, 1, 2, 5, 4
        },
        {
            0, 8, 1, 1, 2, 7, 1, 2, 1, 4
        },
    };

    // 凸多边形点包含
    struct PtInCase { int vertexCount; int xs[6]; int ys[6]; int px; int py; int expected; };
    inline constexpr PtInCase PtInCases[] = {
        {
            3, { 10, 1, 1, 0, 0, 0 }, { 8, 13, 3, 0, 0, 0 }, 2, 5, 1
        },
        {
            5, { 7, 3, -4, -4, 3, 0 }, { 6, 12, 10, 2, 0, 0 }, 1, 0, 0
        },
        {
            4, { 11, 5, -1, 5, 0, 0 }, { 10, 16, 10, 4, 0, 0 }, 9, -1, 0
        },
        {
            3, { 14, 5, 5, 0, 0, 0 }, { 3, 8, -2, 0, 0, 0 }, 0, 4, 0
        },
        {
            3, { 6, -3, -3, 0, 0, 0 }, { 2, 7, -3, 0, 0, 0 }, 8, 1, 0
        },
    };

}  // namespace ASL::Test
