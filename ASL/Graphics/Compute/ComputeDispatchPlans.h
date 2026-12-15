#pragma once

// ============================================================================
//  ASL/Graphics/Compute/ComputeDispatchPlans.h
//  计算调度计划：DispatchPolicy / WorkloadPlanner / QueueScheduler / ReductionPlan / KernelGraph / ComputeKernelCatalog
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  六种类型都描述「把工作拆成若干 dispatch 并排程」：策略决策、tile 规划、队列调度、归约方案、内核图、内核目录。
//  共享「显式资源描述 + 无执行」的纯计划模型。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../../Core/Types.h"
#include "ComputeAbstractions.h"
#include "ParameterLayout.h"
#include "../../String.h"

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <vector>

namespace ASL::Graphics::Compute
{
    // ========================================================================
    //  //  ASL/Graphics/Compute/DispatchPolicy.h
    //  //  派发策略：按问题规模与硬件上限自动决定 tile、组数、边界保护
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  手写 dispatch 时常把"每组线程数取 256"当固定值，遇到窄问题（高度 10）就
    //  //  浪费 96% 线程，遇到超大问题又可能超过单维组数上限。本模块给出确定性策略：
    //  //  * 1D：线程组取建议值并夹到硬件上限；
    //  //  * 2D：X 取建议值，Y 尽量吃满剩余线程预算，但不超过问题高度；
    //  //  * 同时给出是否需要边界保护、覆盖线程数、是否满足组数上限。
    //  //  全部 constexpr，无分配、无 API 调用。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  建议线程数为 0 时使用 256；硬件上限为 0 时夹到 1；问题维度为 0 时组数为 0、
    //  //  合法性为 false（避免除零）。
    // ========================================================================


    /// <summary>派发决策结果。</summary>
    struct DispatchDecision final
    {
        /// <summary>最终线程网格。</summary>
        ComputeDispatch Dispatch;
        /// <summary>X 方向每组线程数。</summary>
        UInt32 LocalX = 1;
        /// <summary>Y 方向每组线程数。</summary>
        UInt32 LocalY = 1;
        /// <summary>是否需要边界保护。</summary>
        bool NeedsBoundsCheck = false;
        /// <summary>是否满足硬件限制。</summary>
        bool IsValid = false;
        /// <summary>覆盖的元素数（含越界部分）。</summary>
        UInt64 Covered = 0;
    };

    /// <summary>把建议线程数夹到硬件上限。</summary>
    [[nodiscard]] constexpr UInt32 ClampPreferredThreads(UInt32 preferred,
                                                          const ComputeLimits& limits) noexcept
    {
        UInt32 value = (preferred == 0) ? 256u : preferred;
        if (limits.MaxThreadsPerGroup != 0 && value > limits.MaxThreadsPerGroup)
        {
            value = limits.MaxThreadsPerGroup;
        }
        if (value == 0) { value = 1; }
        return value;
    }

    /// <summary>一维派发策略。</summary>
    [[nodiscard]] constexpr DispatchDecision PlanDispatch1D(UInt64 elements,
                                                             UInt32 preferredThreads,
                                                             const ComputeLimits& limits) noexcept
    {
        DispatchDecision decision;
        const UInt32 localX = ClampPreferredThreads(preferredThreads, limits);
        const UInt32 groupsX = CeilDivide(static_cast<UInt32>(
            (elements > 0xFFFFFFFFull) ? 0xFFFFFFFFu : elements), localX);
        decision.LocalX = localX;
        decision.LocalY = 1;
        decision.Dispatch = MakeDispatch(
            (elements > 0xFFFFFFFFull) ? 0xFFFFFFFFu : static_cast<UInt32>(elements),
            1, 1, localX, 1, 1);
        decision.NeedsBoundsCheck =
            (static_cast<UInt64>(groupsX) * localX != elements);
        decision.Covered = static_cast<UInt64>(groupsX) * localX;
        decision.IsValid = (elements != 0) && (localX <= limits.MaxThreadsPerGroup)
            && (groupsX <= limits.MaxGroupsPerDimension);
        return decision;
    }

