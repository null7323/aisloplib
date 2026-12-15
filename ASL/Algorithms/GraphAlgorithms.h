#pragma once

// ============================================================================
//  ASL/Algorithms/GraphAlgorithms.h
//  图算法门类：图表示、遍历、最短路径、生成树、拓扑排序、强连通分量、二分图、最大流
//
//  为什么单独成头
//  --------------------------------------------------------------------------
//  本库此前完全没有图算法。图算法的接口形状与排序 / 字符串算法差别很大：
//  需要一套邻接表表示、若干"结果对象"（最短路结果）以及互相复用的遍历内核。
//  集中在一个自包含头里，既避免把图表示硬塞进 Collections（图不是通用容器），
//  也让只用一次 BFS 的调用方不必拉进整个 ASL.h。
//
//  设计约定
//  --------------------------------------------------------------------------
//  * 顶点编号固定为 0..VertexCount()-1 的连续整数，所有 API 都以编号而非迭代器
//    为参数；越界一律返回 false（不抛异常），错误原因写入 String& error。
//  * 失败语义统一为 bool + String& error：false 表示"算法无法给出有效结果"
//    （负权、有环、图不连通到目标、参数越界等），error 给出人类可读原因。
//    返回容器类结果的函数（FloydWarshall、StronglyConnectedComponents 等）
//    没有失败路径，因此不提供 error 参数。
//  * 不可达距离用 std::numeric_limits<double>::infinity() 表示，而不是 -1：
//    这样 dist[u] + w 的比较在数学上仍然成立，调用方也不必区分哨兵值。
//  * 容器的扩容可能抛出 std::bad_alloc（分配失败）；除此之外本头不抛异常。
//
//  复杂度总览
//  --------------------------------------------------------------------------
//      BFS / DFS / 连通分量 / 环检测        O(V + E)
//      Dijkstra（二叉堆）                   O((V + E) log V)
//      Bellman-Ford                         O(V * E)
//      Floyd-Warshall                       O(V^3) 时间、O(V^2) 空间
//      A*                                   O(E log V)（启发式可采纳时最优）
//      Kruskal                              O(E log E)（排序 + 并查集）
//      Prim                                 O(E log V)
//      Kahn 拓扑排序                        O(V + E)
//      Tarjan 强连通分量                    O(V + E)
//      二分图判定                           O(V + E)
//      Edmonds-Karp 最大流                  O(V * E^2)
//
//  线程安全
//  --------------------------------------------------------------------------
//  所有类都是值语义的普通对象，内部没有任何全局可写状态（唯一的函数级静态量
//  是只读的空邻接表）。多个线程各自持有 Graph 实例时互不干扰；共享同一个
//  const Graph 并发跑只读算法也是安全的。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Delegate.h"
#include "../String.h"
#include "../Collections/List.h"
#include "../Collections/Queue.h"
#include "../Collections/Stack.h"

#include "UnionFind.h"
#include "GraphKernels.h"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

namespace ASL::Algorithms
{
    /// <summary>表示"没有这个顶点"的哨兵编号：<c>ShortestPathResult::Previous</c> 用它标记无前驱，遍历内核用它标记无父节点。</summary>
    /// <remarks>
    /// 取值等于 <c>ASL::InvalidIndex</c>（<c>SizeType</c> 的最大值），因此与任何
    /// 合法顶点编号都不相同。调用方不应把该值当索引使用。
    /// </remarks>
    inline constexpr SizeType kNoVertex = InvalidIndex;

    // ========================================================================
    //  邻接表条目
    // ========================================================================

    /// <summary>邻接表中的一条出边：目标顶点编号与边权。</summary>
    /// <remarks>
    /// 只记录"从当前顶点出发能看到什么"，不记录起点；起点由它所在的邻接表下标
    /// 隐含。这样每条有向边只存一份数据，无向边则在两个端点的表里各存一份。
    /// </remarks>
    struct Edge
    {
        /// <summary>这条边指向的顶点编号。</summary>
        SizeType To = 0;

        /// <summary>边的权重，默认 1.0；负值表示负权边，只有 Bellman-Ford / Floyd-Warshall 能处理。</summary>
        double Weight = 1.0;
    };

    // ========================================================================
    //  图表示
    // ========================================================================

    /// <summary>邻接表图：顶点编号 0..VertexCount()-1，支持有向与无向两种模式，边权为 double。</summary>
    /// <remarks>
    /// 空间复杂度 O(V + E)：一个长度为 V 的外层表，每条有向弧在对应表里占一项。
    /// 无向图由 <c>AddUndirectedEdge</c> 同时写入两个方向，因此内部表示始终是
    /// "有向弧的集合"，遍历算法不需要为无向图写第二套代码。
    ///
    /// 边权允许为负；是否接受负权由具体算法决定（Dijkstra / A* 会拒绝，
    /// Bellman-Ford / Floyd-Warshall 接受）。图本身不做校验。
    ///
    /// 顶点数在构造时固定，不支持动态增删顶点（图算法里这会让所有缓存的下标
    /// 失效，收益远小于风险）。需要换规模时新建一个 Graph 即可。
    /// </remarks>
    class Graph final
    {
    public:
        /// <summary>构造一个含 <paramref name="vertexCount"/> 个孤立顶点的图。</summary>
        /// <param name="vertexCount">顶点个数，顶点编号为 [0, vertexCount)；允许为 0，此时是空图。</param>
        /// <param name="directed">true 表示有向图（AddEdge 只加一条弧），false 表示无向图（只能用 AddUndirectedEdge 加边）。</param>
        /// <remarks>时间复杂度 O(vertexCount)，只做外层表的构造，不分配任何边存储。</remarks>
        explicit Graph(SizeType vertexCount, bool directed = true)
            : adjacency(vertexCount)
            , edgeRecords()
            , vertexCountValue(vertexCount)
            , directedValue(directed)
            , edgeCountValue(0)
            , negativeArcCount(0)
        {
        }

        /// <summary>添加一条有向边；同 (from, to) 已存在时把权重更新为新值而不是丢弃。</summary>
        /// <param name="from">起点编号，须小于 VertexCount()。</param>
        /// <param name="to">终点编号，须小于 VertexCount()。</param>
        /// <param name="weight">边权，允许为负；默认 1.0。</param>
        /// <returns>插入或更新成功返回 true；任一顶点越界返回 false 且不改变图。</returns>
        /// <remarks>
        /// 单次调用摊还 O(out-degree(from))：需要线性扫描起点表以判断重复边。
        /// 重复边的语义是"更新权重"而不是"并行边"，因为 Dijkstra / Kruskal 等
        /// 算法都假设同一对顶点之间只有一条边；保留两条会让结果依赖遍历顺序。
        ///
        /// 在无向图上调用本函数也是合法的，但只会写入一个方向，形成"半条"边；
        /// 正常的无向建图应使用 <c>AddUndirectedEdge</c>。
        /// </remarks>
        bool AddEdge(SizeType from, SizeType to, double weight = 1.0)
        {
            if (from >= vertexCountValue || to >= vertexCountValue)
            {
                return false;
            }

            // 无向图里如果反向弧已存在，说明这条逻辑边已经被计过数，不能再 +1。
            const bool reverseAlreadyCounted = !directedValue && HasEdge(to, from);
            const EdgeOutcome outcome = AddArc(from, to, weight);
            if (outcome == EdgeOutcome::Added && !reverseAlreadyCounted)
            {
                ++edgeCountValue;
            }
            return outcome != EdgeOutcome::Rejected;
        }

