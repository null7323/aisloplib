#pragma once

// ============================================================================
//  ASL/Hardware/HardwareSimulators.h
//  硬件行为模拟器：CacheSimulator / DramSimulator / PipelineSimulator / BranchPredictor / PageTableWalker / EccSimulator
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  六种模拟器都按「喂入访问序列 → 输出统计」的模型工作：缓存、DRAM、流水线、分支预测、页表遍历、ECC。共享计数器与配置校验。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <vector>
#include <deque>
#include <utility>

namespace ASL::Hardware
{
    // ========================================================================
    //  //  ASL/Hardware/CacheSimulator.h
    //  //  CPU 高速缓存模拟器：可配置相联度与组数，LRU 替换，统计命中/缺失/驱逐
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Caching/ 下的 LruTtlCache / MemoryCache 是**软件对象缓存**（带 TTL、回调），
    //  //  与 CPU 缓存线的组相联、标签/组索引划分完全无关。做性能建模、访存模式分析、
    //  //  教学时需要按"地址 -> 组 -> 标签"的硬件语义模拟命中率，本文件补这一空缺。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 组索引 = address % setCount，标签 = address / setCount（整除便于任意组数）；
    //  //  * 每组是 LRU 列表，命中把标签挪到最新，缺失且满时淘汰最旧标签；
    //  //  * 统计 hits / misses / evictions，可查询而不干扰状态。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  相联度与组数至少 1；地址按无符号整数处理；空表统计从 0 开始。
    // ========================================================================


    /// <summary>CPU 高速缓存模拟器（组相联 + LRU）。</summary>
    class CacheSimulator final
    {
    private:
        /// <summary>每组的 LRU 列表，front 最旧、back 最新。</summary>
        std::vector<std::vector<UInt64>> sets_;
        /// <summary>相联度。</summary>
        SizeType wayCount_ = 1;
        /// <summary>命中数。</summary>
        UInt64 hits_ = 0;
        /// <summary>缺失数。</summary>
        UInt64 misses_ = 0;
        /// <summary>驱逐数。</summary>
        UInt64 evictions_ = 0;

    public:
        /// <summary>构造缓存。</summary>
        /// <param name="wayCount">每组路数（相联度）。</param>
        /// <param name="setCount">组数。</param>
        CacheSimulator(SizeType wayCount, SizeType setCount)
            : sets_(setCount < 1 ? 1 : setCount)
            , wayCount_(wayCount < 1 ? 1 : wayCount)
        {
        }

        /// <summary>访问一个地址（读或写，本模型不区分）。</summary>
        /// <param name="address">内存地址。</param>
        /// <returns>命中返回 true。</returns>
        bool Access(UInt64 address)
        {
            const UInt64 setIndex = address % sets_.size();
            const UInt64 tag = address / sets_.size();
            std::vector<UInt64>& group = sets_[static_cast<SizeType>(setIndex)];
            const auto found = std::find(group.begin(), group.end(), tag);
            if (found != group.end())
            {
                group.erase(found);
                group.push_back(tag);   // LRU：挪到最新
                ++hits_;
                return true;
            }
            ++misses_;
            if (group.size() >= wayCount_)
            {
                group.erase(group.begin());
                ++evictions_;
            }
            group.push_back(tag);
            return false;
        }

        /// <summary>查询某地址当前是否缓存命中（不更新 LRU，不计数）。</summary>
        /// <param name="address">内存地址。</param>
        /// <returns>命中返回 true。</returns>
        [[nodiscard]] bool Peek(UInt64 address) const
        {
            const UInt64 setIndex = address % sets_.size();
            const UInt64 tag = address / sets_.size();
            const std::vector<UInt64>& group = sets_[static_cast<SizeType>(setIndex)];
            return std::find(group.begin(), group.end(), tag) != group.end();
        }

        /// <summary>命中数。</summary>
        [[nodiscard]] UInt64 Hits() const noexcept { return hits_; }
        /// <summary>缺失数。</summary>
        [[nodiscard]] UInt64 Misses() const noexcept { return misses_; }
        /// <summary>驱逐数。</summary>
        [[nodiscard]] UInt64 Evictions() const noexcept { return evictions_; }
        /// <summary>访问总数。</summary>
        [[nodiscard]] UInt64 Accesses() const noexcept { return hits_ + misses_; }