    /// <summary>二维派发策略：Y 尽量吃满线程预算，但不超过问题高度。</summary>
    [[nodiscard]] constexpr DispatchDecision PlanDispatch2D(UInt64 width, UInt64 height,
                                                             UInt32 preferredThreads,
                                                             const ComputeLimits& limits) noexcept
    {
        DispatchDecision decision;
        const UInt32 localX = ClampPreferredThreads(preferredThreads, limits);
        UInt32 budget = (localX == 0) ? 1 : (limits.MaxThreadsPerGroup / localX);
        if (budget == 0) { budget = 1; }
        UInt32 localY = budget;
        if (height != 0 && localY > height)
        {
            localY = static_cast<UInt32>((height > 0xFFFFFFFFull) ? 0xFFFFFFFFu : height);
        }
        if (localY == 0) { localY = 1; }

        const UInt32 width32 = (width > 0xFFFFFFFFull) ? 0xFFFFFFFFu
                                                       : static_cast<UInt32>(width);
        const UInt32 height32 = (height > 0xFFFFFFFFull) ? 0xFFFFFFFFu
                                                         : static_cast<UInt32>(height);
        const UInt32 groupsX = CeilDivide(width32, localX);
        const UInt32 groupsY = CeilDivide(height32, localY);
        decision.LocalX = localX;
        decision.LocalY = localY;
        decision.Dispatch = MakeDispatch(width32, height32, 1, localX, localY, 1);
        decision.NeedsBoundsCheck =
            (static_cast<UInt64>(groupsX) * localX != width)
            || (static_cast<UInt64>(groupsY) * localY != height);
        decision.Covered = static_cast<UInt64>(groupsX) * localX
            * groupsY * localY;
        decision.IsValid = (width != 0) && (height != 0)
            && (localX * localY <= limits.MaxThreadsPerGroup)
            && (groupsX <= limits.MaxGroupsPerDimension)
            && (groupsY <= limits.MaxGroupsPerDimension);
        return decision;
    }

    // ========================================================================
    //  //  ASL/Graphics/Compute/WorkloadPlanner.h
    //  //  GPU 工作负载规划：分块 / 归约层 / 扫描步 / 占用率 / 带宽估算
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  写计算内核前需要把问题规模换算成线程网格与阶段数：一维分块、并行归约层数、
    //  //  Blelloch 扫描的填充长度、每个 SM 能驻留多少线程组、传输耗时下界。这些计算
    //  //  全是整数运算，与具体 GPU 无关；做成 constexpr 后可在编译期校验，也可在
    //  //  运行时零成本调用（不分配、不查表、不调用驱动）。
    //  //
    //  //  内容
    //  //  * Tile1D：块数、尾部元素、最后一块起点；
    //  //  * ReductionLevels / NextPowerOfTwo / ScanSteps；
    //  //  * MaxGroupsPerSM / OccupancyBasisPoints / TransferMicroseconds。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  零尺寸/零除数返回 0 而不是 UB；NextPowerOfTwo(0) 与 NextPowerOfTwo(1) 均为 1；
    //  //  占用率用基点（10000 = 100%）表示，避免浮点。
    // ========================================================================


    /// <summary>一维分块结果。</summary>
    struct TilePlan final
    {
        /// <summary>总块数。</summary>
        UInt64 TileCount = 0;
        /// <summary>最后一块的元素数。</summary>
        UInt32 TailSize = 0;
        /// <summary>最后一块的起始下标。</summary>
        UInt64 LastTileStart = 0;
    };

    /// <summary>一维分块。</summary>
    [[nodiscard]] constexpr TilePlan Tile1D(UInt64 total, UInt32 tileSize) noexcept
    {
        TilePlan plan;
        if (total == 0 || tileSize == 0) { return plan; }
        plan.TileCount = (total + tileSize - 1) / tileSize;
        plan.TailSize = static_cast<UInt32>(total % tileSize);
        if (plan.TailSize == 0) { plan.TailSize = tileSize; }
        plan.LastTileStart = (plan.TileCount - 1) * tileSize;
        return plan;
    }

    /// <summary>不小于 value 的最小 2 的幂（0 与 1 都返回 1）。</summary>
    [[nodiscard]] constexpr UInt64 NextPowerOfTwo(UInt64 value) noexcept
    {
        if (value <= 1) { return 1; }
        UInt64 result = 1;
        while (result < value)
        {
            if (result > (0xFFFFFFFFFFFFFFFFull >> 1)) { return result; }
            result <<= 1;
        }
        return result;
    }

    /// <summary>并行归约到单值需要的层数（n 个元素）。</summary>
    [[nodiscard]] constexpr UInt32 ReductionLevels(UInt64 count) noexcept
    {
        if (count <= 1) { return 0; }
        UInt32 levels = 0;
        UInt64 value = count - 1;
        while (value > 0)
        {
            ++levels;
            value >>= 1;
        }
        return levels;
    }

