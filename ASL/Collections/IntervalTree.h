#pragma once

// ============================================================================
//  ASL/Collections/IntervalTree.h
//  IntervalTree —— 中心区间树（stabbing query：给定点，找出所有覆盖它的区间）
//
//  与现有结构的分工
//  --------------------------------------------------------------------------
//    Mathematics::IntervalSet  自动合并的**不相交**区间集合，回答"这段范围
//                             是否被覆盖 / 总覆盖长度"，不保留重叠与附加值；
//    Time::TimeIntervalIndex   基于 Treap，支持动态增删与稳定 ID；
//    Collections::IntervalTree **静态**、允许任意重叠、每个区间带附加值，
//                             一次建树后回答"点 x 落在哪些区间里"。
//    典型用途：IP 段路由、时间片计费、基因坐标注释、字形覆盖查询。
//
//  算法
//  --------------------------------------------------------------------------
//  * 建树：取所有端点的中位数作 center；
//      End <= center 的区间进左子树，Start > center 的进右子树，
//      其余（Start <= center < End，即覆盖 center）留在本节点；
//      本节点按 Start 升序、按 End 降序各存一份，供两侧查询快速裁剪。
//  * 查询：x < center 时只需扫 Start <= x 的前缀（End > center > x 恒成立）；
//      x > center 时只需扫 End > x 的前缀（Start <= center < x 恒成立）；
//      x == center 时本节点全部命中。复杂度 O(log n + k)。
//
//  约定
//  --------------------------------------------------------------------------
//  * 区间一律半开 [Start, End)，Start >= End 的空区间在建树时忽略；
//  * **静态索引**：Build 后可重复查询，没有 Add/Remove；需要更新请重建；
//  * 结果按树遍历顺序返回，不保证按 Start 排序；
//  * 极端数据（所有区间都覆盖同一个 center）会退化成单节点，查询为 O(k)，
//    这是中心区间树的固有性质，不是实现缺陷。
// ============================================================================

#include "../Core/Types.h"
#include "List.h"

#include <algorithm>
#include <utility>

namespace ASL::Collections
{
    /// <summary>带附加值的半开区间。</summary>
    template <typename T, typename TValue>
    struct IntervalEntry final
    {
        /// <summary>字段 <c>Start</c>：保存所属类型的状态。</summary>
        T Start;
        /// <summary>字段 <c>End</c>：保存所属类型的状态。</summary>
        T End;
        /// <summary>字段 <c>Value</c>：保存所属类型的状态。</summary>
        TValue Value;
    };

    /// <summary>静态中心区间树。</summary>
    template <typename T, typename TValue>
    class IntervalTree final
    {
    public:
        /// <summary>别名 <c>Entry</c>：等价于声明中的目标类型。</summary>
        using Entry = IntervalEntry<T, TValue>;
        /// <summary>别名 <c>Endpoint</c>：等价于声明中的目标类型。</summary>
        using Endpoint = T;
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = TValue;

        /// <summary>构造 <c>IntervalTree</c>：按参数初始化实例。</summary>
        IntervalTree() = default;

        /// <summary>从区间数组建立索引。</summary>
        /// <param name="first">区间起点。</param>
        /// <param name="count">区间个数。</param>
        template <typename Iterator>
        explicit IntervalTree(Iterator first, SizeType count)
        {
            Build(first, count);
        }

        template <typename Iterator>
        /// <summary>函数 <c>Build</c>：按参数完成对应操作。</summary>
        /// <param name="first">输入参数 <c>first</c>。</param>
        /// <param name="count">输入参数 <c>count</c>。</param>
        /// <returns>操作结果。</returns>
        void Build(Iterator first, SizeType count)
        {
            Clear();
            List<Entry> valid;
            valid.Reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                const Entry& entry = *(first + static_cast<std::ptrdiff_t>(i));
                if (!(entry.Start >= entry.End))
                {
                    valid.PushBack(entry);
                }
            }
            intervalCount = valid.Count();
            if (valid.Count() != 0)
            {
                root = BuildRecursive(valid);
            }
        }

        /// <summary>函数 <c>Count</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return intervalCount; }
        /// <summary>函数 <c>IsEmpty</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return intervalCount == 0; }

        /// <summary>查询覆盖 point 的全部区间值。</summary>
        [[nodiscard]] List<TValue> Query(const T& point) const
        {
            List<TValue> result;
            Query(point, [&](const TValue& value) { result.PushBack(value); });
            return result;
        }