        /// <summary>清空缓存与统计。</summary>
        void Clear()
        {
            for (auto& group : sets_)
            {
                group.clear();
            }
            hits_ = misses_ = evictions_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Hardware/DramSimulator.h
    //  //  DRAM 行缓冲模拟器：bank/row 打开策略与行命中/缺失/冲突统计
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Hardware/CacheSimulator.h 模拟 CPU 缓存的命中/缺失，属于"缓存层次"；
    //  //  但内存控制器访问 DRAM 还有一层更底层的代价模型：同一 bank 换行要先
    //  //  precharge 再 activate（行冲突），命中已打开行则最快。做访存模式优化、
    //  //  分析 stride 访问的影响时需要这一层统计。本文件补该空缺。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 地址拆分：rowIndex = address / rowSize，bank = rowIndex % bankCount，
    //  //    row = rowIndex / bankCount（简化的低位交错，不用真实 channel/rank 映射）；
    //  //  * 每个 bank 维护"当前打开行"，首次访问为未打开；
    //  //  * 访问判定：同行 → 行命中；未打开 → 行缺失（activate）；换行 → 行冲突
    //  //    （precharge + activate）；命中/缺失/冲突分别计数。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  bankCount>=1、rowSize>=1；地址按无符号整数处理；统计从 0 开始。
    // ========================================================================


    /// <summary>一次 DRAM 访问的结果分类。</summary>
    enum class DramAccessKind : Int32
    {
        /// <summary>命中已打开行。</summary>
        RowHit = 0,
        /// <summary>该 bank 未打开任何行（activate）。</summary>
        RowMiss = 1,
        /// <summary>换行（precharge + activate）。</summary>
        RowConflict = 2
    };

    /// <summary>DRAM 行缓冲模拟器。</summary>
    class DramSimulator final
    {
    private:
        /// <summary>bank 数量。</summary>
        SizeType bankCount_ = 1;
        /// <summary>每行字节数。</summary>
        UInt64 rowSize_ = 64;
        /// <summary>每个 bank 当前打开的行号，-1 表示未打开。</summary>
        std::vector<Int64> openRow_;
        /// <summary>行命中次数。</summary>
        UInt64 rowHits_ = 0;
        /// <summary>行缺失（activate）次数。</summary>
        UInt64 rowMisses_ = 0;
        /// <summary>行冲突（precharge + activate）次数。</summary>
        UInt64 rowConflicts_ = 0;

    public:
        /// <summary>构造模拟器。</summary>
        /// <param name="bankCount">bank 数量。</param>
        /// <param name="rowSize">每行字节数。</param>
        DramSimulator(SizeType bankCount, UInt64 rowSize)
            : bankCount_(bankCount < 1 ? 1 : bankCount)
            , rowSize_(rowSize < 1 ? 1 : rowSize)
            , openRow_(bankCount_ < 1 ? 1 : bankCount_, -1)
        {
        }

        /// <summary>访问一个地址。</summary>
        /// <param name="address">内存地址。</param>
        /// <returns>访问分类。</returns>
        DramAccessKind Access(UInt64 address)
        {
            const UInt64 rowIndex = address / rowSize_;
            const SizeType bank = static_cast<SizeType>(rowIndex % bankCount_);
            const Int64 row = static_cast<Int64>(rowIndex / bankCount_);
            const Int64 open = openRow_[bank];
            if (open == row)
            {
                ++rowHits_;
                return DramAccessKind::RowHit;
            }
            openRow_[bank] = row;
            if (open == -1)
            {
                ++rowMisses_;
                return DramAccessKind::RowMiss;
            }
            ++rowConflicts_;
            return DramAccessKind::RowConflict;
        }

        /// <summary>行命中次数。</summary>
        [[nodiscard]] UInt64 RowHits() const noexcept { return rowHits_; }
        /// <summary>行缺失次数。</summary>
        [[nodiscard]] UInt64 RowMisses() const noexcept { return rowMisses_; }
        /// <summary>行冲突次数。</summary>
        [[nodiscard]] UInt64 RowConflicts() const noexcept { return rowConflicts_; }
        /// <summary>访问总次数。</summary>
        [[nodiscard]] UInt64 Accesses() const noexcept
        {
            return rowHits_ + rowMisses_ + rowConflicts_;
        }

        /// <summary>清空状态与统计。</summary>
        void Clear()
        {
            for (auto& row : openRow_)
            {
                row = -1;
            }
            rowHits_ = rowMisses_ = rowConflicts_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Hardware/PipelineSimulator.h
    //  //  5 级顺序流水线冒险模拟：数据冒险停顿 + 控制冒险冲刷统计
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Hardware/CacheSimulator.h 模拟访存、DramSimulator 模拟内存代价，但都没有
    //  //  涉及**指令级并行**。做流水线教学、编译优化评估、冒险分析时需要统计
    //  //  stall/flush 与总周期数。本文件实现经典 IF/ID/EX/MEM/WB 顺序流水线，
    //  //  无旁路（no forwarding）+ taken 分支固定冲刷 2 周期的清晰模型。
    //  //
    //  //  模型与规则
    //  //  --------------------------------------------------------------------------
    //  //  * 指令类型：ALU（结果 WB 末可用，latency 2）、LOAD（latency 3）、
    //  //    STORE/BRANCH（无输出）；
    //  //  * 数据冒险（RAW）：若指令 i 依赖 j，其 ID 阶段（issue+1）早于 j 的
    //  //    结果就绪周期（issue_j + latency_j），插入停顿；
    //  //  * 控制冒险：taken 分支之后冲刷 2 个周期；
    //  //  * 总周期 = 最后一条的 issue + 4（走完 5 级）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  依赖下标必须 < 当前下标，否则忽略；空序列总周期为 0。
    // ========================================================================


    /// <summary>流水线指令操作类型。</summary>
    enum class PipeOpcode : Int32
    {
        /// <summary>算术逻辑运算，latency 2。</summary>
        Alu = 0,
        /// <summary>加载，latency 3。</summary>
        Load = 1,
        /// <summary>存储，无输出。</summary>
        Store = 2,
        /// <summary>taken 分支，触发 2 周期冲刷。</summary>
        BranchTaken = 3
    };

    /// <summary>一条流水线指令。</summary>
    struct PipelineInstruction
    {
        /// <summary>操作类型。</summary>
        PipeOpcode Op = PipeOpcode::Alu;
        /// <summary>依赖的指令下标，-1 表示无依赖。</summary>
        Int32 Dependency = -1;
    };

    /// <summary>流水线模拟结果。</summary>
    struct PipelineResult
    {
        /// <summary>总周期数。</summary>
        SizeType TotalCycles = 0;
        /// <summary>数据冒险停顿周期。</summary>
        SizeType StallCycles = 0;
        /// <summary>控制冒险冲刷周期。</summary>
        SizeType FlushCycles = 0;
    };

    /// <summary>5 级顺序流水线模拟器。</summary>
    class PipelineSimulator final
    {
    private:
        /// <summary>取某操作的 latency（结果就绪相对 issue 的偏移）。</summary>
        /// <param name="op">操作。</param>
        /// <returns>latency。</returns>
        [[nodiscard]] static SizeType Latency(PipeOpcode op) noexcept
        {
            switch (op)
            {
                case PipeOpcode::Alu: return 2;
                case PipeOpcode::Load: return 3;
                default: return 1;
            }
        }

    public:
        /// <summary>构造 <c>PipelineSimulator</c>：按参数初始化实例。</summary>
        PipelineSimulator() = delete;

        /// <summary>模拟一段指令序列。</summary>
        /// <param name="instructions">指令列表（顺序发射）。</param>
        /// <returns>总周期与冒险统计。</returns>
        [[nodiscard]] static PipelineResult Simulate(const std::vector<PipelineInstruction>& instructions)
        {
            PipelineResult result;
            if (instructions.empty())
            {
                return result;
            }
            const SizeType n = instructions.size();
            std::vector<SizeType> issue(n, 0);
            for (SizeType i = 0; i < n; ++i)
            {
                SizeType need = (i == 0) ? 1 : issue[i - 1] + 1;
                const Int32 dep = instructions[i].Dependency;
                if (dep >= 0 && static_cast<SizeType>(dep) < i)
                {
                    const SizeType ready = issue[static_cast<SizeType>(dep)]
                        + Latency(instructions[static_cast<SizeType>(dep)].Op);
                    if (ready > need)
                    {
                        result.StallCycles += ready - need;
                        need = ready;
                    }
                }
                issue[i] = need;
            }
            for (const PipelineInstruction& insn : instructions)
            {
                if (insn.Op == PipeOpcode::BranchTaken)
                {
                    result.FlushCycles += 2;
                }
            }
            result.TotalCycles = issue[n - 1] + 4 + result.FlushCycles;
            return result;
        }
    };

    // ========================================================================
    //  //  ASL/Hardware/BranchPredictor.h
    //  //  分支预测器：bimodal（两位饱和计数器）与 gshare（全局历史 XOR）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  体系结构实验与流水线性能建模需要可复现的分支预测器。本文件提供两种经典
    //  //  预测器：bimodal 用局部地址索引计数器表，gshare 用全局分支历史与地址异或
    //  //  索引表。两者都是纯软件模型，可对拍，不依赖任何硬件性能计数器。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 计数器 2 位饱和（0..3），>=2 预测 taken；
    //  //  * bimodal：索引 = address % tableSize；
    //  //  * gshare：索引 = (globalHistory ^ address) & (tableSize-1)，表大小需为 2 的幂；
    //  //    全局历史按位移入最新方向，保留 historyBits 位；
    //  //  * 每次 Update 后累计误预测次数。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  tableSize>=1、historyBits 在 [1,31]；Predict 不改变状态。
    // ========================================================================


    /// <summary>分支预测器（bimodal 或 gshare）。</summary>
    class BranchPredictor final
    {
    private:
        /// <summary>预测模式。</summary>
        enum class Mode : Int32
        {
            /// <summary>枚举值 <c>Bimodal</c>。</summary>
            Bimodal = 0,
            /// <summary>枚举值 <c>Gshare</c>。</summary>
            Gshare = 1
        };

        /// <summary>当前模式。</summary>
        Mode mode_ = Mode::Bimodal;
        /// <summary>2 位饱和计数器表。</summary>
        std::vector<UInt32> table_;
        /// <summary>全局分支历史（gshare 用）。</summary>
        UInt32 history_ = 0;
        /// <summary>历史位数。</summary>
        UInt32 historyBits_ = 4;
        /// <summary>误预测次数。</summary>
        UInt64 mispredictions_ = 0;

    public:
        /// <summary>构造预测器。</summary>
        /// <param name="gshare">true 使用 gshare，false 使用 bimodal。</param>
        /// <param name="tableSize">计数器表大小；gshare 下会向上取到 2 的幂。</param>
        /// <param name="historyBits">全局历史位数（默认 4）。</param>
        BranchPredictor(bool gshare, SizeType tableSize, UInt32 historyBits = 4)
            : mode_(gshare ? Mode::Gshare : Mode::Bimodal)
            , historyBits_(historyBits == 0 ? 1 : (historyBits > 31 ? 31 : historyBits))
        {
            if (tableSize < 1)
            {
                tableSize = 1;
            }
            SizeType size = tableSize;
            if (mode_ == Mode::Gshare)
            {
                size = 1;
                while (size < tableSize)
                {
                    size <<= 1;
                }
            }
            table_.assign(size, 2);   // 初始"弱 taken"
        }

        /// <summary>预测某地址处分支是否 taken（不改变状态）。</summary>
        /// <param name="address">分支地址。</param>
        /// <returns>预测 taken 返回 true。</returns>
        [[nodiscard]] bool Predict(UInt64 address) const
        {
            const SizeType index = IndexOf(address);
            return table_[index] >= 2;
        }

        /// <summary>用实际方向更新预测器。</summary>
        /// <param name="address">分支地址。</param>
        /// <param name="taken">实际是否 taken。</param>
        void Update(UInt64 address, bool taken)
        {
            // 用更新前的预测统计误预测（与"先 Predict 再 Update"的调用序列一致）
            if (Predict(address) != taken)
            {
                ++mispredictions_;
            }
            const SizeType index = IndexOf(address);
            UInt32& counter = table_[index];
            if (taken)
            {
                if (counter < 3) { ++counter; }
            }
            else
            {
                if (counter > 0) { --counter; }
            }
            if (mode_ == Mode::Gshare)
            {
                const UInt32 mask = (1u << historyBits_) - 1;
                history_ = ((history_ << 1) | (taken ? 1u : 0u)) & mask;
            }
        }

        /// <summary>预测并更新（一步完成，便于逐指令模拟）。</summary>
        /// <param name="address">分支地址。</param>
        /// <param name="taken">实际是否 taken。</param>
        /// <returns>预测是否 taken。</returns>
        bool PredictAndUpdate(UInt64 address, bool taken)
        {
            const bool predicted = Predict(address);
            Update(address, taken);   // Update 内部已按更新前的预测累计误预测
            return predicted;
        }

        /// <summary>误预测次数。</summary>
        [[nodiscard]] UInt64 Mispredictions() const noexcept
        {
            return mispredictions_;
        }

        /// <summary>清空表与历史（保留配置）。</summary>
        void Reset()
        {
            std::fill(table_.begin(), table_.end(), 2u);
            history_ = 0;
            mispredictions_ = 0;
        }

    private:
        /// <summary>计算表索引。</summary>
        /// <param name="address">分支地址。</param>
        /// <returns>表下标。</returns>
        [[nodiscard]] SizeType IndexOf(UInt64 address) const
        {
            if (mode_ == Mode::Bimodal)
            {
                return static_cast<SizeType>(address % table_.size());
            }
            const UInt32 mask = static_cast<UInt32>(table_.size() - 1);
            return static_cast<SizeType>((static_cast<UInt32>(address) ^ history_) & mask);
        }
    };

    // ========================================================================
    //  //  ASL/Hardware/PageTableWalker.h
    //  //  二级页表遍历器 + TLB：虚拟页号 -> 物理页框，统计命中与缺页
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  操作系统/体系结构实验需要模拟地址转换与 TLB 行为。本文件用二级页表数组
    //  //  （真实的 walk 路径：L1 索引 -> L2 表 -> 页框）加一个全相联 TLB，统计命中率，
    //  //  全部是确定性软件模型，可用 Python 独立模拟对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * VPN 拆成 L1 索引 = vpn / l2Size、L2 索引 = vpn % l2Size；
    //  //  * 一级表项指向二级表（按需分配），二级表项存页框号或 Present=false；
    //  //  * Translate 先查 TLB（命中计数），未命中走两级页表并装入 TLB；
    //  //    页不存在则 pageFaults++ 并返回 false；Map 更新映射时使该页 TLB 失效。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  vpn 超出范围返回 false；TLB 用简单 FIFO 替换（容量固定）。
    // ========================================================================


    /// <summary>二级页表遍历器 + TLB。</summary>
    class PageTableWalker final
    {
    private:
        /// <summary>二级页表大小。</summary>
        SizeType l2Size_ = 16;
        /// <summary>一级页表：每项指向一个二级表，空指针表示未分配。</summary>
        std::vector<std::vector<Int64>*> l1_;
        /// <summary>TLB 条目（vpn, frame）。</summary>
        std::deque<std::pair<UInt64, UInt64>> tlb_;
        /// <summary>TLB 容量。</summary>
        SizeType tlbCapacity_ = 8;
        /// <summary>TLB 命中数。</summary>
        UInt64 tlbHits_ = 0;
        /// <summary>缺页次数。</summary>
        UInt64 pageFaults_ = 0;

        /// <summary>查找 vpn 的页框（走两级页表，不查 TLB）。</summary>
        /// <param name="vpn">虚拟页号。</param>
        /// <param name="frame">输出页框。</param>
        /// <returns>存在返回 true。</returns>
        bool Walk(UInt64 vpn, UInt64& frame) const
        {
            const SizeType l1Index = static_cast<SizeType>(vpn / l2Size_);
            if (l1Index >= l1_.size() || l1_[l1Index] == nullptr)
            {
                return false;
            }
            const SizeType l2Index = static_cast<SizeType>(vpn % l2Size_);
            const std::vector<Int64>& table = *l1_[l1Index];
            if (l2Index >= table.size() || table[l2Index] < 0)
            {
                return false;
            }
            frame = static_cast<UInt64>(table[l2Index]);
            return true;
        }

        /// <summary>从 TLB 移除某 vpn。</summary>
        /// <param name="vpn">虚拟页号。</param>
        void TlbInvalidate(UInt64 vpn)
        {
            for (auto it = tlb_.begin(); it != tlb_.end(); ++it)
            {
                if (it->first == vpn)
                {
                    tlb_.erase(it);
                    return;
                }
            }
        }

        /// <summary>把 (vpn,frame) 装入 TLB（FIFO 替换）。</summary>
        /// <param name="vpn">虚拟页号。</param>
        /// <param name="frame">页框号。</param>
        void TlbInsert(UInt64 vpn, UInt64 frame)
        {
            TlbInvalidate(vpn);
            if (tlb_.size() >= tlbCapacity_)
            {
                tlb_.pop_front();
            }
            tlb_.push_back(std::make_pair(vpn, frame));
        }

    public:
        /// <summary>构造页表。</summary>
        /// <param name="l1Size">一级表项数。</param>
        /// <param name="l2Size">每个二级表大小。</param>
        /// <param name="tlbCapacity">TLB 容量。</param>
        PageTableWalker(SizeType l1Size = 8, SizeType l2Size = 16, SizeType tlbCapacity = 8)
            : l2Size_(l2Size < 1 ? 1 : l2Size)
            , l1_(l1Size < 1 ? 1 : l1Size, nullptr)
            , tlbCapacity_(tlbCapacity < 1 ? 1 : tlbCapacity)
        {
        }

        /// <summary>析构：释放二级表。</summary>
        ~PageTableWalker()
        {
            for (auto* table : l1_)
            {
                delete table;
            }
        }

        /// <summary>禁止拷贝（持有裸指针）。</summary>
        PageTableWalker(const PageTableWalker&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        PageTableWalker& operator=(const PageTableWalker&) = delete;

        /// <summary>建立映射。</summary>
        /// <param name="vpn">虚拟页号。</param>
        /// <param name="frame">物理页框号。</param>
        /// <returns>vpn 合法返回 true。</returns>
        bool Map(UInt64 vpn, UInt64 frame)
        {
            const SizeType l1Index = static_cast<SizeType>(vpn / l2Size_);
            if (l1Index >= l1_.size())
            {
                return false;
            }
            if (l1_[l1Index] == nullptr)
            {
                l1_[l1Index] = new std::vector<Int64>(l2Size_, -1);
            }
            (*l1_[l1Index])[static_cast<SizeType>(vpn % l2Size_)] = static_cast<Int64>(frame);
            TlbInvalidate(vpn);
            return true;
        }

        /// <summary>地址转换。</summary>
        /// <param name="vpn">虚拟页号。</param>
        /// <param name="frame">输出页框号。</param>
        /// <returns>转换成功返回 true。</returns>
        bool Translate(UInt64 vpn, UInt64& frame)
        {
            for (const auto& entry : tlb_)
            {
                if (entry.first == vpn)
                {
                    frame = entry.second;
                    ++tlbHits_;
                    return true;
                }
            }
            if (!Walk(vpn, frame))
            {
                ++pageFaults_;
                return false;
            }
            TlbInsert(vpn, frame);
            return true;
        }

        /// <summary>查询映射是否存在（不查 TLB、不计统计）。</summary>
        /// <param name="vpn">虚拟页号。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool IsMapped(UInt64 vpn) const
        {
            UInt64 frame = 0;
            return Walk(vpn, frame);
        }

        /// <summary>TLB 命中数。</summary>
        [[nodiscard]] UInt64 TlbHits() const noexcept { return tlbHits_; }
        /// <summary>缺页次数。</summary>
        [[nodiscard]] UInt64 PageFaults() const noexcept { return pageFaults_; }
        /// <summary>TLB 当前条目数。</summary>
        [[nodiscard]] SizeType TlbSize() const noexcept { return tlb_.size(); }

        /// <summary>清空全部映射与统计。</summary>
        void Clear()
        {
            for (SizeType i = 0; i < l1_.size(); ++i)
            {
                delete l1_[i];
                l1_[i] = nullptr;
            }
            tlb_.clear();
            tlbHits_ = pageFaults_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Hardware/EccSimulator.h
    //  //  SECDED (32,26) 汉明码：单比特纠错 + 双比特检错
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  ECC 内存、闪存、总线传输都用"单纠双检"（SECDED）保护数据。硬件/固件测试
    //  //  需要能构造合法码字、注入比特翻转、验证纠错与检错行为。本文件实现
    //  //  (32,26) SECDED：26 位数据 + 5 个汉明校验位 + 1 个整体奇偶位，装在 UInt32
    //  //  里（刻意不用 (72,64)——那需要 72 位，MSVC 没有 __int128）。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 码字位 0 为整体偶校验；位 1/2/4/8/16 为汉明校验位；其余 26 位放数据；
    //  //  * Encode：把数据位放到非 2 的幂位置，计算各组校验与整体奇偶；
    //  //  * Decode：算校验子（syndrome）与整体奇偶——syndrome!=0 且整体校验失败
    //  //    为单比特错误（可纠正），syndrome!=0 且整体校验通过为双比特错误（不可纠）；
    //  //  * Corrected 返回纠正后的数据（单比特错时已修复，双比特错时原样返回）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  输入数据只用低 26 位；超过的高位被忽略（编码前应自行截断）。
    // ========================================================================


    /// <summary>解码结果。</summary>
    struct EccDecodeResult
    {
        /// <summary>纠正后的数据（低 26 位有效）。</summary>
        UInt32 Data = 0;
        /// <summary>是否检测到单比特错误（已被纠正）。</summary>
        bool SingleBitError = false;
        /// <summary>是否检测到双比特错误（不可纠正）。</summary>
        bool DoubleBitError = false;
    };

    /// <summary>SECDED (32,26) 编解码器。</summary>
    class EccSimulator final
    {
    private:
        /// <summary>数据位宽。</summary>
        static constexpr UInt32 DataBits = 26;
        /// <summary>汉明校验位位置。</summary>
        static constexpr UInt32 CheckPositions[5] = {1, 2, 4, 8, 16};

        /// <summary>统计 32 位字的奇偶（1 的个数奇偶）。</summary>
        /// <param name="value">字。</param>
        /// <returns>1 的个数为奇返回 1。</returns>
        [[nodiscard]] static UInt32 Parity32(UInt32 value) noexcept
        {
            UInt32 parity = 0;
            while (value != 0)
            {
                parity ^= 1u;
                value &= value - 1;
            }
            return parity;
        }

    public:
        /// <summary>构造 <c>EccSimulator</c>：按参数初始化实例。</summary>
        EccSimulator() = delete;

        /// <summary>编码 26 位数据为 32 位 SECDED 码字。</summary>
        /// <param name="data">数据（低 26 位有效）。</param>
        /// <returns>32 位码字。</returns>
        [[nodiscard]] static UInt32 Encode(UInt32 data) noexcept
        {
            UInt32 code = 0;
            UInt32 digit = 0;
            for (UInt32 pos = 1; pos < 32; ++pos)
            {
                if ((pos & (pos - 1)) == 0)
                {
                    continue;   // 2 的幂位置留给校验位
                }
                if (digit < DataBits && ((data >> digit) & 1u) != 0)
                {
                    code |= (1u << pos);
                }
                ++digit;
            }
            for (const UInt32 p : CheckPositions)
            {
                UInt32 parity = 0;
                for (UInt32 pos = 1; pos < 32; ++pos)
                {
                    if ((pos & p) != 0 && pos != p && ((code >> pos) & 1u) != 0)
                    {
                        parity ^= 1u;
                    }
                }
                if (parity != 0)
                {
                    code |= (1u << p);   // p 是位置编号（1/2/4/8/16），不是掩码
                }
            }
            if (Parity32(code) != 0)
            {
                code |= 1u;   // 整体偶校验
            }
            return code;
        }

        /// <summary>解码 32 位码字。</summary>
        /// <param name="code">码字。</param>
        /// <returns>解码结果（含错误标志）。</returns>
        [[nodiscard]] static EccDecodeResult Decode(UInt32 code) noexcept
        {
            EccDecodeResult result;
            UInt32 syndrome = 0;
            for (const UInt32 p : CheckPositions)
            {
                UInt32 parity = 0;
                for (UInt32 pos = 1; pos < 32; ++pos)
                {
                    if ((pos & p) != 0 && ((code >> pos) & 1u) != 0)
                    {
                        parity ^= 1u;
                    }
                }
                if (parity != 0)
                {
                    syndrome |= p;   // p = 2^k，即 syndrome 的第 k 位（syndrome 直接是错误位置）
                }
            }
            const UInt32 totalParity = Parity32(code);
            result.SingleBitError = (syndrome != 0 && totalParity == 1);
            result.DoubleBitError = (syndrome != 0 && totalParity == 0);
            UInt32 corrected = code;
            if (result.SingleBitError)
            {
                corrected ^= (1u << syndrome);
            }
            UInt32 data = 0;
            UInt32 digit = 0;
            for (UInt32 pos = 1; pos < 32; ++pos)
            {
                if ((pos & (pos - 1)) == 0)
                {
                    continue;
                }
                if (digit < DataBits && ((corrected >> pos) & 1u) != 0)
                {
                    data |= (1u << digit);
                }
                ++digit;
            }
            result.Data = data;
            return result;
        }
    };

}  // namespace ASL::Hardware
