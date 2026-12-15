// ============================================================================
//  第 298 轮：重叠保留卷积（1 文件 / 3 能力，本体 Numerics）
//  oracle：tools/round298_oracle.py
//  每块多取 kernelLength−1 个历史样本，IFFT 后丢掉前半段。
// ============================================================================
#include "../ASL/Numerics/BlockConvolution.h"

#include <cmath>

void TestRound298()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    static_assert(BlockConvolution::OutputLength(8, 4) == 11);
    static_assert(BlockConvolution::RequiredScratch(4) == 32);

    CHECK_SECTION("本体298 / 与直算卷积对拍");
    for (const auto& c : Os298Cases)
    {
        Float32 output[40] = {};
        Float32 scratch[512] = {};
        CHECK(BlockConvolution::Convolve(c.signal, static_cast<SizeType>(c.signalLength),
                                          c.kernel, static_cast<SizeType>(c.kernelLength),
                                          static_cast<SizeType>(c.blockSize), output,
                                          static_cast<SizeType>(c.outputLength),
                                          scratch, 512));
        for (int i = 0; i < c.outputLength; ++i)
        {
            CHECK(std::fabs(output[i] - c.expected[i]) < 0.002f);
        }
    }

    CHECK_SECTION("本体298 / 容量、块大小与 scratch");
    {
        const Float32 signal[8] = {1, 2, 3, 4, 5, 6, 7, 8};
        const Float32 kernel[3] = {1, -1, 1};
        Float32 output[16] = {};
        Float32 scratch[512] = {};
        // 块大小必须是 2 的幂
        CHECK(!BlockConvolution::Convolve(signal, 8, kernel, 3, 3, output, 16,
                                           scratch, 512));
        CHECK(!BlockConvolution::Convolve(signal, 8, kernel, 3, 1, output, 16,
                                           scratch, 512));
        // 输出容量不足
        CHECK(!BlockConvolution::Convolve(signal, 8, kernel, 3, 4, output, 2,
                                           scratch, 512));
        // scratch 不足
        CHECK(!BlockConvolution::Convolve(signal, 8, kernel, 3, 4, output, 16,
                                           scratch, 8));
        // 空指针
        CHECK(!BlockConvolution::Convolve(nullptr, 8, kernel, 3, 4, output, 16,
                                           scratch, 512));
        // 正常路径：块 4 与块 8 结果一致
        Float32 withFour[16] = {};
        Float32 withEight[16] = {};
        CHECK(BlockConvolution::Convolve(signal, 8, kernel, 3, 4, withFour, 16,
                                          scratch, 512));
        CHECK(BlockConvolution::Convolve(signal, 8, kernel, 3, 8, withEight, 16,
                                          scratch, 512));
        for (int i = 0; i < 10; ++i)
        {
            CHECK(std::fabs(withFour[i] - withEight[i]) < 0.001f);
        }
    }
}
