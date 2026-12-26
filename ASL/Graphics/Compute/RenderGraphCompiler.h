#pragma once

// ============================================================================
//  ASL/Graphics/Compute/RenderGraphCompiler.h
//  可扩展渲染图编译器：剔除 / 依赖 / 生命周期 / 别名 / 屏障 / 队列调度
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  FrameGraph 用固定 16 pass / 8 资源的位掩码演示了"顺序 + 生命周期 + 别名"，
//  BarrierPlanner 演示了状态迁移，但两者都受 32 位掩码与固定数组限制。真实
//  帧图动辄上百个 pass、几十个瞬态资源，还要在图形/计算/拷贝队列之间重叠
//  执行。本模块把这条链路做成可扩展版本：
//
//    1. 死 pass 剔除：只保留"产出输出资源"或"有副作用"的 pass 及其上游；
//    2. 精确依赖：读后写、写后写、写后读分别按最后一次写者/读者集合建边，
//       并支持显式 AddDependency 追加人工顺序约束（例如呈现、时间戳）；
//    3. 确定性拓扑序：Kahn + 最小原始下标优先，跨平台结果一致；
//    4. 生命周期与别名：TransientAllocator 复用不重叠的显存区间；
//    5. 屏障序列：每个资源维护当前状态，只在状态变化时产生一条屏障；
//    6. 队列调度：图形/计算/拷贝三条队列按依赖与占用时间重叠，估算 makespan。
//
//  和 FrameGraph 的取舍
//  --------------------------------------------------------------------------
//  * 本模块用 std::vector 存 pass/资源，pass 数不再受 16 限制、资源数不再受
//    32 位掩码限制；代价是每个 pass 的读写集合要显式列出。
//  * 剔除是保守的：多个 pass 写同一资源时全部保留，不做"最后写者"裁剪。
//  * 队列调度是静态估算：按依赖的完成时间与队列占用时间推进，不模拟真实
//    GPU 抢占、带宽与缓存；用于比较方案与发现结构性串行，不替代实测。
//
//  边界
//  --------------------------------------------------------------------------
//  * 资源下标越界、显式依赖成环时 Compile 返回 false；失败时结果可能被部分
//    覆盖，调用方应丢弃并修正输入后重编；
//  * 没有任何 pass 时编译成功，统计全零；
//  * 未被任何保留 pass 触及的资源按 0 字节参与别名规划。
// ============================================================================

#include "../../Core/Types.h"
#include "../../String.h"
#include "ComputeProfiling.h"
#include "ShaderResources.h"

#include <algorithm>
#include <functional>
#include <queue>
#include <utility>
#include <vector>

namespace ASL::Graphics::Compute
{
    /// <summary>执行队列。</summary>
    enum class RenderGraphQueue : UInt8
    {
        /// <summary>图形队列（渲染目标写入）。</summary>
        Graphics = 0,
        /// <summary>计算队列（无序访问写入）。</summary>
        Compute = 1,
        /// <summary>拷贝队列（拷贝源/目标）。</summary>
        Copy = 2
    };

    /// <summary>资源声明。</summary>
    struct RenderGraphResource final
    {
        /// <summary>字节尺寸。</summary>
        UInt64 Size = 0;
        /// <summary>起始对齐（0 视为 1）。</summary>
        UInt64 Alignment = 16;
        /// <summary>是否贯穿整帧（生命周期强制覆盖全部 pass）。</summary>
        bool Persistent = false;
        /// <summary>是否帧输出：写它的 pass 不会被剔除。</summary>
        bool Output = false;
    };