    /// <summary>Blelloch 扫描需要的步数（填充到 2 的幂后取对数）。</summary>
    [[nodiscard]] constexpr UInt32 ScanSteps(UInt64 count) noexcept
    {
        return ReductionLevels(NextPowerOfTwo(count));
    }

    /// <summary>每个 SM 最多可驻留的线程组数（受线程数与共享内存双重限制）。</summary>
    [[nodiscard]] constexpr UInt32 MaxGroupsPerSM(UInt32 threadsPerGroup,
                                                   UInt32 maxThreadsPerSM,
                                                   UInt64 sharedBytesPerGroup,
                                                   UInt64 sharedBytesPerSM) noexcept
    {
        if (threadsPerGroup == 0 || maxThreadsPerSM == 0) { return 0; }
        const UInt32 byThreads = maxThreadsPerSM / threadsPerGroup;
        const UInt32 byMemory = (sharedBytesPerGroup == 0)
            ? maxThreadsPerSM
            : static_cast<UInt32>(sharedBytesPerSM / sharedBytesPerGroup);
        return (byThreads < byMemory) ? byThreads : byMemory;
    }

    /// <summary>占用率（基点：10000 = 100%）。</summary>
    [[nodiscard]] constexpr UInt32 OccupancyBasisPoints(UInt32 activeThreads,
                                                         UInt32 maxThreadsPerSM) noexcept
    {
        if (maxThreadsPerSM == 0) { return 0; }
        return static_cast<UInt32>(static_cast<UInt64>(activeThreads) * 10000
                                   / maxThreadsPerSM);
    }

    /// <summary>按带宽估算传输耗时下界（微秒，整数向下取整）。</summary>
    [[nodiscard]] constexpr UInt64 TransferMicroseconds(UInt64 byteCount,
                                                         UInt32 bandwidthGBps) noexcept
    {
        if (bandwidthGBps == 0) { return 0; }
        return byteCount * 1000 / bandwidthGBps;
    }

    // ========================================================================
    //  //  ASL/Graphics/Compute/QueueScheduler.h
    //  //  确定性队列调度：依赖、优先级、同优先级注册序、循环拒绝
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  帧内多个 pass 要按依赖关系排到若干队列上。常见错误有两种：同优先级任务
    //  //  用不稳定排序导致每帧顺序抖动（缓存命中跟着抖），以及依赖成环时悄悄给出
    //  //  一个"看起来能跑"的顺序。本模块用纯整数实现确定性调度：
    //  //  * 就绪任务中取优先级最高者；同优先级按注册序（先注册先执行）；
    //  //  * 依赖未满足的任务跳过，每轮统计跳过次数（饥饿观察指标）；
    //  //  * 成环时 Schedule() 返回 false，不改写输出。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  依赖下标为 NoDependency 时表示无依赖；指向自身或不存在下标会导致无就绪
    //  //  任务，从而被判为不可调度。任务数上限 16。
    // ========================================================================


    /// <summary>队列任务定义。</summary>
    struct QueueTask final
    {
        /// <summary>优先级（大者优先）。</summary>
        UInt32 Priority = 0;
        /// <summary>依赖的任务下标。</summary>
        UInt32 DependsOn = 0xFFFFFFFFu;
        /// <summary>成本（任意整数，调度时不改变顺序）。</summary>
        UInt32 Cost = 0;
    };

    /// <summary>确定性队列调度器。</summary>
    class QueueScheduler final
    {
    public:
        /// <summary>无依赖标记。</summary>
        static constexpr UInt32 NoDependency = 0xFFFFFFFFu;
        /// <summary>最多任务数。</summary>
        static constexpr SizeType MaximumTasks = 16;

    private:
        /// <summary>任务列表。</summary>
        QueueTask tasks_[MaximumTasks]{};
        /// <summary>任务数。</summary>
        SizeType count_ = 0;
        /// <summary>调度顺序。</summary>
        UInt32 order_[MaximumTasks]{};
        /// <summary>已排入数。</summary>
        SizeType orderCount_ = 0;
        /// <summary>累计跳过次数。</summary>
        UInt32 skipCount_ = 0;
        /// <summary>累计成本。</summary>
        UInt64 totalCost_ = 0;

