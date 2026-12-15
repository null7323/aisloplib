// ============================================================================
//  第 156 轮：RV32IM 静态控制流图（Emulation 命名空间）
//  独立 oracle：tools/round156_oracle.py 内从零实现的 Python CFG 模型，
//  另有一套"集合 leader + bisect + 递归 DFS"的参考实现逐块逐边互查；
//  可执行用例还用第 147 轮解释器记录真实轨迹，验证访问块可达、转移有边。
//  本测试回放向量，逐块比对起止/边/可达性/循环头/反向后序，并手工覆盖
//  容量上限、空指针、重复构建重置与 32 位地址回绕。
// ============================================================================

namespace
{
    /// <summary>回放一个控制流图向量用例。</summary>
    template <::ASL::SizeType WC, ::ASL::UInt32 BC>
    void ReplayCfgCase(const ::ASL::Test::Rv32CfgCase& c)
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;

        Rv::Rv32ControlFlow<WC, BC> cfg;
        const UInt32* words = c.WordCount != 0 ? c.Words : nullptr;
        const Rv::Rv32CfgError error = cfg.Build(words, static_cast<SizeType>(c.WordCount), c.BaseAddress);

        if (static_cast<int>(error) != c.ExpectedError)
        {
            std::printf("  [CFG-ERROR] %s: got %s want %d\n",
                        c.Name, Rv::Rv32CfgErrorName(error), c.ExpectedError);
        }
        CHECK(static_cast<int>(error) == c.ExpectedError);
        if (error != Rv::Rv32CfgError::None)
        {
            CHECK(cfg.BlockCount() == 0);
            return;
        }

        CHECK(cfg.WordCount() == static_cast<SizeType>(c.WordCount));
        CHECK(cfg.BlockCount() == static_cast<UInt32>(c.BlockCount));
        CHECK(cfg.ReachableCount() == static_cast<UInt32>(c.ReachableCount));
        CHECK(cfg.BackEdgeCount() == static_cast<UInt32>(c.BackEdgeCount));

        for (int b = 0; b < c.BlockCount; ++b)
        {
            const ::ASL::Test::Rv32CfgBlockDesc& desc = c.Blocks[b];
            const Rv::Rv32CfgBlock& block = cfg.Block(static_cast<UInt32>(b));

            bool blockMatch = block.StartWord == desc.StartWord &&
                              block.WordCount == desc.WordCount &&
                              block.EdgeCount == desc.EdgeCount &&
                              block.Reachable == (desc.Reachable != 0) &&
                              block.LoopHeader == (desc.LoopHeader != 0) &&
                              block.RpoRank == desc.RpoRank;
            if (!blockMatch)
            {
                std::printf("  [CFG-BLOCK] %s: block %d mismatch\n", c.Name, b);
            }
            CHECK(blockMatch);

            for (UInt32 e = 0; e < block.EdgeCount && e < 2; ++e)
            {
                const ::ASL::Test::Rv32CfgEdgeDesc& edgeDesc = desc.Edges[e];
                const Rv::Rv32CfgEdge& edge = block.Edges[e];
                bool edgeMatch = static_cast<UInt32>(edge.Kind) == edgeDesc.Kind &&
                                 edge.TargetBlock == edgeDesc.TargetBlock &&
                                 edge.TargetAddress == edgeDesc.TargetAddress;
                if (!edgeMatch)
                {
                    std::printf("  [CFG-EDGE] %s: block %d edge %u mismatch\n",
                                c.Name, b, static_cast<unsigned>(e));
                }
                CHECK(edgeMatch);
            }

            // 块内每个字都必须映射回本块。
            for (UInt32 w = 0; w < block.WordCount; ++w)
            {
                CHECK(cfg.FindBlock(block.StartWord + w) == static_cast<UInt32>(b));
            }
        }