    /// <summary>pass 声明。</summary>
    struct RenderGraphPass final
    {
        /// <summary>名称（仅诊断用）。</summary>
        String Name;
        /// <summary>读取的资源下标。</summary>
        std::vector<UInt32> Reads;
        /// <summary>写入的资源下标。</summary>
        std::vector<UInt32> Writes;
        /// <summary>提交到哪条队列。</summary>
        RenderGraphQueue Queue = RenderGraphQueue::Graphics;
        /// <summary>估算耗时（任意统一单位，仅用于队列调度）。</summary>
        Float64 Cost = 1.0;
        /// <summary>是否有图外副作用（跳过剔除）。</summary>
        bool SideEffect = false;
    };

    /// <summary>一条屏障记录：在 Pass 之前把 Resource 从 Before 迁移到 After。</summary>
    struct RenderGraphBarrier final
    {
        /// <summary>资源下标。</summary>
        UInt32 Resource = 0;
        /// <summary>迁移前状态。</summary>
        ResourceState Before = ResourceState::Common;
        /// <summary>迁移后状态。</summary>
        ResourceState After = ResourceState::Common;
        /// <summary>屏障所属的 pass（在该 pass 之前执行）。</summary>
        UInt32 Pass = 0;
    };

    /// <summary>一个 pass 的调度时间。</summary>
    struct RenderGraphPassTiming final
    {
        /// <summary>开始时间。</summary>
        Float64 Start = 0.0;
        /// <summary>结束时间。</summary>
        Float64 Finish = 0.0;
    };

    /// <summary>编译统计。</summary>
    struct RenderGraphStats final
    {
        /// <summary>输入 pass 数。</summary>
        UInt32 InputPasses = 0;
        /// <summary>保留 pass 数。</summary>
        UInt32 KeptPasses = 0;
        /// <summary>剔除 pass 数。</summary>
        UInt32 CulledPasses = 0;
        /// <summary>屏障数。</summary>
        UInt32 Barriers = 0;
        /// <summary>别名后的峰值字节。</summary>
        UInt64 PeakBytes = 0;
        /// <summary>被保留 pass 触及的资源字节总和。</summary>
        UInt64 TotalBytes = 0;
        /// <summary>别名节省的字节（TotalBytes - PeakBytes）。</summary>
        UInt64 AliasedBytes = 0;
        /// <summary>与其他资源共享偏移的资源个数。</summary>
        UInt32 AliasedResources = 0;
        /// <summary>三队列并行后的估算总时长。</summary>
        Float64 Makespan = 0.0;
        /// <summary>图形队列忙碌时间。</summary>
        Float64 GraphicsBusy = 0.0;
        /// <summary>计算队列忙碌时间。</summary>
        Float64 ComputeBusy = 0.0;
        /// <summary>拷贝队列忙碌时间。</summary>
        Float64 CopyBusy = 0.0;
    };

    /// <summary>可扩展渲染图编译器。</summary>
    class RenderGraphCompiler final
    {
    private:
        std::vector<RenderGraphResource> resources_;
        std::vector<RenderGraphPass> passes_;
        std::vector<std::pair<UInt32, UInt32>> dependencies_;

        std::vector<UInt32> order_;
        std::vector<UInt32> culled_;
        std::vector<RenderGraphBarrier> barriers_;
        std::vector<UInt64> offsets_;
        std::vector<UInt32> firstUse_;
        std::vector<UInt32> lastUse_;
        std::vector<RenderGraphPassTiming> timings_;
        RenderGraphStats stats_;
        bool compiled_ = false;

        /// <summary>失败并写错误文本。</summary>
        static bool Fail(String* error, const char* message)
        {
            if (error != nullptr) { *error = String(message); }
            return false;
        }

        /// <summary>读操作需要的状态。</summary>
        static ResourceState ReadStateOf(RenderGraphQueue queue) noexcept
        {
            return (queue == RenderGraphQueue::Copy) ? ResourceState::CopySource
                                                     : ResourceState::ShaderRead;
        }

        /// <summary>写操作需要的状态。</summary>
        static ResourceState WriteStateOf(RenderGraphQueue queue) noexcept
        {
            switch (queue)
            {
            case RenderGraphQueue::Compute: return ResourceState::UnorderedAccess;
            case RenderGraphQueue::Copy: return ResourceState::CopyDest;
            default: return ResourceState::RenderTarget;
            }
        }

