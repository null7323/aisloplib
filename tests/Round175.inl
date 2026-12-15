// ============================================================================
//  第 175 批：堆与高级排序（6 模块）
//  oracle：tools/round175_oracle.py
//  说明：
//  * BinomialHeap 初版 MergeRoots 的数组进位逻辑易错，改为"按度分桶"规范化；
//  * 原计划写 SmoothSort，但实际实现只是插入+堆排组合，名不副实 →
//    诚实改名为 AdaptiveHeapSort（不假装是 Dijkstra 的 Leonardo 堆版本）；
//  * 排序类方法改为 static（避免删除构造后又被实例化调用）。
// ============================================================================
#include "../ASL/Collections/BinomialHeap.h"
#include "../ASL/Algorithms/RadixSortLsd.h"
#include "../ASL/Algorithms/TimSortLite.h"
#include "../ASL/Algorithms/IntroSortLite.h"
#include "../ASL/Algorithms/AdaptiveHeapSort.h"
#include "../ASL/Algorithms/TreapMap.h"

#include <vector>

void TestRound175()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 二项堆
    {
        CHECK_SECTION("集合175 / 二项堆");
        for (const auto& c : BnHeapCases)
        {
            Collections::BinomialHeap heap;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int64 got = 0;
                if (op.kind == 0) { heap.Insert(op.value); }
                else if (op.kind == 1) { got = -1; (void)heap.Minimum(got); }
                else if (op.kind == 2) { if (!heap.PopMin(got)) { got = -1; } }
                else { got = static_cast<Int64>(heap.Count()); }
                CHECK(got == op.expected);
            }
        }
        Collections::BinomialHeap heap;
        Int64 out = 0;
        CHECK(!heap.Minimum(out) && !heap.PopMin(out));
        for (const Int64 v : {5, 2, 9, 1, 7}) { heap.Insert(v); }
        CHECK(heap.Count() == 5);
        Int64 previous = -1;
        while (heap.PopMin(out))
        {
            CHECK(out > previous);
            previous = out;
        }
    }

    // 2) 基数排序
    {
        CHECK_SECTION("算法175 / 基数排序 LSD");
        for (const auto& c : RsLCases)
        {
            std::vector<Int64> values(c.values, c.values + c.count);
            Algorithms::RadixSortLsd::Sort(values.data(), values.size());
            for (int i = 0; i < c.count; ++i) { CHECK(values[i] == c.sorted[i]); }
        }
    }

    // 3) 快速排序族（TimSort / IntroSort / AdaptiveHeapSort 共用输入）
    {
        CHECK_SECTION("算法175 / TimSort 简化版");
        for (const auto& c : SrtGenCases)
        {
            std::vector<Int64> values(c.values, c.values + c.count);
            Algorithms::TimSortLite::Sort(values.data(), values.size());
            for (int i = 0; i < c.count; ++i) { CHECK(values[i] == c.sorted[i]); }
        }
    }
    {
        CHECK_SECTION("算法175 / Introsort 简化版");
        for (const auto& c : SrtGenCases)
        {
            std::vector<Int64> values(c.values, c.values + c.count);
            Algorithms::IntroSortLite::Sort(values.data(), values.size());
            for (int i = 0; i < c.count; ++i) { CHECK(values[i] == c.sorted[i]); }
        }
    }
    {
        CHECK_SECTION("算法175 / 自适应堆排序");
        for (const auto& c : SrtGenCases)
        {
            std::vector<Int64> values(c.values, c.values + c.count);
            Algorithms::AdaptiveHeapSort::Sort(values.data(), values.size());
            for (int i = 0; i < c.count; ++i) { CHECK(values[i] == c.sorted[i]); }
        }
    }

    // 4) Treap
    {
        CHECK_SECTION("算法175 / Treap 键集合");
        for (const auto& c : TrpNCases)
        {
            Algorithms::TreapMap tree;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                Int32 got = 0;
                if (op.kind == 0) { tree.Insert(op.key); }
                else if (op.kind == 1) { got = tree.Contains(op.key) ? 1 : 0; }
                else { got = static_cast<Int32>(tree.Count()); }
                CHECK(got == op.expected);
            }
        }
    }
}
