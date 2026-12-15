// ============================================================================
//  第 371 批：Collections / Threading / Mathematics 按族合并（29 → 5）
//  持久化 4、堆队列 6、紧凑位结构 4、线程原语 8、数值优化 7。
// ============================================================================
#include "../ASL/Collections/PersistentStructures.h"
#include "../ASL/Collections/HeapsAndQueues.h"
#include "../ASL/Collections/CompactBitStructures.h"
#include "../ASL/Threading/ThreadPrimitives.h"
#include "../ASL/Mathematics/OptimizationMethods.h"

void TestRound371()
{
    using namespace ::ASL;

    CHECK_SECTION("本体371 / 持久化与可回滚结构");
    {
        Collections::PersistentUnionFind uf(8);
        const auto version = uf.Merge(0, 1, 2);
        CHECK(uf.Connected(version, 1, 2));
        CHECK(!uf.Connected(0, 1, 2));

        Collections::RollbackUnionFind rollback(8);
        const auto mark = rollback.Snapshot();
        rollback.Unite(1, 2);
        CHECK(rollback.Connected(1, 2));
        rollback.Rollback(mark);
        CHECK(!rollback.Connected(1, 2));
    }

    CHECK_SECTION("本体371 / 堆与队列");
    {
        Collections::MinMaxHeap heap;
        heap.Insert(5);
        heap.Insert(1);
        heap.Insert(9);
        Int64 low = 0;
        Int64 high = 0;
        CHECK(heap.Minimum(low));
        CHECK(heap.Maximum(high));
        CHECK(low == 1 && high == 9);

        Collections::BoundedQueue queue(3);
        CHECK(queue.Push(1));
        CHECK(queue.Push(2));
        CHECK(queue.Push(3));
        CHECK(!queue.Push(4));
        CHECK(queue.Size() == 3);
    }

    CHECK_SECTION("本体371 / 紧凑位结构");
    {
        Collections::BitpackedVector packed(3, 100);
        packed.Set(5, 7);
        CHECK(packed.Get(5) == 7);
        CHECK(packed.Count() == 100);

        UInt32 words[1] = {0xD};   // bits 0, 2, 3
        Collections::RankSelectBitvector bits(words, 1);
        CHECK(bits.Rank1(3) == 2);
        CHECK(bits.Rank1(4) == 3);
        CHECK(bits.Ones() == 3);
    }

    CHECK_SECTION("本体371 / 线程同步原语");
    {
        Threading::CountDownLatch latch(3);
        CHECK(latch.Count() == 3);
        latch.CountDown();
        latch.CountDown();
        latch.CountDown();
        CHECK(latch.IsReady());
        CHECK(latch.Count() == 0);

        Threading::TokenBucketLimiter limiter(10, 5);
        CHECK(limiter.TryAcquireAt(1000, 1));
        CHECK(limiter.Available(1000) <= 10);
    }

    CHECK_SECTION("本体371 / 数值优化");
    {
        const double root = Mathematics::GoldenSectionSearch::Minimize(
            0.0, 4.0, 1e-8, [](double value) { return (value - 2.0) * (value - 2.0); });
        CHECK(root > 1.99 && root < 2.01);
    }

    CHECK_SECTION("本体371 / 边界");
    {
        Collections::MinMaxHeap emptyHeap;
        Int64 value = 7;
        CHECK(!emptyHeap.Minimum(value));
        CHECK(value == 7);
        // 容量 < 1 钳为 1（与实现约定一致）
        Collections::BoundedQueue zeroQueue(0);
        CHECK(zeroQueue.Capacity() == 1);
        CHECK(zeroQueue.Push(1));
        CHECK(!zeroQueue.Push(2));
        Threading::CountDownLatch zeroLatch(0);
        CHECK(zeroLatch.IsReady());
    }
}
