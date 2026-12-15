// ============================================================================
//  第 584 批：SuffixTree 压缩后缀树
//  oracle：构建与规模、子串查找、出现次数（含后缀终止于内部节点）、
//          最长重复子串、不同子串计数、重建与空文本。
// ============================================================================
#include "../ASL/Algorithms/SuffixTree.h"

static void TestRound584()
{
    using namespace ASL;
    using namespace ASL::Algorithms;

    CHECK_SECTION("后缀树584 / 构建与规模");
    {
        SuffixTree tree(StringView("banana"));
        CHECK(!tree.IsEmpty());
        CHECK(tree.Size() == 6);
        CHECK(tree.Text() == String("banana"));
        CHECK(tree.NodeCount() > 6);
        CHECK(tree.EdgeCount() == tree.NodeCount() - 1);
        SuffixTree emptyTree;
        CHECK(emptyTree.IsEmpty());
        CHECK(emptyTree.NodeCount() == 0);
        CHECK(emptyTree.EdgeCount() == 0);
    }

    CHECK_SECTION("后缀树584 / 子串查找与出现次数");
    {
        SuffixTree tree(StringView("banana"));
        CHECK(tree.Contains(StringView("ban")));
        CHECK(tree.Contains(StringView("ana")));
        CHECK(tree.Contains(StringView("nan")));
        CHECK(tree.Contains(StringView("a")));
        CHECK(tree.Contains(StringView("banana")));
        CHECK(tree.Contains(StringView("")));
        CHECK(!tree.Contains(StringView("bananas")));
        CHECK(!tree.Contains(StringView("xyz")));
        CHECK(!tree.Contains(StringView("baa")));
        CHECK(tree.CountOccurrences(StringView("a")) == 3);
        CHECK(tree.CountOccurrences(StringView("an")) == 2);
        CHECK(tree.CountOccurrences(StringView("na")) == 2);
        CHECK(tree.CountOccurrences(StringView("ana")) == 2);
        CHECK(tree.CountOccurrences(StringView("nana")) == 1);
        CHECK(tree.CountOccurrences(StringView("banana")) == 1);
        CHECK(tree.CountOccurrences(StringView("x")) == 0);
        CHECK(tree.CountOccurrences(StringView("")) == 6);
        // 后缀 "a" 终止于内部节点：出现次数必须包含该终止后缀
        CHECK(tree.Contains(StringView("a")));
        CHECK(tree.CountOccurrences(StringView("a")) == 3);
    }

    CHECK_SECTION("后缀树584 / 最长重复子串与不同子串");
    {
        SuffixTree tree(StringView("banana"));
        String repeated;
        CHECK(tree.LongestRepeatedSubstring(repeated) == 3);
        CHECK(repeated == String("ana"));
        CHECK(tree.DistinctSubstrings() == 15);

        SuffixTree four(StringView("aaaa"));
        String out;
        CHECK(four.LongestRepeatedSubstring(out) == 3);
        CHECK(out == String("aaa"));
        CHECK(four.DistinctSubstrings() == 4);
        CHECK(four.CountOccurrences(StringView("aa")) == 3);

        SuffixTree unique(StringView("abc"));
        String none;
        CHECK(unique.LongestRepeatedSubstring(none) == 0);
        CHECK(none.IsEmpty());
        CHECK(unique.DistinctSubstrings() == 6);

        SuffixTree single(StringView("a"));
        String singleOut;
        CHECK(single.LongestRepeatedSubstring(singleOut) == 0);
        CHECK(single.DistinctSubstrings() == 1);
    }

    CHECK_SECTION("后缀树584 / 重建与清空");
    {
        SuffixTree tree(StringView("mississippi"));
        CHECK(tree.CountOccurrences(StringView("issi")) == 2);
        CHECK(tree.CountOccurrences(StringView("ss")) == 2);
        CHECK(!tree.Contains(StringView("msi")));
        tree.Build(StringView("ab"));
        CHECK(tree.Size() == 2);
        CHECK(tree.Text() == String("ab"));
        CHECK(tree.CountOccurrences(StringView("a")) == 1);
        CHECK(tree.DistinctSubstrings() == 3);
        tree.Clear();
        CHECK(tree.IsEmpty());
        CHECK(tree.NodeCount() == 0);
        CHECK(!tree.Contains(StringView("a")));
        CHECK(tree.CountOccurrences(StringView("a")) == 0);
    }
}
