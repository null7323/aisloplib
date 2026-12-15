#pragma once

/// <summary>
/// ASL/Net/Http/Http2Priority.h —— HTTP/2 依赖树（PRIORITY）的数据结构与权重调度器。
/// </summary>
/// <remarks>
/// <para>
/// 为什么存在本模块：Http2Connection.h 已明确把 PRIORITY（RFC 9113 §5.3 / §6.3）列为未实现的留白。
/// 本类**只**维护"依赖关系 + 权重"这两件事：把 PRIORITY 帧中的依赖字段抽象成一棵树，
/// 并提供一个确定性的加权轮询入口；它不解析帧字节、不改连接状态机、不做网络 I/O。
/// </para>
/// <para>
/// 为什么把 root 设计成虚拟节点：RFC 9113 §5.3.1 规定所有流最终都依赖于 stream 0（连接），
/// 但 stream 0 不是一条真实的流，也没有自己的 PRIORITY 帧。因此这里把 root 当作一个
/// 永远存在、权重为 DefaultWeight(16)、父节点为 0 的**虚拟根**：它不进入 nodes 映射，
/// 所以新树的 NodeCount()==0；查询接口（WeightOf/ChildrenOf/Height）对它做特判，
/// 让调用方可以像对待普通节点一样调度根的直接子节点。
/// </para>
/// <para>
/// 为什么禁止环：RFC 9113 §5.3.1 要求 PRIORITY 帧不得在依赖树中形成环，否则流的依赖关系
/// 自相矛盾、调度无法收敛。SetNode 在任何改动发生之前沿 parentId 的祖先链向上走，
/// 一旦遇到 streamId 就拒绝整个操作（保证"失败即零改动"）。
/// </para>
/// <para>
/// 为什么用加权轮询而不是随机：HTTP/2 的调度要求"相同权重、相同依赖的流获得成比例的机会"
/// （RFC 9113 §5.3.2），且实现应当可复现以便测试。这里采用类似 deficit round-robin 的
/// 信用（credit）算法：每个子节点维护一份浮点 credit，每轮增加自身权重、选出 credit 最大者
/// 并扣除子节点总权重；确定性来自"按 streamId 升序遍历 + 严格大于才替换最优"，没有随机数。
/// </para>
/// </remarks>

#include "../../Core/Types.h"
#include "../../Collections/List.h"

#include <unordered_map>
#include <vector>
#include <algorithm>
#include <cmath>

namespace ASL::Net::Http
{
    namespace Implementation
    {
        /// <summary>PRIORITY 帧权重字段的合法下界（RFC 9113 §6.3：1..256）。</summary>
        inline constexpr UInt32 H2PriorityMinWeight = 1;

        /// <summary>PRIORITY 帧权重字段的合法上界（RFC 9113 §6.3：1..256）。</summary>
        inline constexpr UInt32 H2PriorityMaxWeight = 256;

        /// <summary>Height() 迭代 DFS 使用的栈帧：显式保存深度，避免深树递归爆栈。</summary>
        struct PriorityTraversalFrame final
        {
            /// <summary>字段 <c>StreamId</c>：保存所属类型的状态。</summary>
            UInt32 StreamId = 0;
            /// <summary>字段 <c>Depth</c>：保存所属类型的状态。</summary>
            SizeType Depth = 0;
        };
    }

    /// <summary>
    /// HTTP/2 流依赖树：维护 PRIORITY 帧表达的父子（依赖）关系与权重，并提供加权调度。
    /// </summary>
    /// <remarks>
    /// 为什么用 unordered_map 而不是连续数组：流 ID 是稀疏且无界的 31 位整数（RFC 9113 §4.1），
    /// 按 ID 开数组会浪费巨大内存；哈希表让 Contains/TryGet/ParentOf 等查询保持平均 O(1)。
    /// 子节点列表另存一份升序 vector，既满足 ChildrenOf 的升序契约，也让 DRR 的遍历顺序固定。
    /// </remarks>
    class Http2PriorityTree final
    {
    public:
        /// <summary>虚拟根节点 streamId；RFC 9113 §5.3.1 中连接本身用 0 表示。</summary>
        static constexpr UInt32 RootStreamId = 0;

        /// <summary>未显式指定时的默认权重，与 RFC 9113 §5.3.2 的默认值 16 一致。</summary>
        static constexpr UInt32 DefaultWeight = 16;

