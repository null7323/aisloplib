// ============================================================================
//  第 158 轮：数据结构四件套（归并排序树 / 顺序统计树 / 二维线段树 / 持久化 Trie）
//  独立 oracle：tools/round158_oracle.py（Python 暴力排序/矩阵/字典快照）
//  编写期抓出的问题：
//  * MergeSortTree 初版用堆式下标（叶子固定在 [n,2n)），n 非 2 的幂时递归访问
//    错位节点；改为标准 4n 递归建树；
//  * OST 的 Python oracle 用 set（去重），C++ 用 Fenwick 计数（多重集）；
//    统一 oracle 为 Counter 多重集语义；
//  * PersistentTrie 探针在 Get 返回 false 时没设哨兵值（实现本身正确）。
// ============================================================================
void TestRound158()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 归并排序树
    {
        CHECK_SECTION("算法158 / 归并排序树区间计数");
        for (const auto& c : MstCases)
        {
            std::vector<Int64> values;
            for (int i = 0; i < c.count; ++i) { values.push_back(c.values[i]); }
            Algorithms::MergeSortTree tree(values);
            CHECK(tree.Count() == static_cast<SizeType>(c.count));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                const SizeType got = (op.kind == 0)
                    ? tree.CountLE(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b), op.c)
                    : tree.CountRange(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b), op.c, op.d);
                CHECK(static_cast<int>(got) == op.expected);
            }
        }
        std::vector<Int64> single = {7};
        Algorithms::MergeSortTree one(single);
        CHECK(one.CountLE(0, 0, 7) == 1 && one.CountLE(0, 0, 6) == 0);
        CHECK(one.CountRange(0, 0, 7, 7) == 1);
        Algorithms::MergeSortTree empty(std::vector<Int64>{});
        CHECK(empty.Count() == 0 && empty.CountLE(0, 0, 100) == 0);
    }

    // 2) 顺序统计树
    {
        CHECK_SECTION("算法158 / 顺序统计树与 rank");
        for (const auto& c : OstCases)
        {
            Algorithms::OrderStatisticTree tree(static_cast<SizeType>(c.domain));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { CHECK(tree.Insert(static_cast<SizeType>(op.value))); }
                else if (op.kind == 1) { tree.Erase(static_cast<SizeType>(op.value)); }
                else if (op.kind == 2)
                {
                    SizeType value = 0;
                    got = tree.Kth(static_cast<SizeType>(op.value), value) ? static_cast<Int32>(value) : -1;
                }
                else { got = static_cast<Int32>(tree.Rank(static_cast<SizeType>(op.value))); }
                if (op.kind >= 2) { CHECK(got == op.expected); }
            }
        }
        Algorithms::OrderStatisticTree tree(16);
        SizeType value = 99;
        CHECK(!tree.Kth(0, value));   // 空树
        CHECK(tree.Insert(3) && tree.Insert(3) && tree.Insert(9));   // 重复值
        CHECK(tree.Count() == 3 && tree.Rank(3) == 2 && tree.Rank(8) == 2);
        CHECK(tree.Kth(0, value) && value == 3);
        CHECK(tree.Kth(2, value) && value == 9);
        CHECK(tree.Erase(3) && tree.Rank(3) == 1);
        CHECK(!tree.Erase(0));   // 不存在
        CHECK(!tree.Insert(16)); // 越界
    }

    // 3) 二维线段树
    {
        CHECK_SECTION("算法158 / 二维线段树矩形和");
        for (const auto& c : Seg2DCases)
        {
            Algorithms::SegmentTree2D tree(static_cast<SizeType>(c.rowCount),
                                           static_cast<SizeType>(c.colCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    CHECK(tree.Add(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b), op.c));
                }
                else
                {
                    const Int64 got = tree.Query(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b),
                                                 static_cast<SizeType>(op.c), static_cast<SizeType>(op.d));
                    CHECK(got == op.expected);
                }
            }
        }
        Algorithms::SegmentTree2D tree(4, 5);
        CHECK(!tree.Add(4, 0, 1) && !tree.Add(0, 5, 1));   // 越界
        CHECK(tree.Query(0, 0, 3, 4) == 0);
        tree.Add(1, 2, 7);
        CHECK(tree.Query(1, 2, 1, 2) == 7);
        CHECK(tree.Query(0, 0, 0, 4) == 0);
        CHECK(tree.Query(2, 0, 3, 4) == 0);
        CHECK(tree.Query(3, 4, 0, 0) == 0);   // 空区域
    }

    // 4) 持久化 Trie
    {
        CHECK_SECTION("集合158 / 持久化 Trie");
        for (const auto& c : PtrieCases)
        {
            Collections::PersistentTrie trie;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = 0;
                if (op.kind == 0)
                {
                    got = static_cast<Int64>(trie.Set(static_cast<SizeType>(op.version), op.key, op.value));
                }
                else
                {
                    got = -999999;
                    (void)trie.Get(static_cast<SizeType>(op.version), op.key, got);
                }
                CHECK(got == op.expected);
            }
        }
        Collections::PersistentTrie trie;
        CHECK(trie.VersionCount() == 1);
        const SizeType v1 = trie.Set(0, 42, 100);
        const SizeType v2 = trie.Set(v1, 42, 200);
        const SizeType branch = trie.Set(v1, 7, 300);   // 从 v1 分叉
        Int64 value = 0;
        CHECK(trie.Get(v1, 42, value) && value == 100);
        CHECK(trie.Get(v2, 42, value) && value == 200);
        CHECK(trie.Get(branch, 42, value) && value == 100);   // 分叉保留旧值
        CHECK(trie.Get(branch, 7, value) && value == 300);
        CHECK(!trie.Get(v1, 7, value));
        CHECK(trie.Set(999, 1, 1) == static_cast<SizeType>(-1));
    }
}
