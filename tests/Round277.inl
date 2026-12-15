// ============================================================================
//  第 277 轮：SoA 变换（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round277_oracle.py
//  4 分量路径用 SSE2 unpack 指令；3 分量路径走标量。
// ============================================================================
#include "../ASL/Numerics/SoaTransforms.h"

#include <cmath>

void TestRound277()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体277 / 布局变换对拍");
    for (const auto& c : Soa277Cases)
    {
        const SizeType count = static_cast<SizeType>(c.count);
        Float32 soa3[24] = {};
        Float32 soa4[32] = {};
        Float32 transposed[16] = {};
        Float32 back3[24] = {};
        Float32 back4[32] = {};

        SoaTransforms::AosToSoa3(c.aos3, soa3, count);
        SoaTransforms::AosToSoa4(c.aos4, soa4, count);
        SoaTransforms::Transpose4x4(c.mat, transposed);
        SoaTransforms::SoaToAos3(soa3, back3, count);
        SoaTransforms::SoaToAos4(soa4, back4, count);

        for (int i = 0; i < c.count * 3; ++i)
        {
            CHECK(std::fabs(soa3[i] - c.soa3[i]) < 0.0002f);
            CHECK(std::fabs(back3[i] - c.aos3[i]) < 0.0002f);
        }
        for (int i = 0; i < c.count * 4; ++i)
        {
            CHECK(std::fabs(soa4[i] - c.soa4[i]) < 0.0002f);
            CHECK(std::fabs(back4[i] - c.aos4[i]) < 0.0002f);
        }
        for (int i = 0; i < 16; ++i)
        {
            CHECK(std::fabs(transposed[i] - c.trans[i]) < 0.0002f);
        }
    }

    CHECK_SECTION("本体277 / 空输入与转置自逆");
    {
        Float32 aos[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        Float32 soa[8] = {};
        Float32 back[8] = {};

        // 2 个元素不足一组 SIMD，尾部走标量
        SoaTransforms::AosToSoa4(aos, soa, 2);
        CHECK(soa[0] == 1 && soa[2] == 2 && soa[4] == 3 && soa[6] == 4);
        SoaTransforms::SoaToAos4(soa, back, 2);
        for (int i = 0; i < 8; ++i) { CHECK(back[i] == aos[i]); }

        SoaTransforms::AosToSoa3(aos, soa, 0);
        SoaTransforms::SoaToAos3(soa, back, 0);
        SoaTransforms::AosToSoa4(aos, soa, 0);
        SoaTransforms::SoaToAos4(soa, back, 0);

        Float32 matrix[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15};
        Float32 once[16] = {};
        Float32 twice[16] = {};
        SoaTransforms::Transpose4x4(matrix, once);
        SoaTransforms::Transpose4x4(once, twice);
        for (int i = 0; i < 16; ++i) { CHECK(twice[i] == matrix[i]); }
    }
}