        /// <summary>一个依赖树节点的快照（对应 PRIORITY 帧的四个依赖字段，RFC 9113 §6.3）。</summary>
        struct Node final
        {
            /// <summary>本节点的 streamId（0 保留给虚拟根，不会出现在树存储中）。</summary>
            UInt32 StreamId = 0;

            /// <summary>父节点（依赖目标）的 streamId；0 表示直接依赖连接（RFC 9113 §5.3.1）。</summary>
            UInt32 ParentId = RootStreamId;

            /// <summary>相对同父兄弟的权重，合法范围 1..256（RFC 9113 §5.3.2 / §6.3）。</summary>
            UInt32 Weight = DefaultWeight;

            /// <summary>是否以独占方式设置：见 SetNode 的 exclusive 语义（RFC 9113 §5.3.3 / §6.3）。</summary>
            bool Exclusive = false;
        };

        /// <summary>
        /// 插入或更新一个依赖节点；父节点不存在时按默认权重自动创建（root 除外）。
        /// </summary>
        /// <param name="streamId">目标流 ID，不能为 0（0 保留给虚拟根）。</param>
        /// <param name="parentId">依赖目标；不存在时自动创建为 root 的直接子节点。</param>
        /// <param name="weight">权重，必须在 1..256（RFC 9113 §6.3）。</param>
        /// <param name="exclusive">为 true 时先执行独占重挂：parent 原先的子节点改挂到 streamId 下。</param>
        /// <returns>参数合法且不形成环时返回 true；否则返回 false 且树保持原样。</returns>
        /// <remarks>
        /// 为什么先做环检测再做任何改动：RFC 9113 §5.3.1 禁止依赖成环；若"改一半才发现环"，
        /// 树会停在非法中间态且难以回滚。这里沿 parentId 的 Parent 链向上走，
        /// 遇到 streamId 即判定会成环并立即返回 false（self-parent 也在此被覆盖）。
        /// 为什么 exclusive 要"先搬孩子再挂自己"：RFC 9113 §5.3.3 / §6.3 规定 EXCLUSIVE 位表示
        /// 目标流原来的所有依赖都变成新流的依赖，新流成为目标流的唯一直接依赖；
        /// 因此在把 streamId 挂到 parentId 前，先把 parentId 的旧子节点整体迁到 streamId 下。
        /// 迁移时若某个旧子节点是 streamId 的祖先，则跳过它——RFC 要求任何情况下都不得制造环，
        /// 这种"兄弟同时是祖先"的病态输入必须被安全地降级为独占失败于该分支，而不是破坏树。
        /// </remarks>
        [[nodiscard]] bool SetNode(UInt32 streamId, UInt32 parentId, UInt32 weight, bool exclusive)
        {
            if (streamId == RootStreamId)
            {
                return false;
            }
            if (weight < Implementation::H2PriorityMinWeight ||
                weight > Implementation::H2PriorityMaxWeight)
            {
                return false;
            }
            if (CreatesCycle(streamId, parentId))
            {
                return false;
            }

            const auto existing = nodes.find(streamId);
            const bool isNew = existing == nodes.end();
            const UInt32 oldParent = isNew ? RootStreamId : existing->second.ParentId;

            /// <summary>父节点不存在时按 RFC 9113 §5.3.1 的默认依赖（root）自动物化。</summary>
            EnsureMaterialized(parentId);

            if (!isNew)
            {
                RemoveChildEntry(oldParent, streamId);
            }

            if (exclusive)
            {
                const std::vector<UInt32> inherited = MutableChildren(parentId);
                for (UInt32 child : inherited)
                {
                    if (child == streamId || IsAncestorOrSelf(child, streamId))
                    {
                        continue;
                    }
                    RemoveChildEntry(parentId, child);
                    const auto childNode = nodes.find(child);
                    if (childNode != nodes.end())
                    {
                        childNode->second.ParentId = streamId;
                    }
                    InsertChildSorted(streamId, child);
                    credits.erase(child);
                }
            }

            if (isNew)
            {
                Node node;
                node.StreamId = streamId;
                node.ParentId = parentId;
                node.Weight = weight;
                node.Exclusive = exclusive;
                nodes.emplace(streamId, node);
            }
            else
            {
                existing->second.ParentId = parentId;
                existing->second.Weight = weight;
                existing->second.Exclusive = exclusive;
            }

            /// <summary>保证自身也有子节点桶，使 ChildCount/ChildrenOf 对叶节点返回 0/空表。</summary>
            (void)MutableChildren(streamId);
            InsertChildSorted(parentId, streamId);
            credits.erase(streamId);
            return true;
        }

