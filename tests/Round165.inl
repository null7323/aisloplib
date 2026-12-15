// ============================================================================
//  第 165 轮：其他模块扩充（FibonacciHeap / MinMaxHeap / IntervalMap / Q16.16）
//  独立 oracle：tools/round165_oracle.py
//  代码审计修复：BallTree::Nearest 原为 const 却用 const_cast 懒重建，
//  并发查询存在数据竞争 → 改为非 const 查询，语义诚实。
//  编写期修正：FixedPointDecimal 初版用右移/分解在负数时是 floor 语义，
//  而 oracle 要求向零截断 → 改用整数除法（/）。
// ============================================================================
void TestRound165()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 斐波那契堆
    {
        CHECK_SECTION("集合165 / 斐波那契堆");
        for (const auto& c : FhCases)
        {
            Collections::FibonacciHeap heap;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = 0;
                if (op.kind == 0) { heap.Insert(op.value); got = 0; }
                else if (op.kind == 1) { got = -1; (void)heap.Minimum(got); }
                else if (op.kind == 2) { if (!heap.PopMin(got)) got = -1; }
                else { got = static_cast<Int32>(heap.Count()); }
                CHECK(got == op.expected);
            }
        }
        Collections::FibonacciHeap heap;
        Int64 out = 0;
        CHECK(!heap.Minimum(out) && !heap.PopMin(out));
        heap.Insert(5); heap.Insert(2); heap.Insert(9);
        CHECK(heap.Minimum(out) && out == 2 && heap.Count() == 3);
        CHECK(heap.PopMin(out) && out == 2);
        CHECK(heap.Minimum(out) && out == 5);
    }

    // 2) 最小最大堆
    {
        CHECK_SECTION("集合165 / 最小最大堆");
        for (const auto& c : MmCases)
        {
            Collections::MinMaxHeap heap;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = 0;
                if (op.kind == 0) { heap.Insert(op.value); got = 0; }
                else if (op.kind == 1) { if (!heap.Minimum(got)) got = -1; }
                else if (op.kind == 2) { if (!heap.Maximum(got)) got = -1; }
                else if (op.kind == 3) { if (!heap.PopMin(got)) got = -1; }
                else { if (!heap.PopMax(got)) got = -1; }
                CHECK(got == op.expected);
            }
        }
        Collections::MinMaxHeap heap;
        heap.Insert(5);
        heap.Insert(1); heap.Insert(9); heap.Insert(5);
        Int64 out = 0;
        CHECK(heap.Minimum(out) && out == 1);
        CHECK(heap.Maximum(out) && out == 9);
        CHECK(heap.PopMin(out) && out == 1);
        CHECK(heap.PopMax(out) && out == 9);
    }

    // 3) 区间映射
    {
        CHECK_SECTION("集合165 / 区间映射");
        for (const auto& c : ImCases)
        {
            Collections::IntervalMap map;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = 0;
                if (op.kind == 0) { map.Insert(op.lo, op.hi, op.value); got = 0; }
                else { if (!map.Query(op.lo, got)) got = -1; }
                CHECK(got == op.expected);
            }
        }
        Collections::IntervalMap map;
        Int64 out = 0;
        CHECK(!map.Query(5, out));
        CHECK(map.Insert(1, 10, 100));
        CHECK(map.Query(5, out) && out == 100);
        CHECK(!map.Query(11, out));
        CHECK(map.Insert(5, 15, 200));   // 覆盖相交
        // 覆盖语义：新区间 [5,15] 与 [1,10] 相交，整个旧区间被删除
        CHECK(!map.Query(3, out));
        CHECK(map.Query(5, out) && out == 200);
        CHECK(map.Query(12, out) && out == 200);
        CHECK(!map.Insert(20, 10, 0));
    }

    // 4) 定点数
    {
        CHECK_SECTION("数学165 / Q16.16 定点数");
        for (const auto& c : FpCases)
        {
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = 0;
                if (op.kind == 0) { got = Mathematics::FixedPointDecimal::Add(op.a, op.b); }
                else if (op.kind == 1) { got = Mathematics::FixedPointDecimal::Sub(op.a, op.b); }
                else if (op.kind == 2) { got = Mathematics::FixedPointDecimal::Multiply(op.a, op.b); }
                else { got = Mathematics::FixedPointDecimal::Divide(op.a, op.b); }
                CHECK(got == op.expected);
            }
        }
        const Int64 scale = Mathematics::FixedPointDecimal::ScaleFactor();
        CHECK(scale == 65536);
        CHECK(Mathematics::FixedPointDecimal::Multiply(scale, scale) == scale);
        CHECK(Mathematics::FixedPointDecimal::Divide(scale, scale) == scale);
        CHECK(Mathematics::FixedPointDecimal::Divide(1, 0) == 0);
        CHECK(Mathematics::FixedPointDecimal::Multiply(-1, 1) == 0);  // 向零截断
    }
}
