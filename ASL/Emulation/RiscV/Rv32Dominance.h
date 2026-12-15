#pragma once

// ============================================================================
//  ASL/Emulation/RiscV/Rv32Dominance.h
//  RV32IM 支配关系、支配树与自然循环（基于 Rv32ControlFlow 的静态结果）
//
//  定位
//  --------------------------------------------------------------------------
//  `Rv32ControlFlow` 回答"代码被切成了哪些块、块之间怎么跳"；本文件在此之上
//  回答"哪些块必然经过哪些块"（支配关系）以及"哪些块构成循环"（自然循环）。
//  这两者是 SSA 构造、循环优化、寄存器分配、死代码消除的公共前提。
//  本文件只读输入块数组，不执行指令、不分配内存、不抛异常。
//
//  与邻近模块的分工
//  --------------------------------------------------------------------------
//  * `Rv32ControlFlow` 提供块划分与后继边（`Rv32CfgBlock`）；
//  * 本文件**不使用**输入块自带的 `Reachable` / `LoopHeader` / `RpoRank`，
//    而是从入口重新做一遍可达性与反向后序 —— 这样调用方可以传入任何
//    手写或合成的块数组，结果只取决于边结构；
//  * `Rv32PeepholeOptimizer` 做局部指令改写，不涉及跨块支配信息。
//
//  算法
//  --------------------------------------------------------------------------
//  1) 从入口做迭代 DFS，得到可达块、反向后序（RPO）与名次；
//  2) 两趟扫描建立前驱表（CSR：`predOffset_` + `predList_`）；
//  3) Cooper–Harvey–Kennedy 迭代求直接支配者（idom）：
//        idom[入口] = 入口；
//        其余块按 RPO 顺序，newIdom = 已求得 idom 的前驱的交点，
//        交点沿 idom 链按 RPO 名次上溯，直到相遇；
//     重复整趟直到不再变化；
//  4) 按 RPO 顺序累加支配树深度，并统计每个块的孩子个数；
//  5) 对每条边 u -> v，若 v 支配 u 则它是回边；从 u 沿前驱反向收集
//     循环体（遇到 v 即停），按循环头合并。
//  全部是多项式时间、零堆分配；对象内部数组大小由模板参数决定。
//
//  语义约定
//  --------------------------------------------------------------------------
//  * 入口块固定视为可达；不可达块没有 idom、深度为 0、不支配任何块；
//  * 入口块自身没有直接支配者（对外返回 `Rv32InvalidBlock`）；
//  * "v 支配 u" 包含 u == v（因此自环 u -> u 是一条回边、循环体为 {u}）；
//  * 目标下标越界或为 `Rv32InvalidBlock` 的边一律忽略，与外部边语义一致；
//  * 循环按"循环头"去重：多个块回跳到同一个头时合并成一个自然循环；
//  * 回边数按"v 支配 u 的边"计数，与 `Rv32ControlFlow::BackEdgeCount`
//    （DFS 栈上回边）在不可归约图上可能不同，两者定位不同。
// ============================================================================

#include "../../Core/Types.h"
#include "Rv32ControlFlow.h"

namespace ASL::Emulation::RiscV
{
    /// <summary>支配分析的错误码（数值稳定，与向量表共用）。</summary>
    enum class Rv32DominanceError : UInt8
    {
        /// <summary>构建成功。</summary>
        None = 0,
        /// <summary>空指针、零块数，或入口下标越界。</summary>
        InvalidArgument = 1,
        /// <summary>块数超过模板参数指定的容量。</summary>
        TooManyBlocks = 2,
        /// <summary>前驱总数超过模板参数指定的容量。</summary>
        TooManyPredecessors = 3
    };

    /// <summary>取支配分析错误码的稳定名称（用于日志与测试断言）。</summary>
    /// <param name="error">错误码。</param>
    /// <returns>静态字符串。</returns>
    [[nodiscard]] inline const char* Rv32DominanceErrorName(Rv32DominanceError error) noexcept
    {
        switch (error)
        {
        case Rv32DominanceError::None: return "None";
        case Rv32DominanceError::InvalidArgument: return "InvalidArgument";
        case Rv32DominanceError::TooManyBlocks: return "TooManyBlocks";
        case Rv32DominanceError::TooManyPredecessors: return "TooManyPredecessors";
        }
        return "Unknown";
    }