        /// <summary>
        /// 删除一个节点；其子节点按 RFC 9113 §5.3.4 重挂到被删节点的父节点。
        /// </summary>
        /// <param name="streamId">要删除的流 ID（0 不可删）。</param>
        /// <returns>节点存在并被删除时返回 true；虚拟根或未知 ID 返回 false。</returns>
        /// <remarks>
        /// 为什么子节点要重挂到父节点而不是一并删除：RFC 9113 §5.3.4 规定依赖被移除时，
        /// 其 dependents 继承被移除节点的依赖目标；否则删除一个中间节点会连带"消失"整棵子树。
        /// 按升序逐个插入新父节点，保持 ChildrenOf 的升序契约（也就是"保持顺序"）。
        /// </remarks>
        [[nodiscard]] bool Remove(UInt32 streamId)
        {
            if (streamId == RootStreamId)
            {
                return false;
            }
            const auto found = nodes.find(streamId);
            if (found == nodes.end())
            {
                return false;
            }

            const UInt32 parentId = found->second.ParentId;
            const auto childrenIt = childLists.find(streamId);
            if (childrenIt != childLists.end())
            {
                const std::vector<UInt32> children = childrenIt->second;
                for (UInt32 child : children)
                {
                    const auto childNode = nodes.find(child);
                    if (childNode != nodes.end())
                    {
                        childNode->second.ParentId = parentId;
                    }
                    InsertChildSorted(parentId, child);
                    credits.erase(child);
                }
            }

            RemoveChildEntry(parentId, streamId);
            nodes.erase(found);
            childLists.erase(streamId);
            credits.erase(streamId);
            return true;
        }

        /// <summary>流是否已物化在树中（虚拟根恒为 true，见类注释）。</summary>
        /// <param name="streamId">流 ID。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(UInt32 streamId) const
        {
            if (streamId == RootStreamId)
            {
                return true;
            }
            return nodes.find(streamId) != nodes.end();
        }

        /// <summary>取节点快照；虚拟根返回合成的 Node{0, 0, 16, false}。</summary>
        /// <param name="streamId">流 ID。</param>
        /// <param name="result">成功时写入节点快照。</param>
        /// <returns>节点存在返回 true，否则返回 false 且不改动 result。</returns>
        [[nodiscard]] bool TryGet(UInt32 streamId, Node& result) const
        {
            if (streamId == RootStreamId)
            {
                result = Node();
                return true;
            }
            const auto found = nodes.find(streamId);
            if (found == nodes.end())
            {
                return false;
            }
            result = found->second;
            return true;
        }

        /// <summary>取父节点 ID；不存在的流按 RFC 9113 §5.3.1 视为依赖 root。</summary>
        /// <param name="streamId">流 ID。</param>
        /// <returns>父节点 ID；不存在返回 RootStreamId。</returns>
        [[nodiscard]] UInt32 ParentOf(UInt32 streamId) const
        {
            if (streamId == RootStreamId)
            {
                return RootStreamId;
            }
            const auto found = nodes.find(streamId);
            return found == nodes.end() ? RootStreamId : found->second.ParentId;
        }

        /// <summary>取权重；虚拟根返回 DefaultWeight(16)，未知流返回 0。</summary>
        /// <param name="streamId">流 ID。</param>
        /// <returns>权重；不存在返回 0。</returns>
        [[nodiscard]] UInt32 WeightOf(UInt32 streamId) const
        {
            if (streamId == RootStreamId)
            {
                return DefaultWeight;
            }
            const auto found = nodes.find(streamId);
            return found == nodes.end() ? 0u : found->second.Weight;
        }

        /// <summary>直接子节点个数（虚拟根返回其直接依赖的流数）。</summary>
        /// <param name="streamId">父节点 ID。</param>
        /// <returns>子节点数量。</returns>
        [[nodiscard]] SizeType ChildCount(UInt32 streamId) const
        {
            const auto found = childLists.find(streamId);
            return found == childLists.end() ? 0u : found->second.size();
        }

        /// <summary>按 streamId 升序列出直接子节点。</summary>
        /// <param name="streamId">父节点 ID。</param>
        /// <returns>升序子节点列表；无子节点时为空。</returns>
        /// <remarks>
        /// 为什么升序：RFC 9113 §5.3.2 不规定兄弟间的先后顺序，但确定性的顺序让调度可复现，
        /// 也让测试可以直接用 [3,5] 这样的序列断言依赖结构。
        /// </remarks>
        [[nodiscard]] Collections::List<UInt32> ChildrenOf(UInt32 streamId) const
        {
            Collections::List<UInt32> result;
            const auto found = childLists.find(streamId);
            if (found == childLists.end())
            {
                return result;
            }
            for (UInt32 child : found->second)
            {
                result.Add(child);
            }
            return result;
        }

