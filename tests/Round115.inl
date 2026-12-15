// ============================================================================
//  第 115 轮：最值栈 / 最值队列 / 左偏堆 / Morton 码 / 希尔伯特曲线
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md 与 tools/round115_oracle.py）：
//  * 最值栈对 Python list + 暴力 min/max 4 组 × 40 操作；
//  * 最值队列对 Python deque + 暴力 min/max 4 组 × 40 操作；
//  * 左偏堆对 Python heapq 4 组 × 40 操作；
//  * Morton 对 Python 位交织 3 组 × 40 点（编码 + 解码往返）；
//  * 希尔伯特对 Python 标准 xy2d 3 组 × 40 点（编码 + 解码往返）。
//  另含左偏堆 Merge 的自洽验证（合并后弹序应有序）。
// ============================================================================
void TestRound115()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 最值栈
    {
        CHECK_SECTION("集合115 / O(1) 最值栈");
        for (const auto& c : MmsCases)
        {
            Collections::MinMaxStack<Int64> stack;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0) { stack.Push(op.value); continue; }
                if (op.kind == 1) { stack.Pop(); continue; }
                Int64 out = 0;
                const bool ok = (op.kind == 2) ? stack.Top(out)
                              : (op.kind == 3) ? stack.GetMin(out)
                                               : stack.GetMax(out);
                CHECK((op.hasResult != 0) == ok);
                if (ok) { CHECK(out == op.result); }
            }
        }

        Collections::MinMaxStack<Int64> stack;
        CHECK(stack.IsEmpty() && stack.Count() == 0);
        Int64 out = 0;
        CHECK(!stack.Top(out) && !stack.GetMin(out) && !stack.GetMax(out));
        CHECK(!stack.Pop());
        stack.Push(3);
        stack.Push(1);
        stack.Push(2);
        CHECK(stack.Count() == 3);
        CHECK(stack.Top(out) && out == 2);
        CHECK(stack.GetMin(out) && out == 1);
        CHECK(stack.GetMax(out) && out == 3);
        CHECK(stack.Pop());
        CHECK(stack.Top(out) && out == 1);
        CHECK(stack.GetMin(out) && out == 1);
        CHECK(stack.GetMax(out) && out == 3);
        stack.Clear();
        CHECK(stack.IsEmpty());
    }

    // 2) 最值队列
    {
        CHECK_SECTION("集合115 / O(1) 最值队列");
        for (const auto& c : MmqCases)
        {
            Collections::MinMaxQueue<Int64> queue;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0) { queue.Enqueue(op.value); continue; }
                if (op.kind == 1) { queue.Dequeue(); continue; }
                Int64 out = 0;
                const bool ok = (op.kind == 2) ? queue.Front(out)
                              : (op.kind == 3) ? queue.GetMin(out)
                                               : queue.GetMax(out);
                CHECK((op.hasResult != 0) == ok);
                if (ok) { CHECK(out == op.result); }
            }
        }

        Collections::MinMaxQueue<Int64> queue;
        CHECK(queue.IsEmpty());
        Int64 out = 0;
        CHECK(!queue.Front(out) && !queue.GetMin(out) && !queue.GetMax(out));
        CHECK(!queue.Dequeue());
        queue.Enqueue(5);
        queue.Enqueue(1);
        queue.Enqueue(9);
        queue.Enqueue(3);
        CHECK(queue.Count() == 4);
        CHECK(queue.Front(out) && out == 5);
        CHECK(queue.GetMin(out) && out == 1);
        CHECK(queue.GetMax(out) && out == 9);
        CHECK(queue.Dequeue());
        CHECK(queue.Front(out) && out == 1);   // 出队后队首推进
        CHECK(queue.GetMin(out) && out == 1);
        CHECK(queue.Dequeue());
        CHECK(queue.GetMin(out) && out == 3);  // 1 已出队
        CHECK(queue.GetMax(out) && out == 9);
        queue.Clear();
        CHECK(queue.IsEmpty());
    }

    // 3) 左偏堆
    {
        CHECK_SECTION("集合115 / 左偏堆可并优先队列");
        for (const auto& c : LhCases)
        {
            Collections::LeftistHeap<Int64> heap;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0) { heap.Push(op.value); continue; }
                Int64 out = 0;
                const bool ok = (op.kind == 1) ? heap.Pop(out) : heap.Top(out);
                CHECK((op.hasResult != 0) == ok);
                if (ok) { CHECK(out == op.result); }
            }
        }

        // Merge 自洽：两堆合并后包含全部元素，且连续弹出有序
        Collections::LeftistHeap<Int32> left;
        Collections::LeftistHeap<Int32> right;
        for (Int32 i = 0; i < 20; i += 2) { left.Push(i); }
        for (Int32 i = 1; i < 20; i += 2) { right.Push(i); }
        CHECK(left.Count() == 10 && right.Count() == 10);
        left.Merge(right);
        CHECK(right.IsEmpty() && right.Count() == 0);
        CHECK(left.Count() == 20);
        Collections::List<Int32> order;
        Int32 value = 0;
        while (left.Pop(value)) { order.Add(value); }
        CHECK(order.Count() == 20);
        bool ascending = true;
        for (SizeType i = 0; i < order.Count(); ++i)
        {
            ascending = ascending && (order[i] == static_cast<Int32>(i));
        }
        CHECK(ascending);
        CHECK(left.IsEmpty());

        // 边界：空堆、移动语义
        Collections::LeftistHeap<Int32> empty;
        Int32 ignored = 0;
        CHECK(!empty.Top(ignored) && !empty.Pop(ignored));
        empty.Push(7);
        Collections::LeftistHeap<Int32> moved(std::move(empty));
        CHECK(empty.IsEmpty());
        CHECK(moved.Count() == 1 && moved.Top(ignored) && ignored == 7);
        moved.Clear();
        CHECK(moved.IsEmpty());
    }

    // 4) Morton 码
    {
        CHECK_SECTION("算法115 / Morton 码编解码");
        for (const auto& c : MortonCases)
        {
            for (int i = 0; i < c.count; ++i)
            {
                const auto& p = c.points[i];
                CHECK(Algorithms::ZOrderMorton::Encode(p.x, p.y) == p.code);
                UInt32 dx = 0, dy = 0;
                Algorithms::ZOrderMorton::Decode(p.code, dx, dy);
                CHECK(dx == p.x && dy == p.y);
            }
        }

        CHECK(Algorithms::ZOrderMorton::Encode(0, 0) == 0);
        CHECK(Algorithms::ZOrderMorton::Encode(1, 0) == 1);
        CHECK(Algorithms::ZOrderMorton::Encode(0, 1) == 2);
        CHECK(Algorithms::ZOrderMorton::Encode(1, 1) == 3);
        UInt32 x = 0, y = 0;
        Algorithms::ZOrderMorton::Decode(Algorithms::ZOrderMorton::Encode(0xFFFF, 0x1234), x, y);
        CHECK(x == 0xFFFF && y == 0x1234);
    }

    // 5) 希尔伯特曲线
    {
        CHECK_SECTION("算法115 / 希尔伯特曲线编解码");
        for (const auto& c : HilbertCases)
        {
            for (int i = 0; i < c.count; ++i)
            {
                const auto& p = c.points[i];
                CHECK(Algorithms::HilbertCurve::Encode(p.x, p.y, p.order) == p.code);
                UInt32 dx = 0, dy = 0;
                Algorithms::HilbertCurve::Decode(p.code, p.order, dx, dy);
                CHECK(dx == p.x && dy == p.y);
            }
        }

        CHECK(Algorithms::HilbertCurve::Encode(0, 0, 0) == 0);   // 1×1 退化
        UInt32 x = 0, y = 0;
        for (UInt32 order = 1; order <= 5; ++order)
        {
            const UInt32 n = static_cast<UInt32>(1) << order;
            for (UInt32 px = 0; px < n; px += 3)
            {
                for (UInt32 py = 0; py < n; py += 3)
                {
                    const UInt64 d = Algorithms::HilbertCurve::Encode(px, py, order);
                    Algorithms::HilbertCurve::Decode(d, order, x, y);
                    CHECK(x == px && y == py);
                    CHECK(d < static_cast<UInt64>(n) * static_cast<UInt64>(n));
                }
            }
        }
    }
}
