#pragma once

// ============================================================================
//  ASL/Collections/PersistentStructures.h
//  持久化与可回滚结构：PersistentStack / PersistentTrie / PersistentUnionFind / RollbackUnionFind
//
//  为什么合并成一个文件
//  --------------------------------------------------------------------------
//  四种结构都保留历史版本：持久化栈/字典树用结构共享，并查集支持回滚。
//  共同前提是「不修改旧版本、路径复制 O(log n)」，合并后节点分配与版本快照的写法只有一份。
//  各类型的用途与约定见下方分节注释（保留自原文件）。
//  原文件名保留为转发头，既有 include 与测试无需改动。
// ============================================================================

#include "../Core/Types.h"

#include <vector>
#include <utility>

namespace ASL::Collections
{
    // ========================================================================
    //  //  ASL/Collections/PersistentStack.h
    //  //  持久化栈：每次 Push 产生新版本，旧版本保持不变
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/PersistentSegmentTree.h 是持久化线段树（按区间更新），
    //  //  Collections/MinMaxStack.h 是最值栈（可变）。持久化栈是更轻量的结构：
    //  //  每个版本只多一个节点并共享旧版本链，Push O(1)、Top/Count O(1)，
    //  //  用于回溯搜索的可撤销状态、函数式数据结构、版本化 DFS 路径。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 节点池存 (值, 前一个节点下标)；每个版本用一个根下标表示；
    //  //  * Push(from, value) 新建节点指向 from 的根，产生新版本；旧版本根不变；
    //  //  * 空版本用下标 0 表示（哨兵），Top/Count 沿链读取。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  版本下标从 0 开始（0 为空版本）；越界版本 Top 返回 false、Count 返回 0。
    // ========================================================================


    /// <summary>持久化栈：版本化、路径复制共享。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    template <typename T>
    class PersistentStack final
    {
    private:
        /// <summary>节点：值与前驱。</summary>
        struct Node
        {
            /// <summary>元素值。</summary>
            T Value{};
            /// <summary>前驱节点下标；0 表示链尾。</summary>
            SizeType Previous = 0;
            /// <summary>链长度（栈深）。</summary>
            SizeType Depth = 0;
        };

        /// <summary>节点池，下标 0 是空哨兵。</summary>
        std::vector<Node> nodes_;
        /// <summary>各版本根下标。</summary>
        std::vector<SizeType> versions_;

    public:
        /// <summary>构造：含一个空版本 0。</summary>
        PersistentStack()
        {
            nodes_.push_back(Node());   // 哨兵
            versions_.push_back(0);
        }

        /// <summary>从某版本压栈，返回新版本下标。</summary>
        /// <param name="fromVersion">源版本。</param>
        /// <param name="value">元素值。</param>
        /// <returns>新版本下标；源版本非法返回 npos。</returns>
        SizeType Push(SizeType fromVersion, const T& value)
        {
            if (fromVersion >= versions_.size())
            {
                return static_cast<SizeType>(-1);
            }
            Node node;
            node.Value = value;
            node.Previous = versions_[fromVersion];
            node.Depth = nodes_[node.Previous].Depth + 1;
            const SizeType index = nodes_.size();
            nodes_.push_back(node);
            versions_.push_back(index);
            return versions_.size() - 1;
        }

        /// <summary>读取某版本的栈顶。</summary>
        /// <param name="version">版本下标。</param>
        /// <param name="output">栈顶值。</param>
        /// <returns>版本合法且非空返回 true。</returns>
        bool Top(SizeType version, T& output) const
        {
            if (version >= versions_.size())
            {
                return false;
            }
            const SizeType root = versions_[version];
            if (root == 0)
            {
                return false;
            }
            output = nodes_[root].Value;
            return true;
        }

        /// <summary>某版本的栈深。</summary>
        /// <param name="version">版本下标。</param>
        /// <returns>栈深；非法版本返回 0。</returns>
        [[nodiscard]] SizeType Count(SizeType version) const
        {
            if (version >= versions_.size())
            {
                return 0;
            }
            return nodes_[versions_[version]].Depth;
        }

        /// <summary>版本数量（含空版本 0）。</summary>
        [[nodiscard]] SizeType VersionCount() const noexcept
        {
            return versions_.size();
        }

        /// <summary>节点池大小（用于共享率观察）。</summary>
        [[nodiscard]] SizeType NodeCount() const noexcept
        {
            return nodes_.size();
        }
    };

