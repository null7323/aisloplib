#pragma once

// ============================================================================
//  ASL/Algorithms/DominatorTree.h
//  有向图的支配关系：支配树、支配边界、支配子图
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  「从入口出发，是不是每条路径都必经 v」这个问题在编译器里叫支配（dominance），
//  它是 SSA 构造（φ 函数放在哪里）的地基，也是死代码消除、循环识别、
//  控制依赖分析（程序切片）的前置条件。现有图设施覆盖了最短路、连通分量、
//  最小生成树、拓扑排序、最大流，**没有**任何支配相关的入口 —— 逐关键字确认
//  `DominatorTree` / `ImmediateDominator` / `DominanceFrontier` 在全部
//  800 + 头里 MISSING。
//
//  为什么不能「多跑几遍可达性」凑合
//  --------------------------------------------------------------------------
//  暴力做法是：对每个 v，从入口跑一遍「删掉 v 的搜索」，到不了就说明 v 支配它。
//  代价 O(V·(V+E))，小图能忍，一旦 V 上千就废了。真正的算法有两条：
//
//    * **迭代数据流**（Cooper–Harvey–Kennedy）：把 idom 当不动点反复求交，
//      实现简单、常数小，实际工程里最常用。
//    * **Lengauer–Tarjan**：靠 DFS 树 + 半支配点（semi）+ 路径压缩，
//      O((V+E)·α(V,E))。理论上更快，但分支多、边界多，写错了极难发现。
//
//  本模块把**两条路线都真正实现出来**，并且让它们互相验证 —— 两个完全不同的
//  算法算出同一棵 idom 树，本身就是一条很强的约束。只实现其中一种的话，
//  「错了」和「对了」在输出上长得一模一样，测试根本判定不了。
//  （曾有一版把 Lengauer–Tarjan 写成「转调迭代法」，那样交叉验证就退化成
//  自己跟自己比，毫无价值。）
//
//  关于「多重边 / 自环 / 不可达点」
//  --------------------------------------------------------------------------
//    * 自环 v→v 不改变任何支配关系（绕一圈仍要经过 v 本身）；
//    * 重边同理，纯属冗余；
//    * 「从入口到不了的点」必须显式处理 —— 它们没有 idom，按约定
//      idom = kUnreachable，而**不是**硬塞一个入口当父亲。
//      后者会让「不可达」沿 idom 链传染，Depth 算出荒谬的值。
//
//  失败语义
//  --------------------------------------------------------------------------
//  全模块不抛异常。入口编号越界、弧表长度不一致返回 false；
//  不可达点用 kUnreachable 显式标记，不参与树结构。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"

namespace ASL::Algorithms
{
    /// <summary>
    /// 有向图的支配树与支配边界。
    /// </summary>
    /// <remarks>
    /// 顶点编号 0..<c>VertexCount()−1</c>，入口（root）必须显式给出。
    /// 本模块只处理**有向**图；无向图上的支配没有公认定义，
    /// 需要时应先给每条无向边补上双向弧再调用。
    ///
    /// 输入一律是「弧表」（等长的 from / to 两条数组）而不是邻接结构，
    /// 这样调用方可以从任意图表示（邻接矩阵、边流、控制流图）直接转换过来。
    /// 所有函数都没有静态可变状态，可以并发调用。
    /// </remarks>
    class DominatorTree final
    {
    public:
        /// <summary>不可达点的 idom 标记。</summary>
        /// <remarks>
        /// 取 <c>SizeType</c> 的最大值。不用 0 是因为 0 是合法顶点编号；
        /// 用最大值的好处是 <c>idom[v] &gt;= VertexCount()</c> 一条判断就能
        /// 同时覆盖「不可达」与「越界」，不必再加一个并行数组。
        /// </remarks>
        static constexpr SizeType kUnreachable = static_cast<SizeType>(-1);

        /// <summary>禁止实例化。</summary>
        DominatorTree() = delete;

        // ------------------------------------------------------------------
        //  构建：两条独立路线
        // ------------------------------------------------------------------

