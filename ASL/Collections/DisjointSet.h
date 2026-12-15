#pragma once

// ============================================================================
//  ASL/Collections/DisjointSet.h
//  并查集（Union-Find）与可回滚并查集
//
//  与 Mathematics/GraphAlgorithms.h 里 WeightedGraph 的私有 DisjointSet 分工
//  --------------------------------------------------------------------------
//  后者是 Kruskal 的内部工具，只暴露 Find / Union，不对外发布；本模块是
//  公共容器，额外提供集合大小、连通分量数、分量枚举、**回滚快照**与自定义
//  负载，供离线算法（动态连通性分治、带撤销的约束合并、并查集分拆）使用。
//
//  两个实现的取舍
//  --------------------------------------------------------------------------
//    DisjointSet          路径压缩 + 按大小合并，均摊 O(alpha(n))，
//                         但**不能回滚**（压缩会改写历史）；
//    RollbackDisjointSet  不做路径压缩，只按大小合并，Find 为 O(log n)，
//                         每次合并记一条日志，Snapshot / Rollback 为 O(1) / O(k)。
//  两者共用同一套 Reset / Connected / ComponentSize 语义，可按是否需要撤销
//  直接替换，不必改写调用方。
//
//  性能约定
//  --------------------------------------------------------------------------
//  * 三条平行数组（parent / size / 可选负载），Reset 一次性分配；
//  * Find 用「路径折半」迭代实现，无递归、无栈风险；
//  * 回滚日志用 List 追加，Rollback 只截断，不释放容量，可反复复用。
// ============================================================================

#include "../Core/Types.h"
#include "../Collections/List.h"

#include <utility>

namespace ASL::Collections
{
    /// <summary>路径压缩并查集（均摊近 O(1)，不可回滚）。</summary>
    class DisjointSet final
    {
    public:
        /// <summary>构造 <c>DisjointSet</c>：按参数初始化实例。</summary>
        DisjointSet() = default;

        /// <summary>构造 count 个单元素集合。</summary>
        explicit DisjointSet(SizeType count)
        {
            Reset(count);
        }

