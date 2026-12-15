// 由 tools/round185_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // RGB <-> HSL
    struct HslVCase { int r,g,b; int hueTimes100; int satTimes100; int lightTimes100; };
    inline constexpr HslVCase HslVCases[] = {
        {
            255, 0, 0, 0, 10000, 5000
        },
        {
            0, 255, 0, 12000, 10000, 5000
        },
        {
            0, 0, 255, 24000, 10000, 5000
        },
        {
            128, 128, 128, 0, 0, 5020
        },
        {
            255, 255, 255, 0, 0, 10000
        },
        {
            0, 0, 0, 0, 0, 0
        },
        {
            30, 144, 255, 20960, 10000, 5588
        },
    };

    // 伽马校正
    struct GamVCase { int srgb; int linearTimes10000; };
    inline constexpr GamVCase GamVCases[] = {
        {
            0, 0
        },
        {
            64, 513
        },
        {
            128, 2159
        },
        {
            192, 5271
        },
        {
            255, 10000
        },
    };

    // WCAG 相对亮度
    struct LumVCase { int r,g,b; int luminanceTimes10000; };
    inline constexpr LumVCase LumVCases[] = {
        {
            255, 255, 255, 10000
        },
        {
            0, 0, 0, 0
        },
        {
            255, 0, 0, 2126
        },
        {
            0, 255, 0, 7152
        },
        {
            0, 0, 255, 722
        },
        {
            128, 128, 128, 2159
        },
    };

    // WCAG 对比度
    struct ConVCase { int r1,g1,b1; int r2,g2,b2; int ratioTimes100; };
    inline constexpr ConVCase ConVCases[] = {
        {
            0, 0, 0, 255, 255, 255, 2100
        },
        {
            255, 255, 255, 255, 255, 255, 100
        },
        {
            0, 0, 0, 128, 128, 128, 532
        },
        {
            255, 0, 0, 0, 0, 255, 215
        },
    };

    // Floyd-Steinberg 抖动（2 级量化）
    struct FsdVCase { int pixelCount; int input[8]; int expected[8]; };
    inline constexpr FsdVCase FsdVCases[] = {
        {
            4, { 0, 0, 0, 0, 0, 0, 0, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0 }
        },
        {
            4, { 255, 255, 255, 255, 0, 0, 0, 0 }, { 255, 255, 255, 255, 0, 0, 0, 0 }
        },
        {
            4, { 128, 128, 128, 128, 0, 0, 0, 0 }, { 255, 0, 255, 0, 0, 0, 0, 0 }
        },
        {
            4, { 100, 150, 200, 250, 0, 0, 0, 0 }, { 0, 255, 255, 255, 0, 0, 0, 0 }
        },
    };

    // 调色板量化
    struct PalVCase { int r,g,b; int paletteCount; int pal[15]; int nearest; };
    inline constexpr PalVCase PalVCases[] = {
        {
            10, 10, 10, 5, { 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 0, 255 }, 0
        },
        {
            250, 250, 250, 5, { 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 0, 255 }, 1
        },
        {
            200, 20, 20, 5, { 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 0, 255 }, 2
        },
        {
            5, 200, 5, 5, { 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 0, 255 }, 3
        },
        {
            20, 20, 240, 5, { 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 0, 255 }, 4
        },
        {
            128, 128, 128, 5, { 0, 0, 0, 255, 255, 255, 255, 0, 0, 0, 255, 0, 0, 0, 255 }, 1
        },
    };

    // Bresenham 直线
    struct BrsVCase { int x0,y0,x1,y1; int pointCount; int lastX; int lastY; };
    inline constexpr BrsVCase BrsVCases[] = {
        {
            0, 0, 5, 0, 6, 5, 0
        },
        {
            0, 0, 0, 5, 6, 0, 5
        },
        {
            0, 0, 5, 5, 6, 5, 5
        },
        {
            2, 3, 8, 7, 7, 8, 7
        },
        {
            5, 5, 5, 5, 1, 5, 5
        },
    };

    // 中点圆
    struct CirVCase { int cx,cy,radius; int uniquePointCount; };
    inline constexpr CirVCase CirVCases[] = {
        {
            0, 0, 5, 28
        },
        {
            3, 3, 4, 24
        },
        {
            0, 0, 1, 4
        },
    };

}  // namespace ASL::Test
