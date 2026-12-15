// ============================================================================
//  第 268 轮：稠密矩阵内核（1 文件 / 6 能力，HPC）
//  正确性：测试内独立三重循环参考实现；浮点按相对误差比较。
//  性能：bench/ASL_MatrixBenchmark.cpp（build.sh matrixbench，禁用自动向量化基线）。
// ============================================================================
#include "../ASL/Numerics/MatrixKernels.h"

namespace
{
    bool MatrixNear(::ASL::Float32 a, ::ASL::Float32 b)
    {
        const ::ASL::Float32 diff = (a > b) ? (a - b) : (b - a);
        const ::ASL::Float32 scale = (a < 0 ? -a : a) + (b < 0 ? -b : b);
        return diff <= 1e-4f * (1.0f + scale);
    }

    bool MatrixNear64(::ASL::Float64 a, ::ASL::Float64 b)
    {
        const ::ASL::Float64 diff = (a > b) ? (a - b) : (b - a);
        const ::ASL::Float64 scale = (a < 0 ? -a : a) + (b < 0 ? -b : b);
        return diff <= 1e-12 * (1.0 + scale);
    }

    void FillMatrix(::ASL::Float32* values, ::ASL::SizeType count, ::ASL::UInt32 seed)
    {
        ::ASL::UInt32 state = seed;
        for (::ASL::SizeType i = 0; i < count; ++i)
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            values[i] = static_cast<::ASL::Float32>(static_cast<::ASL::Int32>(state % 2001) - 1000) / 500.0f;
        }
    }
}  // namespace

void TestRound268()
{
    using namespace ::ASL;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("HPC268 / 矩阵乘法三实现对照");
    const SizeType shapes[6][3] = {
        {1, 1, 1}, {2, 3, 4}, {4, 4, 4}, {5, 7, 3}, {16, 8, 24}, {31, 17, 9},
    };
    for (const auto& shape : shapes)
    {
        const SizeType m = shape[0];
        const SizeType n = shape[1];
        const SizeType k = shape[2];
        Float32 a[32 * 24] = {};
        Float32 b[32 * 24] = {};
        FillMatrix(a, m * k, 0x12345678u);
        FillMatrix(b, k * n, 0x9E3779B9u);

        Float32 reference[32 * 24] = {};
        for (SizeType i = 0; i < m; ++i)
        {
            for (SizeType j = 0; j < n; ++j)
            {
                Float32 total = 0.0f;
                for (SizeType inner = 0; inner < k; ++inner)
                {
                    total += a[i * k + inner] * b[inner * n + j];
                }
                reference[i * n + j] = total;
            }
        }

        Float32 naive[32 * 24] = {};
        Float32 blocked[32 * 24] = {};
        Float32 simd[32 * 24] = {};
        // 故意预填非零，验证内核会先清零输出。
        for (SizeType i = 0; i < m * n; ++i) { naive[i] = 7.0f; blocked[i] = 7.0f; simd[i] = 7.0f; }
        MatrixKernels::NaiveMultiply(a, b, naive, m, n, k);
        MatrixKernels::BlockedMultiply(a, b, blocked, m, n, k);
        MatrixKernels::SimdMultiply(a, b, simd, m, n, k);
        for (SizeType i = 0; i < m * n; ++i)
        {
            CHECK(MatrixNear(naive[i], reference[i]));
            CHECK(MatrixNear(blocked[i], reference[i]));
            CHECK(MatrixNear(simd[i], reference[i]));
        }
    }

    CHECK_SECTION("HPC268 / F64 与转置");
    {
        const SizeType m = 7, n = 5, k = 9;
        Float64 a[7 * 9] = {};
        Float64 b[9 * 5] = {};
        for (SizeType i = 0; i < m * k; ++i) { a[i] = static_cast<Float64>(static_cast<Int32>(i % 13) - 6) / 3.0; }
        for (SizeType i = 0; i < k * n; ++i) { b[i] = static_cast<Float64>(static_cast<Int32>(i % 11) - 5) / 4.0; }
        Float64 simd[7 * 5] = {};
        MatrixKernels::SimdMultiplyF64(a, b, simd, m, n, k);
        for (SizeType i = 0; i < m; ++i)
        {
            for (SizeType j = 0; j < n; ++j)
            {
                Float64 total = 0.0;
                for (SizeType inner = 0; inner < k; ++inner)
                {
                    total += a[i * k + inner] * b[inner * n + j];
                }
                CHECK(MatrixNear64(simd[i * n + j], total));
            }
        }

        Float32 source[6] = {1, 2, 3, 4, 5, 6};
        Float32 transposed[6] = {};
        MatrixKernels::Transpose(source, 2, 3, transposed);
        // 2×3 -> 3×2
        CHECK(transposed[0] == 1 && transposed[1] == 4);
        CHECK(transposed[2] == 2 && transposed[3] == 5);
        CHECK(transposed[4] == 3 && transposed[5] == 6);
    }

    CHECK_SECTION("HPC268 / 空维度与空指针");
    {
        Float32 value = 1.0f;
        Float32 output = 9.0f;
        MatrixKernels::NaiveMultiply(nullptr, &value, &output, 1, 1, 1);
        CHECK(output == 9.0f);
        MatrixKernels::BlockedMultiply(&value, nullptr, &output, 1, 1, 1);
        CHECK(output == 9.0f);
        MatrixKernels::SimdMultiply(&value, &value, nullptr, 1, 1, 1);
        MatrixKernels::NaiveMultiply(&value, &value, &output, 0, 1, 1);
        CHECK(output == 9.0f);
        MatrixKernels::SimdMultiply(&value, &value, &output, 1, 0, 1);
        CHECK(output == 9.0f);
        MatrixKernels::Transpose(nullptr, 2, 3, &output);
        MatrixKernels::Transpose(&value, 0, 3, &output);
        CHECK(output == 9.0f);
    }
}
