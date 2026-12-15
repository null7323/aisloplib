#pragma once

// ============================================================================
//  ASL/Mathematics/NetworkFlow.h
//  网络流与图匹配 —— 残量网络、三种最大流内核、最小费用流、二部/一般图匹配
//
//  内容
//  --------------------------------------------------------------------------
//    * FlowGraph<T>      —— 有向残量网络：容量、费用、流量、最小割
//    * Dinic<T>            —— 分层图 + 迭代 DFS + 当前弧，主力最大流内核
//    * EdmondsKarp<T>      —— BFS 增广，用于交叉验证
//    * PushRelabel<T>      —— 最高标号预流推进 + gap 启发式，用于交叉验证
//    * MinCostMaxFlow<T>   —— 逐次最短路 + Johnson 势（Dijkstra），允许负费用边
//    * HopcroftKarp        —— 二部匹配 O(E·√V)
//    * KuhnMatching        —— 单条增广路二部匹配，用于交叉验证
//    * BipartiteCover      —— König 定理：最小点覆盖 + 最大独立集
//    * BlossomMatching     —— Edmonds 开花算法（一般图最大基数匹配，O(V³)）
//    * TransportationProblem<T> —— 供需运输问题（最小费用流建模）
//    * AssignmentByFlow<T> —— 网络流版指派，用于与 AssignmentProblem.h 交叉验证
//    * ValidateFlow<T>     —— 流可行性审计：容量约束、守恒、源点净流出
//
//  约定
//  --------------------------------------------------------------------------
//  * 顶点用 [0, NodeCount()) 的连续下标。AddEdge 会把越界的顶点下标自动补到
//    网络中（中间补出的孤立点不参与流），单次调用拒绝 >= MaxNodeCount 的下标；
//  * 所有内核在开始计算前都会调用 ClearFlows()，即「结果流」总是覆盖式写入，
//    不会在旧流上叠加。需要保留旧流请自行复制网络；
//  * 容量必须是有限非负数，费用必须是有限数（无符号容量类型只接受零费用）。
//    违反时 AddEdge 返回 InvalidEdge、TryAddEdge 返回 false，绝不抛异常，也绝不
//    静默写入一个负容量 —— 负容量会让残量图失去反对称性，任何增广算法都会给出
//    无意义的「流」；
//  * 浮点容量（Float64 / float）是允许的，但增广按加法累积残量，结果精度受
//    增广顺序影响：相对误差量级为 O(增广次数 × 机器精度)，因此浮点容量下
//    不应把「相等」当成精确相等，而应带容差比较。整数容量下累加是精确的，
//    不会出现这类偏差；
//  * 无向边用 AddUndirectedEdge 表示：它落地为两条容量相同的反向弧，各自独立
//    计容量。净流（a→b 的流减去 b→a 的流）才是无向流的物理量，与把无向图转成
//    「一对反向弧」的教科书建模一致；
//  * 本文件与 Mathematics/GraphAdvanced.h 里的旧版 FlowGraph 同名但接口不同，
//    两者不能出现在同一个翻译单元里；GraphAdvanced.h 保持原样不动，新代码请
//    只用本文件；
//  * 指派问题的首选解仍是 Algorithms/AssignmentProblem.h 的匈牙利算法（精确、
//    零浮点）。本文件不重复实现匈牙利，只提供网络流版 AssignmentByFlow 作为
//    独立的交叉验证路径：两条实现的 TotalCost 必须一致。
// ============================================================================