    public:
        /// <summary>构造 <c>RenderGraphCompiler</c>：按参数初始化实例。</summary>
        RenderGraphCompiler() = default;

        /// <summary>添加资源。</summary>
        /// <param name="resource">资源声明。</param>
        /// <returns>资源下标。</returns>
        UInt32 AddResource(RenderGraphResource resource)
        {
            resources_.push_back(resource);
            compiled_ = false;
            return static_cast<UInt32>(resources_.size() - 1);
        }

        /// <summary>添加 pass。</summary>
        /// <param name="pass">pass 声明。</param>
        /// <returns>pass 下标。</returns>
        UInt32 AddPass(RenderGraphPass pass)
        {
            passes_.push_back(std::move(pass));
            compiled_ = false;
            return static_cast<UInt32>(passes_.size() - 1);
        }

        /// <summary>添加显式顺序约束：before 必须在 after 之前执行。</summary>
        /// <param name="before">先执行的 pass 下标。</param>
        /// <param name="after">后执行的 pass 下标。</param>
        /// <remarks>只在两个 pass 都被保留时生效；与资源依赖一起参与拓扑排序。</remarks>
        void AddDependency(UInt32 before, UInt32 after)
        {
            dependencies_.push_back({before, after});
            compiled_ = false;
        }

        /// <summary>清空输入与全部编译结果。</summary>
        void Clear() noexcept
        {
            resources_.clear();
            passes_.clear();
            dependencies_.clear();
            order_.clear();
            culled_.clear();
            barriers_.clear();
            offsets_.clear();
            firstUse_.clear();
            lastUse_.clear();
            timings_.clear();
            stats_ = RenderGraphStats{};
            compiled_ = false;
        }

