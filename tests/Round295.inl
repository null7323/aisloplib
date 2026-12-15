// ============================================================================
//  第 295 轮：直方图（1 文件 / 4 能力，本体 Numerics）
//  oracle：tools/round295_oracle.py
//  [low, high] 闭区间；high 归入最后一桶；越界值丢弃。
// ============================================================================
#include "../ASL/Numerics/HistogramKernels.h"

#include <cmath>

void TestRound295()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using namespace ::ASL::Numerics;

    CHECK_SECTION("本体295 / 计数、百分位与均衡映射");
    for (const auto& c : Hg295Cases)
    {
        UInt32 bins[8] = {};
        UInt32 mapping[8] = {};
        const SizeType binCount = static_cast<SizeType>(c.bins);
        (void)HistogramKernels::BuildHistogram(c.values, static_cast<SizeType>(c.count),
                                          c.low, c.high, bins, binCount);
        for (int i = 0; i < c.bins; ++i)
        {
            CHECK(bins[i] == static_cast<UInt32>(c.counts[i]));
        }
        CHECK(static_cast<int>(HistogramKernels::PercentileBin(bins, binCount, c.percent))
              == c.percentileBin);
        CHECK(std::fabs(HistogramKernels::BinCenter(c.low, c.high, binCount,
                                                     static_cast<SizeType>(c.percentileBin))
                        - c.percentileValue) < 0.001f);
        HistogramKernels::EqualizeMap(bins, binCount, mapping);
        for (int i = 0; i < c.bins; ++i)
        {
            CHECK(mapping[i] == static_cast<UInt32>(c.map[i]));
        }
    }

    CHECK_SECTION("本体295 / 边界值、空直方图与空指针");
    {
        UInt32 bins[4] = {};
        // 恰好等于 low / high 都应计入；越界丢弃
        const Float32 values[5] = {0.0f, 1.0f, 2.0f, -0.5f, 2.5f};
        const UInt32 total = HistogramKernels::BuildHistogram(values, 5, 0.0f, 2.0f, bins, 4);
        CHECK(total == 3);
        CHECK(bins[0] == 1 && bins[3] == 1);

        // low == high：全部进第 0 桶
        UInt32 flatBins[3] = {};
        const Float32 flatValues[3] = {1.0f, 1.0f, 1.0f};
        CHECK(HistogramKernels::BuildHistogram(flatValues, 3, 1.0f, 1.0f, flatBins, 3) == 3);
        CHECK(flatBins[0] == 3);

        // 空直方图：百分位 0、映射全 0
        UInt32 empty[4] = {};
        CHECK(HistogramKernels::PercentileBin(empty, 4, 50.0f) == 0);
        UInt32 mapping[4] = {9, 9, 9, 9};
        HistogramKernels::EqualizeMap(empty, 4, mapping);
        for (int i = 0; i < 4; ++i) { CHECK(mapping[i] == 0); }

        // 空指针与零桶
        CHECK(HistogramKernels::BuildHistogram(nullptr, 4, 0.0f, 1.0f, bins, 4) == 0);
        HistogramKernels::EqualizeMap(nullptr, 4, mapping);
        CHECK(HistogramKernels::PercentileBin(nullptr, 4, 50.0f) == 0);
        CHECK(HistogramKernels::BinCenter(0.0f, 1.0f, 0, 0) == 0.0f);
        CHECK(HistogramKernels::BinCenter(0.0f, 1.0f, 4, 9) == 0.0f);
    }
}