        /// <summary>添加一条无向边，等价于同时加入 a-&gt;b 与 b-&gt;a 两条弧。</summary>
        /// <param name="a">第一个端点编号，须小于 VertexCount()。</param>
        /// <param name="b">第二个端点编号，须小于 VertexCount()。</param>
        /// <param name="weight">边权，允许为负；默认 1.0。</param>
        /// <returns>成功返回 true；图是有向图或端点越界时返回 false 且不改变图。</returns>
        /// <remarks>
        /// 无向图专用的入口。在有向图上调用直接失败，而不是"悄悄加两条弧"——那样
        /// 会让 IsDirected() 的语义和实际边集不一致，调用方很难发现建图错误。
        ///
        /// a == b 时只写入一条自环（写两条会让邻接表出现两个完全相同的条目，
        /// 环检测和度统计都会重复计数）。时间复杂度 O(out-degree(a) + out-degree(b))。
        /// </remarks>
        bool AddUndirectedEdge(SizeType a, SizeType b, double weight = 1.0)
        {
            if (directedValue || a >= vertexCountValue || b >= vertexCountValue)
            {
                return false;
            }

            if (a == b)
            {
                const bool alreadyPresent = HasEdge(a, a);
                const EdgeOutcome selfOutcome = AddArc(a, a, weight);
                if (selfOutcome == EdgeOutcome::Added && !alreadyPresent)
                {
                    ++edgeCountValue;
                }
                return selfOutcome != EdgeOutcome::Rejected;
            }

            const bool existed = HasEdge(a, b) || HasEdge(b, a);
            const EdgeOutcome forward = AddArc(a, b, weight);
            const EdgeOutcome backward = AddArc(b, a, weight);
            if (forward == EdgeOutcome::Rejected || backward == EdgeOutcome::Rejected)
            {
                return false;
            }
            if (!existed)
            {
                ++edgeCountValue;
            }
            return true;
        }

        /// <summary>顶点个数（构造时确定，之后不变）。</summary>
        /// <returns>[0, VertexCount()) 是全部合法顶点编号。</returns>
        [[nodiscard]] SizeType VertexCount() const noexcept
        {
            return vertexCountValue;
        }

        /// <summary>逻辑边数。</summary>
        /// <returns>有向图是弧的条数；无向图是"无序对"的条数（同一条无向边只算 1）。</returns>
        [[nodiscard]] SizeType EdgeCount() const noexcept
        {
            return edgeCountValue;
        }

        /// <summary>图是否按有向模式构造。</summary>
        /// <returns>构造参数 directed 的原值；不随加边操作改变。</returns>
        [[nodiscard]] bool IsDirected() const noexcept
        {
            return directedValue;
        }

        /// <summary>取某个顶点的出边表（无向图则是该顶点的全部关联边）。</summary>
        /// <param name="vertex">顶点编号；越界时返回一个静态空表而不是抛异常。</param>
        /// <returns>只读引用，元素顺序等于加边顺序；引用在图被修改后仍然有效，但内容会变。</returns>
        /// <remarks>
        /// 返回引用而不是拷贝，是为了让遍历内核（BFS/DFS/Dijkstra）零拷贝地
        /// 迭代邻接表。越界返回静态空表可以让调用方省掉一次边界判断，代价是
        /// 无法区分"越界"与"孤立顶点"——两者都表现为空表。
        /// </remarks>
        [[nodiscard]] const Collections::List<Edge>& Neighbors(SizeType vertex) const
        {
            static const Collections::List<Edge> emptyNeighbors;
            if (vertex >= vertexCountValue)
            {
                return emptyNeighbors;
            }
            return adjacency[vertex];
        }

        /// <summary>图中是否存在权重为负的弧。</summary>
        /// <returns>至少一条弧的权重小于 0 时返回 true。</returns>
        /// <remarks>
        /// O(1)：加边 / 更新边权时增量维护负权弧计数，查询只读一个计数器。
        /// Dijkstra 与 A* 用它做前置条件检查；无向图中的负权边必然构成负环，
        /// 因为同一条边可以来回走，Bellman-Ford 会据此报告负环。
        /// </remarks>
        [[nodiscard]] bool HasNegativeWeight() const noexcept
        {
            return negativeArcCount > 0;
        }

        /// <summary>判断某条有向弧是否存在。</summary>
        /// <param name="from">起点编号，越界时返回 false。</param>
        /// <param name="to">终点编号，越界时返回 false。</param>
        /// <returns>存在 from-&gt;to 时返回 true。</returns>
        /// <remarks>线性扫描起点表，O(out-degree(from))；无向图的两个方向都返回 true。</remarks>
        [[nodiscard]] bool HasEdge(SizeType from, SizeType to) const
        {
            if (from >= vertexCountValue || to >= vertexCountValue)
            {
                return false;
            }
            for (const Edge& edge : adjacency[from])
            {
                if (edge.To == to)
                {
                    return true;
                }
            }
            return false;
        }

        /// <summary>取一条弧的权重。</summary>
        /// <param name="from">起点编号。</param>
        /// <param name="to">终点编号。</param>
        /// <returns>存在时返回该权重；不存在或端点越界时返回 -1.0。</returns>
        /// <remarks>
        /// 哨兵 -1.0 与"合法权重 -1.0"不可区分，因此需要区分时请先调用
        /// <c>HasEdge</c>。之所以不返回 NaN，是因为 NaN 参与比较时全部为 false，
        /// 会让 <c>weight &lt; 0</c> 这类判断静默失效，比误判更难排查。
        /// </remarks>
        [[nodiscard]] double EdgeWeight(SizeType from, SizeType to) const
        {
            if (from >= vertexCountValue || to >= vertexCountValue)
            {
                return -1.0;
            }
            for (const Edge& edge : adjacency[from])
            {
                if (edge.To == to)
                {
                    return edge.Weight;
                }
            }
            return -1.0;
        }

        /// <summary>删除全部边，保留顶点数。</summary>
        /// <remarks>
        /// O(V + E)：清空每个顶点的邻接表并重置边数、负权弧计数。
        /// 顶点编号空间不变，因此可以复用同一个 Graph 反复建图，避免重新分配
        /// 外层表；这一点与 <c>UnionFind::Reset</c> 的复用思路一致。
        /// </remarks>
        void Clear()
        {
            for (Collections::List<Edge>& list : adjacency)
            {
                list.Clear();
            }
            edgeRecords.Clear();
            edgeCountValue = 0;
            negativeArcCount = 0;
        }

    private:
        /// <summary>加边内部结果：区分"新增"与"更新"，供调用方决定是否增加 EdgeCount。</summary>
        enum class EdgeOutcome
        {
            /// <summary>枚举值 <c>Added</c>。</summary>
            Added,
            /// <summary>枚举值 <c>Updated</c>。</summary>
            Updated,
            /// <summary>枚举值 <c>Rejected</c>。</summary>
            Rejected,
        };

        /// <summary>按插入顺序记录的一条边，带起点；只有 MaxFlow 需要这个顺序。</summary>
        struct EdgeRecord
        {
            /// <summary>字段 <c>From</c>：保存所属类型的状态。</summary>
            SizeType From = 0;
            /// <summary>字段 <c>To</c>：保存所属类型的状态。</summary>
            SizeType To = 0;
            /// <summary>字段 <c>Weight</c>：保存所属类型的状态。</summary>
            double Weight = 1.0;
        };

        /// <summary>把一条弧写入 from 的邻接表：已存在则更新权重，否则追加。</summary>
        /// <param name="from">起点编号，调用方保证不越界。</param>
        /// <param name="to">终点编号，调用方保证不越界。</param>
        /// <param name="weight">新权重。</param>
        /// <returns>新增返回 Added，更新返回 Updated；本函数自身不会返回 Rejected。</returns>
        /// <remarks>
        /// 更新时同时修正负权弧计数与边记录表里的权重，保证 <c>HasNegativeWeight</c>
        /// 和 <c>MaxFlow</c> 看到的容量始终与邻接表一致。边记录表按插入顺序保存，
        /// 更新走一次线性查找——重复加边在实际建图里很少见，不值得为它建哈希索引。
        /// </remarks>
        EdgeOutcome AddArc(SizeType from, SizeType to, double weight)
        {
            const bool becomesNegative = weight < 0.0;

            for (Edge& edge : adjacency[from])
            {
                if (edge.To == to)
                {
                    if (edge.Weight < 0.0)
                    {
                        --negativeArcCount;
                    }
                    if (becomesNegative)
                    {
                        ++negativeArcCount;
                    }
                    edge.Weight = weight;

                    for (EdgeRecord& record : edgeRecords)
                    {
                        if (record.From == from && record.To == to)
                        {
                            record.Weight = weight;
                            break;
                        }
                    }
                    return EdgeOutcome::Updated;
                }
            }

            Edge edge;
            edge.To = to;
            edge.Weight = weight;
            adjacency[from].PushBack(edge);

            EdgeRecord record;
            record.From = from;
            record.To = to;
            record.Weight = weight;
            edgeRecords.PushBack(record);

            if (becomesNegative)
            {
                ++negativeArcCount;
            }
            return EdgeOutcome::Added;
        }

