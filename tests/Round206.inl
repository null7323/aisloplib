// ============================================================================
//  第 206 轮：二分与选择（1 文件 / 5 能力）
//  oracle：tools/round206_oracle.py
//  审计角度：中点溢出 —— 一律写 low + (high - low) / 2，不用 (low+high)/2。
// ============================================================================
#include "../Extension/Algorithms/BinarySearchClassics.h"

void TestRound206()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using B = Algorithms::BinarySearchClassics;

    CHECK_SECTION("算法206 / 旋转数组搜索");
    for (const auto& c : RsNCases)
    {
        CHECK(B::SearchRotated(c.values, static_cast<SizeType>(c.count), c.target) == c.expected);
    }

    CHECK_SECTION("算法206 / 二分边界");
    for (const auto& c : BdBoundCases)
    {
        CHECK(static_cast<int>(B::LowerBound(c.values, static_cast<SizeType>(c.count), c.target)) == c.lower);
        CHECK(B::UpperBoundIndex(c.values, static_cast<SizeType>(c.count), c.target) == c.upper);
    }

    CHECK_SECTION("算法206 / 快速选择");
    for (const auto& c : QsNCases)
    {
        Int32 values[12];
        for (int i = 0; i < 12; ++i) { values[i] = c.values[i]; }
        CHECK(B::QuickSelect(values, static_cast<SizeType>(c.count), static_cast<SizeType>(c.k)) == c.expected);
    }

    CHECK_SECTION("算法206 / 螺旋矩阵");
    for (const auto& c : SpMNCases)
    {
        Int32 output[20] = {0};
        const SizeType produced = B::SpiralOrder(
            c.cells, static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols), output);
        CHECK(static_cast<int>(produced) == c.rows * c.cols);
        for (int i = 0; i < c.rows * c.cols; ++i) { CHECK(output[i] == c.result[i]); }
    }

    CHECK_SECTION("算法206 / 旋转矩阵");
    for (const auto& c : RtMNCases)
    {
        Int32 output[9] = {0};
        B::Rotate90(c.cells, static_cast<SizeType>(c.n), output);
        for (int i = 0; i < c.n * c.n; ++i) { CHECK(output[i] == c.expected[i]); }
    }
}