    public:
        /// <summary>构造 <c>QueueScheduler</c>：按参数初始化实例。</summary>
        QueueScheduler() = default;

        /// <summary>添加任务；满表返回 false。</summary>
        [[nodiscard]] bool Add(const QueueTask& task) noexcept
        {
            if (count_ >= MaximumTasks) { return false; }
            tasks_[count_] = task;
            ++count_;
            return true;
        }

        /// <summary>添加任务（便捷重载）。</summary>
        [[nodiscard]] bool Add(UInt32 priority, UInt32 dependsOn, UInt32 cost) noexcept
        {
            return Add(QueueTask{priority, dependsOn, cost});
        }

        /// <summary>计算调度顺序；成环返回 false 且不改写结果。</summary>
        [[nodiscard]] bool Schedule() noexcept
        {
            bool done[MaximumTasks]{};
            UInt32 order[MaximumTasks]{};
            SizeType ordered = 0;
            UInt32 skips = 0;
            UInt64 cost = 0;

            while (ordered < count_)
            {
                UInt32 pick = MaximumTasks;
                for (SizeType i = 0; i < count_; ++i)
                {
                    if (done[i]) { continue; }
                    const UInt32 dependency = tasks_[i].DependsOn;
                    if (dependency == NoDependency
                        || (dependency < count_ && done[dependency]))
                    {
                        // 就绪：优先级高者优先，同优先级注册序小者优先
                        if (pick == MaximumTasks
                            || tasks_[i].Priority > tasks_[pick].Priority)
                        {
                            pick = static_cast<UInt32>(i);
                        }
                        continue;
                    }
                    ++skips;
                }
                if (pick == MaximumTasks) { return false; }  // 成环或全被阻塞
                done[pick] = true;
                order[ordered++] = pick;
                cost += tasks_[pick].Cost;
            }
            for (SizeType i = 0; i < ordered; ++i) { order_[i] = order[i]; }
            orderCount_ = ordered;
            skipCount_ = skips;
            totalCost_ = cost;
            return true;
        }

        /// <summary>调度后第 index 位的任务下标（越界返回 NoDependency）。</summary>
        [[nodiscard]] UInt32 OrderAt(SizeType index) const noexcept
        {
            return (index < orderCount_) ? order_[index] : NoDependency;
        }

        /// <summary>已排入任务数。</summary>
        [[nodiscard]] SizeType ScheduledCount() const noexcept { return orderCount_; }
        /// <summary>累计跳过次数（饥饿指标）。</summary>
        [[nodiscard]] UInt32 SkipCount() const noexcept { return skipCount_; }
        /// <summary>累计成本。</summary>
        [[nodiscard]] UInt64 TotalCost() const noexcept { return totalCost_; }
        /// <summary>任务数。</summary>
        [[nodiscard]] SizeType TaskCount() const noexcept { return count_; }

        /// <summary>最高优先级任务的注册下标（空表返回 NoDependency）。</summary>
        [[nodiscard]] UInt32 HighestPriorityIndex() const noexcept
        {
            if (count_ == 0) { return NoDependency; }
            UInt32 best = 0;
            for (SizeType i = 1; i < count_; ++i)
            {
                if (tasks_[i].Priority > tasks_[best].Priority)
                {
                    best = static_cast<UInt32>(i);
                }
            }
            return best;
        }

        /// <summary>清空任务与结果。</summary>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < count_; ++i) { tasks_[i] = QueueTask{}; }
            count_ = 0;
            orderCount_ = 0;
            skipCount_ = 0;
            totalCost_ = 0;
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/ReductionPlan.h
    //  //  GPU 归约 / 前缀扫描 / 直方图的执行规划
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  并行归约与扫描不是"一次 dispatch"就能完成：通常要先每线程算局部结果、组内
    //  //  归约、再做一次跨组汇总；扫描还要块和与回看。每一层都涉及线程数、组数、
    //  //  共享内存字节与是否需要第二趟。这些量算错就会出现"结果少一段"或"共享内存
    //  //  超限"。本模块把规划公式固化，全 constexpr、零分配。
    //  //
    //  //  规划规则
    //  //  * 归约：Threads = ceil(Elements / ItemsPerThread)；
    //  //          Groups = ceil(Threads / ThreadsPerGroup)；
    //  //          Stages = 1 + log2(Groups)（Groups<=1 时为 1）；
    //  //          SharedBytes = 每组 float 部分和的 16 字节对齐值；
    //  //  * 扫描：按 (ThreadsPerGroup * ItemsPerThread) 向上填充，块和数量 = Groups，
    //  //          回看层数 = log2(Groups)，临时缓冲按 16 字节对齐；
    //  //  * 直方图：每组共享内存 = bins * 4 向上对齐 16，与上限比较。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  元素数/线程组为 0 时线程与组数为 0、层数为 0，仅保留共享内存尺寸；
    //  //  除法一律先判零，避免 UB。
    // ========================================================================