        Collections::List<Collections::List<Edge>> adjacency;  ///< 每个顶点的出边表，下标即顶点编号。
        Collections::List<EdgeRecord> edgeRecords;             ///< 按加边顺序保存的边，供最大流按序输出流量。
        SizeType vertexCountValue;                             ///< 顶点个数，构造后不变。
        bool directedValue;                                    ///< true 为有向图，false 为无向图。
        SizeType edgeCountValue;                               ///< 逻辑边数：无向图同一对顶点只算一次。
        SizeType negativeArcCount;                             ///< 权重小于 0 的弧数量，用于 O(1) 判断负权。

        friend class MaxFlow;
    };

    // ========================================================================
    //  遍历
    // ========================================================================

    /// <summary>图遍历与结构判定：BFS、DFS、连通分量、环检测。</summary>
    /// <remarks>
    /// 全部是静态函数，不持有状态。所有遍历都只沿出边前进；对无向图而言，
    /// <c>AddUndirectedEdge</c> 已经把每条边写成双向弧，所以行为与"沿边前进"一致。
    /// </remarks>
    class GraphTraversal final
    {
    public:
        /// <summary>从 start 出发做广度优先搜索，返回访问顺序。</summary>
        /// <param name="graph">待遍历的图。</param>
        /// <param name="start">起点编号；越界时返回空表。</param>
        /// <param name="reachable">可选的输出参数：非空时被重设为长度 VertexCount() 的布尔表，标记每个顶点是否可达（含起点自身）。</param>
        /// <returns>按出队顺序排列的顶点编号；每个顶点至多出现一次。</returns>
        /// <remarks>
        /// 时间复杂度 O(V + E)，空间 O(V)。用显式队列而不是递归，因此不受图深度
        /// 影响。多个连通分量时只遍历起点所在的那一个；其余顶点在 reachable 中
        /// 保持 false。访问顺序取决于邻接表的插入顺序，同一张图多次调用结果一致。
        /// </remarks>
        static Collections::List<SizeType> BreadthFirst(const Graph& graph, SizeType start,
                                                        Collections::List<bool>* reachable = nullptr)
        {
            const SizeType count = graph.VertexCount();
            if (reachable != nullptr)
            {
                reachable->Assign(count, false);
            }
            if (start >= count)
            {
                return {};
            }

            auto order = Implementation::BreadthFirstOrder(count, start,
                [&](SizeType vertex) -> const auto& { return graph.Neighbors(vertex); });
            if (reachable != nullptr)
            {
                for (SizeType vertex : order)
                {
                    (*reachable)[vertex] = true;
                }
            }
            return order;
        }

        /// <summary>从 start 出发做递归式深度优先搜索，返回前序访问顺序。</summary>
        /// <param name="graph">待遍历的图。</param>
        /// <param name="start">起点编号；越界时返回空表。</param>
        /// <returns>按首次访问顺序（前序）排列的顶点编号。</returns>
        /// <remarks>
        /// 时间复杂度 O(V + E)，但栈深度最坏为 V。顶点数上万且形状接近一条链时
        /// 会消耗与 V 成正比的调用栈，可能触发栈溢出；这类输入请改用
        /// <c>DepthFirstIterative</c>，两者返回的访问顺序完全相同。
        /// </remarks>
        static Collections::List<SizeType> DepthFirst(const Graph& graph, SizeType start)
        {
            Collections::List<SizeType> order;
            const SizeType count = graph.VertexCount();
            if (start >= count)
            {
                return order;
            }

            std::vector<char> visited(count, 0);
            DepthFirstVisit(graph, start, visited, order);
            return order;
        }

        /// <summary>用显式栈实现深度优先搜索，避免深图耗尽调用栈。</summary>
        /// <param name="graph">待遍历的图。</param>
        /// <param name="start">起点编号；越界时返回空表。</param>
        /// <returns>前序访问顺序，与 <c>DepthFirst</c> 逐项相同。</returns>
        /// <remarks>
        /// 时间复杂度 O(V + E)，辅助空间是堆上的 O(V) 而不是调用栈上的 O(V)。
        /// 实现要点：栈里存"顶点 + 下一条待检查出边的下标"，弹出前不标记完成，
        /// 这样每个顶点只入栈一次，顺序与递归版一致。若只把邻接点压栈再在弹出时
        /// 标记，会得到"逆序的层序"而不是真正的 DFS 前序。
        /// </remarks>
        static Collections::List<SizeType> DepthFirstIterative(const Graph& graph, SizeType start)
        {
            const SizeType count = graph.VertexCount();
            if (start >= count)
            {
                return {};
            }
            return Implementation::DepthFirstOrder(count, start,
                [&](SizeType vertex) -> const auto& { return graph.Neighbors(vertex); });
        }

        /// <summary>把图按边连通性划分成若干个连通分量。</summary>
        /// <param name="graph">待划分的图；有向图按"弱连通"处理，即忽略边的方向。</param>
        /// <returns>每个分量一个顶点列表；分量之间按各自最小顶点编号升序排列。</returns>
        /// <remarks>
        /// 时间复杂度 O((V + E) * α(V))：复用 <c>UnionFind</c>，对每条边做一次 Union，
        /// 再按代表元分组，比 BFS 版本少一次显式遍历。孤立顶点自成一个分量，
        /// 因此返回表的分量个数对无向图等于连通分量数，空图返回空表。
        ///
        /// 有向图上的"强连通分量"请用 <c>GraphStructure::StronglyConnectedComponents</c>；
        /// 本函数对有向图给出的是弱连通划分。
        /// </remarks>
        static Collections::List<Collections::List<SizeType>> ConnectedComponents(const Graph& graph)
        {
            Collections::List<Collections::List<SizeType>> components;
            Implementation::VisitWeakComponents(graph.VertexCount(),
                [&](SizeType vertex) -> const auto& { return graph.Neighbors(vertex); },
                [&](SizeType vertex, SizeType component)
                {
                    if (component == components.Count())
                    {
                        components.PushBack(Collections::List<SizeType>());
                    }
                    components[component].PushBack(vertex);
                });
            return components;
        }

        /// <summary>判断图中是否存在环。</summary>
        /// <param name="graph">待检测的图；有向与无向分别使用不同的判定规则。</param>
        /// <returns>存在至少一个有向环（或含自环的无向环）时返回 true。</returns>
        /// <remarks>
        /// 时间复杂度 O(V + E)。有向图用三色标记：遇到指向"灰色"（在当前递归
        /// 路径上）顶点的弧即说明成环；指向黑色顶点只是交叉边，不算环。无向图用
        /// 父节点法：遇到已访问且不是父节点的邻居即成环，自环单独成立，因为
        /// 邻居等于自身而父节点不等于自身。
        ///
        /// 实现直接复用 <c>FindCycle</c>，保证两个 API 的判定结果永远一致。
        /// </remarks>
        static bool HasCycle(const Graph& graph)
        {
            return !FindCycle(graph).IsEmpty();
        }

