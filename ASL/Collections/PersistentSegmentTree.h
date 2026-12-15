#pragma once

// ============================================================================
//  ASL/Collections/PersistentSegmentTree.h
//  持久化线段树（主席树）：点更新产生新版本，历史版本仍可查询
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/SegmentTree.h 的 Build / Set / Query 是单一可变结构：一次更新
//  会覆盖旧值。这里补的是"函数式"语义——每次点更新只复制从根到叶的一条链
//  （O(log n) 个节点），旧版本整棵树保持不变，可以用版本号回溯任意历史快照。
//  这是可持久化数据结构、区间第 k 小、时序区间统计的基础。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 节点池用 std::vector + 下标引用，避免 unique_ptr 树深拷贝；
//  * 每个节点保存子树区间和；Build 生成版本 0；Update(base, ...) 从 base 的
//    根节点出发复制路径，未触及的子树直接共享；
//  * 求和类型 T 用模板，支持负数与任意可加类型。
//
//  边界
//  --------------------------------------------------------------------------
//  空数组 Build 得到只有版本 0 的空树，任何 Update / Query 都返回 false 或 0；
//  越界版本号、越界下标、left > right 的区间都由调用方返回值体现，不抛异常。
// ============================================================================

#include "../Core/Types.h"
#include "List.h"

#include <vector>

namespace ASL::Collections
{
    /// <summary>持久化线段树：点更新生成新版本，可查询任意历史版本区间和。</summary>
    /// <typeparam name="T">区间和类型，需可默认构造、可加。</typeparam>
    template <typename T>
    class PersistentSegmentTree final
    {
    private:
        /// <summary>线段树节点：左右子节点下标与子树和。</summary>
        struct Node
        {
            /// <summary>左子节点下标，0 表示空。</summary>
            SizeType Left = 0;
            /// <summary>右子节点下标，0 表示空。</summary>
            SizeType Right = 0;
            /// <summary>子树区间和。</summary>
            T Sum{};
        };

        /// <summary>节点池，下标 0 保留为空节点哨兵。</summary>
        std::vector<Node> pool_;
        /// <summary>每个版本的根节点下标。</summary>
        std::vector<SizeType> roots_;
        /// <summary>元素个数。</summary>
        SizeType length_ = 0;

        /// <summary>递归建树，返回新节点下标。</summary>
        /// <param name="first">首元素迭代器。</param>
        /// <param name="lo">区间左端（含）。</param>
        /// <param name="hi">区间右端（含）。</param>
        /// <returns>子树根节点在节点池中的下标。</returns>
        template <typename Iterator>
        SizeType BuildNode(Iterator first, SizeType lo, SizeType hi)
        {
            const SizeType index = pool_.size();
            pool_.push_back(Node());
            if (lo == hi)
            {
                pool_[index].Sum = static_cast<T>(*(first + static_cast<Pointer>(lo)));
                return index;
            }
            const SizeType mid = lo + (hi - lo) / 2;
            const SizeType left = BuildNode(first, lo, mid);
            const SizeType right = BuildNode(first, mid + 1, hi);
            pool_[index].Left = left;
            pool_[index].Right = right;
            pool_[index].Sum = pool_[left].Sum + pool_[right].Sum;
            return index;
        }

        /// <summary>沿 base 根到叶复制一条链并更新某点，返回新根下标。</summary>
        /// <param name="baseNode">base 版本当前节点下标。</param>
        /// <param name="lo">当前区间左端。</param>
        /// <param name="hi">当前区间右端。</param>
        /// <param name="index">待更新元素下标。</param>
        /// <param name="value">新值。</param>
        /// <returns>新子树根下标。</returns>
        SizeType UpdateNode(SizeType baseNode, SizeType lo, SizeType hi,
                            SizeType index, const T& value)
        {
            const SizeType copy = pool_.size();
            pool_.push_back(pool_[baseNode]);
            if (lo == hi)
            {
                pool_[copy].Sum = value;
                return copy;
            }
            const SizeType mid = lo + (hi - lo) / 2;
            if (index <= mid)
            {
                const SizeType child = UpdateNode(pool_[baseNode].Left, lo, mid, index, value);
                pool_[copy].Left = child;
            }
            else
            {
                const SizeType child = UpdateNode(pool_[baseNode].Right, mid + 1, hi, index, value);
                pool_[copy].Right = child;
            }
            pool_[copy].Sum = pool_[pool_[copy].Left].Sum + pool_[pool_[copy].Right].Sum;
            return copy;
        }

