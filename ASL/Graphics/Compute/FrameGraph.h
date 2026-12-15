#pragma once

// ============================================================================
//  ASL/Graphics/Compute/FrameGraph.h
//  帧图编译：一次算出执行顺序、资源生命周期、别名偏移与屏障数
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  KernelGraph 只管依赖顺序，ResourceAliasing 只管生命周期复用，二者之间还
//  差一步：**从 pass 的读写掩码推出每个资源的首次/最后使用，再交给别名分配**。
//  本模块把这条链路串起来，Compile() 一次得到：
//  * 拓扑序（Kahn，同层按注册序，保证确定性）；
//  * 每个资源的 [FirstUse, LastUse]（常驻资源视为贯穿整帧）；
//  * 别名偏移与 16 字节收尾的峰值显存；
//  * 相邻 pass 之间的屏障数（写集合与下一 pass 的读写集合相交即需要）。
//
//  边界
//  --------------------------------------------------------------------------
//  成环时 Compile() 返回 false 且不清空上一次结果（调用方应丢弃）；
//  未被任何 pass 触及的资源生命周期记为 [0, 0]；pass 数为 0 时 compile 成功、
//  峰值为 0。
// ============================================================================

#include "../../Core/Types.h"
#include "ResourceAliasing.h"

namespace ASL::Graphics::Compute
{
    /// <summary>帧图编译器。</summary>
    class FrameGraph final
    {
    public:
        /// <summary>最大 pass 数。</summary>
        static constexpr UInt32 MaximumPasses = 16;
        /// <summary>最大资源数（受 32 位掩码限制，这里取 8 便于表述）。</summary>
        static constexpr UInt32 MaximumResources = 8;
        /// <summary>无效索引。</summary>
        static constexpr Int32 InvalidIndex = -1;

    private:
        /// <summary>一个 pass 定义。</summary>
        struct PassDefinition final
        {
            /// <summary>读取资源掩码。</summary>
            UInt32 Reads = 0;
            /// <summary>写入资源掩码。</summary>
            UInt32 Writes = 0;
        };

        /// <summary>一个资源定义。</summary>
        struct ResourceDefinition final
        {
            /// <summary>字节尺寸。</summary>
            UInt64 Size = 0;
            /// <summary>对齐。</summary>
            UInt64 Alignment = 16;
            /// <summary>是否贯穿整帧。</summary>
            bool Persistent = false;
        };

        /// <summary>pass 列表。</summary>
        PassDefinition passes_[MaximumPasses]{};
        /// <summary>pass 数。</summary>
        UInt32 passCount_ = 0;
        /// <summary>资源列表。</summary>
        ResourceDefinition resources_[MaximumResources]{};
        /// <summary>资源数。</summary>
        UInt32 resourceCount_ = 0;

        /// <summary>编译结果。</summary>
        UInt32 order_[MaximumPasses]{};
        /// <summary>排序后的 pass 数。</summary>
        UInt32 orderCount_ = 0;
        /// <summary>每资源首次使用。</summary>
        UInt32 firstUse_[MaximumResources]{};
        /// <summary>每资源最后使用。</summary>
        UInt32 lastUse_[MaximumResources]{};
        /// <summary>别名偏移。</summary>
        UInt64 offsets_[MaximumResources]{};
        /// <summary>峰值字节。</summary>
        UInt64 peakBytes_ = 0;
        /// <summary>屏障数。</summary>
        UInt32 barrierCount_ = 0;
        /// <summary>是否编译成功。</summary>
        bool compiled_ = false;

        /// <summary>两个 pass 之间是否存在冒险。</summary>
        [[nodiscard]] bool HasHazard(UInt32 left, UInt32 right) const noexcept
        {
            const UInt32 readLeft = passes_[left].Reads;
            const UInt32 writeLeft = passes_[left].Writes;
            const UInt32 readRight = passes_[right].Reads;
            const UInt32 writeRight = passes_[right].Writes;
            // 同 KernelGraph：WAR 只在程序序 left<right 时建边，
            // 否则"先生产后消费"会被误判成环。
            return (writeLeft & readRight) != 0
                || (writeLeft & writeRight) != 0
                || (left < right && (readLeft & writeRight) != 0);
        }

    public:
        /// <summary>构造 <c>FrameGraph</c>：按参数初始化实例。</summary>
        FrameGraph() = default;

        /// <summary>添加资源，返回索引；超限返回 InvalidIndex。</summary>
        [[nodiscard]] Int32 AddResource(UInt64 size, UInt64 alignment = 16,
                                         bool persistent = false) noexcept
        {
            if (resourceCount_ >= MaximumResources) { return InvalidIndex; }
            resources_[resourceCount_] = ResourceDefinition{
                size, (alignment == 0) ? 1 : alignment, persistent};
            return static_cast<Int32>(resourceCount_++);
        }

        /// <summary>添加 pass，返回索引；超限返回 InvalidIndex。</summary>
        [[nodiscard]] Int32 AddPass(UInt32 reads, UInt32 writes) noexcept
        {
            if (passCount_ >= MaximumPasses) { return InvalidIndex; }
            passes_[passCount_] = PassDefinition{reads, writes};
            return static_cast<Int32>(passCount_++);
        }