        /// <summary>重建为 count 个单元素集合。</summary>
        void Reset(SizeType count)
        {
            parent.Resize(count);
            setSize.Resize(count);
            componentCount = count;
            for (SizeType i = 0; i < count; ++i)
            {
                parent[i] = i;
                setSize[i] = 1;
            }
        }

        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return parent.Count(); }
        /// <summary>函数 <c>ComponentCount</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType ComponentCount() const noexcept { return componentCount; }
        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return parent.Count() == 0; }

        /// <summary>查找代表元（路径折半压缩）。调用方保证 item 在 [0, Count())。</summary>
        [[nodiscard]] SizeType Find(SizeType item) noexcept
        {
            SizeType cursor = item;
            while (parent[cursor] != cursor)
            {
                parent[cursor] = parent[parent[cursor]];
                cursor = parent[cursor];
            }
            return cursor;
        }

        /// <summary>合并两个集合；原本已连通返回 false。</summary>
        bool Union(SizeType left, SizeType right) noexcept
        {
            SizeType a = Find(left);
            SizeType b = Find(right);
            if (a == b) { return false; }
            if (setSize[a] < setSize[b]) { std::swap(a, b); }
            parent[b] = a;
            setSize[a] += setSize[b];
            --componentCount;
            return true;
        }

        /// <summary>函数 <c>Connected</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Connected(SizeType left, SizeType right) noexcept
        {
            return Find(left) == Find(right);
        }

        /// <summary>item 所在集合的元素个数。</summary>
        [[nodiscard]] SizeType ComponentSize(SizeType item) noexcept
        {
            return setSize[Find(item)];
        }

        /// <summary>枚举所有连通分量（每个分量内下标升序）。O(n)。</summary>
        [[nodiscard]] List<List<SizeType>> Groups() const
        {
            const SizeType count = parent.Count();
            List<List<SizeType>> groups;
            if (count == 0) { return groups; }

            // rootToGroup[root] = groups 中的下标，避免哈希；-1 表示尚未创建
            List<SizeType> rootToGroup;
            rootToGroup.Resize(count);
            for (SizeType i = 0; i < count; ++i) { rootToGroup[i] = InvalidIndex; }

            for (SizeType i = 0; i < count; ++i)
            {
                SizeType root = i;
                while (parent[root] != root) { root = parent[root]; }
                if (rootToGroup[root] == InvalidIndex)
                {
                    rootToGroup[root] = groups.Count();
                    groups.EmplaceBack();
                }
                groups[rootToGroup[root]].PushBack(i);
            }
            return groups;
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept
        {
            parent.Clear();
            setSize.Clear();
            componentCount = 0;
        }

    private:
        List<SizeType> parent;
        List<SizeType> setSize;
        SizeType componentCount = 0;
    };

    /// <summary>可回滚并查集（不压缩路径，按大小合并，Snapshot / Rollback）。</summary>
    /// <remarks>
    /// Find 为 O(log n)；Rollback 只能回到 **当前或更晚** 的快照，
    /// 不能「重放」已撤销的合并（与常规事务栈语义一致）。
    /// </remarks>
    class RollbackDisjointSet final
    {
    public:
        /// <summary>构造 <c>RollbackDisjointSet</c>：按参数初始化实例。</summary>
        RollbackDisjointSet() = default;

        /// <summary>构造 <c>RollbackDisjointSet</c>：按参数初始化实例。</summary>
        /// <param name="count">输入参数 <c>count</c>。</param>
        explicit RollbackDisjointSet(SizeType count)
        {
            Reset(count);
        }

        /// <summary>函数 <c>Reset</c>：按参数完成对应操作。</summary>
        /// <param name="count">输入参数 <c>count</c>。</param>
        /// <returns>操作结果。</returns>
        void Reset(SizeType count)
        {
            parent.Resize(count);
            setSize.Resize(count);
            history.Clear();
            componentCount = count;
            for (SizeType i = 0; i < count; ++i)
            {
                parent[i] = i;
                setSize[i] = 1;
            }
        }

        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return parent.Count(); }
        /// <summary>函数 <c>ComponentCount</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType ComponentCount() const noexcept { return componentCount; }
        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return parent.Count() == 0; }

        /// <summary>查找代表元（不修改结构，保证可回滚）。</summary>
        [[nodiscard]] SizeType Find(SizeType item) const noexcept
        {
            SizeType cursor = item;
            while (parent[cursor] != cursor)
            {
                cursor = parent[cursor];
            }
            return cursor;
        }

        /// <summary>合并两个集合；原本已连通时返回 false 且不写日志。</summary>
        bool Union(SizeType left, SizeType right)
        {
            SizeType a = Find(left);
            SizeType b = Find(right);
            if (a == b) { return false; }
            if (setSize[a] < setSize[b]) { std::swap(a, b); }
            history.PushBack(Change{ a, b, setSize[a], componentCount });
            parent[b] = a;
            setSize[a] += setSize[b];
            --componentCount;
            return true;
        }

        /// <summary>函数 <c>Connected</c>：按参数完成对应操作。</summary>
        /// <param name="left">输入参数 <c>left</c>。</param>
        /// <param name="right">输入参数 <c>right</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool Connected(SizeType left, SizeType right) const noexcept
        {
            return Find(left) == Find(right);
        }

        /// <summary>函数 <c>ComponentSize</c>：按参数完成对应操作。</summary>
        /// <param name="item">输入参数 <c>item</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType ComponentSize(SizeType item) const noexcept
        {
            return setSize[Find(item)];
        }

        /// <summary>当前状态标记；传给 Rollback 可撤销之后的全部合并。</summary>
        [[nodiscard]] SizeType Snapshot() const noexcept { return history.Count(); }

        /// <summary>回滚到快照。token 无效（大于当前日志长度）时不改动状态。</summary>
        void Rollback(SizeType token) noexcept
        {
            if (token > history.Count()) { return; }
            while (history.Count() > token)
            {
                const Change change = history[history.Count() - 1];
                history.PopBack();
                parent[change.child] = change.child;
                setSize[change.parentRoot] = change.previousSize;
                componentCount = change.previousComponentCount;
            }
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept
        {
            parent.Clear();
            setSize.Clear();
            history.Clear();
            componentCount = 0;
        }

    private:
        /// <summary>类型 <c>Change</c>：职责与用法见下列公开成员。</summary>
        struct Change
        {
            /// <summary>字段 <c>parentRoot</c>：保存所属类型的状态。</summary>
            SizeType parentRoot;
            /// <summary>字段 <c>child</c>：保存所属类型的状态。</summary>
            SizeType child;
            /// <summary>字段 <c>previousSize</c>：保存所属类型的状态。</summary>
            SizeType previousSize;
            /// <summary>字段 <c>previousComponentCount</c>：保存所属类型的状态。</summary>
            SizeType previousComponentCount;
        };

        List<SizeType> parent;
        List<SizeType> setSize;
        List<Change> history;
        SizeType componentCount = 0;
    };
}  // namespace ASL::Collections