        /// <summary>编译整张图。</summary>
        /// <param name="error">失败原因（可为空）。</param>
        /// <returns>成功返回 true；资源越界或成环返回 false。</returns>
        [[nodiscard]] bool Compile(String* error = nullptr)
        {
            if (error != nullptr) { *error = String(); }
            // 暖缓存：图未变更时重复编译直接命中上次成功结果。
            // 所有修改入口（AddResource/AddPass/AddDependency/Clear）都会
            // 把 compiled_ 置回 false，因此这里不会返回过期结果。
            if (compiled_)
            {
                return true;
            }
            const UInt32 passCount = static_cast<UInt32>(passes_.size());
            const UInt32 resourceCount = static_cast<UInt32>(resources_.size());

            // 0) 下标校验
            for (const RenderGraphPass& pass : passes_)
            {
                for (UInt32 read : pass.Reads)
                {
                    if (read >= resourceCount) { return Fail(error, "read resource out of range"); }
                }
                for (UInt32 write : pass.Writes)
                {
                    if (write >= resourceCount) { return Fail(error, "write resource out of range"); }
                }
            }
            for (const auto& dependency : dependencies_)
            {
                if (dependency.first >= passCount || dependency.second >= passCount)
                {
                    return Fail(error, "dependency pass index out of range");
                }
            }

            // 1) 死 pass 剔除：输出资源与副作用为种子，沿写者反向传播。
            std::vector<std::vector<UInt32>> writers(resourceCount);
            for (UInt32 p = 0; p < passCount; ++p)
            {
                for (UInt32 write : passes_[p].Writes)
                {
                    writers[write].push_back(p);
                }
            }
            std::vector<UInt8> keep(passCount, 0);
            std::vector<UInt32> work;
            work.reserve(passCount);
            const auto markKept = [&](UInt32 p)
            {
                if (keep[p] == 0)
                {
                    keep[p] = 1;
                    work.push_back(p);
                }
            };
            for (UInt32 p = 0; p < passCount; ++p)
            {
                if (passes_[p].SideEffect) { markKept(p); }
            }
            for (UInt32 r = 0; r < resourceCount; ++r)
            {
                if (!resources_[r].Output) { continue; }
                for (UInt32 writer : writers[r]) { markKept(writer); }
            }
            while (!work.empty())
            {
                const UInt32 p = work.back();
                work.pop_back();
                for (UInt32 read : passes_[p].Reads)
                {
                    for (UInt32 writer : writers[read]) { markKept(writer); }
                }
            }

            std::vector<UInt32> kept;
            kept.reserve(passCount);
            culled_.clear();
            for (UInt32 p = 0; p < passCount; ++p)
            {
                if (keep[p] != 0) { kept.push_back(p); }
                else { culled_.push_back(p); }
            }
            const UInt32 keptCount = static_cast<UInt32>(kept.size());

            // 2) 依赖：按原始程序序扫描，记录每个资源最后的写者与写后读者。
            std::vector<std::vector<UInt32>> successors(keptCount);
            std::vector<UInt32> indegree(keptCount, 0);
            std::vector<UInt32> edgeStamp(keptCount, 0);
            std::vector<Int32> lastWriter(resourceCount, -1);
            std::vector<std::vector<UInt32>> readers(resourceCount);
            std::vector<UInt32> positionOf(passCount, 0);
            for (UInt32 i = 0; i < keptCount; ++i) { positionOf[kept[i]] = i; }

            const auto addEdge = [&](UInt32 fromOld, UInt32 toOld)
            {
                if (fromOld == toOld) { return; }
                const UInt32 from = positionOf[fromOld];
                const UInt32 to = positionOf[toOld];
                if (edgeStamp[to] == from + 1) { return; }
                edgeStamp[to] = from + 1;
                successors[from].push_back(to);
                ++indegree[to];
            };

            for (UInt32 old : kept)
            {
                const RenderGraphPass& pass = passes_[old];
                for (UInt32 read : pass.Reads)
                {
                    if (lastWriter[read] >= 0) { addEdge(static_cast<UInt32>(lastWriter[read]), old); }
                }
                for (UInt32 read : pass.Reads)
                {
                    bool already = false;
                    for (UInt32 reader : readers[read])
                    {
                        if (reader == old) { already = true; break; }
                    }
                    if (!already) { readers[read].push_back(old); }
                }
                for (UInt32 write : pass.Writes)
                {
                    if (lastWriter[write] >= 0)
                    {
                        addEdge(static_cast<UInt32>(lastWriter[write]), old);
                    }
                    for (UInt32 reader : readers[write])
                    {
                        addEdge(reader, old);
                    }
                    readers[write].clear();
                    lastWriter[write] = static_cast<Int32>(old);
                }
            }

            // 显式顺序约束：只在两端都被保留时参与拓扑排序。
            for (const auto& dependency : dependencies_)
            {
                if (keep[dependency.first] != 0 && keep[dependency.second] != 0)
                {
                    addEdge(dependency.first, dependency.second);
                }
            }

            // 3) 确定性拓扑序：Kahn + 最小原始下标优先。
            std::priority_queue<UInt32, std::vector<UInt32>, std::greater<UInt32>> ready;
            for (UInt32 i = 0; i < keptCount; ++i)
            {
                if (indegree[i] == 0) { ready.push(i); }
            }
            order_.clear();
            order_.reserve(keptCount);
            while (!ready.empty())
            {
                const UInt32 current = ready.top();
                ready.pop();
                order_.push_back(kept[current]);
                for (UInt32 next : successors[current])
                {
                    if (--indegree[next] == 0) { ready.push(next); }
                }
            }
            if (order_.size() != keptCount)
            {
                return Fail(error, "render graph contains a cycle");
            }

            // 4) 生命周期：按执行序扫描一次，访问到即更新首末位置。
            firstUse_.assign(resourceCount, 0xFFFFFFFFu);
            lastUse_.assign(resourceCount, 0);
            std::vector<UInt8> touched(resourceCount, 0);
            for (UInt32 position = 0; position < keptCount; ++position)
            {
                const RenderGraphPass& pass = passes_[order_[position]];
                for (UInt32 read : pass.Reads)
                {
                    touched[read] = 1;
                    if (position < firstUse_[read]) { firstUse_[read] = position; }
                    if (position > lastUse_[read]) { lastUse_[read] = position; }
                }
                for (UInt32 write : pass.Writes)
                {
                    touched[write] = 1;
                    if (position < firstUse_[write]) { firstUse_[write] = position; }
                    if (position > lastUse_[write]) { lastUse_[write] = position; }
                }
            }
            for (UInt32 r = 0; r < resourceCount; ++r)
            {
                if (firstUse_[r] == 0xFFFFFFFFu) { firstUse_[r] = 0; lastUse_[r] = 0; }
                if (resources_[r].Persistent && keptCount != 0)
                {
                    firstUse_[r] = 0;
                    lastUse_[r] = keptCount - 1;
                }
            }

            // 5) 别名规划
            std::vector<TransientResource> transients(resourceCount);
            UInt64 totalBytes = 0;
            for (UInt32 r = 0; r < resourceCount; ++r)
            {
                transients[r].Size = (touched[r] != 0) ? resources_[r].Size : 0;
                transients[r].Alignment = resources_[r].Alignment;
                transients[r].FirstUse = firstUse_[r];
                transients[r].LastUse = lastUse_[r];
                totalBytes += transients[r].Size;
            }
            offsets_.assign(resourceCount, 0);
            const UInt64 peakBytes = TransientAllocator::Plan(
                transients.data(), transients.size(), offsets_.data());

            // 6) 屏障序列：逐 pass、逐资源比较当前状态与目标状态。
            std::vector<ResourceState> state(resourceCount, ResourceState::Common);
            barriers_.clear();
            for (UInt32 old : order_)
            {
                const RenderGraphPass& pass = passes_[old];
                const ResourceState readState = ReadStateOf(pass.Queue);
                const ResourceState writeState = WriteStateOf(pass.Queue);
                for (UInt32 read : pass.Reads)
                {
                    bool written = false;
                    for (UInt32 write : pass.Writes)
                    {
                        if (write == read) { written = true; break; }
                    }
                    const ResourceState target = written ? writeState : readState;
                    if (state[read] == target) { continue; }
                    barriers_.push_back(RenderGraphBarrier{
                        read, state[read], target, old});
                    state[read] = target;
                }
                for (UInt32 write : pass.Writes)
                {
                    bool alsoRead = false;
                    for (UInt32 read : pass.Reads)
                    {
                        if (read == write) { alsoRead = true; break; }
                    }
                    if (alsoRead) { continue; }   // 已在读循环里迁移到写状态
                    if (state[write] == writeState) { continue; }
                    barriers_.push_back(RenderGraphBarrier{
                        write, state[write], writeState, old});
                    state[write] = writeState;
                }
            }

            // 7) 队列调度：依赖完成时间与队列空闲时间取最大值。
            timings_.assign(passCount, RenderGraphPassTiming{});
            std::vector<Float64> readyTime(keptCount, 0.0);
            Float64 queueFree[3] = {0.0, 0.0, 0.0};
            Float64 busy[3] = {0.0, 0.0, 0.0};
            Float64 makespan = 0.0;
            for (UInt32 old : order_)
            {
                const UInt32 position = positionOf[old];
                const RenderGraphPass& pass = passes_[old];
                const UInt32 queueIndex = static_cast<UInt32>(pass.Queue);
                const Float64 start = std::max(readyTime[position], queueFree[queueIndex]);
                const Float64 cost = (pass.Cost > 0.0) ? pass.Cost : 0.0;
                const Float64 finish = start + cost;
                timings_[old].Start = start;
                timings_[old].Finish = finish;
                queueFree[queueIndex] = finish;
                busy[queueIndex] += cost;
                if (finish > makespan) { makespan = finish; }
                for (UInt32 next : successors[position])
                {
                    if (finish > readyTime[next]) { readyTime[next] = finish; }
                }
            }

            // 8) 统计
            UInt32 aliasedResources = 0;
            for (UInt32 r = 0; r < resourceCount; ++r)
            {
                if (transients[r].Size == 0) { continue; }
                for (UInt32 other = 0; other < r; ++other)
                {
                    if (transients[other].Size == 0) { continue; }
                    if (offsets_[other] == offsets_[r]) { ++aliasedResources; break; }
                }
            }
            RenderGraphStats stats;
            stats.InputPasses = passCount;
            stats.KeptPasses = keptCount;
            stats.CulledPasses = passCount - keptCount;
            stats.Barriers = static_cast<UInt32>(barriers_.size());
            stats.PeakBytes = peakBytes;
            stats.TotalBytes = totalBytes;
            stats.AliasedBytes = (totalBytes > peakBytes) ? (totalBytes - peakBytes) : 0;
            stats.AliasedResources = aliasedResources;
            stats.Makespan = makespan;
            stats.GraphicsBusy = busy[0];
            stats.ComputeBusy = busy[1];
            stats.CopyBusy = busy[2];
            stats_ = stats;
            compiled_ = true;
            return true;
        }

