// ============================================================================
//  第 116 轮：罗宾汉哈希 / 区间并集 / 不相交稀疏表
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md 与 tools/round116_oracle.py）：
//  * 罗宾汉哈希对 Python dict 4 组 × 40 操作（put/get/remove/contains）；
//  * 区间并集对 Python 整数集合 4 组 × 30 操作（含覆盖点数与段数）；
//  * 不相交稀疏表对 Python 暴力 min 3 组 × 40 查询。
//  罗宾汉哈希另经 ASAN 压力测试（200×400 操作对拍 std::unordered_map）。
// ============================================================================
void TestRound116()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 罗宾汉哈希
    {
        CHECK_SECTION("集合116 / 罗宾汉开放地址哈希");
        for (const auto& c : RhhCases)
        {
            Collections::RobinHoodHash<Int32, Int32> table;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    CHECK(table.Put(op.key, op.value) == (op.result != 0));
                }
                else if (op.kind == 1)
                {
                    CHECK(table.Remove(op.key) == (op.result != 0));
                }
                else if (op.kind == 2)
                {
                    Int32 value = -12345;
                    const bool found = table.Get(op.key, value);
                    CHECK((found ? value : -1) == op.result);
                }
                else
                {
                    CHECK(table.Contains(op.key) == (op.result != 0));
                }
            }
        }

        Collections::RobinHoodHash<Int32, Int32> table;
        CHECK(table.IsEmpty() && table.Count() == 0);
        Int32 value = 0;
        CHECK(!table.Get(1, value) && !table.Remove(1) && !table.Contains(1));
        CHECK(table.Put(1, 10));
        CHECK(!table.Put(1, 20));       // 覆盖
        CHECK(table.Get(1, value) && value == 20);
        CHECK(table.Count() == 1);
        CHECK(table.Remove(1));
        CHECK(!table.Remove(1));
        CHECK(table.IsEmpty());

        // 触发扩容：插入大量键，检查全部可查回
        Collections::RobinHoodHash<Int32, Int32> large;
        for (Int32 i = 0; i < 500; ++i) { large.Put(i, i * 3); }
        CHECK(large.Count() == 500);
        bool allFound = true;
        for (Int32 i = 0; i < 500; ++i)
        {
            Int32 got = -1;
            allFound = allFound && large.Get(i, got) && got == i * 3;
        }
        CHECK(allFound);
        // 删除一半后再查
        for (Int32 i = 0; i < 500; i += 2) { large.Remove(i); }
        CHECK(large.Count() == 250);
        bool halfCorrect = true;
        for (Int32 i = 0; i < 500; ++i)
        {
            const bool shouldExist = (i % 2 == 1);
            Int32 got = -1;
            halfCorrect = halfCorrect && (large.Contains(i) == shouldExist);
            if (shouldExist) { halfCorrect = halfCorrect && large.Get(i, got) && got == i * 3; }
        }
        CHECK(halfCorrect);
        large.Clear();
        CHECK(large.IsEmpty());
    }

    // 2) 区间并集
    {
        CHECK_SECTION("算法116 / 区间并集");
        for (const auto& c : IuCases)
        {
            Algorithms::IntervalUnion set;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    set.Add(op.lo, op.hi);
                }
                else if (op.kind == 1)
                {
                    CHECK(set.Contains(op.lo) == (op.result != 0));
                }
                else
                {
                    CHECK(set.Coverage() == op.result);
                }
            }
            CHECK(set.RangeCount() == static_cast<SizeType>(c.finalRanges));
            CHECK(set.Coverage() == c.coverage);
        }

        Algorithms::IntervalUnion set;
        CHECK(set.Coverage() == 0 && set.RangeCount() == 0);
        CHECK(!set.Contains(0));
        set.Add(5, 3);   // lo > hi 忽略
        CHECK(set.RangeCount() == 0);
        set.Add(1, 3);
        set.Add(5, 7);
        CHECK(set.RangeCount() == 2);
        CHECK(set.Coverage() == 6);
        set.Add(4, 4);   // 与两侧相邻，合并成 [1,7]
        CHECK(set.RangeCount() == 1);
        CHECK(set.Coverage() == 7);
        CHECK(set.Contains(1) && set.Contains(7) && !set.Contains(0) && !set.Contains(8));
        set.Add(-5, -1); // 不相邻，新增一段
        CHECK(set.RangeCount() == 2);
        CHECK(set.Coverage() == 12);
        set.Add(-100, 100);   // 全吞并
        CHECK(set.RangeCount() == 1);
        CHECK(set.Coverage() == 201);
        set.Clear();
        CHECK(set.RangeCount() == 0 && set.Coverage() == 0);
    }

    // 3) 不相交稀疏表
    {
        CHECK_SECTION("算法116 / 不相交稀疏表区间最小值");
        for (const auto& c : DstCases)
        {
            Int32 values[32];
            for (int i = 0; i < c.n; ++i) { values[i] = c.values[i]; }
            Algorithms::DisjointSparseTable<Int32> table;
            table.Build(values, values + c.n);
            CHECK(table.Count() == static_cast<SizeType>(c.n));
            for (int q = 0; q < c.queryCount; ++q)
            {
                Int32 out = 0;
                CHECK(table.Query(static_cast<SizeType>(c.queryLeft[q]),
                                  static_cast<SizeType>(c.queryRight[q]), out));
                CHECK(out == c.expected[q]);
            }
        }

        Int32 values[5] = {4, 2, 9, 1, 7};
        Algorithms::DisjointSparseTable<Int32> table;
        table.Build(values, values + 5);
        Int32 out = 0;
        CHECK(table.Query(0, 0, out) && out == 4);
        CHECK(table.Query(0, 4, out) && out == 1);
        CHECK(table.Query(1, 2, out) && out == 2);
        CHECK(table.Query(3, 4, out) && out == 1);
        CHECK(!table.Query(3, 2, out));   // 逆序
        CHECK(!table.Query(0, 5, out));   // 越界

        Algorithms::DisjointSparseTable<Int32> empty;
        empty.Build(static_cast<const Int32*>(nullptr), static_cast<const Int32*>(nullptr));
        CHECK(empty.Count() == 0);
        CHECK(!empty.Query(0, 0, out));
    }
}
