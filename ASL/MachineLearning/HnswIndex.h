#pragma once

// ============================================================================
//  ASL/MachineLearning/HnswIndex.h
//  HNSW 近似最近邻：分层可导航小世界图
//
//  背景
//  --------------------------------------------------------------------------
//  HNSW 把向量组织成多层邻近图：上层稀疏用于快速跳转，第 0 层密集用于精细
//  搜索。插入时随机分配层数，从顶层贪心下降，在每层用宽度 efConstruction 的
//  束搜索选邻居并连边；查询同理，在第 0 层用 efSearch 收集候选并取前 k。
//  本实现面向中小规模（万级）内存索引，距离为欧氏距离平方。
//
//  规则与边界
//  --------------------------------------------------------------------------
//  * 所有向量维度必须一致；非有限值或维度不符的 Add 返回 false；
//  * 不支持删除/更新；同一向量可重复加入（会得到不同 ID）；
//  * k==0 或空索引返回空结果；k 大于元素数时返回全部可达候选；
//  * 随机层数由固定种子 SplitMix64 生成，同一插入序列结果确定；
//  * 邻居选择采用「最近的 M 个」，未使用启发式多样性选择；对聚类数据
//    仍能获得高召回，文档同时给出参数含义。
//
//  复杂度
//  --------------------------------------------------------------------------
//  构建期望 O(N log N)；查询期望 O(log N) 层跳转 + O(efSearch) 距离计算。
// ============================================================================

#include "../Core/Types.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <limits>
#include <queue>
#include <utility>
#include <vector>

namespace ASL::MachineLearning
{
    /// <summary>HNSW 索引。</summary>
    class HnswIndex final
    {
    public:
        /// <summary>构造；maxConnections 建议 8..32。</summary>
        HnswIndex(SizeType dimensions, SizeType maxConnections = 16,
                  SizeType efConstruction = 200, UInt64 seed = 0x484E5357ull)
            : dimensions_(dimensions),
              maxConnections_(std::max<SizeType>(maxConnections, 2)),
              maxConnections0_(std::max<SizeType>(maxConnections, 2) * 2),
              efConstruction_(std::max<SizeType>(efConstruction, 4)),
              efSearch_(std::max<SizeType>(efConstruction / 4, 8)),
              random_(seed)
        {
            levelFactor_ = 1.0 / std::log(static_cast<Float64>(maxConnections_));
        }

