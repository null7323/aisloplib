// ============================================================================
//  第 112 轮：可持久化并查集 / 小波矩阵 / 二维稀疏表 / 二维树状数组 / 回文树
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md 与 tools/round112_oracle.py）：
//  * 可持久化并查集对 Python 版本化 parent 数组 4 组 × 14 合并 × 60 查询；
//  * 小波矩阵对 Python 排序 4 组 × 60 查询（第 k 小 + ≤值计数）；
//  * 二维稀疏表对 Python 暴力 min 3 组 × 30 查询；
//  * 二维树状数组对 Python 暴力网格 3 组 × 48 操作；
//  * 回文树对 Python 暴力枚举回文 22 串（不同数/总次数/最长）。
// ============================================================================
void TestRound112()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 可持久化并查集
    {
        CHECK_SECTION("集合112 / 可持久化并查集");
        for (const auto& c : PufCases)
        {
            Collections::PersistentUnionFind uf(static_cast<SizeType>(c.n));
            CHECK(uf.VersionCount() == 1);
            CHECK(uf.Count() == static_cast<SizeType>(c.n));
            for (int u = 0; u < c.unionCount; ++u)
            {
                const auto& op = c.unions[u];
                const SizeType version = uf.Merge(static_cast<SizeType>(op.base),
                                                  static_cast<SizeType>(op.a),
                                                  static_cast<SizeType>(op.b));
                CHECK(version == uf.VersionCount() - 1);
            }
            for (int q = 0; q < c.queryCount; ++q)
            {
                const auto& query = c.queries[q];
                const bool connected = uf.Connected(static_cast<SizeType>(query.version),
                                                    static_cast<SizeType>(query.a),
                                                    static_cast<SizeType>(query.b));
                CHECK(connected == (query.connected != 0));
            }
        }

        Collections::PersistentUnionFind uf(4);
        CHECK(!uf.Connected(0, 0, 1));
        const SizeType v1 = uf.Merge(0, 0, 1);
        CHECK(uf.Connected(v1, 0, 1));
        CHECK(!uf.Connected(0, 0, 1));            // 历史版本不受影响
        const SizeType v2 = uf.Merge(v1, 2, 3);
        CHECK(uf.Connected(v2, 2, 3));
        CHECK(!uf.Connected(v2, 0, 3));
        CHECK(uf.ComponentSize(v2, 0) == 2);
        CHECK(uf.ComponentSize(v2, 2) == 2);
        CHECK(uf.Merge(99, 0, 1) == uf.VersionCount());   // 非法版本不产生新版本
        CHECK(!uf.Connected(99, 0, 1));
        CHECK(uf.ComponentSize(99, 0) == 0);
    }

    // 2) 小波矩阵
    {
        CHECK_SECTION("集合112 / 小波矩阵区间第k小与值域计数");
        for (const auto& c : WmCases)
        {
            int values[32];
            for (int i = 0; i < c.n; ++i) { values[i] = c.values[i]; }
            Collections::WaveletMatrix<int> wm;
            wm.Build(values, values + c.n);
            CHECK(wm.Count() == static_cast<SizeType>(c.n));
            CHECK(wm.Maximum() == c.maxValue);
            for (int q = 0; q < c.queryCount; ++q)
            {
                int kth = -1;
                CHECK(wm.KthSmallest(static_cast<SizeType>(c.queryLeft[q]),
                                     static_cast<SizeType>(c.queryRight[q]),
                                     static_cast<SizeType>(c.queryK[q]), kth));
                CHECK(kth == c.queryKth[q]);
                const SizeType lessEqual = wm.CountLessEqual(static_cast<SizeType>(c.queryLeft[q]),
                                                             static_cast<SizeType>(c.queryRight[q]),
                                                             c.queryValue[q]);
                CHECK(lessEqual == static_cast<SizeType>(c.queryLessEqual[q]));
            }
        }

        int values[4] = {3, 1, 3, 2};
        Collections::WaveletMatrix<int> wm;
        wm.Build(values, values + 4);
        int out = 0;
        CHECK(wm.KthSmallest(0, 3, 1, out) && out == 1);
        CHECK(wm.KthSmallest(0, 3, 2, out) && out == 2);
        CHECK(wm.KthSmallest(0, 3, 4, out) && out == 3);
        CHECK(!wm.KthSmallest(0, 3, 5, out));      // k 越界
        CHECK(!wm.KthSmallest(2, 1, 1, out));      // 逆序区间
        CHECK(wm.CountLessEqual(0, 3, 2) == 2);    // 1,2
        CHECK(wm.CountLessEqual(0, 3, 3) == 4);
        CHECK(wm.CountLessEqual(0, 3, -1) == 0);
    }

    // 3) 二维稀疏表
    {
        CHECK_SECTION("集合112 / 二维稀疏表子矩阵最值");
        for (const auto& c : St2Cases)
        {
            std::vector<std::vector<int>> matrix(c.rows, std::vector<int>(c.cols));
            for (int r = 0; r < c.rows; ++r)
            {
                for (int column = 0; column < c.cols; ++column)
                {
                    matrix[r][column] = c.data[r][column];
                }
            }
            Collections::SparseTable2D<int> table;
            table.Build(matrix, static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols));
            CHECK(table.Rows() == static_cast<SizeType>(c.rows));
            CHECK(table.Cols() == static_cast<SizeType>(c.cols));
            for (int q = 0; q < c.queryCount; ++q)
            {
                int value = 0;
                CHECK(table.Query(static_cast<SizeType>(c.r1[q]), static_cast<SizeType>(c.c1[q]),
                                  static_cast<SizeType>(c.r2[q]), static_cast<SizeType>(c.c2[q]), value));
                CHECK(value == c.expected[q]);
            }
        }

        std::vector<std::vector<int>> single = {{7}};
        Collections::SparseTable2D<int> one;
        one.Build(single, 1, 1);
        int value = 0;
        CHECK(one.Query(0, 0, 0, 0, value) && value == 7);
        CHECK(!one.Query(0, 0, 1, 1, value));   // 越界
        CHECK(!one.Query(1, 0, 0, 0, value));   // 逆序
    }

    // 4) 二维树状数组
    {
        CHECK_SECTION("集合112 / 二维树状数组点加与子矩阵和");
        for (const auto& c : Fw2Cases)
        {
            Collections::Fenwick2D<Int64> fenwick;
            fenwick.Build(static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols));
            CHECK(fenwick.Rows() == static_cast<SizeType>(c.rows));
            int resultIndex = 0;
            for (int o = 0; o < c.opCount; ++o)
            {
                const auto& op = c.ops[o];
                if (op.kind == 0)
                {
                    fenwick.Add(static_cast<SizeType>(op.r1), static_cast<SizeType>(op.c1), op.value);
                }
                else
                {
                    const Int64 sum = fenwick.SubmatrixSum(static_cast<SizeType>(op.r1),
                                                           static_cast<SizeType>(op.c1),
                                                           static_cast<SizeType>(op.r2),
                                                           static_cast<SizeType>(op.c2));
                    CHECK(sum == c.results[resultIndex]);
                    ++resultIndex;
                }
            }
        }

        Collections::Fenwick2D<Int64> fenwick;
        fenwick.Build(3, 3);
        fenwick.Add(1, 1, 5);
        fenwick.Add(2, 2, 7);
        CHECK(fenwick.Point(1, 1) == 5);
        CHECK(fenwick.SubmatrixSum(0, 0, 2, 2) == 12);
        CHECK(fenwick.SubmatrixSum(1, 1, 1, 1) == 5);
        CHECK(fenwick.SubmatrixSum(2, 0, 1, 2) == 0);   // 逆序
        fenwick.Add(9, 9, 1);                            // 越界 no-op
        CHECK(fenwick.SubmatrixSum(0, 0, 2, 2) == 12);
    }

    // 5) 回文树
    {
        CHECK_SECTION("文本112 / 回文树不同回文计数");
        for (const auto& c : EertreeCases)
        {
            Text::Eertree tree;
            CHECK(tree.Build(String(c.text)));
            CHECK(tree.DistinctCount() == static_cast<SizeType>(c.distinctCount));
            CHECK(tree.TotalOccurrences() == static_cast<UInt64>(c.totalOccurrences));
            CHECK(tree.LongestLength() == static_cast<SizeType>(c.maxLength));
        }

        Text::Eertree empty;
        CHECK(empty.Build(String()));
        CHECK(empty.DistinctCount() == 0);
        CHECK(empty.TotalOccurrences() == 0);
        CHECK(empty.LongestLength() == 0);

        Text::Eertree upper;
        CHECK(!upper.Build(String("ABC")));   // 仅小写

        Text::Eertree aba;
        CHECK(aba.Build(String("aba")));
        CHECK(aba.DistinctCount() == 3);      // 本质不同回文：a、b、aba
        CHECK(aba.TotalOccurrences() == 4);   // a×2 + b×1 + aba×1
        CHECK(aba.LongestLength() == 3);
    }
}