    /// <summary>RV32IM 支配关系与自然循环分析器。</summary>
    /// <typeparam name="BlockCapacity">块数上限。</typeparam>
    /// <typeparam name="PredecessorCapacity">前驱表容量（每条可达边贡献一项）。</typeparam>
    template <UInt32 BlockCapacity = 64, UInt32 PredecessorCapacity = BlockCapacity * 2u>
    class Rv32Dominance final
    {
        static_assert(BlockCapacity > 0, "块容量必须为正");
        static_assert(PredecessorCapacity > 0, "前驱容量必须为正");

        /// <summary>每个循环成员位图占用的 64 位字数。</summary>
        static constexpr UInt32 LoopWordCount = (BlockCapacity + 63u) / 64u;

    public:
        /// <summary>默认构造：空分析。</summary>
        Rv32Dominance() noexcept = default;

        /// <summary>构建支配关系；重复调用会完全重置上一次的结果。</summary>
        /// <param name="blocks">基本块数组（通常来自 `Rv32ControlFlow::Blocks()`）。</param>
        /// <param name="blockCount">块数。</param>
        /// <param name="entryBlock">入口块下标。</param>
        /// <returns>`None` 表示成功。</returns>
        [[nodiscard]] Rv32DominanceError Build(const Rv32CfgBlock* blocks, UInt32 blockCount,
                                               UInt32 entryBlock = 0) noexcept
        {
            Reset();
            if (blocks == nullptr || blockCount == 0 || entryBlock >= blockCount)
            {
                error_ = Rv32DominanceError::InvalidArgument;
                return error_;
            }
            if (blockCount > BlockCapacity)
            {
                error_ = Rv32DominanceError::TooManyBlocks;
                return error_;
            }
            blocks_ = blocks;
            blockCount_ = blockCount;
            entry_ = entryBlock;

            ComputeReachability();
            if (BuildPredecessors() != Rv32DominanceError::None)
            {
                const Rv32DominanceError failure = Rv32DominanceError::TooManyPredecessors;
                Reset();
                error_ = failure;
                return error_;
            }
            ComputeDominators();
            ComputeDominatorTree();
            CollectNaturalLoops();
            return error_;
        }

        /// <summary>最近一次构建的错误码。</summary>
        [[nodiscard]] Rv32DominanceError Error() const noexcept { return error_; }

        /// <summary>块数（失败时为 0）。</summary>
        [[nodiscard]] UInt32 BlockCount() const noexcept { return blockCount_; }

        /// <summary>从入口可达的块数。</summary>
        [[nodiscard]] UInt32 ReachableCount() const noexcept { return reachableCount_; }

        /// <summary>入口块下标（失败时为 0）。</summary>
        [[nodiscard]] UInt32 EntryBlock() const noexcept { return entry_; }

        /// <summary>自然循环回边数量（v 支配 u 的边 u -> v）。</summary>
        [[nodiscard]] UInt32 BackEdgeCount() const noexcept { return backEdgeCount_; }

        /// <summary>自然循环数量（按循环头去重）。</summary>
        [[nodiscard]] UInt32 LoopCount() const noexcept { return loopCount_; }

        /// <summary>块是否从入口可达。</summary>
        /// <param name="block">块下标。</param>
        /// <returns>可达返回 true；越界返回 false。</returns>
        [[nodiscard]] bool IsReachable(UInt32 block) const noexcept
        {
            return block < blockCount_ && rpoRank_[block] != Rv32InvalidBlock;
        }

        /// <summary>取直接支配者。</summary>
        /// <param name="block">块下标。</param>
        /// <returns>idom 下标；入口、不可达块或越界均返回 `Rv32InvalidBlock`。</returns>
        [[nodiscard]] UInt32 ImmediateDominator(UInt32 block) const noexcept
        {
            if (!IsReachable(block) || block == entry_)
            {
                return Rv32InvalidBlock;
            }
            return idom_[block];
        }

        /// <summary>判断一个块是否支配另一个块（含相等）。</summary>
        /// <param name="dominator">候选支配者。</param>
        /// <param name="block">被判断的块。</param>
        /// <returns>支配或相等返回 true；任一不可达返回 false。</returns>
        [[nodiscard]] bool IsDominator(UInt32 dominator, UInt32 block) const noexcept
        {
            if (!IsReachable(dominator) || !IsReachable(block))
            {
                return false;
            }
            UInt32 cursor = block;
            for (;;)
            {
                if (cursor == dominator)
                {
                    return true;
                }
                if (cursor == entry_)
                {
                    return false;
                }
                cursor = idom_[cursor];
                if (cursor == Rv32InvalidBlock)
                {
                    return false;
                }
            }
        }

