// ============================================================================
//  第 181 批：小型线性代数（1 文件 6 能力）
//  oracle：tools/round181_oracle.py（Fraction 精确 + Gram-Schmidt 浮点）
// ============================================================================
#include "../ASL/Mathematics/LinearAlgebraLite.h"

#include <cmath>

void TestRound181()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("数学181 / 2x2 行列式");
    for (const auto& c : Det2NCases)
    {
        CHECK(Mathematics::LinearAlgebraLite::Determinant2(c.a, c.b, c.c, c.d) == c.expected);
    }

    CHECK_SECTION("数学181 / 3x3 行列式与伴随");
    for (const auto& c : Inv3NCases)
    {
        Int64 matrix[9];
        for (int i = 0; i < 9; ++i) { matrix[i] = c.m[i]; }
        CHECK(Mathematics::LinearAlgebraLite::Determinant3(matrix) == c.det);
        Int64 adjugate[9];
        Mathematics::LinearAlgebraLite::Adjugate3(matrix, adjugate);
        for (int i = 0; i < 9; ++i) { CHECK(adjugate[i] == c.adj[i]); }
    }

    CHECK_SECTION("数学181 / 高斯消元求秩");
    for (const auto& c : RnkNCases)
    {
        double matrix[9];
        for (int i = 0; i < 9; ++i) { matrix[i] = static_cast<double>(c.m[i]); }
        CHECK(static_cast<int>(Mathematics::LinearAlgebraLite::Rank(
            matrix, static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols))) == c.rank);
    }

    CHECK_SECTION("数学181 / 2x2 特征值判据");
    for (const auto& c : Eig2NCases)
    {
        Int64 trace = 0;
        Int64 determinant = 0;
        Int64 discriminant = 0;
        Mathematics::LinearAlgebraLite::Eigen2x2(c.a, c.b, c.c, c.d, trace, determinant, discriminant);
        CHECK(trace == c.trace && determinant == c.determinant && discriminant == c.discriminant);
    }

    CHECK_SECTION("数学181 / LU 分解");
    for (const auto& c : Lu3NCases)
    {
        double matrix[9];
        double lower[9];
        double upper[9];
        for (int i = 0; i < 9; ++i) { matrix[i] = static_cast<double>(c.m[i]); }
        CHECK(Mathematics::LinearAlgebraLite::Lu3(matrix, lower, upper));
        for (int i = 0; i < 9; ++i)
        {
            CHECK(std::fabs(lower[i] - c.l[i]) < 1e-6);
            CHECK(std::fabs(upper[i] - c.u[i]) < 1e-6);
        }
    }

    CHECK_SECTION("数学181 / QR 分解");
    for (const auto& c : Qr3NCases)
    {
        double matrix[9];
        double orthogonal[9];
        double upper[9];
        for (int i = 0; i < 9; ++i) { matrix[i] = c.a[i]; }
        CHECK(Mathematics::LinearAlgebraLite::Qr3(matrix, orthogonal, upper));
        // 验证 Q*R == A
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                double sum = 0.0;
                for (int k = 0; k < 3; ++k) { sum += orthogonal[i * 3 + k] * upper[k * 3 + j]; }
                CHECK(std::fabs(sum - c.a[i * 3 + j]) < 1e-6);
            }
        }
        // 验证 Q 列正交
        for (int i = 0; i < 3; ++i)
        {
            for (int j = 0; j < 3; ++j)
            {
                double dot = 0.0;
                for (int k = 0; k < 3; ++k) { dot += orthogonal[k * 3 + i] * orthogonal[k * 3 + j]; }
                CHECK(std::fabs(dot - ((i == j) ? 1.0 : 0.0)) < 1e-6);
            }
        }
    }
}