    /// <summary>归约规划。</summary>
    struct ReductionPlan final
    {
        /// <summary>输入元素数。</summary>
        UInt64 Elements = 0;
        /// <summary>每组线程数。</summary>
        UInt32 ThreadsPerGroup = 1;
        /// <summary>每线程处理元素数。</summary>
        UInt32 ItemsPerThread = 1;
        /// <summary>参与第一层的线程数。</summary>
        UInt64 Threads = 0;
        /// <summary>线程组数（也是部分和个数）。</summary>
        UInt64 Groups = 0;
        /// <summary>总层数（含第一层）。</summary>
        UInt32 Stages = 0;
        /// <summary>每组共享内存字节数。</summary>
        UInt64 SharedBytes = 0;
        /// <summary>是否需要跨组第二趟。</summary>
        bool NeedsSecondPass = false;
    };

    /// <summary>规划并行归约。</summary>
    [[nodiscard]] constexpr ReductionPlan PlanReduction(UInt64 elements,
                                                         UInt32 threadsPerGroup,
                                                         UInt32 itemsPerThread) noexcept
    {
        ReductionPlan plan;
        plan.Elements = elements;
        plan.ThreadsPerGroup = threadsPerGroup;
        plan.ItemsPerThread = itemsPerThread;
        plan.SharedBytes = RoundUp(static_cast<UInt64>(threadsPerGroup) * 4, 16);
        if (elements == 0 || threadsPerGroup == 0 || itemsPerThread == 0)
        {
            return plan;
        }
        plan.Threads = (elements + itemsPerThread - 1) / itemsPerThread;
        plan.Groups = (plan.Threads + threadsPerGroup - 1) / threadsPerGroup;
        plan.Stages = (plan.Groups <= 1)
            ? 1u
            : 1u + ReductionLevels(plan.Groups);
        plan.NeedsSecondPass = plan.Groups > 1;
        return plan;
    }

    /// <summary>前缀扫描规划。</summary>
    struct ScanPlan final
    {
        /// <summary>输入元素数。</summary>
        UInt64 Elements = 0;
        /// <summary>填充后的元素数（块容量整数倍）。</summary>
        UInt64 PaddedElements = 0;
        /// <summary>块数（也是块和个数）。</summary>
        UInt64 Groups = 0;
        /// <summary>块和回看层数。</summary>
        UInt32 LookbackLevels = 0;
        /// <summary>块和临时缓冲字节数（16 字节对齐）。</summary>
        UInt64 TempBytes = 0;
        /// <summary>是否需要跨块回看。</summary>
        bool RequiresLookback = false;
    };

    /// <summary>规划前缀扫描（Blelloch 风格的分块 + 回看）。</summary>
    [[nodiscard]] constexpr ScanPlan PlanScan(UInt64 elements, UInt32 threadsPerGroup,
                                               UInt32 itemsPerThread) noexcept
    {
        ScanPlan plan;
        plan.Elements = elements;
        const UInt64 capacity = static_cast<UInt64>(threadsPerGroup) * itemsPerThread;
        if (elements == 0 || capacity == 0)
        {
            plan.TempBytes = RoundUp(4, 16);
            return plan;
        }
        plan.PaddedElements = RoundUp(elements, capacity);
        plan.Groups = plan.PaddedElements / capacity;
        plan.LookbackLevels = ReductionLevels(plan.Groups);
        plan.TempBytes = RoundUp(plan.Groups * 4, 16);
        plan.RequiresLookback = plan.Groups > 1;
        return plan;
    }

    /// <summary>直方图规划：共享内存是否放得下所有桶。</summary>
    struct HistogramPlan final
    {
        /// <summary>桶数。</summary>
        UInt32 Bins = 0;
        /// <summary>线程组数。</summary>
        UInt32 Groups = 0;
        /// <summary>每组共享内存字节数。</summary>
        UInt64 SharedBytesPerGroup = 0;
        /// <summary>是否满足共享内存上限。</summary>
        bool FitsSharedMemory = false;
    };

