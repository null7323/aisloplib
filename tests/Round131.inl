// ============================================================================
//  第 131 轮：硬件建模四件套（缓存 / 分支预测 / 页表 / 寄存器位域）
//  每个模块都有独立 oracle 对拍记录（见 PROGRESS.md 与 tools/round131_oracle.py）：
//  * 缓存模拟器对 Python 组相联 LRU 独立模拟 3 组 × 32 操作；
//  * 分支预测器对 Python bimodal/gshare 独立模拟 2 组 × 40 轮；
//  * 页表遍历器对 Python dict + FIFO TLB 4 组 × 36 操作；
//  * 位域编解码对 Python 独立位运算 4 组 × 28 操作。
//  分支预测器的误预测统计初版只在 PredictAndUpdate 内累加，而 oracle 的
//  "查询 + 更新"分离序列期望 Update 时按更新前预测累计；已改为 Update 内统计。
// ============================================================================
void TestRound131()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 缓存模拟器
    {
        CHECK_SECTION("硬件131 / 组相联缓存与 LRU");
        for (const auto& c : CacheSCases)
        {
            Hardware::CacheSimulator cache(static_cast<SizeType>(c.wayCount),
                                           static_cast<SizeType>(c.lineCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    const bool hit = cache.Access(static_cast<UInt64>(op.address));
                    CHECK(cache.Peek(static_cast<UInt64>(op.address)) || !hit);
                }
                else if (op.kind == 1) { CHECK(static_cast<Int64>(cache.Hits()) == op.expected); }
                else if (op.kind == 2) { CHECK(static_cast<Int64>(cache.Misses()) == op.expected); }
                else { CHECK(static_cast<Int64>(cache.Evictions()) == op.expected); }
            }
            CHECK(cache.Accesses() == cache.Hits() + cache.Misses());
        }

        Hardware::CacheSimulator cache(1, 4);
        CHECK(!cache.Access(0) && cache.Access(0));   // 首次 miss、再次 hit
        CHECK(cache.Hits() == 1 && cache.Misses() == 1);
        cache.Clear();
        CHECK(cache.Accesses() == 0 && cache.Evictions() == 0);
    }

    // 2) 分支预测器
    {
        CHECK_SECTION("硬件131 / bimodal 与 gshare 分支预测");
        for (const auto& c : BpCases)
        {
            Hardware::BranchPredictor predictor(c.mode == 1, 16, 4);
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    predictor.Update(static_cast<UInt64>(op.address), op.taken != 0);
                }
                else if (op.kind == 1)
                {
                    CHECK((predictor.Predict(static_cast<UInt64>(op.address)) ? 1 : 0) == op.expected);
                }
                else
                {
                    CHECK(static_cast<Int64>(predictor.Mispredictions()) == op.expected);
                }
            }
        }

        Hardware::BranchPredictor bimodal(false, 16);
        for (int i = 0; i < 4; ++i)
        {
            bimodal.Update(1, true);   // 计数器从 2 饱和到 3
        }
        CHECK(bimodal.Predict(1));
        for (int i = 0; i < 4; ++i)
        {
            bimodal.Update(1, false);
        }
        CHECK(!bimodal.Predict(1));    // 饱和到 0
        bimodal.Reset();
        CHECK(bimodal.Predict(1) && bimodal.Mispredictions() == 0);
    }

    // 3) 页表遍历器
    {
        CHECK_SECTION("硬件131 / 二级页表与 TLB");
        for (const auto& c : PtCases)
        {
            Hardware::PageTableWalker walker(8, 16, 8);
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    CHECK(walker.Map(static_cast<UInt64>(op.vpn), static_cast<UInt64>(op.frame)));
                }
                else if (op.kind == 1)
                {
                    UInt64 frame = 0;
                    const bool ok = walker.Translate(static_cast<UInt64>(op.vpn), frame);
                    if (op.expected < 0)
                    {
                        CHECK(!ok);
                    }
                    else
                    {
                        CHECK(ok && static_cast<Int64>(frame) == op.expected);
                    }
                }
                else if (op.kind == 2) { CHECK(static_cast<Int64>(walker.TlbHits()) == op.expected); }
                else { CHECK(static_cast<Int64>(walker.PageFaults()) == op.expected); }
            }
        }

        Hardware::PageTableWalker walker(2, 16, 4);
        CHECK(!walker.IsMapped(0));
        UInt64 frame = 0;
        CHECK(!walker.Translate(0, frame));
        CHECK(walker.PageFaults() == 1);
        CHECK(walker.Map(0, 42));
        CHECK(walker.IsMapped(0));
        CHECK(walker.Translate(0, frame) && frame == 42);
        CHECK(walker.Translate(0, frame) && frame == 42);   // TLB 命中
        CHECK(walker.TlbHits() == 1);
        CHECK(!walker.Map(99, 1));   // 越界 vpn
        walker.Clear();
        CHECK(!walker.IsMapped(0) && walker.TlbSize() == 0);
    }

    // 4) 寄存器位域
    {
        CHECK_SECTION("硬件131 / 寄存器位域编解码");
        for (const auto& c : RfCases)
        {
            Hardware::RegisterFieldCodec codec(32);
            for (int i = 0; i < c.fieldCount; ++i)
            {
                CHECK(codec.AddField(static_cast<UInt32>(c.fields[i].offset),
                                     static_cast<UInt32>(c.fields[i].width)));
            }
            CHECK(codec.FieldCount() == static_cast<SizeType>(c.fieldCount));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                UInt64 got = 0;
                if (op.kind == 0)
                {
                    CHECK(codec.Pack(0, static_cast<SizeType>(op.field), op.value, got));
                }
                else
                {
                    CHECK(codec.Extract(op.value, static_cast<SizeType>(op.field), got));
                }
                CHECK(got == static_cast<UInt64>(op.expected));
            }
        }

        Hardware::RegisterFieldCodec codec(32);
        CHECK(!codec.AddField(0, 0));       // 宽度 0
        CHECK(!codec.AddField(32, 1));      // 越界
        CHECK(!codec.AddField(30, 4));      // 超宽
        CHECK(codec.AddField(0, 8));
        CHECK(codec.AddField(8, 8));
        CHECK(codec.Mask(0) == 0xFF);
        CHECK(codec.Mask(1) == 0xFF00);
        UInt64 word = 0;
        CHECK(codec.Pack(0xFFFFFFFF, 0, 0x12, word));
        CHECK(word == 0xFFFFFF12);          // 只改低 8 位
        UInt64 value = 0;
        CHECK(codec.Extract(word, 1, value) && value == 0xFF);
        CHECK(!codec.Extract(word, 9, value));
        CHECK(!codec.Pack(word, 9, 1, value));
    }
}