    // ========================================================================
    //  //  ASL/Collections/PersistentTrie.h
    //  //  持久化二进制 Trie：32 位键 -> Int64 值，路径复制共享
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/PersistentStack.h 是持久化栈（只能栈顶读写）；本文件补
    //  //  **按任意 32 位键读写**的持久化映射：每次 Set 只复制根到叶的一条路径
    //  //  （O(32) 节点），旧版本完全不变。用于回溯搜索的快照、函数式字典、
    //  //  可撤销的状态表。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 节点池存 (child[2], value)；下标 0 是空节点（两个孩子都指向 0）；
    //  //  * Set(fromVersion,key,value)：沿 31..0 位逐层克隆节点并接上新子树；
    //  //  * Get(version,key)：沿位路径走，遇 0 节点说明该键不存在。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  版本下标 0 是空版本；越界版本 Get 返回 false；值可为任意 Int64。
    // ========================================================================


    /// <summary>持久化二进制 Trie（UInt32 -> Int64）。</summary>
    class PersistentTrie final
    {
    private:
        /// <summary>Trie 节点。</summary>
        struct Node
        {
            /// <summary>两个孩子下标，0 表示空。</summary>
            SizeType Child[2] = {0, 0};
            /// <summary>键值（叶节点有效）。</summary>
            Int64 Value = 0;
        };

        /// <summary>节点池（下标 0 为空节点）。</summary>
        std::vector<Node> nodes_;
        /// <summary>各版本的根下标。</summary>
        std::vector<SizeType> versions_;

        /// <summary>克隆一个节点。</summary>
        /// <param name="index">源节点下标。</param>
        /// <returns>新节点下标。</returns>
        SizeType CloneNode(SizeType index)
        {
            nodes_.push_back(nodes_[index]);
            return nodes_.size() - 1;
        }

        /// <summary>递归克隆路径并写入值。</summary>
        /// <param name="node">当前节点。</param>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <param name="bit">当前位（31..0）。</param>
        /// <returns>克隆后的新节点下标。</returns>
        SizeType ClonePath(SizeType node, UInt32 key, Int64 value, Int32 bit)
        {
            const SizeType cloned = CloneNode(node);
            if (bit < 0)
            {
                nodes_[cloned].Value = value;
                return cloned;
            }
            const SizeType direction = (key >> bit) & 1u;
            const SizeType child = nodes_[node].Child[direction];
            const SizeType newChild = ClonePath(child, key, value, bit - 1);
            nodes_[cloned].Child[direction] = newChild;
            return cloned;
        }

    public:
        /// <summary>构造：含一个空版本。</summary>
        PersistentTrie()
        {
            nodes_.push_back(Node());   // 哨兵 0
            versions_.push_back(0);     // 空版本
        }

        /// <summary>设置键值，产生新版本。</summary>
        /// <param name="fromVersion">源版本。</param>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新版本下标；源版本非法返回 npos。</returns>
        SizeType Set(SizeType fromVersion, UInt32 key, Int64 value)
        {
            if (fromVersion >= versions_.size())
            {
                return static_cast<SizeType>(-1);
            }
            const SizeType newRoot = ClonePath(versions_[fromVersion], key, value, 31);
            versions_.push_back(newRoot);
            return versions_.size() - 1;
        }

        /// <summary>读取键值。</summary>
        /// <param name="version">版本下标。</param>
        /// <param name="key">键。</param>
        /// <param name="output">输出值。</param>
        /// <returns>键存在返回 true。</returns>
        [[nodiscard]] bool Get(SizeType version, UInt32 key, Int64& output) const
        {
            if (version >= versions_.size())
            {
                return false;
            }
            SizeType node = versions_[version];
            for (Int32 bit = 31; bit >= 0; --bit)
            {
                const SizeType direction = (key >> bit) & 1u;
                node = nodes_[node].Child[direction];
                if (node == 0)
                {
                    return false;
                }
            }
            output = nodes_[node].Value;
            return true;
        }

        /// <summary>版本数量（含空版本 0）。</summary>
        [[nodiscard]] SizeType VersionCount() const noexcept
        {
            return versions_.size();
        }

        /// <summary>节点池大小（用于观察共享率）。</summary>
        [[nodiscard]] SizeType NodeCount() const noexcept
        {
            return nodes_.size();
        }
    };