    /// <summary>规划共享内存直方图。</summary>
    [[nodiscard]] constexpr HistogramPlan PlanHistogram(UInt32 bins, UInt32 groups,
                                                         UInt64 sharedBytesLimit) noexcept
    {
        HistogramPlan plan;
        plan.Bins = bins;
        plan.Groups = groups;
        plan.SharedBytesPerGroup = RoundUp(static_cast<UInt64>(bins) * 4, 16);
        plan.FitsSharedMemory = (plan.SharedBytesPerGroup <= sharedBytesLimit);
        return plan;
    }

    // ========================================================================
    //  //  ASL/Graphics/Compute/KernelGraph.h
    //  //  GPU 内核依赖图：读写集推导 RAW / WAR / WAW、拓扑排序、环检测、屏障计数
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  一帧计算通常由多个 pass 组成，pass 之间通过 UAV/SSBO 传递中间结果。手写
    //  //  顺序容易漏掉 WAR（读后写）依赖，或者多插了无用的屏障。本模块把 pass 的
    //  //  读/写资源位掩码作为唯一输入，推导依赖边并给出确定性的拓扑序与屏障数。
    //  //  纯描述、零分配、constexpr 无关（运行时构建，无 GPU 调用）。
    //  //
    //  //  依赖规则（i 必须排在 j 之前）
    //  //  * RAW：writes(i) & reads(j)
    //  //  * WAW：writes(i) & writes(j)
    //  //  * WAR：reads(i) & writes(j)
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空图拓扑序为空且成功；成环时 BuildOrder 返回 false 且不改写输出；
    //  //  资源位掩码只有低 8 位有效，超出部分会被截断。
    // ========================================================================


    /// <summary>内核依赖图。</summary>
    class KernelGraph final
    {
    public:
        /// <summary>有效资源位数。</summary>
        static constexpr UInt32 ResourceBits = 8;

    private:
        /// <summary>一个 pass 的读写集。</summary>
        struct Pass
        {
            /// <summary>名字。</summary>
            String Name;
            /// <summary>读取资源掩码。</summary>
            UInt32 Reads = 0;
            /// <summary>写入资源掩码。</summary>
            UInt32 Writes = 0;
        };

        /// <summary>pass 列表。</summary>
        std::vector<Pass> passes_;
        /// <summary>名字索引。</summary>
        std::map<std::string, SizeType> index_;

        /// <summary>构建邻接表。</summary>
        [[nodiscard]] std::vector<std::vector<SizeType>> BuildEdges() const
        {
            const SizeType count = passes_.size();
            std::vector<std::vector<SizeType>> adjacency(count);
            for (SizeType i = 0; i < count; ++i)
            {
                for (SizeType j = 0; j < count; ++j)
                {
                    if (i == j) { continue; }
                    const UInt32 readI = passes_[i].Reads;
                    const UInt32 writeI = passes_[i].Writes;
                    const UInt32 readJ = passes_[j].Reads;
                    const UInt32 writeJ = passes_[j].Writes;
                    // RAW / WAW 是真正的数据依赖，两种顺序都要建边（用于发现
                    // "先读后写"这类逆序错误）；WAR 只在程序序 i<j 时建边——
                    // 否则"p0 写 X、p1 读 X"会同时产生 p0→p1（RAW）与 p1→p0
                    // （WAR），把正常的生产者-消费者链误判成环。
                    const bool hazard = (writeI & readJ) != 0
                        || (writeI & writeJ) != 0
                        || (i < j && (readI & writeJ) != 0);
                    if (hazard) { adjacency[i].push_back(j); }
                }
            }
            return adjacency;
        }

    public:
        /// <summary>构造 <c>KernelGraph</c>：按参数初始化实例。</summary>
        KernelGraph() = default;

        /// <summary>添加 pass；名字重复或为空返回 false。</summary>
        [[nodiscard]] bool AddPass(StringView name, UInt32 reads, UInt32 writes)
        {
            if (name.Length() == 0) { return false; }
            const std::string key(name.Data(), name.Length());
            if (index_.find(key) != index_.end()) { return false; }
            Pass pass;
            pass.Name = String(name.Data(), name.Length());
            pass.Reads = reads & ((1u << ResourceBits) - 1u);
            pass.Writes = writes & ((1u << ResourceBits) - 1u);
            index_.emplace(key, passes_.size());
            passes_.push_back(std::move(pass));
            return true;
        }

