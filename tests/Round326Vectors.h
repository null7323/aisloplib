// 由 tools/round326_oracle.py 生成，请勿手改。
#pragma once

namespace ASL::Test
{
    struct Rf326Case { int method; int function; double a; double b; double tolerance;
                       int maxIterations; double root; int iterations; };
    inline constexpr Rf326Case Rf326Cases[] = {
        {
            0, 0, 0.00000000, 2.00000000, 0.00000001, 100, 1.41421356, 28
        },
        {
            0, 1, 1.00000000, 2.00000000, 0.00000001, 100, 1.32471796, 27
        },
        {
            0, 2, 0.50000000, 2.00000000, 0.00000001, 100, 1.89549427, 26
        },
        {
            1, 0, 1.00000000, 2.00000000, 0.00000001, 100, 1.41421356, 5
        },
        {
            1, 1, 1.00000000, 2.00000000, 0.00000001, 100, 1.32471796, 7
        },
        {
            2, 0, 2.00000000, 0.00000000, 0.00000001, 100, 1.41421356, 4
        },
        {
            2, 1, 2.00000000, 0.00000000, 0.00000001, 100, 1.32471796, 5
        },
    };
    inline constexpr int Nt326Sigma[16] = {
4, 6, 0, 0, 6, 28
};

}  // namespace ASL::Test
