// ============================================================================
//  第 219 轮：滑动窗口进阶（1 文件 / 4 能力，放 Extension）
//  oracle：tools/round219_oracle.py
//  审计角度：窗口收缩用 SizeType 时只在 left<right 前提下自增，不做 --；
//  "和 >= K 的最短子数组"因元素可为负，必须用前缀和单调队列而非双指针。
// ============================================================================
#include "../Extension/Algorithms/MonotonicWindowClassics.h"

void TestRound219()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using W = Algorithms::MonotonicWindowClassics;

    CHECK_SECTION("扩展219 / 和 >= K 的最短子数组");
    for (const auto& c : SkKCases)
    {
        CHECK(W::ShortestSubarraySumAtLeastK(
            c.values, static_cast<SizeType>(c.count), static_cast<Int64>(c.target)) == c.expected);
    }
    {
        // 负数场景：普通双指针会漏解
        // {2,-1,2,1,-3}：下标 2..3 的 2+1=3 长度为 2，比 0..2 的 3 更短
        const Int32 negative[5] = {2, -1, 2, 1, -3};
        CHECK(W::ShortestSubarraySumAtLeastK(negative, 5, 3) == 2);
        CHECK(W::ShortestSubarraySumAtLeastK(nullptr, 0, 1) == -1);
    }

    CHECK_SECTION("扩展219 / 绝对差 <= limit 的最长子数组");
    for (const auto& c : AdCases)
    {
        CHECK(static_cast<int>(W::LongestSubarrayAbsDiffLimit(
            c.values, static_cast<SizeType>(c.count), static_cast<Int64>(c.limit)))
              == c.expected);
    }

    CHECK_SECTION("扩展219 / 最多替换 K 次的最长重复字符");
    for (const auto& c : LrKCases)
    {
        CHECK(static_cast<int>(W::LongestRepeatingCharReplacement(
            StringView(c.text), static_cast<SizeType>(c.k))) == c.expected);
    }

    CHECK_SECTION("扩展219 / 最多翻转 K 个 0");
    for (const auto& c : FlipOnesCases)
    {
        CHECK(static_cast<int>(W::MaxConsecutiveOnesIII(
            c.values, static_cast<SizeType>(c.count), static_cast<SizeType>(c.flips)))
              == c.expected);
    }
    {
        // flips 大于 0 的个数时整段都可用
        const Int32 values[4] = {0, 0, 1, 0};
        CHECK(W::MaxConsecutiveOnesIII(values, 4, 9) == 4);
        CHECK(W::MaxConsecutiveOnesIII(values, 4, 0) == 1);
    }
}