    // ========================================================================
    //  //  ASL/Collections/PersistentUnionFind.h
    //  //  可持久化并查集：Union 生成新版本，历史版本仍可查询连通性
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/DisjointSet.h 与 Algorithms/UnionFind.h 都是单一可变并查集。
    //  //  这里补的是函数式版本：每次 Merge 只复制被合并那条链的父指针（路径压缩会
    //  //  破坏历史，故用按大小合并、不加压缩），旧版本数组原样保留，可用版本号回溯。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 每个版本保存一份 parent/size 数组的快照；为控制内存，版本用共享的
    //  //    不可变数组 + 写时复制（每次 Merge 复制整份 parent，n 较小时足够）。
    //  //  * 查找用不带压缩的 while 循环，保证历史版本语义不变。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  下标越界 / 版本号越界返回 false；空集构造后版本 0 为恒等映射。
    // ========================================================================


    /// <summary>可持久化并查集：每次合并产生新版本，历史版本可查连通性。</summary>
    class PersistentUnionFind final
    {
    private:
        /// <summary>每个版本的 parent 数组（版本 0 为恒等）。</summary>
        std::vector<std::vector<SizeType>> parents_;
        /// <summary>每个版本的 size 数组。</summary>
        std::vector<std::vector<SizeType>> sizes_;
        /// <summary>元素数量。</summary>
        SizeType count_ = 0;

        /// <summary>不带路径压缩的查找（保持历史版本语义）。</summary>
        /// <param name="parent">父指针数组。</param>
        /// <param name="x">元素下标。</param>
        /// <returns>根下标。</returns>
        [[nodiscard]] static SizeType FindRoot(const std::vector<SizeType>& parent, SizeType x) noexcept
        {
            while (parent[x] != x)
            {
                x = parent[x];
            }
            return x;
        }

    public:
        /// <summary>构造含 n 个独立元素的并查集（版本 0）。</summary>
        /// <param name="count">元素数量。</param>
        explicit PersistentUnionFind(SizeType count)
            : count_(count)
        {
            std::vector<SizeType> parent(count);
            std::vector<SizeType> size(count, 1);
            for (SizeType i = 0; i < count; ++i)
            {
                parent[i] = i;
            }
            parents_.push_back(std::move(parent));
            sizes_.push_back(std::move(size));
        }

        /// <summary>基于指定版本合并两个元素，产生新版本。</summary>
        /// <param name="baseVersion">源版本号。</param>
        /// <param name="a">元素 a。</param>
        /// <param name="b">元素 b。</param>
        /// <returns>新版本号；参数非法时返回当前版本数（未产生新版本）。</returns>
        SizeType Merge(SizeType baseVersion, SizeType a, SizeType b)
        {
            if (baseVersion >= parents_.size() || a >= count_ || b >= count_)
            {
                return parents_.size();
            }
            std::vector<SizeType> parent = parents_[baseVersion];
            std::vector<SizeType> size = sizes_[baseVersion];
            SizeType rootA = FindRoot(parent, a);
            SizeType rootB = FindRoot(parent, b);
            if (rootA != rootB)
            {
                if (size[rootA] < size[rootB])
                {
                    std::swap(rootA, rootB);
                }
                parent[rootB] = rootA;
                size[rootA] += size[rootB];
            }
            parents_.push_back(std::move(parent));
            sizes_.push_back(std::move(size));
            return parents_.size() - 1;
        }

        /// <summary>查询某版本中两个元素是否连通。</summary>
        /// <param name="version">版本号。</param>
        /// <param name="a">元素 a。</param>
        /// <param name="b">元素 b。</param>
        /// <returns>连通返回 true；参数非法返回 false。</returns>
        [[nodiscard]] bool Connected(SizeType version, SizeType a, SizeType b) const
        {
            if (version >= parents_.size() || a >= count_ || b >= count_)
            {
                return false;
            }
            return FindRoot(parents_[version], a) == FindRoot(parents_[version], b);
        }

        /// <summary>查询某版本中某元素所在集合大小。</summary>
        /// <param name="version">版本号。</param>
        /// <param name="x">元素下标。</param>
        /// <returns>集合大小；参数非法返回 0。</returns>
        [[nodiscard]] SizeType ComponentSize(SizeType version, SizeType x) const
        {
            if (version >= parents_.size() || x >= count_)
            {
                return 0;
            }
            return sizes_[version][FindRoot(parents_[version], x)];
        }

        /// <summary>版本数量（含版本 0）。</summary>
        /// <returns>当前版本数。</returns>
        [[nodiscard]] SizeType VersionCount() const noexcept
        {
            return parents_.size();
        }

        /// <summary>元素数量。</summary>
        /// <returns>构造时的元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }
    };

