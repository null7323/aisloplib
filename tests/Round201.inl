// ============================================================================
//  第 201 批：矩阵 DP 四件套（1 文件 / 4 能力）
//  oracle：tools/round201_oracle.py
// ============================================================================
#include "../Extension/Algorithms/MatrixDpClassics.h"

void TestRound201()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("算法201 / 最大正方形");
    for (const auto& c : SquareNCases)
    {
        CHECK(static_cast<int>(Algorithms::MatrixDpClassics::MaximalSquare(
            c.cells, static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols))) == c.expected);
    }

    CHECK_SECTION("算法201 / 最大加号");
    for (const auto& c : PlusNCases)
    {
        CHECK(static_cast<int>(Algorithms::MatrixDpClassics::LargestPlusSign(
            c.cells, static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols))) == c.expected);
    }

    CHECK_SECTION("算法201 / 最长有效括号");
    for (const auto& c : VpairNCases)
    {
        CHECK(static_cast<int>(Algorithms::MatrixDpClassics::LongestValidParentheses(
            StringView(c.text))) == c.expected);
    }

    CHECK_SECTION("算法201 / 计数二进制子串");
    for (const auto& c : BinSubNCases)
    {
        CHECK(Algorithms::MatrixDpClassics::CountBinarySubstrings(
            StringView(c.text)) == c.expected);
    }
}
