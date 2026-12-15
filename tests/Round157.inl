// ============================================================================
//  第 157 轮：RV32IM 支配关系、支配树与自然循环（Emulation 命名空间）
//  独立 oracle：tools/round157_oracle.py 内从零实现的集合数据流模型，
//  另用"删去某块后目标是否仍可达"的暴力定义逐对校验支配关系，并用第二套
//  Cooper–Harvey–Kennedy 实现互查 idom；自然循环做成员可达性质校验。
//  本测试回放 51 组向量，逐块比对 idom/深度/孩子数/循环归属，并手工用
//  真实 RV32 程序（解释器编码）串起 ControlFlow + Dominance，覆盖错误路径。
// ============================================================================

namespace
{
    /// <summary>把向量块描述转换成运行时块对象。</summary>
    void ConvertDomBlocks(const ::ASL::Test::Rv32DomCase& c,
                          ::ASL::Emulation::RiscV::Rv32CfgBlock* blocks) noexcept
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;
        for (UInt32 b = 0; b < c.BlockCount; ++b)
        {
            blocks[b] = Rv::Rv32CfgBlock{};
            blocks[b].StartWord = c.Blocks[b].StartWord;
            blocks[b].WordCount = c.Blocks[b].WordCount;
            blocks[b].EdgeCount = c.Blocks[b].EdgeCount;
            for (UInt32 e = 0; e < 2; ++e)
            {
                blocks[b].Edges[e].Kind =
                    static_cast<Rv::Rv32CfgEdgeKind>(c.Blocks[b].Edges[e].Kind);
                blocks[b].Edges[e].TargetBlock = c.Blocks[b].Edges[e].TargetBlock;
                blocks[b].Edges[e].TargetAddress = c.Blocks[b].Edges[e].TargetAddress;
            }
        }
    }

    /// <summary>回放一个支配分析向量用例。</summary>
    template <::ASL::UInt32 BC, ::ASL::UInt32 PC>
    void ReplayDomCase(const ::ASL::Test::Rv32DomCase& c)
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;

        Rv::Rv32CfgBlock blocks[16] = {};
        ConvertDomBlocks(c, blocks);

        Rv::Rv32Dominance<BC, PC> dom;
        const Rv::Rv32CfgBlock* input = c.BlockCount != 0 ? blocks : nullptr;
        const Rv::Rv32DominanceError error =
            dom.Build(input, static_cast<UInt32>(c.BlockCount), c.EntryBlock);

        if (static_cast<int>(error) != c.ExpectedError)
        {
            std::printf("  [DOM-ERROR] %s: got %s want %d\n",
                        c.Name, Rv::Rv32DominanceErrorName(error), c.ExpectedError);
        }
        CHECK(static_cast<int>(error) == c.ExpectedError);
        if (error != Rv::Rv32DominanceError::None)
        {
            CHECK(dom.BlockCount() == 0);
            CHECK(dom.ReachableCount() == 0);
            CHECK(dom.BackEdgeCount() == 0);
            CHECK(dom.LoopCount() == 0);
            return;
        }

        CHECK(dom.BlockCount() == c.BlockCount);
        CHECK(dom.EntryBlock() == c.EntryBlock);
        CHECK(dom.ReachableCount() == c.ReachableCount);
        CHECK(dom.BackEdgeCount() == c.BackEdgeCount);
        CHECK(dom.LoopCount() == c.LoopCount);
        CHECK(dom.ImmediateDominator(c.EntryBlock) == Rv::Rv32InvalidBlock);
        CHECK(dom.DominatorDepth(c.EntryBlock) == 0);

        for (UInt32 b = 0; b < c.BlockCount; ++b)
        {
            const UInt32 idom = dom.ImmediateDominator(b);
            const bool reachable = dom.IsReachable(b);

            bool match = idom == c.ImmediateDominators[b] &&
                         dom.DominatorDepth(b) == c.DominatorDepth[b] &&
                         dom.DominatorTreeChildCount(b) == c.TreeChildCount[b] &&
                         dom.LoopDepth(b) == c.LoopDepths[b] &&
                         dom.DominatorTreeParent(b) == idom;
            if (!match)
            {
                std::printf("  [DOM-BLOCK] %s: block %u mismatch\n",
                            c.Name, static_cast<unsigned>(b));
            }
            CHECK(match);

            if (reachable)
            {
                // 入口支配所有可达块；idom 必须严格支配本块。
                CHECK(dom.IsDominator(c.EntryBlock, b));
                if (idom != Rv::Rv32InvalidBlock)
                {
                    CHECK(dom.IsDominator(idom, b));
                }
                // 孩子表必须与父指针互相印证。
                const UInt32 childCount = dom.DominatorTreeChildCount(b);
                CHECK(dom.DominatorTreeChild(b, childCount) == Rv::Rv32InvalidBlock);
                UInt32 visited = 0;
                for (UInt32 i = 0; i < childCount; ++i)
                {
                    const UInt32 child = dom.DominatorTreeChild(b, i);
                    CHECK(child != Rv::Rv32InvalidBlock);
                    CHECK(dom.DominatorTreeParent(child) == b);
                    ++visited;
                }
                CHECK(visited == childCount);
            }
            else
            {
                CHECK(idom == Rv::Rv32InvalidBlock);
                CHECK(!dom.IsDominator(b, b));
                CHECK(!dom.IsDominator(c.EntryBlock, b));
            }
        }

        for (UInt32 l = 0; l < c.LoopCount; ++l)
        {
            const UInt32 header = dom.LoopHeader(l);
            CHECK(header == c.LoopHeaders[l]);
            CHECK(header != Rv::Rv32InvalidBlock);
            CHECK(dom.LoopSize(l) == c.LoopSizes[l]);

            const UInt32 mask = c.LoopMasks[l];
            UInt32 members = 0;
            for (UInt32 b = 0; b < c.BlockCount; ++b)
            {
                const bool contains = dom.LoopContains(l, b);
                CHECK(contains == (((mask >> b) & 1u) != 0));
                if (contains)
                {
                    ++members;
                    CHECK(dom.IsDominator(header, b));
                }
            }
            CHECK(members == dom.LoopSize(l));
        }

        CHECK(dom.LoopHeader(c.LoopCount) == Rv::Rv32InvalidBlock);
        CHECK(dom.LoopSize(c.LoopCount) == 0);
        CHECK(!dom.LoopContains(c.LoopCount, 0));
        CHECK(!dom.LoopContains(0, c.BlockCount));

        CHECK(dom.ImmediateDominator(c.BlockCount) == Rv::Rv32InvalidBlock);
        CHECK(dom.DominatorDepth(c.BlockCount) == 0);
        CHECK(dom.DominatorTreeChildCount(c.BlockCount) == 0);
        CHECK(dom.LoopDepth(c.BlockCount) == 0);
    }

    /// <summary>按 Profile 分发到对应容量实例。</summary>
    void ReplayDomProfile(const ::ASL::Test::Rv32DomCase& c)
    {
        switch (c.Profile)
        {
        case 0: ReplayDomCase<64, 128>(c); break;
        case 1: ReplayDomCase<8, 16>(c); break;
        case 2: ReplayDomCase<4, 8>(c); break;
        case 3: ReplayDomCase<4, 4>(c); break;
        default:
            CHECK(false);
            break;
        }
    }

    /// <summary>用真实程序串起控制流图与支配分析。</summary>
    void TestDominanceRealPrograms()
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;

        CHECK_SECTION("Emulation / Rv32Dominance real programs");

        // 1) 单循环求和程序：0/1 是前置块，2 是循环体块头，3 是出口。
        {
            const UInt32 words[5] = {
                Rv::Encoder::Addi(5, 0, 0),
                Rv::Encoder::Addi(6, 0, 3),
                Rv::Encoder::Addi(5, 5, 1),
                Rv::Encoder::Bne(5, 6, static_cast<UInt32>(-4)),
                Rv::Encoder::Ecall(),
            };
            Rv::Rv32ControlFlow<16, 16> cfg;
            CHECK(cfg.Build(words, 5, 0x1000u) == Rv::Rv32CfgError::None);
            CHECK(cfg.BlockCount() == 3);

            Rv::Rv32Dominance<16> dom;
            CHECK(dom.Build(cfg.Blocks(), cfg.BlockCount(), 0) ==
                  Rv::Rv32DominanceError::None);
            CHECK(dom.ReachableCount() == 3);
            CHECK(dom.BackEdgeCount() == 1);
            CHECK(dom.LoopCount() == 1);
            CHECK(dom.LoopHeader(0) == 1);
            CHECK(dom.LoopSize(0) == 1);
            CHECK(dom.LoopContains(0, 1));
            CHECK(!dom.LoopContains(0, 0));
            CHECK(dom.LoopDepth(1) == 1);
            CHECK(dom.LoopDepth(0) == 0);

            CHECK(dom.ImmediateDominator(1) == 0);
            CHECK(dom.ImmediateDominator(2) == 1);
            CHECK(dom.DominatorDepth(2) == 2);
            CHECK(dom.DominatorTreeChildCount(0) == 1);
            CHECK(dom.DominatorTreeChild(0, 0) == 1);
            CHECK(dom.DominatorTreeChild(1, 0) == 2);
            CHECK(dom.IsDominator(0, 2));
            CHECK(dom.IsDominator(1, 2));
            CHECK(!dom.IsDominator(2, 1));
            CHECK(!dom.IsDominator(1, 0));
        }

        // 2) 嵌套循环：外层头 1、内层头 2，内层被外层包含。
        {
            const UInt32 words[8] = {
                Rv::Encoder::Addi(5, 0, 0),
                Rv::Encoder::Addi(6, 0, 2),
                Rv::Encoder::Addi(7, 0, 0),
                Rv::Encoder::Addi(7, 7, 1),
                Rv::Encoder::Bne(7, 6, static_cast<UInt32>(-4)),
                Rv::Encoder::Addi(5, 5, 1),
                Rv::Encoder::Bne(5, 6, static_cast<UInt32>(-16)),
                Rv::Encoder::Ecall(),
            };
            Rv::Rv32ControlFlow<16, 16> cfg;
            CHECK(cfg.Build(words, 8, 0x1000u) == Rv::Rv32CfgError::None);
            CHECK(cfg.BlockCount() == 5);

            Rv::Rv32Dominance<16> dom;
            CHECK(dom.Build(cfg.Blocks(), cfg.BlockCount(), 0) ==
                  Rv::Rv32DominanceError::None);
            CHECK(dom.BackEdgeCount() == 2);
            CHECK(dom.LoopCount() == 2);

            // 内层先被扫描到（源块下标更小）。
            CHECK(dom.LoopHeader(0) == 2);
            CHECK(dom.LoopSize(0) == 1);
            CHECK(dom.LoopHeader(1) == 1);
            CHECK(dom.LoopSize(1) == 3);
            CHECK(dom.LoopContains(1, 1));
            CHECK(dom.LoopContains(1, 3));
            CHECK(!dom.LoopContains(1, 4));
            CHECK(dom.LoopDepth(2) == 2);
            CHECK(dom.LoopDepth(3) == 1);
            CHECK(dom.LoopDepth(4) == 0);

            CHECK(dom.ImmediateDominator(3) == 2);
            CHECK(dom.ImmediateDominator(4) == 3);
            CHECK(dom.DominatorDepth(4) == 4);
            CHECK(dom.IsDominator(2, 3));
            CHECK(dom.IsDominator(1, 3));
            CHECK(!dom.IsDominator(3, 1));
        }

        // 3) ecall 之后的块不可达：没有 idom、深度 0、不支配任何块。
        {
            const UInt32 words[4] = {
                Rv::Encoder::Addi(5, 0, 1),
                Rv::Encoder::Ecall(),
                Rv::Encoder::Addi(6, 0, 2),
                Rv::Encoder::Ecall(),
            };
            Rv::Rv32ControlFlow<8, 8> cfg;
            CHECK(cfg.Build(words, 4, 0x1000u) == Rv::Rv32CfgError::None);
            CHECK(cfg.BlockCount() == 2);

            Rv::Rv32Dominance<8> dom;
            CHECK(dom.Build(cfg.Blocks(), cfg.BlockCount(), 0) ==
                  Rv::Rv32DominanceError::None);
            CHECK(dom.ReachableCount() == 1);
            CHECK(dom.ImmediateDominator(1) == Rv::Rv32InvalidBlock);
            CHECK(dom.DominatorDepth(1) == 0);
            CHECK(!dom.IsReachable(1));
            CHECK(!dom.IsDominator(0, 1));
            CHECK(!dom.IsDominator(1, 1));
            CHECK(dom.LoopCount() == 0);
        }

        // 4) 自环单块：一条回边、循环体只有自己。
        {
            const UInt32 words[1] = {Rv::Encoder::Beq(0, 0, 0)};
            Rv::Rv32ControlFlow<4, 4> cfg;
            CHECK(cfg.Build(words, 1, 0x1000u) == Rv::Rv32CfgError::None);

            Rv::Rv32Dominance<4, 4> dom;
            CHECK(dom.Build(cfg.Blocks(), cfg.BlockCount(), 0) ==
                  Rv::Rv32DominanceError::None);
            CHECK(dom.BackEdgeCount() == 1);
            CHECK(dom.LoopCount() == 1);
            CHECK(dom.LoopHeader(0) == 0);
            CHECK(dom.LoopSize(0) == 1);
            CHECK(dom.LoopDepth(0) == 1);
            CHECK(dom.ImmediateDominator(0) == Rv::Rv32InvalidBlock);
            CHECK(dom.DominatorDepth(0) == 0);
            CHECK(dom.IsDominator(0, 0));
        }
    }

    /// <summary>手工覆盖错误路径与容量边界。</summary>
    void TestDominanceEdges()
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;

        CHECK_SECTION("Emulation / Rv32Dominance edges");

        Rv::Rv32CfgBlock blocks[4] = {};
        // 菱形：0 -> {1,2}，1 -> 3，2 -> 3。
        blocks[0].EdgeCount = 2;
        blocks[0].Edges[0].TargetBlock = 1;
        blocks[0].Edges[1].TargetBlock = 2;
        blocks[1].EdgeCount = 1;
        blocks[1].Edges[0].TargetBlock = 3;
        blocks[2].EdgeCount = 1;
        blocks[2].Edges[0].TargetBlock = 3;

        {
            Rv::Rv32Dominance<4, 8> dom;
            CHECK(dom.Build(nullptr, 4, 0) == Rv::Rv32DominanceError::InvalidArgument);
            CHECK(dom.Build(blocks, 0, 0) == Rv::Rv32DominanceError::InvalidArgument);
            CHECK(dom.Build(blocks, 4, 4) == Rv::Rv32DominanceError::InvalidArgument);
            CHECK(dom.BlockCount() == 0);
            CHECK(dom.ReachableCount() == 0);
            CHECK(dom.LoopCount() == 0);

            CHECK(dom.Build(blocks, 4, 0) == Rv::Rv32DominanceError::None);
            CHECK(dom.ReachableCount() == 4);
            CHECK(dom.ImmediateDominator(1) == 0);
            CHECK(dom.ImmediateDominator(2) == 0);
            CHECK(dom.ImmediateDominator(3) == 0);
            CHECK(dom.DominatorDepth(3) == 1);
            CHECK(dom.DominatorTreeChildCount(0) == 3);
            CHECK(dom.LoopCount() == 0);
            CHECK(dom.BackEdgeCount() == 0);

            // 前半部分为 4 项、后补一条边会使前驱表超过 4 项。
            Rv::Rv32CfgBlock tight[4] = {};
            tight[0].EdgeCount = 2;
            tight[0].Edges[0].TargetBlock = 1;
            tight[0].Edges[1].TargetBlock = 2;
            tight[1].EdgeCount = 2;
            tight[1].Edges[0].TargetBlock = 2;
            tight[1].Edges[1].TargetBlock = 3;
            tight[2].EdgeCount = 1;
            tight[2].Edges[0].TargetBlock = 3;
            Rv::Rv32Dominance<4, 4> tightDom;
            CHECK(tightDom.Build(tight, 4, 0) ==
                  Rv::Rv32DominanceError::TooManyPredecessors);
            CHECK(tightDom.BlockCount() == 0);
            CHECK(tightDom.BackEdgeCount() == 0);
        }

        // 容量不足：3 块图放进 2 块容量。
        {
            Rv::Rv32CfgBlock three[3] = {};
            three[0].EdgeCount = 1;
            three[0].Edges[0].TargetBlock = 1;
            three[1].EdgeCount = 1;
            three[1].Edges[0].TargetBlock = 2;
            Rv::Rv32Dominance<2, 4> tiny;
            CHECK(tiny.Build(three, 3, 0) == Rv::Rv32DominanceError::TooManyBlocks);
            CHECK(tiny.BlockCount() == 0);
        }

        // 越界/无效目标边被忽略：自环 + 无效边。
        {
            Rv::Rv32CfgBlock self[1] = {};
            self[0].EdgeCount = 2;
            self[0].Edges[0].TargetBlock = 0;
            self[0].Edges[1].TargetBlock = Rv::Rv32InvalidBlock;
            Rv::Rv32Dominance<4, 4> dom;
            CHECK(dom.Build(self, 1, 0) == Rv::Rv32DominanceError::None);
            CHECK(dom.BackEdgeCount() == 1);
            CHECK(dom.LoopCount() == 1);
            CHECK(dom.LoopSize(0) == 1);
        }

        // 重复构建必须完全重置。
        {
            Rv::Rv32Dominance<8, 16> dom;
            CHECK(dom.Build(blocks, 4, 0) == Rv::Rv32DominanceError::None);
            CHECK(dom.LoopCount() == 0);
            CHECK(dom.ReachableCount() == 4);

            Rv::Rv32CfgBlock second[2] = {};
            second[0].EdgeCount = 1;
            second[0].Edges[0].TargetBlock = 0;
            CHECK(dom.Build(second, 2, 0) == Rv::Rv32DominanceError::None);
            CHECK(dom.BlockCount() == 2);
            CHECK(dom.ReachableCount() == 1);
            CHECK(dom.LoopCount() == 1);
            CHECK(dom.LoopSize(0) == 1);
            CHECK(dom.ImmediateDominator(1) == Rv::Rv32InvalidBlock);
        }
    }

    /// <summary>第 157 轮入口。</summary>
    void TestRound157()
    {
        CHECK_SECTION("Emulation / Rv32Dominance vectors");
        for (const ::ASL::Test::Rv32DomCase& c : ::ASL::Test::Rv32DomCases)
        {
            ReplayDomProfile(c);
        }
        TestDominanceRealPrograms();
        TestDominanceEdges();
    }
}  // namespace
