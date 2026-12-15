// ============================================================================
//  第 266 轮：SIMD 内核（1 文件 / 11 能力，Numerics，高性能计算）
//  正确性对照：测试内的标量实现（与 SIMD 内核独立）；浮点按相对误差比较。
//  性能：bench/ASL_SimdBenchmark.cpp（build.sh simdbench，禁用自动向量化基线）。
// ============================================================================
#include "../ASL/Numerics/SimdLite.h"

namespace
{
    /// <summary>相对误差比较（abs/rel 混合）。</summary>
    bool SimdNear(::ASL::Float32 a, ::ASL::Float32 b)
    {
        const ::ASL::Float32 diff = (a > b) ? (a - b) : (b - a);
        const ::ASL::Float32 scale = (a < 0 ? -a : a) + (b < 0 ? -b : b);
        return diff <= 1e-5f * (1.0f + scale);
    }

    bool SimdNear64(::ASL::Float64 a, ::ASL::Float64 b)
    {
        const ::ASL::Float64 diff = (a > b) ? (a - b) : (b - a);
        const ::ASL::Float64 scale = (a < 0 ? -a : a) + (b < 0 ? -b : b);
        return diff <= 1e-12 * (1.0 + scale);
    }

    /// <summary>测试用确定性填充。</summary>
    void FillSimdInputs(::ASL::Float32* a, ::ASL::Float32* b, ::ASL::SizeType count)
    {
        ::ASL::UInt32 state = 0x12345678u;
        for (::ASL::SizeType i = 0; i < count; ++i)
        {
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            a[i] = static_cast<::ASL::Float32>(static_cast<::ASL::Int32>(state % 2001) - 1000) / 500.0f;
            state ^= state << 13;
            state ^= state >> 17;
            state ^= state << 5;
            b[i] = static_cast<::ASL::Float32>(static_cast<::ASL::Int32>(state % 2001) - 1000) / 500.0f;
        }
    }
}  // namespace

void TestRound266()
{
    using namespace ::ASL;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("HPC266 / SIMD 逐元素与归约");
    const SizeType sizes[] = {0, 1, 3, 4, 5, 7, 8, 16, 17, 255, 4096};
    for (const SizeType count : sizes)
    {
        Float32 a[4096] = {};
        Float32 b[4096] = {};
        FillSimdInputs(a, b, count);

        Float32 addOutput[4096] = {};
        Float32 mulOutput[4096] = {};
        Float32 scaleOutput[4096] = {};
        Float32 axpyOutput[4096] = {};
        Float32 sqrtInput[4096] = {};
        Float32 sqrtOutput[4096] = {};
        for (SizeType i = 0; i < count; ++i)
        {
            axpyOutput[i] = a[i];
            sqrtInput[i] = a[i] * a[i];
        }
        SimdKernels::AddF32(a, b, addOutput, count);
        SimdKernels::MulF32(a, b, mulOutput, count);
        SimdKernels::ScaleF32(a, -2.5f, scaleOutput, count);
        SimdKernels::AxpyF32(b, 0.75f, axpyOutput, count);
        SimdKernels::SqrtF32(sqrtInput, sqrtOutput, count);
        for (SizeType i = 0; i < count; ++i)
        {
            CHECK(addOutput[i] == a[i] + b[i]);
            CHECK(mulOutput[i] == a[i] * b[i]);
            CHECK(scaleOutput[i] == a[i] * -2.5f);
            CHECK(axpyOutput[i] == a[i] + 0.75f * b[i]);
            CHECK(SimdNear(sqrtOutput[i], a[i] < 0 ? -a[i] : a[i]));
        }

        Float32 dotScalar = 0.0f;
        Float32 sumScalar = 0.0f;
        Float32 minScalar = count > 0 ? a[0] : -7.0f;
        Float32 maxScalar = count > 0 ? a[0] : -7.0f;
        for (SizeType i = 0; i < count; ++i)
        {
            dotScalar += a[i] * b[i];
            sumScalar += a[i];
            if (a[i] < minScalar) { minScalar = a[i]; }
            if (a[i] > maxScalar) { maxScalar = a[i]; }
        }
        CHECK(SimdNear(SimdKernels::DotF32(a, b, count), dotScalar));
        CHECK(SimdNear(SimdKernels::SumF32(a, count), sumScalar));
        CHECK(SimdKernels::MinF32(a, count, -7.0f) == minScalar);
        CHECK(SimdKernels::MaxF32(a, count, -7.0f) == maxScalar);
    }

    CHECK_SECTION("HPC266 / float64 内核与边界");
    {
        Float64 a[1025] = {};
        Float64 b[1025] = {};
        for (SizeType i = 0; i < 1025; ++i)
        {
            a[i] = static_cast<Float64>(static_cast<Int32>(i % 101) - 50) / 7.0;
            b[i] = static_cast<Float64>(static_cast<Int32>(i % 97) - 48) / 9.0;
        }
        Float64 output[1025] = {};
        SimdKernels::AddF64(a, b, output, 1025);
        Float64 dotScalar = 0.0;
        for (SizeType i = 0; i < 1025; ++i)
        {
            CHECK(output[i] == a[i] + b[i]);
            dotScalar += a[i] * b[i];
        }
        CHECK(SimdNear64(SimdKernels::DotF64(a, b, 1025), dotScalar));
        const Float32* nullF32 = nullptr;
        SimdKernels::AddF32(nullF32, nullF32, nullptr, 8);   // 空指针必须 no-op
        SimdKernels::ScaleF32(nullF32, 1.0f, nullptr, 0);
        SimdKernels::AddF64(nullptr, b, output, 8);
        CHECK(SimdKernels::DotF32(nullptr, nullptr, 10) == 0.0f);
        CHECK(SimdKernels::SumF32(nullptr, 10) == 0.0f);
        CHECK(SimdKernels::MinF32(nullptr, 0, 3.0f) == 3.0f);
        CHECK(SimdKernels::MaxF32(nullptr, 0, 4.0f) == 4.0f);
    }
}