        /// <summary>找出一个具体的环。</summary>
        /// <param name="graph">待检测的图。</param>
        /// <returns>顶点序列，首尾是同一个顶点（例如 0,1,2,0）；无环时返回空表。</returns>
        /// <remarks>
        /// 时间复杂度 O(V + E)。返回的相邻点对（含最后一对）都是图中真实存在的
        /// 边，可以直接用于展示或进一步校验。只返回一个环而不是全部环——枚举
        /// 所有环是指数级的，不适合放在通用接口里。
        ///
        /// 有向图采用迭代三色 DFS：一旦发现指向灰色顶点的弧，就沿 parent 链
        /// 从当前顶点回溯到那个灰色顶点，反转后补上首顶点得到环。无向图采用
        /// 迭代 DFS + 父节点跳过；由于图不接受并行边，跳过父节点不会漏掉环。
        /// </remarks>
        static Collections::List<SizeType> FindCycle(const Graph& graph)
        {
            if (graph.IsDirected())
            {
                return FindDirectedCycle(graph);
            }
            return FindUndirectedCycle(graph);
        }

    private:
        /// <summary>递归 DFS 的访问内核：标记、记录前序、逐条出边下探。</summary>
        /// <param name="graph">待遍历的图。</param>
        /// <param name="vertex">当前顶点。</param>
        /// <param name="visited">长度 VertexCount() 的访问标记，调用方负责初始化。</param>
        /// <param name="order">前序结果收集器。</param>
        /// <remarks>递归深度最坏为 V；这是 DepthFirst 与迭代版唯一的行为差异来源。</remarks>
        static void DepthFirstVisit(const Graph& graph, SizeType vertex,
                                    std::vector<char>& visited, Collections::List<SizeType>& order)
        {
            visited[vertex] = 1;
            order.PushBack(vertex);
            for (const Edge& edge : graph.Neighbors(vertex))
            {
                if (visited[edge.To] == 0)
                {
                    DepthFirstVisit(graph, edge.To, visited, order);
                }
            }
        }

        /// <summary>有向图的三色迭代环检测，返回首个找到的环。</summary>
        /// <param name="graph">有向图。</param>
        /// <returns>首尾相同的顶点序列；无环为空表。</returns>
        /// <remarks>
        /// 颜色含义：0 白（未访问）、1 灰（在当前 DFS 路径上）、2 黑（已完成）。
        /// 每个顶点记录父节点与"下一条待检查出边的下标"，用显式栈模拟递归，
        /// 因此 10 万顶点的链也不会爆栈。复杂度 O(V + E)。
        /// </remarks>
        static Collections::List<SizeType> FindDirectedCycle(const Graph& graph)
        {
            const SizeType count = graph.VertexCount();
            std::vector<char> color(count, 0);
            std::vector<SizeType> parent(count, kNoVertex);
            std::vector<SizeType> nextEdge(count, 0);
            std::vector<SizeType> stack;

            for (SizeType start = 0; start < count; ++start)
            {
                if (color[start] != 0)
                {
                    continue;
                }

                color[start] = 1;
                parent[start] = kNoVertex;
                stack.push_back(start);

                while (!stack.empty())
                {
                    const SizeType vertex = stack.back();
                    const Collections::List<Edge>& neighbors = graph.Neighbors(vertex);

                    bool descended = false;
                    while (nextEdge[vertex] < neighbors.Count())
                    {
                        const SizeType target = neighbors[nextEdge[vertex]].To;
                        ++nextEdge[vertex];

                        if (color[target] == 0)
                        {
                            color[target] = 1;
                            parent[target] = vertex;
                            stack.push_back(target);
                            descended = true;
                            break;
                        }

                        if (color[target] == 1)
                        {
                            return BuildPathCycle(parent, vertex, target);
                        }
                    }

                    if (!descended)
                    {
                        color[vertex] = 2;
                        stack.pop_back();
                    }
                }
            }
            return Collections::List<SizeType>();
        }

        /// <summary>无向图的父节点法迭代环检测。</summary>
        /// <param name="graph">无向图（有向图调用会按弧的方向漏判，故仅由 FindCycle 分派）。</param>
        /// <returns>首尾相同的顶点序列；无环为空表。</returns>
        /// <remarks>
        /// 关键点是跳过"回到父节点"的那条边：无向边在内部存了两条方向相反的弧，
        /// 不跳过会把每条边都误判成环。自环的邻居等于自身，永远不等于父节点，
        /// 因此会被正确识别。复杂度 O(V + E)。
        /// </remarks>
        static Collections::List<SizeType> FindUndirectedCycle(const Graph& graph)
        {
            const SizeType count = graph.VertexCount();
            std::vector<char> visited(count, 0);
            std::vector<SizeType> parent(count, kNoVertex);
            std::vector<SizeType> nextEdge(count, 0);
            std::vector<SizeType> stack;

            for (SizeType start = 0; start < count; ++start)
            {
                if (visited[start] != 0)
                {
                    continue;
                }

                visited[start] = 1;
                parent[start] = kNoVertex;
                stack.push_back(start);

                while (!stack.empty())
                {
                    const SizeType vertex = stack.back();
                    const Collections::List<Edge>& neighbors = graph.Neighbors(vertex);

                    bool descended = false;
                    while (nextEdge[vertex] < neighbors.Count())
                    {
                        const SizeType target = neighbors[nextEdge[vertex]].To;
                        ++nextEdge[vertex];

                        if (visited[target] == 0)
                        {
                            visited[target] = 1;
                            parent[target] = vertex;
                            stack.push_back(target);
                            descended = true;
                            break;
                        }

                        if (target != parent[vertex])
                        {
                            return BuildPathCycle(parent, vertex, target);
                        }
                    }

                    if (!descended)
                    {
                        stack.pop_back();
                    }
                }
            }
            return Collections::List<SizeType>();
        }

        /// <summary>沿 parent 链把"当前顶点 -&gt; 祖先"的路径整理成首尾相同的环。</summary>
        /// <param name="parent">父节点表；祖先的父节点为 kNoVertex。</param>
        /// <param name="current">当前顶点（路径的尾端）。</param>
        /// <param name="ancestor">当前顶点某条出边指向的祖先（路径的头端）。</param>
        /// <returns>形如 ancestor, ..., current, ancestor 的序列。</returns>
        /// <remarks>
        /// 先从 current 沿 parent 上溯到 ancestor 得到逆序路径，反转后补上
        /// ancestor 构成闭合序列。上溯带 kNoVertex 保护，即使 parent 表被外部
        /// 破坏也不会越界；正常情况下一定会先命中 ancestor。
        /// </remarks>
        static Collections::List<SizeType> BuildPathCycle(const std::vector<SizeType>& parent,
                                                          SizeType current, SizeType ancestor)
        {
            Collections::List<SizeType> cycle;
            Collections::List<SizeType> middle;
            SizeType cursor = current;
            while (cursor != ancestor && cursor != kNoVertex)
            {
                middle.PushBack(cursor);
                cursor = parent[cursor];
            }
            if (cursor == kNoVertex)
            {
                // parent 链断裂：宁可报告"无环"也不返回一个不成立的序列。
                return cycle;
            }

            // middle 是 current -> ... 的逆序；反转后得到 ancestor 的子节点 -> current。
            middle.Reverse();
            cycle.PushBack(ancestor);
            cycle.AddRange(middle);
            cycle.PushBack(ancestor);
            return cycle;
        }
    };

    // ========================================================================
    //  最短路径
    // ========================================================================

    /// <summary>单源最短路径的结果：距离表、前驱表与源点。</summary>
    /// <remarks>
    /// 由 <c>ShortestPath</c> 的算法填充，也可以由调用方预先持有并重复使用
    /// （填充时通过 Assign 复用缓冲区）。所有下标都是顶点编号，未做偏移，
    /// 因此 <c>Distances[v]</c> 就是"源点到 v 的最短距离"。
    /// </remarks>
    struct ShortestPathResult
    {
        /// <summary>源点到每个顶点的距离；不可达为 +infinity。</summary>
        Collections::List<double> Distances;

