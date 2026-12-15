// ============================================================================
//  第 129 轮：基数堆 / 配对堆 / CountSketch / Sparkline
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md 与 tools/round129_oracle.py）：
//  * 基数堆对 Python heapq 4 组 × 40 操作；
//  * 配对堆对 Python heapq 4 组 × 40 操作；
//  * CountSketch 对 Python 独立模拟确定性哈希规范 4 组 × 40 操作；
//  * Sparkline 对 Python 格式化规则 6 组。
//  基数堆初版用 key XOR last 最高位分桶（键等于 last 但不相等时也进桶0），
//  导致顺序错乱；已改为按 key-last 的范围分桶，探针阶段抓出并修复。
// ============================================================================
void TestRound129()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 基数堆
    {
        CHECK_SECTION("集合129 / 基数堆单调键");
        for (const auto& c : RadixHCases)
        {
            Collections::RadixHeap<Int32> heap;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    CHECK(heap.Push(static_cast<UInt64>(op.value), i));
                }
                else if (op.kind == 1)
                {
                    UInt64 key = 0;
                    Int32 value = 0;
                    const bool ok = heap.Pop(key, value);
                    CHECK(ok && static_cast<Int64>(key) == op.result);
                }
                else
                {
                    UInt64 key = 0;
                    Int32 value = 0;
                    const bool ok = heap.Top(key, value);
                    CHECK(ok && static_cast<Int64>(key) == op.result);
                }
            }
        }

        Collections::RadixHeap<Int32> heap(10);
        CHECK(heap.IsEmpty() && heap.Count() == 0);
        UInt64 key = 0;
        Int32 value = 0;
        CHECK(!heap.Top(key, value) && !heap.Pop(key, value));
        CHECK(!heap.Push(9, 0));    // 小于 last
        CHECK(heap.Push(10, 1));
        CHECK(heap.Push(10, 2));    // 重复键
        CHECK(heap.Push(11, 3));
        CHECK(heap.Count() == 3);
        // 基数堆不保证相同键的相对顺序（桶内 LIFO），只断言弹出键的有序性
        CHECK(heap.Top(key, value) && key == 10);
        CHECK(heap.Pop(key, value) && key == 10);
        CHECK(heap.Pop(key, value) && key == 10);
        CHECK(heap.Pop(key, value) && key == 11);
        CHECK(heap.IsEmpty());
    }

    // 2) 配对堆
    {
        CHECK_SECTION("集合129 / 配对堆可并优先队列");
        for (const auto& c : PhCases)
        {
            Collections::PairingHeap<Int64> heap;
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0) { heap.Push(op.value); continue; }
                Int64 out = 0;
                const bool ok = (op.kind == 1) ? heap.Pop(out) : heap.Top(out);
                CHECK(ok && out == op.result);
            }
        }

        Collections::PairingHeap<Int32> left;
        Collections::PairingHeap<Int32> right;
        for (Int32 i = 0; i < 20; i += 2) { left.Push(i); }
        for (Int32 i = 1; i < 20; i += 2) { right.Push(i); }
        left.Merge(right);
        CHECK(right.IsEmpty() && right.Count() == 0);
        CHECK(left.Count() == 20);
        bool ascending = true;
        Int32 value = 0;
        for (Int32 i = 0; i < 20; ++i)
        {
            CHECK(left.Pop(value));
            ascending = ascending && (value == i);
        }
        CHECK(ascending && left.IsEmpty());

        Collections::PairingHeap<Int32> empty;
        Int32 ignored = 0;
        CHECK(!empty.Top(ignored) && !empty.Pop(ignored));
        empty.Clear();
        CHECK(empty.IsEmpty());
    }

    // 3) CountSketch
    {
        CHECK_SECTION("数学129 / CountSketch 有符号草图");
        for (const auto& c : CsCases)
        {
            Mathematics::CountSketch sketch(static_cast<SizeType>(c.width),
                                            static_cast<SizeType>(c.depth));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    sketch.Update(static_cast<UInt64>(op.key), op.delta);
                }
                else
                {
                    CHECK(sketch.Estimate(static_cast<UInt64>(op.key)) == op.expected);
                }
            }
        }

        // 无碰撞配置（depth=1、key<width）下估计应精确等于真实计数
        Mathematics::CountSketch exact(32, 1);
        exact.Update(3, 5);
        exact.Update(3, -2);
        exact.Update(7, 9);
        CHECK(exact.UpdateCount() == 3);
        CHECK(exact.Estimate(3) == 3);
        CHECK(exact.Estimate(7) == 9);
        CHECK(exact.Estimate(11) == 0);
        exact.Clear();
        CHECK(exact.UpdateCount() == 0 && exact.Estimate(3) == 0);
    }

    // 4) Sparkline
    {
        CHECK_SECTION("文本129 / Sparkline 紧凑时序图");
        for (const auto& c : SpCases)
        {
            Int64 values[32];
            for (int i = 0; i < c.count; ++i) { values[i] = c.values[i]; }
            const String got = Text::Sparkline::Format(values, values + c.count);
            CHECK(got == String(c.expected));
        }

        CHECK(Text::Sparkline::Format(static_cast<const Int64*>(nullptr),
                                      static_cast<const Int64*>(nullptr)).IsEmpty());
        Int64 same[3] = {7, 7, 7};
        CHECK(Text::Sparkline::Format(same, same + 3) == String("\xE2\x96\x81\xE2\x96\x81\xE2\x96\x81"));
        Int64 ramp[4] = {0, 1, 2, 3};
        CHECK(Text::Sparkline::Format(ramp, ramp + 4) ==
              String("\xE2\x96\x81\xE2\x96\x83\xE2\x96\x85\xE2\x96\x88"));
    }
}
