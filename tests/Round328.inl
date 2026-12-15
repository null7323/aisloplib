// ============================================================================
//  第 328 批：注意力零分配重载 + 4 路点积累加
//  验证 Into 版本与返回值版本逐元素一致，并覆盖缓冲不足/维度非法。
// ============================================================================
#include "../ASL/MachineLearning/Attention.h"

#include <cmath>

void TestRound328()
{
    using namespace ::ASL;
    using namespace ::ASL::MachineLearning;

    // 编译期可算的容量
    static_assert(Attention::RequiredScoreScratch(4, 5) == 20);
    static_assert(Attention::MultiHead{4, 16}.HeadDim() == 4);

    CHECK_SECTION("本体328 / 零分配注意力与返回值版本一致");
    {
        constexpr SizeType N = 6;
        constexpr SizeType D = 4;
        Mathematics::Matrix<Float64> Q(N, D);
        Mathematics::Matrix<Float64> K(N, D);
        Mathematics::Matrix<Float64> V(N, D);
        for (SizeType i = 0; i < N * D; ++i)
        {
            Q.Data()[i] = static_cast<Float64>((i * 7) % 13) / 13.0;
            K.Data()[i] = static_cast<Float64>((i * 5) % 11) / 11.0;
            V.Data()[i] = static_cast<Float64>((i * 3) % 17) / 17.0;
        }
        const auto reference = Attention::ScaledDotProduct(Q, K, V);

        Float64 output[N * D] = {};
        Float64 scores[Attention::RequiredScoreScratch(N, N)] = {};
        CHECK(Attention::ScaledDotProductInto(Q, K, V, output, scores,
                                               Attention::RequiredScoreScratch(N, N)));
        for (SizeType i = 0; i < N; ++i)
        {
            for (SizeType c = 0; c < D; ++c)
            {
                CHECK(std::fabs(output[i * D + c] - reference(i, c)) < 1e-12);
            }
        }
        // 每行 softmax 权重和为 1
        for (SizeType i = 0; i < N; ++i)
        {
            Float64 total = 0;
            for (SizeType j = 0; j < N; ++j) { total += scores[i * N + j]; }
            CHECK(std::fabs(total - 1.0) < 1e-12);
        }

        // 缓冲不足 / 空指针 / 维度不匹配 → false
        Float64 smallScores[4] = {};
        CHECK(!Attention::ScaledDotProductInto(Q, K, V, output, smallScores, 4));
        CHECK(!Attention::ScaledDotProductInto(Q, K, V, nullptr, scores,
                                                Attention::RequiredScoreScratch(N, N)));
        CHECK(!Attention::ScaledDotProductInto(Q, K, V, output, nullptr, 0));

        Mathematics::Matrix<Float64> wrongKeys(5, D);
        CHECK(!Attention::ScaledDotProductInto(Q, wrongKeys, V, output, scores,
                                                Attention::RequiredScoreScratch(N, N)));

        // 因果版本：位置 0 只能看第 0 列，权重必然为 1
        const auto causal = Attention::CausalScaledDotProduct(Q, K, V);
        for (SizeType c = 0; c < D; ++c)
        {
            CHECK(std::fabs(causal(0, c) - V(0, c)) < 1e-12);
        }
    }
}