        /// <summary>
        /// 用 Lengauer–Tarjan 算法计算直接支配点。
        /// </summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="from">弧尾数组。</param>
        /// <param name="to">弧头数组，与 <paramref name="from"/> 等长。</param>
        /// <param name="root">入口顶点编号。</param>
        /// <param name="idom">输出：长度 <paramref name="vertexCount"/>；
        ///        入口指向自己，不可达点为 <c>kUnreachable</c>。</param>
        /// <returns>成功返回 true；参数非法返回 false（输出被清空）。</returns>
        /// <remarks>
        /// 完整的三步流程，一步都不能省：
        /// <list type="number">
        /// <item><b>DFS 编号</b>：给每个可达顶点一个 dfn，同时记下 DFS 树上的父节点。</item>
        /// <item><b>半支配点</b>：按 dfn 从大到小处理，对 v 的每个前驱 w 求
        ///       <c>semi[v] = min(semi[v], semi[Eval(w)])</c>；把 v 挂进
        ///       <c>bucket[vertex[semi[v]]]</c>；然后 <c>Link(parent[v], v)</c>，
        ///       并给 <c>bucket[parent[v]]</c> 里所有点定下 idom。</item>
        /// <item><b>回填</b>：按 dfn 从小到大，凡
        ///       <c>idom[w] != vertex[semi[w]]</c> 的，改写成 <c>idom[idom[w]]</c>。</item>
        /// </list>
        /// 第 3 步是必须的：第 2 步给出的只是「可能是 idom 的候选」，
        /// 只有当候选恰好是半支配点本身时它才是最终答案，否则要沿 idom 链上溯一层。
        /// 漏掉这一步会让一部分点的 idom 停在某个**非直接**支配点上，
        /// 树看起来还成立（每个点都有父亲、都能走到入口），但支配边界全错。
        ///
        /// <c>Eval</c>/<c>Link</c> 用路径压缩（不做按秩合并）。这是 LT 论文里
        /// 的简化版，复杂度退到 O((V+E)·log V)，但对本库的目标规模
        /// （控制流图动辄上万点）已经足够，而且比带平衡的版本短得多、更容易写对。
        /// </remarks>
        [[nodiscard]] static bool BuildLengauerTarjan(SizeType vertexCount,
                                                     const Collections::List<SizeType>& from,
                                                     const Collections::List<SizeType>& to,
                                                     SizeType root,
                                                     Collections::List<SizeType>& idom)
        {
            idom.Clear();
            Collections::List<Collections::List<SizeType>> outEdges;
            Collections::List<Collections::List<SizeType>> inEdges;
            if (!BuildAdjacency(vertexCount, from, to, root, outEdges, inEdges))
            {
                return false;
            }

            // ---------------- ① DFS 编号 ----------------
            // dfn[v] 是 1..reachableCount，0 表示未访问（用它当「没有」比
            // 再加一个 visited 数组省一次查询）。
            Collections::List<SizeType> dfn;
            dfn.Resize(vertexCount);
            Collections::List<SizeType> dfsParent;
            dfsParent.Resize(vertexCount);
            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                dfn[vertex] = 0;
                dfsParent[vertex] = kUnreachable;
            }
            // vertexAt[d] = dfn 为 d 的顶点。下标 0 空着，便于 1-based 处理。
            Collections::List<SizeType> vertexAt;
            vertexAt.Resize(vertexCount + 1);
            SizeType reachable = 0;

            // 显式栈的迭代 DFS：递归版在长链控制流图上会直接爆栈。
            Collections::List<SizeType> stack;
            Collections::List<SizeType> cursor; // 每个栈帧走到第几条出边
            dfn[root] = 1;
            vertexAt[1] = root;
            reachable = 1;
            stack.Add(root);
            cursor.Add(0);
            while (stack.Count() > 0)
            {
                const SizeType vertex = stack[stack.Count() - 1];
                SizeType& next = cursor[cursor.Count() - 1];
                if (next < outEdges[vertex].Count())
                {
                    const SizeType successor = outEdges[vertex][next];
                    ++next;
                    if (dfn[successor] == 0)
                    {
                        dfn[successor] = ++reachable;
                        vertexAt[reachable] = successor;
                        dfsParent[successor] = vertex;
                        stack.Add(successor);
                        cursor.Add(0);
                    }
                }
                else
                {
                    stack.RemoveAt(static_cast<Int32>(stack.Count() - 1));
                    cursor.RemoveAt(static_cast<Int32>(cursor.Count() - 1));
                }
            }

