// ============================================================================
//  第 214 轮：非比较排序（复用核心优先队列做堆校验）
//  oracle：tools/round214_oracle.py
//  审计角度：值域宽度用 Int64 计算（maximum-minimum+1 在 Int32 极端值下会溢出）；
//  核心已有 Collections/PriorityQueue（二叉堆 + O(n) 建堆），本轮不再新增
//  重复的 BinaryHeap，堆用例直接对 PriorityQueue 对拍并校验堆序不变量。
// ============================================================================
#include "../ASL/Algorithms/LinearSorts.h"
#include "../ASL/Collections/PriorityQueue.h"
#include "../ASL/Core/Hash.h"   // ASL::Less / ASL::Greater

namespace
{
    /// <summary>校验优先队列底层容器满足比较器要求的堆序。</summary>
    template <typename Compare>
    bool HeapOrderValid(const ::ASL::Collections::PriorityQueue<::ASL::Int64, Compare>& heap,
                        const Compare& compare)
    {
        const auto& data = heap.GetContainer();
        for (::ASL::SizeType i = 1; i < data.Count(); ++i)
        {
            const ::ASL::SizeType parent = (i - 1) / 2;
            if (compare(data[i], data[parent]))
            {
                return false;
            }
        }
        return true;
    }

    /// <summary>回放一组堆操作：0=压入 1=弹出 2=读顶 3=替换堆顶。</summary>
    template <typename Heap, typename Compare>
    void ReplayHeapCase(const ::ASL::Test::HeapCase& c, const Compare& compare)
    {
        Heap heap;
        for (int i = 0; i < c.opCount; ++i)
        {
            const auto& op = c.ops[i];
            ::ASL::Int64 got = 0;
            if (op.kind == 0)
            {
                heap.Push(op.value);
            }
            else if (op.kind == 1)
            {
                got = heap.Top();
                heap.Pop();
            }
            else if (op.kind == 2)
            {
                got = heap.Top();
            }
            else
            {
                // 替换堆顶 = 弹出后压入；比较器决定新顶与其他元素的相对顺序。
                heap.Pop();
                heap.Push(op.value);
                got = heap.Top();
            }
            CHECK(got == op.expected);
            CHECK(HeapOrderValid(heap, compare));   // 不变量：每次操作后堆序成立
        }
    }
}  // namespace

void TestRound214()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    CHECK_SECTION("本体214 / 计数排序");
    for (const auto& c : CountSortCases)
    {
        Int32 output[12] = {0};
        CHECK(Algorithms::LinearSorts::CountingSort(
            c.values, static_cast<SizeType>(c.count), output, c.minimum, c.maximum));
        for (int i = 0; i < c.count; ++i) { CHECK(output[i] == c.expected[i]); }
    }
    {
        // 非法值域与越界值必须被拒绝，而不是写越界
        Int32 output[2] = {0};
        const Int32 values[2] = {1, 2};
        CHECK(!Algorithms::LinearSorts::CountingSort(values, 2, output, 5, 1));
        CHECK(!Algorithms::LinearSorts::CountingSort(values, 2, output, 2, 3));
        CHECK(Algorithms::LinearSorts::CountingSort(nullptr, 0, output, 0, 1));
    }

    CHECK_SECTION("本体214 / 桶排序");
    for (const auto& c : BucketSortCases)
    {
        Int32 output[12] = {0};
        CHECK(Algorithms::LinearSorts::BucketSort(
            c.values, static_cast<SizeType>(c.count), output,
            static_cast<SizeType>(c.bucketCount)));
        for (int i = 0; i < c.count; ++i) { CHECK(output[i] == c.expected[i]); }
    }
    {
        // 极端值域：maximum-minimum 会溢出 Int32，必须靠 Int64 分桶
        const Int32 extremes[3] = {-2147483647 - 1, 0, 2147483647};
        Int32 output[3] = {0};
        CHECK(Algorithms::LinearSorts::BucketSort(extremes, 3, output, 4));
        CHECK(output[0] == extremes[0]);
        CHECK(output[1] == 0);
        CHECK(output[2] == extremes[2]);

        // 单桶：整段排序；桶数多于元素：大量空桶不能打乱区间边界
        const Int32 duplicates[5] = {4, 4, 1, 9, 4};
        const Int32 expectedDuplicates[5] = {1, 4, 4, 4, 9};
        Int32 sortedDuplicates[5] = {0};
        CHECK(Algorithms::LinearSorts::BucketSort(duplicates, 5, sortedDuplicates, 1));
        for (int i = 0; i < 5; ++i) { CHECK(sortedDuplicates[i] == expectedDuplicates[i]); }
        CHECK(Algorithms::LinearSorts::BucketSort(duplicates, 5, sortedDuplicates, 9));
        for (int i = 0; i < 5; ++i) { CHECK(sortedDuplicates[i] == expectedDuplicates[i]); }
    }

    CHECK_SECTION("本体214 / 二叉堆（PriorityQueue）");
    using MinHeap = Collections::PriorityQueue<Int64, Less<Int64>>;
    using MaxHeap = Collections::PriorityQueue<Int64>;
    for (const auto& c : HeapCases)
    {
        if (c.maxFirst != 0)
        {
            ReplayHeapCase<MaxHeap>(c, Greater<Int64>{});
        }
        else
        {
            ReplayHeapCase<MinHeap>(c, Less<Int64>{});
        }
    }

    CHECK_SECTION("本体214 / 堆的建堆与空堆");
    {
        const Int64 values[6] = {5, 3, 9, 1, 7, 2};
        MinHeap minHeap;
        for (Int64 value : values)
        {
            minHeap.Push(value);
        }
        CHECK(minHeap.Count() == 6);
        CHECK(HeapOrderValid(minHeap, Less<Int64>{}));
        const Int64 sortedValues[6] = {1, 2, 3, 5, 7, 9};
        for (int i = 0; i < 6; ++i)
        {
            CHECK(minHeap.Top() == sortedValues[i]);
            minHeap.Pop();
            CHECK(HeapOrderValid(minHeap, Less<Int64>{}));
        }
        CHECK(minHeap.IsEmpty());
        CHECK(minHeap.Count() == 0);
        minHeap.Pop();   // 空堆弹出是 no-op，不应崩
        CHECK(minHeap.IsEmpty());

        // 迭代器区间构造内部调用 O(n) Heapify
        MaxHeap maxHeap(values, values + 6);
        CHECK(maxHeap.Count() == 6);
        CHECK(HeapOrderValid(maxHeap, Greater<Int64>{}));
        CHECK(maxHeap.Top() == 9);
        maxHeap.Pop();
        CHECK(maxHeap.Top() == 7);
    }
}
