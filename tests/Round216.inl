// ============================================================================
//  第 216 轮：回溯（1 文件 / 6 能力，放 Extension）
//  oracle：tools/round216_oracle.py
//  编写期抓出真 bug：单词搜索在"当前格已消费完整词"时没有直接返回 true，
//  单字符词放在无邻居的格子上（1x1 网格）必然失败 → 补 depth+1==len 的基线。
// ============================================================================
#include "../Extension/Algorithms/BacktrackingClassics.h"

void TestRound216()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using B = Algorithms::BacktrackingClassics;

    CHECK_SECTION("扩展216 / 去重全排列");
    for (const auto& c : PermuteCases)
    {
        CHECK(static_cast<int>(B::CountDistinctPermutations(StringView(c.text)))
              == c.expected);
    }
    CHECK(B::CountDistinctPermutations(StringView("")) == 1);   // 空排列算 1 种

    CHECK_SECTION("扩展216 / 组合总和");
    for (const auto& c : CombSumCases)
    {
        CHECK(B::CountCombinationSums(c.values, static_cast<SizeType>(c.count), c.target)
              == c.expected);
    }
    CHECK(B::CountCombinationSums(nullptr, 0, 5) == 0);
    {
        const Int32 values[1] = {3};
        CHECK(B::CountCombinationSums(values, 1, 0) == 1);   // 目标和 0 → 空组合
    }

    CHECK_SECTION("扩展216 / 不同子集");
    for (const auto& c : SubsetCases)
    {
        CHECK(B::CountDistinctSubsets(c.values, static_cast<SizeType>(c.count)) == c.expected);
    }
    CHECK(B::CountDistinctSubsets(nullptr, 0) == 1);

    CHECK_SECTION("扩展216 / N 皇后");
    for (const auto& c : QueenCases)
    {
        CHECK(static_cast<int>(B::CountNQueens(static_cast<SizeType>(c.n))) == c.expected);
    }
    CHECK(B::CountNQueens(0) == 0);
    CHECK(B::CountNQueens(30) == 0);   // 超出位掩码范围直接返回 0，不 UB

    CHECK_SECTION("扩展216 / 括号生成");
    for (const auto& c : ParenGenCases)
    {
        CHECK(B::CountValidParentheses(static_cast<SizeType>(c.pairs)) == c.expected);
    }

    CHECK_SECTION("扩展216 / 单词搜索");
    for (const auto& c : WordSearchCases)
    {
        CHECK((B::WordSearchExists(c.cells, static_cast<SizeType>(c.rows),
                                   static_cast<SizeType>(c.cols), StringView(c.word)) ? 1 : 0)
              == c.expected);
    }
    {
        // 单字符词 + 1x1 网格（编写期 bug 的回归用例）
        const char single[1] = {'A'};
        CHECK(B::WordSearchExists(single, 1, 1, StringView("A")));
        CHECK(!B::WordSearchExists(single, 1, 1, StringView("B")));
        CHECK(!B::WordSearchExists(single, 1, 1, StringView("AA")));
        // 同一格不能被重复使用
        const char row[2] = {'A', 'B'};
        CHECK(!B::WordSearchExists(row, 1, 2, StringView("ABA")));
    }
}
