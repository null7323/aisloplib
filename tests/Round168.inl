// ============================================================================
//  第 168 批：并发/同步（CountDownLatch / CyclicBarrier / BoundedQueue / HazardPointer）
//  oracle：tools/round168_oracle.py
//  修：oracle 的 Retire 操作未把指针值写入 ptr 字段，C++ 无从得知退休对象。
// ============================================================================
void TestRound168()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;
    {
        CHECK_SECTION("并发168 / 倒计数闩");
        for (const auto& c : LatchCases)
        {
            Threading::CountDownLatch latch(static_cast<UInt32>(c.initial));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { latch.CountDown(); got = 0; }
                else if (op.kind == 1) { got = latch.IsReady() ? 1 : 0; }
                else { got = static_cast<Int32>(latch.Count()); }
                CHECK(got == op.expected);
            }
        }
        Threading::CountDownLatch zero(0);
        CHECK(zero.IsReady());
        zero.Reset();
        CHECK(zero.IsReady());
    }
    {
        CHECK_SECTION("并发168 / 循环栅栏");
        for (const auto& c : CycCases)
        {
            Threading::CyclicBarrier barrier(static_cast<UInt32>(c.parties));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { got = static_cast<Int32>(barrier.Arrive()); }
                else if (op.kind == 1) { got = static_cast<Int32>(barrier.Generation()); }
                else { got = static_cast<Int32>(barrier.Waiting()); }
                CHECK(got == op.expected);
            }
        }
        Threading::CyclicBarrier single(1);
        CHECK(single.Arrive() == 1 && single.Generation() == 1);
    }
    {
        CHECK_SECTION("集合168 / 有界队列");
        for (const auto& c : BndCases)
        {
            Collections::BoundedQueue queue(static_cast<SizeType>(c.capacity));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { got = queue.Push(op.value) ? 0 : -1; }
                else if (op.kind == 1) { Int64 v = 0; got = queue.Pop(v) ? static_cast<Int32>(v) : -1; }
                else { got = static_cast<Int32>(queue.Size()); }
                CHECK(got == op.expected);
            }
        }
        Collections::BoundedQueue queue(2);
        CHECK(queue.Empty() && !queue.Full());
        CHECK(queue.Push(1) && queue.Push(2));
        CHECK(queue.Full() && !queue.Push(3));
        Int64 out = 0;
        CHECK(queue.Front(out) && out == 1);
        CHECK(queue.Pop(out) && out == 1);
        CHECK(!queue.Full() && queue.Size() == 1);
    }
    {
        CHECK_SECTION("并发168 / 危险指针");
        for (const auto& c : HzpCases)
        {
            Threading::HazardPointer hp(static_cast<SizeType>(c.slotCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { hp.Protect(static_cast<SizeType>(op.slot), static_cast<UInt64>(op.ptr)); got = 0; }
                else if (op.kind == 1) { hp.Clear(static_cast<SizeType>(op.slot)); got = 0; }
                else if (op.kind == 2) { hp.Retire(static_cast<UInt64>(op.ptr)); got = 0; }
                else if (op.kind == 3) { got = static_cast<Int32>(hp.Scan()); }
                else { got = static_cast<Int32>(hp.HazardCount()); }
                CHECK(got == op.expected);
            }
        }
        Threading::HazardPointer hp(2);
        hp.Protect(0, 7);
        hp.Retire(7);
        hp.Retire(9);
        CHECK(hp.Scan() == 1);       // 7 被保护，只回收 9
        hp.Clear(0);
        CHECK(hp.Scan() == 1);       // 现在 7 可回收
        CHECK(hp.TotalReclaimed() == 2);
    }
}
