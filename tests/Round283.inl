// ============================================================================
//  第 283 轮：FFT 内核（1 文件 / 5 能力，本体 Numerics）
//  oracle：tools/round283_oracle.py
//  radix-2 原地变换；逆变换含 1/N 归一化。
// ============================================================================
#include "../ASL/Numerics/FftKernels.h"

#include <cmath>

void TestRound283()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    static_assert(FftKernels::IsPowerOfTwo(8));
    static_assert(!FftKernels::IsPowerOfTwo(0));
    static_assert(!FftKernels::IsPowerOfTwo(6));
    static_assert(FftKernels::NextPowerOfTwo(6) == 8);
    static_assert(FftKernels::NextPowerOfTwo(8) == 8);

    CHECK_SECTION("本体283 / 正变换与幅度谱对拍");
    for (const auto& c : Fft283Cases)
    {
        const SizeType count = static_cast<SizeType>(c.n);
        Float32 real[16] = {};
        Float32 imag[16] = {};
        Float32 magnitude[16] = {};
        for (int i = 0; i < c.n; ++i)
        {
            real[i] = c.real[i];
            imag[i] = c.imag[i];
        }
        CHECK(FftKernels::Forward(real, imag, count));
        for (int i = 0; i < c.n; ++i)
        {
            CHECK(std::fabs(real[i] - c.outReal[i]) < 0.001f);
            CHECK(std::fabs(imag[i] - c.outImag[i]) < 0.001f);
        }
        CHECK(FftKernels::Magnitude(real, imag, magnitude, count));
        for (int i = 0; i < c.n; ++i)
        {
            CHECK(std::fabs(magnitude[i] - c.magnitude[i]) < 0.001f);
        }
    }

    CHECK_SECTION("本体283 / 往返与非法长度");
    {
        const Float32 source[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        Float32 real[8] = {};
        Float32 imag[8] = {};
        for (int i = 0; i < 8; ++i) { real[i] = source[i]; }
        CHECK(FftKernels::Forward(real, imag, 8));
        CHECK(FftKernels::Inverse(real, imag, 8));
        for (int i = 0; i < 8; ++i)
        {
            CHECK(std::fabs(real[i] - source[i]) < 0.001f);
            CHECK(std::fabs(imag[i]) < 0.001f);
        }

        // 非 2 的幂：返回 false 且不改数据
        Float32 untouchedReal[6] = {1, 2, 3, 4, 5, 6};
        Float32 untouchedImag[6] = {};
        CHECK(!FftKernels::Forward(untouchedReal, untouchedImag, 6));
        CHECK(untouchedReal[0] == 1.0f && untouchedReal[5] == 6.0f);
        CHECK(!FftKernels::Forward(nullptr, untouchedImag, 8));
        CHECK(!FftKernels::Inverse(untouchedReal, nullptr, 8));
        CHECK(!FftKernels::Magnitude(nullptr, untouchedImag, untouchedReal, 8));

        // n = 1 是恒等
        Float32 singleReal[1] = {3.5f};
        Float32 singleImag[1] = {1.5f};
        CHECK(FftKernels::Forward(singleReal, singleImag, 1));
        CHECK(singleReal[0] == 3.5f && singleImag[0] == 1.5f);
    }
}
