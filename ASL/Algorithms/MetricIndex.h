#pragma once

// ============================================================================
//  ASL/Algorithms/MetricIndex.h
//  度量空间索引：BK 树 / 优势点（VP）树 / 覆盖树
//
//  为什么需要这个模块
//  --------------------------------------------------------------------------
//  库里的近邻结构全部依赖**坐标**：
//
//  * `SpatialIndex.h` 的 `KdTree` / `RTree` / `Quadtree` 需要每个元素有可比大小的
//    数值坐标（它们靠「按维度切分包围盒」剪枝）；
//  * `Octree.h` 同理，只处理三维点。
//
//  但大量真实的「近邻」问题里**没有坐标**，只有一个距离函数：
//
//  * 拼写纠错：`Levenshtein(a, b)`（库里已有 `StringSimilarity::Levenshtein`）
//  * 去重/聚类：`DamerauLevenshtein`、`JaroWinkler`
//  * 感知哈希检索：`Hamming` 距离
//  * 特征向量：余弦距离、编辑距离作用于任意序列
//
//  这类问题只能靠**三角不等式**剪枝，也就是度量空间索引。库里没有。
//
//  三种结构的取舍
//  --------------------------------------------------------------------------
//  **BK 树**（Burkhard-Keller）：按「到父节点的距离」分层。查询半径 r 时只进
//  与当前节点距离在 [d−r, d+r] 的那些子节点。优点：实现最简单，对离散距离
//  （编辑距离）效率极高；缺点：每个节点存一个子树列表，稀疏距离下会退化。
//
//  **VP 树**（vantage point）：每个节点选一个「优势点」，记录到它距离的中位数，
//  把剩余点按「比中位数近/远」分两支。查询时靠 |d(vp,q) − d(vp,x)| ≤ d(q,x)
//  决定进哪一支（可能两支都进）。优点：对连续距离比 BK 树平衡；
//  缺点：回溯时两支都开，剪枝率依赖中位数质量。
//
//  **覆盖树**（cover tree）：以「层」组织，第 i 层的节点间距至少 2^i。
//  查询时自顶向下，只在 d(q, p) − 2^i ≤ r 时下降。优点：**插入与查询都与
//  内在维度有关而与点数关系弱**；缺点：实现最复杂，参数（base）影响性能。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 距离函数由调用方提供（`std::function<SizeType(SizeType, SizeType)>` 或
//    模板参数），索引本身对「元素」不透明，只存下标 —— 这样调用方可以从任意
//    容器里取元素，索引不必复制数据。
//  * **所有距离必须满足度量公理**（非负、对称、三角不等式）。索引无法验证这一点，
//    但违反时会**漏结果**（剪枝掉真正在半径内的点）。头文件与测试都明确写明。
//  * 距离类型是整型（`SizeType`）：编辑距离、汉明距离都是整数。浮点距离请先
//    量化成整数，否则半径比较会引入浮点误差导致漏检。
//  * 三棵树都提供 `SearchRange(center, radius)` 与 `Nearest(center, k)`，
//    后者用「逐步扩大半径」的标准技巧 —— 不这么做就需要在遍历时维护堆，
//    既慢又难保证与朴素实现逐位一致。
//
//  约定
//  --------------------------------------------------------------------------
//  * 结果是 `(elementIndex, distance)` 对，按距离升序、同距离按下标升序，
//    保证与朴素穷举**逐位一致**（这是 oracle 比对的前提）。
//  * 空索引、k = 0、半径查询无命中一律返回空列表，不抛异常。
//  * 重复元素（距离 0）允许存在，会被分别返回。
// ============================================================================

#include "../Core/Types.h"
#include "../Core/Math.h"
#include "../String.h"
#include "../Collections/List.h"

#include <functional>

namespace ASL::Algorithms
{
    /// <summary>一条近邻命中：元素下标与到查询点的距离。</summary>
    struct MetricHit final
    {
        /// <summary>元素在调用方容器里的下标。</summary>
        SizeType Index = 0;

        /// <summary>到查询点的距离（由调用方的距离函数给出）。</summary>
        SizeType Distance = 0;
    };

    /// <summary>度量空间索引的统计计数（用于验证剪枝确实发生）。</summary>
    struct MetricIndexStats final
    {
        /// <summary>索引里元素个数。</summary>
        SizeType Count = 0;

