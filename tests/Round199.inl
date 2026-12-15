// ============================================================================
//  第 199 轮：位运算（1 文件 / 4 能力）
//  oracle：tools/round199_oracle.py
// ============================================================================
#include "../Extension/Algorithms/BitClassics.h"

void TestRound199()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("算法199 / 只出现一次的两个数");
    for (const auto& c : SnNCases)
    {
        Int32 first = 0;
        Int32 second = 0;
        Algorithms::BitClassics::SingleNumbers(
            c.nums, static_cast<SizeType>(c.count), first, second);
        CHECK(first == c.first);
        CHECK(second == c.second);
    }

    CHECK_SECTION("算法199 / 3 的幂");
    for (const auto& c : P3NCases)
    {
        CHECK((Algorithms::BitClassics::IsPowerOfThree(c.value) ? 1 : 0) == c.expected);
    }

    CHECK_SECTION("算法199 / 范围按位与");
    for (const auto& c : BaNCases)
    {
        CHECK(Algorithms::BitClassics::RangeBitwiseAnd(c.left, c.right) == c.expected);
    }

    CHECK_SECTION("算法199 / 缺失数字");
    for (const auto& c : MnNCases)
    {
        CHECK(Algorithms::BitClassics::MissingNumber(
            c.nums, static_cast<SizeType>(c.count)) == c.expected);
    }
}