        /// <summary>查询并把值交给 visitor，返回命中数量（无额外结果数组）。</summary>
        template <typename Visitor>
        SizeType Query(const T& point, Visitor visitor) const
        {
            SizeType matches = 0;
            Int32 current = root;
            while (current >= 0)
            {
                const Node& node = nodes[static_cast<SizeType>(current)];
                if (point < node.Center)
                {
                    for (const Entry& entry : node.byStart)
                    {
                        if (entry.Start > point)
                        {
                            break;
                        }
                        visitor(entry.Value);
                        ++matches;
                    }
                    current = node.left;
                }
                else if (point > node.Center)
                {
                    for (const Entry& entry : node.byEnd)
                    {
                        if (entry.End <= point)
                        {
                            break;
                        }
                        visitor(entry.Value);
                        ++matches;
                    }
                    current = node.right;
                }
                else
                {
                    for (const Entry& entry : node.byStart)
                    {
                        visitor(entry.Value);
                        ++matches;
                    }
                    break;
                }
            }
            return matches;
        }

        /// <summary>是否至少有一个区间覆盖 point。</summary>
        [[nodiscard]] bool Contains(const T& point) const
        {
            return Query(point, [](const TValue&) {}) != 0;
        }

        /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
        /// <returns>操作结果。</returns>
        void Clear() noexcept
        {
            nodes.Clear();
            intervalCount = 0;
            root = -1;
        }

    private:
        /// <summary>类型 <c>Node</c>：职责与用法见下列公开成员。</summary>
        struct Node final
        {
            T Center{};
            /// <summary>字段 <c>byStart</c>：保存所属类型的状态。</summary>
            List<Entry> byStart;
            /// <summary>字段 <c>byEnd</c>：保存所属类型的状态。</summary>
            List<Entry> byEnd;
            /// <summary>字段 <c>left</c>：保存所属类型的状态。</summary>
            Int32 left = -1;
            /// <summary>字段 <c>right</c>：保存所属类型的状态。</summary>
            Int32 right = -1;
        };

        Int32 BuildRecursive(const List<Entry>& items)
        {
            if (items.Count() == 0)
            {
                return -1;
            }

            List<T> endpoints;
            endpoints.Reserve(items.Count() * 2);
            for (const Entry& entry : items)
            {
                endpoints.PushBack(entry.Start);
                endpoints.PushBack(entry.End);
            }
            std::sort(endpoints.Begin(), endpoints.End());
            T center = endpoints[endpoints.Count() / 2];

            List<Entry> leftItems;
            List<Entry> rightItems;
            List<Entry> covering;
            leftItems.Reserve(items.Count());
            rightItems.Reserve(items.Count());
            covering.Reserve(items.Count());

            auto partition = [&](const T& pivot)
            {
                leftItems.Clear();
                rightItems.Clear();
                covering.Clear();
                for (const Entry& entry : items)
                {
                    if (entry.End <= pivot)
                    {
                        leftItems.PushBack(entry);
                    }
                    else if (entry.Start > pivot)
                    {
                        rightItems.PushBack(entry);
                    }
                    else
                    {
                        covering.PushBack(entry);
                    }
                }
            };
            partition(center);

            // 防退化：若所有区间都落进同一侧（center 恰好等于一批 End，
            // 且没有任何区间覆盖它），递归输入不会变小，会无限递归。
            // 改用首个区间的 Start 作 center，保证该区间一定落进 covering。
            if (leftItems.Count() == items.Count() || rightItems.Count() == items.Count())
            {
                center = items[0].Start;
                partition(center);
            }

            const Int32 index = static_cast<Int32>(nodes.Count());
            nodes.PushBack(Node{});
            // 先递归再用索引回写：PushBack 可能重分配，不能跨递归持有 Node&
            const Int32 leftChild = BuildRecursive(leftItems);
            const Int32 rightChild = BuildRecursive(rightItems);

            Node& node = nodes[static_cast<SizeType>(index)];
            node.Center = center;
            node.left = leftChild;
            node.right = rightChild;
            node.byStart = covering;
            node.byEnd = covering;
            std::sort(node.byStart.Begin(), node.byStart.End(),
                      [](const Entry& a, const Entry& b)
                      {
                          if (a.Start != b.Start) { return a.Start < b.Start; }
                          return a.End < b.End;
                      });
            std::sort(node.byEnd.Begin(), node.byEnd.End(),
                      [](const Entry& a, const Entry& b)
                      {
                          if (a.End != b.End) { return a.End > b.End; }
                          return a.Start > b.Start;
                      });
            return index;
        }

        List<Node> nodes;
        SizeType intervalCount = 0;
        Int32 root = -1;
    };
}
