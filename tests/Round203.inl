// ============================================================================
//  第 203 轮：数组双指针（1 文件 / 6 能力）
//  oracle：tools/round203_oracle.py
//  审计角度：无符号索引回退 —— 所有对撞/收缩指针改用 Int64。
// ============================================================================
#include "../Extension/Algorithms/ArrayTwoPointer.h"

void TestRound203()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using A = Algorithms::ArrayTwoPointer;

    CHECK_SECTION("算法203 / 三数之和");
    for (const auto& c : Ts3NCases)
    {
        CHECK(static_cast<int>(A::CountThreeSum(c.values, static_cast<SizeType>(c.count))) == c.expected);
    }

    CHECK_SECTION("算法203 / 盛水容器");
    for (const auto& c : CwNCases)
    {
        CHECK(A::MaxWaterArea(c.heights, static_cast<SizeType>(c.count)) == c.expected);
    }

    CHECK_SECTION("算法203 / 颜色分类");
    for (const auto& c : ScNCases)
    {
        Int32 values[12];
        for (int i = 0; i < 12; ++i) { values[i] = c.values[i]; }
        A::SortColors(values, static_cast<SizeType>(c.count));
        for (int i = 0; i < c.count; ++i) { CHECK(values[i] == c.expected[i]); }
    }

    CHECK_SECTION("算法203 / 移动零");
    for (const auto& c : MzNCases)
    {
        Int32 values[12];
        for (int i = 0; i < 12; ++i) { values[i] = c.values[i]; }
        A::MoveZeroes(values, static_cast<SizeType>(c.count));
        for (int i = 0; i < c.count; ++i) { CHECK(values[i] == c.expected[i]); }
    }

    CHECK_SECTION("算法203 / 合并有序数组");
    for (const auto& c : MgNCases)
    {
        Int32 first[12];
        for (int i = 0; i < 12; ++i) { first[i] = c.a[i]; }
        A::MergeSortedInPlace(first, static_cast<SizeType>(c.m), c.b, static_cast<SizeType>(c.n));
        for (int i = 0; i < c.m + c.n; ++i) { CHECK(first[i] == c.expected[i]); }
    }

    CHECK_SECTION("算法203 / 旋转数组");
    for (const auto& c : RaNCases)
    {
        Int32 values[10];
        for (int i = 0; i < 10; ++i) { values[i] = c.values[i]; }
        A::RotateRight(values, static_cast<SizeType>(c.count), static_cast<SizeType>(c.k));
        for (int i = 0; i < c.count; ++i) { CHECK(values[i] == c.expected[i]); }
    }
}