        /// <summary>设置查询束宽（越大越准、越慢）。</summary>
        void SetEfSearch(SizeType efSearch) noexcept
        {
            efSearch_ = std::max<SizeType>(efSearch, 1);
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Size() const noexcept { return nodes_.size(); }

        /// <summary>维度。</summary>
        [[nodiscard]] SizeType Dimensions() const noexcept { return dimensions_; }

        /// <summary>加入一个向量。</summary>
        bool Add(const std::vector<Float64>& values)
        {
            if (values.size() != dimensions_)
            {
                return false;
            }
            for (const Float64 value : values)
            {
                if (!std::isfinite(value))
                {
                    return false;
                }
            }
            const SizeType index = nodes_.size();
            Node node;
            node.Values = values;
            const Int32 level = RandomLevel();
            node.Links.resize(static_cast<SizeType>(level) + 1);
            nodes_.push_back(std::move(node));
            if (index == 0)
            {
                entry_ = 0;
                maxLevel_ = level;
                return true;
            }

            SizeType current = entry_;
            for (Int32 layer = maxLevel_; layer > level; --layer)
            {
                greedyDescend(values, current, layer);
            }
            const Int32 top = std::min(level, maxLevel_);
            for (Int32 layer = top; layer >= 0; --layer)
            {
                const std::vector<SizeType> candidates = SearchLayer(
                    values, {current}, efConstruction_, layer);
                const SizeType limit = std::min(
                    maxConnections_, candidates.size());
                std::vector<SizeType> selected(candidates.begin(),
                                               candidates.begin()
                                                   + static_cast<std::ptrdiff_t>(limit));
                nodes_[index].Links[static_cast<SizeType>(layer)] = selected;
                for (const SizeType neighbor : selected)
                {
                    std::vector<SizeType>& links =
                        nodes_[neighbor].Links[static_cast<SizeType>(layer)];
                    if (std::find(links.begin(), links.end(), index)
                        == links.end())
                    {
                        links.push_back(index);
                        Prune(neighbor, static_cast<SizeType>(layer));
                    }
                }
                if (!candidates.empty())
                {
                    current = candidates.front();
                }
            }
            if (level > maxLevel_)
            {
                maxLevel_ = level;
                entry_ = index;
            }
            return true;
        }

        /// <summary>查询最近的 k 个 ID（按距离升序）。</summary>
        [[nodiscard]] std::vector<SizeType> Search(
            const std::vector<Float64>& query, SizeType k) const
        {
            if (nodes_.empty() || k == 0 || query.size() != dimensions_)
            {
                return {};
            }
            for (const Float64 value : query)
            {
                if (!std::isfinite(value))
                {
                    return {};
                }
            }
            SizeType current = entry_;
            for (Int32 layer = maxLevel_; layer > 0; --layer)
            {
                greedyDescend(query, current, layer);
            }
            const SizeType width = std::max(efSearch_, k);
            const std::vector<SizeType> candidates = SearchLayer(
                query, {current}, width, 0);
            const SizeType limit = std::min(k, candidates.size());
            return std::vector<SizeType>(
                candidates.begin(),
                candidates.begin() + static_cast<std::ptrdiff_t>(limit));
        }

    private:
        /// <summary>节点。</summary>
        struct Node final
        {
            /// <summary>字段 <c>Values</c>：保存所属类型的状态。</summary>
            std::vector<Float64> Values;
            /// <summary>字段 <c>Links</c>：保存所属类型的状态。</summary>
            std::vector<std::vector<SizeType>> Links;
        };

        /// <summary>别名 <c>Scored</c>：等价于声明中的目标类型。</summary>
        using Scored = std::pair<Float64, SizeType>;

        /// <summary>欧氏距离平方。</summary>
        [[nodiscard]] Float64 Distance(const std::vector<Float64>& left,
                                       const Node& right) const noexcept
        {
            Float64 sum = 0.0;
            for (SizeType index = 0; index < dimensions_; ++index)
            {
                const Float64 delta = left[index] - right.Values[index];
                sum += delta * delta;
            }
            return sum;
        }

        /// <summary>两个节点之间的距离平方。</summary>
        [[nodiscard]] Float64 Distance(SizeType left, SizeType right) const noexcept
        {
            return Distance(nodes_[left].Values, nodes_[right]);
        }

        /// <summary>随机层数。</summary>
        [[nodiscard]] Int32 RandomLevel() noexcept
        {
            const Float64 uniform = Uniform();
            const double level = -std::log(uniform) * levelFactor_;
            if (level >= 32.0)
            {
                return 32;
            }
            return static_cast<Int32>(level);
        }

        /// <summary>均匀分布 (0,1)。</summary>
        [[nodiscard]] Float64 Uniform() noexcept
        {
            random_ += 0x9E3779B97F4A7C15ull;
            UInt64 value = random_;
            value = (value ^ (value >> 30)) * 0xBF58476D1CE4E5B9ull;
            value = (value ^ (value >> 27)) * 0x94D049BB133111EBull;
            value ^= value >> 31;
            return (static_cast<Float64>(value >> 11) + 0.5)
                   * (1.0 / 9007199254740992.0);
        }

        /// <summary>贪心下降一层。</summary>
        void greedyDescend(const std::vector<Float64>& query, SizeType& current,
                           Int32 layer) const
        {
            if (static_cast<SizeType>(layer) >= nodes_[current].Links.size())
            {
                return;
            }
            bool improved = true;
            while (improved)
            {
                improved = false;
                const std::vector<SizeType>& links =
                    nodes_[current].Links[static_cast<SizeType>(layer)];
                for (const SizeType neighbor : links)
                {
                    if (Distance(query, nodes_[neighbor])
                        < Distance(query, nodes_[current]))
                    {
                        current = neighbor;
                        improved = true;
                    }
                }
            }
        }

        /// <summary>第 layer 层的束搜索，返回按距离升序的候选。</summary>
        [[nodiscard]] std::vector<SizeType> SearchLayer(
            const std::vector<Float64>& query,
            const std::vector<SizeType>& entries, SizeType width,
            Int32 layer) const
        {
            std::priority_queue<Scored, std::vector<Scored>, std::greater<Scored>>
                candidates;
            std::priority_queue<Scored> results;
            std::vector<UInt8> visited(nodes_.size(), 0);
            for (const SizeType entry : entries)
            {
                if (entry >= nodes_.size() || visited[entry] != 0)
                {
                    continue;
                }
                visited[entry] = 1;
                const Float64 distance = Distance(query, nodes_[entry]);
                candidates.emplace(distance, entry);
                results.emplace(distance, entry);
            }
            while (!candidates.empty())
            {
                const Scored current = candidates.top();
                candidates.pop();
                if (results.size() >= width
                    && current.first > results.top().first)
                {
                    break;
                }
                if (static_cast<SizeType>(layer) >= nodes_[current.second].Links.size())
                {
                    continue;
                }
                for (const SizeType neighbor :
                     nodes_[current.second].Links[static_cast<SizeType>(layer)])
                {
                    if (visited[neighbor] != 0)
                    {
                        continue;
                    }
                    visited[neighbor] = 1;
                    const Float64 distance = Distance(query, nodes_[neighbor]);
                    if (results.size() < width || distance < results.top().first)
                    {
                        candidates.emplace(distance, neighbor);
                        results.emplace(distance, neighbor);
                        if (results.size() > width)
                        {
                            results.pop();
                        }
                    }
                }
            }
            std::vector<SizeType> ordered;
            ordered.reserve(results.size());
            while (!results.empty())
            {
                ordered.push_back(results.top().second);
                results.pop();
            }
            std::reverse(ordered.begin(), ordered.end());
            return ordered;
        }

        /// <summary>裁剪邻居列表到上限（按到 node 的距离）。</summary>
        void Prune(SizeType node, SizeType layer)
        {
            std::vector<SizeType>& links = nodes_[node].Links[layer];
            const SizeType limit =
                (layer == 0) ? maxConnections0_ : maxConnections_;
            if (links.size() <= limit)
            {
                return;
            }
            std::sort(links.begin(), links.end(),
                      [&](SizeType left, SizeType right)
                      {
                          return Distance(node, left) < Distance(node, right);
                      });
            links.resize(limit);
        }

        std::vector<Node> nodes_;
        SizeType dimensions_ = 0;
        SizeType maxConnections_ = 16;
        SizeType maxConnections0_ = 32;
        SizeType efConstruction_ = 200;
        SizeType efSearch_ = 50;
        Float64 levelFactor_ = 0.36;
        UInt64 random_ = 0x484E5357ull;
        SizeType entry_ = 0;
        Int32 maxLevel_ = 0;
    };
}  // namespace ASL::MachineLearning