        /// <summary>
        /// 从 parentId 的直接子节点中按权重挑出下一个应被调度的 streamId。
        /// </summary>
        /// <param name="parentId">调度组父节点；0 表示调度根的直接子节点。</param>
        /// <returns>被选中的子节点 ID；无子节点返回 0。</returns>
        /// <remarks>
        /// 为什么用 credit（deficit round-robin 变体）：RFC 9113 §5.3.2 要求权重决定资源份额。
        /// 每轮对所有子节点执行 credit += weight，选 credit 最大者，再令其 credit -= 子节点总权重。
        /// 由不变量 credit_i = n*w_i - S*picked_i 可知，长期选中频率 picked_i/n → w_i/S；
        /// 因此权重 256 与 16 的两个节点被选中次数约为 16:1。
        /// 为什么结果可复现：没有随机数；子节点按 streamId 升序存储，且只有"严格大于"才更新最优，
        /// 所以相同树结构与相同调用序列必然得到相同结果。
        /// 为什么用浮点 credit：权重和为整数，但逐轮累加会产生分数级的中间优势，
        /// Float64 足以在 1e4 量级轮次内保持精度且无漂移；&lt;cmath&gt; 为其提供数值语义上的依据。
        /// </remarks>
        [[nodiscard]] UInt32 NextByWeight(UInt32 parentId)
        {
            const auto groupIt = childLists.find(parentId);
            if (groupIt == childLists.end() || groupIt->second.empty())
            {
                return 0;
            }
            const std::vector<UInt32>& group = groupIt->second;

            Float64 totalWeight = 0.0;
            for (UInt32 child : group)
            {
                const auto found = nodes.find(child);
                totalWeight += static_cast<Float64>(found == nodes.end()
                    ? DefaultWeight : found->second.Weight);
            }

            UInt32 winner = 0;
            Float64 bestCredit = 0.0;
            bool haveWinner = false;
            for (UInt32 child : group)
            {
                const auto found = nodes.find(child);
                const UInt32 weight = found == nodes.end() ? DefaultWeight : found->second.Weight;
                Float64& credit = credits[child];
                credit += static_cast<Float64>(weight);
                if (!haveWinner || credit > bestCredit)
                {
                    bestCredit = credit;
                    winner = child;
                    haveWinner = true;
                }
            }

            if (!haveWinner)
            {
                return 0;
            }
            credits[winner] -= totalWeight;
            return winner;
        }

        /// <summary>
        /// 返回树高：虚拟根为 0，其直接子节点为 1，依此类推；空树为 0。
        /// </summary>
        /// <returns>最大节点深度。</returns>
        /// <remarks>
        /// 为什么用迭代 DFS：RFC 9113 §5.3.1 允许任意深度的依赖链，递归实现在数千层深树上会爆栈；
        /// 这里显式维护 (StreamId, Depth) 栈帧。步数上限是一层防御性护栏——SetNode 已保证无环，
        /// 但若外部状态被破坏，它可避免死循环，使 Height 始终可用于"验证无环与收敛"。
        /// </remarks>
        [[nodiscard]] SizeType Height() const noexcept
        {
            if (nodes.empty())
            {
                return 0;
            }

            SizeType best = 0;
            SizeType visitedSteps = 0;
            const SizeType guard = nodes.size() + 1;
            std::vector<Implementation::PriorityTraversalFrame> stack;
            stack.reserve(nodes.size());

            const auto rootChildren = childLists.find(RootStreamId);
            if (rootChildren != childLists.end())
            {
                for (UInt32 child : rootChildren->second)
                {
                    stack.push_back(Implementation::PriorityTraversalFrame{child, 1});
                }
            }

            while (!stack.empty())
            {
                const Implementation::PriorityTraversalFrame frame = stack.back();
                stack.pop_back();
                if (frame.Depth > best)
                {
                    best = frame.Depth;
                }
                const auto childrenIt = childLists.find(frame.StreamId);
                if (childrenIt != childLists.end())
                {
                    for (UInt32 child : childrenIt->second)
                    {
                        stack.push_back(Implementation::PriorityTraversalFrame{
                            child, frame.Depth + 1});
                    }
                }
                if (++visitedSteps > guard)
                {
                    break;
                }
            }
            return best;
        }