        CHECK(cfg.FindBlock(static_cast<UInt32>(c.WordCount)) == Rv::Rv32InvalidBlock);
        CHECK(cfg.FindBlock(0xFFFFFFFFu) == Rv::Rv32InvalidBlock);
    }

    /// <summary>按 Profile 分发到对应容量实例。</summary>
    void ReplayCfgProfile(const ::ASL::Test::Rv32CfgCase& c)
    {
        switch (c.Profile)
        {
        case 0: ReplayCfgCase<64, 64>(c); break;
        case 1: ReplayCfgCase<16, 4>(c); break;
        case 2: ReplayCfgCase<8, 8>(c); break;
        default:
            CHECK(false);
            break;
        }
    }

    /// <summary>控制流图手工边界与重置语义。</summary>
    void TestCfgEdges()
    {
        using namespace ::ASL;
        namespace Rv = ::ASL::Emulation::RiscV;

        CHECK_SECTION("Emulation / Rv32ControlFlow edges");

        // 1) 空指针 / 零长度 / 容量上限。
        {
            Rv::Rv32ControlFlow<8, 8> cfg;
            UInt32 word = Rv::Encoder::Addi(5, 0, 1);
            CHECK(cfg.Build(nullptr, 1, 0x1000u) == Rv::Rv32CfgError::InvalidArgument);
            CHECK(cfg.Build(&word, 0, 0x1000u) == Rv::Rv32CfgError::InvalidArgument);
            CHECK(cfg.BlockCount() == 0);

            UInt32 words[9] = {};
            for (int i = 0; i < 9; ++i)
            {
                words[i] = Rv::Encoder::Addi(5, 5, 1);
            }
            CHECK(cfg.Build(words, 9, 0x1000u) == Rv::Rv32CfgError::TooManyWords);
            CHECK(cfg.BlockCount() == 0);
        }

        // 2) 块数超过容量。
        {
            Rv::Rv32ControlFlow<16, 2> cfg;
            const UInt32 words[3] = {Rv::Encoder::Ecall(), Rv::Encoder::Ecall(), Rv::Encoder::Ecall()};
            CHECK(cfg.Build(words, 3, 0x1000u) == Rv::Rv32CfgError::TooManyBlocks);
        }

        // 3) 重复构建必须完全重置。
        {
            Rv::Rv32ControlFlow<16, 16> cfg;
            const UInt32 first[4] = {
                Rv::Encoder::Addi(5, 0, 1),
                Rv::Encoder::Beq(5, 0, 8),
                Rv::Encoder::Addi(6, 0, 2),
                Rv::Encoder::Ecall(),
            };
            CHECK(cfg.Build(first, 4, 0x1000u) == Rv::Rv32CfgError::None);
            CHECK(cfg.BlockCount() == 3);
            CHECK(cfg.BackEdgeCount() == 0);

            const UInt32 second[2] = {Rv::Encoder::Addi(7, 0, 3), Rv::Encoder::Ecall()};
            CHECK(cfg.Build(second, 2, 0x2000u) == Rv::Rv32CfgError::None);
            CHECK(cfg.BlockCount() == 1);
            CHECK(cfg.ReachableCount() == 1);
            CHECK(cfg.Block(0).StartWord == 0);
            CHECK(cfg.Block(0).WordCount == 2);
            CHECK(cfg.Block(0).EdgeCount == 0);

            // 失败构建也要清空旧图。
            CHECK(cfg.Build(nullptr, 1, 0) == Rv::Rv32CfgError::InvalidArgument);
            CHECK(cfg.BlockCount() == 0);
            CHECK(cfg.WordCount() == 0);
        }

        // 4) 自环：单块、一条 Branch 边、一个回边与循环头。
        {
            Rv::Rv32ControlFlow<4, 4> cfg;
            const UInt32 words[1] = {Rv::Encoder::Beq(0, 0, 0)};
            CHECK(cfg.Build(words, 1, 0x1000u) == Rv::Rv32CfgError::None);
            CHECK(cfg.BlockCount() == 1);
            CHECK(cfg.ReachableCount() == 1);
            CHECK(cfg.BackEdgeCount() == 1);
            const Rv::Rv32CfgBlock& block = cfg.Block(0);
            CHECK(block.EdgeCount == 1);
            CHECK(block.Edges[0].Kind == Rv::Rv32CfgEdgeKind::Branch);
            CHECK(block.Edges[0].TargetBlock == 0);
            CHECK(block.Edges[0].TargetAddress == 0x1000u);
            CHECK(block.LoopHeader);
            CHECK(block.RpoRank == 0);
        }

        // 5) 基址回绕：外部目标地址按 32 位加法回绕。
        {
            Rv::Rv32ControlFlow<4, 4> cfg;
            const UInt32 words[2] = {Rv::Encoder::Beq(1, 2, 4094), Rv::Encoder::Ecall()};
            CHECK(cfg.Build(words, 2, 0xFFFFFFF0u) == Rv::Rv32CfgError::None);
            const Rv::Rv32CfgBlock& block = cfg.Block(0);
            CHECK(block.EdgeCount == 2);
            CHECK(block.Edges[0].Kind == Rv::Rv32CfgEdgeKind::External);
            CHECK(block.Edges[0].TargetBlock == Rv::Rv32InvalidBlock);
            CHECK(block.Edges[0].TargetAddress == 0x00000FEEu);
            CHECK(block.Edges[1].Kind == Rv::Rv32CfgEdgeKind::Fallthrough);
            CHECK(block.Edges[1].TargetBlock == 1);
        }

        // 6) 入口块的反向后序名次必须是 0（可达图）。
        {
            Rv::Rv32ControlFlow<8, 8> cfg;
            const UInt32 words[3] = {
                Rv::Encoder::Jal(0, 8),
                Rv::Encoder::Addi(5, 0, 1),
                Rv::Encoder::Ecall(),
            };
            CHECK(cfg.Build(words, 3, 0x1000u) == Rv::Rv32CfgError::None);
            CHECK(cfg.Block(0).RpoRank == 0);
            CHECK(cfg.Block(2).RpoRank == 1);
            CHECK(cfg.Block(1).RpoRank == Rv::Rv32InvalidBlock);
            CHECK(!cfg.Block(1).Reachable);
        }
    }

    /// <summary>第 156 轮入口。</summary>
    void TestRound156()
    {
        CHECK_SECTION("Emulation / Rv32ControlFlow vectors");
        for (const ::ASL::Test::Rv32CfgCase& c : ::ASL::Test::Rv32CfgCases)
        {
            ReplayCfgProfile(c);
        }
        TestCfgEdges();
    }
}  // namespace