            // ---------------- ② 半支配点 + 路径压缩 ----------------
            // semi[v] 用 dfn 表示（不是顶点号），比较大小更直接。
            Collections::List<SizeType> semi;
            Collections::List<SizeType> label;
            Collections::List<SizeType> ancestor;
            Collections::List<SizeType> idomByDfn;
            semi.Resize(vertexCount + 1);
            label.Resize(vertexCount + 1);
            ancestor.Resize(vertexCount + 1);
            idomByDfn.Resize(vertexCount + 1);
            for (SizeType index = 0; index <= vertexCount; ++index)
            {
                semi[index] = index;   // 初值：自己支配自己
                label[index] = index;
                ancestor[index] = 0;   // 0 = 尚未 Link
                idomByDfn[index] = 0;
            }
            Collections::List<Collections::List<SizeType>> bucket;
            bucket.Resize(vertexCount + 1);

            for (SizeType depth = reachable; depth >= 2; --depth)
            {
                const SizeType vertex = vertexAt[depth];
                // 遍历**所有**前驱（含 DFS 树上的父节点，也含回边）
                for (SizeType slot = 0; slot < inEdges[vertex].Count(); ++slot)
                {
                    const SizeType predecessor = inEdges[vertex][slot];
                    if (dfn[predecessor] == 0)
                    {
                        continue; // 不可达前驱不参与
                    }
                    const SizeType candidate = Eval(dfn[predecessor], semi, label, ancestor);
                    if (semi[candidate] < semi[depth])
                    {
                        semi[depth] = semi[candidate];
                    }
                }
                // 把 depth 挂到它半支配点对应的桶里
                bucket[semi[depth]].Add(depth);
                // Link(父, 自己)：此时父的 dfn 一定比自己的小
                const SizeType parentDfn = dfn[dfsParent[vertex]];
                ancestor[depth] = parentDfn;
                // 处理「父亲那一桶」里已经能定下 idom 的点
                for (SizeType slot = 0; slot < bucket[parentDfn].Count(); ++slot)
                {
                    const SizeType waiting = bucket[parentDfn][slot];
                    const SizeType candidate = Eval(waiting, semi, label, ancestor);
                    idomByDfn[waiting] = semi[candidate] < semi[waiting] ? candidate : parentDfn;
                }
                bucket[parentDfn].Clear();
            }

            // ---------------- ③ 回填 ----------------
            for (SizeType depth = 2; depth <= reachable; ++depth)
            {
                if (idomByDfn[depth] != semi[depth])
                {
                    idomByDfn[depth] = idomByDfn[idomByDfn[depth]];
                }
            }
            idomByDfn[1] = 1; // 入口指向自己

