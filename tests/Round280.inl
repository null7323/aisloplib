// ============================================================================
//  第 280 轮：向量距离内核（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round280_oracle.py
// ============================================================================
#include "../ASL/Numerics/VectorDistanceKernels.h"

#include <cmath>

void TestRound280()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体280 / 距离度量对拍");
    for (const auto& c : Vd280Cases)
    {
        const SizeType dims = static_cast<SizeType>(c.dims);
        CHECK(std::fabs(VectorDistanceKernels::Dot(c.a, c.b, dims) - c.dot) < 0.0002f);
        CHECK(std::fabs(VectorDistanceKernels::SquaredL2(c.a, c.b, dims) - c.sqL2) < 0.0002f);
        CHECK(std::fabs(VectorDistanceKernels::L1(c.a, c.b, dims) - c.l1) < 0.0002f);
        CHECK(std::fabs(VectorDistanceKernels::CosineSimilarity(c.a, c.b, dims) - c.cosine)
              < 0.0002f);
        CHECK(static_cast<int>(VectorDistanceKernels::NearestNeighbor(
                  c.a, c.dataset, 4, dims)) == c.nearest);
    }

    CHECK_SECTION("本体280 / 零向量与非法输入");
    {
        const Float32 zero[4] = {0, 0, 0, 0};
        const Float32 one[4] = {1, 1, 1, 1};
        CHECK(VectorDistanceKernels::CosineSimilarity(zero, one, 4) == 0.0f);
        CHECK(VectorDistanceKernels::Dot(nullptr, one, 4) == 0.0f);
        CHECK(VectorDistanceKernels::SquaredL2(one, nullptr, 4) == 0.0f);
        CHECK(VectorDistanceKernels::L1(one, one, 0) == 0.0f);
        CHECK(VectorDistanceKernels::NearestNeighbor(one, one, 0, 4)
              == VectorDistanceKernels::InvalidIndex);
        CHECK(VectorDistanceKernels::NearestNeighbor(one, one, 2, 0)
              == VectorDistanceKernels::InvalidIndex);
        // 与自身距离为 0，余弦为 1
        CHECK(std::fabs(VectorDistanceKernels::SquaredL2(one, one, 4)) < 0.0001f);
        CHECK(std::fabs(VectorDistanceKernels::CosineSimilarity(one, one, 4) - 1.0f) < 0.0002f);
    }
}