        /// <summary>严格支配者链长度（入口为 0）。</summary>
        /// <param name="block">块下标。</param>
        /// <returns>不可达或越界返回 0。</returns>
        [[nodiscard]] UInt32 DominatorDepth(UInt32 block) const noexcept
        {
            if (!IsReachable(block))
            {
                return 0;
            }
            return depth_[block];
        }

        /// <summary>支配树中一个块的父节点（即直接支配者）。</summary>
        /// <param name="block">块下标。</param>
        /// <returns>入口、不可达块或越界均返回 `Rv32InvalidBlock`。</returns>
        [[nodiscard]] UInt32 DominatorTreeParent(UInt32 block) const noexcept
        {
            return ImmediateDominator(block);
        }

        /// <summary>支配树中一个块的孩子数。</summary>
        /// <param name="block">块下标。</param>
        /// <returns>不可达或越界返回 0。</returns>
        [[nodiscard]] UInt32 DominatorTreeChildCount(UInt32 block) const noexcept
        {
            if (!IsReachable(block))
            {
                return 0;
            }
            return childOffset_[block + 1] - childOffset_[block];
        }

        /// <summary>按序号取支配树中的一个孩子。</summary>
        /// <param name="block">父块下标。</param>
        /// <param name="index">孩子序号，须小于 `DominatorTreeChildCount(block)`。</param>
        /// <returns>孩子块下标；越界返回 `Rv32InvalidBlock`。</returns>
        [[nodiscard]] UInt32 DominatorTreeChild(UInt32 block, UInt32 index) const noexcept
        {
            if (!IsReachable(block) || index >= DominatorTreeChildCount(block))
            {
                return Rv32InvalidBlock;
            }
            return childList_[childOffset_[block] + index];
        }

        /// <summary>第 `index` 个自然循环的循环头。</summary>
        /// <param name="index">循环下标，须小于 `LoopCount()`。</param>
        /// <returns>循环头块下标；越界返回 `Rv32InvalidBlock`。</returns>
        [[nodiscard]] UInt32 LoopHeader(UInt32 index) const noexcept
        {
            return index < loopCount_ ? loopHeader_[index] : Rv32InvalidBlock;
        }

        /// <summary>第 `index` 个自然循环的块数。</summary>
        /// <param name="index">循环下标。</param>
        /// <returns>成员个数；越界返回 0。</returns>
        [[nodiscard]] UInt32 LoopSize(UInt32 index) const noexcept
        {
            return index < loopCount_ ? loopSize_[index] : 0u;
        }

        /// <summary>一个块被多少个自然循环包含（循环嵌套深度）。</summary>
        /// <param name="block">块下标。</param>
        /// <returns>包含它的循环数；不可达或越界返回 0。</returns>
        [[nodiscard]] UInt32 LoopDepth(UInt32 block) const noexcept
        {
            if (!IsReachable(block))
            {
                return 0;
            }
            return loopDepth_[block];
        }

        /// <summary>判断某个循环是否包含某个块。</summary>
        /// <param name="loop">循环下标。</param>
        /// <param name="block">块下标。</param>
        /// <returns>包含返回 true；越界返回 false。</returns>
        [[nodiscard]] bool LoopContains(UInt32 loop, UInt32 block) const noexcept
        {
            if (loop >= loopCount_ || block >= blockCount_)
            {
                return false;
            }
            const UInt64 bit = static_cast<UInt64>(1) << (block & 63u);
            return (loopBits_[loop * LoopWordCount + (block >> 6)] & bit) != 0;
        }

    private:
        /// <summary>一个块的**有效**边数（结构体最多容纳 2 条）。</summary>
        [[nodiscard]] UInt32 EdgeCountOf(UInt32 block) const noexcept
        {
            const UInt32 count = blocks_[block].EdgeCount;
            return count < 2 ? count : 2;
        }

