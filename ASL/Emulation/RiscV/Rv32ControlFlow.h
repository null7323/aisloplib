#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32ControlFlow.h
//  RV32IM 静态控制流图（基本块 / 后继 / 可达性 / 回边）
//
//  定位
//  --------------------------------------------------------------------------
//  这是一层**只读**的静态分析：输入一段已经在内存中的机器码（字数组 +
//  基址），输出基本块划分、块间边、从入口可达的块集合与回边（循环）信息。
//  它不执行指令，也不修改输入；目录里真正的执行器是 `Rv32Cpu`。
//
//  与邻近模块的分工
//  --------------------------------------------------------------------------
//  * `Rv32Disassembler` 负责单条指令的字段/合法性判定，本文件复用它来
//    识别分支、跳转与陷阱指令；
//  * `Rv32PeepholeOptimizer` 在指令序列上做局部改写，不关心跨块控制流；
//  * `Rv32Debugger` 是运行时的断点/单步层，不做静态图分析；
//  * 本文件补的是"在优化/反编译之前必须先知道代码长什么样"这一层。
//
//  算法与复杂度
//  --------------------------------------------------------------------------
//  1) 一趟扫描标记 leader：入口、每个分支/跳转的目标、每个控制转移
//     指令的下一条；
//  2) 一趟按 leader 切块，并填 `blockOfWord` 映射（字下标 -> 块下标 O(1)）；
//  3) 一趟为每个块生成至多两条边（分支目标 + 顺序后继，或跳转/间接/外部）；
//  4) 一趟迭代式 DFS 求可达性、反向后序与回边。
//  全部是线性时间；没有堆分配、没有异常、没有哈希表。块与映射都放在
//  对象内部的固定数组里，对象可按值放在栈上。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 分支/跳转目标不是 4 的倍数、或落在镜像之外时，记为**外部边**
//    （`External`），不创建块；其地址按 32 位回绕计算，与 CPU 的 PC 一致；
//  * `jalr` 的目标依赖寄存器，静态不可知，记为**间接边**（`Indirect`），
//    地址为 0；
//  * `ecall` / `ebreak` 是块终结符，没有顺序后继；
//  * 未定义编码（`Disassemble` 判为 Illegal）按**普通指令**处理，保留顺序
//    后继 —— 这样夹在代码里的数据字不会把块切碎；执行期它会触发陷阱，
//    但静态分析更希望看到完整的分块；
//  * 回边 = DFS 中指向"当前递归栈上"块的后继边；回边目标标记为循环头。
//    这是**循环存在性**的判定，不是自然循环的完整划分。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32Disassembler.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>无效块下标（未解析/不存在）。</summary>
    inline constexpr UInt32 Rv32InvalidBlock = 0xFFFFFFFFu;

    /// <summary>块间边的种类。</summary>
    enum class Rv32CfgEdgeKind : UInt8
    {
        /// <summary>顺序落到下一块。</summary>
        Fallthrough = 0,
        /// <summary>条件分支命中的目标块。</summary>
        Branch = 1,
        /// <summary>无条件跳转的目标块。</summary>
        Jump = 2,
        /// <summary>寄存器间接跳转，目标静态不可知。</summary>
        Indirect = 3,
        /// <summary>目标落在镜像之外（或未对齐），不创建块。</summary>
        External = 4
    };

    /// <summary>控制流图构建错误码（数值稳定，与向量表共用）。</summary>
    enum class Rv32CfgError : UInt8
    {
        /// <summary>构建成功。</summary>
        None = 0,
        /// <summary>空指针或零长度镜像。</summary>
        InvalidArgument = 1,
        /// <summary>镜像字数超过模板参数指定的容量。</summary>
        TooManyWords = 2,
        /// <summary>基本块数超过模板参数指定的容量。</summary>
        TooManyBlocks = 3
    };

    /// <summary>取控制流图错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32CfgErrorName(Rv32CfgError error) noexcept
    {
        switch (error)
        {
        case Rv32CfgError::None: return "None";
        case Rv32CfgError::InvalidArgument: return "InvalidArgument";
        case Rv32CfgError::TooManyWords: return "TooManyWords";
        case Rv32CfgError::TooManyBlocks: return "TooManyBlocks";
        }
        return "Unknown";
    }

    /// <summary>取边种类的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="kind">边种类。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32CfgEdgeKindName(Rv32CfgEdgeKind kind) noexcept
    {
        switch (kind)
        {
        case Rv32CfgEdgeKind::Fallthrough: return "Fallthrough";
        case Rv32CfgEdgeKind::Branch: return "Branch";
        case Rv32CfgEdgeKind::Jump: return "Jump";
        case Rv32CfgEdgeKind::Indirect: return "Indirect";
        case Rv32CfgEdgeKind::External: return "External";
        }
        return "Unknown";
    }

    /// <summary>一条块间边。</summary>
    struct Rv32CfgEdge final
    {
        /// <summary>边种类。</summary>
        Rv32CfgEdgeKind Kind = Rv32CfgEdgeKind::Fallthrough;
        /// <summary>目标块下标；外部/间接边为 `Rv32InvalidBlock`。</summary>
        UInt32 TargetBlock = Rv32InvalidBlock;
        /// <summary>目标字节地址（32 位回绕）；间接边为 0。</summary>
        UInt32 TargetAddress = 0;
    };

    /// <summary>一个基本块。</summary>
    struct Rv32CfgBlock final
    {
        /// <summary>块首字在镜像中的下标。</summary>
        UInt32 StartWord = 0;
        /// <summary>块内字数（至少 1）。</summary>
        UInt32 WordCount = 0;
        /// <summary>有效边数（0..2）。</summary>
        UInt32 EdgeCount = 0;
        /// <summary>边数组：条件分支先放目标边，再放顺序边。</summary>
        Rv32CfgEdge Edges[2] = {};
        /// <summary>是否从入口可达。</summary>
        bool Reachable = false;
        /// <summary>是否是某条回边的目标（循环头）。</summary>
        bool LoopHeader = false;
        /// <summary>在可达块反向后序中的名次（0 起）；不可达为 `Rv32InvalidBlock`。</summary>
        UInt32 RpoRank = Rv32InvalidBlock;
    };

    /// <summary>RV32IM 静态控制流图构建器。</summary>
    /// <typeparam name="WordCapacity">镜像字数上限。</typeparam>
    /// <typeparam name="BlockCapacity">基本块数上限（默认与字数相同）。</typeparam>
    template <SizeType WordCapacity, UInt32 BlockCapacity = static_cast<UInt32>(WordCapacity)>
    class Rv32ControlFlow final
    {
        static_assert(WordCapacity > 0, "镜像容量必须为正");
        static_assert(BlockCapacity > 0, "块容量必须为正");

    public:
        /// <summary>默认构造：空图。</summary>
        Rv32ControlFlow() noexcept = default;

        /// <summary>构建控制流图；重复调用会完全重置上一次的结果。</summary>
        /// <param name="words">指令字数组。</param>
        /// <param name="wordCount">指令字个数。</param>
        /// <param name="baseAddress">第一个字的字节地址。</param>
        /// <returns>`None` 表示成功。</returns>
        [[nodiscard]] Rv32CfgError Build(const UInt32* words, SizeType wordCount, UInt32 baseAddress) noexcept
        {
            Reset();
            if (words == nullptr || wordCount == 0)
            {
                error_ = Rv32CfgError::InvalidArgument;
                return error_;
            }
            if (wordCount > WordCapacity)
            {
                error_ = Rv32CfgError::TooManyWords;
                return error_;
            }
            words_ = words;
            wordCount_ = wordCount;
            baseAddress_ = baseAddress;

            // ---- 1. 标记 leader -------------------------------------------
            leader_[0] = true;
            for (SizeType i = 0; i < wordCount_; ++i)
            {
                Rv32DecodedInstruction decoded;
                (void)Disassemble(words_[i], decoded);
                const UInt32 index = static_cast<UInt32>(i);
                switch (decoded.Op)
                {
                case Rv32Opcode::Jal:
                case Rv32Opcode::Beq:
                case Rv32Opcode::Bne:
                case Rv32Opcode::Blt:
                case Rv32Opcode::Bge:
                case Rv32Opcode::Bltu:
                case Rv32Opcode::Bgeu:
                {
                    MarkNextLeader(i);
                    UInt32 target = 0;
                    if (TargetWord(index, decoded.Immediate, target))
                    {
                        leader_[target] = true;
                    }
                    break;
                }
                case Rv32Opcode::Jalr:
                case Rv32Opcode::Ecall:
                case Rv32Opcode::Ebreak:
                    MarkNextLeader(i);
                    break;
                default:
                    break;
                }
            }

            // ---- 2. 按 leader 切块 ----------------------------------------
            UInt32 blockCount = 0;
            for (SizeType i = 0; i < wordCount_; ++i)
            {
                if (leader_[i])
                {
                    if (blockCount >= BlockCapacity)
                    {
                        error_ = Rv32CfgError::TooManyBlocks;
                        return error_;
                    }
                    blocks_[blockCount].StartWord = static_cast<UInt32>(i);
                    ++blockCount;
                }
                blockOfWord_[i] = blockCount - 1;
            }
            blockCount_ = blockCount;
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                const UInt32 start = blocks_[b].StartWord;
                const UInt32 end = (b + 1 < blockCount_) ? blocks_[b + 1].StartWord
                                                         : static_cast<UInt32>(wordCount_);
                blocks_[b].WordCount = end - start;
            }

            // ---- 3. 生成后继边 --------------------------------------------
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                BuildEdges(b);
            }

            // ---- 4. 可达性 / 反向后序 / 回边 ------------------------------
            DepthFirstSearch();
            return error_;
        }

        /// <summary>最近一次构建的错误码。</summary>
        [[nodiscard]] Rv32CfgError Error() const noexcept { return error_; }

        /// <summary>镜像字数（失败时为 0）。</summary>
        [[nodiscard]] SizeType WordCount() const noexcept { return wordCount_; }

        /// <summary>基本块数（失败时为 0）。</summary>
        [[nodiscard]] UInt32 BlockCount() const noexcept { return blockCount_; }

        /// <summary>从入口可达的块数。</summary>
        [[nodiscard]] UInt32 ReachableCount() const noexcept { return reachableCount_; }

        /// <summary>DFS 中发现的回边数量（循环存在性的下界指标）。</summary>
        [[nodiscard]] UInt32 BackEdgeCount() const noexcept { return backEdgeCount_; }

        /// <summary>取一个基本块。</summary>
        /// <param name="index">块下标；调用方保证小于 `BlockCount()`。</param>
        /// <returns>块引用；越界时为内部数组的尾部哨兵（不会崩溃，但内容无意义）。</returns>
        [[nodiscard]] const Rv32CfgBlock& Block(UInt32 index) const noexcept
        {
            return blocks_[index < BlockCapacity ? index : BlockCapacity - 1];
        }

        /// <summary>块数组基址（只读）。</summary>
        /// <returns>内部数组指针；有效范围是 `[0, BlockCount())`。</returns>
        [[nodiscard]] const Rv32CfgBlock* Blocks() const noexcept { return blocks_; }

        /// <summary>把字下标映射到所属块下标。</summary>
        /// <param name="wordIndex">镜像内的字下标。</param>
        /// <returns>块下标；越界为 `Rv32InvalidBlock`。</returns>
        [[nodiscard]] UInt32 FindBlock(UInt32 wordIndex) const noexcept
        {
            if (wordIndex >= wordCount_)
            {
                return Rv32InvalidBlock;
            }
            return blockOfWord_[wordIndex];
        }

    private:
        /// <summary>清空全部状态。</summary>
        void Reset() noexcept
        {
            for (SizeType i = 0; i < WordCapacity; ++i)
            {
                leader_[i] = false;
                blockOfWord_[i] = Rv32InvalidBlock;
            }
            for (UInt32 b = 0; b < BlockCapacity; ++b)
            {
                blocks_[b] = Rv32CfgBlock{};
                visit_[b] = 0;
                nextEdge_[b] = 0;
                dfsStack_[b] = 0;
                postOrder_[b] = 0;
            }
            words_ = nullptr;
            wordCount_ = 0;
            baseAddress_ = 0;
            blockCount_ = 0;
            reachableCount_ = 0;
            backEdgeCount_ = 0;
            error_ = Rv32CfgError::None;
        }

        /// <summary>把 `i + 1` 标为 leader（若存在）。</summary>
        void MarkNextLeader(SizeType i) noexcept
        {
            if (i + 1 < wordCount_)
            {
                leader_[i + 1] = true;
            }
        }

        /// <summary>计算 B/J 型目标字下标；未对齐或越界返回 false。</summary>
        [[nodiscard]] bool TargetWord(UInt32 fromWord, UInt32 immediate, UInt32& target) const noexcept
        {
            const Int32 delta = static_cast<Int32>(immediate);
            if ((delta & 3) != 0)
            {
                return false;
            }
            const Int64 targetIndex = static_cast<Int64>(fromWord) + static_cast<Int64>(delta / 4);
            if (targetIndex < 0 || targetIndex >= static_cast<Int64>(wordCount_))
            {
                return false;
            }
            target = static_cast<UInt32>(targetIndex);
            return true;
        }

        /// <summary>字下标对应的 32 位字节地址（回绕）。</summary>
        [[nodiscard]] UInt32 WordAddress(UInt32 wordIndex) const noexcept
        {
            return static_cast<UInt32>(static_cast<UInt64>(baseAddress_) +
                                       static_cast<UInt64>(wordIndex) * 4ull);
        }

        /// <summary>外部目标地址 = 源字地址 + 有符号偏移（32 位回绕）。</summary>
        [[nodiscard]] UInt32 ExternalAddress(UInt32 fromWord, UInt32 immediate) const noexcept
        {
            return WordAddress(fromWord) + static_cast<UInt32>(static_cast<Int32>(immediate));
        }

        /// <summary>追加一条边（每块至多两条）。</summary>
        static void AddEdge(Rv32CfgBlock& block, Rv32CfgEdgeKind kind, UInt32 targetBlock,
                            UInt32 targetAddress) noexcept
        {
            if (block.EdgeCount >= 2)
            {
                return;
            }
            Rv32CfgEdge& edge = block.Edges[block.EdgeCount];
            edge.Kind = kind;
            edge.TargetBlock = targetBlock;
            edge.TargetAddress = targetAddress;
            ++block.EdgeCount;
        }

        /// <summary>根据块尾指令生成后继边。</summary>
        void BuildEdges(UInt32 blockIndex) noexcept
        {
            Rv32CfgBlock& block = blocks_[blockIndex];
            const UInt32 lastWord = block.StartWord + block.WordCount - 1;
            const UInt32 nextWord = lastWord + 1;
            const bool hasFallthrough = nextWord < wordCount_;

            Rv32DecodedInstruction decoded;
            (void)Disassemble(words_[lastWord], decoded);

            switch (decoded.Op)
            {
            case Rv32Opcode::Jal:
            {
                UInt32 target = 0;
                if (TargetWord(lastWord, decoded.Immediate, target))
                {
                    AddEdge(block, Rv32CfgEdgeKind::Jump, blockOfWord_[target], WordAddress(target));
                }
                else
                {
                    AddEdge(block, Rv32CfgEdgeKind::External, Rv32InvalidBlock,
                            ExternalAddress(lastWord, decoded.Immediate));
                }
                break;
            }
            case Rv32Opcode::Jalr:
                AddEdge(block, Rv32CfgEdgeKind::Indirect, Rv32InvalidBlock, 0);
                break;
            case Rv32Opcode::Beq:
            case Rv32Opcode::Bne:
            case Rv32Opcode::Blt:
            case Rv32Opcode::Bge:
            case Rv32Opcode::Bltu:
            case Rv32Opcode::Bgeu:
            {
                UInt32 target = 0;
                if (TargetWord(lastWord, decoded.Immediate, target))
                {
                    AddEdge(block, Rv32CfgEdgeKind::Branch, blockOfWord_[target], WordAddress(target));
                }
                else
                {
                    AddEdge(block, Rv32CfgEdgeKind::External, Rv32InvalidBlock,
                            ExternalAddress(lastWord, decoded.Immediate));
                }
                if (hasFallthrough)
                {
                    AddEdge(block, Rv32CfgEdgeKind::Fallthrough, blockOfWord_[nextWord],
                            WordAddress(nextWord));
                }
                break;
            }
            case Rv32Opcode::Ecall:
            case Rv32Opcode::Ebreak:
                break;
            default:
                if (hasFallthrough)
                {
                    AddEdge(block, Rv32CfgEdgeKind::Fallthrough, blockOfWord_[nextWord],
                            WordAddress(nextWord));
                }
                break;
            }
        }

        /// <summary>迭代式 DFS：可达性、反向后序名次、回边与循环头。</summary>
        void DepthFirstSearch() noexcept
        {
            reachableCount_ = 0;
            backEdgeCount_ = 0;
            UInt32 postCount = 0;

            if (blockCount_ == 0)
            {
                return;
            }

            UInt32 stackSize = 0;
            visit_[0] = 1;
            nextEdge_[0] = 0;
            dfsStack_[stackSize] = 0;
            ++stackSize;

            while (stackSize != 0)
            {
                const UInt32 block = dfsStack_[stackSize - 1];
                const Rv32CfgBlock& current = blocks_[block];
                if (nextEdge_[block] < current.EdgeCount)
                {
                    const Rv32CfgEdge& edge = current.Edges[nextEdge_[block]];
                    ++nextEdge_[block];
                    const UInt32 target = edge.TargetBlock;
                    if (target == Rv32InvalidBlock)
                    {
                        continue;
                    }
                    if (visit_[target] == 0)
                    {
                        visit_[target] = 1;
                        nextEdge_[target] = 0;
                        dfsStack_[stackSize] = target;
                        ++stackSize;
                    }
                    else if (visit_[target] == 1)
                    {
                        ++backEdgeCount_;
                        blocks_[target].LoopHeader = true;
                    }
                }
                else
                {
                    blocks_[block].Reachable = true;
                    postOrder_[postCount] = block;
                    ++postCount;
                    visit_[block] = 2;
                    --stackSize;
                }
            }

            reachableCount_ = postCount;
            for (UInt32 rank = 0; rank < postCount; ++rank)
            {
                blocks_[postOrder_[rank]].RpoRank = postCount - 1 - rank;
            }
        }

        /// <summary>输入镜像。</summary>
        const UInt32* words_ = nullptr;
        /// <summary>镜像字数。</summary>
        SizeType wordCount_ = 0;
        /// <summary>镜像基址。</summary>
        UInt32 baseAddress_ = 0;
        /// <summary>块数。</summary>
        UInt32 blockCount_ = 0;
        /// <summary>可达块数。</summary>
        UInt32 reachableCount_ = 0;
        /// <summary>回边数。</summary>
        UInt32 backEdgeCount_ = 0;
        /// <summary>最近错误。</summary>
        Rv32CfgError error_ = Rv32CfgError::None;
        /// <summary>逐字 leader 标记。</summary>
        bool leader_[WordCapacity] = {};
        /// <summary>逐字所属块。</summary>
        UInt32 blockOfWord_[WordCapacity] = {};
        /// <summary>块数组。</summary>
        Rv32CfgBlock blocks_[BlockCapacity] = {};
        /// <summary>DFS 访问状态：0 未访问、1 在栈上、2 已完成。</summary>
        UInt8 visit_[BlockCapacity] = {};
        /// <summary>每个块的下一待探索边序号。</summary>
        UInt8 nextEdge_[BlockCapacity] = {};
        /// <summary>DFS 显式栈。</summary>
        UInt32 dfsStack_[BlockCapacity] = {};
        /// <summary>完成顺序（后序）。</summary>
        UInt32 postOrder_[BlockCapacity] = {};
    };
}  // namespace ASL::Emulation::RiscV
