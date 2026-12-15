// ============================================================================
//  第 130 轮：d 叉堆 / EWAH 位图 / 斜堆 / 桶队列
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md 与 tools/round130_oracle.py）：
//  * d 叉堆对 Python heapq + 版本号懒删除 4 种叉数 × 40 操作；
//  * EWAH 位图对 Python 集合 4 组 × 36 操作；
//  * 斜堆对 Python heapq 4 组 × 40 操作；
//  * 桶队列对 Python heapq 4 组 × 40 操作。
//  桶队列初版用只增不减的 current_ 游标，导致后续 Push 更小键时被跳过；
//  改为每次从 0 扫描（键域小，开销可忽略），探针阶段抓出并修复。
// ============================================================================
void TestRound130()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) d 叉堆
    {
        CHECK_SECTION("集合130 / d 叉堆与 Update");
        for (const auto& c : DhCases)
        {
            auto run = [&](auto heap)
            {
                for (int i = 0; i < c.opCount; ++i)
                {
                    const auto& op = c.ops[i];
                    if (op.kind == 0) { heap.Push(op.id, op.value); continue; }
                    if (op.kind == 1) { heap.Update(op.id, op.value); continue; }
                    Int64 value = 0;
                    Int32 id = 0;
                    const bool ok = (op.kind == 2) ? heap.Pop(value, id) : heap.Top(value);
                    CHECK((op.hasResult != 0) == ok);
                    if (ok) { CHECK(value == op.result); }
                }
            };
            switch (c.arity)
            {
                case 2: run(Collections::DaryHeap<Int64, Int32, 2>()); break;
                case 3: run(Collections::DaryHeap<Int64, Int32, 3>()); break;
                case 4: run(Collections::DaryHeap<Int64, Int32, 4>()); break;
                case 8: run(Collections::DaryHeap<Int64, Int32, 8>()); break;
            }
        }

        Collections::DaryHeap<Int32, Int32, 4> heap;
        CHECK(heap.IsEmpty());
        Int32 value = 0;
        Int32 id = 0;
        CHECK(!heap.Top(value) && !heap.Pop(value, id));
        heap.Push(1, 10);
        heap.Push(2, 5);
        heap.Push(3, 20);
        CHECK(heap.Count() == 3);
        CHECK(heap.Top(value) && value == 5);
        CHECK(heap.Update(3, 1));       // 减小到最小
        CHECK(heap.Top(value) && value == 1);
        CHECK(heap.Update(3, 30));      // 增大到最大
        CHECK(heap.Top(value) && value == 5);
        CHECK(heap.Pop(value, id) && value == 5 && id == 2);
        CHECK(heap.Remove(1));
        CHECK(!heap.Remove(1));
        CHECK(heap.Count() == 1);
        CHECK(heap.Top(value) && value == 30);
    }

    // 2) EWAH 位图
    {
        CHECK_SECTION("集合130 / EWAH 压缩位图");
        for (const auto& c : EwCases)
        {
            Collections::EwahBitmap bitmap(static_cast<SizeType>(c.capacity));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0) { bitmap.Set(static_cast<SizeType>(op.bit)); continue; }
                if (op.kind == 1)
                {
                    CHECK(bitmap.Get(static_cast<SizeType>(op.bit)) == (op.expected != 0));
                }
                else
                {
                    CHECK(static_cast<Int64>(bitmap.Count()) == op.expected);
                }
            }
            CHECK(static_cast<Int64>(bitmap.Count()) == c.finalCount);
        }

        Collections::EwahBitmap a(128);
        Collections::EwahBitmap b(128);
        CHECK(a.Count() == 0 && a.RunCount() == 0);
        CHECK(!a.Set(128));            // 越界
        CHECK(!a.Get(128));
        for (SizeType i = 0; i < 64; ++i) { a.Set(i); }
        for (SizeType i = 60; i < 100; ++i) { b.Set(i); }
        CHECK(a.Count() == 64 && b.Count() == 40);
        CHECK(a.RunCount() <= 2);      // 连续 64 位压缩成 1 个运行块
        CHECK(a.And(b).Count() == 4);  // 60..63
        CHECK(a.Or(b).Count() == 100);
        a.Clear();
        CHECK(a.Count() == 0);
    }

    // 3) 斜堆
    {
        CHECK_SECTION("集合130 / 斜堆可并堆");
        for (const auto& c : ShCases)
        {
            Collections::SkewHeap<Int64> heap;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0) { heap.Push(op.value); continue; }
                Int64 value = 0;
                const bool ok = (op.kind == 1) ? heap.Pop(value) : heap.Top(value);
                CHECK(ok && value == op.result);
            }
        }

        Collections::SkewHeap<Int32> left;
        Collections::SkewHeap<Int32> right;
        for (Int32 i = 0; i < 30; i += 2) { left.Push(i); }
        for (Int32 i = 1; i < 30; i += 2) { right.Push(i); }
        left.Merge(right);
        CHECK(right.IsEmpty() && left.Count() == 30);
        bool ascending = true;
        Int32 value = 0;
        for (Int32 i = 0; i < 30; ++i)
        {
            CHECK(left.Pop(value));
            ascending = ascending && (value == i);
        }
        CHECK(ascending && left.IsEmpty());

        Collections::SkewHeap<Int32> moved;
        CHECK(!moved.Top(value) && !moved.Pop(value));
        moved.Push(7);
        Collections::SkewHeap<Int32> target(std::move(moved));
        CHECK(moved.IsEmpty() && target.Count() == 1 && target.Top(value) && value == 7);
    }

    // 4) 桶队列
    {
        CHECK_SECTION("集合130 / 桶队列整数键优先级");
        for (const auto& c : BqCases)
        {
            Collections::BucketQueue<Int64> queue(40);
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    CHECK(queue.Push(static_cast<SizeType>(op.value), op.value));
                    continue;
                }
                Int64 value = 0;
                const bool ok = (op.kind == 1) ? queue.Pop(value) : queue.Top(value);
                CHECK(ok && value == op.result);
            }
        }

        Collections::BucketQueue<Int32> queue(10);
        CHECK(queue.IsEmpty());
        Int32 value = 0;
        CHECK(!queue.Top(value) && !queue.Pop(value));
        CHECK(!queue.Push(11, 1));     // 越界键
        // 先大后小：验证游标不会卡在大键上
        CHECK(queue.Push(8, 80));
        CHECK(queue.Push(2, 20));
        CHECK(queue.Push(8, 81));      // 同键 FIFO
        CHECK(queue.Push(1, 10));
        CHECK(queue.Top(value) && value == 10);
        CHECK(queue.Pop(value) && value == 10);
        CHECK(queue.Pop(value) && value == 20);
        CHECK(queue.Pop(value) && value == 80);   // 同键先入先出
        CHECK(queue.Pop(value) && value == 81);
        CHECK(queue.IsEmpty());
        queue.Clear();
        CHECK(queue.IsEmpty());
    }
}
