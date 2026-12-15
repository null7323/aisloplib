#pragma once

// ============================================================================
//  ASL/Algorithms/GraphTheory.h
//  图算法：ArticulationAndBridges / BipartiteMatching / StronglyConnectedComponents / GlobalMinCut / MaximumIndependentSet / MaximumClique / MaximalClique / GraphColoring / MinimumArborescence / MinimumMeanCycle / DinicMaxFlow / MinCostMaxFlow / GomoryHuTree
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  割点桥、匹配、着色、流与环：它们共享「邻接表 + DFS/BFS 遍历 + 显式栈避免递归」的骨架，且都以顶点编号连续、边由调用方提供为前提。
//  合并后 UndirectedEdge 等共享结构与边界校验只写一次。
//
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <vector>
#include <algorithm>
#include <cstddef>
#include <bit>
#include <limits>
#include <cmath>

namespace ASL::Algorithms
{
    // ========================================================================
    //  //  ASL/Algorithms/ArticulationAndBridges.h
    //  //  Tarjan 割点与桥（无向图，一次 DFS 同时求出）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  网络鲁棒性分析、依赖图的关键节点、连通分量稳定性都要求找出「删掉哪个点/边
    //  //  会把图切开」。Tarjan 的低链接值算法一次 DFS 就能同时得到割点与桥。
    //  //  实现里最容易错的是根节点的特判（根是割点当且仅当 DFS 子树数 > 1）和
    //  //  桥的严格不等号（low[v] > disc[u]）。
    //  //
    //  //  规则
    //  //  * 输入为无向边列表（每条边给一次即可），顶点编号 [0, vertexCount)；
    //  //  * 割点按编号升序输出；桥按 (min(u,v), max(u,v)) 升序输出；
    //  //  * 重边按两条独立边处理（此时对应边不是桥）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  容量不足时只写前 capacity 项并返回实际数量；vertexCount 为 0 返回 0。
    // ========================================================================


    /// <summary>无向边。</summary>
    struct UndirectedEdge final
    {
        /// <summary>端点 A。</summary>
        UInt32 U = 0;
        /// <summary>端点 B。</summary>
        UInt32 V = 0;
    };

    /// <summary>割点与桥分析结果。</summary>
    struct ArticulationBridgeResult final
    {
        /// <summary>割点编号（升序）。</summary>
        UInt32 Articulation[64]{};
        /// <summary>割点数量。</summary>
        SizeType ArticulationCount = 0;
        /// <summary>桥的两个端点（升序对内，整体按首端点升序）。</summary>
        UndirectedEdge Bridges[128]{};
        /// <summary>桥数量。</summary>
        SizeType BridgeCount = 0;
    };

    /// <summary>Tarjan 割点与桥。</summary>
    class ArticulationAndBridges final
    {
    public:
        /// <summary>支持的最大顶点数。</summary>
        static constexpr SizeType MaximumVertices = 64;

        /// <summary>构造 <c>ArticulationAndBridges</c>：按参数初始化实例。</summary>
        ArticulationAndBridges() = delete;

        /// <summary>分析无向图，返回 (割点数, 桥数)。</summary>
        [[nodiscard]] static bool Analyze(const UndirectedEdge* edges, SizeType edgeCount,
                                           UInt32 vertexCount,
                                           ArticulationBridgeResult& result) noexcept
        {
            if (edges == nullptr || vertexCount == 0
                || vertexCount > MaximumVertices)
            {
                return false;
            }
            SizeType adjacency[MaximumVertices][MaximumVertices]{};
            SizeType degrees[MaximumVertices]{};
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                const UInt32 u = edges[i].U;
                const UInt32 v = edges[i].V;
                if (u >= vertexCount || v >= vertexCount || u == v) { continue; }
                adjacency[u][degrees[u]++] = v;
                adjacency[v][degrees[v]++] = u;
            }

            UInt32 discovery[MaximumVertices]{};
            UInt32 low[MaximumVertices]{};
            bool visited[MaximumVertices]{};
            bool isArticulation[MaximumVertices]{};
            UInt32 timer = 0;

            // 显式栈避免递归：frame 保存顶点、当前邻边下标、父节点、子树数
            struct Frame
            {
                UInt32 Vertex;
                SizeType Next;
                UInt32 Parent;
                UInt32 Children;
            };
            Frame stack[MaximumVertices]{};
            for (UInt32 root = 0; root < vertexCount; ++root)
            {
                if (visited[root]) { continue; }
                Int64 depth = 0;
                stack[0] = Frame{root, 0, 0xFFFFFFFFu, 0};
                visited[root] = true;
                discovery[root] = low[root] = timer++;
                while (depth >= 0)
                {
                    Frame& frame = stack[static_cast<SizeType>(depth)];
                    const UInt32 u = frame.Vertex;
                    if (frame.Next < degrees[u])
                    {
                        const UInt32 v = adjacency[u][frame.Next++];
                        if (v == frame.Parent) { continue; }
                        if (!visited[v])
                        {
                            ++frame.Children;
                            visited[v] = true;
                            discovery[v] = low[v] = timer++;
                            stack[static_cast<SizeType>(++depth)] = Frame{v, 0, u, 0};
                        }
                        else if (discovery[v] < low[u])
                        {
                            low[u] = discovery[v];
                        }
                        continue;
                    }
                    // 子树完成：回溯并更新父节点 low
                    if (depth > 0)
                    {
                        Frame& parent = stack[static_cast<SizeType>(depth - 1)];
                        const UInt32 p = parent.Vertex;
                        const UInt32 child = u;
                        if (low[child] < low[p]) { low[p] = low[child]; }
                        // 非根规则只适用于 depth-1 > 0（根由 children>1 判定）
                        if (depth > 1 && low[child] >= discovery[p])
                        {
                            isArticulation[p] = true;
                        }
                        if (low[child] > discovery[p])
                        {
                            result.Bridges[result.BridgeCount++] =
                                UndirectedEdge{(p < child) ? p : child,
                                               (p < child) ? child : p};
                        }
                    }
                    else if (frame.Children > 1)
                    {
                        isArticulation[u] = true;
                    }
                    --depth;
                }
            }

