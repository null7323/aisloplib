// 由 tools/round174_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    // 黄金分割搜索
    struct GldSCase { double lo; double hi; double optimum; double expectedMin; };
    inline constexpr GldSCase GldSCases[] = {
        {
            -3.5, 6.5, 1.5, 2.0
        },
        {
            -2.0, 8.0, 3.0, -1.0
        },
        {
            -7.0, 3.0, -2.0, 0.5
        },
        {
            -5.0, 5.0, 0.0, 0.0
        },
    };

    // Brent 极小化
    struct BrntCase { double lo; double hi; double optimum; double expectedMin; };
    inline constexpr BrntCase BrntCases[] = {
        {
            -3.5, 6.5, 1.5, 2.0
        },
        {
            -2.0, 8.0, 3.0, -1.0
        },
        {
            -7.0, 3.0, -2.0, 0.5
        },
        {
            -5.0, 5.0, 0.0, 0.0
        },
    };

    // 割线法求根
    struct SctCase { double root; double x0; double x1; };
    inline constexpr SctCase SctCases[] = {
        {
            1.0, 0.5, 1.7
        },
        {
            2.5, 2.0, 3.2
        },
        {
            -1.5, -2.0, -0.8
        },
        {
            3.0, 2.5, 3.7
        },
    };

    // Muller 求根
    struct MlrCase { double root; double x0; double x1; double x2; };
    inline constexpr MlrCase MlrCases[] = {
        {
            1.0, 0.0, 1.0, 2.0
        },
        {
            -2.0, -3.0, -2.0, -1.0
        },
        {
            0.5, -0.5, 0.5, 1.5
        },
        {
            4.0, 3.0, 4.0, 5.0
        },
    };

    // Nelder-Mead 二维
    struct NmSCase { double ax; double ay; double bx; double by; };
    inline constexpr NmSCase NmSCases[] = {
        {
            1.0, 2.0, 1.0, 2.0
        },
        {
            -1.0, 3.0, -1.0, 3.0
        },
        {
            0.5, -0.5, 0.5, -0.5
        },
    };

    // 共轭梯度求解
    struct CgSCase { int n; double a[9]; double b[3]; double expectedX[3]; };
    inline constexpr CgSCase CgSCases[] = {
        {
            2, { 2.0, 1.0, 1.0, 3.0, 0,0,0,0,0 }, { 4.0, 7.0, 0 }, { 1.0, 2.0, 0 }
        },
        {
            3, { 4.0, 0, 0, 0, 2, 0, 0, 0, 5.0 }, { 4.0, -2.0, 10.0 }, { 1.0, -1.0, 2.0 }
        },
    };

    // Big-M 单纯形
    struct SpxCase { int varCount; int conCount; double c[3]; double A[6]; double b[3]; double expected; };
    inline constexpr SpxCase SpxCases[] = {
        {
            2, 3, { 3, 5, 0 }, { 1,0, 0,2, 3,2 }, { 4, 12, 18 }, 36
        },
        {
            2, 2, { 2, 3, 0 }, { 1,1, 1,3, 0,0 }, { 4, 6, 0 }, 9
        },
    };

    // Gauss-Newton 线性拟合
    struct GnFCase { int pointCount; double xs[5]; double ys[5]; double expectedSlope; double expectedIntercept; };
    inline constexpr GnFCase GnFCases[] = {
        {
            4, { 0, 1, 2, 3, 0 }, { 1, 3, 5, 7, 0 }, 2, 1
        },
        {
            3, { 0, 1, 2, 0,0 }, { 2, 4, 6, 0,0 }, 2, 2
        },
    };

}  // namespace ASL::Test
