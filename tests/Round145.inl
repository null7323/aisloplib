// ============================================================================
//  第 145 轮：硬件三件套（流水线 / ECC / 地址交织）+ 算法三件套（Lyndon /
//  连分数 / 二维位图）
//  独立 oracle：tools/round145_oracle.py 与 tools/round145_algo_oracle.py
//  * 流水线对 Python 状态机 4 组；ECC (32,26) SECDED 对 Python 汉明码 3 组；
//    地址交织对 Python 位运算 3 组；
//  * Lyndon 对 Python Duval 7 组；连分数对 Python Fraction 4 组；二维位图对 Python 集合 3 组。
//  编写期修的真实缺陷：连分数负数展开用 C++ 截断除法得到非标准（含负项）结果，
//  改为 floor 取整（保证 a1..an >= 1），与标准连分数定义一致。
// ============================================================================
void TestRound145()
{
    using namespace ::ASL;
    using namespace ::ASL::Test;

    // 1) 流水线
    {
        CHECK_SECTION("硬件145 / 五级流水线冒险统计");
        for (const auto& c : PipeCases)
        {
            std::vector<Hardware::PipelineInstruction> insns;
            for (int i = 0; i < c.count; ++i)
            {
                insns.push_back({static_cast<Hardware::PipeOpcode>(c.insns[i].op), c.insns[i].dep});
            }
            const auto r = Hardware::PipelineSimulator::Simulate(insns);
            CHECK(static_cast<int>(r.TotalCycles) == c.expectedCycles);
            CHECK(static_cast<int>(r.StallCycles) == c.stalls);
            CHECK(static_cast<int>(r.FlushCycles) == c.flushes);
        }
        std::vector<Hardware::PipelineInstruction> empty;
        CHECK(Hardware::PipelineSimulator::Simulate(empty).TotalCycles == 0);

        // 手工：3 条 ALU，后两条依赖前一条
        std::vector<Hardware::PipelineInstruction> seq = {
            {Hardware::PipeOpcode::Alu, -1},
            {Hardware::PipeOpcode::Alu, 0},
            {Hardware::PipeOpcode::Load, 1}};
        const auto r = Hardware::PipelineSimulator::Simulate(seq);
        CHECK(r.FlushCycles == 0);
        CHECK(r.StallCycles > 0);
    }

    // 2) ECC
    {
        CHECK_SECTION("硬件145 / SECDED 32/26 汉明码");
        for (const auto& c : EccCases)
        {
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    CHECK(Hardware::EccSimulator::Encode(op.input) == op.expected);
                }
                else if (op.kind == 1)
                {
                    CHECK(Hardware::EccSimulator::Decode(op.input).Data == op.expected);
                }
                else if (op.kind == 2)
                {
                    const bool got = Hardware::EccSimulator::Decode(op.input).SingleBitError;
                    CHECK((got ? 1u : 0u) == op.expected);
                }
                else
                {
                    const bool got = Hardware::EccSimulator::Decode(op.input).DoubleBitError;
                    CHECK((got ? 1u : 0u) == op.expected);
                }
            }
        }

        // 手工：编码后无错可还原；单比特翻转可纠正；双比特翻转报双错
        const UInt32 data = 0x2AAAAAAu & 0x3FFFFFFu;   // 26 位
        const UInt32 code = Hardware::EccSimulator::Encode(data);
        auto clean = Hardware::EccSimulator::Decode(code);
        CHECK(clean.Data == data && !clean.SingleBitError && !clean.DoubleBitError);
        auto single = Hardware::EccSimulator::Decode(code ^ (1u << 5));
        CHECK(single.Data == data && single.SingleBitError && !single.DoubleBitError);
        auto dbl = Hardware::EccSimulator::Decode(code ^ (1u << 5) ^ (1u << 9));
        CHECK(dbl.DoubleBitError && !dbl.SingleBitError);
    }

    // 3) 地址交织
    {
        CHECK_SECTION("硬件145 / 物理地址交织拆分");
        for (const auto& c : MiCases)
        {
            Hardware::MemoryInterleave mi(static_cast<UInt32>(c.channelBits),
                                          static_cast<UInt32>(c.rankBits), 8);
            for (int i = 0; i < c.addressCount; ++i)
            {
                const auto s = mi.Decode(static_cast<UInt64>(c.addresses[i]));
                CHECK(s.Channel == c.channels[i]);
                CHECK(s.Rank == c.ranks[i]);
                CHECK(s.Offset == c.offsets[i]);
            }
            CHECK(mi.ChannelCount() == (1ull << c.channelBits));
            CHECK(mi.RankCount() == (1ull << c.rankBits));
        }
        Hardware::MemoryInterleave single(0, 0, 8);
        CHECK(single.ChannelCount() == 1 && single.RankCount() == 1);
        const auto s = single.Decode(0x12345678ull);
        CHECK(s.Channel == 0 && s.Rank == 0 && s.Offset == 0x78);
    }

    // 4) Lyndon 分解
    {
        CHECK_SECTION("算法145 / Lyndon 分解（Duval）");
        for (const auto& c : LyCases)
        {
            const std::string text(c.text);
            const auto parts = Algorithms::LyndonFactorization::Decompose(text.data(), text.size());
            CHECK(static_cast<int>(parts.size()) == c.partCount);
            for (int i = 0; i < c.partCount && i < static_cast<int>(parts.size()); ++i)
            {
                const std::string got = text.substr(parts[i].Start, parts[i].Length);
                CHECK(got == std::string(c.parts[i]));
            }
        }
        const auto none = Algorithms::LyndonFactorization::Decompose("", 0);
        CHECK(none.empty());
    }

    // 5) 连分数
    {
        CHECK_SECTION("算法145 / 连分数与收敛子");
        for (const auto& c : CfCases)
        {
            const auto r = Algorithms::ContinuedFraction::Expand(c.num, c.den);
            CHECK(static_cast<int>(r.Terms.size()) == c.termCount);
            for (int i = 0; i < c.termCount && i < static_cast<int>(r.Terms.size()); ++i)
            {
                CHECK(r.Terms[i] == c.terms[i]);
            }
            for (int i = 0; i < c.convCount; ++i)
            {
                CHECK(r.ConvergentNumerators[i] == c.convNum[i]);
                CHECK(r.ConvergentDenominators[i] == c.convDen[i]);
            }
        }
        // 标准展开：负数也保证 a1..an >= 1
        const auto neg = Algorithms::ContinuedFraction::Expand(-7, 3);
        CHECK(neg.Terms.size() >= 2);
        CHECK(neg.Terms[0] == -3);
        for (SizeType i = 1; i < neg.Terms.size(); ++i)
        {
            CHECK(neg.Terms[i] >= 1);
        }
        CHECK(Algorithms::ContinuedFraction::Expand(1, 0).Terms.empty());
    }

    // 6) 二维位图
    {
        CHECK_SECTION("集合145 / 二维位图行列计数");
        for (const auto& c : B2Cases)
        {
            Collections::BitSet2D grid(static_cast<SizeType>(c.rows), static_cast<SizeType>(c.cols));
            for (int i = 0; i < c.opCount; ++i)
            {
                const auto& op = c.ops[i];
                if (op.kind == 0)
                {
                    CHECK(grid.Set(static_cast<SizeType>(op.row), static_cast<SizeType>(op.col)));
                }
                else if (op.kind == 1)
                {
                    CHECK((grid.Get(static_cast<SizeType>(op.row), static_cast<SizeType>(op.col)) ? 1 : 0) == op.expected);
                }
                else if (op.kind == 2)
                {
                    CHECK(static_cast<int>(grid.Count()) == op.expected);
                }
                else if (op.kind == 3)
                {
                    CHECK(static_cast<int>(grid.RowCount(static_cast<SizeType>(op.row))) == op.expected);
                }
                else
                {
                    CHECK(static_cast<int>(grid.ColumnCount(static_cast<SizeType>(op.col))) == op.expected);
                }
            }
        }
        Collections::BitSet2D grid(4, 70);   // 跨 64 位字
        CHECK(grid.Set(0, 0) && grid.Set(0, 65));
        CHECK(grid.Set(0, 0));               // 幂等
        CHECK(grid.Count() == 2);
        CHECK(grid.RowCount(0) == 2 && grid.ColumnCount(0) == 1 && grid.ColumnCount(65) == 1);
        CHECK(grid.Reset(0, 0));
        CHECK(grid.Count() == 1 && grid.ColumnCount(0) == 0);
        CHECK(!grid.Set(4, 0) && !grid.Get(4, 0));
        grid.Clear();
        CHECK(grid.Count() == 0 && grid.RowCount(0) == 0);
    }
}
