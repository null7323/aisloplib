// ============================================================================
//  第 274 轮：多项式内核 / 视锥 + BVH 层次剔除 / 有序矩阵三题
//  oracle：tools/round274_oracle.py（多项式逐项求值与排序暴力）。
//  层次剔除与逐盒剔除在测试内互相对拍（集合一致）。
// ============================================================================
#include "../ASL/Numerics/Polynomial.h"
#include "../ASL/Graphics/Frustum.h"
#include "../Extension/Algorithms/MatrixSearchClassics.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
    /// <summary>浮点近似比较。</summary>
    bool NearlyEqual274(double actual, double expected, double tolerance = 1.0e-10)
    {
        return std::fabs(actual - expected) <= tolerance * (1.0 + std::fabs(expected));
    }
}  // namespace

void TestRound274()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Numerics::Polynomial;
    using Graphics::Frustum;
    using Graphics::FrustumContainment;
    using Graphics::Bvh;
    using Graphics::BvhAabb;
    using Graphics::CullBvh;
    using Algorithms::MatrixSearchClassics;

    CHECK_SECTION("Numerics274 / Horner 与 Estrin");
    for (const auto& c : Round274PolyCases)
    {
        const Float64 horner = Polynomial::EvaluateHorner(c.Coeff, c.Count, c.X);
        const Float64 estrin = Polynomial::EvaluateEstrin(c.Coeff, c.Count, c.X);
        CHECK(NearlyEqual274(horner, c.Expected));
        CHECK(NearlyEqual274(estrin, c.Expected));
        CHECK(NearlyEqual274(horner, estrin));
    }

    CHECK_SECTION("Numerics274 / 四点 SSE2 求值");
    for (const auto& c : Round274Poly4Cases)
    {
        Float64 batch[4] = {};
        Polynomial::Evaluate4Simd(c.Coeff, c.Count, c.X, batch);
        for (int lane = 0; lane < 4; ++lane)
        {
            CHECK(NearlyEqual274(batch[lane], c.Expected[lane]));
            CHECK(NearlyEqual274(batch[lane],
                                 Polynomial::EvaluateHorner(c.Coeff, c.Count, c.X[lane])));
        }
    }
    CHECK(Polynomial::SimdAvailable());

    CHECK_SECTION("Numerics274 / 导数 / 积分 / Chebyshev");
    {
        const Float64 coefficients[3] = {1.0, 2.0, 3.0};
        Float64 derivative[2] = {};
        CHECK(Polynomial::Derivative(coefficients, 3, derivative) == 2u);
        CHECK(NearlyEqual274(derivative[0], 2.0));
        CHECK(NearlyEqual274(derivative[1], 6.0));
        CHECK(NearlyEqual274(Polynomial::EvaluateHorner(derivative, 2, 2.0), 14.0));

        Float64 integral[4] = {};
        CHECK(Polynomial::Integral(coefficients, 3, integral) == 4u);
        CHECK(NearlyEqual274(integral[0], 0.0));
        CHECK(NearlyEqual274(integral[1], 1.0));
        CHECK(NearlyEqual274(integral[2], 1.0));
        CHECK(NearlyEqual274(integral[3], 1.0));
        CHECK(NearlyEqual274(Polynomial::EvaluateHorner(integral, 4, 2.0), 14.0));

        const Float64 constant[1] = {7.0};
        Float64 emptyDerivative[1] = {123.0};
        CHECK(Polynomial::Derivative(constant, 1, emptyDerivative) == 0u);
        CHECK(Polynomial::Derivative(nullptr, 3, derivative) == 0u);
        CHECK(Polynomial::Integral(nullptr, 3, integral) == 0u);

        const Float64 chebyshev[3] = {1.0, 1.0, 1.0};
        CHECK(NearlyEqual274(Polynomial::EvaluateChebyshev(chebyshev, 3, 0.5), 1.0));
        CHECK(NearlyEqual274(Polynomial::EvaluateChebyshev(chebyshev, 3, 0.0), 0.0));
        const Float64 single[1] = {2.5};
        CHECK(NearlyEqual274(Polynomial::EvaluateChebyshev(single, 1, 0.7), 2.5));
        const Float64 linearChebyshev[2] = {0.0, 1.0};
        CHECK(NearlyEqual274(Polynomial::EvaluateChebyshev(linearChebyshev, 2, 0.3), 0.3));
        CHECK(NearlyEqual274(Polynomial::EvaluateHorner(nullptr, 3, 1.0), 0.0));
    }

    CHECK_SECTION("扩展274 / 有序矩阵查找与第 k 小");
    for (const auto& c : Round274SearchCases)
    {
        Int32 matrix[64] = {};
        for (UInt32 i = 0; i < c.Rows * c.Cols && i < 64; ++i)
        {
            matrix[i] = c.Matrix[i];
        }
        CHECK(MatrixSearchClassics::SearchSortedMatrix(
                  c.Rows == 0 ? nullptr : matrix, c.Rows, c.Cols, c.Target)
              == (c.ExpectedFound != 0));
        Int32 value = 0;
        CHECK(MatrixSearchClassics::KthSmallest(matrix, c.Rows, c.Cols, c.K, value));
        CHECK(value == c.ExpectedKth);
        CHECK(!MatrixSearchClassics::KthSmallest(matrix, c.Rows, c.Cols, 0, value));
        CHECK(!MatrixSearchClassics::KthSmallest(matrix, c.Rows, c.Cols,
                                                 c.Rows * c.Cols + 1, value));
    }
    {
        Int32 value = 0;
        CHECK(!MatrixSearchClassics::SearchSortedMatrix(nullptr, 3, 3, 0));
        CHECK(!MatrixSearchClassics::SearchSortedMatrix(nullptr, 0, 3, 0));
        CHECK(!MatrixSearchClassics::KthSmallest(nullptr, 3, 3, 1, value));
    }

    CHECK_SECTION("扩展274 / 有序矩阵负数计数");
    for (const auto& c : Round274NegativeCases)
    {
        Int32 matrix[64] = {};
        for (UInt32 i = 0; i < c.Rows * c.Cols && i < 64; ++i)
        {
            matrix[i] = c.Matrix[i];
        }
        CHECK(static_cast<long long>(MatrixSearchClassics::CountNegatives(
                  c.Rows == 0 ? nullptr : matrix, c.Rows, c.Cols)) == c.Expected);
    }
    CHECK(MatrixSearchClassics::CountNegatives(nullptr, 3, 3) == 0u);

    CHECK_SECTION("Graphics274 / 视锥 + BVH 层次剔除");
    {
        // 5×5×4 网格，中心间距 3。
        constexpr UInt32 GridX = 5;
        constexpr UInt32 GridY = 5;
        constexpr UInt32 GridZ = 4;
        BvhAabb boxes[GridX * GridY * GridZ] = {};
        UInt32 boxIndex = 0;
        for (UInt32 z = 0; z < GridZ; ++z)
        {
            for (UInt32 y = 0; y < GridY; ++y)
            {
                for (UInt32 x = 0; x < GridX; ++x)
                {
                    BvhAabb& box = boxes[boxIndex++];
                    const Float32 cx = (static_cast<Float32>(x) - 2.0f) * 3.0f;
                    const Float32 cy = (static_cast<Float32>(y) - 2.0f) * 3.0f;
                    const Float32 cz = -0.5f - static_cast<Float32>(z) * 3.0f;
                    box.Min[0] = cx - 0.4f;
                    box.Min[1] = cy - 0.4f;
                    box.Min[2] = cz - 0.4f;
                    box.Max[0] = cx + 0.4f;
                    box.Max[1] = cy + 0.4f;
                    box.Max[2] = cz + 0.4f;
                }
            }
        }
        const Float32 identity[16] = {
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1};
        Frustum frustum;
        CHECK(frustum.BuildFromViewProjection(identity));

        Bvh bvh;
        CHECK(bvh.Build(boxes, boxIndex));
        UInt32 flatVisible[GridX * GridY * GridZ] = {};
        UInt32 treeVisible[GridX * GridY * GridZ] = {};
        const SizeType flatCount = frustum.CullAabbs(boxes, boxIndex, flatVisible,
                                                     boxIndex);
        const SizeType treeCount = CullBvh(bvh, frustum, treeVisible, boxIndex);
        CHECK(flatCount > 0u);
        CHECK(treeCount == flatCount);

        // 两个输出顺序不同，按集合比较。
        std::vector<bool> flatMask(boxIndex, false);
        for (SizeType i = 0; i < flatCount; ++i) { flatMask[flatVisible[i]] = true; }
        for (SizeType i = 0; i < treeCount; ++i)
        {
            CHECK(treeVisible[i] < boxIndex);
            CHECK(flatMask[treeVisible[i]]);
            flatMask[treeVisible[i]] = false;
        }
        for (SizeType i = 0; i < boxIndex; ++i)
        {
            CHECK(!flatMask[i]);
        }

        // 容量截断与非法输入。
        UInt32 small[3] = {};
        CHECK(CullBvh(bvh, frustum, small, 3) <= 3u);
        CHECK(CullBvh(bvh, frustum, small, 0) == 0u);
        CHECK(CullBvh(bvh, frustum, nullptr, 3) == 0u);
        Bvh emptyBvh;
        CHECK(CullBvh(emptyBvh, frustum, small, 3) == 0u);
        const Float32 zeros[16] = {};
        Frustum invalid;
        CHECK(!invalid.BuildFromViewProjection(zeros));
        CHECK(CullBvh(bvh, invalid, small, 3) == 0u);

        // 视锥外的盒子不应出现在结果里。
        for (SizeType i = 0; i < treeCount; ++i)
        {
            CHECK(frustum.IntersectsAabb(boxes[treeVisible[i]]));
        }
    }
}
