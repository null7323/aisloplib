// ============================================================================
//  第 207 轮：数学经典（1 文件 / 6 能力）
//  oracle：tools/round207_oracle.py
//  审计角度：负数取模与乘法溢出 —— 反转用 Int64 承接绝对值并在乘加前判溢出；
//  平方根/筛法的乘法用 Int64。
// ============================================================================
#include "../Extension/Algorithms/MathClassics.h"

void TestRound207()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using M = Algorithms::MathClassics;

    CHECK_SECTION("数学207 / 整数反转");
    for (const auto& c : RiNCases)
    {
        CHECK(M::ReverseInteger(c.value) == c.expected);
    }

    CHECK_SECTION("数学207 / Excel 列名");
    for (const auto& c : ExNCases)
    {
        CHECK(M::ColumnName(c.number) == StringView(c.name));
        CHECK(M::ColumnNumber(StringView(c.name)) == c.number);
    }

    CHECK_SECTION("数学207 / 阶乘尾零");
    for (const auto& c : FzNCases)
    {
        CHECK(M::TrailingZeroes(c.n) == c.expected);
    }

    CHECK_SECTION("数学207 / 快乐数");
    for (const auto& c : HpNCases)
    {
        CHECK((M::IsHappy(c.n) ? 1 : 0) == c.expected);
    }

    CHECK_SECTION("数学207 / 整数平方根");
    for (const auto& c : SqNCases)
    {
        CHECK(M::IntegerSqrt(c.n) == c.expected);
    }

    CHECK_SECTION("数学207 / 质数计数");
    for (const auto& c : PcNCases)
    {
        CHECK(static_cast<int>(M::CountPrimes(c.n)) == c.expected);
    }
}