        /// <summary>结构节点数（BK/VP 一节点一元素，覆盖树按层计）。</summary>
        SizeType NodeCount = 0;

        /// <summary>树高（覆盖树的层数）。</summary>
        SizeType Height = 0;

        /// <summary>累计距离函数调用次数（查询剪枝效果的直接度量）。</summary>
        mutable SizeType DistanceCalls = 0;
    };

    namespace MetricDetail
    {
        /// <summary>把命中按（距离升序，下标升序）排序 —— 与朴素实现逐位一致的前提。</summary>
        inline void SortHits(Collections::List<MetricHit>& hits)
        {
            const SizeType count = hits.Count();
            // 插入排序：命中通常很少，且这样能保证稳定（同距离保留下标顺序）。
            for (SizeType i = 1; i < count; ++i)
            {
                const MetricHit key = hits[i];
                SizeType j = i;
                while (j > 0)
                {
                    const MetricHit& previous = hits[j - 1];
                    const bool after =
                        (previous.Distance > key.Distance) ||
                        (previous.Distance == key.Distance && previous.Index > key.Index);
                    if (!after) { break; }
                    hits[j] = previous;
                    --j;
                }
                hits[j] = key;
            }
        }

        /// <summary>截断到前 k 个（调用前必须已排序）。</summary>
        inline void Trim(Collections::List<MetricHit>& hits, SizeType k)
        {
            if (k == 0)
            {
                hits.Clear();
                return;
            }
            while (hits.Count() > k)
            {
                hits.RemoveAt(static_cast<Int32>(hits.Count() - 1));
            }
        }
    } // namespace MetricDetail

    /// <summary>BK 树（Burkhard-Keller）：按到父节点的距离分层。</summary>
    /// <remarks>
    /// 每个节点持有（元素下标、到父节点的距离、以「子节点距离」为键的子节点表）。
    /// 查询半径 r 时，只需访问与当前节点距离落在 [d−r, d+r] 的子节点。
    /// </remarks>
    class BkTree final
    {
    public:
        /// <summary>距离函数类型：输入两个元素下标，返回整数度量距离。</summary>
        using DistanceFunction = std::function<SizeType(SizeType, SizeType)>;

        /// <summary>构造空树。</summary>
        /// <param name="distance">距离函数；必须满足度量公理。</param>
        explicit BkTree(DistanceFunction distance)
            : distanceFunction(std::move(distance))
        {}

        /// <summary>插入一个元素。</summary>
        /// <param name="element">元素下标（由调用方定义含义）。</param>
        /// <returns>成功插入返回 true；空距离函数或已存在同下标时返回 false。</returns>
        /// <remarks>
        /// 同一下标重复插入会被拒绝 —— 索引的命中结果按（距离，下标）排序，
        /// 下标必须唯一，否则排序不稳定、与朴素实现无法逐位比对。
        /// </remarks>
        bool Insert(SizeType element);

        /// <summary>半径查询：返回所有距离 ≤ radius 的元素。</summary>
        /// <param name="center">查询中心（元素下标）。</param>
        /// <param name="radius">半径（整数）。</param>
        /// <returns>按（距离升序，下标升序）排序的命中列表。</returns>
        [[nodiscard]] Collections::List<MetricHit> SearchRange(
            SizeType center, SizeType radius) const;

        /// <summary>最近邻查询。</summary>
        /// <param name="center">查询中心。</param>
        /// <param name="k">返回个数；0 返回空列表。</param>
        /// <returns>按（距离升序，下标升序）排序的前 k 个命中。</returns>
        [[nodiscard]] Collections::List<MetricHit> Nearest(SizeType center, SizeType k) const;

        /// <summary>索引统计。</summary>
        /// <returns>元素数、节点数、树高与累计距离调用次数。</returns>
        [[nodiscard]] MetricIndexStats Stats() const;