        /// <summary>pass 数。</summary>
        [[nodiscard]] SizeType PassCount() const noexcept { return passes_.size(); }

        /// <summary>第 index 个 pass 的读掩码（越界返回 0）。</summary>
        [[nodiscard]] UInt32 ReadsOf(SizeType index) const noexcept
        {
            return (index < passes_.size()) ? passes_[index].Reads : 0;
        }

        /// <summary>第 index 个 pass 的写掩码（越界返回 0）。</summary>
        [[nodiscard]] UInt32 WritesOf(SizeType index) const noexcept
        {
            return (index < passes_.size()) ? passes_[index].Writes : 0;
        }

        /// <summary>是否存在环。</summary>
        [[nodiscard]] bool HasCycle() const
        {
            std::vector<SizeType> order;
            return !BuildOrder(order);
        }

        /// <summary>拓扑排序；成环返回 false 且不改写 output。</summary>
        [[nodiscard]] bool BuildOrder(std::vector<SizeType>& output) const
        {
            const SizeType count = passes_.size();
            const auto adjacency = BuildEdges();
            std::vector<SizeType> indegree(count, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                for (const SizeType next : adjacency[i]) { ++indegree[next]; }
            }
            std::set<SizeType> ready;
            for (SizeType i = 0; i < count; ++i)
            {
                if (indegree[i] == 0) { ready.insert(i); }
            }
            std::vector<SizeType> ordered;
            ordered.reserve(count);
            while (!ready.empty())
            {
                const SizeType current = *ready.begin();
                ready.erase(ready.begin());
                ordered.push_back(current);
                for (const SizeType next : adjacency[current])
                {
                    --indegree[next];
                    if (indegree[next] == 0) { ready.insert(next); }
                }
            }
            if (ordered.size() != count) { return false; }
            output = std::move(ordered);
            return true;
        }

        /// <summary>按给定顺序，相邻 pass 之间需要屏障的次数。</summary>
        [[nodiscard]] SizeType BarrierCount(const std::vector<SizeType>& order) const
        {
            SizeType count = 0;
            for (SizeType i = 0; i + 1 < order.size(); ++i)
            {
                const SizeType current = order[i];
                const SizeType next = order[i + 1];
                if (current >= passes_.size() || next >= passes_.size()) { continue; }
                const UInt32 written = passes_[current].Writes;
                const UInt32 touched = passes_[next].Reads | passes_[next].Writes;
                if ((written & touched) != 0) { ++count; }
            }
            return count;
        }

        /// <summary>清空。</summary>
        void Clear() noexcept
        {
            passes_.clear();
            index_.clear();
        }
    };

    // ========================================================================
    //  //  ASL/Graphics/Compute/ComputeKernelCatalog.h
    //  //  内核目录：按名注册/查找/删除、重复拒绝、稳定变体键与目录指纹
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  一个帧里会用到多个内核（clear / reduce / scan / sort ...），每个内核又带
    //  //  签名键与派发键。把三者放在一起集中登记，可以在派发前一次性校验"名字是否
    //  //  注册过、签名是否对得上"，并用稳定键做编译缓存。本模块只做描述与索引：
    //  //  不编译着色器、不调用图形 API、不持有堆内存。
    //  //
    //  //  规则
    //  //  * 同名内核只允许注册一次；满 16 条时拒绝；
    //  //  * Find / IndexOf 按注册顺序线性查找（规模极小，结果确定）；
    //  //  * 变体键 = FNV-1a(名字 UTF-8 + 签名键 8 字节小端 + 派发键 8 字节小端)；
    //  //  * 目录指纹 = 所有条目按当前顺序拼接后的 FNV-1a 低 32 位。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  名字为空或超过 63 字节时拒绝注册；查找不存在的名字返回 nullptr / -1，
    //  //  变体键返回 0。
    // ========================================================================


    /// <summary>内核目录条目。</summary>
    struct KernelCatalogEntry final
    {
        /// <summary>内核名。</summary>
        String Name;
        /// <summary>签名键（来自 KernelSignature 或自定义哈希）。</summary>
        UInt64 SignatureKey = 0;
        /// <summary>派发键（来自 ComputeDispatch）。</summary>
        UInt64 DispatchKey = 0;
    };

    /// <summary>计算内核目录。</summary>
    class ComputeKernelCatalog final
    {
    public:
        /// <summary>最多条目数。</summary>
        static constexpr SizeType MaximumEntries = 16;
        /// <summary>名字最大字节数。</summary>
        static constexpr SizeType MaximumNameBytes = 63;

