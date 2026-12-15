// ============================================================================
//  第 160 轮：Morton 编码 / Ball 树 / Dinic 最大流 / 可回滚并查集
//  独立 oracle：tools/round160_oracle.py
//  编写期抓出的问题：
//  * RollbackUnionFind 构造函数初始化列表引用了尚未初始化的 count_（字段声明在最后）
//    → 改为构造函数体内赋值；
//  * BallTree 叶判定 middle+1==end 对 2 元素区间漏掉左元素，且内部节点保存的
//    中位元素从未被 Search 检查 → 改 end-begin==1 且所有节点检查自身值；
//  * Morton oracle 的 3D 用 2 位步长（应为 3 位），kind1/2 参数错位 → 修 oracle。
// ============================================================================
void TestRound160()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) Morton
    {
        CHECK_SECTION("算法160 / Morton 空间填充曲线");
        for (const auto& c : ZorderCases)
        {
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                UInt64 got = 0;
                if (op.kind == 0) { got = Algorithms::MortonCode::Encode2(op.a, op.b); }
                else if (op.kind == 1) { got = Algorithms::MortonCode::Decode2X(op.a); }
                else if (op.kind == 2) { got = Algorithms::MortonCode::Decode2Y(op.a); }
                else { got = Algorithms::MortonCode::Encode3(op.a, op.b, op.c); }
                CHECK(got == op.expected);
            }
        }
        const UInt64 code = Algorithms::MortonCode::Encode2(0xFFFFu, 0xFFFFu);
        CHECK(code == 0xFFFFFFFFull);
        CHECK(Algorithms::MortonCode::Decode2X(code) == 0xFFFFu);
        CHECK(Algorithms::MortonCode::Decode2Y(code) == 0xFFFFu);
    }

    // 2) BallTree
    {
        CHECK_SECTION("算法160 / Ball 树最近邻");
        for (const auto& c : BtCases)
        {
            Algorithms::BallTree tree;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0) { tree.Insert(op.value); continue; }
                Int64 got = 0;
                CHECK(tree.Nearest(op.value, got));
                CHECK(got == op.expected);
            }
        }
        Algorithms::BallTree empty;
        Int64 out = 0;
        CHECK(!empty.Nearest(5, out));
        empty.Insert(42);
        CHECK(empty.Nearest(100, out) && out == 42);
    }

    // 3) Dinic
    {
        CHECK_SECTION("算法160 / Dinic 最大流");
        for (const auto& c : DfCases)
        {
            Algorithms::DinicMaxFlow flow(static_cast<SizeType>(c.nodeCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    CHECK(flow.AddEdge(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b), op.c));
                }
                else
                {
                    CHECK(flow.MaxFlow(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b)) == op.expected);
                }
            }
        }
        Algorithms::DinicMaxFlow flow(4);
        CHECK(!flow.AddEdge(9, 0, 1));        // 越界
        CHECK(!flow.AddEdge(0, 1, -1));       // 负容量
        CHECK(flow.MaxFlow(0, 0) == 0);
        CHECK(flow.AddEdge(0, 1, 5) && flow.AddEdge(1, 3, 3) && flow.AddEdge(0, 2, 4));
        CHECK(flow.AddEdge(2, 3, 4));
        CHECK(flow.MaxFlow(0, 3) == 7);
    }

    // 4) 可回滚并查集
    {
        CHECK_SECTION("集合160 / 可回滚并查集");
        for (const auto& c : RuCases)
        {
            Collections::RollbackUnionFind uf(static_cast<SizeType>(c.nodeCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { got = static_cast<Int32>(uf.Snapshot()); }
                else if (op.kind == 1) { got = uf.Unite(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b)) ? 1 : 0; }
                else if (op.kind == 2) { got = uf.Connected(static_cast<SizeType>(op.a), static_cast<SizeType>(op.b)) ? 1 : 0; }
                else { uf.Rollback(static_cast<SizeType>(op.a)); got = 0; }
                CHECK(got == op.expected);
            }
        }
        Collections::RollbackUnionFind uf(4);
        CHECK(!uf.Connected(0, 1));
        const SizeType token = uf.Snapshot();
        CHECK(uf.Unite(0, 1) && uf.Connected(0, 1));
        CHECK(uf.Unite(1, 2) && uf.Connected(0, 2));
        CHECK(uf.Rollback(token));
        CHECK(!uf.Connected(0, 1) && !uf.Connected(1, 2));
        CHECK(!uf.Rollback(999));             // 非法 token
        CHECK(!uf.Unite(9, 0) && !uf.Connected(9, 0));
    }
}