        /// <summary>编译；成环返回 false。</summary>
        [[nodiscard]] bool Compile() noexcept
        {
            const UInt32 count = passCount_;
            // 1) 入度与邻接（按需现算，避免额外存储）
            UInt32 indegree[MaximumPasses]{};
            for (UInt32 i = 0; i < count; ++i)
            {
                for (UInt32 j = 0; j < count; ++j)
                {
                    if (i == j) { continue; }
                    if (HasHazard(i, j)) { ++indegree[j]; }
                }
            }
            // 2) Kahn，同层取最小索引
            bool visited[MaximumPasses]{};
            UInt32 ordered = 0;
            while (ordered < count)
            {
                UInt32 pick = MaximumPasses;
                for (UInt32 i = 0; i < count; ++i)
                {
                    if (!visited[i] && indegree[i] == 0) { pick = i; break; }
                }
                if (pick == MaximumPasses) { break; }   // 成环
                visited[pick] = true;
                order_[ordered++] = pick;
                for (UInt32 j = 0; j < count; ++j)
                {
                    if (visited[j] || j == pick) { continue; }
                    if (HasHazard(pick, j)) { --indegree[j]; }
                }
            }
            if (ordered != count) { return false; }
            orderCount_ = ordered;

            // 3) 生命周期：只看该资源被哪些 pass 触及
            for (UInt32 resource = 0; resource < resourceCount_; ++resource)
            {
                UInt32 first = 0xFFFFFFFFu;
                UInt32 last = 0;
                const UInt32 mask = 1u << resource;
                for (UInt32 position = 0; position < orderCount_; ++position)
                {
                    const PassDefinition& pass = passes_[order_[position]];
                    if (((pass.Reads | pass.Writes) & mask) == 0) { continue; }
                    if (position < first) { first = position; }
                    if (position > last) { last = position; }
                }
                if (resources_[resource].Persistent && orderCount_ != 0)
                {
                    first = 0;
                    last = orderCount_ - 1;
                }
                else if (first == 0xFFFFFFFFu)
                {
                    first = 0;
                    last = 0;
                }
                firstUse_[resource] = first;
                lastUse_[resource] = last;
            }

            // 4) 别名偏移与峰值
            TransientResource transient[MaximumResources]{};
            for (UInt32 resource = 0; resource < resourceCount_; ++resource)
            {
                transient[resource].Size = resources_[resource].Size;
                transient[resource].Alignment = resources_[resource].Alignment;
                transient[resource].FirstUse = firstUse_[resource];
                transient[resource].LastUse = lastUse_[resource];
            }
            peakBytes_ = TransientAllocator::Plan(transient, resourceCount_, offsets_);

            // 5) 屏障：相邻 pass 的写集合与下一个 pass 的读写集合相交
            UInt32 barriers = 0;
            for (UInt32 position = 0; position + 1 < orderCount_; ++position)
            {
                const UInt32 written = passes_[order_[position]].Writes;
                const UInt32 touched = passes_[order_[position + 1]].Reads
                    | passes_[order_[position + 1]].Writes;
                if ((written & touched) != 0) { ++barriers; }
            }
            barrierCount_ = barriers;
            compiled_ = true;
            return true;
        }

        /// <summary>pass 数。</summary>
        [[nodiscard]] UInt32 PassCount() const noexcept { return passCount_; }
        /// <summary>资源数。</summary>
        [[nodiscard]] UInt32 ResourceCount() const noexcept { return resourceCount_; }
        /// <summary>是否已成功编译。</summary>
        [[nodiscard]] bool IsCompiled() const noexcept { return compiled_; }
        /// <summary>屏障数。</summary>
        [[nodiscard]] UInt32 BarrierCount() const noexcept { return barrierCount_; }
        /// <summary>峰值字节。</summary>
        [[nodiscard]] UInt64 PeakBytes() const noexcept { return peakBytes_; }

        /// <summary>序中第 position 位的 pass 索引（越界返回 0）。</summary>
        [[nodiscard]] UInt32 OrderAt(UInt32 position) const noexcept
        {
            return (position < orderCount_) ? order_[position] : 0;
        }
        /// <summary>资源偏移（越界返回 0）。</summary>
        [[nodiscard]] UInt64 OffsetOf(UInt32 resource) const noexcept
        {
            return (resource < resourceCount_) ? offsets_[resource] : 0;
        }
        /// <summary>资源首次使用（越界返回 0）。</summary>
        [[nodiscard]] UInt32 FirstUse(UInt32 resource) const noexcept
        {
            return (resource < resourceCount_) ? firstUse_[resource] : 0;
        }
        /// <summary>资源最后使用（越界返回 0）。</summary>
        [[nodiscard]] UInt32 LastUse(UInt32 resource) const noexcept
        {
            return (resource < resourceCount_) ? lastUse_[resource] : 0;
        }

        /// <summary>清空图与结果。</summary>
        void Clear() noexcept
        {
            passCount_ = 0;
            resourceCount_ = 0;
            orderCount_ = 0;
            peakBytes_ = 0;
            barrierCount_ = 0;
            compiled_ = false;
        }
    };
}  // namespace ASL::Graphics::Compute
