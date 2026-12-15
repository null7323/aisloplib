// ============================================================================
//  第 113 轮：李超树 / 滚动哈希 / 莫队 / 二进制字典树
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md 与 tools/round113_oracle.py）：
//  * 李超树对 Python 暴力 max 4 组 × 20 查询；
//  * 滚动哈希对 Python 直接子串比较/LCP 5 组；
//  * 莫队对 Python set 计数 3 组 × 30 查询；
//  * 二进制字典树对 Python 暴力异或 4 组 × 40 操作。
// ============================================================================
void TestRound113()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 李超树
    {
        CHECK_SECTION("算法113 / 李超树直线最大值");
        for (const auto& c : LcCases)
        {
            Algorithms::LiChaoTree<Int64> tree;
            CHECK(tree.Build(c.xs, c.xs + c.xCount));
            CHECK(tree.Count() == static_cast<SizeType>(c.xCount));
            CHECK(tree.Empty());
            for (int i = 0; i < c.lineCount; ++i)
            {
                tree.AddLine(c.lines[i].k, c.lines[i].b);
            }
            CHECK(!tree.Empty());
            for (int p = 0; p < c.pointCount; ++p)
            {
                Int64 value = 0;
                CHECK(tree.Query(c.points[p].x, value));
                CHECK(value == c.points[p].expected);
            }
        }

        Algorithms::LiChaoTree<Int64> empty;
        CHECK(!empty.Build(static_cast<const Int64*>(nullptr), static_cast<const Int64*>(nullptr)));
        Int64 value = 0;
        CHECK(!empty.Query(0, value));
        empty.AddLine(1, 0);   // 空树 no-op

        Int64 xs[3] = {0, 1, 2};
        Algorithms::LiChaoTree<Int64> tree;
        CHECK(tree.Build(xs, xs + 3));
        CHECK(!tree.Query(1, value));     // 无线
        tree.AddLine(1, 0);               // y = x
        tree.AddLine(-1, 4);              // y = 4 - x
        CHECK(tree.Query(0, value) && value == 4);
        CHECK(tree.Query(1, value) && value == 3);
        CHECK(tree.Query(2, value) && value == 2);   // max(2, 4-2)
        CHECK(!tree.Query(5, value));     // x 不在定义域
    }

    // 2) 滚动哈希
    {
        CHECK_SECTION("文本113 / 滚动哈希子串相等与LCP");
        for (const auto& c : RhCases)
        {
            Text::RollingHash hash;
            hash.Build(String(c.text));
            for (int i = 0; i < c.compareCount; ++i)
            {
                const auto& cmp = c.compares[i];
                CHECK(hash.Equal(static_cast<SizeType>(cmp.s1), static_cast<SizeType>(cmp.l1),
                                 static_cast<SizeType>(cmp.s2), static_cast<SizeType>(cmp.l2))
                      == (cmp.equal != 0));
            }
            for (int i = 0; i < c.lcpCount; ++i)
            {
                const auto& lcp = c.lcps[i];
                CHECK(hash.LongestCommonPrefix(static_cast<SizeType>(lcp.s1),
                                               static_cast<SizeType>(lcp.s2))
                      == static_cast<SizeType>(lcp.expected));
            }
        }

        Text::RollingHash hash;
        hash.Build(String("abcabc"));
        CHECK(hash.Length() == 6);
        CHECK(hash.Equal(0, 3, 3, 3));       // "abc" == "abc"
        CHECK(!hash.Equal(0, 3, 1, 3));      // "abc" != "bca"
        CHECK(!hash.Equal(0, 2, 0, 3));      // 长度不同
        CHECK(hash.LongestCommonPrefix(0, 3) == 3);
        CHECK(hash.LongestCommonPrefix(0, 1) == 0);
        CHECK(hash.LongestCommonPrefix(0, 99) == 0);   // 越界
        CHECK(!hash.Equal(4, 3, 0, 3));      // 越界

        Text::RollingHash emptyHash;
        emptyHash.Build(String());
        CHECK(emptyHash.Length() == 0);
        CHECK(!emptyHash.Equal(0, 1, 0, 1));
        CHECK(emptyHash.LongestCommonPrefix(0, 0) == 0);
    }

    // 3) 莫队
    {
        CHECK_SECTION("算法113 / 莫队区间不同元素计数");
        for (const auto& c : MoCases)
        {
            Algorithms::MoAlgorithm mo;
            mo.Build(c.values, c.values + c.n);
            for (int q = 0; q < c.queryCount; ++q)
            {
                CHECK(mo.AddQuery(static_cast<SizeType>(c.queries[q].left),
                                  static_cast<SizeType>(c.queries[q].right)) == static_cast<SizeType>(q));
            }
            CHECK(mo.QueryCount() == static_cast<SizeType>(c.queryCount));
            mo.Run();
            for (int q = 0; q < c.queryCount; ++q)
            {
                CHECK(mo.Answer(static_cast<SizeType>(q)) ==
                      static_cast<SizeType>(c.queries[q].expected));
            }
        }

        Int32 values[5] = {1, 1, 2, 3, 3};
        Algorithms::MoAlgorithm mo;
        mo.Build(values, values + 5);
        CHECK(mo.AddQuery(0, 4) == 0);
        CHECK(mo.AddQuery(0, 1) == 1);
        CHECK(mo.AddQuery(2, 3) == 2);
        CHECK(mo.AddQuery(3, 2) == InvalidIndex);   // 逆序
        CHECK(mo.AddQuery(0, 9) == InvalidIndex);   // 越界
        mo.Run();
        CHECK(mo.Answer(0) == 3);   // {1,2,3}
        CHECK(mo.Answer(1) == 1);   // {1}
        CHECK(mo.Answer(2) == 2);   // {2,3}
        CHECK(mo.Answer(9) == 0);   // 越界
    }

    // 4) 二进制字典树
    {
        CHECK_SECTION("算法113 / 二进制字典树最大异或");
        for (const auto& c : TrieCases)
        {
            Algorithms::BinaryTrie trie;
            int resultIndex = 0;
            for (int o = 0; o < c.opCount; ++o)
            {
                const auto& op = c.ops[o];
                if (op.kind == 0)
                {
                    trie.Insert(static_cast<UInt32>(op.value));
                }
                else
                {
                    UInt32 out = 0;
                    const bool found = trie.MaxXor(static_cast<UInt32>(op.value), out);
                    const Int64 got = found ? static_cast<Int64>(out) : -1;
                    CHECK(got == c.results[resultIndex]);
                    ++resultIndex;
                }
            }
        }

        Algorithms::BinaryTrie trie;
        CHECK(trie.IsEmpty());
        UInt32 out = 0;
        CHECK(!trie.MaxXor(5, out));       // 空集
        trie.Insert(3);                    // 011
        trie.Insert(5);                    // 101
        CHECK(trie.MaxXor(0, out) && out == 5);   // 0^5=5
        CHECK(trie.MaxXor(6, out) && out == 5);   // 6^3=5
        CHECK(trie.MaxXor(2, out) && out == 7);   // 2^5=7
        trie.Clear();
        CHECK(trie.IsEmpty());
        CHECK(!trie.MaxXor(0, out));
    }
}
