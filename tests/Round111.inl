// ============================================================================
//  第 111 轮：持久化线段树 / 平方根分解 / 笛卡尔树最大矩形 /
//            Berlekamp-Massey / 保序哈希表
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md 与 tools/round111_oracle.py）：
//  * PST 对 Python 数组副本朴素求和 4 组 × 16 更新 × 60 查询；
//  * 平方根分解对 Python 暴力数组 4 组 × 48 操作；
//  * 笛卡尔树对 Python 单调栈 10 组；
//  * BM 对 Python 独立模域 BM 8 组（系数 + 预测）；
//  * 保序哈希表对 Python dict 6 组 × 28 操作。
//  末尾含本轮 4 个真实缺陷的回归断言。
// ============================================================================
void TestRound111()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 持久化线段树
    {
        CHECK_SECTION("集合111 / 持久化线段树");
        for (const auto& c : PstCases)
        {
            Collections::PersistentSegmentTree<Int64> tree;
            tree.Build(c.initial, c.initial + c.n);
            CHECK(tree.VersionCount() == 1);
            CHECK(tree.Length() == static_cast<SizeType>(c.n));

            for (int u = 0; u < c.updateCount; ++u)
            {
                const auto& up = c.updates[u];
                const SizeType newVersion = tree.Update(up.base, up.index, up.value);
                CHECK(newVersion == tree.VersionCount() - 1);
            }
            for (int q = 0; q < c.queryCount; ++q)
            {
                const auto& query = c.queries[q];
                Int64 sum = -999999;
                CHECK(tree.Query(query.version, query.left, query.right, sum));
                CHECK(sum == query.expected);
            }
            Int64 baseline = 0;
            for (int i = 0; i < c.n; ++i) { baseline += c.initial[i]; }
            CHECK(tree.QueryAll(0) == baseline);
        }

        // 边界：空树、非法版本/下标、逆序区间
        Collections::PersistentSegmentTree<Int64> emptyTree;
        emptyTree.Build(static_cast<const Int64*>(nullptr), static_cast<const Int64*>(nullptr));
        CHECK(emptyTree.Length() == 0 && emptyTree.VersionCount() == 0);
        Int64 ignored = 0;
        CHECK(!emptyTree.Query(0, 0, 0, ignored) && ignored == 0);
        CHECK(emptyTree.QueryAll(0) == 0);
        CHECK(emptyTree.Update(0, 0, 1) == 0);

        Int64 data[3] = {1, 2, 3};
        Collections::PersistentSegmentTree<Int64> t;
        t.Build(data, data + 3);
        CHECK(!t.Query(0, 2, 1, ignored));
        CHECK(!t.Query(0, 0, 3, ignored));
        CHECK(!t.Query(9, 0, 1, ignored));
        CHECK(t.Update(0, 5, 1) == 1);   // 越界下标不产生新版本
    }

    // 2) 平方根分解
    {
        CHECK_SECTION("集合111 / 平方根分解区间加与区间和");
        for (const auto& c : SqrtCases)
        {
            Collections::SqrtDecomposition<Int64> blocks;
            blocks.Build(c.initial, c.initial + c.n);
            int resultIndex = 0;
            for (int o = 0; o < c.opCount; ++o)
            {
                const auto& op = c.ops[o];
                if (op.kind == 0)
                {
                    blocks.RangeAdd(op.left, op.right, op.value);
                }
                else
                {
                    const Int64 sum = blocks.RangeSum(op.left, op.right);
                    CHECK(sum == c.results[resultIndex]);
                    ++resultIndex;
                }
            }
        }

        // 边界：空数组、逆序区间、越界裁剪、逐元素值
        Collections::SqrtDecomposition<Int64> empty;
        empty.Build(static_cast<const Int64*>(nullptr), static_cast<const Int64*>(nullptr));
        CHECK(empty.Count() == 0);
        CHECK(empty.RangeSum(0, 5) == 0);
        empty.RangeAdd(0, 5, 7);   // no-op

        Int64 data[5] = {1, 2, 3, 4, 5};
        Collections::SqrtDecomposition<Int64> sq;
        sq.Build(data, data + 5);
        CHECK(sq.RangeSum(0, 4) == 15);
        CHECK(sq.Get(2) == 3);
        sq.RangeAdd(1, 3, 10);
        CHECK(sq.Get(1) == 12 && sq.Get(3) == 14);
        CHECK(sq.RangeSum(1, 3) == 39);
        CHECK(sq.RangeSum(3, 1) == 0);   // 逆序区间
        CHECK(sq.RangeSum(0, 99) == 45); // 越界裁剪到末尾；{1,12,13,14,5} 之和
        CHECK(sq.Get(99) == 0);
    }

    // 3) 笛卡尔树最大矩形
    {
        CHECK_SECTION("算法111 / 笛卡尔树最大矩形");
        for (const auto& c : CartCases)
        {
            Collections::List<Int64> heights;
            for (int i = 0; i < c.n; ++i) { heights.Add(c.heights[i]); }
            const auto result = Algorithms::CartesianTree::LargestRectangle(heights);
            CHECK(result.Area == static_cast<UInt64>(c.expectedArea));
            CHECK(result.Left == static_cast<SizeType>(c.expectedLeft));
            CHECK(result.Right == static_cast<SizeType>(c.expectedRight));
        }

        Collections::List<Int64> empty;
        CHECK(Algorithms::CartesianTree::LargestRectangle(empty).Area == 0);
        Collections::List<Int64> zeros;
        zeros.Add(0); zeros.Add(0); zeros.Add(0);
        CHECK(Algorithms::CartesianTree::LargestRectangle(zeros).Area == 0);
        Collections::List<Int64> classic;
        classic.Add(2); classic.Add(1); classic.Add(5); classic.Add(6); classic.Add(2); classic.Add(3);
        const auto best = Algorithms::CartesianTree::LargestRectangle(classic);
        CHECK(best.Area == 10 && best.Left == 2 && best.Right == 3);   // 5×2
    }

    // 4) Berlekamp-Massey
    {
        CHECK_SECTION("数学111 / Berlekamp-Massey 最短线性递推");
        for (const auto& c : BmCases)
        {
            Collections::List<Int64> seq;
            for (int i = 0; i < c.seqLen; ++i) { seq.Add(c.seq[i]); }
            Collections::List<Int64> coefficients;
            String error;
            CHECK(Mathematics::BerlekampMassey::Fit(seq, coefficients, error));
            CHECK(error.IsEmpty());
            CHECK(coefficients.Count() == static_cast<SizeType>(c.expectedComplexity + 1));
            for (int i = 0; i <= c.expectedComplexity; ++i)
            {
                CHECK(coefficients[i] == c.expectedC[i]);
            }
            Int64 predicted = -1;
            CHECK(Mathematics::BerlekampMassey::Predict(coefficients, seq, c.predictIndex, predicted));
            CHECK(predicted == c.expectedPredict);
        }

        // 失败路径：序列太短、系数为空、预测下标不合法
        Collections::List<Int64> tooShort;
        tooShort.Add(1);
        Collections::List<Int64> out;
        String error;
        CHECK(!Mathematics::BerlekampMassey::Fit(tooShort, out, error));
        CHECK(!error.IsEmpty());
        Int64 predicted = -1;
        CHECK(!Mathematics::BerlekampMassey::Predict(out, tooShort, 5, predicted));
    }

    // 5) 保序哈希表
    {
        CHECK_SECTION("集合111 / 保序哈希表");
        for (const auto& c : LhmCases)
        {
            Collections::LinkedHashMap<int, int> map;
            for (int o = 0; o < c.opCount; ++o)
            {
                const auto& op = c.ops[o];
                if (op.kind == 0) { map.Put(op.key, op.value); }
                else { map.Remove(op.key); }
            }
            CHECK(map.Count() == static_cast<SizeType>(c.finalCount));
            Collections::List<int> keys, values;
            map.ToLists(keys, values);
            for (int i = 0; i < c.finalCount; ++i)
            {
                CHECK(keys[i] == c.finalKeys[i]);
                CHECK(values[i] == c.finalValues[i]);
            }
        }

        Collections::LinkedHashMap<String, int> semantic;
        CHECK(semantic.IsEmpty());
        CHECK(semantic.Put(String("b"), 2));
        CHECK(semantic.Put(String("a"), 1));
        CHECK(semantic.Put(String("c"), 3));
        CHECK(!semantic.Put(String("a"), 9));   // 覆盖不改位置
        int value = 0;
        CHECK(semantic.TryGet(String("a"), value) && value == 9);
        CHECK(semantic.Remove(String("b")));
        CHECK(!semantic.Remove(String("b")));
        CHECK(semantic.Put(String("b"), 7));    // 删除后重插移到末尾
        Collections::List<String> keys;
        semantic.Keys(keys);
        CHECK(keys.Count() == 3);
        CHECK(keys[0] == String("a") && keys[1] == String("c") && keys[2] == String("b"));
        semantic.Clear();
        CHECK(semantic.IsEmpty() && !semantic.Contains(String("a")));
    }

    // 6) 本轮真实缺陷回归
    {
        CHECK_SECTION("回归111 / 本轮修复的四个真实缺陷");

        // (a) Octree：同一 userIndex 用新坐标重复插入，旧八分区不得残留重复命中
        {
            Algorithms::Octree tree(Numerics::Vector3(0, 0, 0),
                                    Numerics::Vector3(10, 10, 10), 1, 12);
            CHECK(tree.Insert(Numerics::Vector3(5, 5, 5), 0));
            CHECK(tree.Insert(Numerics::Vector3(-5, -5, -5), 1));
            CHECK(tree.Insert(Numerics::Vector3(-5, -5, -5), 0));
            Collections::List<SizeType> hits;
            CHECK(tree.RangeSphere(Numerics::Vector3(0, 0, 0), 100.0f, hits) == 2);
            SizeType zeroCount = 0;
            for (SizeType i = 0; i < hits.Count(); ++i)
            {
                if (hits[i] == 0) { ++zeroCount; }
            }
            CHECK(zeroCount == 1);   // 修复前为 2
        }

        // (b) ZAlgorithm::FindPeriods：period==length 平凡周期保留，且不越界访问 z[length]
        {
            Collections::List<SizeType> periods;
            Algorithms::ZAlgorithm::FindPeriods(String("ababab"), periods);
            CHECK(periods.Count() == 3);
            CHECK(periods[0] == 2 && periods[1] == 4 && periods[2] == 6);
            Algorithms::ZAlgorithm::FindPeriods(String("abcab"), periods);
            CHECK(periods.Count() == 2 && periods[0] == 3 && periods[1] == 5);
            Algorithms::ZAlgorithm::FindPeriods(String("a"), periods);
            CHECK(periods.Count() == 1 && periods[0] == 1);   // 修复前读 z[1] 越界
        }

        // (c)(d) SqlParser：超长整数溢出被拒绝；LIMIT 0 往返保留
        {
            Data::SqlStatement statement;
            String error;
            CHECK(!Data::SqlParser(String("SELECT * FROM t LIMIT 18446744073709551616"))
                       .Parse(statement, error));
            CHECK(!error.IsEmpty());

            CHECK(Data::SqlParser(String("SELECT * FROM t LIMIT 0")).Parse(statement, error));
            CHECK(statement.HasLimit && statement.Limit == 0);
            CHECK(statement.ToSql() == String("SELECT * FROM t LIMIT 0"));

            CHECK(Data::SqlParser(String("SELECT * FROM t LIMIT 5 OFFSET 1")).Parse(statement, error));
            CHECK(statement.HasLimit && statement.Limit == 5);
            CHECK(statement.HasOffset && statement.Offset == 1);
            CHECK(statement.ToSql() == String("SELECT * FROM t LIMIT 5 OFFSET 1"));

            CHECK(Data::SqlParser(String("SELECT * FROM t")).Parse(statement, error));
            CHECK(!statement.HasLimit && !statement.HasOffset);
            CHECK(statement.ToSql() == String("SELECT * FROM t"));
        }
    }
}