            // ---------------- 输出 ----------------
            idom.Resize(vertexCount);
            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                idom[vertex] = dfn[vertex] == 0 ? kUnreachable : vertexAt[idomByDfn[dfn[vertex]]];
            }
            return true;
        }

        /// <summary>
        /// 用迭代数据流（Cooper–Harvey–Kennedy）计算直接支配点。
        /// </summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="from">弧尾数组。</param>
        /// <param name="to">弧头数组。</param>
        /// <param name="root">入口顶点编号。</param>
        /// <param name="idom">输出：与 <c>BuildLengauerTarjan</c> 完全相同的约定。</param>
        /// <returns>成功返回 true；参数非法返回 false（输出被清空）。</returns>
        /// <remarks>
        /// 算法：先 DFS 求逆后序（RPO），再在 RPO 上反复用
        /// <c>idom[b] = 各可达前驱在树上的 LCA</c> 更新，直到不再变化。
        ///
        /// 为什么必须按 RPO 扫：idom[b] 只依赖在 RPO 中更早的节点，
        /// 因此单趟扫描就能定下大部分答案，实测收敛通常只需 2~3 轮。
        /// 若按编号顺序扫，长链状控制流图上可能退化到 O(V) 轮，
        /// 每轮又重新求 LCA，总代价直接掉到 O(V³)。
        ///
        /// 求 LCA 用「沿 idom 链上溯并比较 RPO 名次」的朴素法，每次 O(树高)。
        /// 注意比较的必须是 RPO 名次而不是深度：迭代过程中部分 idom 还是
        /// 过期的猜测，深度可能暂时是错的，但「祖先的 RPO 名次必然小于后代」
        /// 这条性质在任何中间状态下都成立 —— 它是收敛性的依据。
        /// </remarks>
        [[nodiscard]] static bool BuildIterative(SizeType vertexCount,
                                                const Collections::List<SizeType>& from,
                                                const Collections::List<SizeType>& to,
                                                SizeType root,
                                                Collections::List<SizeType>& idom)
        {
            idom.Clear();
            Collections::List<Collections::List<SizeType>> outEdges;
            Collections::List<Collections::List<SizeType>> inEdges;
            if (!BuildAdjacency(vertexCount, from, to, root, outEdges, inEdges))
            {
                return false;
            }

            // ---------------- ① DFS 求后序 ----------------
            Collections::List<SizeType> postOrder;
            Collections::List<SizeType> stack;
            Collections::List<SizeType> cursor;
            Collections::List<UInt8> visited;
            visited.Resize(vertexCount);
            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                visited[vertex] = 0;
            }
            visited[root] = 1;
            stack.Add(root);
            cursor.Add(0);
            while (stack.Count() > 0)
            {
                const SizeType vertex = stack[stack.Count() - 1];
                SizeType& next = cursor[cursor.Count() - 1];
                if (next < outEdges[vertex].Count())
                {
                    const SizeType successor = outEdges[vertex][next];
                    ++next;
                    if (visited[successor] == 0)
                    {
                        visited[successor] = 1;
                        stack.Add(successor);
                        cursor.Add(0);
                    }
                }
                else
                {
                    postOrder.Add(vertex);
                    stack.RemoveAt(static_cast<Int32>(stack.Count() - 1));
                    cursor.RemoveAt(static_cast<Int32>(cursor.Count() - 1));
                }
            }
            Collections::List<SizeType> order; // RPO = 后序反转
            order.Resize(postOrder.Count());
            for (SizeType index = 0; index < postOrder.Count(); ++index)
            {
                order[postOrder.Count() - 1 - index] = postOrder[index];
            }

            Collections::List<SizeType> rpoIndex;
            rpoIndex.Resize(vertexCount);
            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                rpoIndex[vertex] = kUnreachable;
            }
            for (SizeType index = 0; index < order.Count(); ++index)
            {
                rpoIndex[order[index]] = index;
            }

            // ---------------- ② 初值 ----------------
            /**
             * 入口指向自己，**其余一律「未定义」**。
             *
             * 不能拿 root 当占位！那样相当于凭空认定「所有点都被入口直接支配」，
             * 是个比真实答案更浅的猜测；而 CHK 迭代只会把答案往深处修正，
             * 从过浅处出发时 Intersect 会一直围着这个假根打转，停不下来。
             * 更糟的是遇到自环前驱（p == b）时会读到 idom[b] 自己的过期值。
             */
            idom.Resize(vertexCount);
            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                idom[vertex] = kUnreachable;
            }
            idom[root] = root;

            // ---------------- ③ 不动点迭代 ----------------
            const SizeType roundLimit = 4 * vertexCount + 64;
            SizeType rounds = 0;
            bool changed = true;
            while (changed && rounds <= roundLimit)
            {
                changed = false;
                ++rounds;
                for (SizeType index = 1; index < order.Count(); ++index)
                {
                    const SizeType vertex = order[index];
                    SizeType candidate = kUnreachable;
                    for (SizeType slot = 0; slot < inEdges[vertex].Count(); ++slot)
                    {
                        const SizeType predecessor = inEdges[vertex][slot];
                        if (rpoIndex[predecessor] == kUnreachable)
                        {
                            continue; // 不可达前驱不参与求交
                        }
                        if (predecessor == vertex)
                        {
                            /**
                             * 自环：p == b 时「p 在树上的位置」就是 b 自己，
                             * 而 b 的位置正是本轮要算的量。掺进来只会让它
                             * 依赖自己的过期猜测，必须跳过。
                             */
                            continue;
                        }
                        if (idom[predecessor] == kUnreachable)
                        {
                            /**
                             * 前驱尚未定下（本轮之前还没轮到它）。把未定义当成
                             * root 会造出一个比真实答案更浅的假祖先，所以只能等。
                             * RPO 顺序保证这类前驱在后续轮次里一定会被填上。
                             */
                            continue;
                        }
                        if (candidate == kUnreachable)
                        {
                            candidate = predecessor;
                            continue;
                        }
                        candidate = Intersect(idom, rpoIndex, candidate, predecessor);
                    }
                    if (candidate == kUnreachable)
                    {
                        continue;
                    }
                    if (idom[vertex] != candidate)
                    {
                        idom[vertex] = candidate;
                        changed = true;
                    }
                }
            }
            return rounds <= roundLimit;
        }

        // ------------------------------------------------------------------
        //  查询
        // ------------------------------------------------------------------

        /// <summary>沿 idom 链判断 <paramref name="dominator"/> 是否支配 <paramref name="vertex"/>。</summary>
        /// <param name="idom">idom 数组。</param>
        /// <param name="dominator">候选支配点。</param>
        /// <param name="vertex">被检查的顶点。</param>
        /// <returns>支配返回 true。</returns>
        /// <remarks>
        /// v 支配自己算作 true（支配是自反的偏序）。
        /// 不可达点**只**被自己支配 —— 这与「空集里任何命题都成立」的直觉相反，
        /// 但对调用方更实用：不会因为一个不可达点就把整条链判成「被入口支配」。
        /// </remarks>
        [[nodiscard]] static bool Dominates(const Collections::List<SizeType>& idom,
                                            SizeType dominator,
                                            SizeType vertex)
        {
            if (dominator == vertex)
            {
                return true;
            }
            if (vertex >= idom.Count() || dominator >= idom.Count())
            {
                return false;
            }
            SizeType cursorPointer = vertex;
            const SizeType guardLimit = idom.Count() + 1;
            SizeType guard = 0;
            while (cursorPointer != kUnreachable && guard <= guardLimit)
            {
                if (cursorPointer == dominator)
                {
                    return true;
                }
                if (cursorPointer >= idom.Count())
                {
                    return false;
                }
                cursorPointer = idom[cursorPointer];
                ++guard;
            }
            return false;
        }

        /// <summary>支配树的深度（入口为 0）。</summary>
        /// <param name="idom">idom 数组。</param>
        /// <param name="vertex">顶点。</param>
        /// <returns>深度；不可达点返回 <c>kUnreachable</c>。</returns>
        /// <remarks>
        /// 沿 idom 向上走到「父亲是自己」（即入口）为止 —— **不能**用
        /// 「parent != kUnreachable」当循环条件，因为入口的父亲是自己，
        /// 那样会死循环。这是本模块最容易写错的一处。
        /// </remarks>
        [[nodiscard]] static SizeType Depth(const Collections::List<SizeType>& idom, SizeType vertex)
        {
            if (vertex >= idom.Count() || idom[vertex] == kUnreachable)
            {
                return kUnreachable;
            }
            SizeType depth = 0;
            SizeType cursorPointer = vertex;
            const SizeType guardLimit = idom.Count() + 1;
            while (idom[cursorPointer] != cursorPointer && depth <= guardLimit)
            {
                cursorPointer = idom[cursorPointer];
                if (cursorPointer >= idom.Count() || cursorPointer == kUnreachable)
                {
                    return kUnreachable;
                }
                ++depth;
            }
            return depth;
        }

        /// <summary>把顶点按 idom 分组，得到支配树的孩子列表。</summary>
        /// <param name="idom">idom 数组。</param>
        /// <param name="children">输出：长度 = idom.Count()，<c>children[v]</c> 是 v 的直接被支配点。</param>
        /// <returns>成功返回 true。</returns>
        /// <remarks>
        /// 入口**不**进入任何人的孩子列表（它的 idom 是自己）；
        /// 不可达点也不进入 —— 它们不在树上。
        /// </remarks>
        [[nodiscard]] static bool BuildChildren(const Collections::List<SizeType>& idom,
                                                Collections::List<Collections::List<SizeType>>& children)
        {
            children.Clear();
            children.Resize(idom.Count());
            for (SizeType vertex = 0; vertex < idom.Count(); ++vertex)
            {
                const SizeType parent = idom[vertex];
                if (parent == kUnreachable || parent == vertex || parent >= idom.Count())
                {
                    continue; // 不可达点 / 入口自身
                }
                children[parent].Add(vertex);
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  支配边界
        // ------------------------------------------------------------------

        /// <summary>
        /// 计算支配边界：<c>frontier[v]</c> = 「被 v 支配、但 v 并不严格支配其全部前驱」的点。
        /// </summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="from">弧尾数组。</param>
        /// <param name="to">弧头数组。</param>
        /// <param name="idom">已经算好的 idom 数组。</param>
        /// <param name="frontier">输出：长度 <paramref name="vertexCount"/> 的列表数组，各自去重并升序。</param>
        /// <returns>成功返回 true；参数非法返回 false。</returns>
        /// <remarks>
        /// 支配边界是 SSA 构造的核心：φ 函数恰好放在「定义点的支配边界」上。
        /// 标准算法对每个有多个前驱的点 b，沿每个前驱 p 的 idom 链往上走，
        /// 只要还没走到 <c>idom[b]</c> 就把 b 塞进 <c>frontier[当前点]</c>。
        ///
        /// 必须**边走边判**，一旦走到 <c>idom[b]</c> 就停。有个常见写法是
        /// 「先走到入口再统一判断」，那样会把 b 错误地塞进 idom 链上更高的祖先 ——
        /// 因为那些点严格支配 b 的所有前驱，b 根本不是它们的支配边界成员。
        ///
        /// 输出保证去重且升序：同一对 (v, b) 可能经多条路径被找到，
        /// 不过滤调用方就会拿到重复项；升序则让结果可以直接逐项比较。
        /// </remarks>
        [[nodiscard]] static bool BuildDominanceFrontier(
            SizeType vertexCount,
            const Collections::List<SizeType>& from,
            const Collections::List<SizeType>& to,
            const Collections::List<SizeType>& idom,
            Collections::List<Collections::List<SizeType>>& frontier)
        {
            frontier.Clear();
            if (idom.Count() != vertexCount)
            {
                return false;
            }
            if (from.Count() != to.Count())
            {
                return false;
            }
            Collections::List<Collections::List<SizeType>> predecessors;
            predecessors.Resize(vertexCount);
            for (SizeType index = 0; index < from.Count(); ++index)
            {
                const SizeType tail = from[index];
                const SizeType head = to[index];
                if (tail >= vertexCount || head >= vertexCount)
                {
                    return false;
                }
                // 不可达前驱不参与：它们连「b 的前驱」这个身份都不成立
                if (idom[tail] == kUnreachable)
                {
                    continue;
                }
                predecessors[head].Add(tail);
            }
            frontier.Resize(vertexCount);

            /**
             * 判定「v 是否严格支配 p」：严格支配 = 支配且 v != p。
             * 直接复用 Dominates，避免在支配边界里重新发明一遍支配判据 ——
             * 两处判据一旦不一致，就会互相掩盖错误。
             */
            auto strictlyDominates = [&idom](SizeType v, SizeType p) {
                if (v == p)
                {
                    return false;
                }
                return Dominates(idom, v, p);
            };

            for (SizeType b = 0; b < vertexCount; ++b)
            {
                if (idom[b] == kUnreachable)
                {
                    continue; // 不可达点不在树上，没有支配边界
                }
                const Collections::List<SizeType>& preds = predecessors[b];
                if (preds.Count() == 0)
                {
                    continue; // 入口（或孤立点）没有前驱
                }

                /**
                 * 情形 1：v = b 自身。
                 * b 支配 b 恒成立，只需存在一个前驱 p 使 b 不严格支配 p。
                 * 注意这一情形原实现完全漏掉了 —— 从 p 沿 idom 链上溯永远
                 * 碰不到 b 本身，于是「带自环」或「b 是循环入口」的点永远
                 * 进不了自己的 DF。
                 */
                for (SizeType slot = 0; slot < preds.Count(); ++slot)
                {
                    if (!strictlyDominates(b, preds[slot]))
                    {
                        frontier[b].Add(b);
                        break;
                    }
                }

                /**
                 * 情形 2：v 是 b 的严格支配者，即沿 idom 链从 idom[b] 起向上。
                 * 对每个这样的 v，都要回答「有没有一个前驱 p 不被 v 严格支配」。
                 *
                 * 这里**不**沿用「链一定经过 idom[b]」那类推理：那个结论只在
                 * 「起点是支配 b 的前驱」时才成立，而 b 的前驱完全可能不支配 b
                 * （实测反例里 0 的前驱 2 就与 0 互为兄弟）。
                 */
                SizeType ancestor = idom[b];
                const SizeType guardLimit = vertexCount + 1;
                SizeType guard = 0;
                while (ancestor != kUnreachable && ancestor < vertexCount &&
                       guard <= guardLimit)
                {
                    bool hit = false;
                    for (SizeType slot = 0; slot < preds.Count(); ++slot)
                    {
                        if (!strictlyDominates(ancestor, preds[slot]))
                        {
                            hit = true;
                            break;
                        }
                    }
                    if (hit)
                    {
                        frontier[ancestor].Add(b);
                    }
                    if (idom[ancestor] == ancestor)
                    {
                        break; // 已到入口
                    }
                    ancestor = idom[ancestor];
                    ++guard;
                }
            }

            for (SizeType vertex = 0; vertex < vertexCount; ++vertex)
            {
                DeduplicateSorted(frontier[vertex]);
            }
            return true;
        }

        // ------------------------------------------------------------------
        //  自检
        // ------------------------------------------------------------------

        /// <summary>校验 idom 数组满足支配树的全部结构约束。</summary>
        /// <param name="idom">待检查的 idom 数组。</param>
        /// <param name="root">入口编号。</param>
        /// <param name="problem">输出：失败处的顶点编号（成功时清空）。</param>
        /// <returns>合法返回 true。</returns>
        /// <remarks>
        /// 检查四件事，任何一条不成立都说明构建过程有缺陷：
        /// <list type="number">
        /// <item>入口的 idom 是它自己；</item>
        /// <item>非入口点不能是自己的父亲（<c>idom[v] != v</c>）——
        ///       那意味着树在这里断了；</item>
        /// <item>可达点的父亲也必须可达，否则「不可达」会沿链传染；</item>
        /// <item>沿 idom 链上溯必须在有限步内到达入口（无环、不卡在中间）。</item>
        /// </list>
        /// </remarks>
        [[nodiscard]] static bool Validate(const Collections::List<SizeType>& idom,
                                          SizeType root,
                                          Collections::List<SizeType>& problem)
        {
            problem.Clear();
            if (idom.Count() == 0 || root >= idom.Count())
            {
                return false;
            }
            if (idom[root] != root)
            {
                problem.Add(root);
                return false;
            }
            for (SizeType vertex = 0; vertex < idom.Count(); ++vertex)
            {
                if (vertex == root)
                {
                    continue;
                }
                const SizeType parent = idom[vertex];
                if (parent == kUnreachable)
                {
                    continue; // 不可达点：合法状态
                }
                if (parent >= idom.Count() || parent == vertex)
                {
                    problem.Add(vertex);
                    return false;
                }
                if (idom[parent] == kUnreachable)
                {
                    problem.Add(vertex);
                    return false;
                }
                SizeType cursorPointer = vertex;
                SizeType steps = 0;
                const SizeType limit = idom.Count() + 1;
                while (cursorPointer != root && steps <= limit)
                {
                    const SizeType next = idom[cursorPointer];
                    if (next == kUnreachable || next >= idom.Count())
                    {
                        problem.Add(vertex);
                        return false;
                    }
                    cursorPointer = next;
                    ++steps;
                }
                if (cursorPointer != root)
                {
                    problem.Add(vertex);
                    return false;
                }
            }
            return true;
        }

    private:
        /// <summary>校验参数并构建双向邻接表。</summary>
        /// <param name="vertexCount">顶点数。</param>
        /// <param name="from">弧尾数组。</param>
        /// <param name="to">弧头数组。</param>
        /// <param name="root">入口编号。</param>
        /// <param name="outEdges">输出：出边表。</param>
        /// <param name="inEdges">输出：入边表。</param>
        /// <returns>参数合法返回 true。</returns>
        /// <remarks>
        /// 两个方向都要建：Lengauer–Tarjan 需要前驱求半支配点，
        /// 迭代法需要前驱求 LCA，而 DFS 需要出边。少一半都不行。
        ///
        /// 不做去重 —— 重边只让循环多跑一圈，不影响结果，
        /// 而去重反而会把「并行边」这个信息抹掉（有些调用方要靠重边数加权）。
        /// </remarks>
        [[nodiscard]] static bool BuildAdjacency(SizeType vertexCount,
                                                const Collections::List<SizeType>& from,
                                                const Collections::List<SizeType>& to,
                                                SizeType root,
                                                Collections::List<Collections::List<SizeType>>& outEdges,
                                                Collections::List<Collections::List<SizeType>>& inEdges)
        {
            outEdges.Clear();
            inEdges.Clear();
            if (from.Count() != to.Count())
            {
                return false;
            }
            if (vertexCount == 0 || root >= vertexCount)
            {
                return false;
            }
            for (SizeType index = 0; index < from.Count(); ++index)
            {
                if (from[index] >= vertexCount || to[index] >= vertexCount)
                {
                    return false;
                }
            }
            outEdges.Resize(vertexCount);
            inEdges.Resize(vertexCount);
            for (SizeType index = 0; index < from.Count(); ++index)
            {
                outEdges[from[index]].Add(to[index]);
                inEdges[to[index]].Add(from[index]);
            }
            return true;
        }

        /// <summary>Lengauer–Tarjan 的 Eval：返回 v 的祖先中 semi 最小的点的 dfn。</summary>
        /// <param name="node">顶点 dfn。</param>
        /// <param name="semi">半支配点表（按 dfn）。</param>
        /// <param name="label">路径压缩时的候选表（按 dfn）。</param>
        /// <param name="ancestor">祖先表（按 dfn），0 表示未 Link。</param>
        /// <returns>候选点的 dfn。</returns>
        /// <remarks>
        /// 标准三段式：
        /// <list type="bullet">
        /// <item>没有祖先（未 Link）→ 返回自己，说明该点尚未接入 DFS 树；</item>
        /// <item>祖先的祖先为空 → 已经是根，直接返回 label；</item>
        /// <item>否则递归压缩并把 <c>semi</c> 更小的候选提升到 label。</item>
        /// </list>
        /// 递归深度受 DFS 树高限制。这里刻意用递归：路径压缩的迭代版本需要
        /// 额外一条显式栈，代码量翻倍且更容易写错，而 DFS 树深在控制流图上
        /// 通常只有几百层（非递归 DFS 也已经保证了这一点）。
        /// </remarks>
        [[nodiscard]] static SizeType Eval(SizeType node,
                                          const Collections::List<SizeType>& semi,
                                          Collections::List<SizeType>& label,
                                          Collections::List<SizeType>& ancestor)
        {
            if (ancestor[node] == 0)
            {
                return label[node];
            }
            Compress(node, semi, label, ancestor);
            return label[node];
        }

        /// <summary>路径压缩：把 node 的祖先链压到「祖先的祖先」。</summary>
        /// <param name="node">顶点 dfn。</param>
        /// <param name="semi">半支配点表。</param>
        /// <param name="label">候选表。</param>
        /// <param name="ancestor">祖先表。</param>
        static void Compress(SizeType node,
                             const Collections::List<SizeType>& semi,
                             Collections::List<SizeType>& label,
                             Collections::List<SizeType>& ancestor)
        {
            const SizeType grandParent = ancestor[ancestor[node]];
            if (grandParent == 0)
            {
                return; // 已经贴着根
            }
            Compress(ancestor[node], semi, label, ancestor);
            // 若「祖先的 label」比自己的 label 更靠近根，则提升它
            if (semi[label[ancestor[node]]] < semi[label[node]])
            {
                label[node] = label[ancestor[node]];
            }
            ancestor[node] = grandParent;
        }

        /// <summary>在 idom 链上求两点的最近公共祖先（比较 RPO 名次）。</summary>
        /// <param name="idom">当前的 idom 猜测。</param>
        /// <param name="rpoIndex">RPO 名次表。</param>
        /// <param name="left">第一个顶点。</param>
        /// <param name="right">第二个顶点。</param>
        /// <returns>最近公共祖先。</returns>
        [[nodiscard]] static SizeType Intersect(const Collections::List<SizeType>& idom,
                                               const Collections::List<SizeType>& rpoIndex,
                                               SizeType left,
                                               SizeType right)
        {
            SizeType fingerLeft = left;
            SizeType fingerRight = right;
            const SizeType guardLimit = idom.Count() * 2 + 2;
            SizeType guard = 0;
            while (fingerLeft != fingerRight && guard <= guardLimit)
            {
                while (rpoIndex[fingerLeft] > rpoIndex[fingerRight] && guard <= guardLimit)
                {
                    const SizeType next = idom[fingerLeft];
                    if (next == kUnreachable || next == fingerLeft)
                    {
                        return fingerRight;
                    }
                    fingerLeft = next;
                    ++guard;
                }
                while (rpoIndex[fingerRight] > rpoIndex[fingerLeft] && guard <= guardLimit)
                {
                    const SizeType next = idom[fingerRight];
                    if (next == kUnreachable || next == fingerRight)
                    {
                        return fingerLeft;
                    }
                    fingerRight = next;
                    ++guard;
                }
            }
            return fingerLeft;
        }

        /// <summary>原地排序并去重。</summary>
        /// <param name="values">待处理的列表。</param>
        static void DeduplicateSorted(Collections::List<SizeType>& values)
        {
            if (values.Count() < 2)
            {
                return;
            }
            values.Sort();
            SizeType write = 1;
            for (SizeType read = 1; read < values.Count(); ++read)
            {
                if (values[read] != values[write - 1])
                {
                    values[write] = values[read];
                    ++write;
                }
            }
            if (write < values.Count())
            {
                values.Resize(write);
            }
        }
    };
} // namespace ASL::Algorithms