        /// <summary>最短路径树上每个顶点的前驱；源点的前驱是自身，不可达或未确定为 kNoVertex。</summary>
        Collections::List<SizeType> Previous;

        /// <summary>本次计算的源点编号。</summary>
        SizeType Source = 0;

        /// <summary>判断源点能否到达 target。</summary>
        /// <param name="target">目标顶点编号。</param>
        /// <returns>target 在范围内且距离有限时返回 true；越界、不可达或结果尚未计算都返回 false。</returns>
        /// <remarks>O(1)。用 std::isfinite 而不是与哨兵值比较，能同时挡住 +infinity 与 NaN。</remarks>
        [[nodiscard]] bool IsReachable(SizeType target) const noexcept
        {
            if (target >= Distances.Count())
            {
                return false;
            }
            return std::isfinite(Distances[target]);
        }

        /// <summary>重建源点到 target 的完整顶点序列。</summary>
        /// <param name="target">目标顶点编号。</param>
        /// <returns>从 Source 开始、以 target 结尾的顶点序列；不可达或越界时返回空表。</returns>
        /// <remarks>
        /// O(路径长度)：沿 Previous 从 target 反向走到源点，再整体反转。循环带上
        /// "步数不超过顶点数"的保护，即使 Previous 表被外部改写成长链也不会死循环。
        /// 源点到自身返回只含一个元素的表，而不是空表——空表专门表示"不可达"。
        /// </remarks>
        [[nodiscard]] Collections::List<SizeType> PathTo(SizeType target) const
        {
            Collections::List<SizeType> path;
            if (!IsReachable(target))
            {
                return path;
            }

            const SizeType limit = Distances.Count();
            SizeType cursor = target;
            for (SizeType step = 0; step <= limit; ++step)
            {
                path.PushBack(cursor);
                if (cursor == Source)
                {
                    path.Reverse();
                    return path;
                }
                if (cursor >= Previous.Count())
                {
                    break;
                }
                const SizeType next = Previous[cursor];
                if (next == kNoVertex)
                {
                    break;
                }
                cursor = next;
            }

            // 前驱链异常（断裂或成环）：返回空表，避免把不完整的路径当成答案。
            path.Clear();
            return path;
        }

        /// <summary>取源点到 target 的距离。</summary>
        /// <param name="target">目标顶点编号。</param>
        /// <returns>可达时返回距离；不可达或越界返回 +infinity。</returns>
        /// <remarks>O(1)。与 <c>PathTo</c> 一致，不可达一律以无穷大表示，方便直接参与 min 运算。</remarks>
        [[nodiscard]] double DistanceTo(SizeType target) const
        {
            if (target >= Distances.Count())
            {
                return std::numeric_limits<double>::infinity();
            }
            return Distances[target];
        }
    };

    /// <summary>最短路径算法集合：Dijkstra、Bellman-Ford、Floyd-Warshall、A*。</summary>
    /// <remarks>
    /// 四个算法覆盖不同的前置条件：Dijkstra / Floyd-Warshall 要求非负权，
    /// Bellman-Ford 允许负权并能报负环，A* 额外需要可采纳的启发式函数。
    /// 选错算法不会得到"稍有偏差"的结果，而是直接失败（返回 false 并写 error），
    /// 因此调用方应当先判断图的权重符号再选入口。
    /// </remarks>
    class ShortestPath final
    {
    public:
        /// <summary>Dijkstra 单源最短路（二叉堆 + 懒删除）。</summary>
        /// <param name="graph">待计算的图；要求所有边权非负，否则直接失败。</param>
        /// <param name="source">源点编号，越界时返回 false。</param>
        /// <param name="out">结果输出；失败时内容未定义，调用方不应读取。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true；负权或源点越界返回 false。</returns>
        /// <remarks>
        /// 时间复杂度 O((V + E) log V)，空间 O(V)。负权检查是显式的前置条件，
        /// 不是"尽力而为"：Dijkstra 在负权图上会给出错误答案，因此宁可拒绝执行。
        ///
        /// 堆里保存 (距离, 顶点) 对，弹出时若距离大于当前最优值就丢弃（懒删除），
        /// 避免为"减小键"维护额外的索引堆。同一顶点可能被压入多次，但每次压入
        /// 都对应一次真实的距离改进，总量受 E 约束。
        /// </remarks>
        static bool Dijkstra(const Graph& graph, SizeType source, ShortestPathResult& out, String& error)
        {
            error = String();
            const SizeType count = graph.VertexCount();
            if (source >= count)
            {
                error = String("Dijkstra: source vertex out of range");
                return false;
            }
            if (graph.HasNegativeWeight())
            {
                error = String("Dijkstra: negative edge weight detected, use BellmanFord instead");
                return false;
            }

            const double infinity = std::numeric_limits<double>::infinity();
            out.Distances.Assign(count, infinity);
            out.Previous.Assign(count, kNoVertex);
            out.Source = source;
            out.Distances[source] = 0.0;
            out.Previous[source] = source;

            ASL::Algorithms::Implementation::RunDijkstra(source, 0.0,
                [&](SizeType vertex) -> const Collections::List<Edge>&
                {
                    return graph.Neighbors(vertex);
                },
                out.Distances,
                [&](SizeType vertex, SizeType previous)
                {
                    out.Previous[vertex] = previous;
                });
            return true;
        }

        /// <summary>Bellman-Ford 单源最短路，支持负权并检测负环。</summary>
        /// <param name="graph">待计算的图；允许负权边，无向图的负权边必然被视为负环。</param>
        /// <param name="source">源点编号，越界时返回 false。</param>
        /// <param name="out">结果输出；检测到负环时内容未定义。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true；源点越界或存在从源点可达的负环时返回 false。</returns>
        /// <remarks>
        /// 时间复杂度 O(V * E)，空间 O(V)。对全部边做 V-1 轮松弛，第 V 轮若仍能
        /// 松弛说明存在负环。提前退出条件（某一轮没有任何更新）让常见输入的实际
        /// 轮数远小于 V。
        ///
        /// 不可达顶点保持 +infinity，且不参与松弛（infinity + w 仍是 infinity，
        /// 但显式跳过可以避免 -infinity 之类的病态输入干扰判断）。
        /// 负环只报告"存在"，不给出环上的顶点；需要定位环时可在失败后用
        /// <c>GraphTraversal::FindCycle</c> 检查子图。
        /// </remarks>
        static bool BellmanFord(const Graph& graph, SizeType source, ShortestPathResult& out, String& error)
        {
            error = String();
            const SizeType count = graph.VertexCount();
            if (source >= count)
            {
                error = String("BellmanFord: source vertex out of range");
                return false;
            }

            const double infinity = std::numeric_limits<double>::infinity();
            out.Distances.Assign(count, infinity);
            out.Previous.Assign(count, kNoVertex);
            out.Source = source;
            out.Distances[source] = 0.0;
            out.Previous[source] = source;

            for (SizeType round = 1; round < count; ++round)
            {
                bool changed = false;
                for (SizeType vertex = 0; vertex < count; ++vertex)
                {
                    if (!std::isfinite(out.Distances[vertex]))
                    {
                        continue;
                    }
                    for (const Edge& edge : graph.Neighbors(vertex))
                    {
                        const double candidate = out.Distances[vertex] + edge.Weight;
                        if (candidate < out.Distances[edge.To])
                        {
                            out.Distances[edge.To] = candidate;
                            out.Previous[edge.To] = vertex;
                            changed = true;
                        }
                    }
                }
                if (!changed)
                {
                    break;
                }
            }

            for (SizeType vertex = 0; vertex < count; ++vertex)
            {
                if (!std::isfinite(out.Distances[vertex]))
                {
                    continue;
                }
                for (const Edge& edge : graph.Neighbors(vertex))
                {
                    if (out.Distances[vertex] + edge.Weight < out.Distances[edge.To])
                    {
                        error = String("BellmanFord: negative weight cycle reachable from source");
                        return false;
                    }
                }
            }
            return true;
        }