        /// <summary>清空全部状态。</summary>
        void Reset() noexcept
        {
            blocks_ = nullptr;
            blockCount_ = 0;
            entry_ = 0;
            reachableCount_ = 0;
            backEdgeCount_ = 0;
            loopCount_ = 0;
            error_ = Rv32DominanceError::None;
            for (UInt32 b = 0; b < BlockCapacity; ++b)
            {
                rpo_[b] = 0;
                rpoRank_[b] = Rv32InvalidBlock;
                visit_[b] = 0;
                nextEdge_[b] = 0;
                dfsStack_[b] = 0;
                postOrder_[b] = 0;
                idom_[b] = Rv32InvalidBlock;
                predOffset_[b] = 0;
                depth_[b] = 0;
                childOffset_[b] = 0;
                childList_[b] = 0;
                loopMark_[b] = 0;
                loopHeader_[b] = 0;
                loopSize_[b] = 0;
                loopDepth_[b] = 0;
                loopStack_[b] = 0;
            }
            predOffset_[BlockCapacity] = 0;
            childOffset_[BlockCapacity] = 0;
            for (UInt32 i = 0; i < BlockCapacity * LoopWordCount; ++i)
            {
                loopBits_[i] = 0;
            }
        }

        /// <summary>从入口做迭代 DFS，求可达性、反向后序与名次。</summary>
        void ComputeReachability() noexcept
        {
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                visit_[b] = 0;
                nextEdge_[b] = 0;
                rpoRank_[b] = Rv32InvalidBlock;
            }
            UInt32 postCount = 0;
            UInt32 stackSize = 0;
            visit_[entry_] = 1;
            dfsStack_[stackSize] = entry_;
            ++stackSize;
            while (stackSize != 0)
            {
                const UInt32 block = dfsStack_[stackSize - 1];
                if (nextEdge_[block] < EdgeCountOf(block))
                {
                    const UInt32 target = blocks_[block].Edges[nextEdge_[block]].TargetBlock;
                    ++nextEdge_[block];
                    if (target >= blockCount_ || visit_[target] != 0)
                    {
                        continue;
                    }
                    visit_[target] = 1;
                    nextEdge_[target] = 0;
                    dfsStack_[stackSize] = target;
                    ++stackSize;
                }
                else
                {
                    visit_[block] = 2;
                    postOrder_[postCount] = block;
                    ++postCount;
                    --stackSize;
                }
            }
            reachableCount_ = postCount;
            for (UInt32 rank = 0; rank < postCount; ++rank)
            {
                const UInt32 block = postOrder_[postCount - 1 - rank];
                rpo_[rank] = block;
                rpoRank_[block] = rank;
            }
        }

