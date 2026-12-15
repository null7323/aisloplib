// ============================================================================
//  第 279 轮：矩阵乘内核（1 文件 / 4 能力，本体 Numerics）
//  oracle：tools/round279_oracle.py
//  三种实现结果一致（累加顺序不同，按误差比较）。
// ============================================================================
#include "../ASL/Numerics/MatrixMultiplyKernels.h"

#include <cmath>

void TestRound279()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体279 / 三种实现对拍");
    for (const auto& c : Mm279Cases)
    {
        const SizeType m = static_cast<SizeType>(c.m);
        const SizeType k = static_cast<SizeType>(c.k);
        const SizeType n = static_cast<SizeType>(c.n);
        Float32 output[36] = {};
        const SizeType total = m * n;

        MatrixMultiplyKernels::MultiplyNaive(c.a, c.b, output, m, k, n);
        for (SizeType i = 0; i < total; ++i)
        {
            CHECK(std::fabs(output[i] - c.c[i]) < 0.0002f);
        }
        MatrixMultiplyKernels::MultiplyAxpy(c.a, c.b, output, m, k, n);
        for (SizeType i = 0; i < total; ++i)
        {
            CHECK(std::fabs(output[i] - c.c[i]) < 0.0002f);
        }
        MatrixMultiplyKernels::MultiplyTiled(c.a, c.b, output, m, k, n, 2);
        for (SizeType i = 0; i < total; ++i)
        {
            CHECK(std::fabs(output[i] - c.c[i]) < 0.0002f);
        }
    }

    CHECK_SECTION("本体279 / 空输入与分块参数");
    {
        Float32 a[4] = {1, 2, 3, 4};
        Float32 b[4] = {1, 0, 0, 1};
        Float32 out[4] = {9, 9, 9, 9};

        MatrixMultiplyKernels::MultiplyNaive(nullptr, b, out, 2, 2, 2);
        MatrixMultiplyKernels::MultiplyAxpy(a, nullptr, out, 2, 2, 2);
        MatrixMultiplyKernels::MultiplyTiled(a, b, nullptr, 2, 2, 2);
        MatrixMultiplyKernels::MultiplyAxpy(a, b, out, 0, 2, 2);
        for (int i = 0; i < 4; ++i) { CHECK(out[i] == 9.0f); }

        // tile 为 0 时回退默认块大小
        MatrixMultiplyKernels::MultiplyTiled(a, b, out, 2, 2, 2, 0);
        CHECK(out[0] == 1.0f && out[1] == 2.0f && out[2] == 3.0f && out[3] == 4.0f);
    }
}