        /// <summary>Floyd-Warshall 全源最短路径。</summary>
        /// <param name="graph">待计算的图；允许负权，但存在负环时矩阵中的值不再有"最短"含义。</param>
        /// <returns>V 行 V 列的距离矩阵，matrix[i][j] 为 i 到 j 的最短距离；不可达为 +infinity，对角线恒为 0。</returns>
        /// <remarks>
        /// 时间复杂度 O(V^3)，空间 O(V^2)。三重循环把 k 放在最外层，这是该算法
        /// 成立的前提；把 i 或 j 放外层会得到错误的中间状态。
        ///
        /// 不检测负环：负环会让 matrix[i][i] 变成负数，调用方可以扫描对角线
        /// 自行判断。空图返回空表；单顶点图返回 1x1 的零矩阵。
        /// 该接口没有失败路径，因此不提供 error 参数。
        /// </remarks>
        static Collections::List<Collections::List<double>> FloydWarshall(const Graph& graph)
        {
            const SizeType count = graph.VertexCount();
            const double infinity = std::numeric_limits<double>::infinity();

            Collections::List<Collections::List<double>> matrix;
            matrix.Reserve(count);
            for (SizeType row = 0; row < count; ++row)
            {
                Collections::List<double> line;
                line.Assign(count, infinity);
                line[row] = 0.0;
                matrix.PushBack(std::move(line));
            }

            for (SizeType from = 0; from < count; ++from)
            {
                for (const Edge& edge : graph.Neighbors(from))
                {
                    if (edge.Weight < matrix[from][edge.To])
                    {
                        matrix[from][edge.To] = edge.Weight;
                    }
                }
            }

            for (SizeType middle = 0; middle < count; ++middle)
            {
                for (SizeType from = 0; from < count; ++from)
                {
                    if (!std::isfinite(matrix[from][middle]))
                    {
                        continue;
                    }
                    const double head = matrix[from][middle];
                    for (SizeType to = 0; to < count; ++to)
                    {
                        const double tail = matrix[middle][to];
                        if (!std::isfinite(tail))
                        {
                            continue;
                        }
                        const double candidate = head + tail;
                        if (candidate < matrix[from][to])
                        {
                            matrix[from][to] = candidate;
                        }
                    }
                }
            }
            return matrix;
        }

        /// <summary>A* 单源单目标最短路径；启发式函数由调用方提供。</summary>
        /// <param name="graph">待计算的图；要求非负权，否则返回 false（A* 的正确性依赖非负权）。</param>
        /// <param name="source">源点编号。</param>
        /// <param name="target">目标顶点编号。</param>
        /// <param name="heuristic">启发式估计：给定 (from, to) 返回 from 到 to 的距离下界；必须可采纳且一致，否则结果可能不是最优。</param>
        /// <param name="path">输出参数：成功时是从 source 到 target 的完整顶点序列；失败时被清空。</param>
        /// <param name="cost">输出参数：成功时是路径总权重；失败时为 +infinity。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>找到路径返回 true；参数越界、存在负权、启发式为空或目标不可达时返回 false。</returns>
        /// <remarks>
        /// 时间复杂度取决于启发式质量：h 恒为 0 时退化为 Dijkstra，O(E log V)；
        /// h 越接近真实距离，扩展的顶点越少。空间 O(V)。
        ///
        /// 可采纳性（h(n) 不超过 n 到目标的真实距离）与一致性
        /// （h(n) 不超过 w(n, n') + h(n')）由调用方保证——本函数无法在事先
        /// 验证，只能在注释里声明契约。违反一致性时与 Dijkstra 共用"弹出即定稿"
        /// 的剪枝会错过更优路径，因此不要把随意的估计函数传进来。
        ///
        /// 目标不可达与"算法失败"用同一返回值区分不了，但 error 文本会说明，
        /// 且 cost 恒为 +infinity，调用方应先看返回值再看 error。
        /// </remarks>
        static bool AStar(const Graph& graph, SizeType source, SizeType target,
                          Delegate<double(SizeType, SizeType)> heuristic,
                          Collections::List<SizeType>& path, double& cost, String& error)
        {
            const double infinity = std::numeric_limits<double>::infinity();
            path.Clear();
            cost = infinity;
            error = String();

            const SizeType count = graph.VertexCount();
            if (source >= count || target >= count)
            {
                error = String("AStar: source or target vertex out of range");
                return false;
            }
            if (!heuristic)
            {
                error = String("AStar: heuristic delegate is empty");
                return false;
            }
            if (graph.HasNegativeWeight())
            {
                error = String("AStar: negative edge weight detected");
                return false;
            }

            if (source == target)
            {
                path.PushBack(source);
                cost = 0.0;
                return true;
            }

            std::vector<double> best(count, infinity);
            std::vector<SizeType> previous(count, kNoVertex);
            std::vector<char> settled(count, 0);
            best[source] = 0.0;
            previous[source] = source;

            using Entry = std::pair<double, SizeType>;
            std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
            pending.push(Entry(heuristic(source, target), source));

            while (!pending.empty())
            {
                const SizeType vertex = pending.top().second;
                pending.pop();

                if (settled[vertex] != 0)
                {
                    continue;
                }
                settled[vertex] = 1;

                if (vertex == target)
                {
                    break;
                }

                for (const Edge& edge : graph.Neighbors(vertex))
                {
                    if (settled[edge.To] != 0)
                    {
                        continue;
                    }
                    const double candidate = best[vertex] + edge.Weight;
                    if (candidate < best[edge.To])
                    {
                        best[edge.To] = candidate;
                        previous[edge.To] = vertex;
                        pending.push(Entry(candidate + heuristic(edge.To, target), edge.To));
                    }
                }
            }

            if (!std::isfinite(best[target]))
            {
                error = String("AStar: target is not reachable from source");
                return false;
            }

            SizeType cursor = target;
            for (SizeType step = 0; step <= count; ++step)
            {
                path.PushBack(cursor);
                if (cursor == source)
                {
                    path.Reverse();
                    cost = best[target];
                    return true;
                }
                const SizeType next = previous[cursor];
                if (next == kNoVertex)
                {
                    break;
                }
                cursor = next;
            }

            path.Clear();
            error = String("AStar: predecessor chain is broken");
            return false;
        }
    };

    // ========================================================================
    //  生成树、拓扑排序、强连通分量、二分图
    // ========================================================================

    /// <summary>整体结构算法：最小生成树、拓扑排序、强连通分量、二分图判定。</summary>
    /// <remarks>
    /// 这些算法回答的是"图的整体形状"问题，输出通常是一组边、一个顶点顺序
    /// 或一个分组，而不是单点数值。除 <c>StronglyConnectedComponents</c> 与
    /// <c>IsBipartite</c> 外都采用 bool 加 <c>String&amp; error</c> 的失败语义。
    /// </remarks>
    class GraphStructure final
    {
    public:
        /// <summary>Kruskal 最小生成树（并查集 + 按权排序），适用于无向图。</summary>
        /// <param name="graph">无向图；有向图直接返回 false。</param>
        /// <param name="edges">输出参数：生成树的边，按权重升序排列。</param>
        /// <param name="totalWeight">输出参数：生成树总权重；失败时为 0。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true；输入是有向图时返回 false。</returns>
        /// <remarks>
        /// 时间复杂度 O(E log E)（边排序主导），并查集部分为 O(E * α(V))。
        /// 空间 O(V + E)。必须复用 <c>UnionFind</c> 而不是自建标记数组：
        /// 按大小合并 + 路径压缩保证摊还近常数，且与库内其他调用点行为一致。
        ///
        /// 每条无向边只取一次（约定 from &lt; to），因此不会把同一条边算两遍。
        /// 图不连通时不报错，而是返回最小生成森林：边数为 V - 分量数，
        /// 调用方可以比较 <c>edges.Count()</c> 与 <c>VertexCount() - 1</c> 判断连通性。
        /// </remarks>
        static bool MinimumSpanningTreeKruskal(const Graph& graph,
                                               Collections::List<Edge>& edges, double& totalWeight, String& error)
        {
            edges.Clear();
            totalWeight = 0.0;
            error = String();

            if (graph.IsDirected())
            {
                error = String("MinimumSpanningTreeKruskal: requires an undirected graph");
                return false;
            }

            const SizeType count = graph.VertexCount();
            if (count == 0)
            {
                return true;
            }

            struct Candidate
            {
                SizeType From;
                SizeType To;
                double Weight;
            };

            std::vector<Candidate> candidates;
            for (SizeType vertex = 0; vertex < count; ++vertex)
            {
                for (const Edge& edge : graph.Neighbors(vertex))
                {
                    if (vertex < edge.To)
                    {
                        Candidate candidate;
                        candidate.From = vertex;
                        candidate.To = edge.To;
                        candidate.Weight = edge.Weight;
                        candidates.push_back(candidate);
                    }
                }
            }

            Implementation::RunKruskal(count, candidates,
                [&](const Candidate& candidate)
                {
                    edges.PushBack(Edge{candidate.To, candidate.Weight});
                    totalWeight += candidate.Weight;
                });
            return true;
        }