        /// <summary>建立可达块之间的前驱压缩表。</summary>
        /// <returns>`None` 或 `TooManyPredecessors`。</returns>
        Rv32DominanceError BuildPredecessors() noexcept
        {
            for (UInt32 b = 0; b <= blockCount_; ++b)
            {
                predOffset_[b] = 0;
            }
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                if (!IsReachable(b))
                {
                    continue;
                }
                const UInt32 edgeCount = EdgeCountOf(b);
                for (UInt32 e = 0; e < edgeCount; ++e)
                {
                    const UInt32 target = blocks_[b].Edges[e].TargetBlock;
                    if (target < blockCount_ && IsReachable(target))
                    {
                        ++predOffset_[target + 1];
                    }
                }
            }
            for (UInt32 b = 1; b <= blockCount_; ++b)
            {
                predOffset_[b] += predOffset_[b - 1];
            }
            if (predOffset_[blockCount_] > PredecessorCapacity)
            {
                return Rv32DominanceError::TooManyPredecessors;
            }
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                nextEdge_[b] = predOffset_[b];
            }
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                if (!IsReachable(b))
                {
                    continue;
                }
                const UInt32 edgeCount = EdgeCountOf(b);
                for (UInt32 e = 0; e < edgeCount; ++e)
                {
                    const UInt32 target = blocks_[b].Edges[e].TargetBlock;
                    if (target < blockCount_ && IsReachable(target))
                    {
                        predList_[nextEdge_[target]] = b;
                        ++nextEdge_[target];
                    }
                }
            }
            return Rv32DominanceError::None;
        }

        /// <summary>沿 idom 链按 RPO 名次求两个已定 idom 块的交点。</summary>
        [[nodiscard]] UInt32 Intersect(UInt32 left, UInt32 right) const noexcept
        {
            while (left != right)
            {
                while (rpoRank_[left] > rpoRank_[right])
                {
                    left = idom_[left];
                }
                while (rpoRank_[right] > rpoRank_[left])
                {
                    right = idom_[right];
                }
            }
            return left;
        }

        /// <summary>Cooper–Harvey–Kennedy 迭代求直接支配者。</summary>
        void ComputeDominators() noexcept
        {
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                idom_[b] = Rv32InvalidBlock;
            }
            idom_[entry_] = entry_;
            if (reachableCount_ <= 1)
            {
                return;
            }
            const UInt32 maxRounds = blockCount_ * blockCount_ + 2u;
            UInt32 rounds = 0;
            bool changed = true;
            while (changed && rounds < maxRounds)
            {
                changed = false;
                ++rounds;
                for (UInt32 rank = 1; rank < reachableCount_; ++rank)
                {
                    const UInt32 block = rpo_[rank];
                    UInt32 newIdom = Rv32InvalidBlock;
                    for (UInt32 k = predOffset_[block]; k < predOffset_[block + 1]; ++k)
                    {
                        const UInt32 predecessor = predList_[k];
                        if (idom_[predecessor] == Rv32InvalidBlock)
                        {
                            continue;
                        }
                        newIdom = (newIdom == Rv32InvalidBlock)
                                      ? predecessor
                                      : Intersect(predecessor, newIdom);
                    }
                    if (newIdom != Rv32InvalidBlock && idom_[block] != newIdom)
                    {
                        idom_[block] = newIdom;
                        changed = true;
                    }
                }
            }
        }

        /// <summary>统计支配树深度与每个块的孩子表。</summary>
        void ComputeDominatorTree() noexcept
        {
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                depth_[b] = 0;
                childOffset_[b] = 0;
            }
            childOffset_[blockCount_] = 0;

            // 先用 depth_ 暂存每个块的孩子数。
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                if (IsReachable(b) && b != entry_)
                {
                    ++depth_[idom_[b]];
                }
            }
            UInt32 total = 0;
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                childOffset_[b] = total;
                total += depth_[b];
            }
            childOffset_[blockCount_] = total;

            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                nextEdge_[b] = childOffset_[b];
            }
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                if (IsReachable(b) && b != entry_)
                {
                    childList_[nextEdge_[idom_[b]]] = b;
                    ++nextEdge_[idom_[b]];
                }
            }

            // RPO 保证 idom 名次更小，按名次升序一次算完深度。
            for (UInt32 rank = 0; rank < reachableCount_; ++rank)
            {
                const UInt32 block = rpo_[rank];
                depth_[block] = (block == entry_) ? 0u : depth_[idom_[block]] + 1u;
            }
        }

        /// <summary>收集自然循环（按循环头合并）。</summary>
        void CollectNaturalLoops() noexcept
        {
            backEdgeCount_ = 0;
            loopCount_ = 0;
            for (UInt32 b = 0; b < blockCount_; ++b)
            {
                loopDepth_[b] = 0;
            }
            for (UInt32 source = 0; source < blockCount_; ++source)
            {
                if (!IsReachable(source))
                {
                    continue;
                }
                const UInt32 edgeCount = EdgeCountOf(source);
                for (UInt32 e = 0; e < edgeCount; ++e)
                {
                    const UInt32 header = blocks_[source].Edges[e].TargetBlock;
                    if (header >= blockCount_ || !IsReachable(header))
                    {
                        continue;
                    }
                    if (!IsDominator(header, source))
                    {
                        continue;
                    }
                    ++backEdgeCount_;

                    UInt32 loop = Rv32InvalidBlock;
                    for (UInt32 l = 0; l < loopCount_; ++l)
                    {
                        if (loopHeader_[l] == header)
                        {
                            loop = l;
                            break;
                        }
                    }
                    if (loop == Rv32InvalidBlock)
                    {
                        if (loopCount_ >= BlockCapacity)
                        {
                            continue;
                        }
                        loop = loopCount_;
                        loopHeader_[loop] = header;
                        loopSize_[loop] = 0;
                        ++loopCount_;
                    }

                    // 从回边源反向走前驱，遇到循环头即停（头已标记不再展开）。
                    for (UInt32 b = 0; b < blockCount_; ++b)
                    {
                        loopMark_[b] = 0;
                    }
                    loopMark_[header] = 1;
                    UInt32 stackSize = 0;
                    if (source != header)
                    {
                        loopMark_[source] = 1;
                        loopStack_[stackSize] = source;
                        ++stackSize;
                    }
                    while (stackSize != 0)
                    {
                        const UInt32 block = loopStack_[--stackSize];
                        for (UInt32 k = predOffset_[block]; k < predOffset_[block + 1]; ++k)
                        {
                            const UInt32 predecessor = predList_[k];
                            if (loopMark_[predecessor] == 0)
                            {
                                loopMark_[predecessor] = 1;
                                loopStack_[stackSize] = predecessor;
                                ++stackSize;
                            }
                        }
                    }

                    const UInt32 wordBase = loop * LoopWordCount;
                    for (UInt32 b = 0; b < blockCount_; ++b)
                    {
                        if (loopMark_[b] == 0)
                        {
                            continue;
                        }
                        const UInt64 bit = static_cast<UInt64>(1) << (b & 63u);
                        UInt64& word = loopBits_[wordBase + (b >> 6)];
                        if ((word & bit) == 0)
                        {
                            word |= bit;
                            ++loopSize_[loop];
                            ++loopDepth_[b];
                        }
                    }
                }
            }
        }

        /// <summary>输入块数组。</summary>
        const Rv32CfgBlock* blocks_ = nullptr;
        /// <summary>块数。</summary>
        UInt32 blockCount_ = 0;
        /// <summary>入口块。</summary>
        UInt32 entry_ = 0;
        /// <summary>可达块数。</summary>
        UInt32 reachableCount_ = 0;
        /// <summary>自然循环回边数。</summary>
        UInt32 backEdgeCount_ = 0;
        /// <summary>自然循环数。</summary>
        UInt32 loopCount_ = 0;
        /// <summary>最近错误。</summary>
        Rv32DominanceError error_ = Rv32DominanceError::None;
        /// <summary>反向后序块列表。</summary>
        UInt32 rpo_[BlockCapacity] = {};
        /// <summary>块在反向后序中的名次（不可达为 `Rv32InvalidBlock`）。</summary>
        UInt32 rpoRank_[BlockCapacity] = {};
        /// <summary>DFS 访问状态：0 未访问、1 在栈上、2 已完成。</summary>
        UInt8 visit_[BlockCapacity] = {};
        /// <summary>DFS / 填表游标。</summary>
        UInt32 nextEdge_[BlockCapacity] = {};
        /// <summary>DFS 显式栈。</summary>
        UInt32 dfsStack_[BlockCapacity] = {};
        /// <summary>完成顺序（后序）。</summary>
        UInt32 postOrder_[BlockCapacity] = {};
        /// <summary>直接支配者（入口指向自身，不可达为 `Rv32InvalidBlock`）。</summary>
        UInt32 idom_[BlockCapacity] = {};
        /// <summary>前驱压缩表：块 b 的前驱位于 `[predOffset_[b], predOffset_[b+1])`。</summary>
        UInt32 predOffset_[BlockCapacity + 1] = {};
        /// <summary>前驱列表。</summary>
        UInt32 predList_[PredecessorCapacity] = {};
        /// <summary>支配树深度。</summary>
        UInt32 depth_[BlockCapacity] = {};
        /// <summary>支配树孩子表偏移。</summary>
        UInt32 childOffset_[BlockCapacity + 1] = {};
        /// <summary>支配树孩子列表。</summary>
        UInt32 childList_[BlockCapacity] = {};
        /// <summary>循环成员反向收集标记。</summary>
        UInt8 loopMark_[BlockCapacity] = {};
        /// <summary>反向收集显式栈。</summary>
        UInt32 loopStack_[BlockCapacity] = {};
        /// <summary>每个循环的循环头。</summary>
        UInt32 loopHeader_[BlockCapacity] = {};
        /// <summary>每个循环的成员数。</summary>
        UInt32 loopSize_[BlockCapacity] = {};
        /// <summary>每个块被多少个循环包含。</summary>
        UInt32 loopDepth_[BlockCapacity] = {};
        /// <summary>循环成员位图，每循环 `LoopWordCount` 个字。</summary>
        UInt64 loopBits_[BlockCapacity * LoopWordCount] = {};
    };
}  // namespace ASL::Emulation::RiscV
