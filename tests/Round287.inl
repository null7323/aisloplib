// ============================================================================
//  第 287 轮：FFT 卷积（1 文件 / 4 能力，本体 Numerics）
//  oracle：tools/round287_oracle.py
//  重叠相加；scratch 由调用方提供，模块内部零分配。
// ============================================================================
#include "../ASL/Numerics/FftConvolution.h"

#include <cmath>

void TestRound287()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    static_assert(FftConvolution::OutputLength(8, 4) == 11);
    static_assert(FftConvolution::TransformLength(4) == 8);
    static_assert(FftConvolution::OutputLength(0, 4) == 0);

    CHECK_SECTION("本体287 / 与直算卷积对拍");
    for (const auto& c : Fc287Cases)
    {
        Float32 output[32] = {};
        Float32 scratch[256] = {};
        const SizeType signalLength = static_cast<SizeType>(c.signalLength);
        const SizeType kernelLength = static_cast<SizeType>(c.kernelLength);
        const SizeType outputLength = static_cast<SizeType>(c.outputLength);

        CHECK(FftConvolution::Convolve(c.signal, signalLength, c.kernel, kernelLength,
                                        output, 32, scratch, 256));
        for (SizeType i = 0; i < outputLength; ++i)
        {
            CHECK(std::fabs(output[i] - c.expected[i]) < 0.001f);
        }
    }

    CHECK_SECTION("本体287 / 容量、scratch 与非法输入");
    {
        const Float32 signal[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        const Float32 kernel[3] = {1, -1, 1};
        Float32 output[32] = {};
        Float32 smallScratch[4] = {};
        Float32 untouched[10] = {7, 7, 7, 7, 7, 7, 7, 7, 7, 7};

        CHECK(!FftConvolution::Convolve(signal, 8, kernel, 3, untouched, 2,
                                         smallScratch, 4));   // 输出容量不足
        CHECK(untouched[0] == 7.0f);
        CHECK(!FftConvolution::Convolve(signal, 8, nullptr, 3, output, 32,
                                         smallScratch, 4));
        CHECK(!FftConvolution::Convolve(signal, 8, kernel, 3, output, 32, nullptr, 0));
        CHECK(!FftConvolution::Convolve(signal, 0, kernel, 3, output, 32,
                                         smallScratch, 4));
        CHECK(FftConvolution::RequiredScratch(3) == FftConvolution::TransformLength(3) * 4);
    }
}