    private:
        /// <summary>条目数组。</summary>
        KernelCatalogEntry entries_[MaximumEntries]{};
        /// <summary>实际条目数。</summary>
        SizeType count_ = 0;

        /// <summary>把 64 位值按小端追加到哈希。</summary>
        static void MixUInt64(UInt64& hash, UInt64 value) noexcept
        {
            for (UInt32 i = 0; i < 8; ++i)
            {
                hash ^= (value >> (i * 8)) & 0xFFu;
                hash *= 1099511628211ull;
            }
        }

        /// <summary>把字节序列追加到哈希。</summary>
        static void MixBytes(UInt64& hash, const char* data, SizeType length) noexcept
        {
            for (SizeType i = 0; i < length; ++i)
            {
                hash ^= static_cast<unsigned char>(data[i]);
                hash *= 1099511628211ull;
            }
        }

    public:
        /// <summary>构造 <c>ComputeKernelCatalog</c>：按参数初始化实例。</summary>
        ComputeKernelCatalog() = default;

        /// <summary>注册内核；重名、空名或满表返回 false。</summary>
        [[nodiscard]] bool Register(StringView name, UInt64 signatureKey,
                                     UInt64 dispatchKey) noexcept
        {
            if (name.Length() == 0 || name.Length() > MaximumNameBytes
                || count_ >= MaximumEntries)
            {
                return false;
            }
            if (IndexOf(name) >= 0) { return false; }
            entries_[count_] = KernelCatalogEntry{
                String(name.Data(), name.Length()), signatureKey, dispatchKey};
            ++count_;
            return true;
        }

        /// <summary>按名查找；不存在返回 nullptr。</summary>
        [[nodiscard]] const KernelCatalogEntry* Find(StringView name) const noexcept
        {
            const Int32 index = IndexOf(name);
            return (index >= 0) ? &entries_[static_cast<SizeType>(index)] : nullptr;
        }

        /// <summary>按名取下标；不存在返回 -1。</summary>
        [[nodiscard]] Int32 IndexOf(StringView name) const noexcept
        {
            for (SizeType i = 0; i < count_; ++i)
            {
                const StringView current(entries_[i].Name.Data(),
                                         entries_[i].Name.Length());
                if (current == name) { return static_cast<Int32>(i); }
            }
            return -1;
        }

        /// <summary>条目数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>删除一个内核；不存在返回 false。</summary>
        [[nodiscard]] bool Remove(StringView name) noexcept
        {
            const Int32 index = IndexOf(name);
            if (index < 0) { return false; }
            const SizeType at = static_cast<SizeType>(index);
            for (SizeType i = at; i + 1 < count_; ++i)
            {
                entries_[i] = entries_[i + 1];
            }
            entries_[count_ - 1] = KernelCatalogEntry{};
            --count_;
            return true;
        }

        /// <summary>某内核的变体键（不存在返回 0）。</summary>
        [[nodiscard]] UInt32 VariantKey(StringView name) const noexcept
        {
            const KernelCatalogEntry* entry = Find(name);
            if (entry == nullptr) { return 0; }
            UInt64 hash = 14695981039346656037ull;
            MixBytes(hash, entry->Name.Data(), entry->Name.Length());
            MixUInt64(hash, entry->SignatureKey);
            MixUInt64(hash, entry->DispatchKey);
            return static_cast<UInt32>(hash & 0xFFFFFFFFull);
        }

        /// <summary>目录指纹（空目录也有确定的非零值）。</summary>
        [[nodiscard]] UInt32 Fingerprint() const noexcept
        {
            UInt64 hash = 14695981039346656037ull;
            for (SizeType i = 0; i < count_; ++i)
            {
                const KernelCatalogEntry& entry = entries_[i];
                MixBytes(hash, entry.Name.Data(), entry.Name.Length());
                MixUInt64(hash, entry.SignatureKey & 0xFFFFFFFFull);
                MixUInt64(hash, entry.DispatchKey & 0xFFFFFFFFull);
            }
            return static_cast<UInt32>(hash & 0xFFFFFFFFull);
        }

        /// <summary>清空目录。</summary>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < count_; ++i) { entries_[i] = KernelCatalogEntry{}; }
            count_ = 0;
        }
    };

}  // namespace ASL::Graphics::Compute
