#pragma once

// ============================================================================
//  ASL/Algorithms/HeavyLightDecomposition.h
//  树链剖分：路径和 / 子树和 / 单点增量（平坦数组 + Fenwick）
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  `BinaryLifting` 只回答祖先关系，不能做带权路径聚合。树链剖分把任意路径
//  拆成 O(log n) 段连续区间，配合 Fenwick 得到 O(log² n) 的路径和；同一套
//  重链优先的 DFS 序还让子树天然对应一段连续区间，子树和同样是 O(log n)。
//  核心图算法没有这一层，本文件补上。
//
//  存储与复杂度
//  --------------------------------------------------------------------------
//  * 子节点用 CSR（childStart + children）平坦存放，避免每节点一个 vector；
//  * subtree / depth / head / position / rootOf 全部是平坦数组；
//  * Fenwick 按 position 1 基存放，Build 时 O(n) 直接构造；
//  * 路径和 O(log² n)，子树和 O(log n)，单点更新 O(log n)。
//
//  输入约定
//  --------------------------------------------------------------------------
//  * `parent[i]` 为父节点，根满足 `parent[root] == root`；允许森林；
//  * `weights` 可为空（等价全 0）；节点权值是 Int64，更新为增量；
//  * 父指针越界或成环时 Build 返回 false 并清空状态；
//  * 路径两端不在同一棵树时 PathSum 返回 false，不写 sum。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Algorithms
{
    /// <summary>树链剖分（路径和 / 子树和 / 单点增量）。</summary>
    class HeavyLightDecomposition final
    {
    public:
        /// <summary>无效节点哨兵。</summary>
        static constexpr UInt32 None = 0xFFFFFFFFu;

        /// <summary>用父指针与节点权值构建。</summary>
        /// <param name="parent">父节点数组，根指向自己。</param>
        /// <param name="weights">节点权值；为空表示全 0。</param>
        /// <param name="count">节点数。</param>
        /// <returns>输入合法返回 true。</returns>
        bool Build(const UInt32* parent, const Int64* weights, SizeType count)
        {
            Clear();
            if (parent == nullptr || count == 0 || count > static_cast<SizeType>(None))
            {
                return false;
            }
            for (SizeType i = 0; i < count; ++i)
            {
                if (parent[i] >= count)
                {
                    return false;
                }
            }
            parent_.assign(parent, parent + count);

            // 1) 三色标记求深度、根与父子树大小所需的处理顺序。
            std::vector<UInt8> state(count, 0);
            std::vector<UInt32> path;
            path.reserve(count);
            depth_.assign(count, 0);
            rootOf_.assign(count, 0);
            std::vector<UInt32> order;
            order.reserve(count);
            for (SizeType start = 0; start < count; ++start)
            {
                if (state[start] == 2)
                {
                    continue;
                }
                path.clear();
                UInt32 node = static_cast<UInt32>(start);
                while (state[node] == 0)
                {
                    state[node] = 1;
                    path.push_back(node);
                    if (parent[node] == node)
                    {
                        break;
                    }
                    node = parent[node];
                }
                if (state[node] == 1 && parent[node] != node)
                {
                    Clear();
                    return false;   // 环
                }
                const UInt32 root = (state[node] == 2) ? rootOf_[node] : node;
                while (!path.empty())
                {
                    const UInt32 current = path.back();
                    path.pop_back();
                    depth_[current] = (parent[current] == current)
                        ? 0
                        : depth_[parent[current]] + 1;
                    rootOf_[current] = root;
                    state[current] = 2;
                    order.push_back(current);
                }
            }

            // 2) CSR 子节点表。
            childStart_.assign(count + 1, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                if (parent[i] != i)
                {
                    ++childStart_[parent[i] + 1];
                }
            }
            for (SizeType i = 1; i <= count; ++i)
            {
                childStart_[i] += childStart_[i - 1];
            }
            children_.assign(childStart_[count], 0);
            std::vector<SizeType> cursor(childStart_.begin(), childStart_.end() - 1);
            for (SizeType i = 0; i < count; ++i)
            {
                if (parent[i] != i)
                {
                    children_[cursor[parent[i]]++] = static_cast<UInt32>(i);
                }
            }

            // 3) 逆后序累加子树大小并选重儿子。
            subtree_.assign(count, 1);
            heavy_.assign(count, None);
            for (SizeType index = order.size(); index-- > 0; )
            {
                const UInt32 node = order[index];
                const UInt32 up = parent[node];
                if (up == node)
                {
                    continue;
                }
                subtree_[up] += subtree_[node];
                if (heavy_[up] == None || subtree_[node] > subtree_[heavy_[up]])
                {
                    heavy_[up] = node;
                }
            }

            // 4) 重链优先 DFS 序：每条重链连续，子树连续。
            position_.assign(count, 0);
            head_.assign(count, 0);
            std::vector<std::pair<UInt32, UInt32>> stack;
            SizeType nextPosition = 0;
            for (SizeType i = 0; i < count; ++i)
            {
                if (parent[i] != i)
                {
                    continue;
                }
                stack.emplace_back(static_cast<UInt32>(i), static_cast<UInt32>(i));
                while (!stack.empty())
                {
                    const UInt32 chainHead = stack.back().second;
                    UInt32 node = stack.back().first;
                    stack.pop_back();
                    while (node != None)
                    {
                        position_[node] = nextPosition++;
                        head_[node] = chainHead;
                        // 轻儿子各自开新链；重儿子继续沿用当前链。
                        const SizeType begin = childStart_[node];
                        const SizeType end = childStart_[node + 1];
                        for (SizeType k = begin; k < end; ++k)
                        {
                            const UInt32 child = children_[k];
                            if (child != heavy_[node])
                            {
                                stack.emplace_back(child, child);
                            }
                        }
                        node = heavy_[node];
                    }
                }
            }

            // 5) O(n) 构造 Fenwick：先按 position 写入，再向上合并。
            bit_.assign(count + 1, 0);
            for (SizeType i = 0; i < count; ++i)
            {
                bit_[position_[i] + 1] = (weights == nullptr) ? 0 : weights[i];
            }
            for (SizeType i = 1; i <= count; ++i)
            {
                const SizeType parentIndex = i + (i & (~i + 1));
                if (parentIndex <= count)
                {
                    bit_[parentIndex] += bit_[i];
                }
            }
            count_ = count;
            return true;
        }

        /// <summary>节点数；未构建返回 0。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>节点深度（根为 0）。</summary>
        [[nodiscard]] SizeType Depth(UInt32 node) const noexcept
        {
            return (node < count_) ? depth_[node] : ~static_cast<SizeType>(0);
        }

        /// <summary>节点权值增量更新。</summary>
        /// <param name="node">节点编号。</param>
        /// <param name="delta">增量。</param>
        /// <returns>节点合法返回 true。</returns>
        bool Update(UInt32 node, Int64 delta) noexcept
        {
            if (node >= count_)
            {
                return false;
            }
            AddAt(position_[node], delta);
            return true;
        }

        /// <summary>子树权值和。</summary>
        /// <param name="node">子树根。</param>
        /// <param name="sum">输出和。</param>
        /// <returns>节点合法返回 true。</returns>
        bool SubtreeSum(UInt32 node, Int64& sum) const noexcept
        {
            if (node >= count_)
            {
                return false;
            }
            const SizeType begin = position_[node];
            const SizeType end = begin + subtree_[node];
            sum = RangeSum(begin, end);
            return true;
        }

        /// <summary>树上路径权值和（含两端）。</summary>
        /// <param name="a">起点。</param>
        /// <param name="b">终点。</param>
        /// <param name="sum">输出和。</param>
        /// <returns>两端合法且在同一棵树返回 true。</returns>
        bool PathSum(UInt32 a, UInt32 b, Int64& sum) const noexcept
        {
            if (a >= count_ || b >= count_ || rootOf_[a] != rootOf_[b])
            {
                return false;
            }
            Int64 total = 0;
            while (head_[a] != head_[b])
            {
                if (depth_[head_[a]] < depth_[head_[b]])
                {
                    const UInt32 temporary = a;
                    a = b;
                    b = temporary;
                }
                const SizeType chainHead = head_[a];
                total += RangeSum(position_[chainHead], position_[a] + 1);
                a = parent_[chainHead];
            }
            if (depth_[a] > depth_[b])
            {
                const UInt32 temporary = a;
                a = b;
                b = temporary;
            }
            total += RangeSum(position_[a], position_[b] + 1);
            sum = total;
            return true;
        }

    private:
        /// <summary>清空全部状态。</summary>
        void Clear() noexcept
        {
            parent_.clear();
            depth_.clear();
            rootOf_.clear();
            childStart_.clear();
            children_.clear();
            subtree_.clear();
            heavy_.clear();
            position_.clear();
            head_.clear();
            bit_.clear();
            count_ = 0;
        }

        /// <summary>Fenwick 单点加（0 基位置）。</summary>
        void AddAt(SizeType position, Int64 delta) noexcept
        {
            for (SizeType index = position + 1; index <= count_; index += index & (~index + 1))
            {
                bit_[index] += delta;
            }
        }

        /// <summary>Fenwick 前缀和 [0, end)。</summary>
        [[nodiscard]] Int64 PrefixSum(SizeType end) const noexcept
        {
            Int64 total = 0;
            for (SizeType index = end; index > 0; index -= index & (~index + 1))
            {
                total += bit_[index];
            }
            return total;
        }

        /// <summary>Fenwick 区间和 [begin, end)。</summary>
        [[nodiscard]] Int64 RangeSum(SizeType begin, SizeType end) const noexcept
        {
            return PrefixSum(end) - PrefixSum(begin);
        }

        std::vector<UInt32> parent_;
        std::vector<SizeType> depth_;
        std::vector<UInt32> rootOf_;
        std::vector<SizeType> childStart_;
        std::vector<UInt32> children_;
        std::vector<SizeType> subtree_;
        std::vector<UInt32> heavy_;
        std::vector<SizeType> position_;
        std::vector<UInt32> head_;
        std::vector<Int64> bit_;
        SizeType count_ = 0;
    };
}  // namespace ASL::Algorithms