            result.ArticulationCount = 0;
            for (UInt32 i = 0; i < vertexCount; ++i)
            {
                if (isArticulation[i])
                {
                    result.Articulation[result.ArticulationCount++] = i;
                }
            }
            // 桥按首端点排序（同首端点再按次端点）
            for (SizeType i = 1; i < result.BridgeCount; ++i)
            {
                const UndirectedEdge key = result.Bridges[i];
                SizeType j = i;
                while (j > 0 && (result.Bridges[j - 1].U > key.U
                    || (result.Bridges[j - 1].U == key.U
                        && result.Bridges[j - 1].V > key.V)))
                {
                    result.Bridges[j] = result.Bridges[j - 1];
                    --j;
                }
                result.Bridges[j] = key;
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/BipartiteMatching.h
    //  //  二分图最大匹配：Kuhn 增广路算法（匈牙利算法）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ 有最大流（Dinic），二分匹配可用最大流求，但对小规模/教学场景
    //  //  Kuhn 更直接且无需求最大流。任务分配、课程排课、稳定婚姻前置都用它。
    //  //  本文件实现 Kuhn，可用 Python 独立对拍。
    //  //
    //  //  实现要点
    //  //  * 对左侧每个点尝试增广：DFS 找未匹配的右点；
    //  //  * 若右点已匹配，递归尝试为其左点重匹配（可递归改嫁）；
    //  //  * 用 visited 数组避免同一轮重复访问。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  节点下标越界忽略；空图返回 0。
    // ========================================================================


    /// <summary>二分图最大匹配（Kuhn）。</summary>
    class BipartiteMatching final
    {
    private:
        /// <summary>尝试增广。</summary>
        static bool TryAugment(SizeType left, const std::vector<std::vector<SizeType>>& adjacency,
                               std::vector<Int32>& matchRight, std::vector<bool>& visited)
        {
            for (const SizeType right : adjacency[left])
            {
                if (visited[right]) { continue; }
                visited[right] = true;
                if (matchRight[right] < 0
                    || TryAugment(static_cast<SizeType>(matchRight[right]),
                                  adjacency, matchRight, visited))
                {
                    matchRight[right] = static_cast<Int32>(left);
                    return true;
                }
            }
            return false;
        }

    public:
        /// <summary>构造 <c>BipartiteMatching</c>：按参数初始化实例。</summary>
        BipartiteMatching() = delete;

        /// <summary>求最大匹配数。</summary>
        /// <param name="leftCount">左侧点数。</param>
        /// <param name="rightCount">右侧点数。</param>
        /// <param name="from">边左端。</param>
        /// <param name="to">边右端。</param>
        /// <param name="edgeCount">边数。</param>
        /// <returns>最大匹配数。</returns>
        [[nodiscard]] static SizeType MaximumMatching(SizeType leftCount, SizeType rightCount,
                                                      const SizeType* from, const SizeType* to,
                                                      SizeType edgeCount)
        {
            if (leftCount == 0 || rightCount == 0)
            {
                return 0;
            }
            std::vector<std::vector<SizeType>> adjacency(leftCount);
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                if (from[i] < leftCount && to[i] < rightCount)
                {
                    adjacency[from[i]].push_back(to[i]);
                }
            }
            std::vector<Int32> matchRight(rightCount, -1);
            SizeType result = 0;
            for (SizeType left = 0; left < leftCount; ++left)
            {
                std::vector<bool> visited(rightCount, false);
                if (TryAugment(left, adjacency, matchRight, visited))
                {
                    ++result;
                }
            }
            return result;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/StronglyConnectedComponents.h
    //  //  强连通分量：Tarjan（单遍）与 Kosaraju（两遍 DFS）两种实现
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  图算法中 SCC 是 2-SAT、循环检测、编译器依赖分析的基础。两种经典算法各有
    //  //  用途：Tarjan 单遍不需反向图，Kosaraju 更易理解。本文件同时提供，可用
    //  //  Python 独立实现对拍（互相比对分量数与划分）。
    //  //
    //  //  实现要点
    //  //  * Tarjan：dfn/low/栈，low==dfn 时弹栈成一个分量；
    //  //  * Kosaraju：第一遍按完成时间逆序，第二遍在反向图上 DFS 收集分量；
    //  //  * 组件编号从 0 开始，按发现顺序。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  n=0 返回 0；自环不影响分量划分。
    // ========================================================================


    /// <summary>强连通分量计算器。</summary>
    class StronglyConnectedComponents final
    {
    private:
        /// <summary>Tarjan 递归。</summary>
        static void TarjanDfs(SizeType u, const std::vector<std::vector<SizeType>>& adjacency,
                              std::vector<Int32>& index, std::vector<Int32>& low,
                              std::vector<bool>& onStack, std::vector<SizeType>& stack,
                              Int32& timer, Int32& component, std::vector<Int32>& output)
        {
            index[u] = low[u] = timer++;
            stack.push_back(u);
            onStack[u] = true;
            for (const SizeType v : adjacency[u])
            {
                if (index[v] < 0)
                {
                    TarjanDfs(v, adjacency, index, low, onStack, stack, timer, component, output);
                    low[u] = (std::min)(low[u], low[v]);
                }
                else if (onStack[v])
                {
                    low[u] = (std::min)(low[u], index[v]);
                }
            }
            if (low[u] == index[u])
            {
                while (true)
                {
                    const SizeType w = stack.back();
                    stack.pop_back();
                    onStack[w] = false;
                    output[w] = component;
                    if (w == u) { break; }
                }
                ++component;
            }
        }

        /// <summary>Kosaraju 第一遍 DFS（记录完成序）。</summary>
        static void KosarajuFirst(SizeType u, const std::vector<std::vector<SizeType>>& adjacency,
                                  std::vector<bool>& visited, std::vector<SizeType>& order)
        {
            visited[u] = true;
            for (const SizeType v : adjacency[u])
            {
                if (!visited[v]) { KosarajuFirst(v, adjacency, visited, order); }
            }
            order.push_back(u);
        }

        /// <summary>Kosaraju 第二遍 DFS。</summary>
        static void KosarajuSecond(SizeType u, const std::vector<std::vector<SizeType>>& reverse,
                                   std::vector<bool>& visited, Int32 component,
                                   std::vector<Int32>& output)
        {
            visited[u] = true;
            output[u] = component;
            for (const SizeType v : reverse[u])
            {
                if (!visited[v]) { KosarajuSecond(v, reverse, visited, component, output); }
            }
        }

    public:
        /// <summary>构造 <c>StronglyConnectedComponents</c>：按参数初始化实例。</summary>
        StronglyConnectedComponents() = delete;

        /// <summary>用 Tarjan 求 SCC。</summary>
        /// <param name="nodeCount">节点数。</param>
        /// <param name="from">边起点数组。</param>
        /// <param name="to">边终点数组。</param>
        /// <param name="edgeCount">边数。</param>
        /// <returns>每节点所属分量编号。</returns>
        [[nodiscard]] static std::vector<Int32> Tarjan(SizeType nodeCount, const SizeType* from,
                                                       const SizeType* to, SizeType edgeCount)
        {
            std::vector<std::vector<SizeType>> adjacency(nodeCount);
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                if (from[i] < nodeCount && to[i] < nodeCount)
                {
                    adjacency[from[i]].push_back(to[i]);
                }
            }
            std::vector<Int32> index(nodeCount, -1);
            std::vector<Int32> low(nodeCount, 0);
            std::vector<bool> onStack(nodeCount, false);
            std::vector<SizeType> stack;
            std::vector<Int32> output(nodeCount, -1);
            Int32 timer = 0;
            Int32 component = 0;
            for (SizeType u = 0; u < nodeCount; ++u)
            {
                if (index[u] < 0)
                {
                    TarjanDfs(u, adjacency, index, low, onStack, stack, timer, component, output);
                }
            }
            return output;
        }

        /// <summary>用 Kosaraju 求 SCC。</summary>
        /// <param name="nodeCount">节点数。</param>
        /// <param name="from">边起点数组。</param>
        /// <param name="to">边终点数组。</param>
        /// <param name="edgeCount">边数。</param>
        /// <returns>每节点所属分量编号。</returns>
        [[nodiscard]] static std::vector<Int32> Kosaraju(SizeType nodeCount, const SizeType* from,
                                                         const SizeType* to, SizeType edgeCount)
        {
            std::vector<std::vector<SizeType>> adjacency(nodeCount);
            std::vector<std::vector<SizeType>> reverse(nodeCount);
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                if (from[i] < nodeCount && to[i] < nodeCount)
                {
                    adjacency[from[i]].push_back(to[i]);
                    reverse[to[i]].push_back(from[i]);
                }
            }
            std::vector<bool> visited(nodeCount, false);
            std::vector<SizeType> order;
            order.reserve(nodeCount);
            for (SizeType u = 0; u < nodeCount; ++u)
            {
                if (!visited[u]) { KosarajuFirst(u, adjacency, visited, order); }
            }
            std::fill(visited.begin(), visited.end(), false);
            std::vector<Int32> output(nodeCount, -1);
            Int32 component = 0;
            for (auto it = order.rbegin(); it != order.rend(); ++it)
            {
                if (!visited[*it])
                {
                    KosarajuSecond(*it, reverse, visited, component, output);
                    ++component;
                }
            }
            return output;
        }

        /// <summary>分量数量。</summary>
        /// <param name="component">分量编号数组。</param>
        /// <returns>不同分量数。</returns>
        [[nodiscard]] static SizeType CountComponents(const std::vector<Int32>& component)
        {
            if (component.empty()) { return 0; }
            Int32 maximum = -1;
            for (const Int32 value : component)
            {
                if (value > maximum) { maximum = value; }
            }
            return static_cast<SizeType>(maximum + 1);
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/GlobalMinCut.h
    //  //  全局最小割：Stoer-Wagner 算法（无向带权图，O(V³)）
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Dinic 求的是"指定源汇"的最小割；全局最小割（不断开任何指定两点）需要
    //  //  Stoer-Wagner。网络可靠性、图像分割、聚类都用它。本文件实现该算法，
    //  //  可用 Python 暴力枚举子集对拍。
    //  //
    //  //  实现要点
    //  //  * 反复做最大权"阶段"：从任意点开始不断加入与当前集合连接最紧的点，
    //  //    最后加入的两点 s,t 的割值即一个候选；
    //  //  * 把 s 合并进 t，重复直到只剩一个点，取所有阶段最小值。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  节点数 <2 返回 0；平行边累加权重。
    // ========================================================================


    /// <summary>全局最小割（Stoer-Wagner）。</summary>
    class GlobalMinCut final
    {
    public:
        /// <summary>构造 <c>GlobalMinCut</c>：按参数初始化实例。</summary>
        GlobalMinCut() = delete;

        /// <summary>求全局最小割值。</summary>
        /// <param name="nodeCount">节点数。</param>
        /// <param name="from">边端点 u。</param>
        /// <param name="to">边端点 v。</param>
        /// <param name="weight">边权。</param>
        /// <param name="edgeCount">边数。</param>
        /// <returns>最小割值；节点不足返回 0。</returns>
        [[nodiscard]] static Int64 MinimumCut(SizeType nodeCount, const SizeType* from,
                                              const SizeType* to, const Int64* weight,
                                              SizeType edgeCount)
        {
            if (nodeCount < 2)
            {
                return 0;
            }
            std::vector<std::vector<Int64>> graph(nodeCount, std::vector<Int64>(nodeCount, 0));
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                if (from[i] < nodeCount && to[i] < nodeCount && from[i] != to[i])
                {
                    graph[from[i]][to[i]] += weight[i];
                    graph[to[i]][from[i]] += weight[i];
                }
            }
            std::vector<SizeType> vertices(nodeCount);
            for (SizeType i = 0; i < nodeCount; ++i) { vertices[i] = i; }
            Int64 best = -1;
            while (vertices.size() > 1)
            {
                const SizeType size = vertices.size();
                std::vector<Int64> connection(size, 0);
                std::vector<bool> added(size, false);
                SizeType previous = 0;
                for (SizeType step = 0; step < size; ++step)
                {
                    SizeType selected = size;
                    for (SizeType i = 0; i < size; ++i)
                    {
                        if (!added[i] && (selected == size || connection[i] > connection[selected]))
                        {
                            selected = i;
                        }
                    }
                    if (step + 1 == size)
                    {
                        // selected 是 t，previous 是 s
                        if (best < 0 || connection[selected] < best)
                        {
                            best = connection[selected];
                        }
                        const SizeType u = vertices[selected];
                        const SizeType v = vertices[previous];
                        for (SizeType k = 0; k < nodeCount; ++k)
                        {
                            if (k != u && k != v)
                            {
                                graph[v][k] += graph[u][k];
                                graph[k][v] = graph[v][k];
                            }
                        }
                        vertices.erase(vertices.begin() + static_cast<Int64>(selected));
                        break;
                    }
                    added[selected] = true;
                    previous = selected;
                    for (SizeType i = 0; i < size; ++i)
                    {
                        if (!added[i])
                        {
                            connection[i] += graph[vertices[selected]][vertices[i]];
                        }
                    }
                }
            }
            return best < 0 ? 0 : best;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MaximumIndependentSet.h
    //  //  最大独立集：位掩码分支定界（n ≤ 64）
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  最大独立集（MIS）是 NP-hard，但在几十个点的图上用位掩码 + 分支定界
    //  //  往往很快：每步选候选集中度数最大的点，分别尝试「选它」与「不选它」，
    //  //  用 popcount 做上界、贪心解做下界。本模块面向小图精确解（冲突检测、
    //  //  调度、测试用例生成），不提供近似解。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 节点数必须 ≤64（位掩码宽度）；n==0 返回空结果；
    //  //  * 自环忽略；平行边无影响；邻接表可不对称时按并集处理；
    //  //  * 返回的 Vertices 升序；Size 与 Vertices.size() 一致；
    //  //  * 时间复杂度指数级，测试/使用请控制在 30 点以内（随机图通常更快）。
    // ========================================================================


    /// <summary>最大独立集结果。</summary>
    struct MaximumIndependentSetResult final
    {
        /// <summary>集合大小。</summary>
        SizeType Size = 0;
        /// <summary>顶点列表（升序）。</summary>
        std::vector<SizeType> Vertices;
    };

    /// <summary>最大独立集求解器。</summary>
    class MaximumIndependentSet final
    {
    public:
        /// <summary>构造 <c>MaximumIndependentSet</c>：按参数初始化实例。</summary>
        MaximumIndependentSet() = delete;

        /// <summary>求解；n==0 返回空，n&gt;64 返回空（不支持）。</summary>
        [[nodiscard]] static MaximumIndependentSetResult Solve(
            const std::vector<std::vector<SizeType>>& adjacency)
        {
            MaximumIndependentSetResult result;
            const SizeType count = adjacency.size();
            if (count == 0 || count > 64)
            {
                return result;
            }
            std::vector<UInt64> neighbors(count, 0);
            for (SizeType node = 0; node < count; ++node)
            {
                for (const SizeType neighbor : adjacency[node])
                {
                    if (neighbor < count && neighbor != node)
                    {
                        neighbors[node] |= (1ull << neighbor);
                        neighbors[neighbor] |= (1ull << node);
                    }
                }
            }
            SearchState state;
            state.Neighbors = &neighbors;
            state.Best = 0;
            // 贪心下界：按编号顺序能不冲突就选。
            UInt64 greedy = 0;
            UInt64 available = FullMask(count);
            while (available != 0)
            {
                const SizeType vertex = static_cast<SizeType>(
                    LowestBit(available));
                greedy |= (1ull << vertex);
                available &= ~(1ull << vertex);
                available &= ~neighbors[vertex];
            }
            state.Best = PopCount(greedy);
            state.BestMask = greedy;
            Search(FullMask(count), 0, 0, state);
            result.Size = state.Best;
            for (SizeType vertex = 0; vertex < count; ++vertex)
            {
                if (((state.BestMask >> vertex) & 1ull) != 0)
                {
                    result.Vertices.push_back(vertex);
                }
            }
            return result;
        }

    private:
        /// <summary>类型 <c>SearchState</c>：职责与用法见下列公开成员。</summary>
        struct SearchState final
        {
            /// <summary>字段 <c>Neighbors</c>：保存所属类型的状态。</summary>
            const std::vector<UInt64>* Neighbors = nullptr;
            /// <summary>字段 <c>Best</c>：保存所属类型的状态。</summary>
            SizeType Best = 0;
            /// <summary>字段 <c>BestMask</c>：保存所属类型的状态。</summary>
            UInt64 BestMask = 0;
        };

        /// <summary>n 位全 1。</summary>
        [[nodiscard]] static UInt64 FullMask(SizeType count) noexcept
        {
            return (count == 64) ? ~0ull : ((1ull << count) - 1ull);
        }

        /// <summary>可移植 popcount。</summary>
        [[nodiscard]] static SizeType PopCount(UInt64 value) noexcept
        {
            SizeType count = 0;
            while (value != 0)
            {
                value &= value - 1;
                ++count;
            }
            return count;
        }

        /// <summary>最低位下标。</summary>
        [[nodiscard]] static SizeType LowestBit(UInt64 value) noexcept
        {
            SizeType index = 0;
            while ((value & 1ull) == 0)
            {
                value >>= 1;
                ++index;
            }
            return index;
        }

        /// <summary>分支定界。</summary>
        static void Search(UInt64 candidates, UInt64 chosen, SizeType chosenCount,
                           SearchState& state)
        {
            if (chosenCount + PopCount(candidates) <= state.Best)
            {
                return;
            }
            if (candidates == 0)
            {
                if (chosenCount > state.Best)
                {
                    state.Best = chosenCount;
                    state.BestMask = chosen;
                }
                return;
            }
            // 选候选集中度数最大的点，分支更平衡。
            SizeType pivot = 0;
            SizeType bestDegree = 0;
            bool first = true;
            UInt64 scan = candidates;
            while (scan != 0)
            {
                const SizeType vertex = static_cast<SizeType>(LowestBit(scan));
                scan &= scan - 1;
                const SizeType degree = PopCount(
                    (*state.Neighbors)[vertex] & candidates);
                if (first || degree > bestDegree)
                {
                    pivot = vertex;
                    bestDegree = degree;
                    first = false;
                }
            }
            const UInt64 pivotBit = 1ull << pivot;
            // 选 pivot：候选集中去掉 pivot 及其邻居。
            Search(candidates & ~pivotBit
                       & ~(*state.Neighbors)[pivot],
                   chosen | pivotBit, chosenCount + 1, state);
            // 不选 pivot。
            Search(candidates & ~pivotBit, chosen, chosenCount, state);
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MaximumClique.h
    //  //  最大团：Bron–Kerbosch（带 pivot）位集实现
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  最大团是 NP-hard，但在 n 到几十的图上，带 pivot 的 Bron–Kerbosch 仍是
    //  //  实用精确算法：每一步只在 P\N(pivot) 上分支，极大减少重复枚举。位集表示
    //  //  让交集/计数/遍历都按机器字批量进行。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * P（候选）、X（已排除）、R（当前团）都是长度 ceil(n/64) 的位集；
    //  //  * pivot 从 P∪X 中选“与 P 交集最大”的顶点，减少分支；
    //  //  * 上界剪枝：|R| + |P| ≤ 当前最优时直接返回；
    //  //  * 只返回一个最大团；若存在多个，返回搜索顺序最先找到的。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  * 空图返回空团；无边非空图返回任意单点；
    //  //  * 邻接表中的越界下标与自环被忽略；
    //  //  * 不适用于需要补图/加权团的场景。
    // ========================================================================


    /// <summary>最大团求解器。</summary>
    class CliqueSolver final
    {
    private:
        /// <summary>位集。</summary>
        using Mask = std::vector<UInt64>;

        /// <summary>位集字数。</summary>
        static SizeType WordCount(SizeType count) noexcept
        {
            return (count + 63) / 64;
        }

        /// <summary>置位。</summary>
        static void Set(Mask& mask, UInt32 bit) noexcept
        {
            mask[bit >> 6] |= (1ull << (bit & 63u));
        }

        /// <summary>清位。</summary>
        static void Clear(Mask& mask, UInt32 bit) noexcept
        {
            mask[bit >> 6] &= ~(1ull << (bit & 63u));
        }

        /// <summary>交集。</summary>
        static Mask Intersect(const Mask& left, const Mask& right)
        {
            Mask result(left.size(), 0);
            for (SizeType i = 0; i < left.size(); ++i)
            {
                result[i] = left[i] & right[i];
            }
            return result;
        }

        /// <summary>left 减去 right。</summary>
        static Mask Difference(const Mask& left, const Mask& right)
        {
            Mask result(left.size(), 0);
            for (SizeType i = 0; i < left.size(); ++i)
            {
                result[i] = left[i] & ~right[i];
            }
            return result;
        }

        /// <summary>总置位数。</summary>
        static UInt32 PopCount(const Mask& mask) noexcept
        {
            UInt32 count = 0;
            for (UInt64 word : mask)
            {
                count += static_cast<UInt32>(std::popcount(word));
            }
            return count;
        }

        /// <summary>递归搜索。</summary>
        static void Expand(const std::vector<Mask>& adjacency, Mask candidates,
                           Mask excluded, std::vector<UInt32>& current,
                           std::vector<UInt32>& best)
        {
            if (current.size() + PopCount(candidates) <= best.size()) { return; }
            if (PopCount(candidates) == 0 && PopCount(excluded) == 0)
            {
                if (current.size() > best.size()) { best = current; }
                return;
            }

            // pivot：P∪X 中与 P 交集最大者。
            Int32 pivot = -1;
            UInt32 bestIntersection = 0;
            for (SizeType word = 0; word < candidates.size(); ++word)
            {
                UInt64 bits = candidates[word] | excluded[word];
                while (bits != 0)
                {
                    const UInt32 bit = static_cast<UInt32>(
                        std::countr_zero(bits)) + static_cast<UInt32>(word * 64);
                    bits &= bits - 1;
                    if (bit >= adjacency.size()) { continue; }
                    const UInt32 intersection = PopCount(
                        Intersect(candidates, adjacency[bit]));
                    if (pivot < 0 || intersection > bestIntersection)
                    {
                        pivot = static_cast<Int32>(bit);
                        bestIntersection = intersection;
                    }
                }
            }

            Mask branch = candidates;
            if (pivot >= 0)
            {
                branch = Difference(candidates, adjacency[static_cast<SizeType>(pivot)]);
            }
            for (SizeType word = 0; word < branch.size(); ++word)
            {
                UInt64 bits = branch[word];
                while (bits != 0)
                {
                    const UInt32 bit = static_cast<UInt32>(std::countr_zero(bits))
                        + static_cast<UInt32>(word * 64);
                    bits &= bits - 1;
                    if (bit >= adjacency.size()) { continue; }
                    current.push_back(bit);
                    Expand(adjacency,
                           Intersect(candidates, adjacency[bit]),
                           Intersect(excluded, adjacency[bit]),
                           current, best);
                    current.pop_back();
                    Clear(candidates, bit);
                    Set(excluded, bit);
                }
            }
        }

    public:
        /// <summary>构造 <c>CliqueSolver</c>：按参数初始化实例。</summary>
        CliqueSolver() = delete;

        /// <summary>求一个最大团。</summary>
        /// <param name="adjacency">无向图邻接表。</param>
        /// <returns>最大团的顶点集合（升序）。</returns>
        [[nodiscard]] static std::vector<UInt32> MaximumClique(
            const std::vector<std::vector<UInt32>>& adjacency)
        {
            const SizeType count = adjacency.size();
            if (count == 0) { return {}; }
            const SizeType words = WordCount(count);
            std::vector<Mask> masks(count, Mask(words, 0));
            for (SizeType node = 0; node < count; ++node)
            {
                for (UInt32 neighbor : adjacency[node])
                {
                    if (neighbor >= count || neighbor == node) { continue; }
                    Set(masks[node], neighbor);
                }
            }
            Mask candidates(words, 0);
            for (SizeType node = 0; node < count; ++node)
            {
                Set(candidates, static_cast<UInt32>(node));
            }
            std::vector<UInt32> current;
            std::vector<UInt32> best;
            Expand(masks, candidates, Mask(words, 0), current, best);
            std::sort(best.begin(), best.end());
            return best;
        }

        /// <summary>最大团大小。</summary>
        [[nodiscard]] static UInt32 MaximumCliqueSize(
            const std::vector<std::vector<UInt32>>& adjacency)
        {
            return static_cast<UInt32>(MaximumClique(adjacency).size());
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MaximalClique.h
    //  //  Bron-Kerbosch 极大团枚举与最大团大小
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  团问题出现在社交网络分析、图着色、最大独立集（补图）。Bron-Kerbosch 带
    //  //  枢轴（pivot）的版本是实践中最快的精确算法之一。本文件实现无枢轴版本
    //  //  （教学清晰），可用 Python 独立实现对拍。
    //  //
    //  //  实现要点
    //  //  * 三集合 R（当前团）、P（候选）、X（已排除）；
    //  //  * P 与 X 皆空时 R 是极大团；
    //  //  * 逐个从 P 取 v，递归 (R∪{v}, P∩N(v), X∩N(v))，之后 P-=v、X+=v。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  节点数 &lt;= 64（用位掩码加速）；无自环。
    // ========================================================================


    /// <summary>极大团枚举器。</summary>
    class MaximalClique final
    {
    private:
        /// <summary>递归核心。</summary>
        /// <param name="candidate">候选集合。</param>
        /// <param name="excluded">排除集合。</param>
        /// <param name="size">当前团大小。</param>
        /// <param name="maximum">最大团大小（引用更新）。</param>
        /// <param name="count">极大团数量（引用更新）。</param>
        /// <param name="neighbors">邻接位掩码。</param>
        static void Enumerate(UInt64 candidate, UInt64 excluded, SizeType size,
                              SizeType& maximum, SizeType& count, const UInt64* neighbors)
        {
            if (candidate == 0 && excluded == 0)
            {
                if (size > maximum) { maximum = size; }
                ++count;
                return;
            }
            UInt64 remaining = candidate;
            while (remaining != 0)
            {
                // 取最低位
                const UInt64 bit = remaining & (~remaining + 1);
                SizeType vertex = 0;
                UInt64 probe = bit;
                while ((probe >>= 1) != 0) { ++vertex; }   // 可移植的位扫描（MSVC 无 __builtin_ctzll）
                remaining &= ~bit;
                Enumerate(candidate & neighbors[vertex], excluded & neighbors[vertex],
                          size + 1, maximum, count, neighbors);
                candidate &= ~bit;
                excluded |= bit;
            }
        }

    public:
        /// <summary>构造 <c>MaximalClique</c>：按参数初始化实例。</summary>
        MaximalClique() = delete;

        /// <summary>计算最大团大小与极大团个数。</summary>
        /// <param name="nodeCount">节点数（&lt;=64）。</param>
        /// <param name="from">边起点。</param>
        /// <param name="to">边终点。</param>
        /// <param name="edgeCount">边数。</param>
        /// <param name="maximumSize">输出最大团大小。</param>
        /// <param name="maximalCount">输出极大团个数。</param>
        static void Run(SizeType nodeCount, const SizeType* from, const SizeType* to,
                        SizeType edgeCount, SizeType& maximumSize, SizeType& maximalCount)
        {
            maximumSize = 0;
            maximalCount = 0;
            if (nodeCount == 0 || nodeCount > 64)
            {
                return;
            }
            UInt64 neighbors[64] = {0};
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                if (from[i] < nodeCount && to[i] < nodeCount && from[i] != to[i])
                {
                    neighbors[from[i]] |= (1ull << to[i]);
                    neighbors[to[i]] |= (1ull << from[i]);
                }
            }
            const UInt64 all = (nodeCount == 64) ? ~0ull : ((1ull << nodeCount) - 1);
            Enumerate(all, 0, 0, maximumSize, maximalCount, neighbors);
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/GraphColoring.h
    //  //  图着色：DSATUR 贪心 + 小规模精确色数（分支限界）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  寄存器分配、时间表、频率分配都会落到图着色。一般图色数是 NP-hard：
    //  //  大规模用 DSATUR（饱和度优先）快速得到高质量解；小图用分支限界求精确值，
    //  //  两者共享邻接表与合法性检查。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * DSATUR：每步选“邻居已用颜色种数最多”的未着色顶点，平局取度数大者，
    //  //    再平局取下标小者；颜色取邻居未用的最小编号；
    //  //  * 精确算法：按度数降序排列顶点，递归尝试 0..usedColors 的颜色（新颜色
    //  //    只尝试 usedColors 一次，利用颜色对称性），best 为当前最优；
    //  //  * ExactLimit 之外的图直接返回 DSATUR 的颜色数，并在文档中注明是上界；
    //  //  * IsValid 检查每条边的两端颜色不同且颜色 < colorCount。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  * 空图（0 顶点）色数为 0；无边非空图色数为 1；
    //  //  * 邻接表中的越界下标与自环被忽略；
    //  //  * 精确算法指数级，默认只对 ≤22 个顶点启用。
    // ========================================================================


    /// <summary>图着色算法。</summary>
    class GraphColoring final
    {
    private:
        /// <summary>统计顶点已用的邻居颜色种数（用标记数组避免每次分配）。</summary>
        [[nodiscard]] static UInt32 Saturation(
            const std::vector<std::vector<UInt32>>& adjacency,
            const std::vector<UInt32>& colors, UInt32 vertex,
            std::vector<UInt32>& seen, UInt32 marker)
        {
            UInt32 count = 0;
            for (UInt32 neighbor : adjacency[vertex])
            {
                if (neighbor >= colors.size()) { continue; }
                const UInt32 color = colors[neighbor];
                if (color == static_cast<UInt32>(-1)) { continue; }
                if (seen[color] != marker)
                {
                    seen[color] = marker;
                    ++count;
                }
            }
            return count;
        }

        /// <summary>某颜色是否被邻居占用。</summary>
        [[nodiscard]] static bool UsedByNeighbor(
            const std::vector<std::vector<UInt32>>& adjacency,
            const std::vector<UInt32>& colors, UInt32 vertex, UInt32 color)
        {
            for (UInt32 neighbor : adjacency[vertex])
            {
                if (neighbor < colors.size() && colors[neighbor] == color)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>精确色数的递归分支。</summary>
        static void Search(const std::vector<std::vector<UInt32>>& adjacency,
                           const std::vector<UInt32>& order, SizeType index,
                           UInt32 usedColors, std::vector<UInt32>& colors,
                           UInt32& best)
        {
            if (usedColors >= best) { return; }
            if (index == order.size())
            {
                best = usedColors;
                return;
            }
            const UInt32 vertex = order[index];
            for (UInt32 color = 0; color <= usedColors; ++color)
            {
                if (color >= best) { break; }
                if (UsedByNeighbor(adjacency, colors, vertex, color)) { continue; }
                colors[vertex] = color;
                const UInt32 nextUsed = std::max(usedColors, color + 1);
                Search(adjacency, order, index + 1, nextUsed, colors, best);
                colors[vertex] = static_cast<UInt32>(-1);
            }
        }

    public:
        /// <summary>构造 <c>GraphColoring</c>：按参数初始化实例。</summary>
        GraphColoring() = delete;

        /// <summary>DSATUR 贪心着色。</summary>
        /// <param name="adjacency">邻接表。</param>
        /// <returns>每个顶点的颜色（0 起）。</returns>
        [[nodiscard]] static std::vector<UInt32> Dsatur(
            const std::vector<std::vector<UInt32>>& adjacency)
        {
            const UInt32 count = static_cast<UInt32>(adjacency.size());
            std::vector<UInt32> colors(static_cast<SizeType>(count),
                                       static_cast<UInt32>(-1));
            std::vector<UInt8> used(static_cast<SizeType>(count) + 1, 0);
            std::vector<UInt32> seen(static_cast<SizeType>(count) + 1, 0);
            UInt32 marker = 0;
            for (UInt32 step = 0; step < count; ++step)
            {
                UInt32 bestVertex = count;
                UInt32 bestSaturation = 0;
                SizeType bestDegree = 0;
                for (UInt32 vertex = 0; vertex < count; ++vertex)
                {
                    if (colors[vertex] != static_cast<UInt32>(-1)) { continue; }
                    ++marker;
                    const UInt32 saturation = Saturation(
                        adjacency, colors, vertex, seen, marker);
                    const SizeType degree = adjacency[vertex].size();
                    if (bestVertex == count || saturation > bestSaturation
                        || (saturation == bestSaturation && degree > bestDegree))
                    {
                        bestVertex = vertex;
                        bestSaturation = saturation;
                        bestDegree = degree;
                    }
                }
                if (bestVertex == count) { break; }
                std::fill(used.begin(), used.end(), static_cast<UInt8>(0));
                for (UInt32 neighbor : adjacency[bestVertex])
                {
                    if (neighbor < count)
                    {
                        const UInt32 color = colors[neighbor];
                        if (color != static_cast<UInt32>(-1) && color < used.size())
                        {
                            used[color] = 1;
                        }
                    }
                }
                UInt32 color = 0;
                while (color < used.size() && used[color] != 0) { ++color; }
                colors[bestVertex] = color;
            }
            return colors;
        }

        /// <summary>校验着色是否合法。</summary>
        /// <param name="adjacency">邻接表。</param>
        /// <param name="colors">每个顶点的颜色。</param>
        /// <param name="colorCount">允许的颜色数（0 表示不限制）。</param>
        /// <returns>合法返回 true。</returns>
        [[nodiscard]] static bool IsValid(
            const std::vector<std::vector<UInt32>>& adjacency,
            const std::vector<UInt32>& colors, UInt32 colorCount = 0)
        {
            if (colors.size() != adjacency.size()) { return false; }
            for (SizeType vertex = 0; vertex < adjacency.size(); ++vertex)
            {
                if (colorCount != 0 && colors[vertex] >= colorCount) { return false; }
                for (UInt32 neighbor : adjacency[vertex])
                {
                    if (neighbor < colors.size() && colors[neighbor] == colors[vertex])
                    {
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>色数（小图精确，大图返回 DSATUR 上界）。</summary>
        /// <param name="adjacency">邻接表。</param>
        /// <param name="exactLimit">精确搜索的顶点上限。</param>
        /// <returns>色数或上界。</returns>
        [[nodiscard]] static UInt32 ChromaticNumber(
            const std::vector<std::vector<UInt32>>& adjacency, UInt32 exactLimit = 22)
        {
            const UInt32 count = static_cast<UInt32>(adjacency.size());
            if (count == 0) { return 0; }
            const std::vector<UInt32> greedy = Dsatur(adjacency);
            UInt32 greedyCount = 0;
            for (UInt32 color : greedy)
            {
                if (color != static_cast<UInt32>(-1)) { greedyCount = std::max(greedyCount, color + 1); }
            }
            if (count > exactLimit) { return greedyCount; }

            std::vector<UInt32> order(static_cast<SizeType>(count));
            for (UInt32 i = 0; i < count; ++i) { order[i] = i; }
            std::sort(order.begin(), order.end(), [&](UInt32 left, UInt32 right)
            {
                return adjacency[left].size() > adjacency[right].size();
            });
            std::vector<UInt32> colors(static_cast<SizeType>(count),
                                       static_cast<UInt32>(-1));
            UInt32 best = greedyCount;
            Search(adjacency, order, 0, 0, colors, best);
            return best;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MinimumArborescence.h
    //  //  最小树形图：Chu–Liu / Edmonds 算法（有向最小生成树）
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  无向图有 MST，有向图对应「以 root 为根、每个节点恰有一条入边、可达所有
    //  //  节点」的最小权树形图。Chu–Liu/Edmonds 每轮为每个非根节点选最小入边；
    //  //  若形成环就把环缩成一个超级节点，并把进入环的边权减去对应入边权，重复
    //  //  直到无环。复杂度 O(VE)。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 节点编号 0..n-1，root 必须有效；n==0 返回 false，n==1 返回总权 0；
    //  //  * 允许负权与平行边；自环在选入边时忽略；
    //  //  * 只返回最小总权，不返回具体边集（缩环后的边还原需要额外记账，
    //  //    本模块不承担该职责）；
    //  //  * 总权使用 Int64，极端权重可能溢出，本模块不做饱和处理；
    //  //  * 不可达/无解返回 false，totalWeight 保持不变。
    // ========================================================================


    /// <summary>有向边。</summary>
    struct ArborescenceEdge final
    {
        /// <summary>起点。</summary>
        UInt32 From = 0;
        /// <summary>终点。</summary>
        UInt32 To = 0;
        /// <summary>权重。</summary>
        Int64 Weight = 0;
    };

    /// <summary>最小树形图求解器。</summary>
    class MinimumArborescence final
    {
    public:
        /// <summary>构造 <c>MinimumArborescence</c>：按参数初始化实例。</summary>
        MinimumArborescence() = delete;

        /// <summary>求以 root 为根的最小树形图总权；无解返回 false。</summary>
        [[nodiscard]] static bool Solve(SizeType nodeCount,
                                        const std::vector<ArborescenceEdge>& edges,
                                        SizeType root, Int64& totalWeight)
        {
            if (nodeCount == 0 || root >= nodeCount)
            {
                return false;
            }
            if (nodeCount == 1)
            {
                totalWeight = 0;
                return true;
            }
            struct WorkEdge final
            {
                SizeType From = 0;
                SizeType To = 0;
                Int64 Weight = 0;
            };
            std::vector<WorkEdge> current;
            current.reserve(edges.size());
            for (const ArborescenceEdge& edge : edges)
            {
                if (edge.From >= nodeCount || edge.To >= nodeCount
                    || edge.From == edge.To)
                {
                    continue;
                }
                current.push_back(WorkEdge{edge.From, edge.To, edge.Weight});
            }
            const Int64 infinity = std::numeric_limits<Int64>::max();
            Int64 total = 0;
            SizeType count = nodeCount;
            SizeType rootNode = root;

            for (;;)
            {
                std::vector<Int64> incoming(count, infinity);
                std::vector<SizeType> incomingFrom(count, 0);
                for (const WorkEdge& edge : current)
                {
                    if (edge.To != rootNode && edge.Weight < incoming[edge.To])
                    {
                        incoming[edge.To] = edge.Weight;
                        incomingFrom[edge.To] = edge.From;
                    }
                }
                for (SizeType node = 0; node < count; ++node)
                {
                    if (node != rootNode && incoming[node] == infinity)
                    {
                        return false;
                    }
                }
                for (SizeType node = 0; node < count; ++node)
                {
                    if (node != rootNode)
                    {
                        total += incoming[node];
                    }
                }

                // 在「每个节点指向其最小入边起点」的函数图上找环。
                std::vector<Int32> state(count, 0);
                std::vector<Int32> cycleOf(count, -1);
                Int32 cycleCount = 0;
                for (SizeType start = 0; start < count; ++start)
                {
                    if (start == rootNode || state[start] != 0)
                    {
                        continue;
                    }
                    std::vector<SizeType> path;
                    SizeType node = start;
                    while (node != rootNode && state[node] == 0)
                    {
                        state[node] = 1;
                        path.push_back(node);
                        node = incomingFrom[node];
                    }
                    if (node != rootNode && state[node] == 1)
                    {
                        const auto found = std::find(path.begin(), path.end(),
                                                     node);
                        for (auto iter = found; iter != path.end(); ++iter)
                        {
                            cycleOf[*iter] = cycleCount;
                        }
                        ++cycleCount;
                    }
                    for (const SizeType visited : path)
                    {
                        state[visited] = 2;
                    }
                }
                if (cycleCount == 0)
                {
                    totalWeight = total;
                    return true;
                }

                // 环 → 超级节点；非环节点保留。
                std::vector<SizeType> superId(static_cast<SizeType>(cycleCount), 0);
                SizeType nextId = 0;
                for (SizeType node = 0; node < count; ++node)
                {
                    if (cycleOf[node] < 0)
                    {
                        ++nextId;
                    }
                }
                SizeType nextSuper = nextId;
                for (Int32 cycle = 0; cycle < cycleCount; ++cycle)
                {
                    superId[static_cast<SizeType>(cycle)] = nextSuper++;
                }
                std::vector<SizeType> newId(count, 0);
                nextId = 0;
                for (SizeType node = 0; node < count; ++node)
                {
                    if (cycleOf[node] < 0)
                    {
                        newId[node] = nextId++;
                    }
                    else
                    {
                        newId[node] = superId[static_cast<SizeType>(cycleOf[node])];
                    }
                }

                std::vector<WorkEdge> next;
                next.reserve(current.size());
                for (const WorkEdge& edge : current)
                {
                    const Int32 fromCycle = cycleOf[edge.From];
                    const Int32 toCycle = cycleOf[edge.To];
                    if (fromCycle >= 0 && fromCycle == toCycle)
                    {
                        continue;
                    }
                    const SizeType from = newId[edge.From];
                    const SizeType to = newId[edge.To];
                    if (from == to)
                    {
                        continue;
                    }
                    Int64 weight = edge.Weight;
                    if (toCycle >= 0)
                    {
                        weight -= incoming[edge.To];
                    }
                    next.push_back(WorkEdge{from, to, weight});
                }
                rootNode = newId[rootNode];
                count = nextSuper;
                current = std::move(next);
            }
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MinimumMeanCycle.h
    //  //  最小平均环（Karp 算法）
    //  //
    //  //  背景
    //  //  --------------------------------------------------------------------------
    //  //  最小平均环问题要求在有向带权图中找到「环总权重 ÷ 边数」最小的环。
    //  //  Karp 定理：令 dp[k][v] 为从任意起点经过恰好 k 条边到达 v 的最小权重
    //  //  （dp[0][v] = 0），n 为顶点数，则
    //  //      μ* = min_v max_{0 ≤ k < n} (dp[n][v] - dp[k][v]) / (n - k)
    //  //  算法 O(n³) 时间、O(n²) 空间，可处理负权边与负环。本模块只返回均值，
    //  //  不重建具体环（Karp 的差值表不唯一确定环）。
    //  //
    //  //  规则与边界
    //  //  --------------------------------------------------------------------------
    //  //  * 邻接矩阵 n×n，+inf 表示无边，负权重允许，NaN 拒绝；
    //  //  * 无环（DAG）时 HasCycle=false，Mean 保持 0；
    //  //  * 自环按长度 1 的环处理；
    //  //  * n=0 或行长度不匹配返回 false；n>256 拒绝（O(n³) 与内存保护）。
    // ========================================================================


    /// <summary>最小平均环结果。</summary>
    struct MinimumMeanCycleResult final
    {
        /// <summary>是否存在环。</summary>
        bool HasCycle = false;
        /// <summary>最小平均权重。</summary>
        double Mean = 0.0;
    };

    /// <summary>Karp 最小平均环求解器。</summary>
    class MinimumMeanCycle final
    {
    public:
        /// <summary>支持的最大顶点数。</summary>
        static constexpr SizeType MaximumVertices = 256;

        /// <summary>构造 <c>MinimumMeanCycle</c>：按参数初始化实例。</summary>
        MinimumMeanCycle() = delete;

        /// <summary>求最小平均环。</summary>
        /// <param name="weight">n×n 邻接矩阵，+inf 表示无边。</param>
        /// <param name="result">输出结果。</param>
        /// <returns>输入合法时返回 true。</returns>
        [[nodiscard]] static bool Solve(
            const std::vector<std::vector<double>>& weight,
            MinimumMeanCycleResult& result)
        {
            result = MinimumMeanCycleResult{};
            const SizeType vertices = weight.size();
            if (vertices == 0 || vertices > MaximumVertices)
            {
                return false;
            }
            const double infinity = std::numeric_limits<double>::infinity();
            for (const std::vector<double>& row : weight)
            {
                if (row.size() != vertices)
                {
                    return false;
                }
                for (double value : row)
                {
                    if (std::isnan(value))
                    {
                        return false;
                    }
                    if (value == -infinity)
                    {
                        return false;
                    }
                }
            }
            std::vector<std::vector<double>> best(
                vertices + 1, std::vector<double>(vertices, infinity));
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                best[0][vertex] = 0.0;
            }
            for (SizeType step = 1; step <= vertices; ++step)
            {
                for (SizeType from = 0; from < vertices; ++from)
                {
                    if (!std::isfinite(best[step - 1][from]))
                    {
                        continue;
                    }
                    const double base = best[step - 1][from];
                    for (SizeType to = 0; to < vertices; ++to)
                    {
                        if (!std::isfinite(weight[from][to]))
                        {
                            continue;
                        }
                        const double candidate = base + weight[from][to];
                        if (candidate < best[step][to])
                        {
                            best[step][to] = candidate;
                        }
                    }
                }
            }
            const SizeType full = vertices;
            double minimum = infinity;
            bool found = false;
            for (SizeType vertex = 0; vertex < vertices; ++vertex)
            {
                if (!std::isfinite(best[full][vertex]))
                {
                    continue;
                }
                double worst = -infinity;
                for (SizeType step = 0; step < full; ++step)
                {
                    if (!std::isfinite(best[step][vertex]))
                    {
                        continue;
                    }
                    const double value =
                        (best[full][vertex] - best[step][vertex])
                        / static_cast<double>(full - step);
                    if (value > worst)
                    {
                        worst = value;
                    }
                }
                if (worst > -infinity && worst < minimum)
                {
                    minimum = worst;
                    found = true;
                }
            }
            if (found)
            {
                result.HasCycle = true;
                result.Mean = minimum;
            }
            return true;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/DinicMaxFlow.h
    //  //  Dinic 最大流：BFS 分层 + DFS 阻塞流，O(V²E)
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Algorithms/ 下有最短路与匹配，但没有最大流。Dinic 是网络流的基础算法，
    //  //  用于二分图匹配、最小割、流量分配。本文件实现整数容量的 Dinic，
    //  //  真值可用 Python Edmonds-Karp 独立对拍。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 边表存 (to, reverseEdgeIndex, capacity)；AddEdge 同时加反向边（容量 0）；
    //  //  * BFS 从源点建立 level 数组，DFS 只沿 level+1 的边推进；
    //  //  * 当前弧指针 iter[] 避免重复扫描已耗尽的边。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  节点数构造时固定；源点/汇点必须 < nodeCount；容量为 Int64 且非负。
    // ========================================================================


    /// <summary>Dinic 最大流。</summary>
    class DinicMaxFlow final
    {
    private:
        /// <summary>一条有向边。</summary>
        struct Edge
        {
            /// <summary>终点。</summary>
            SizeType To = 0;
            /// <summary>反向边在 graph[To] 中的下标。</summary>
            SizeType Reverse = 0;
            /// <summary>剩余容量。</summary>
            Int64 Capacity = 0;
        };

        /// <summary>邻接表。</summary>
        std::vector<std::vector<Edge>> graph_;
        /// <summary>层次数组。</summary>
        std::vector<Int32> level_;
        /// <summary>当前弧指针。</summary>
        std::vector<SizeType> iter_;

        /// <summary>BFS 建立层次图。</summary>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>汇点可达返回 true。</returns>
        bool BuildLevels(SizeType source, SizeType sink)
        {
            std::fill(level_.begin(), level_.end(), -1);
            level_[source] = 0;
            std::vector<SizeType> queue;
            queue.push_back(source);
            for (SizeType head = 0; head < queue.size(); ++head)
            {
                const SizeType current = queue[head];
                for (const Edge& edge : graph_[current])
                {
                    if (edge.Capacity > 0 && level_[edge.To] < 0)
                    {
                        level_[edge.To] = level_[current] + 1;
                        queue.push_back(edge.To);
                    }
                }
            }
            return level_[sink] >= 0;
        }

        /// <summary>DFS 找阻塞流。</summary>
        /// <param name="current">当前节点。</param>
        /// <param name="sink">汇点。</param>
        /// <param name="flow">当前流量。</param>
        /// <returns>增广流量。</returns>
        Int64 SendFlow(SizeType current, SizeType sink, Int64 flow)
        {
            if (current == sink)
            {
                return flow;
            }
            for (SizeType& i = iter_[current]; i < graph_[current].size(); ++i)
            {
                Edge& edge = graph_[current][i];
                if (edge.Capacity <= 0 || level_[edge.To] != level_[current] + 1)
                {
                    continue;
                }
                const Int64 pushed = SendFlow(edge.To, sink, (std::min)(flow, edge.Capacity));
                if (pushed > 0)
                {
                    edge.Capacity -= pushed;
                    graph_[edge.To][edge.Reverse].Capacity += pushed;
                    return pushed;
                }
            }
            return 0;
        }

    public:
        /// <summary>构造网络。</summary>
        /// <param name="nodeCount">节点数。</param>
        explicit DinicMaxFlow(SizeType nodeCount)
            : graph_(nodeCount < 1 ? 1 : nodeCount)
            , level_(nodeCount < 1 ? 1 : nodeCount)
            , iter_(nodeCount < 1 ? 1 : nodeCount)
        {
        }

        /// <summary>加一条有向边（含反向边）。</summary>
        /// <param name="from">起点。</param>
        /// <param name="to">终点。</param>
        /// <param name="capacity">容量。</param>
        /// <returns>合法且容量非负返回 true。</returns>
        bool AddEdge(SizeType from, SizeType to, Int64 capacity)
        {
            if (from >= graph_.size() || to >= graph_.size() || capacity < 0)
            {
                return false;
            }
            Edge forward;
            forward.To = to;
            forward.Reverse = graph_[to].size();
            forward.Capacity = capacity;
            Edge backward;
            backward.To = from;
            backward.Reverse = graph_[from].size();
            backward.Capacity = 0;
            graph_[from].push_back(forward);
            graph_[to].push_back(backward);
            return true;
        }

        /// <summary>计算源到汇的最大流。</summary>
        /// <param name="source">源点。</param>
        /// <param name="sink">汇点。</param>
        /// <returns>最大流值；源汇非法返回 0。</returns>
        [[nodiscard]] Int64 MaxFlow(SizeType source, SizeType sink)
        {
            if (source >= graph_.size() || sink >= graph_.size() || source == sink)
            {
                return 0;
            }
            Int64 total = 0;
            while (BuildLevels(source, sink))
            {
                std::fill(iter_.begin(), iter_.end(), 0);
                while (true)
                {
                    constexpr Int64 infinity = 1ll << 60;
                    const Int64 pushed = SendFlow(source, sink, infinity);
                    if (pushed == 0)
                    {
                        break;
                    }
                    total += pushed;
                }
            }
            return total;
        }
    };

    // ========================================================================
    //  //  ASL/Algorithms/MinCostFlowSolver.h
    //  //  最小费用最大流（SPFA 连续增广最短路，容量与费用为整数）
    //  //
    //  //  为什么需要它
    //  //  --------------------------------------------------------------------------
    //  //  运输、匹配、任务分配都归约到最小费用流。DinicMaxFlow 只管流量不管费用，
    //  //  这里补上费用维度：每轮在当前残量图上找单位费用最短路，按瓶颈增广。
    //  //  反向边费用取负，因此在有负费用的残量边上不能用 Dijkstra，采用 SPFA。
    //  //
    //  //  规则
    //  //  * 输入边为有向边 (u, v)，容量 cap，单位费用 cost；
    //  //  * 增广直到达到 limit 或源汇不连通；返回 (流量, 总费用)；
    //  //  * 总费用 = Σ 增广量 × 路径单位费用（含反向退流）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  顶点数上限 32、边数上限 128；指针为空或参数非法返回 false。
    // ========================================================================


    /// <summary>最小费用流求解器。</summary>
    class MinCostFlowSolver final
    {
    public:
        /// <summary>最大顶点数。</summary>
        static constexpr SizeType MaximumVertices = 32;
        /// <summary>最大边数。</summary>
        static constexpr SizeType MaximumEdges = 128;

        /// <summary>有向费用边。</summary>
        struct CostEdge final
        {
            /// <summary>起点。</summary>
            UInt32 From = 0;
            /// <summary>终点。</summary>
            UInt32 To = 0;
            /// <summary>容量。</summary>
            Int64 Capacity = 0;
            /// <summary>单位费用。</summary>
            Int64 Cost = 0;
        };

        /// <summary>求解结果。</summary>
        struct FlowResult final
        {
            /// <summary>实际流量。</summary>
            Int64 Flow = 0;
            /// <summary>总费用。</summary>
            Int64 Cost = 0;
        };

        /// <summary>构造 <c>MinCostFlowSolver</c>：按参数初始化实例。</summary>
        MinCostFlowSolver() = delete;

        /// <summary>求解 min-cost max-flow。</summary>
        [[nodiscard]] static bool Solve(const CostEdge* edges, SizeType edgeCount,
                                         UInt32 vertexCount, UInt32 source,
                                         UInt32 sink, Int64 limit,
                                         FlowResult& result) noexcept
        {
            if (edges == nullptr || vertexCount == 0
                || vertexCount > MaximumVertices || edgeCount > MaximumEdges)
            {
                return false;
            }
            Int64 used[MaximumEdges]{};
            bool inQueue[MaximumVertices]{};
            Int64 distance[MaximumVertices]{};
            Int64 bottleneck[MaximumVertices]{};
            UInt32 previousEdge[MaximumVertices]{};
            bool hasPrevious[MaximumVertices]{};

            result.Flow = 0;
            result.Cost = 0;
            while (result.Flow < limit)
            {
                for (UInt32 i = 0; i < vertexCount; ++i)
                {
                    distance[i] = (i == source) ? 0 : Int64Max;
                    inQueue[i] = false;
                    hasPrevious[i] = false;
                    previousEdge[i] = 0;
                    bottleneck[i] = 0;
                }
                UInt32 queue[MaximumVertices * MaximumEdges]{};
                SizeType head = 0;
                SizeType tail = 0;
                queue[tail++] = source;
                inQueue[source] = true;
                while (head < tail)
                {
                    const UInt32 u = queue[head++];
                    inQueue[u] = false;
                    for (SizeType index = 0; index < edgeCount; ++index)
                    {
                        const CostEdge& edge = edges[index];
                        UInt32 v = 0;
                        Int64 capacity = 0;
                        Int64 cost = 0;
                        if (edge.From == u && edge.To != u)
                        {
                            v = edge.To;
                            capacity = edge.Capacity - used[index];
                            cost = edge.Cost;
                        }
                        else if (edge.To == u && edge.From != u)
                        {
                            v = edge.From;
                            capacity = used[index];
                            cost = -edge.Cost;
                        }
                        else
                        {
                            continue;
                        }
                        if (capacity <= 0 || v >= vertexCount) { continue; }
                        if (distance[u] + cost < distance[v])
                        {
                            distance[v] = distance[u] + cost;
                            previousEdge[v] = static_cast<UInt32>(index);
                            hasPrevious[v] = true;
                            bottleneck[v] = (bottleneck[u] == 0)
                                ? capacity
                                : ((bottleneck[u] < capacity) ? bottleneck[u] : capacity);
                            if (!inQueue[v])
                            {
                                queue[tail++] = v;
                                inQueue[v] = true;
                            }
                        }
                    }
                }
                if (!hasPrevious[sink]) { break; }
                const Int64 augment = (bottleneck[sink] < limit - result.Flow)
                    ? bottleneck[sink] : (limit - result.Flow);
                if (augment <= 0) { break; }
                UInt32 vertex = sink;
                while (vertex != source)
                {
                    const SizeType index = previousEdge[vertex];
                    if (edges[index].To == vertex) { used[index] += augment; }
                    else { used[index] -= augment; }
                    result.Cost += augment * edges[index].Cost
                        * ((edges[index].To == vertex) ? 1 : -1);
                    vertex = edges[index].From == vertex
                        ? edges[index].To : edges[index].From;
                }
                result.Flow += augment;
            }
            return true;
        }

    private:
        /// <summary>距离无穷大。</summary>
        static constexpr Int64 Int64Max = 0x7FFFFFFFFFFFFFFFll;
    };

    // ========================================================================
    //  //  ASL/Algorithms/GomoryHuTree.h
    //  //  Gomory-Hu 树：用 n-1 次最大流构造"全点对最小割"的树表示
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  n 个点两两之间的最小割有 O(n²) 个值，但 Gomory-Hu 证明它们可以由一棵
    //  //  n-1 条边的树完全表示（树上两点最小边权 = 原图两点最小割）。这是"用 n-1
    //  //  次最大流替代 O(n²) 次"的经典结果。本文件实现构造过程，可用 Python
    //  //  暴力枚举子集对拍。
    //  //
    //  //  实现要点
    //  //  * 初始 parent[i]=0；对每个 i=1..n-1，以 i 与 parent[i] 为源汇求最大流；
    //  //  * 按残量网络从源可达性划分 S，更新 parent 关系；
    //  //  * 输出每个点与 parent 的割值（即树边权重）。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  n<2 返回空；无向图权重按双向加边处理。
    // ========================================================================


    /// <summary>Gomory-Hu 树构造器。</summary>
    class GomoryHuTree final
    {
    private:
        /// <summary>一次最大流（Edmonds-Karp，规模小）。</summary>
        /// <param name="capacity">容量矩阵（会被修改为残量）。</param>
        /// <param name="nodeCount">节点数。</param>
        /// <param name="source">源。</param>
        /// <param name="sink">汇。</param>
        /// <param name="reachable">输出源可达集合。</param>
        /// <returns>最大流值。</returns>
        static Int64 MaxFlow(std::vector<std::vector<Int64>> capacity, SizeType nodeCount,
                             SizeType source, SizeType sink, std::vector<bool>& reachable)
        {
            Int64 total = 0;
            while (true)
            {
                std::vector<SizeType> parent(nodeCount, static_cast<SizeType>(-1));
                parent[source] = source;
                std::vector<SizeType> queue;
                queue.push_back(source);
                for (SizeType head = 0; head < queue.size(); ++head)
                {
                    const SizeType u = queue[head];
                    for (SizeType v = 0; v < nodeCount; ++v)
                    {
                        if (parent[v] == static_cast<SizeType>(-1) && capacity[u][v] > 0)
                        {
                            parent[v] = u;
                            queue.push_back(v);
                        }
                    }
                }
                if (parent[sink] == static_cast<SizeType>(-1))
                {
                    reachable.assign(nodeCount, false);
                    for (SizeType v = 0; v < nodeCount; ++v)
                    {
                        reachable[v] = (parent[v] != static_cast<SizeType>(-1));
                    }
                    return total;
                }
                Int64 bottleneck = -1;
                for (SizeType v = sink; v != source; v = parent[v])
                {
                    const Int64 value = capacity[parent[v]][v];
                    if (bottleneck < 0 || value < bottleneck) { bottleneck = value; }
                }
                for (SizeType v = sink; v != source; v = parent[v])
                {
                    capacity[parent[v]][v] -= bottleneck;
                    capacity[v][parent[v]] += bottleneck;
                }
                total += bottleneck;
            }
        }

    public:
        /// <summary>构造 <c>GomoryHuTree</c>：按参数初始化实例。</summary>
        GomoryHuTree() = delete;

        /// <summary>构造 Gomory-Hu 树。</summary>
        /// <param name="nodeCount">节点数。</param>
        /// <param name="from">边端点 u。</param>
        /// <param name="to">边端点 v。</param>
        /// <param name="weight">边权。</param>
        /// <param name="edgeCount">边数。</param>
        /// <param name="parents">输出：每点的父（parents[0] = NPos）。</param>
        /// <param name="cuts">输出：每点与父的割值。</param>
        static void Build(SizeType nodeCount, const SizeType* from, const SizeType* to,
                          const Int64* weight, SizeType edgeCount,
                          std::vector<SizeType>& parents, std::vector<Int64>& cuts)
        {
            parents.assign(nodeCount, 0);
            cuts.assign(nodeCount, 0);
            if (nodeCount < 2)
            {
                return;
            }
            std::vector<std::vector<Int64>> base(nodeCount, std::vector<Int64>(nodeCount, 0));
            for (SizeType i = 0; i < edgeCount; ++i)
            {
                if (from[i] < nodeCount && to[i] < nodeCount && from[i] != to[i])
                {
                    base[from[i]][to[i]] += weight[i];
                    base[to[i]][from[i]] += weight[i];
                }
            }
            for (SizeType i = 1; i < nodeCount; ++i)
            {
                std::vector<bool> reachable;
                const Int64 flow = MaxFlow(base, nodeCount, i, parents[i], reachable);
                cuts[i] = flow;
                for (SizeType j = i + 1; j < nodeCount; ++j)
                {
                    if (parents[j] == parents[i] && reachable[j])
                    {
                        parents[j] = i;
                    }
                }
                // Gusfield 的父指针修正：若 i 的祖父在 S 内，则把 i 的父改成祖父，
                // 并把原父的割值转给 i（保持树边权语义）
                // Gusfield 修正：若 i 的祖父在 S 内，则把 i 的父改为祖父，
                // 同时把原父的父改成 i（父子交换），割值随之转移。
                if (parents[i] != 0 && reachable[parents[parents[i]]])
                {
                    const SizeType oldParent = parents[i];
                    parents[i] = parents[oldParent];
                    parents[oldParent] = i;      // 关键：交换，缺这行树就错
                    cuts[i] = cuts[oldParent];
                    cuts[oldParent] = flow;
                }
            }
            parents[0] = static_cast<SizeType>(-1);
        }
    };

}  // namespace ASL::Algorithms
