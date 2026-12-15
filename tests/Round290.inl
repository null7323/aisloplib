// ============================================================================
//  第 290 轮：实数 FFT（1 文件 / 3 能力，本体 Numerics）
//  oracle：tools/round290_oracle.py
//  N 点实信号 → N/2+1 频点；逆变换重建原信号。
// ============================================================================
#include "../ASL/Numerics/RealFft.h"
#include "../ASL/Numerics/FftKernels.h"

#include <cmath>

void TestRound290()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    static_assert(RealFft::BinCount(8) == 5);
    static_assert(RealFft::BinCount(1) == 0);

    CHECK_SECTION("本体290 / 频谱与复数 FFT 一致");
    for (const auto& c : Rf290Cases)
    {
        const SizeType count = static_cast<SizeType>(c.n);
        Float32 real[9] = {};
        Float32 imag[9] = {};
        CHECK(RealFft::Forward(c.input, count, real, imag));
        for (int k = 0; k < c.n / 2 + 1; ++k)
        {
            CHECK(std::fabs(real[k] - c.outReal[k]) < 0.002f);
            CHECK(std::fabs(imag[k] - c.outImag[k]) < 0.002f);
        }

        // 与复数 FFT 的前 N/2+1 个频点对拍
        Float32 complexReal[16] = {};
        Float32 complexImag[16] = {};
        for (int t = 0; t < c.n; ++t) { complexReal[t] = c.input[t]; }
        CHECK(FftKernels::Forward(complexReal, complexImag, count));
        for (int k = 0; k < c.n / 2 + 1; ++k)
        {
            CHECK(std::fabs(complexReal[k] - real[k]) < 0.002f);
            CHECK(std::fabs(complexImag[k] - imag[k]) < 0.002f);
        }

        Float32 restored[16] = {};
        CHECK(RealFft::Inverse(real, imag, static_cast<SizeType>(c.n / 2 + 1),
                                restored, count));
        for (int t = 0; t < c.n; ++t)
        {
            CHECK(std::fabs(restored[t] - c.input[t]) < 0.002f);
        }
    }

    CHECK_SECTION("本体290 / 非法长度与空指针");
    {
        Float32 real[9] = {};
        Float32 imag[9] = {};
        Float32 data[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        CHECK(!RealFft::Forward(data, 6, real, imag));      // 非 2 的幂
        CHECK(!RealFft::Forward(data, 2, real, imag));      // 太短
        CHECK(!RealFft::Forward(nullptr, 8, real, imag));
        CHECK(!RealFft::Forward(data, 8, nullptr, imag));
        Float32 output[8] = {};
        CHECK(!RealFft::Inverse(real, imag, 3, output, 8)); // bins 不匹配
        CHECK(!RealFft::Inverse(real, imag, 5, nullptr, 8));
    }
}