        /// <summary>显式物化的节点数量（不含虚拟根，因此新树为 0）。</summary>
        /// <returns>节点数。</returns>
        [[nodiscard]] SizeType NodeCount() const noexcept
        {
            return nodes.size();
        }

        /// <summary>清空整棵树（虚拟根仍在，等价于回到新树状态）。</summary>
        void Clear() noexcept
        {
            nodes.clear();
            childLists.clear();
            credits.clear();
        }

    private:
        /// <summary>判断把 streamId 挂到 parentId 是否会制造环（RFC 9113 §5.3.1）。</summary>
        /// <param name="streamId">待设置的流。</param>
        /// <param name="parentId">期望的父节点。</param>
        /// <returns>会成环（含自父）返回 true。</returns>
        /// <remarks>
        /// 从 parentId 沿 Parent 链向上走；未物化的父节点视为 root 的子节点，链到此结束。
        /// 步数上限防止历史遗留的畸形链导致死循环。
        /// </remarks>
        [[nodiscard]] bool CreatesCycle(UInt32 streamId, UInt32 parentId) const
        {
            UInt32 cursor = parentId;
            const SizeType guard = nodes.size() + 1;
            for (SizeType steps = 0; cursor != RootStreamId && steps <= guard; ++steps)
            {
                if (cursor == streamId)
                {
                    return true;
                }
                const auto found = nodes.find(cursor);
                if (found == nodes.end())
                {
                    break;
                }
                cursor = found->second.ParentId;
            }
            return false;
        }

        /// <summary>判断 candidate 是否为 streamId 的祖先或自身。</summary>
        /// <param name="candidate">候选祖先。</param>
        /// <param name="streamId">起点流。</param>
        /// <returns>是祖先或自身返回 true。</returns>
        /// <remarks>独占重挂时用它排除"兄弟同时是祖先"的病态输入，避免引入环。</remarks>
        [[nodiscard]] bool IsAncestorOrSelf(UInt32 candidate, UInt32 streamId) const
        {
            UInt32 cursor = streamId;
            const SizeType guard = nodes.size() + 1;
            for (SizeType steps = 0; cursor != RootStreamId && steps <= guard; ++steps)
            {
                if (cursor == candidate)
                {
                    return true;
                }
                const auto found = nodes.find(cursor);
                if (found == nodes.end())
                {
                    break;
                }
                cursor = found->second.ParentId;
            }
            return false;
        }

        /// <summary>物化一个节点（仅当它不是虚拟根且尚未存在）；父默认指向 root。</summary>
        /// <param name="streamId">要物化的流。</param>
        void EnsureMaterialized(UInt32 streamId)
        {
            if (streamId == RootStreamId || nodes.find(streamId) != nodes.end())
            {
                return;
            }
            Node node;
            node.StreamId = streamId;
            nodes.emplace(streamId, node);
            (void)MutableChildren(streamId);
        }

        /// <summary>取得可写的子节点桶（不存在则创建空桶）。</summary>
        /// <param name="parentId">父节点 ID。</param>
        /// <returns>子节点 vector 的引用。</returns>
        std::vector<UInt32>& MutableChildren(UInt32 parentId)
        {
            return childLists[parentId];
        }

        /// <summary>按 streamId 升序插入子节点，避免重复。</summary>
        /// <param name="parentId">父节点 ID。</param>
        /// <param name="child">子节点 ID。</param>
        void InsertChildSorted(UInt32 parentId, UInt32 child)
        {
            std::vector<UInt32>& children = MutableChildren(parentId);
            const auto at = std::lower_bound(children.begin(), children.end(), child);
            if (at == children.end() || *at != child)
            {
                children.insert(at, child);
            }
        }

        /// <summary>从父节点的子节点桶中移除指定子节点。</summary>
        /// <param name="parentId">父节点 ID。</param>
        /// <param name="child">子节点 ID。</param>
        void RemoveChildEntry(UInt32 parentId, UInt32 child)
        {
            const auto group = childLists.find(parentId);
            if (group == childLists.end())
            {
                return;
            }
            std::vector<UInt32>& children = group->second;
            const auto at = std::find(children.begin(), children.end(), child);
            if (at != children.end())
            {
                children.erase(at);
            }
        }

        std::unordered_map<UInt32, Node> nodes;
        std::unordered_map<UInt32, std::vector<UInt32>> childLists;
        std::unordered_map<UInt32, Float64> credits;
    };
}
