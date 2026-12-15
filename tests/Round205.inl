// ============================================================================
//  第 205 轮：哈希与前缀和（1 文件 / 4 能力）
//  oracle：tools/round205_oracle.py
//  审计角度：有符号溢出 —— 前缀和与补数计算全用 Int64。
// ============================================================================
#include "../Extension/Algorithms/HashPrefixClassics.h"

void TestRound205()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using H = Algorithms::HashPrefixClassics;

    CHECK_SECTION("算法205 / 两数之和");
    for (const auto& c : TwNCases)
    {
        CHECK(H::TwoSumIndices(c.values, static_cast<SizeType>(c.count), c.target) == c.expected);
    }

    CHECK_SECTION("算法205 / 和为 K 的子数组");
    for (const auto& c : SkNCases)
    {
        CHECK(H::CountSubarraysWithSum(c.values, static_cast<SizeType>(c.count), c.k) == c.expected);
    }

    CHECK_SECTION("算法205 / 最长均衡子串");
    for (const auto& c : LbNCases)
    {
        CHECK(static_cast<int>(H::LongestBalancedSubstring(StringView(c.text))) == c.expected);
    }

    CHECK_SECTION("算法205 / 四数相加");
    for (const auto& c : FsNCases)
    {
        CHECK(H::CountFourSumZero(c.a, c.b, c.c, c.d, static_cast<SizeType>(c.n)) == c.expected);
    }
    // 回归：Int32 累加会在大值数组上溢出
    const Int32 large[3] = {2000000000, 2000000000, 2000000000};
    CHECK(H::CountSubarraysWithSum(large, 3, 2000000000) == 3);
}