        /// <summary>是否已有成功编译结果。</summary>
        /// <returns>编译成功返回 true。</returns>
        [[nodiscard]] bool IsCompiled() const noexcept { return compiled_; }
        /// <summary>执行顺序（保留 pass 的原始下标）。</summary>
        /// <returns>拓扑序列表。</returns>
        [[nodiscard]] const std::vector<UInt32>& ExecutionOrder() const noexcept { return order_; }
        /// <summary>被剔除的 pass 下标。</summary>
        /// <returns>剔除列表。</returns>
        [[nodiscard]] const std::vector<UInt32>& CulledPasses() const noexcept { return culled_; }
        /// <summary>屏障序列。</summary>
        /// <returns>按执行顺序排列的屏障。</returns>
        [[nodiscard]] const std::vector<RenderGraphBarrier>& Barriers() const noexcept { return barriers_; }
        /// <summary>资源别名偏移。</summary>
        /// <returns>与资源下标对应的偏移。</returns>
        [[nodiscard]] const std::vector<UInt64>& Offsets() const noexcept { return offsets_; }
        /// <summary>资源首次使用位置。</summary>
        /// <returns>与资源下标对应的位置。</returns>
        [[nodiscard]] const std::vector<UInt32>& FirstUse() const noexcept { return firstUse_; }
        /// <summary>资源最后使用位置。</summary>
        /// <returns>与资源下标对应的位置。</returns>
        [[nodiscard]] const std::vector<UInt32>& LastUse() const noexcept { return lastUse_; }
        /// <summary>每个 pass 的调度时间（按原始下标）。</summary>
        /// <returns>时间表。</returns>
        [[nodiscard]] const std::vector<RenderGraphPassTiming>& Timings() const noexcept { return timings_; }
        /// <summary>编译统计。</summary>
        /// <returns>统计快照。</returns>
        [[nodiscard]] const RenderGraphStats& Stats() const noexcept { return stats_; }
        /// <summary>输入 pass 数。</summary>
        /// <returns>pass 数量。</returns>
        [[nodiscard]] UInt32 PassCount() const noexcept
        {
            return static_cast<UInt32>(passes_.size());
        }
        /// <summary>输入资源数。</summary>
        /// <returns>资源数量。</returns>
        [[nodiscard]] UInt32 ResourceCount() const noexcept
        {
            return static_cast<UInt32>(resources_.size());
        }
    };
}  // namespace ASL::Graphics::Compute