        /// <summary>Prim 最小生成树（优先队列 + 已选标记），适用于无向图。</summary>
        /// <param name="graph">无向图；有向图直接返回 false。</param>
        /// <param name="start">起始顶点；越界时返回 false。</param>
        /// <param name="edges">输出参数：生成树的边，顺序等于"顶点被并入树"的顺序。</param>
        /// <param name="totalWeight">输出参数：生成树总权重；失败时为 0。</param>
        /// <param name="error">失败原因；成功时被清空。</param>
        /// <returns>成功返回 true；有向图或起点越界返回 false。</returns>
        /// <remarks>
        /// 时间复杂度 O(E log V)，空间 O(V + E)。与 Kruskal 的结果权重相同
        /// （最小生成树总权重唯一），但边集可能不同——权重相等时两者选择不同。
        ///
        /// 图不连通时只覆盖 start 所在的分量，返回该分量的生成树；需要覆盖全图
        /// 时应自行对每个未访问分量再调用一次。
        /// </remarks>
        static bool MinimumSpanningTreePrim(const Graph& graph, SizeType start,
                                            Collections::List<Edge>& edges, double& totalWeight, String& error)
        {
            edges.Clear();
            totalWeight = 0.0;
            error = String();

            if (graph.IsDirected())
            {
                error = String("MinimumSpanningTreePrim: requires an undirected graph");
                return false;
            }

            const SizeType count = graph.VertexCount();
            if (start >= count)
            {
                error = String("MinimumSpanningTreePrim: start vertex out of range");
                return false;
            }
            if (count == 1)
            {
                return true;
            }

            using Entry = std::tuple<double, SizeType, SizeType>;  // 权重, 顶点, 父顶点
            std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> pending;
            std::vector<char> inTree(count, 0);

            pending.push(Entry(0.0, start, kNoVertex));
            while (!pending.empty() && edges.Count() + 1 < count)
            {
                const double weight = std::get<0>(pending.top());
                const SizeType vertex = std::get<1>(pending.top());
                const SizeType parent = std::get<2>(pending.top());
                pending.pop();

                if (inTree[vertex] != 0)
                {
                    continue;
                }
                inTree[vertex] = 1;

                if (parent != kNoVertex)
                {
                    Edge chosen;
                    chosen.To = vertex;
                    chosen.Weight = weight;
                    edges.PushBack(chosen);
                    totalWeight += weight;
                }

                for (const Edge& edge : graph.Neighbors(vertex))
                {
                    if (inTree[edge.To] == 0)
                    {
                        pending.push(Entry(edge.Weight, edge.To, vertex));
                    }
                }
            }
            return true;
        }

        /// <summary>Kahn 拓扑排序：按入度归零的顺序输出顶点。</summary>
        /// <param name="graph">有向图；无向图返回 false（无向边无法定义先后）。</param>
        /// <param name="out">输出参数：长度为 VertexCount() 的拓扑序；失败时被清空。</param>
        /// <param name="error">失败原因；有环时包含仍剩余的顶点数，成功时被清空。</param>
        /// <returns>得到完整拓扑序返回 true；有向环或无向图返回 false。</returns>
        /// <remarks>
        /// 时间复杂度 O(V + E)，空间 O(V)。入度表通过对每条弧递增终点计数得到，
        /// 不假设图已按某种顺序加边。Kahn 而不是 DFS 后序，是因为它天然给出
        /// "剩余顶点数"这一诊断信息，对定位有环输入更有用。
        ///
        /// 输出不唯一：同时入度为 0 的顶点按编号升序入队，因此同一张图的结果
        /// 是确定的，便于测试与复现。
        /// </remarks>
        static bool TopologicalSort(const Graph& graph, Collections::List<SizeType>& out, String& error)
        {
            out.Clear();
            error = String();

            if (!graph.IsDirected())
            {
                error = String("TopologicalSort: requires a directed graph");
                return false;
            }

            const SizeType count = graph.VertexCount();
            out.Reserve(count);
            const SizeType processed = Implementation::RunKahn(count,
                [&](SizeType vertex) -> const auto& { return graph.Neighbors(vertex); },
                [&](SizeType vertex) { out.PushBack(vertex); });

            if (processed != count)
            {
                const SizeType remaining = count - processed;
                const std::string message =
                    "TopologicalSort: graph contains a directed cycle; remaining vertices: " +
                    std::to_string(remaining);
                error = String(message.c_str());
                out.Clear();
                return false;
            }
            return true;
        }

        /// <summary>Tarjan 强连通分量（迭代实现，避免深图递归爆栈）。</summary>
        /// <param name="graph">有向图；传入无向图时每个双向弧对会被视为一个长度 2 的强连通分量。</param>
        /// <returns>每个分量一个顶点列表；分量顺序是 Tarjan 的完成顺序（近似逆拓扑序）。</returns>
        /// <remarks>
        /// 时间复杂度 O(V + E)，空间 O(V)。使用显式帧栈保存"当前顶点 + 下一条
        /// 待检查出边的下标"，并为每个顶点维护 dfn（发现序号）与 low（可回溯到
        /// 的最小 dfn）。当 low == dfn 时弹栈直到当前顶点，得到该分量。
        ///
        /// 之所以不用 Kosaraju：后者需要正反两遍 DFS 和一张转置图，常数与内存
        /// 都更大；Tarjan 一遍即可，且迭代写法同样只用一个栈。
        /// 该接口没有失败路径，因此不提供 error 参数。
        /// </remarks>
        static Collections::List<Collections::List<SizeType>> StronglyConnectedComponents(const Graph& graph)
        {
            const SizeType count = graph.VertexCount();
            Collections::List<Collections::List<SizeType>> components;
            if (count == 0)
            {
                return components;
            }

            std::vector<SizeType> dfn(count, kNoVertex);
            std::vector<SizeType> low(count, 0);
            std::vector<char> onStack(count, 0);
            std::vector<SizeType> nextEdge(count, 0);
            std::vector<SizeType> tarjanStack;
            std::vector<SizeType> frames;
            SizeType sequence = 0;

            for (SizeType start = 0; start < count; ++start)
            {
                if (dfn[start] != kNoVertex)
                {
                    continue;
                }

                dfn[start] = sequence;
                low[start] = sequence;
                ++sequence;
                tarjanStack.push_back(start);
                onStack[start] = 1;
                frames.push_back(start);

                while (!frames.empty())
                {
                    const SizeType vertex = frames.back();
                    const Collections::List<Edge>& neighbors = graph.Neighbors(vertex);

                    if (nextEdge[vertex] < neighbors.Count())
                    {
                        const SizeType target = neighbors[nextEdge[vertex]].To;
                        ++nextEdge[vertex];

                        if (dfn[target] == kNoVertex)
                        {
                            dfn[target] = sequence;
                            low[target] = sequence;
                            ++sequence;
                            tarjanStack.push_back(target);
                            onStack[target] = 1;
                            frames.push_back(target);
                        }
                        else if (onStack[target] != 0)
                        {
                            if (dfn[target] < low[vertex])
                            {
                                low[vertex] = dfn[target];
                            }
                        }
                        continue;
                    }

                    // vertex 的所有出边处理完毕：若它是分量根，弹出整个分量。
                    if (low[vertex] == dfn[vertex])
                    {
                        Collections::List<SizeType> component;
                        while (!tarjanStack.empty())
                        {
                            const SizeType member = tarjanStack.back();
                            tarjanStack.pop_back();
                            onStack[member] = 0;
                            component.PushBack(member);
                            if (member == vertex)
                            {
                                break;
                            }
                        }
                        components.PushBack(std::move(component));
                    }

                    frames.pop_back();
                    if (!frames.empty())
                    {
                        const SizeType parent = frames.back();
                        if (low[vertex] < low[parent])
                        {
                            low[parent] = low[vertex];
                        }
                    }
                }
            }
            return components;
        }

