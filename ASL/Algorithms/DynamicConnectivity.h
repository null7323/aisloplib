#pragma once

// ============================================================================
//  ASL/Algorithms/DynamicConnectivity.h
//  离线动态连通性：线段树分治 + 可回滚并查集
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  并查集只能加边；在线删边需要欧拉回路树等复杂结构。若所有操作事先已知，
//  可以把每条边的“存活区间”挂到时间线段树上，再 DFS 这棵树：进入节点时
//  加边，离开时回滚，叶子处回答查询。总复杂度 O((m + q) log T · α(n))，
//  实现只依赖一个不支持路径压缩的可回滚并查集。
//
//  操作约定
//  --------------------------------------------------------------------------
//  * Add(a,b)：若当前没有这条边，记录起点时间；
//  * Remove(a,b)：若当前有这条边，生成区间 [起点, 当前时间)；
//  * Query(a,b)：在叶子处回答“此刻是否连通”，结果按查询顺序输出 1/0；
//  * 重复 Add 不叠加，删除不存在的边被忽略（与常见动态图约定一致）。
//
//  边界
//  --------------------------------------------------------------------------
//  * 顶点下标越界、自环的边被忽略；
//  * 操作数为 0 时返回空结果；
//  * 结果只包含 Query，不包含 Add/Remove 的时间点。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <map>
#include <utility>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>动态图操作。</summary>
    struct DynamicConnectivityOperation final
    {
        /// <summary>操作种类。</summary>
        enum class Kind : UInt8
        {
            /// <summary>加边。</summary>
            Add = 0,
            /// <summary>删边。</summary>
            Remove = 1,
            /// <summary>查询连通性。</summary>
            Query = 2
        };

        /// <summary>种类。</summary>
        Kind Type = Kind::Query;
        /// <summary>端点 A。</summary>
        UInt32 A = 0;
        /// <summary>端点 B。</summary>
        UInt32 B = 0;
    };

    /// <summary>离线动态连通性求解器。</summary>
    class DynamicConnectivity final
    {
    private:
        /// <summary>可回滚并查集（按大小合并，不做路径压缩）。</summary>
        class RollbackDisjointSet final
        {
        private:
            /// <summary>类型 <c>Change</c>：职责与用法见下列公开成员。</summary>
            struct Change final
            {
                /// <summary>字段 <c>Child</c>：保存所属类型的状态。</summary>
                UInt32 Child = 0;
                /// <summary>字段 <c>Parent</c>：保存所属类型的状态。</summary>
                UInt32 Parent = 0;
                /// <summary>字段 <c>ParentSize</c>：保存所属类型的状态。</summary>
                UInt32 ParentSize = 0;
            };

            std::vector<UInt32> parent_;
            std::vector<UInt32> size_;
            std::vector<Change> history_;

        public:
            /// <summary>函数 <c>RollbackDisjointSet</c>：按参数完成对应操作。</summary>
            /// <param name="count">输入参数 <c>count</c>。</param>
            /// <returns>操作结果。</returns>
            explicit RollbackDisjointSet(SizeType count)
                : parent_(count), size_(count, 1)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    parent_[i] = static_cast<UInt32>(i);
                }
            }

            /// <summary>查找根（无路径压缩）。</summary>
            [[nodiscard]] UInt32 Find(UInt32 node) const noexcept
            {
                while (parent_[node] != node) { node = parent_[node]; }
                return node;
            }

            /// <summary>合并；返回是否真正合并。</summary>
            bool Union(UInt32 left, UInt32 right) noexcept
            {
                UInt32 a = Find(left);
                UInt32 b = Find(right);
                if (a == b) { return false; }
                if (size_[a] < size_[b]) { std::swap(a, b); }
                history_.push_back(Change{b, a, size_[a]});
                parent_[b] = a;
                size_[a] += size_[b];
                return true;
            }

            /// <summary>当前历史长度。</summary>
            [[nodiscard]] SizeType Snapshot() const noexcept { return history_.size(); }

            /// <summary>回滚到快照。</summary>
            void Rollback(SizeType snapshot) noexcept
            {
                while (history_.size() > snapshot)
                {
                    const Change change = history_.back();
                    history_.pop_back();
                    parent_[change.Child] = change.Child;
                    size_[change.Parent] = change.ParentSize;
                }
            }

            /// <summary>两点是否连通。</summary>
            [[nodiscard]] bool Connected(UInt32 left, UInt32 right) const noexcept
            {
                return Find(left) == Find(right);
            }
        };

        /// <summary>一条存活区间边。</summary>
        struct TimedEdge final
        {
            /// <summary>字段 <c>A</c>：保存所属类型的状态。</summary>
            UInt32 A = 0;
            /// <summary>字段 <c>B</c>：保存所属类型的状态。</summary>
            UInt32 B = 0;
        };

        /// <summary>把区间 [left,right) 挂到线段树。</summary>
        static void AddInterval(std::vector<std::vector<TimedEdge>>& tree, UInt32 node,
                                UInt32 nodeLeft, UInt32 nodeRight, UInt32 left,
                                UInt32 right, TimedEdge edge)
        {
            if (right <= nodeLeft || nodeRight <= left) { return; }
            if (left <= nodeLeft && nodeRight <= right)
            {
                tree[node].push_back(edge);
                return;
            }
            const UInt32 middle = nodeLeft + (nodeRight - nodeLeft) / 2;
            AddInterval(tree, node * 2, nodeLeft, middle, left, right, edge);
            AddInterval(tree, node * 2 + 1, middle, nodeRight, left, right, edge);
        }

        /// <summary>DFS 线段树并回答叶子查询。</summary>
        static void Dfs(const std::vector<std::vector<TimedEdge>>& tree, UInt32 node,
                        UInt32 left, UInt32 right,
                        const std::vector<DynamicConnectivityOperation>& operations,
                        SizeType nodeCount, RollbackDisjointSet& disjointSet,
                        std::vector<UInt8>& answers)
        {
            const SizeType snapshot = disjointSet.Snapshot();
            for (const TimedEdge& edge : tree[node])
            {
                disjointSet.Union(edge.A, edge.B);
            }
            if (right - left == 1)
            {
                if (operations[left].Type == DynamicConnectivityOperation::Kind::Query)
                {
                    const bool valid = operations[left].A < nodeCount
                        && operations[left].B < nodeCount;
                    answers.push_back(valid
                        && disjointSet.Connected(operations[left].A, operations[left].B)
                        ? 1u : 0u);
                }
            }
            else
            {
                const UInt32 middle = left + (right - left) / 2;
                Dfs(tree, node * 2, left, middle, operations, nodeCount, disjointSet,
                    answers);
                Dfs(tree, node * 2 + 1, middle, right, operations, nodeCount,
                    disjointSet, answers);
            }
            disjointSet.Rollback(snapshot);
        }

    public:
        /// <summary>构造 <c>DynamicConnectivity</c>：按参数初始化实例。</summary>
        DynamicConnectivity() = delete;

        /// <summary>求解全部查询。</summary>
        /// <param name="nodeCount">顶点数。</param>
        /// <param name="operations">按时间排列的操作。</param>
        /// <returns>每条 Query 的 1/0 结果。</returns>
        [[nodiscard]] static std::vector<UInt8> Solve(
            SizeType nodeCount,
            const std::vector<DynamicConnectivityOperation>& operations)
        {
            std::vector<UInt8> answers;
            const UInt32 timeCount = static_cast<UInt32>(operations.size());
            if (timeCount == 0) { return answers; }
            if (nodeCount == 0) { return answers; }

            std::vector<std::vector<TimedEdge>> tree(
                static_cast<SizeType>(timeCount) * 4);
            std::map<std::pair<UInt32, UInt32>, UInt32> active;

            for (UInt32 time = 0; time < timeCount; ++time)
            {
                const DynamicConnectivityOperation& operation = operations[time];
                if (operation.Type == DynamicConnectivityOperation::Kind::Query)
                {
                    continue;   // 查询不产生边区间
                }
                if (operation.A >= nodeCount || operation.B >= nodeCount
                    || operation.A == operation.B)
                {
                    continue;
                }
                const std::pair<UInt32, UInt32> key =
                    (operation.A < operation.B)
                        ? std::make_pair(operation.A, operation.B)
                        : std::make_pair(operation.B, operation.A);
                if (operation.Type == DynamicConnectivityOperation::Kind::Add)
                {
                    active.emplace(key, time);
                }
                else if (operation.Type == DynamicConnectivityOperation::Kind::Remove)
                {
                    const auto found = active.find(key);
                    if (found != active.end())
                    {
                        if (found->second < time)
                        {
                            AddInterval(tree, 1, 0, timeCount, found->second, time,
                                        TimedEdge{key.first, key.second});
                        }
                        active.erase(found);
                    }
                }
            }
            for (const auto& entry : active)
            {
                if (entry.second < timeCount)
                {
                    AddInterval(tree, 1, 0, timeCount, entry.second, timeCount,
                                TimedEdge{entry.first.first, entry.first.second});
                }
            }

            RollbackDisjointSet disjointSet(nodeCount);
            answers.reserve(operations.size());
            Dfs(tree, 1, 0, timeCount, operations, nodeCount, disjointSet, answers);
            return answers;
        }
    };
}  // namespace ASL::Algorithms