        /// <summary>查询某节点子树在闭区间 [lo,hi] 上的和。</summary>
        /// <param name="node">节点下标。</param>
        /// <param name="lo">节点区间左端。</param>
        /// <param name="hi">节点区间右端。</param>
        /// <param name="queryLo">查询左端。</param>
        /// <param name="queryHi">查询右端。</param>
        /// <returns>区间和。</returns>
        [[nodiscard]] T QueryNode(SizeType node, SizeType lo, SizeType hi,
                                  SizeType queryLo, SizeType queryHi) const
        {
            if (queryLo <= lo && hi <= queryHi)
            {
                return pool_[node].Sum;
            }
            const SizeType mid = lo + (hi - lo) / 2;
            T result{};
            if (queryLo <= mid)
            {
                result = result + QueryNode(pool_[node].Left, lo, mid, queryLo, queryHi);
            }
            if (queryHi > mid)
            {
                result = result + QueryNode(pool_[node].Right, mid + 1, hi, queryLo, queryHi);
            }
            return result;
        }

    public:
        /// <summary>从一段元素建树，生成版本 0。</summary>
        /// <typeparam name="Iterator">随机访问迭代器类型。</typeparam>
        /// <param name="first">首元素。</param>
        /// <param name="last">尾后元素。</param>
        template <typename Iterator>
        void Build(Iterator first, Iterator last)
        {
            pool_.clear();
            roots_.clear();
            pool_.push_back(Node());   // 哨兵
            length_ = static_cast<SizeType>(last - first);
            if (length_ == 0)
            {
                return;
            }
            roots_.push_back(BuildNode(first, 0, length_ - 1));
        }

        /// <summary>基于指定版本做点更新，产生一个新版本。</summary>
        /// <param name="baseVersion">源版本号。</param>
        /// <param name="index">待更新元素下标。</param>
        /// <param name="value">新值。</param>
        /// <returns>新版本号；参数非法时返回当前版本数（表示未产生新版本）。</returns>
        SizeType Update(SizeType baseVersion, SizeType index, const T& value)
        {
            if (length_ == 0 || baseVersion >= roots_.size() || index >= length_)
            {
                return roots_.size();
            }
            const SizeType newRoot = UpdateNode(roots_[baseVersion], 0, length_ - 1, index, value);
            roots_.push_back(newRoot);
            return roots_.size() - 1;
        }

        /// <summary>查询指定版本在闭区间 [left,right] 上的和。</summary>
        /// <param name="version">版本号。</param>
        /// <param name="left">左端（含）。</param>
        /// <param name="right">右端（含）。</param>
        /// <param name="output">区间和。</param>
        /// <returns>版本合法且区间有效返回 true。</returns>
        bool Query(SizeType version, SizeType left, SizeType right, T& output) const
        {
            output = T{};
            if (length_ == 0 || version >= roots_.size() || left > right || right >= length_)
            {
                return false;
            }
            output = QueryNode(roots_[version], 0, length_ - 1, left, right);
            return true;
        }

        /// <summary>查询某版本整段和。</summary>
        /// <param name="version">版本号。</param>
        /// <returns>整段和；版本非法返回零值。</returns>
        [[nodiscard]] T QueryAll(SizeType version) const
        {
            if (length_ == 0 || version >= roots_.size())
            {
                return T{};
            }
            return pool_[roots_[version]].Sum;
        }

        /// <summary>版本数量（含版本 0）。</summary>
        /// <returns>当前版本数。</returns>
        [[nodiscard]] SizeType VersionCount() const noexcept
        {
            return roots_.size();
        }

        /// <summary>元素个数。</summary>
        /// <returns>建树时元素数量。</returns>
        [[nodiscard]] SizeType Length() const noexcept
        {
            return length_;
        }
    };
}  // namespace ASL::Collections