        /// <summary>判断图是否二分图，并输出一种二分着色。</summary>
        /// <param name="graph">待判定的图；有向边按无向处理（忽略方向）。</param>
        /// <param name="colors">输出参数：长度 VertexCount() 的着色表，0/1 表示两侧，-1 表示该分量尚未着色。</param>
        /// <returns>可以二着色返回 true；存在奇环返回 false。</returns>
        /// <remarks>
        /// 时间复杂度 O(V + E)，空间 O(V)。用 BFS 逐分量染色：起点的分量内
        /// 两两相邻的顶点必须异色，冲突即奇环。逐分量循环是必要的——不连通图
        /// 可能需要为每个分量独立选择起点颜色，否则孤立顶点会被误报为未着色。
        ///
        /// 冲突时返回 false，但 colors 保留冲突发生前的部分着色，便于调用方
        /// 定位问题；调用方不应把 false 时的 colors 当作有效划分。
        /// 该接口没有失败路径，因此不提供 error 参数。
        /// </remarks>
        static bool IsBipartite(const Graph& graph, Collections::List<Int32>& colors)
        {
            const SizeType count = graph.VertexCount();
            colors.Assign(count, static_cast<Int32>(-1));
            if (count == 0)
            {
                return true;
            }

            // 有向图的入边不会出现在 Neighbors 里；先按无向口径合并成对称邻接表。
            std::vector<std::vector<SizeType>> undirected(count);
            for (SizeType vertex = 0; vertex < count; ++vertex)
            {
                for (const Edge& edge : graph.Neighbors(vertex))
                {
                    undirected[vertex].push_back(edge.To);
                    if (edge.To != vertex)
                    {
                        undirected[edge.To].push_back(vertex);
                    }
                }
            }

            std::queue<SizeType> pending;
            for (SizeType start = 0; start < count; ++start)
            {
                if (colors[start] != -1)
                {
                    continue;
                }

                colors[start] = 0;
                pending.push(start);
                while (!pending.empty())
                {
                    const SizeType vertex = pending.front();
                    pending.pop();

                    for (const SizeType neighbor : undirected[vertex])
                    {
                        if (colors[neighbor] == -1)
                        {
                            colors[neighbor] = colors[vertex] == 0 ? 1 : 0;
                            pending.push(neighbor);
                        }
                        else if (colors[neighbor] == colors[vertex])
                        {
                            return false;
                        }
                    }
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  最大流
    // ========================================================================

    /// <summary>最大流：Edmonds-Karp（BFS 找增广路的 Ford-Fulkerson 实现）。</summary>
    /// <remarks>
    /// 输入复用 <c>Graph</c> 的边权作为容量，不为流单独引入一种图类型：
    /// 容量与权重在"带容量的网络"里语义一致，复用同一套邻接表可以省掉一次
    /// 结构转换，也让建图代码只有一份。
    /// </remarks>
    class MaxFlow final
    {
    public:
        /// <summary>计算从 source 到 sink 的最大流，并输出每条边的实际流量。</summary>
        /// <param name="graph">容量网络；边权即容量，非正值按 0（不可用）处理。</param>
        /// <param name="source">源点编号。</param>
        /// <param name="sink">汇点编号。</param>
        /// <param name="flow">输出参数：第 i 项对应第 i 条加入的边（按 AddEdge / AddUndirectedEdge 的调用顺序）上的流量。</param>
        /// <returns>最大流值；参数越界、source == sink 或图为空时返回 0.0。</returns>
        /// <remarks>
        /// 时间复杂度 O(V * E^2)：每轮 BFS 是 O(E)，增广轮数受 O(V * E) 约束。
        /// 空间 O(V^2)（残量矩阵），因此更适合稠密小图；上万个顶点时矩阵会
        /// 占用数百 MB，这类规模应改用 Dinic + 稀疏邻接表。
        ///
        /// 用矩阵而不是邻接表存残量，是为了让"反向弧"天然可寻址：
        /// residual[v][u] 就是 u-&gt;v 的反向残余容量，不需要为每条边配反向边对象。
        /// 代价是 O(V^2) 空间，以及 BFS 每步要扫描一整行。
        ///
        /// 无向图的每条边按"两个方向各有 capacity 的容量"处理，这与把无向边
        /// 视为两条反向有向边一致；此时 flow[i] 是该边在记录方向上的净流量，
        /// 可能为负。
        /// </remarks>
        static double EdmondsKarp(const Graph& graph, SizeType source, SizeType sink,
                                  Collections::List<double>& flow)
        {
            flow.Clear();
            const SizeType count = graph.VertexCount();
            if (count == 0 || source >= count || sink >= count || source == sink)
            {
                return 0.0;
            }

            std::vector<std::vector<double>> residual(count, std::vector<double>(count, 0.0));
            std::vector<std::vector<double>> initial(count, std::vector<double>(count, 0.0));

            for (const Graph::EdgeRecord& record : graph.edgeRecords)
            {
                if (record.From == record.To || record.Weight <= 0.0)
                {
                    continue;
                }
                initial[record.From][record.To] += record.Weight;
                residual[record.From][record.To] += record.Weight;
                if (!graph.IsDirected())
                {
                    initial[record.To][record.From] += record.Weight;
                    residual[record.To][record.From] += record.Weight;
                }
            }

            constexpr double epsilon = 1e-12;
            double total = 0.0;
            std::vector<SizeType> parent(count, kNoVertex);

            while (true)
            {
                std::fill(parent.begin(), parent.end(), kNoVertex);
                std::queue<SizeType> pending;
                parent[source] = source;
                pending.push(source);

                while (!pending.empty() && parent[sink] == kNoVertex)
                {
                    const SizeType vertex = pending.front();
                    pending.pop();
                    for (SizeType next = 0; next < count; ++next)
                    {
                        if (parent[next] == kNoVertex && residual[vertex][next] > epsilon)
                        {
                            parent[next] = vertex;
                            pending.push(next);
                        }
                    }
                }

                if (parent[sink] == kNoVertex)
                {
                    break;
                }

                double bottleneck = std::numeric_limits<double>::infinity();
                for (SizeType vertex = sink; vertex != source; vertex = parent[vertex])
                {
                    const double capacity = residual[parent[vertex]][vertex];
                    if (capacity < bottleneck)
                    {
                        bottleneck = capacity;
                    }
                }

                for (SizeType vertex = sink; vertex != source; vertex = parent[vertex])
                {
                    residual[parent[vertex]][vertex] -= bottleneck;
                    residual[vertex][parent[vertex]] += bottleneck;
                }
                total += bottleneck;
            }

            flow.Reserve(graph.edgeRecords.Count());
            for (const Graph::EdgeRecord& record : graph.edgeRecords)
            {
                const double used = initial[record.From][record.To] - residual[record.From][record.To];
                flow.PushBack(used);
            }
            return total;
        }
    };
}