    // ========================================================================
    //  //  ASL/Collections/RollbackUnionFind.h
    //  //  可回滚并查集：快照 + 按秩合并 + 栈式回滚
    //  //
    //  //  为什么单独补一块
    //  //  --------------------------------------------------------------------------
    //  //  Collections/ 下有普通并查集，但不支持"回到过去某个状态"。可回滚并查集
    //  //  用于离线动态连通性（线段树分治）、回溯搜索的连通分量撤销、并查集上的
    //  //  二分答案。本文件用按大小合并 + 变更栈实现，Snapshot 返回 token，
    //  //  Rollback(token) 撤销该快照之后的全部合并，O(1) 快照、O(α(n)) 合并。
    //  //
    //  //  实现要点
    //  //  --------------------------------------------------------------------------
    //  //  * 合并时把 (子根, 父根, 父原大小) 压栈，回滚时逆序恢复；
    //  //  * Snapshot 返回当前栈深；Rollback 弹到该深度；
    //  //  * 不做路径压缩（会破坏回滚），用按大小合并保证树高 O(log n)。
    //  //
    //  //  边界
    //  //  --------------------------------------------------------------------------
    //  //  元素数构造时固定；越界下标操作返回 false；回滚到非法 token 返回 false。
    // ========================================================================


    /// <summary>可回滚并查集。</summary>
    class RollbackUnionFind final
    {
    private:
        /// <summary>一次合并的变更记录。</summary>
        struct Change
        {
            /// <summary>被挂接的子根。</summary>
            SizeType Child = 0;
            /// <summary>父根。</summary>
            SizeType Parent = 0;
            /// <summary>父根合并前的大小。</summary>
            SizeType OldSize = 0;
        };

        /// <summary>父指针。</summary>
        std::vector<SizeType> parent_;
        /// <summary>各根的大小。</summary>
        std::vector<SizeType> size_;
        /// <summary>变更栈。</summary>
        std::vector<Change> history_;
        /// <summary>元素数。</summary>
        SizeType count_ = 0;

        /// <summary>查找根（不压缩路径）。</summary>
        /// <param name="x">元素下标。</param>
        /// <returns>根下标。</returns>
        [[nodiscard]] SizeType Find(SizeType x) const noexcept
        {
            while (parent_[x] != x)
            {
                x = parent_[x];
            }
            return x;
        }

    public:
        /// <summary>构造并查集。</summary>
        /// <param name="count">元素数。</param>
        explicit RollbackUnionFind(SizeType count)
        {
            count_ = (count < 1) ? 1 : count;
            parent_.resize(count_);
            size_.assign(count_, 1);
            for (SizeType i = 0; i < parent_.size(); ++i)
            {
                parent_[i] = i;
            }
        }

        /// <summary>取当前快照 token。</summary>
        /// <returns>可传给 Rollback 的 token。</returns>
        [[nodiscard]] SizeType Snapshot() const noexcept
        {
            return history_.size();
        }

        /// <summary>合并两个元素所在集合。</summary>
        /// <param name="a">元素 a。</param>
        /// <param name="b">元素 b。</param>
        /// <returns>发生合并返回 true；已在同一集合或越界返回 false。</returns>
        bool Unite(SizeType a, SizeType b)
        {
            if (a >= count_ || b >= count_)
            {
                return false;
            }
            SizeType rootA = Find(a);
            SizeType rootB = Find(b);
            if (rootA == rootB)
            {
                return false;
            }
            if (size_[rootA] < size_[rootB])
            {
                std::swap(rootA, rootB);
            }
            Change change;
            change.Child = rootB;
            change.Parent = rootA;
            change.OldSize = size_[rootA];
            history_.push_back(change);
            parent_[rootB] = rootA;
            size_[rootA] += size_[rootB];
            return true;
        }

        /// <summary>判断连通性。</summary>
        /// <param name="a">元素 a。</param>
        /// <param name="b">元素 b。</param>
        /// <returns>连通返回 true；越界返回 false。</returns>
        [[nodiscard]] bool Connected(SizeType a, SizeType b) const noexcept
        {
            if (a >= count_ || b >= count_)
            {
                return false;
            }
            return Find(a) == Find(b);
        }

        /// <summary>回滚到某快照。</summary>
        /// <param name="token">Snapshot 返回的 token。</param>
        /// <returns>合法返回 true。</returns>
        bool Rollback(SizeType token)
        {
            if (token > history_.size())
            {
                return false;
            }
            while (history_.size() > token)
            {
                const Change change = history_.back();
                history_.pop_back();
                parent_[change.Child] = change.Child;
                size_[change.Parent] = change.OldSize;
            }
            return true;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };

}  // namespace ASL::Collections