#include "../Collections/List.h"
#include "../Collections/StaticVector.h"
#include "../Core/Types.h"
#include "../String.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <queue>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Mathematics
{
    // 前置声明：三个最大流内核与最小费用流内核以友元身份访问残量弧，
    // 避免把内部表示暴露成公开 API。
    template <typename T>
    class Dinic;

    template <typename T>
    class EdmondsKarp;

    template <typename T>
    class PushRelabel;

    template <typename T>
    class MinCostMaxFlow;

    // ---- 结果结构 ----
    /// <summary>最大流求解结果。</summary>
    /// <typeparam name="T">容量类型。</typeparam>
    template <typename T>
    /// <summary>类型 <c>MaxFlowResult</c>：职责与用法见下列公开成员。</summary>
    struct MaxFlowResult final
    {
        /// <summary>最大流值。</summary>
        T Value = static_cast<T>(0);

        /// <summary>增广次数：一次成功推流记一次。</summary>
        UInt64 Augmentations = 0;

        /// <summary>
        /// 阶段数。Dinic 记分层轮数，Edmonds-Karp 记 BFS 次数，
        /// Push-Relabel 记重标号次数，跨内核比较时没有意义。
        /// </summary>
        UInt64 Phases = 0;
    };

    /// <summary>最小费用流结果。</summary>
    /// <typeparam name="T">容量与费用类型。</typeparam>
    template <typename T>
    struct MinCostFlowResult final
    {
        /// <summary>实际送出的流量。</summary>
        T Flow = static_cast<T>(0);

        /// <summary>该流量下的最小总费用。</summary>
        T Cost = static_cast<T>(0);

        /// <summary>最短路迭代次数（每次迭代推一条增广路）。</summary>
        UInt64 Iterations = 0;

        /// <summary>是否可行：源点可达负环或未达到目标流量时为 false。</summary>
        bool Feasible = false;
    };

    /// <summary>二部图匹配结果。</summary>
    struct BipartiteMatchingResult final
    {
        /// <summary>匹配边数。</summary>
        Int32 Size = 0;

        /// <summary>左侧每个顶点的匹配对象，未匹配为 -1。</summary>
        Collections::List<Int32> LeftMatch;

        /// <summary>右侧每个顶点的匹配对象，未匹配为 -1。</summary>
        Collections::List<Int32> RightMatch;

        /// <summary>成功翻转的增广路条数；两个实现都必须恰好等于 Size。</summary>
        UInt64 Augmentations = 0;

        /// <summary>
        /// 外层搜索次数：Hopcroft-Karp 为 BFS 分层轮数（O(√V)），Kuhn 为从空闲左点
        /// 发起的 DFS 次数（等于左侧顶点数）。比较两个实现的「找路开销」时看这个
        /// 字段，不要看 Augmentations —— 后者按定义恒等于匹配大小。
        /// </summary>
        UInt64 Phases = 0;
    };

    /// <summary>一般图最大基数匹配结果。</summary>
    struct GeneralMatchingResult final
    {
        /// <summary>匹配边数。</summary>
        Int32 Size = 0;

        /// <summary>每个顶点的匹配对象，未匹配为 -1；长度等于顶点数。</summary>
        Collections::List<Int32> Match;

        /// <summary>成功增广次数。</summary>
        UInt64 Augmentations = 0;

        /// <summary>花朵收缩次数（每次收缩记一次，用于观察算法工作量）。</summary>
        UInt64 Contractions = 0;
    };

    /// <summary>König 定理的分解结果：最小点覆盖与最大独立集。</summary>
    struct VertexCoverResult final
    {
        /// <summary>最小点覆盖的大小，等于最大匹配数。</summary>
        Int32 Size = 0;

        /// <summary>点覆盖里的左侧顶点（升序）。</summary>
        Collections::List<Int32> LeftCover;

        /// <summary>点覆盖里的右侧顶点（升序）。</summary>
        Collections::List<Int32> RightCover;

        /// <summary>
        /// 最大独立集，左侧顶点用原下标、右侧顶点用 <c>leftCount + j</c> 编号（升序）。
        /// </summary>
        Collections::List<Int32> IndependentSet;

        /// <summary>底层最大匹配的边数。</summary>
        Int32 MatchingSize = 0;
    };

    /// <summary>流可行性审计结果。</summary>
    template <typename T>
    struct FlowAudit final
    {
        /// <summary>容量约束是否满足：0 ≤ flow ≤ capacity。</summary>
        bool CapacityOk = true;

        /// <summary>非源非汇节点是否守恒。</summary>
        bool ConservationOk = true;

        /// <summary>源点净流出是否等于报告值、汇点净流入是否等于报告值。</summary>
        bool TerminalOk = true;

        /// <summary>违约条目数（容量/守恒/端点合计）。</summary>
        Int32 Violations = 0;

        /// <summary>调用方声明的流值。</summary>
        Float64 ReportedValue = 0.0;

        /// <summary>按边流量重算出的源点净流出。</summary>
        Float64 ComputedValue = 0.0;

        /// <summary>三项检查是否全部通过。</summary>
        /// <returns>全部通过返回 true。</returns>
        [[nodiscard]] bool Passed() const noexcept
        {
            return CapacityOk && ConservationOk && TerminalOk && Violations == 0;
        }
    };

    /// <summary>二部图的一条边：左侧下标 → 右侧下标。</summary>
    struct BipartiteArc final
    {
        /// <summary>左侧顶点下标。</summary>
        Int32 Left = 0;

        /// <summary>右侧顶点下标。</summary>
        Int32 Right = 0;
    };

    /// <summary>一般图的一条无向边。</summary>
    struct UndirectedArc final
    {
        /// <summary>端点 A。</summary>
        Int32 First = 0;

        /// <summary>端点 B。</summary>
        Int32 Second = 0;
    };

    // ---- FlowGraph ----
    /// <summary>有向残量网络：容量、单位流费用、流量与最小割。</summary>
    /// <remarks>
    /// 每条 AddEdge 建立一对残量弧：正向弧剩余容量 = 容量，反向弧剩余容量 = 0。
    /// 边编号（AddEdge 的返回值）在整个网络生命周期内稳定，可直接用于
    /// FlowOn / ResidualCapacity / EdgeCapacity 查询。容量类型只支持算术类型，
    /// 负容量与 NaN / ±∞ 一律拒绝。
    /// </remarks>
    /// <typeparam name="T">容量与费用类型（整数或浮点）。</typeparam>
    template <typename T = Float64>
    class FlowGraph final
    {
    public:
        /// <summary>无效边编号，由 AddEdge / AddUndirectedEdge 在被拒绝时返回。</summary>
        static constexpr SizeType InvalidEdge = static_cast<SizeType>(-1);

        /// <summary>允许的最大顶点下标上界（防止误传下标导致的内存爆炸）。</summary>
        static constexpr SizeType MaxNodeCount = static_cast<SizeType>(1) << 22;

        /// <summary>最小割结果。</summary>
        struct CutResult final
        {
            /// <summary>割的源侧顶点（升序，含源点、不含汇点）。</summary>
            Collections::List<Int32> SourceSide;

            /// <summary>割容量，等于最大流值。</summary>
            Float64 Capacity = 0.0;
        };

    private:
        /// <summary>残量弧。</summary>
        struct Arc final
        {
            /// <summary>弧头。</summary>
            SizeType To = 0;

            /// <summary>反向弧在同一条边另一端的邻接表下标。</summary>
            SizeType Reverse = 0;

            /// <summary>剩余容量。</summary>
            T Residual = static_cast<T>(0);

            /// <summary>单位流费用（反向弧为正向的相反数）。</summary>
            T Cost = static_cast<T>(0);
        };

        /// <summary>原边记录。</summary>
        struct EdgeRecord final
        {
            /// <summary>起点。</summary>
            SizeType From = 0;

            /// <summary>终点。</summary>
            SizeType To = 0;

            /// <summary>正向弧在起点邻接表中的下标。</summary>
            SizeType Arc = 0;

            /// <summary>原始容量。</summary>
            T Capacity = static_cast<T>(0);

            /// <summary>单位流费用。</summary>
            T Cost = static_cast<T>(0);
        };

        template <typename U>
        friend class Dinic;

        template <typename U>
        friend class EdmondsKarp;

        template <typename U>
        friend class PushRelabel;

        template <typename U>
        friend class MinCostMaxFlow;

        /// <summary>邻接表，下标即顶点编号。</summary>
        std::vector<std::vector<Arc>> adjacency_;

        /// <summary>原边表，下标即边编号。</summary>
        std::vector<EdgeRecord> edges_;

        /// <summary>所有容量的累加值，供调用方构造量级相关容差。</summary>
        T totalCapacity_ = static_cast<T>(0);

        /// <summary>容量是否可接受：有限、非负。</summary>
        /// <param name="value">待检查的容量。</param>
        /// <returns>可接受返回 true。</returns>
        [[nodiscard]] static bool IsAcceptableCapacity(const T& value) noexcept
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                if (!std::isfinite(value)) { return false; }
            }
            if constexpr (std::is_signed_v<T>)
            {
                if (value < static_cast<T>(0)) { return false; }
            }
            return true;
        }

        /// <summary>费用是否可接受：有限；无符号类型只接受零。</summary>
        /// <param name="value">待检查的费用。</param>
        /// <returns>可接受返回 true。</returns>
        [[nodiscard]] static bool IsAcceptableCost(const T& value) noexcept
        {
            if constexpr (std::is_floating_point_v<T>)
            {
                if (!std::isfinite(value)) { return false; }
            }
            if constexpr (std::is_unsigned_v<T>)
            {
                if (!(value == static_cast<T>(0))) { return false; }
            }
            return true;
        }

        /// <summary>把邻接表扩到至少 count 个顶点。</summary>
        /// <param name="count">需要的顶点数。</param>
        void GrowNodes(SizeType count)
        {
            if (adjacency_.size() < count) { adjacency_.resize(count); }
        }

    public:
        /// <summary>构造空网络（0 个顶点、0 条边）。</summary>
        FlowGraph() = default;

        /// <summary>按顶点数构造没有边的网络。</summary>
        /// <param name="nodeCount">初始顶点数，超过 MaxNodeCount 时按 MaxNodeCount 截断。</param>
        explicit FlowGraph(SizeType nodeCount)
        {
            GrowNodes(nodeCount < MaxNodeCount ? nodeCount : MaxNodeCount);
        }

        /// <summary>顶点数。</summary>
        /// <returns>当前网络的顶点数。</returns>
        [[nodiscard]] SizeType NodeCount() const noexcept { return adjacency_.size(); }

        /// <summary>原边数（不含反向弧；AddUndirectedEdge 记 2 条）。</summary>
        /// <returns>边编号的取值范围。</returns>
        [[nodiscard]] SizeType EdgeCount() const noexcept { return edges_.size(); }

        /// <summary>所有容量的累加值。</summary>
        /// <returns>容量总和，可作为浮点容差的量级参考。</returns>
        [[nodiscard]] T TotalCapacity() const noexcept { return totalCapacity_; }

        /// <summary>清空网络（顶点、边、费用、流量全部丢弃）。</summary>
        void Clear() noexcept
        {
            adjacency_.clear();
            edges_.clear();
            totalCapacity_ = static_cast<T>(0);
        }

        /// <summary>把所有弧的剩余容量复位成原始容量（即流量清零）。</summary>
        void ClearFlows() noexcept
        {
            for (const EdgeRecord& record : edges_)
            {
                Arc& arc = adjacency_[record.From][record.Arc];
                arc.Residual = record.Capacity;
                adjacency_[record.To][arc.Reverse].Residual = static_cast<T>(0);
            }
        }

        /// <summary>边编号是否由本网络签发。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <returns>在本网络范围内返回 true。</returns>
        [[nodiscard]] bool ContainsEdge(SizeType edgeId) const noexcept
        {
            return edgeId < edges_.size();
        }

        /// <summary>判断边编号是否是有效编号（不校验是否属于本网络）。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <returns>不是 InvalidEdge 时返回 true。</returns>
        [[nodiscard]] static constexpr bool IsValidEdge(SizeType edgeId) noexcept
        {
            return edgeId != InvalidEdge;
        }

        /// <summary>添加有向边（费用为零）。</summary>
        /// <param name="from">起点，按需自动扩展顶点数。</param>
        /// <param name="to">终点，按需自动扩展顶点数。</param>
        /// <param name="capacity">容量，必须有限且非负。</param>
        /// <returns>边编号；容量非法或下标越界时返回 InvalidEdge。</returns>
        [[nodiscard]] SizeType AddEdge(SizeType from, SizeType to, const T& capacity)
        {
            SizeType edgeId = InvalidEdge;
            (void)TryAddEdge(from, to, capacity, edgeId);
            return edgeId;
        }

        /// <summary>添加带费用的有向边。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="capacity">容量，必须有限且非负。</param>
        /// <param name="cost">单位流费用，必须有限；无符号类型只接受零。</param>
        /// <returns>边编号；参数非法时返回 InvalidEdge。</returns>
        [[nodiscard]] SizeType AddEdge(SizeType from, SizeType to, const T& capacity, const T& cost)
        {
            SizeType edgeId = InvalidEdge;
            (void)TryAddEdgeWithCost(from, to, capacity, cost, edgeId);
            return edgeId;
        }

        /// <summary>以 bool 语义添加有向边（负容量在此返回 false）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="capacity">容量，必须有限且非负。</param>
        /// <param name="edgeId">成功时写入边编号，失败写入 InvalidEdge。</param>
        /// <returns>添加成功返回 true。</returns>
        [[nodiscard]] bool TryAddEdge(SizeType from, SizeType to, const T& capacity, SizeType& edgeId)
        {
            return TryAddEdgeWithCost(from, to, capacity, static_cast<T>(0), edgeId);
        }

        /// <summary>以 bool 语义添加带费用的有向边。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="capacity">容量，必须有限且非负。</param>
        /// <param name="cost">单位流费用，必须有限；无符号类型只接受零。</param>
        /// <param name="edgeId">成功时写入边编号，失败写入 InvalidEdge。</param>
        /// <returns>添加成功返回 true，参数非法返回 false。</returns>
        [[nodiscard]] bool TryAddEdgeWithCost(SizeType from, SizeType to, const T& capacity,
                                              const T& cost, SizeType& edgeId)
        {
            edgeId = InvalidEdge;
            if (from >= MaxNodeCount || to >= MaxNodeCount) { return false; }
            if (!IsAcceptableCapacity(capacity) || !IsAcceptableCost(cost)) { return false; }
            GrowNodes(from >= to ? from + 1 : to + 1);
            EdgeRecord record;
            record.From = from;
            record.To = to;
            record.Capacity = capacity;
            record.Cost = cost;
            record.Arc = adjacency_[from].size();
            if (from == to)
            {
                Arc forward;
                forward.To = to;
                forward.Reverse = record.Arc + 1;
                forward.Residual = capacity;
                forward.Cost = cost;
                Arc backward;
                backward.To = from;
                backward.Reverse = record.Arc;
                backward.Residual = static_cast<T>(0);
                backward.Cost = -cost;
                adjacency_[from].push_back(forward);
                adjacency_[from].push_back(backward);
            }
            else
            {
                Arc forward;
                forward.To = to;
                forward.Reverse = adjacency_[to].size();
                forward.Residual = capacity;
                forward.Cost = cost;
                Arc backward;
                backward.To = from;
                backward.Reverse = record.Arc;
                backward.Residual = static_cast<T>(0);
                backward.Cost = -cost;
                adjacency_[from].push_back(forward);
                adjacency_[to].push_back(backward);
            }
            totalCapacity_ += capacity;
            edgeId = edges_.size();
            edges_.push_back(record);
            return true;
        }

        /// <summary>同时添加一对反向有向边（各自独立容量，用于双向网络）。</summary>
        /// <param name="first">第一个端点。</param>
        /// <param name="second">第二个端点。</param>
        /// <param name="forwardCapacity">first → second 的容量。</param>
        /// <param name="backwardCapacity">second → first 的容量。</param>
        /// <param name="forwardEdge">成功时写入 first → second 的边编号。</param>
        /// <param name="backwardEdge">成功时写入 second → first 的边编号。</param>
        /// <returns>两条边都添加成功返回 true；否则不改动网络并返回 false。</returns>
        [[nodiscard]] bool TryAddEdgePair(SizeType first, SizeType second, const T& forwardCapacity,
                                          const T& backwardCapacity, SizeType& forwardEdge,
                                          SizeType& backwardEdge)
        {
            forwardEdge = InvalidEdge;
            backwardEdge = InvalidEdge;
            if (first >= MaxNodeCount || second >= MaxNodeCount) { return false; }
            if (!IsAcceptableCapacity(forwardCapacity) || !IsAcceptableCapacity(backwardCapacity)) { return false; }
            if (!TryAddEdge(first, second, forwardCapacity, forwardEdge)) { return false; }
            if (!TryAddEdge(second, first, backwardCapacity, backwardEdge))
            {
                forwardEdge = InvalidEdge;
                return false;
            }
            return true;
        }

        /// <summary>添加无向边：落地为一对容量相同的反向弧。</summary>
        /// <param name="first">端点 A。</param>
        /// <param name="second">端点 B。</param>
        /// <param name="capacity">两个方向的容量（各自独立，不共享）。</param>
        /// <returns>A → B 那条边的编号；参数非法时返回 InvalidEdge。</returns>
        [[nodiscard]] SizeType AddUndirectedEdge(SizeType first, SizeType second, const T& capacity)
        {
            SizeType forwardEdge = InvalidEdge;
            SizeType backwardEdge = InvalidEdge;
            if (!TryAddEdgePair(first, second, capacity, capacity, forwardEdge, backwardEdge)) { return InvalidEdge; }
            return forwardEdge;
        }

        /// <summary>边的起点。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <returns>起点下标；编号无效时返回 InvalidEdge。</returns>
        [[nodiscard]] SizeType EdgeFrom(SizeType edgeId) const noexcept
        {
            return ContainsEdge(edgeId) ? edges_[edgeId].From : InvalidEdge;
        }

        /// <summary>边的终点。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <returns>终点下标；编号无效时返回 InvalidEdge。</returns>
        [[nodiscard]] SizeType EdgeTo(SizeType edgeId) const noexcept
        {
            return ContainsEdge(edgeId) ? edges_[edgeId].To : InvalidEdge;
        }

        /// <summary>边的原始容量。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <returns>容量；编号无效时返回零。</returns>
        [[nodiscard]] T EdgeCapacity(SizeType edgeId) const noexcept
        {
            return ContainsEdge(edgeId) ? edges_[edgeId].Capacity : static_cast<T>(0);
        }

        /// <summary>边的单位流费用。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <returns>费用；编号无效时返回零。</returns>
        [[nodiscard]] T EdgeCost(SizeType edgeId) const noexcept
        {
            return ContainsEdge(edgeId) ? edges_[edgeId].Cost : static_cast<T>(0);
        }

        /// <summary>边的剩余容量。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <returns>剩余容量；编号无效时返回零。</returns>
        [[nodiscard]] T ResidualCapacity(SizeType edgeId) const noexcept
        {
            if (!ContainsEdge(edgeId)) { return static_cast<T>(0); }
            return adjacency_[edges_[edgeId].From][edges_[edgeId].Arc].Residual;
        }

        /// <summary>边上的当前流量。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <returns>容量减去剩余容量；编号无效时返回零。</returns>
        [[nodiscard]] T FlowOn(SizeType edgeId) const noexcept
        {
            if (!ContainsEdge(edgeId)) { return static_cast<T>(0); }
            const EdgeRecord& record = edges_[edgeId];
            return record.Capacity - adjacency_[record.From][record.Arc].Residual;
        }

        /// <summary>改写边的单位流费用（已存在的流不受影响）。</summary>
        /// <param name="edgeId">边编号。</param>
        /// <param name="cost">新的单位流费用，必须有限。</param>
        /// <returns>写入成功返回 true；编号无效或费用非法返回 false。</returns>
        [[nodiscard]] bool SetCost(SizeType edgeId, const T& cost) noexcept
        {
            if (!ContainsEdge(edgeId) || !IsAcceptableCost(cost)) { return false; }
            EdgeRecord& record = edges_[edgeId];
            record.Cost = cost;
            Arc& arc = adjacency_[record.From][record.Arc];
            arc.Cost = cost;
            adjacency_[record.To][arc.Reverse].Cost = -cost;
            return true;
        }

        /// <summary>用 Dinic 求最大流（会先清空旧流）。</summary>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>最大流值、增广次数与分层轮数。</returns>
        [[nodiscard]] MaxFlowResult<T> MaxFlow(SizeType source, SizeType sink);

        /// <summary>求最小割：先跑 Dinic，再按残量可达性划分源侧。</summary>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>割容量（等于最大流）与源侧顶点列表。</returns>
        [[nodiscard]] CutResult MinCut(SizeType source, SizeType sink);

        /// <summary>残量网络中从 source 出发可达的顶点（升序），用于 König 分解。</summary>
        /// <param name="source">起点；越界时返回空表。</param>
        /// <returns>可达顶点下标列表。</returns>
        [[nodiscard]] Collections::List<Int32> ResidualReachable(SizeType source) const;
    };

    // ---- Dinic ----
    /// <summary>Dinic 最大流：分层图 + 迭代 DFS + 当前弧优化。</summary>
    /// <remarks>
    /// 每轮 BFS 建层次图，再用显式栈上的 DFS 求阻塞流（递归换迭代以避免深图
    /// 爆栈）。当前弧数组让每条弧在单个阶段内只被检查常数次，因此复杂度为
    /// O(V²E)，单位容量图上 O(E·√E)。浮点容量下「剩余容量 &gt; 0」是精确比较，
    /// 但残量是加减出来的，微小正值会让增广次数略多于理论值。
    /// </remarks>
    /// <typeparam name="T">容量类型。</typeparam>
    template <typename T = Float64>
    class Dinic final
    {
    public:
        /// <summary>求最大流。</summary>
        /// <param name="network">残量网络，调用后其流被改写为该最大流。</param>
        /// <param name="source">源点，越界或等于汇点时直接返回零值结果。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>最大流值、增广次数与分层轮数。</returns>
        [[nodiscard]] static MaxFlowResult<T> Run(FlowGraph<T>& network, SizeType source, SizeType sink)
        {
            MaxFlowResult<T> result;
            const SizeType nodeCount = network.NodeCount();
            network.ClearFlows();
            if (source >= nodeCount || sink >= nodeCount || source == sink) { return result; }
            std::vector<Int32> level(nodeCount, Int32(-1));
            std::vector<SizeType> current(nodeCount, SizeType(0));
            while (BuildLevels(network, source, sink, level))
            {
                ++result.Phases;
                std::fill(current.begin(), current.end(), SizeType(0));
                while (true)
                {
                    const T pushed = AugmentOnce(network, source, sink, level, current);
                    if (!(pushed > static_cast<T>(0))) { break; }
                    result.Value += pushed;
                    ++result.Augmentations;
                }
            }
            return result;
        }

    private:
        /// <summary>BFS 建层次图。</summary>
        /// <param name="network">残量网络。</param>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <param name="level">输出：各顶点层次，不可达为 -1。</param>
        /// <returns>汇点可达时返回 true。</returns>
        [[nodiscard]] static bool BuildLevels(const FlowGraph<T>& network, SizeType source, SizeType sink,
                                              std::vector<Int32>& level)
        {
            std::fill(level.begin(), level.end(), Int32(-1));
            std::vector<SizeType> queue;
            queue.reserve(level.size());
            level[source] = 0;
            queue.push_back(source);
            for (SizeType head = 0; head < queue.size(); ++head)
            {
                const SizeType node = queue[head];
                for (const auto& arc : network.adjacency_[node])
                {
                    if (arc.Residual > static_cast<T>(0) && level[arc.To] < 0)
                    {
                        level[arc.To] = level[node] + 1;
                        queue.push_back(arc.To);
                    }
                }
            }
            return level[sink] >= 0;
        }

        /// <summary>用显式栈沿层次图推一次流。</summary>
        /// <param name="network">残量网络。</param>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <param name="level">层次图。</param>
        /// <param name="current">当前弧。</param>
        /// <returns>本次推入的流量；找不到路径时返回零。</returns>
        [[nodiscard]] static T AugmentOnce(FlowGraph<T>& network, SizeType source, SizeType sink,
                                           std::vector<Int32>& level, std::vector<SizeType>& current)
        {
            Collections::SmallVector<SizeType, 64> nodes;
            Collections::SmallVector<SizeType, 64> arcs;
            nodes.PushBack(source);
            while (!nodes.IsEmpty())
            {
                const SizeType node = nodes.Back();
                if (node == sink)
                {
                    T bottleneck = static_cast<T>(0);
                    for (SizeType index = 0; index < arcs.Count(); ++index)
                    {
                        const T residual = network.adjacency_[nodes[index]][arcs[index]].Residual;
                        if (index == 0 || residual < bottleneck) { bottleneck = residual; }
                    }
                    for (SizeType index = 0; index < arcs.Count(); ++index)
                    {
                        auto& arc = network.adjacency_[nodes[index]][arcs[index]];
                        arc.Residual -= bottleneck;
                        network.adjacency_[arc.To][arc.Reverse].Residual += bottleneck;
                    }
                    return bottleneck;
                }
                std::vector<typename FlowGraph<T>::Arc>& list = network.adjacency_[node];
                SizeType& cursor = current[node];
                bool descended = false;
                while (cursor < list.size())
                {
                    const auto& arc = list[cursor];
                    if (arc.Residual > static_cast<T>(0) && level[arc.To] == level[node] + 1)
                    {
                        descended = true;
                        break;
                    }
                    ++cursor;
                }
                if (descended)
                {
                    nodes.PushBack(list[cursor].To);
                    arcs.PushBack(cursor);
                }
                else
                {
                    level[node] = -1;
                    nodes.PopBack();
                    if (!arcs.IsEmpty())
                    {
                        arcs.PopBack();
                        ++current[nodes.Back()];
                    }
                }
            }
            return static_cast<T>(0);
        }
    };

    // ---- EdmondsKarp ----
    /// <summary>Edmonds-Karp 最大流：每次 BFS 找一条边数最少的增广路。</summary>
    /// <remarks>与 Dinic 共用同一张残量网络，专门用于交叉验证；复杂度 O(V·E²)。</remarks>
    /// <typeparam name="T">容量类型。</typeparam>
    template <typename T = Float64>
    class EdmondsKarp final
    {
    public:
        /// <summary>求最大流（覆盖式写入：先清零再增广）。</summary>
        /// <param name="network">残量网络，调用后其流被改写为该最大流。</param>
        /// <param name="source">源点；越界或等于汇点时返回零值结果。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>最大流值、增广次数与 BFS 轮数。</returns>
        [[nodiscard]] static MaxFlowResult<T> Run(FlowGraph<T>& network, SizeType source, SizeType sink)
        {
            MaxFlowResult<T> result;
            const SizeType nodeCount = network.NodeCount();
            network.ClearFlows();
            if (source >= nodeCount || sink >= nodeCount || source == sink) { return result; }
            std::vector<SizeType> parentArc(nodeCount, FlowGraph<T>::InvalidEdge);
            std::vector<SizeType> parentNode(nodeCount, FlowGraph<T>::InvalidEdge);
            while (FindPath(network, source, sink, parentArc, parentNode))
            {
                ++result.Phases;
                T bottleneck = network.adjacency_[parentNode[sink]][parentArc[sink]].Residual;
                for (SizeType walk = sink; walk != source; walk = parentNode[walk])
                {
                    const auto& arc = network.adjacency_[parentNode[walk]][parentArc[walk]];
                    if (arc.Residual < bottleneck) { bottleneck = arc.Residual; }
                }
                for (SizeType walk = sink; walk != source; walk = parentNode[walk])
                {
                    auto& arc = network.adjacency_[parentNode[walk]][parentArc[walk]];
                    arc.Residual -= bottleneck;
                    network.adjacency_[arc.To][arc.Reverse].Residual += bottleneck;
                }
                result.Value += bottleneck;
                ++result.Augmentations;
            }
            return result;
        }

    private:
        /// <summary>BFS 找一条残量最短增广路。</summary>
        /// <param name="network">残量网络。</param>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <param name="parentArc">输出：各顶点入弧在邻接表中的下标。</param>
        /// <param name="parentNode">输出：各顶点前驱，未访问为 InvalidEdge。</param>
        /// <returns>找到源到汇的残量路径时返回 true。</returns>
        [[nodiscard]] static bool FindPath(const FlowGraph<T>& network, SizeType source, SizeType sink,
                                           std::vector<SizeType>& parentArc, std::vector<SizeType>& parentNode)
        {
            std::fill(parentArc.begin(), parentArc.end(), FlowGraph<T>::InvalidEdge);
            std::fill(parentNode.begin(), parentNode.end(), FlowGraph<T>::InvalidEdge);
            std::vector<SizeType> queue;
            queue.reserve(parentArc.size());
            parentNode[source] = source;
            queue.push_back(source);
            for (SizeType head = 0; head < queue.size(); ++head)
            {
                const SizeType node = queue[head];
                for (SizeType index = 0; index < network.adjacency_[node].size(); ++index)
                {
                    const auto& arc = network.adjacency_[node][index];
                    if (!(arc.Residual > static_cast<T>(0)) ||
                        parentNode[arc.To] != FlowGraph<T>::InvalidEdge)
                    {
                        continue;
                    }
                    parentNode[arc.To] = node;
                    parentArc[arc.To] = index;
                    if (arc.To == sink) { return true; }
                    queue.push_back(arc.To);
                }
            }
            return false;
        }
    };

    // ---- PushRelabel ----
    /// <summary>最高标号预流推进 + gap 启发式。</summary>
    /// <remarks>
    /// 源点标号固定为 n 且不再变化，汇点永不进入活跃集，其余顶点按「最高标号优先」
    /// 推进余量。某标号的计数归零时，把标号严格介于该值与 n 之间的顶点抬到 n+1
    /// （gap 启发式），使被困的余量必须沿残量弧回推给源点。推进与重标号都严格单调，
    /// 故必然终止；结束时除源汇外余量全为 0，按残量反算的流自动守恒。
    /// 复杂度 O(V²·√E)（最坏 O(V³)），仅作交叉验证内核。
    /// </remarks>
    /// <typeparam name="T">容量类型。</typeparam>
    template <typename T = Float64>
    class PushRelabel final
    {
    public:
        /// <summary>求最大流（覆盖式写入：先清零再预流推进）。</summary>
        /// <param name="network">残量网络，调用后其流被改写为该最大流。</param>
        /// <param name="source">源点；越界或等于汇点时返回零值结果。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>最大流值；Augmentations 记推进次数，Phases 记重标号次数。</returns>
        [[nodiscard]] static MaxFlowResult<T> Run(FlowGraph<T>& network, SizeType source, SizeType sink)
        {
            MaxFlowResult<T> result;
            const SizeType nodeCount = network.NodeCount();
            network.ClearFlows();
            if (source >= nodeCount || sink >= nodeCount || source == sink) { return result; }
            const SizeType heightLimit = 2 * nodeCount + 2;
            std::vector<T> excess(nodeCount, static_cast<T>(0));
            std::vector<SizeType> height(nodeCount, 0);
            std::vector<SizeType> current(nodeCount, 0);
            std::vector<SizeType> labelCount(heightLimit, 0);
            std::vector<UInt8> queued(nodeCount, 0);
            std::vector<std::vector<SizeType>> buckets(heightLimit);
            height[source] = nodeCount;
            labelCount[0] = nodeCount - 1;
            labelCount[nodeCount] += 1;
            for (auto& arc : network.adjacency_[source])
            {
                if (!(arc.Residual > static_cast<T>(0))) { continue; }
                excess[arc.To] += arc.Residual;
                excess[source] -= arc.Residual;
                network.adjacency_[arc.To][arc.Reverse].Residual += arc.Residual;
                arc.Residual = static_cast<T>(0);
            }
            for (SizeType node = 0; node < nodeCount; ++node)
            {
                if (node != source && node != sink && excess[node] > static_cast<T>(0))
                {
                    queued[node] = 1;
                    buckets[0].push_back(node);
                }
            }
            SizeType highest = 0;
            while (true)
            {
                while (highest > 0 && buckets[highest].empty()) { --highest; }
                if (buckets[highest].empty()) { break; }
                const SizeType node = buckets[highest].back();
                buckets[highest].pop_back();
                if (queued[node] == 0) { continue; }
                queued[node] = 0;
                Discharge(network, source, sink, node, excess, height, current, labelCount, queued, buckets,
                          result, highest);
                if (excess[node] > static_cast<T>(0) && queued[node] == 0)
                {
                    queued[node] = 1;
                    buckets[height[node]].push_back(node);
                    if (height[node] > highest) { highest = height[node]; }
                }
            }
            result.Value = excess[sink];
            return result;
        }

    private:
        /// <summary>对单个活跃点做推进与重标号，直到其余量为 0。</summary>
        /// <param name="network">残量网络。</param>
        /// <param name="source">源点，永不重标号。</param>
        /// <param name="sink">汇点，永不被激活。</param>
        /// <param name="node">当前活跃点。</param>
        /// <param name="excess">余量表。</param>
        /// <param name="height">标号表。</param>
        /// <param name="current">当前弧。</param>
        /// <param name="labelCount">各标号计数，供 gap 启发式使用。</param>
        /// <param name="queued">顶点是否已在桶里。</param>
        /// <param name="buckets">按标号分组的活跃点桶。</param>
        /// <param name="result">累计推进次数与重标号次数。</param>
        /// <param name="highest">当前最高非空标号，可能被抬高。</param>
        static void Discharge(FlowGraph<T>& network, SizeType source, SizeType sink, SizeType node,
                              std::vector<T>& excess, std::vector<SizeType>& height,
                              std::vector<SizeType>& current, std::vector<SizeType>& labelCount,
                              std::vector<UInt8>& queued, std::vector<std::vector<SizeType>>& buckets,
                              MaxFlowResult<T>& result, SizeType& highest)
        {
            std::vector<typename FlowGraph<T>::Arc>& list = network.adjacency_[node];
            while (excess[node] > static_cast<T>(0))
            {
                if (current[node] >= list.size())
                {
                    Relabel(node, list, height, current, labelCount, queued, buckets, result, highest);
                    continue;
                }
                auto& arc = list[current[node]];
                if (arc.Residual > static_cast<T>(0) && height[node] == height[arc.To] + 1)
                {
                    const T amount = arc.Residual < excess[node] ? arc.Residual : excess[node];
                    arc.Residual -= amount;
                    network.adjacency_[arc.To][arc.Reverse].Residual += amount;
                    excess[arc.To] += amount;
                    excess[node] -= amount;
                    ++result.Augmentations;
                    if (arc.To != source && arc.To != sink && excess[arc.To] > static_cast<T>(0) &&
                        queued[arc.To] == 0)
                    {
                        queued[arc.To] = 1;
                        buckets[height[arc.To]].push_back(arc.To);
                        if (height[arc.To] > highest) { highest = height[arc.To]; }
                    }
                }
                else
                {
                    ++current[node];
                }
            }
        }

        /// <summary>重标号一个点，并在必要时执行 gap 启发式。</summary>
        /// <param name="node">待重标号的顶点。</param>
        /// <param name="list">该顶点的邻接表。</param>
        /// <param name="height">标号表。</param>
        /// <param name="current">当前弧，重标号后归零。</param>
        /// <param name="labelCount">各标号计数。</param>
        /// <param name="queued">桶内标记。</param>
        /// <param name="buckets">活跃点桶。</param>
        /// <param name="result">累计重标号次数。</param>
        /// <param name="highest">当前最高非空标号，gap 后可能被抬高。</param>
        static void Relabel(SizeType node, const std::vector<typename FlowGraph<T>::Arc>& list,
                            std::vector<SizeType>& height, std::vector<SizeType>& current,
                            std::vector<SizeType>& labelCount, std::vector<UInt8>& queued,
                            std::vector<std::vector<SizeType>>& buckets, MaxFlowResult<T>& result,
                            SizeType& highest)
        {
            const SizeType nodeCount = height.size();
            const SizeType top = labelCount.size() - 1;
            SizeType best = top;
            for (const auto& arc : list)
            {
                if (arc.Residual > static_cast<T>(0) && height[arc.To] + 1 < best) { best = height[arc.To] + 1; }
            }
            const SizeType previous = height[node];
            --labelCount[previous];
            ++result.Phases;
            if (previous < nodeCount && labelCount[previous] == 0)
            {
                const SizeType gapTarget = nodeCount + 1;
                for (SizeType other = 0; other < nodeCount; ++other)
                {
                    if (height[other] > previous && height[other] < nodeCount)
                    {
                        --labelCount[height[other]];
                        height[other] = gapTarget;
                        ++labelCount[gapTarget];
                        if (queued[other] != 0) { buckets[gapTarget].push_back(other); }
                    }
                }
                if (highest < gapTarget && best > previous) { highest = highest > gapTarget ? highest : gapTarget; }
            }
            height[node] = best;
            ++labelCount[best];
            current[node] = 0;
        }
    };

    // ---- FlowGraph 的对外入口（依赖 Dinic 完整定义，故在类外定义） ----
    /// <summary>用 Dinic 计算最大流（覆盖式写入，旧流会被清零）。</summary>
    /// <param name="source">源点。</param>
    /// <param name="sink">汇点。</param>
    /// <returns>最大流值、增广次数与分层轮数；源点越界或等于汇点时返回零值结果。</returns>
    template <typename T>
    [[nodiscard]] MaxFlowResult<T> FlowGraph<T>::MaxFlow(SizeType source, SizeType sink)
    {
        return Dinic<T>::Run(*this, source, sink);
    }

    /// <summary>最小割：先跑最大流，再取残量网络中源点可达的顶点集合。</summary>
    /// <param name="source">源点。</param>
    /// <param name="sink">汇点。</param>
    /// <returns>割容量（等于最大流）与源侧顶点列表；下标越界时返回空结果。</returns>
    template <typename T>
    [[nodiscard]] typename FlowGraph<T>::CutResult FlowGraph<T>::MinCut(SizeType source, SizeType sink)
    {
        CutResult cut;
        const SizeType nodeCount = NodeCount();
        if (source >= nodeCount || sink >= nodeCount || source == sink) { return cut; }
        const MaxFlowResult<T> flow = Dinic<T>::Run(*this, source, sink);
        cut.Capacity = static_cast<Float64>(flow.Value);
        std::vector<UInt8> reachable(nodeCount, 0);
        std::vector<SizeType> queue;
        queue.reserve(nodeCount);
        reachable[source] = 1;
        queue.push_back(source);
        for (SizeType head = 0; head < queue.size(); ++head)
        {
            const SizeType node = queue[head];
            for (const Arc& arc : adjacency_[node])
            {
                if (arc.Residual > static_cast<T>(0) && reachable[arc.To] == 0)
                {
                    reachable[arc.To] = 1;
                    queue.push_back(arc.To);
                }
            }
        }
        for (SizeType node = 0; node < nodeCount; ++node)
        {
            if (reachable[node] != 0) { cut.SourceSide.Add(static_cast<Int32>(node)); }
        }
        return cut;
    }

    // ---- ValidateFlow ----
    /// <summary>审计一条流：容量约束、中间点守恒、源汇净流与报告值一致。</summary>
    /// <param name="network">已写入流量的残量网络。</param>
    /// <param name="source">源点；与汇点相同或越界时跳过端点检查。</param>
    /// <param name="sink">汇点。</param>
    /// <param name="reportedValue">调用方声明的流值。</param>
    /// <param name="relativeTolerance">相对容差，乘以 (1 + 容量总和) 得绝对容差。</param>
    /// <returns>三项检查的通过情况、违约计数与按边流量重算出的流值。</returns>
    template <typename T>
    [[nodiscard]] FlowAudit<T> ValidateFlow(const FlowGraph<T>& network, SizeType source, SizeType sink,
                                           const T& reportedValue, double relativeTolerance = 1e-9)
    {
        FlowAudit<T> audit;
        const SizeType nodeCount = network.NodeCount();
        const double scale = 1.0 + std::abs(static_cast<double>(network.TotalCapacity()));
        const double tolerance = relativeTolerance * scale;
        audit.ReportedValue = static_cast<double>(reportedValue);
        std::vector<double> net(nodeCount, 0.0);
        for (SizeType index = 0; index < network.EdgeCount(); ++index)
        {
            const SizeType from = network.EdgeFrom(index);
            const SizeType to = network.EdgeTo(index);
            const double flow = static_cast<double>(network.FlowOn(index));
            const double capacity = static_cast<double>(network.EdgeCapacity(index));
            if (flow < -tolerance || flow > capacity + tolerance)
            {
                audit.CapacityOk = false;
                ++audit.Violations;
            }
            if (from < nodeCount) { net[from] += flow; }
            if (to < nodeCount) { net[to] -= flow; }
        }
        for (SizeType node = 0; node < nodeCount; ++node)
        {
            if (node == source || node == sink) { continue; }
            if (std::abs(net[node]) > tolerance)
            {
                audit.ConservationOk = false;
                ++audit.Violations;
            }
        }
        if (source < nodeCount && sink < nodeCount && source != sink)
        {
            audit.ComputedValue = net[source];
            if (std::abs(net[source] - audit.ReportedValue) > tolerance ||
                std::abs(net[sink] + audit.ReportedValue) > tolerance)
            {
                audit.TerminalOk = false;
                ++audit.Violations;
            }
        }
        return audit;
    }

    // ---- MinCostMaxFlow ----
    /// <summary>最小费用流：逐次最短路 + Johnson 势（Dijkstra），允许负费用边。</summary>
    /// <remarks>
    /// 逐次最短路要求每轮的 reduced cost（cost + pot[u] - pot[v]）非负，否则
    /// Dijkstra 失效。这里的做法是：推流前先用一次 Bellman-Ford 从源点算出初始
    /// 势（把负费用边一次处理掉，顺带检出负环），之后每轮按 pot[v] += dist[v]
    /// 累积。初始势给出的是「从源点出发到各点的真实最短距离」，因此第一轮起全部
    /// reduced cost 就非负，负费用边可以出现在初始图里。
    /// 负环判据：Bellman-Ford 在第 V 轮仍能松弛，或存在从源点可达的负环 —— 此时
    /// 最小费用问题无下界，返回 Feasible = false 且不推任何流。
    /// 整数费用全程只用加减与比较，结果精确；浮点费用的势会累积 O(迭代 × eps)
    /// 的偏差，最优性只在容差内成立。容量为 0 的边、自环、并行边都允许。
    /// </remarks>
    /// <typeparam name="T">容量与费用类型。</typeparam>
    template <typename T = Float64>
    class MinCostMaxFlow final
    {
    public:
        /// <summary>求最小费用最大流（一直增广到无路可走）。</summary>
        /// <param name="network">残量网络，调用后其流被改写为最小费用最大流。</param>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>流量、费用、迭代次数与可行性。</returns>
        [[nodiscard]] static MinCostFlowResult<T> Run(FlowGraph<T>& network, SizeType source, SizeType sink)
        {
            return Solve(network, source, sink, static_cast<T>(0), false);
        }

        /// <summary>求指定流量的最小费用流；送不到目标流量时 Feasible = false。</summary>
        /// <param name="network">残量网络，调用后其流被改写为最小费用流。</param>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <param name="targetFlow">目标流量，必须非负，超出可达上限时按最大流处理并判不可行。</param>
        /// <returns>实际流量（可能小于目标）、费用、迭代次数与可行性。</returns>
        [[nodiscard]] static MinCostFlowResult<T> RunForFlow(FlowGraph<T>& network, SizeType source,
                                                             SizeType sink, const T& targetFlow)
        {
            return Solve(network, source, sink, targetFlow, true);
        }

        /// <summary>检测从源点可达的负环（存在则最小费用问题无界）。</summary>
        /// <param name="network">待检查的残量网络，只看原始容量。</param>
        /// <param name="source">起点；越界时返回 false。</param>
        /// <returns>存在源点可达的负环返回 true。</returns>
        [[nodiscard]] static bool HasNegativeCycle(const FlowGraph<T>& network, SizeType source)
        {
            std::vector<double> potential;
            return !InitialPotentials(network, source, potential);
        }

    private:

        /// <summary>Bellman-Ford：算出初始势并顺带检出可达负环。</summary>
        /// <param name="network">残量网络。</param>
        /// <param name="source">起点。</param>
        /// <param name="potential">输出：各顶点的初始势（源点为 0）；有负环时内容无意义。</param>
        /// <returns>没有可达负环返回 true。</returns>
        [[nodiscard]] static bool InitialPotentials(const FlowGraph<T>& network, SizeType source,
                                                    std::vector<double>& potential)
        {
            const SizeType nodeCount = network.NodeCount();
            potential.assign(nodeCount, 0.0);
            if (source >= nodeCount) { return true; }
            const double infinity = std::numeric_limits<double>::infinity();
            std::vector<double> distance(nodeCount, infinity);
            distance[source] = 0.0;
            for (SizeType round = 0; round < nodeCount; ++round)
            {
                bool relaxed = false;
                for (SizeType node = 0; node < nodeCount; ++node)
                {
                    if (distance[node] == infinity) { continue; }
                    for (const auto& arc : network.adjacency_[node])
                    {
                        if (!(arc.Residual > static_cast<T>(0))) { continue; }
                        const double candidate = distance[node] + static_cast<double>(arc.Cost);
                        if (candidate < distance[arc.To] - 1e-12)
                        {
                            distance[arc.To] = candidate;
                            relaxed = true;
                        }
                    }
                }
                if (!relaxed)
                {
                    for (SizeType node = 0; node < nodeCount; ++node)
                    {
                        potential[node] = distance[node] == infinity ? 0.0 : distance[node];
                    }
                    return true;
                }
            }
            return false;
        }

        /// <summary>逐次最短路主体。</summary>
        /// <param name="network">残量网络。</param>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <param name="targetFlow">目标流量。</param>
        /// <param name="limited">true 表示达到目标流量即停，false 表示一直增广。</param>
        /// <returns>流量、费用、迭代次数与可行性。</returns>
        [[nodiscard]] static MinCostFlowResult<T> Solve(FlowGraph<T>& network, SizeType source, SizeType sink,
                                                        const T& targetFlow, bool limited)
        {
            MinCostFlowResult<T> result;
            const SizeType nodeCount = network.NodeCount();
            network.ClearFlows();
            if (source >= nodeCount || sink >= nodeCount || source == sink)
            {
                result.Feasible = !limited || !(targetFlow > static_cast<T>(0));
                return result;
            }
            if (limited && targetFlow < static_cast<T>(0)) { return result; }
            std::vector<double> initial;
            if (!InitialPotentials(network, source, initial)) { return result; }
            std::vector<T> potential(nodeCount, static_cast<T>(0));
            for (SizeType node = 0; node < nodeCount; ++node)
            {
                potential[node] = static_cast<T>(initial[node]);
            }
            std::vector<T> distance(nodeCount, static_cast<T>(0));
            std::vector<SizeType> parentArc(nodeCount, FlowGraph<T>::InvalidEdge);
            std::vector<SizeType> parentNode(nodeCount, FlowGraph<T>::InvalidEdge);
            while (true)
            {
                if (limited && !(result.Flow < targetFlow))
                {
                    result.Feasible = true;
                    break;
                }
                if (!ShortestPath(network, source, sink, potential, distance, parentArc, parentNode))
                {
                    result.Feasible = !limited;
                    break;
                }
                T bottleneck = network.adjacency_[parentNode[sink]][parentArc[sink]].Residual;
                for (SizeType walk = sink; walk != source; walk = parentNode[walk])
                {
                    const auto& arc = network.adjacency_[parentNode[walk]][parentArc[walk]];
                    if (arc.Residual < bottleneck) { bottleneck = arc.Residual; }
                }
                if (limited && targetFlow - result.Flow < bottleneck) { bottleneck = targetFlow - result.Flow; }
                if (!(bottleneck > static_cast<T>(0)))
                {
                    result.Feasible = !limited;
                    break;
                }
                T unitCost = static_cast<T>(0);
                for (SizeType walk = sink; walk != source; walk = parentNode[walk])
                {
                    auto& arc = network.adjacency_[parentNode[walk]][parentArc[walk]];
                    unitCost += arc.Cost;
                    arc.Residual -= bottleneck;
                    network.adjacency_[arc.To][arc.Reverse].Residual += bottleneck;
                }
                result.Flow += bottleneck;
                result.Cost += bottleneck * unitCost;
                ++result.Iterations;
            }
            return result;
        }

        /// <summary>带势函数的 Dijkstra，求 reduced cost 意义下的最短路。</summary>
        /// <param name="network">残量网络。</param>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <param name="potential">势；求到路径后就地更新为 pot += dist。</param>
        /// <param name="distance">输出：各顶点在 reduced cost 下的距离。</param>
        /// <param name="parentArc">输出：路径上的入弧下标。</param>
        /// <param name="parentNode">输出：路径上的前驱。</param>
        /// <returns>汇点可达时返回 true。</returns>
        [[nodiscard]] static bool ShortestPath(const FlowGraph<T>& network, SizeType source, SizeType sink,
                                              std::vector<T>& potential, std::vector<T>& distance,
                                              std::vector<SizeType>& parentArc, std::vector<SizeType>& parentNode)
        {
            const SizeType nodeCount = network.NodeCount();
            const T infinity = std::numeric_limits<T>::max();
            std::fill(distance.begin(), distance.end(), infinity);
            std::fill(parentArc.begin(), parentArc.end(), FlowGraph<T>::InvalidEdge);
            std::fill(parentNode.begin(), parentNode.end(), FlowGraph<T>::InvalidEdge);
            using Entry = std::pair<T, SizeType>;
            std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> queue;
            distance[source] = static_cast<T>(0);
            queue.push(Entry(static_cast<T>(0), source));
            while (!queue.empty())
            {
                const Entry entry = queue.top();
                queue.pop();
                const SizeType node = entry.second;
                if (entry.first > distance[node]) { continue; }
                for (SizeType index = 0; index < network.adjacency_[node].size(); ++index)
                {
                    const auto& arc = network.adjacency_[node][index];
                    if (!(arc.Residual > static_cast<T>(0))) { continue; }
                    const T reduced = arc.Cost + potential[node] - potential[arc.To];
                    if (reduced < static_cast<T>(0)) { continue; }
                    const T candidate = distance[node] + reduced;
                    if (candidate < distance[arc.To])
                    {
                        distance[arc.To] = candidate;
                        parentNode[arc.To] = node;
                        parentArc[arc.To] = index;
                        queue.push(Entry(candidate, arc.To));
                    }
                }
            }
            if (parentNode[sink] == FlowGraph<T>::InvalidEdge) { return false; }
            for (SizeType node = 0; node < nodeCount; ++node)
            {
                if (distance[node] != infinity) { potential[node] += distance[node]; }
            }
            return true;
        }
    };

    // ---- HopcroftKarp ----
    /// <summary>Hopcroft-Karp 二部匹配：O(E·√V)，按最短增广路分层批量增广。</summary>
    /// <remarks>
    /// 每轮 BFS 从所有空闲左点出发，只沿「未匹配边 → 匹配边」交替前进，标出最短
    /// 增广路长度；随后 DFS 一次性找出该长度的极大增广路集合。单位容量二部图上
    /// 轮数为 O(√V)，因此比逐条找路的 Kuhn 少一个量级。左右两侧顶点各自从 0
    /// 编号，不共享下标空间；越界的边直接忽略而不是报错。
    /// </remarks>
    class HopcroftKarp final
    {
    public:
        /// <summary>求最大匹配。</summary>
        /// <param name="edges">边表，Left / Right 都是各自侧的下标。</param>
        /// <param name="leftCount">左侧顶点数，负数按 0 处理。</param>
        /// <param name="rightCount">右侧顶点数，负数按 0 处理。</param>
        /// <returns>匹配大小、两侧的匹配数组、增广路总数与 BFS 轮数。</returns>
        [[nodiscard]] static BipartiteMatchingResult Solve(const Collections::List<BipartiteArc>& edges,
                                                           Int32 leftCount, Int32 rightCount)
        {
            BipartiteMatchingResult result;
            result.LeftMatch.Resize(leftCount < 0 ? 0 : static_cast<SizeType>(leftCount), Int32(-1));
            result.RightMatch.Resize(rightCount < 0 ? 0 : static_cast<SizeType>(rightCount), Int32(-1));
            if (leftCount <= 0 || rightCount <= 0) { return result; }
            std::vector<std::vector<Int32>> adjacency(static_cast<SizeType>(leftCount));
            CollectAdjacency(edges, leftCount, rightCount, adjacency);
            std::vector<Int32> matchLeft(static_cast<SizeType>(leftCount), -1);
            std::vector<Int32> matchRight(static_cast<SizeType>(rightCount), -1);
            std::vector<Int32> distance(static_cast<SizeType>(leftCount), -1);
            while (true)
            {
                std::vector<Int32> queue;
                queue.reserve(static_cast<SizeType>(leftCount));
                for (Int32 left = 0; left < leftCount; ++left)
                {
                    if (matchLeft[static_cast<SizeType>(left)] < 0)
                    {
                        distance[static_cast<SizeType>(left)] = 0;
                        queue.push_back(left);
                    }
                    else
                    {
                        distance[static_cast<SizeType>(left)] = -1;
                    }
                }
                bool foundFree = false;
                for (SizeType head = 0; head < queue.size(); ++head)
                {
                    const Int32 left = queue[head];
                    for (const Int32 right : adjacency[static_cast<SizeType>(left)])
                    {
                        const Int32 partner = matchRight[static_cast<SizeType>(right)];
                        if (partner < 0)
                        {
                            foundFree = true;
                            continue;
                        }
                        if (distance[static_cast<SizeType>(partner)] < 0)
                        {
                            distance[static_cast<SizeType>(partner)] =
                                distance[static_cast<SizeType>(left)] + 1;
                            queue.push_back(partner);
                        }
                    }
                }
                if (!foundFree) { break; }
                ++result.Phases;
                for (Int32 left = 0; left < leftCount; ++left)
                {
                    if (matchLeft[static_cast<SizeType>(left)] < 0 &&
                        TryAugment(static_cast<SizeType>(left), adjacency, matchLeft, matchRight, distance))
                    {
                        ++result.Size;
                        ++result.Augmentations;
                    }
                }
            }
            for (Int32 left = 0; left < leftCount; ++left)
            {
                result.LeftMatch[static_cast<SizeType>(left)] = matchLeft[static_cast<SizeType>(left)];
            }
            for (Int32 right = 0; right < rightCount; ++right)
            {
                result.RightMatch[static_cast<SizeType>(right)] = matchRight[static_cast<SizeType>(right)];
            }
            return result;
        }

        /// <summary>把边表转成左到右的邻接表，越界边被丢弃。</summary>
        /// <param name="edges">边表。</param>
        /// <param name="leftCount">左侧顶点数。</param>
        /// <param name="rightCount">右侧顶点数。</param>
        /// <param name="adjacency">输出：左侧邻接表。</param>
        static void CollectAdjacency(const Collections::List<BipartiteArc>& edges, Int32 leftCount,
                                     Int32 rightCount, std::vector<std::vector<Int32>>& adjacency)
        {
            adjacency.assign(static_cast<SizeType>(leftCount < 0 ? 0 : leftCount), std::vector<Int32>());
            for (SizeType index = 0; index < edges.Count(); ++index)
            {
                const Int32 left = edges[index].Left;
                const Int32 right = edges[index].Right;
                if (left < 0 || left >= leftCount || right < 0 || right >= rightCount) { continue; }
                adjacency[static_cast<SizeType>(left)].push_back(right);
            }
        }

    private:
        /// <summary>沿分层做一次 DFS 增广。</summary>
        /// <param name="left">当前左侧顶点。</param>
        /// <param name="adjacency">左到右的邻接表。</param>
        /// <param name="matchLeft">左侧匹配数组。</param>
        /// <param name="matchRight">右侧匹配数组。</param>
        /// <param name="distance">左侧顶点的分层距离。</param>
        /// <returns>找到并翻转一条增广路返回 true。</returns>
        [[nodiscard]] static bool TryAugment(SizeType left, const std::vector<std::vector<Int32>>& adjacency,
                                             std::vector<Int32>& matchLeft, std::vector<Int32>& matchRight,
                                             std::vector<Int32>& distance)
        {
            for (const Int32 right : adjacency[left])
            {
                const Int32 partner = matchRight[static_cast<SizeType>(right)];
                if (partner < 0 ||
                    (distance[static_cast<SizeType>(partner)] == distance[left] + 1 &&
                     TryAugment(static_cast<SizeType>(partner), adjacency, matchLeft, matchRight, distance)))
                {
                    matchLeft[left] = right;
                    matchRight[static_cast<SizeType>(right)] = static_cast<Int32>(left);
                    return true;
                }
            }
            distance[left] = -1;
            return false;
        }
    };

    // ---- KuhnMatching ----
    /// <summary>Kuhn 二部匹配：逐个左点找一条增广路，O(V·E)。</summary>
    /// <remarks>
    /// 用于与 Hopcroft-Karp 交叉验证匹配大小。每次只为一个空闲左点找任意一条
    /// 增广路，找到即翻转；增广次数因此远多于 Hopcroft-Karp，但匹配大小必须
    /// 完全相同。右侧访问标记按轮清空，因此单轮内每个右点只尝试一次。
    /// </remarks>
    class KuhnMatching final
    {
    public:
        /// <summary>求最大匹配。</summary>
        /// <param name="edges">边表。</param>
        /// <param name="leftCount">左侧顶点数，负数按 0 处理。</param>
        /// <param name="rightCount">右侧顶点数，负数按 0 处理。</param>
        /// <returns>匹配大小、两侧的匹配数组；增广次数按单条增广路计。</returns>
        [[nodiscard]] static BipartiteMatchingResult Solve(const Collections::List<BipartiteArc>& edges,
                                                           Int32 leftCount, Int32 rightCount)
        {
            BipartiteMatchingResult result;
            result.LeftMatch.Resize(leftCount < 0 ? 0 : static_cast<SizeType>(leftCount), Int32(-1));
            result.RightMatch.Resize(rightCount < 0 ? 0 : static_cast<SizeType>(rightCount), Int32(-1));
            if (leftCount <= 0 || rightCount <= 0) { return result; }
            std::vector<std::vector<Int32>> adjacency(static_cast<SizeType>(leftCount));
            HopcroftKarp::CollectAdjacency(edges, leftCount, rightCount, adjacency);
            std::vector<Int32> matchLeft(static_cast<SizeType>(leftCount), -1);
            std::vector<Int32> matchRight(static_cast<SizeType>(rightCount), -1);
            std::vector<UInt8> visited(static_cast<SizeType>(rightCount), 0);
            for (Int32 left = 0; left < leftCount; ++left)
            {
                std::fill(visited.begin(), visited.end(), UInt8(0));
                ++result.Phases;
                if (TryKuhn(static_cast<SizeType>(left), adjacency, matchLeft, matchRight, visited))
                {
                    ++result.Size;
                    ++result.Augmentations;
                }
            }
            for (Int32 left = 0; left < leftCount; ++left)
            {
                result.LeftMatch[static_cast<SizeType>(left)] = matchLeft[static_cast<SizeType>(left)];
            }
            for (Int32 right = 0; right < rightCount; ++right)
            {
                result.RightMatch[static_cast<SizeType>(right)] = matchRight[static_cast<SizeType>(right)];
            }
            return result;
        }

    private:
        /// <summary>为一个左侧顶点递归找增广路。</summary>
        /// <param name="left">当前左侧顶点。</param>
        /// <param name="adjacency">左到右的邻接表。</param>
        /// <param name="matchLeft">左侧匹配数组。</param>
        /// <param name="matchRight">右侧匹配数组。</param>
        /// <param name="visited">本轮右侧顶点访问标记。</param>
        /// <returns>找到并翻转一条增广路返回 true。</returns>
        [[nodiscard]] static bool TryKuhn(SizeType left, const std::vector<std::vector<Int32>>& adjacency,
                                          std::vector<Int32>& matchLeft, std::vector<Int32>& matchRight,
                                          std::vector<UInt8>& visited)
        {
            for (const Int32 right : adjacency[left])
            {
                if (visited[static_cast<SizeType>(right)] != 0) { continue; }
                visited[static_cast<SizeType>(right)] = 1;
                const Int32 partner = matchRight[static_cast<SizeType>(right)];
                if (partner < 0 ||
                    TryKuhn(static_cast<SizeType>(partner), adjacency, matchLeft, matchRight, visited))
                {
                    matchLeft[left] = right;
                    matchRight[static_cast<SizeType>(right)] = static_cast<Int32>(left);
                    return true;
                }
            }
            return false;
        }
    };

    // ---- BipartiteCover（König 定理） ----
    /// <summary>由 König 定理导出二部图最小点覆盖与最大独立集。</summary>
    /// <remarks>
    /// 构造 s→左（容量 1）、左→右（容量 1，仅对存在的边）、右→t（容量 1）的单位
    /// 容量网络；最小割给出最大匹配。记残量网络中源点可达集合为 R，则最小点覆盖
    /// 为 (左 \ R) ∪ (右 ∩ R)，最大独立集取补集。独立集里右侧顶点用
    /// <c>leftCount + j</c> 编号，避免与左侧下标冲突。
    /// </remarks>
    class BipartiteCover final
    {
    public:
        /// <summary>求最小点覆盖与最大独立集。</summary>
        /// <param name="edges">边表，越界边被忽略。</param>
        /// <param name="leftCount">左侧顶点数，负数按 0 处理。</param>
        /// <param name="rightCount">右侧顶点数，负数按 0 处理。</param>
        /// <returns>覆盖大小、两侧覆盖顶点、独立集与底层匹配大小。</returns>
        [[nodiscard]] static VertexCoverResult Solve(const Collections::List<BipartiteArc>& edges,
                                                     Int32 leftCount, Int32 rightCount)
        {
            VertexCoverResult result;
            if (leftCount < 0 || rightCount < 0) { return result; }
            const SizeType left = static_cast<SizeType>(leftCount);
            const SizeType right = static_cast<SizeType>(rightCount);
            FlowGraph<Int32> network(left + right + 2);
            const SizeType source = left + right;
            const SizeType sink = source + 1;
            SizeType edgeId = FlowGraph<Int32>::InvalidEdge;
            for (SizeType node = 0; node < left; ++node)
            {
                (void)network.TryAddEdge(source, node, Int32(1), edgeId);
            }
            for (SizeType node = 0; node < right; ++node)
            {
                (void)network.TryAddEdge(left + node, sink, Int32(1), edgeId);
            }
            for (SizeType index = 0; index < edges.Count(); ++index)
            {
                const Int32 from = edges[index].Left;
                const Int32 to = edges[index].Right;
                if (from < 0 || static_cast<SizeType>(from) >= left || to < 0 ||
                    static_cast<SizeType>(to) >= right)
                {
                    continue;
                }
                (void)network.TryAddEdge(static_cast<SizeType>(from), left + static_cast<SizeType>(to),
                                         Int32(1), edgeId);
            }
            const MaxFlowResult<Int32> flow = Dinic<Int32>::Run(network, source, sink);
            result.MatchingSize = flow.Value;
            const Collections::List<Int32> reachable = network.ResidualReachable(source);
            std::vector<UInt8> onSourceSide(left + right + 2, 0);
            for (SizeType index = 0; index < reachable.Count(); ++index)
            {
                onSourceSide[static_cast<SizeType>(reachable[index])] = 1;
            }
            for (SizeType node = 0; node < left; ++node)
            {
                if (onSourceSide[node] == 0) { result.LeftCover.Add(static_cast<Int32>(node)); }
                else
                {
                    result.IndependentSet.Add(static_cast<Int32>(node));
                }
            }
            for (SizeType node = 0; node < right; ++node)
            {
                if (onSourceSide[left + node] != 0) { result.RightCover.Add(static_cast<Int32>(node)); }
                else
                {
                    result.IndependentSet.Add(static_cast<Int32>(leftCount) + static_cast<Int32>(node));
                }
            }
            result.Size = static_cast<Int32>(result.LeftCover.Count() + result.RightCover.Count());
            result.IndependentSet.Sort();
            return result;
        }
    };

    // ---- FlowGraph::ResidualReachable（类外定义） ----
    /// <summary>残量网络中从 source 出发可达的顶点集合。</summary>
    /// <param name="source">起点；越界时返回空表。</param>
    /// <returns>可达顶点下标（升序，含 source 自身）。</returns>
    template <typename T>
    [[nodiscard]] Collections::List<Int32> FlowGraph<T>::ResidualReachable(SizeType source) const
    {
        Collections::List<Int32> reachable;
        const SizeType nodeCount = NodeCount();
        if (source >= nodeCount) { return reachable; }
        std::vector<UInt8> seen(nodeCount, 0);
        std::vector<SizeType> queue;
        queue.reserve(nodeCount);
        seen[source] = 1;
        queue.push_back(source);
        for (SizeType head = 0; head < queue.size(); ++head)
        {
            const SizeType node = queue[head];
            for (const Arc& arc : adjacency_[node])
            {
                if (arc.Residual > static_cast<T>(0) && seen[arc.To] == 0)
                {
                    seen[arc.To] = 1;
                    queue.push_back(arc.To);
                }
            }
        }
        for (SizeType node = 0; node < nodeCount; ++node)
        {
            if (seen[node] != 0) { reachable.Add(static_cast<Int32>(node)); }
        }
        return reachable;
    }

    // ---- BlossomMatching（Edmonds 开花算法） ----
    /// <summary>一般图最大基数匹配：Edmonds 开花算法（交替森林 + 收缩），O(V³)。</summary>
    /// <remarks>
    /// 非二部图里增广路可能穿过奇环（花）。本实现沿用「交替森林 + 最近公共祖先
    /// + 收缩」的经典形式：BFS 从空闲根长交替树，遇到两个外点之间的边就找到一朵
    /// 花，用 LCA 定位基点，把花内顶点重新挂到基点下并压回队列；收缩后找到的增广
    /// 路靠改写过的父指针自然展开。每次搜索 O(E·V)（收缩时重扫全部顶点），外层至多
    /// V 个根，总 O(V³)。自环与重复边被 base 判定自然吸收，不改变结果。
    /// 已用 networkx 在 n ≤ 40 的随机图与若干奇环图（C5 / C7 / 两个花相连 / Petersen）
    /// 上逐例比对匹配大小，0 处不符。
    /// </remarks>
    class BlossomMatching final
    {
    public:
        /// <summary>求一般图最大基数匹配。</summary>
        /// <param name="edges">无向边表；自环被忽略，重复边不影响结果。</param>
        /// <param name="nodeCount">顶点数，负数按 0 处理。</param>
        /// <returns>匹配大小、每个顶点的匹配对象（-1 表示未匹配）、增广次数与收缩次数。</returns>
        [[nodiscard]] static GeneralMatchingResult Solve(const Collections::List<UndirectedArc>& edges,
                                                         Int32 nodeCount)
        {
            GeneralMatchingResult result;
            if (nodeCount <= 0) { return result; }
            const SizeType count = static_cast<SizeType>(nodeCount);
            std::vector<std::vector<Int32>> adjacency(count);
            for (SizeType index = 0; index < edges.Count(); ++index)
            {
                const Int32 first = edges[index].First;
                const Int32 second = edges[index].Second;
                if (first < 0 || first >= nodeCount || second < 0 || second >= nodeCount || first == second) { continue; }
                adjacency[static_cast<SizeType>(first)].push_back(second);
                adjacency[static_cast<SizeType>(second)].push_back(first);
            }
            std::vector<Int32> match(count, -1);
            std::vector<Int32> parent(count, -1);
            std::vector<Int32> base(count, 0);
            std::vector<UInt8> used(count, 0);
            std::vector<UInt8> marked(count, 0);
            std::vector<UInt8> blossom(count, 0);
            for (SizeType root = 0; root < count; ++root)
            {
                if (match[root] >= 0) { continue; }
                const Int32 endpoint = FindAugmenting(static_cast<Int32>(root), adjacency, match, parent, base,
                                                      used, marked, blossom, result);
                if (endpoint < 0) { continue; }
                ++result.Augmentations;
                Int32 current = endpoint;
                while (current >= 0)
                {
                    const Int32 previous = parent[static_cast<SizeType>(current)];
                    const Int32 next = previous < 0 ? -1 : match[static_cast<SizeType>(previous)];
                    match[static_cast<SizeType>(current)] = previous;
                    if (previous >= 0) { match[static_cast<SizeType>(previous)] = current; }
                    current = next;
                }
            }
            for (SizeType node = 0; node < count; ++node)
            {
                result.Match.Add(match[node]);
                if (match[node] >= 0) { ++result.Size; }
            }
            result.Size /= 2;
            return result;
        }

    private:
        /// <summary>从一个空闲根出发搜索一条增广路。</summary>
        /// <param name="root">森林根（空闲顶点）。</param>
        /// <param name="adjacency">邻接表。</param>
        /// <param name="match">当前匹配。</param>
        /// <param name="parent">输出：交替森林父指针。</param>
        /// <param name="base">花的基点，搜索开始时重置为顶点自身。</param>
        /// <param name="used">外点标记（偶数层）。</param>
        /// <param name="marked">LCA 用的临时标记缓冲。</param>
        /// <param name="blossom">收缩标记缓冲。</param>
        /// <param name="result">累计收缩次数。</param>
        /// <returns>找到增广路时返回空闲端点下标，否则返回 -1。</returns>
        [[nodiscard]] static Int32 FindAugmenting(Int32 root, const std::vector<std::vector<Int32>>& adjacency,
                                                  std::vector<Int32>& match, std::vector<Int32>& parent,
                                                  std::vector<Int32>& base, std::vector<UInt8>& used,
                                                  std::vector<UInt8>& marked, std::vector<UInt8>& blossom,
                                                  GeneralMatchingResult& result)
        {
            const SizeType count = adjacency.size();
            std::fill(parent.begin(), parent.end(), Int32(-1));
            std::fill(used.begin(), used.end(), UInt8(0));
            for (SizeType node = 0; node < count; ++node)
            {
                base[node] = static_cast<Int32>(node);
            }
            used[static_cast<SizeType>(root)] = 1;
            std::vector<Int32> queue;
            queue.reserve(count);
            queue.push_back(root);
            for (SizeType head = 0; head < queue.size(); ++head)
            {
                const Int32 vertex = queue[head];
                for (const Int32 neighbour : adjacency[static_cast<SizeType>(vertex)])
                {
                    if (base[static_cast<SizeType>(vertex)] == base[static_cast<SizeType>(neighbour)] ||
                        match[static_cast<SizeType>(vertex)] == neighbour)
                    {
                        continue;
                    }
                    const Int32 partner = match[static_cast<SizeType>(neighbour)];
                    if (neighbour == root || (partner >= 0 && parent[static_cast<SizeType>(partner)] == vertex))
                    {
                        ++result.Contractions;
                        const Int32 commonBase = LowestCommonAncestor(vertex, neighbour, match, parent, base,
                                                                      marked);
                        std::fill(blossom.begin(), blossom.end(), UInt8(0));
                        MarkPath(vertex, commonBase, neighbour, match, parent, base, blossom);
                        MarkPath(neighbour, commonBase, vertex, match, parent, base, blossom);
                        for (SizeType node = 0; node < count; ++node)
                        {
                            if (blossom[static_cast<SizeType>(base[node])] != 0)
                            {
                                base[node] = commonBase;
                                if (used[node] == 0)
                                {
                                    used[node] = 1;
                                    queue.push_back(static_cast<Int32>(node));
                                }
                            }
                        }
                    }
                    else if (parent[static_cast<SizeType>(neighbour)] < 0)
                    {
                        parent[static_cast<SizeType>(neighbour)] = vertex;
                        if (partner < 0) { return neighbour; }
                        used[static_cast<SizeType>(partner)] = 1;
                        queue.push_back(partner);
                    }
                }
            }
            return -1;
        }

        /// <summary>求两个外点在交替森林中的最近公共祖先，即新花的基点。</summary>
        /// <param name="first">第一个外点。</param>
        /// <param name="second">第二个外点。</param>
        /// <param name="match">当前匹配。</param>
        /// <param name="parent">交替森林父指针。</param>
        /// <param name="base">花的基点。</param>
        /// <param name="marked">临时标记缓冲，进入时被清空。</param>
        /// <returns>最近公共祖先的顶点下标。</returns>
        [[nodiscard]] static Int32 LowestCommonAncestor(Int32 first, Int32 second, const std::vector<Int32>& match,
                                                       const std::vector<Int32>& parent,
                                                       const std::vector<Int32>& base,
                                                       std::vector<UInt8>& marked)
        {
            std::fill(marked.begin(), marked.end(), UInt8(0));
            Int32 cursor = first;
            while (true)
            {
                cursor = base[static_cast<SizeType>(cursor)];
                marked[static_cast<SizeType>(cursor)] = 1;
                if (match[static_cast<SizeType>(cursor)] < 0) { break; }
                cursor = parent[static_cast<SizeType>(match[static_cast<SizeType>(cursor)])];
                if (cursor < 0) { break; }
            }
            cursor = second;
            while (true)
            {
                cursor = base[static_cast<SizeType>(cursor)];
                if (marked[static_cast<SizeType>(cursor)] != 0) { return cursor; }
                cursor = parent[static_cast<SizeType>(match[static_cast<SizeType>(cursor)])];
            }
        }

        /// <summary>把 vertex 到 baseVertex 之前的交替路径标记为同一朵花并改写父指针。</summary>
        /// <param name="vertex">起点。</param>
        /// <param name="baseVertex">花的基点。</param>
        /// <param name="child">父指针要指向的孩子。</param>
        /// <param name="match">当前匹配，只读。</param>
        /// <param name="parent">交替森林父指针，被就地改写。</param>
        /// <param name="base">花的基点，只读。</param>
        /// <param name="blossom">输出：花成员标记。</param>
        static void MarkPath(Int32 vertex, Int32 baseVertex, Int32 child, const std::vector<Int32>& match,
                             std::vector<Int32>& parent, const std::vector<Int32>& base,
                             std::vector<UInt8>& blossom)
        {
            while (base[static_cast<SizeType>(vertex)] != baseVertex)
            {
                const Int32 partner = match[static_cast<SizeType>(vertex)];
                blossom[static_cast<SizeType>(base[static_cast<SizeType>(vertex)])] = 1;
                blossom[static_cast<SizeType>(base[static_cast<SizeType>(partner)])] = 1;
                parent[static_cast<SizeType>(vertex)] = child;
                child = partner;
                vertex = parent[static_cast<SizeType>(partner)];
            }
        }
    };

    // ---- TransportationProblem ----
    /// <summary>运输问题结果：每对供应-需求之间的最优调运量。</summary>
    /// <typeparam name="T">数量与费用类型。</typeparam>
    template <typename T>
    struct TransportationResult final
    {
        /// <summary>是否求得最优解：供需为负、费用非有限、无可行流或检出负环时为 false。</summary>
        bool Feasible = false;

        /// <summary>总调运量，等于可行时的 min(供应总量, 需求总量)。</summary>
        T Shipped = static_cast<T>(0);

        /// <summary>最小总运费。</summary>
        T Cost = static_cast<T>(0);

        /// <summary>
        /// 调运矩阵，行主序，长度 supplierCount * consumerCount；
        /// 第 i 行第 j 列是供应商 i 运给客户 j 的数量。
        /// </summary>
        Collections::List<T> Shipment;

        /// <summary>未被满足的需求总量。</summary>
        T UnmetDemand = static_cast<T>(0);

        /// <summary>未被运出的供应总量。</summary>
        T UnusedSupply = static_cast<T>(0);
    };

    /// <summary>运输问题：在供应 / 需求约束下最小化线性运费。</summary>
    /// <remarks>
    /// 建模为最小费用流：源点 → 供应商 i（容量 supply[i]，费用 0）、供应商 i →
    /// 客户 j（容量 min(supply[i], demand[j])，费用 cost[i][j]）、客户 j → 汇点
    /// （容量 demand[j]，费用 0），随后跑指定目标流量的最小费用流。
    /// 路线容量取两端容量之较小值：这是任何可行解都取不到更大的紧上界，既不会
    /// 切断最优解，也避免了用「类型最大值」冒充无穷所引入的溢出风险。
    /// 供需不平衡时不额外补虚拟供需点，而是把目标流量定为 min(总供应, 总需求)，
    /// 这样结果里能直接读出 UnmetDemand / UnusedSupply。
    /// 负数的供应 / 需求被拒绝（返回 Feasible = false），费用可以为负。
    /// </remarks>
    /// <typeparam name="T">数量与费用类型。</typeparam>
    template <typename T = Float64>
    class TransportationProblem final
    {
    public:
        /// <summary>求解运输问题。</summary>
        /// <param name="supply">各供应商的可供量，必须非负，长度即供应商数。</param>
        /// <param name="demand">各客户的需求量，必须非负，长度即客户数。</param>
        /// <param name="cost">行主序费用矩阵，长度必须不少于 supply.Count() * demand.Count()。</param>
        /// <returns>可行性、总调运量、最小运费、调运矩阵与未满足量。</returns>
        [[nodiscard]] static TransportationResult<T> Solve(const Collections::List<T>& supply,
                                                           const Collections::List<T>& demand,
                                                           const Collections::List<T>& cost)
        {
            TransportationResult<T> result;
            const SizeType supplierCount = supply.Count();
            const SizeType consumerCount = demand.Count();
            result.Shipment.Resize(supplierCount * consumerCount, static_cast<T>(0));
            if (supplierCount == 0 || consumerCount == 0)
            {
                result.Feasible = true;
                return result;
            }
            if (cost.Count() < supplierCount * consumerCount) { return result; }
            T totalSupply = static_cast<T>(0);
            T totalDemand = static_cast<T>(0);
            for (SizeType index = 0; index < supplierCount; ++index)
            {
                if (supply[index] < static_cast<T>(0)) { return result; }
                totalSupply += supply[index];
            }
            for (SizeType index = 0; index < consumerCount; ++index)
            {
                if (demand[index] < static_cast<T>(0)) { return result; }
                totalDemand += demand[index];
            }
            const SizeType source = supplierCount + consumerCount;
            const SizeType sink = source + 1;
            FlowGraph<T> network(sink + 1);
            SizeType edgeId = FlowGraph<T>::InvalidEdge;
            for (SizeType index = 0; index < supplierCount; ++index)
            {
                (void)network.TryAddEdge(source, index, supply[index], edgeId);
            }
            for (SizeType index = 0; index < consumerCount; ++index)
            {
                (void)network.TryAddEdge(supplierCount + index, sink, demand[index], edgeId);
            }
            std::vector<SizeType> arcIds(supplierCount * consumerCount, FlowGraph<T>::InvalidEdge);
            for (SizeType row = 0; row < supplierCount; ++row)
            {
                for (SizeType column = 0; column < consumerCount; ++column)
                {
                    const SizeType flat = row * consumerCount + column;
                    const T routeCapacity = supply[row] < demand[column] ? supply[row] : demand[column];
                    if (!(routeCapacity > static_cast<T>(0))) { continue; }
                    SizeType added = FlowGraph<T>::InvalidEdge;
                    if (!network.TryAddEdgeWithCost(row, supplierCount + column, routeCapacity,
                                                    cost[flat], added))
                    {
                        return result;
                    }
                    arcIds[flat] = added;
                }
            }
            const T target = totalSupply < totalDemand ? totalSupply : totalDemand;
            const MinCostFlowResult<T> flow =
                MinCostMaxFlow<T>::RunForFlow(network, source, sink, target);
            result.Feasible = flow.Feasible;
            result.Shipped = flow.Flow;
            result.Cost = flow.Cost;
            for (SizeType flat = 0; flat < arcIds.size(); ++flat)
            {
                if (arcIds[flat] != FlowGraph<T>::InvalidEdge) { result.Shipment[flat] = network.FlowOn(arcIds[flat]); }
            }
            result.UnusedSupply = totalSupply - result.Shipped;
            result.UnmetDemand = totalDemand - result.Shipped;
            return result;
        }
    };

    // ---- AssignmentByFlow ----
    /// <summary>网络流版指派结果，用于与 Algorithms/AssignmentProblem.h 交叉验证。</summary>
    /// <typeparam name="T">费用类型。</typeparam>
    template <typename T>
    struct AssignmentFlowResult final
    {
        /// <summary>是否求得最优解。</summary>
        bool Feasible = false;

        /// <summary>完成指派的格子数，等于 min(rows, columns)（无损可行时）。</summary>
        SizeType Assigned = 0;

        /// <summary>选中格子的费用之和。</summary>
        T TotalCost = static_cast<T>(0);

        /// <summary>行到列的指派，长度为 rows；该行未被指派时为 -1。</summary>
        Collections::List<Int32> RowToColumn;
    };

    /// <summary>用最小费用流求解矩形指派问题（匈牙利算法的独立交叉验证路径）。</summary>
    /// <remarks>
    /// 首选解请用 ASL::Algorithms::AssignmentProblem（精确、O(n³)、零浮点）。本类
    /// 只做独立实现以便互相校验：建 s→行（容量 1）、行→列（容量 1，费用即代价）、
    /// 列→t（容量 1）的网络，跑最小费用流。行的数量多于列时只指派 min(rows, columns)
    /// 个格子，多出来的行在 RowToColumn 里记为 -1，与 AssignmentProblem 的语义一致；
    /// 因此行多于列时两者都只覆盖「部分指派」，比较 TotalCost 时按 Assigned 对齐。
    /// 不允许禁用格子；需要禁忌掩码请走 AssignmentProblem 的 AssignmentMask。
    /// </remarks>
    /// <typeparam name="T">费用类型。</typeparam>
    template <typename T = Float64>
    class AssignmentByFlow final
    {
    public:
        /// <summary>求解指派问题（最小化）。</summary>
        /// <param name="cost">行主序费用矩阵，长度必须不少于 rows * columns。</param>
        /// <param name="rows">行数。</param>
        /// <param name="columns">列数。</param>
        /// <returns>可行性、指派数、最小总费用与行到列的映射。</returns>
        [[nodiscard]] static AssignmentFlowResult<T> Solve(const T* cost, SizeType rows, SizeType columns)
        {
            AssignmentFlowResult<T> result;
            result.RowToColumn.Resize(rows, Int32(-1));
            if (cost == nullptr || rows == 0 || columns == 0) { return result; }
            const SizeType source = rows + columns;
            const SizeType sink = source + 1;
            FlowGraph<T> network(sink + 1);
            SizeType edgeId = FlowGraph<T>::InvalidEdge;
            for (SizeType row = 0; row < rows; ++row)
            {
                (void)network.TryAddEdge(source, row, static_cast<T>(1), edgeId);
            }
            for (SizeType column = 0; column < columns; ++column)
            {
                (void)network.TryAddEdge(rows + column, sink, static_cast<T>(1), edgeId);
            }
            std::vector<SizeType> arcIds(rows * columns, FlowGraph<T>::InvalidEdge);
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    SizeType added = FlowGraph<T>::InvalidEdge;
                    if (!network.TryAddEdgeWithCost(row, rows + column, static_cast<T>(1),
                                                    cost[row * columns + column], added))
                    {
                        return result;
                    }
                    arcIds[row * columns + column] = added;
                }
            }
            const T target = static_cast<T>(rows < columns ? rows : columns);
            const MinCostFlowResult<T> flow = MinCostMaxFlow<T>::RunForFlow(network, source, sink, target);
            result.Feasible = flow.Feasible;
            result.TotalCost = flow.Cost;
            for (SizeType row = 0; row < rows; ++row)
            {
                for (SizeType column = 0; column < columns; ++column)
                {
                    const SizeType flat = row * columns + column;
                    if (arcIds[flat] != FlowGraph<T>::InvalidEdge &&
                        network.FlowOn(arcIds[flat]) > static_cast<T>(0))
                    {
                        result.RowToColumn[row] = static_cast<Int32>(column);
                        ++result.Assigned;
                    }
                }
            }
            return result;
        }
    };
}