        /// <summary>清空索引。</summary>
        void Clear();

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count; }

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return count == 0; }

    private:
        /// <summary>树节点：一个元素 + 按距离分组的子节点表。</summary>
        struct Node final
        {
            /// <summary>元素下标。</summary>
            SizeType Element = 0;
            /// <summary>以该节点为键的子节点距离（升序，与 Children 对齐）。</summary>
            Collections::List<SizeType> Keys;
            /// <summary>子节点下标。</summary>
            Collections::List<SizeType> Children;
        };

        /// <summary>距当前节点不超过 radius 的子树递归收集。</summary>
        void CollectRange(SizeType node, SizeType center, SizeType radius,
                          Collections::List<MetricHit>& hits) const;

        DistanceFunction distanceFunction;
        Collections::List<Node> nodes;
        SizeType count = 0;
        mutable SizeType distanceCalls = 0;
    };

    /// <summary>VP 树（vantage point tree）：按到优势点的距离中位数二分。</summary>
    class VpTree final
    {
    public:
        /// <summary>距离函数类型。</summary>
        using DistanceFunction = std::function<SizeType(SizeType, SizeType)>;

        /// <summary>构造空树。</summary>
        /// <param name="distance">距离函数；必须满足度量公理。</param>
        explicit VpTree(DistanceFunction distance)
            : distanceFunction(std::move(distance))
        {}

        /// <summary>批量建树（VP 树不适合逐点插入：中位数需要看到全部点）。</summary>
        /// <param name="elements">元素下标列表。</param>
        /// <returns>成功返回 true；空距离函数或空列表返回 false。</returns>
        bool Build(const Collections::List<SizeType>& elements);

        /// <summary>半径查询。</summary>
        [[nodiscard]] Collections::List<MetricHit> SearchRange(
            SizeType center, SizeType radius) const;

        /// <summary>最近邻查询。</summary>
        [[nodiscard]] Collections::List<MetricHit> Nearest(SizeType center, SizeType k) const;

        /// <summary>索引统计。</summary>
        [[nodiscard]] MetricIndexStats Stats() const;

        /// <summary>清空。</summary>
        void Clear();

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count; }

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return count == 0; }

    private:
        /// <summary>VP 树节点：优势点 + 中位距离 + 内外两支。</summary>
        struct Node final
        {
            /// <summary>优势点元素下标（-1 表示空槽）。</summary>
            SizeType Vantage = static_cast<SizeType>(-1);
            /// <summary>中位距离（内支的最大距离）。</summary>
            SizeType Median = 0;
            /// <summary>内支节点下标（-1 表示无）。</summary>
            SizeType Inner = static_cast<SizeType>(-1);
            /// <summary>外支节点下标（-1 表示无）。</summary>
            SizeType Outer = static_cast<SizeType>(-1);
        };

        /// <summary>递归建树，返回新根下标。</summary>
        SizeType BuildSubtree(Collections::List<SizeType>& elements, SizeType begin, SizeType end);

        /// <summary>递归收集半径内的命中。</summary>
        void CollectRange(SizeType node, SizeType center, SizeType radius,
                          Collections::List<MetricHit>& hits) const;

        DistanceFunction distanceFunction;
        Collections::List<Node> nodes;
        SizeType root = static_cast<SizeType>(-1);
        SizeType count = 0;
        mutable SizeType distanceCalls = 0;
    };

    /// <summary>覆盖树（cover tree）：按 2 的幂分层，查询代价与内在维度相关。</summary>
    /// <remarks>
    /// 层 i 的节点两两距离 &gt; 2^i（在 base = 2 时）。查询自顶向下只下降
    /// d(q,p) − 2^i ≤ r 的分支。**每个元素在多个层里出现**（这是覆盖树的定义），
    /// 因此 CollectRange 用「已访问元素集合」去重。
    /// </remarks>
    class CoverTree final
    {
    public:
        /// <summary>距离函数类型。</summary>
        using DistanceFunction = std::function<SizeType(SizeType, SizeType)>;

        /// <summary>构造空树。</summary>
        /// <param name="distance">距离函数；必须满足度量公理。</param>
        explicit CoverTree(DistanceFunction distance)
            : distanceFunction(std::move(distance))
        {}

        /// <summary>插入一个元素。</summary>
        bool Insert(SizeType element);

        /// <summary>半径查询。</summary>
        [[nodiscard]] Collections::List<MetricHit> SearchRange(
            SizeType center, SizeType radius) const;

        /// <summary>最近邻查询。</summary>
        [[nodiscard]] Collections::List<MetricHit> Nearest(SizeType center, SizeType k) const;

        /// <summary>索引统计。</summary>
        [[nodiscard]] MetricIndexStats Stats() const;

        /// <summary>清空。</summary>
        void Clear();

        /// <summary>元素个数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count; }

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept { return count == 0; }

    private:
        /// <summary>覆盖树节点：元素 + 该层的覆盖半径 + 子节点。</summary>
        struct Node final
        {
            /// <summary>元素下标。</summary>
            SizeType Element = 0;
            /// <summary>该层允许的最大覆盖距离（2^Level）。</summary>
            SizeType Cover = 0;
            /// <summary>层号（Cover = 1 &lt;&lt; Level，层号可为 0）。</summary>
            SizeType Level = 0;
            /// <summary>子节点下标。</summary>
            Collections::List<SizeType> Children;
        };

        /// <summary>递归收集半径内的命中（用 visited 去重）。</summary>
        void CollectRange(SizeType node, SizeType center, SizeType radius,
                          Collections::List<MetricHit>& hits,
                          Collections::List<bool>& visited) const;

        DistanceFunction distanceFunction;
        Collections::List<Node> nodes;
        SizeType root = static_cast<SizeType>(-1);
        SizeType count = 0;
        mutable SizeType distanceCalls = 0;
    };

    // ------------------------------------------------------------------------
    //  BK 树实现
    // ------------------------------------------------------------------------

    /// <summary>函数 <c>Insert</c>：按参数完成对应操作。</summary>
    /// <param name="element">输入参数 <c>element</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool BkTree::Insert(SizeType element)
    {
        if (!distanceFunction) { return false; }

        // 下标必须唯一
        for (SizeType index = 0; index < nodes.Count(); ++index)
        {
            if (nodes[index].Element == element) { return false; }
        }

        Node fresh;
        fresh.Element = element;
        const SizeType freshIndex = nodes.Count();
        nodes.Add(fresh);

        if (count == 0)
        {
            ++count;
            return true;
        }

        SizeType cursor = 0;
        while (true)
        {
            const SizeType distance = distanceFunction(element, nodes[cursor].Element);
            ++distanceCalls;

            // 找 key == distance 的子节点
            SizeType slot = nodes[cursor].Keys.Count();
            for (SizeType index = 0; index < nodes[cursor].Keys.Count(); ++index)
            {
                if (nodes[cursor].Keys[index] == distance) { slot = index; break; }
            }

            if (slot < nodes[cursor].Children.Count())
            {
                cursor = nodes[cursor].Children[slot];
                continue;
            }

            // 新建一个距离分支
            SizeType position = nodes[cursor].Keys.Count();
            for (SizeType index = 0; index < nodes[cursor].Keys.Count(); ++index)
            {
                if (nodes[cursor].Keys[index] > distance) { position = index; break; }
            }
            nodes[cursor].Keys.Insert(nodes[cursor].Keys.Begin() + position, distance);
            nodes[cursor].Children.Insert(nodes[cursor].Children.Begin() + position,
                                          freshIndex);
            ++count;
            return true;
        }
    }

    /// <summary>函数 <c>CollectRange</c>：按参数完成对应操作。</summary>
    /// <param name="node">输入参数 <c>node</c>。</param>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="radius">输入参数 <c>radius</c>。</param>
    /// <param name="hits">输入参数 <c>hits</c>。</param>
    /// <returns>操作结果。</returns>
    inline void BkTree::CollectRange(SizeType node, SizeType center, SizeType radius,
                                     Collections::List<MetricHit>& hits) const
    {
        const SizeType distance = distanceFunction(center, nodes[node].Element);
        ++distanceCalls;
        if (distance <= radius)
        {
            MetricHit hit;
            hit.Index = nodes[node].Element;
            hit.Distance = distance;
            hits.Add(hit);
        }

        // 只进 |key − distance| ≤ radius 的分支
        const SizeType low = distance > radius ? distance - radius : 0;
        const SizeType high = distance + radius;
        for (SizeType index = 0; index < nodes[node].Keys.Count(); ++index)
        {
            const SizeType key = nodes[node].Keys[index];
            if (key < low || key > high) { continue; }
            CollectRange(nodes[node].Children[index], center, radius, hits);
        }
    }

    /// <summary>函数 <c>SearchRange</c>：按参数完成对应操作。</summary>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="radius">输入参数 <c>radius</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<MetricHit> BkTree::SearchRange(
        SizeType center, SizeType radius) const
    {
        Collections::List<MetricHit> hits;
        if (!distanceFunction || count == 0) { return hits; }
        CollectRange(0, center, radius, hits);
        MetricDetail::SortHits(hits);
        return hits;
    }

    /// <summary>函数 <c>Nearest</c>：按参数完成对应操作。</summary>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="k">输入参数 <c>k</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<MetricHit> BkTree::Nearest(SizeType center, SizeType k) const
    {
        Collections::List<MetricHit> hits;
        if (!distanceFunction || count == 0 || k == 0) { return hits; }

        // 标准技巧：从半径 0 起逐步加倍，直到凑够 k 个；然后再用「第 k 个距离」
        // 做一次精确半径查询，保证结果与朴素的 top-k 完全一致。
        SizeType radius = 0;
        while (true)
        {
            hits.Clear();
            CollectRange(0, center, radius, hits);
            if (hits.Count() >= k) { break; }
            if (radius > (static_cast<SizeType>(-1) >> 2)) { break; }
            radius = radius == 0 ? 1 : radius * 2;
        }

        MetricDetail::SortHits(hits);
        if (hits.Count() >= k)
        {
            // 用第 k 个（0 基 k−1）的距离重查一次，确保「同距离的其它元素」也被收进来
            const SizeType boundary = hits[k - 1].Distance;
            hits.Clear();
            CollectRange(0, center, boundary, hits);
            MetricDetail::SortHits(hits);
        }
        MetricDetail::Trim(hits, k);
        return hits;
    }

    /// <summary>函数 <c>Stats</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline MetricIndexStats BkTree::Stats() const
    {
        MetricIndexStats stats;
        stats.Count = count;
        stats.NodeCount = nodes.Count();
        stats.DistanceCalls = distanceCalls;

        // 树高：沿「第一个子节点」走到底（BK 树的深度上界）
        SizeType height = count == 0 ? 0 : 1;
        SizeType cursor = 0;
        while (count > 0 && !nodes[cursor].Children.IsEmpty())
        {
            cursor = nodes[cursor].Children[0];
            ++height;
        }
        stats.Height = height;
        return stats;
    }

    /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void BkTree::Clear()
    {
        nodes.Clear();
        count = 0;
        distanceCalls = 0;
    }

    // ------------------------------------------------------------------------
    //  VP 树实现
    // ------------------------------------------------------------------------

    /// <summary>函数 <c>Build</c>：按参数完成对应操作。</summary>
    /// <param name="elements">输入参数 <c>elements</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool VpTree::Build(const Collections::List<SizeType>& elements)
    {
        if (!distanceFunction || elements.IsEmpty()) { return false; }

        nodes.Clear();
        count = 0;
        distanceCalls = 0;

        Collections::List<SizeType> working = elements;
        root = BuildSubtree(working, 0, working.Count());
        count = elements.Count();
        return true;
    }

    /// <summary>函数 <c>BuildSubtree</c>：按参数完成对应操作。</summary>
    /// <param name="elements">输入参数 <c>elements</c>。</param>
    /// <param name="begin">输入参数 <c>begin</c>。</param>
    /// <param name="end">输入参数 <c>end</c>。</param>
    /// <returns>操作结果。</returns>
    inline SizeType VpTree::BuildSubtree(Collections::List<SizeType>& elements,
                                         SizeType begin, SizeType end)
    {
        if (begin >= end) { return static_cast<SizeType>(-1); }

        const SizeType vantage = elements[begin];
        const SizeType nodeIndex = nodes.Count();
        Node fresh;
        fresh.Vantage = vantage;
        nodes.Add(fresh);

        if (end - begin == 1) { return nodeIndex; }

        // 算出到优势点的距离，按中位数二分
        const SizeType span = end - begin - 1;
        Collections::List<SizeType> distances;
        distances.Resize(span, 0);
        for (SizeType index = 0; index < span; ++index)
        {
            distances[index] = distanceFunction(elements[begin + 1 + index], vantage);
            ++distanceCalls;
        }

        // 复制一份排序后取中位数（不改动原来的距离-元素对应关系）
        Collections::List<SizeType> sorted = distances;
        sorted.Sort();
        const SizeType median = sorted[(span - 1) / 2];
        nodes[nodeIndex].Median = median;

        // 稳定地重新排列：距离 ≤ median 的放左边
        Collections::List<SizeType> ordered;
        ordered.Resize(span, 0);
        Collections::List<SizeType> reorderedDistances;
        reorderedDistances.Resize(span, 0);
        SizeType left = 0;
        SizeType right = span;
        for (SizeType index = 0; index < span; ++index)
        {
            if (distances[index] <= median)
            {
                ordered[left] = elements[begin + 1 + index];
                reorderedDistances[left] = distances[index];
                ++left;
            }
            else
            {
                --right;
                ordered[right] = elements[begin + 1 + index];
                reorderedDistances[right] = distances[index];
            }
        }
        for (SizeType index = 0; index < span; ++index)
        {
            elements[begin + 1 + index] = ordered[index];
        }

        const SizeType split = left > 0 ? left : 1;
        if (split > 0)
        {
            nodes[nodeIndex].Inner = BuildSubtree(elements, begin + 1, begin + 1 + split);
        }
        if (split < span)
        {
            nodes[nodeIndex].Outer = BuildSubtree(elements, begin + 1 + split, end);
        }
        return nodeIndex;
    }

    /// <summary>函数 <c>CollectRange</c>：按参数完成对应操作。</summary>
    /// <param name="node">输入参数 <c>node</c>。</param>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="radius">输入参数 <c>radius</c>。</param>
    /// <param name="hits">输入参数 <c>hits</c>。</param>
    /// <returns>操作结果。</returns>
    inline void VpTree::CollectRange(SizeType node, SizeType center, SizeType radius,
                                     Collections::List<MetricHit>& hits) const
    {
        if (node == static_cast<SizeType>(-1)) { return; }

        const SizeType distance = distanceFunction(center, nodes[node].Vantage);
        ++distanceCalls;
        if (distance <= radius)
        {
            MetricHit hit;
            hit.Index = nodes[node].Vantage;
            hit.Distance = distance;
            hits.Add(hit);
        }

        // 内支可能含有命中：需要 |d − median| 与 radius 有交集，或者 d − radius ≤ median
        // 判据：进内支当 d − radius ≤ median
        // 进外支当 d + radius > median
        if (distance <= nodes[node].Median + radius)
        {
            CollectRange(nodes[node].Inner, center, radius, hits);
        }
        if (distance + radius > nodes[node].Median)
        {
            CollectRange(nodes[node].Outer, center, radius, hits);
        }
    }

    /// <summary>函数 <c>SearchRange</c>：按参数完成对应操作。</summary>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="radius">输入参数 <c>radius</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<MetricHit> VpTree::SearchRange(
        SizeType center, SizeType radius) const
    {
        Collections::List<MetricHit> hits;
        if (!distanceFunction || count == 0 || root == static_cast<SizeType>(-1))
        {
            return hits;
        }
        CollectRange(root, center, radius, hits);
        MetricDetail::SortHits(hits);
        return hits;
    }

    /// <summary>函数 <c>Nearest</c>：按参数完成对应操作。</summary>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="k">输入参数 <c>k</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<MetricHit> VpTree::Nearest(SizeType center, SizeType k) const
    {
        Collections::List<MetricHit> hits;
        if (!distanceFunction || count == 0 || k == 0) { return hits; }

        if (root == static_cast<SizeType>(-1)) { return hits; }

        SizeType radius = 0;
        while (true)
        {
            hits.Clear();
            CollectRange(root, center, radius, hits);
            if (hits.Count() >= k) { break; }
            if (radius > (static_cast<SizeType>(-1) >> 2)) { break; }
            radius = radius == 0 ? 1 : radius * 2;
        }

        MetricDetail::SortHits(hits);
        if (hits.Count() >= k)
        {
            const SizeType boundary = hits[k - 1].Distance;
            hits.Clear();
            CollectRange(root, center, boundary, hits);
            MetricDetail::SortHits(hits);
        }
        MetricDetail::Trim(hits, k);
        return hits;
    }

    /// <summary>函数 <c>Stats</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline MetricIndexStats VpTree::Stats() const
    {
        MetricIndexStats stats;
        stats.Count = count;
        stats.NodeCount = nodes.Count();
        stats.DistanceCalls = distanceCalls;

        // 树高：BFS 求最大深度
        if (nodes.IsEmpty() || root == static_cast<SizeType>(-1))
        {
            stats.Height = 0;
            return stats;
        }
        Collections::List<SizeType> frontier;
        frontier.Add(root);
        SizeType height = 0;
        while (!frontier.IsEmpty())
        {
            ++height;
            Collections::List<SizeType> next;
            for (SizeType index = 0; index < frontier.Count(); ++index)
            {
                const Node& node = nodes[frontier[index]];
                if (node.Inner != static_cast<SizeType>(-1)) { next.Add(node.Inner); }
                if (node.Outer != static_cast<SizeType>(-1)) { next.Add(node.Outer); }
            }
            frontier = next;
        }
        stats.Height = height;
        return stats;
    }

    /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void VpTree::Clear()
    {
        nodes.Clear();
        root = static_cast<SizeType>(-1);
        count = 0;
        distanceCalls = 0;
    }

    // ------------------------------------------------------------------------
    //  覆盖树实现
    // ------------------------------------------------------------------------

    /// <summary>函数 <c>Insert</c>：按参数完成对应操作。</summary>
    /// <param name="element">输入参数 <c>element</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool CoverTree::Insert(SizeType element)
    {
        if (!distanceFunction) { return false; }

        // 元素下标唯一（按 Level 0 判定：每个元素在最低层恰好出现一次）
        for (SizeType index = 0; index < nodes.Count(); ++index)
        {
            if (nodes[index].Element == element && nodes[index].Level == 0)
            {
                return false;
            }
        }

        if (count == 0)
        {
            Node fresh;
            fresh.Element = element;
            fresh.Level = 0;
            fresh.Cover = 1;
            root = nodes.Count();
            nodes.Add(fresh);
            ++count;
            return true;
        }

        // 覆盖树的标准插入（简化但保持「每个元素可达」这一硬性要求）：
        //
        // 从根出发，在每一层找一个「最近的、且距离 ≤ 该层覆盖半径」的节点作为
        // 候选父节点；若找不到则一路下降。最后把新节点挂在候选父节点下。
        //
        // 旧实现有一个致命缺陷：它在下降时只沿「最近的子节点」走，而
        // bestParent 只在 distance <= cover 时更新 —— 一旦沿链下降到最后都没有
        // 满足条件的节点，bestParent 会停在某个更上层的节点，但那个节点与
        // 新元素的距离可能远大于它的 cover，于是新元素实际上**不可达**：
        // 查询时从根到它的路径被剪枝全部切断，它就永远查不到。
        // 实测症状：30 个元素里只有 1 个能被查到，height 恒为 1。
        //
        // 正确做法：只要候选父节点「覆盖不到」新元素，就把它的 cover 扩大
        // 到实际距离（这是「覆盖」的定义允许的：cover 是上界，不是精确半径），
        // 从而保证新元素一定可达。代价是剪枝变弱，但正确性优先。
        SizeType cursor = root;
        while (true)
        {
            const SizeType distance = distanceFunction(element, nodes[cursor].Element);
            ++distanceCalls;

            // 该节点能否直接覆盖新元素？不能就扩大它的 cover。
            if (distance > nodes[cursor].Cover)
            {
                nodes[cursor].Cover = distance;
            }

            // 找最近的子节点继续下降（若有更近的祖先就挂在那里）
            SizeType nextNode = static_cast<SizeType>(-1);
            SizeType nextDistance = 0;
            for (SizeType index = 0; index < nodes[cursor].Children.Count(); ++index)
            {
                const SizeType child = nodes[cursor].Children[index];
                const SizeType childDistance =
                    distanceFunction(element, nodes[child].Element);
                ++distanceCalls;
                if (nextNode == static_cast<SizeType>(-1) || childDistance < nextDistance)
                {
                    nextNode = child;
                    nextDistance = childDistance;
                }
            }

            // 没有子节点，或最近子节点比当前节点更远 —— 就挂在当前节点下
            if (nextNode == static_cast<SizeType>(-1) || nextDistance >= distance)
            {
                Node fresh;
                fresh.Element = element;
                fresh.Level = nodes[cursor].Level + 1;
                fresh.Cover = distance;
                const SizeType inserted = nodes.Count();
                nodes.Add(fresh);
                nodes[cursor].Children.Add(inserted);
                ++count;
                return true;
            }
            cursor = nextNode;
        }
    }

    /// <summary>函数 <c>CollectRange</c>：按参数完成对应操作。</summary>
    /// <param name="node">输入参数 <c>node</c>。</param>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="radius">输入参数 <c>radius</c>。</param>
    /// <param name="hits">输入参数 <c>hits</c>。</param>
    /// <param name="visited">输入参数 <c>visited</c>。</param>
    /// <returns>操作结果。</returns>
    inline void CoverTree::CollectRange(SizeType node, SizeType center, SizeType radius,
                                        Collections::List<MetricHit>& hits,
                                        Collections::List<bool>& visited) const
    {
        if (node == static_cast<SizeType>(-1)) { return; }

        const SizeType distance = distanceFunction(center, nodes[node].Element);
        ++distanceCalls;

        // 覆盖树里同一元素可在多层出现，用 visited 去重
        const SizeType element = nodes[node].Element;
        if (element >= visited.Count()) { visited.Resize(element + 1, false); }
        if (!visited[element])
        {
            visited[element] = true;
            if (distance <= radius)
            {
                MetricHit hit;
                hit.Index = element;
                hit.Distance = distance;
                hits.Add(hit);
            }
        }

        // 下降判据必须来自「子树里可能有多远」：
        //   * 本节点的 cover 是它到其子树元素的**距离上界**；
        //   * 若 d(center, node) − radius > cover，则子树里任何元素
        //     到 center 的距离都 ≥ d − cover > radius，可以整枝剪掉。
        // 这一条是覆盖树剪枝的全部内容；写成别的形式（例如用子节点的 cover）
        // 会剪错 —— 子节点的 cover 是「从子节点出发」的上界，不能直接套在
        // center 上。
        const SizeType cover = nodes[node].Cover;
        if (distance > radius && distance - radius > cover) { return; }

        for (SizeType index = 0; index < nodes[node].Children.Count(); ++index)
        {
            CollectRange(nodes[node].Children[index], center, radius, hits, visited);
        }
    }

    /// <summary>函数 <c>SearchRange</c>：按参数完成对应操作。</summary>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="radius">输入参数 <c>radius</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<MetricHit> CoverTree::SearchRange(
        SizeType center, SizeType radius) const
    {
        Collections::List<MetricHit> hits;
        if (!distanceFunction || count == 0 || root == static_cast<SizeType>(-1))
        {
            return hits;
        }
        Collections::List<bool> visited;
        CollectRange(root, center, radius, hits, visited);
        MetricDetail::SortHits(hits);
        return hits;
    }

    /// <summary>函数 <c>Nearest</c>：按参数完成对应操作。</summary>
    /// <param name="center">输入参数 <c>center</c>。</param>
    /// <param name="k">输入参数 <c>k</c>。</param>
    /// <returns>操作结果。</returns>
    inline Collections::List<MetricHit> CoverTree::Nearest(SizeType center, SizeType k) const
    {
        Collections::List<MetricHit> hits;
        if (!distanceFunction || count == 0 || k == 0) { return hits; }
        if (root == static_cast<SizeType>(-1)) { return hits; }

        SizeType radius = 0;
        while (true)
        {
            hits.Clear();
            Collections::List<bool> visited;
            CollectRange(root, center, radius, hits, visited);
            if (hits.Count() >= k) { break; }
            if (radius > (static_cast<SizeType>(-1) >> 2)) { break; }
            radius = radius == 0 ? 1 : radius * 2;
        }

        MetricDetail::SortHits(hits);
        if (hits.Count() >= k)
        {
            const SizeType boundary = hits[k - 1].Distance;
            hits.Clear();
            Collections::List<bool> visited;
            CollectRange(root, center, boundary, hits, visited);
            MetricDetail::SortHits(hits);
        }
        MetricDetail::Trim(hits, k);
        return hits;
    }

    /// <summary>函数 <c>Stats</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline MetricIndexStats CoverTree::Stats() const
    {
        MetricIndexStats stats;
        stats.Count = count;
        stats.NodeCount = nodes.Count();
        stats.DistanceCalls = distanceCalls;
        SizeType height = 0;
        for (SizeType index = 0; index < nodes.Count(); ++index)
        {
            if (nodes[index].Level + 1 > height) { height = nodes[index].Level + 1; }
        }
        stats.Height = height;
        return stats;
    }

    /// <summary>函数 <c>Clear</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void CoverTree::Clear()
    {
        nodes.Clear();
        root = static_cast<SizeType>(-1);
        count = 0;
        distanceCalls = 0;
    }

} // namespace ASL::Algorithms
