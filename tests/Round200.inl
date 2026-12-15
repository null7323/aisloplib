// ============================================================================
//  第 200 批：二叉树八件套（1 文件 / 8 能力）
//  oracle：tools/round200_oracle.py
//  编写期抓出真 bug：IsValidBst 的左/右子树边界传反且缺上界 → 改为
//  (lower, upper) 双参数递归。
// ============================================================================
#include "../Extension/Algorithms/BinaryTreeClassics.h"

void TestRound200()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    using Tree = Algorithms::BinaryTreeClassics;

    CHECK_SECTION("算法200 / 相同树");
    for (const auto& c : StTreeCases)
    {
        CHECK(Tree::IsSameTree(c.a, 14, c.b, 14) ? (c.same != 0) : (c.same == 0));
    }

    CHECK_SECTION("算法200 / 对称树");
    for (const auto& c : SyTreeCases)
    {
        CHECK(Tree::IsSymmetric(c.values, 14) ? (c.symmetric != 0) : (c.symmetric == 0));
    }

    CHECK_SECTION("算法200 / 验证 BST");
    for (const auto& c : BsvCases)
    {
        CHECK(Tree::IsValidBst(c.values, 14) ? (c.valid != 0) : (c.valid == 0));
    }

    CHECK_SECTION("算法200 / 最近公共祖先");
    for (const auto& c : LcaNCases)
    {
        CHECK(Tree::LowestCommonAncestor(c.values, 14, c.p, c.q) == c.expected);
    }

    CHECK_SECTION("算法200 / BST 第 K 小");
    for (const auto& c : KthNCases)
    {
        CHECK(Tree::KthSmallest(c.values, 14, static_cast<SizeType>(c.k)) == c.expected);
    }

    CHECK_SECTION("算法200 / 路径和存在");
    for (const auto& c : PsumNCases)
    {
        CHECK(Tree::HasPathSum(c.values, 14, c.target) ? (c.expected != 0) : (c.expected == 0));
    }

    CHECK_SECTION("算法200 / 层序遍历");
    for (const auto& c : LevelNCases)
    {
        Int32 output[14] = {0};
        const SizeType count = Tree::LevelOrder(c.values, 14, output, 14);
        CHECK(static_cast<int>(count) == c.size);
        for (int i = 0; i < c.size; ++i) { CHECK(output[i] == c.result[i]); }
    }

    CHECK_SECTION("算法200 / 最大深度");
    for (const auto& c : DepthNCases)
    {
        CHECK(static_cast<int>(Tree::MaxDepth(c.values, 14)) == c.expected);
    }
}
