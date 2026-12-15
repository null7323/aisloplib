#pragma once

// ============================================================================
//  ASL/Algorithms/MiscAlgorithms.h
//  约束与空间索引：DifferenceConstraints / BallTree
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  的距离约束求解，BallTree 是高维点的空间索引；两者都以「构建后反复查询」为使用模式，且都要求输入由调用方提供、内部不持有可变全局状态。
//  放在一起避免再为两个类各开一个头文件。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <cmath>
#include <cstddef>
#include <vector>
#include <algorithm>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/DifferenceConstraints.h
    //  //  差分约束系统（x_v - x_u ≤ w）的可行解与负环检测
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  差分约束把每个不等式 x_v - x_u ≤ w 看作一条 u→v、权重 w 的边。系统有解
    //  //  当且仅当图中不存在负权环；把超级源到所有顶点的距离初始化为 0，做
    //  //  Bellman-Ford 松弛，若第 n 轮仍有更新则存在负环，否则各顶点距离就是一组
    //  //  可行解（因为 dist[v] ≤ dist[u] + w）。本模块用于任务调度、时序验证与
    //  //  最短路径建模，不负责整数解或等式约束。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 变量编号必须落在 0..variables-1，权重必须有限；
    //  //  * 变量数 0 或超过 4096 返回 false；约束可以为空（解全零）；
    //  //  * 存在负环时 Solve 返回 true 且 Feasible=false；
    //  //  * 输出值满足全部约束（浮点误差在机器精度量级）；
    //  //  * 权重允许为负；无限与 NaN 视为非法输入。
    // ========================================================================


    /// <summary>一条差分约束 x_To - x_From ≤ Bound。</summary>
    struct DifferenceConstraint final
    {
        /// <summary>被减变量。</summary>
        SizeType From = 0;
        /// <summary>被约束变量。</summary>
        SizeType To = 0;
        /// <summary>上界。</summary>
        double Bound = 0.0;
    };

    /// <summary>求解结果。</summary>
    struct DifferenceConstraintsResult final
    {
        /// <summary>是否可行。</summary>
        bool Feasible = false;
        /// <summary>一组可行解（Feasible 为 true 时有效）。</summary>
        std::vector<double> Values;
    };

    /// <summary>差分约束求解器。</summary>
    class DifferenceConstraints final
    {
    public:
        /// <summary>支持的最大变量数。</summary>
        static constexpr SizeType MaximumVariables = 4096;

        /// <summary>构造 <c>DifferenceConstraints</c>：按参数初始化实例。</summary>
        DifferenceConstraints() = delete;

        /// <summary>求解差分约束。</summary>
        /// <param name="variables">变量数量。</param>
        /// <param name="constraints">约束列表。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>输入合法时返回 true（不可行时 Feasible=false）。</returns>
        [[nodiscard]] static bool Solve(
            SizeType variables,
            const std::vector<DifferenceConstraint>& constraints,
            DifferenceConstraintsResult& result)
        {
            result = DifferenceConstraintsResult{};
            if (variables == 0 || variables > MaximumVariables)
            {
                return false;
            }
            for (const DifferenceConstraint& constraint : constraints)
            {
                if (constraint.From >= variables || constraint.To >= variables
                    || !std::isfinite(constraint.Bound))
                {
                    return false;
                }
            }
            std::vector<double> distance(variables, 0.0);
            bool changed = false;
            for (SizeType iteration = 0; iteration < variables; ++iteration)
            {
                changed = false;
                for (const DifferenceConstraint& constraint : constraints)
                {
                    const double candidate =
                        distance[constraint.From] + constraint.Bound;
                    if (candidate < distance[constraint.To])
                    {
                        distance[constraint.To] = candidate;
                        changed = true;
                    }
                }
                if (!changed)
                {
                    break;
                }
            }
            if (changed)
            {
                return true;
            }
            result.Feasible = true;
            result.Values = std::move(distance);
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/BallTree.h
    //  //  Ball Tree（度量树）：一维特化，支持插入与最近邻查询
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ 下有 KD 树类空间结构，但 Ball Tree 用"中心 + 半径"的球形
    //  //  边界剪枝，对高维度量空间更稳健。本文件实现一维特化版本：节点存覆盖区间的
    //  //  中心与半径，插入后重建（小规模场景清晰可靠），查询时剪枝不可能更优的子树。
    //  //  真值可用 Python 暴力扫描对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 每个节点存 [Min,Max] 覆盖区间、中心（中点）、半径；
    //  //  * 插入采用追加 + 重建（保证树形平衡且实现简单）；
    //  //  * 最近邻：先访问中心更靠近查询点的子树，用 |query-center|-radius 剪枝；
    //  //  * 平局时取较小值（与暴力 min(key=(距离,值)) 一致）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  空树查询返回 false；距离为 Int64 差值，避免溢出用绝对值。
    // ========================================================================


    /// <summary>一维 Ball Tree。</summary>
    class BallTree final
    {
    private:
        /// <summary>树节点。</summary>
        struct Node
        {
            /// <summary>元素值（叶节点有效）。</summary>
            Int64 Value = 0;
            /// <summary>子节点下标；-1 表示无。</summary>
            Int32 Left = -1;
            /// <summary>子节点下标；-1 表示无。</summary>
            Int32 Right = -1;
            /// <summary>覆盖区间下界。</summary>
            Int64 Minimum = 0;
            /// <summary>覆盖区间上界。</summary>
            Int64 Maximum = 0;
            /// <summary>是否叶节点。</summary>
            bool IsLeaf = false;
        };

        /// <summary>节点池。</summary>
        std::vector<Node> nodes_;
        /// <summary>已排序的值（用于重建）。</summary>
        std::vector<Int64> values_;
        /// <summary>根下标。</summary>
        Int32 root_ = -1;
        /// <summary>树是否脏（需重建）。</summary>
        bool dirty_ = true;

        /// <summary>递归建树。</summary>
        /// <param name="begin">区间起点。</param>
        /// <param name="end">区间终点（不含）。</param>
        /// <returns>子树根下标。</returns>
        Int32 Build(SizeType begin, SizeType end)
        {
            if (begin >= end)
            {
                return -1;
            }
            const SizeType middle = begin + (end - begin) / 2;
            Node node;
            // 只有区间恰好 1 个元素才是叶；2 元素时 middle 落在右元素，
            // 若按 middle+1==end 判叶会丢掉左半元素。
            node.IsLeaf = (end - begin == 1);
            node.Value = values_[middle];
            node.Minimum = values_[begin];
            node.Maximum = values_[end - 1];
            const Int32 index = static_cast<Int32>(nodes_.size());
            nodes_.push_back(node);
            if (!node.IsLeaf)
            {
                const Int32 left = Build(begin, middle);
                const Int32 right = Build(middle + 1, end);
                nodes_[index].Left = left;
                nodes_[index].Right = right;
            }
            return index;
        }

        /// <summary>重建整棵树。</summary>
        void Rebuild()
        {
            nodes_.clear();
            std::sort(values_.begin(), values_.end());
            root_ = Build(0, values_.size());
            dirty_ = false;
        }

        /// <summary>最近距离的绝对差。</summary>
        /// <param name="a">值 a。</param>
        /// <param name="b">值 b。</param>
        /// <returns>绝对差。</returns>
        [[nodiscard]] static UInt64 Distance(Int64 a, Int64 b) noexcept
        {
            const Int64 diff = a >= b ? (a - b) : (b - a);
            return static_cast<UInt64>(diff);
        }

        /// <summary>递归查询子树。</summary>
        /// <param name="node">子树根。</param>
        /// <param name="query">查询点。</param>
        /// <param name="bestDistance">当前最优距离（引用更新）。</param>
        /// <param name="bestValue">当前最优值（引用更新）。</param>
        void Search(Int32 node, Int64 query, UInt64& bestDistance, Int64& bestValue) const
        {
            if (node < 0)
            {
                return;
            }
            const Node& current = nodes_[static_cast<SizeType>(node)];
            // 内部节点也持有中位元素，必须一并检查（否则会漏掉它）
            const UInt64 ownDist = Distance(current.Value, query);
            if (ownDist < bestDistance
                || (ownDist == bestDistance && current.Value < bestValue))
            {
                bestDistance = ownDist;
                bestValue = current.Value;
            }
            if (current.IsLeaf)
            {
                return;
            }
            // 剪枝：查询点到覆盖区间的距离 >= 当前最优则跳过
            const UInt64 bound = (query < current.Minimum)
                ? Distance(current.Minimum, query)
                : ((query > current.Maximum) ? Distance(current.Maximum, query) : 0);
            if (bound > bestDistance)
            {
                return;
            }
            const Node& left = nodes_[static_cast<SizeType>(current.Left)];
            const Node& right = nodes_[static_cast<SizeType>(current.Right)];
            const UInt64 leftDist = Distance(left.Minimum + (left.Maximum - left.Minimum) / 2, query);
            const UInt64 rightDist = Distance(right.Minimum + (right.Maximum - right.Minimum) / 2, query);
            if (leftDist <= rightDist)
            {
                Search(current.Left, query, bestDistance, bestValue);
                Search(current.Right, query, bestDistance, bestValue);
            }
            else
            {
                Search(current.Right, query, bestDistance, bestValue);
                Search(current.Left, query, bestDistance, bestValue);
            }
        }

    public:
        /// <summary>追加一个值。</summary>
        /// <param name="value">值。</param>
        void Insert(Int64 value)
        {
            values_.push_back(value);
            dirty_ = true;
        }

        /// <summary>最近邻查询。</summary>
        /// <param name="query">查询点。</param>
        /// <param name="output">最近值。</param>
        /// <returns>非空返回 true。</returns>
        bool Nearest(Int64 query, Int64& output)
        {
            if (values_.empty())
            {
                return false;
            }
            if (dirty_)
            {
                Rebuild();
            }
            UInt64 best = static_cast<UInt64>(-1);
            Int64 bestValue = 0;
            Search(root_, query, best, bestValue);
            output = bestValue;
            return true;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return values_.size(); }
    };

}  // namespace ASL::Algorithms
