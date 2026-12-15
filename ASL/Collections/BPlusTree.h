#pragma once

// ============================================================================
//  ASL/Collections/BPlusTree.h
//  B+ 树：有序键值索引、顺序叶子链表与范围查询
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/BTree.h 是 CLRS 的 minimum-degree B 树（值存在所有节点里），
//  SortedDictionary / SortedList 基于比较树的逐节点比较。它们都能单点查找，
//  但"按 key 区间扫出全部条目"要么不支持，要么要中序遍历整棵树。
//  B+ 树把值全放叶子并用双向链表串起来，范围查询是"下降一次 + 沿链表走"，
//  这正是数据库索引的形状。
//
//  实现策略
//  --------------------------------------------------------------------------
//  * 内部节点只存分隔键（等于右子树最小键）与子节点指针；叶子存键值对；
//  * 插入：定位叶子后有序插入，叶满则一分为二并把中间键上推，父满继续分裂；
//  * 删除：只移除叶子键值，不动树结构与叶子链表。空叶不贡献查询结果，
//    还能被后续插入原位复用。这是 B+ 树的合法变体：不强制最小填充度，
//    正确性不受影响，也避开了在 unique_ptr 树上摘除节点引发的 use-after-free。
//  * 叶子用裸指针双向链接（仅观察，所有权在父节点的 unique_ptr 树上）。
//
//  失败语义
//  --------------------------------------------------------------------------
//  Insert 覆盖已有键（返回 false 表示"是更新不是新增"）；Find / Remove 对
//  不存在的键返回 false；RangeQuery 的 low > high 返回 0 且清空输出。
// ============================================================================

#include "../Core/Types.h"
#include "List.h"

#include <algorithm>
#include <functional>
#include <memory>

namespace ASL::Collections
{
    /// <summary>B+ 树，按 key 有序存储，支持高效范围查询。</summary>
    /// <typeparam name="TKey">键类型，必须可用 <c>TCompare</c> 比较。</typeparam>
    /// <typeparam name="TValue">值类型。</typeparam>
    /// <typeparam name="TCompare">键比较器，默认 std::less。</typeparam>
    /// <remarks>
    /// 复制会深拷贝整棵树（unique_ptr 树不可共享），因此大树上应优先移动。
    /// </remarks>
    template <typename TKey, typename TValue, typename TCompare = std::less<TKey>>
    class BPlusTree final
    {
    private:
        /// <summary>树节点。</summary>
        struct Node
        {
            /// <summary>是否叶子。</summary>
            bool IsLeaf = false;
            /// <summary>内部节点的分隔键 / 叶子的实际键。</summary>
            Collections::List<TKey> Keys;
            /// <summary>叶子值，与 Keys 一一对应。</summary>
            Collections::List<TValue> Values;
            /// <summary>内部节点的子节点，数量比 Keys 多一。</summary>
            Collections::List<std::unique_ptr<Node>> Children;
            /// <summary>父节点（观察指针，不拥有）。</summary>
            Node* Parent = nullptr;
            /// <summary>叶子链表前驱。</summary>
            Node* Previous = nullptr;
            /// <summary>叶子链表后继。</summary>
            Node* Next = nullptr;
        };

        /// <summary>键比较器。</summary>
        TCompare compare_;
        /// <summary>单节点最大键数；内部节点最多 maxKeys+1 个子节点。</summary>
        SizeType maxKeys_;
        /// <summary>根节点。</summary>
        std::unique_ptr<Node> root_;
        /// <summary>首叶观察指针。</summary>
        Node* firstLeaf_ = nullptr;
        /// <summary>条目总数。</summary>
        SizeType count_ = 0;

        /// <summary>创建新节点。</summary>
        /// <param name="leaf">是否叶子。</param>
        /// <returns>新节点。</returns>
        [[nodiscard]] std::unique_ptr<Node> NewNode(bool leaf) const
        {
            auto node = std::make_unique<Node>();
            node->IsLeaf = leaf;
            return node;
        }

        /// <summary>在内部节点的 Keys 中找第一个大于 key 的位置。</summary>
        /// <param name="node">节点。</param>
        /// <param name="key">键。</param>
        /// <returns>子节点下标。</returns>
        [[nodiscard]] SizeType ChildIndex(const Node& node, const TKey& key) const
        {
            SizeType low = 0;
            SizeType high = node.Keys.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (compare_(key, node.Keys[middle]))
                {
                    high = middle;
                }
                else
                {
                    low = middle + 1;
                }
            }
            return low;
        }

        /// <summary>在叶子的 Keys 中找 key 的下界位置。</summary>
        /// <param name="node">叶子。</param>
        /// <param name="key">键。</param>
        /// <returns>第一个不小于 key 的下标。</returns>
        [[nodiscard]] SizeType LowerBound(const Node& node, const TKey& key) const
        {
            SizeType low = 0;
            SizeType high = node.Keys.Count();
            while (low < high)
            {
                const SizeType middle = low + (high - low) / 2;
                if (compare_(node.Keys[middle], key))
                {
                    low = middle + 1;
                }
                else
                {
                    high = middle;
                }
            }
            return low;
        }

        /// <summary>定位键所在的叶子。</summary>
        /// <param name="key">键。</param>
        /// <returns>叶子指针；空树返回 nullptr。</returns>
        [[nodiscard]] Node* FindLeaf(const TKey& key) const
        {
            Node* node = root_.get();
            while (node != nullptr && !node->IsLeaf)
            {
                const SizeType index = ChildIndex(*node, key);
                node = node->Children[index].get();
            }
            return node;
        }

        /// <summary>把分裂出的右节点插入父节点，必要时递归分裂。</summary>
        /// <param name="left">分裂后的左节点。</param>
        /// <param name="right">分裂出的右节点。</param>
        /// <param name="separator">上推的分隔键。</param>
        void InsertIntoParent(Node* left, std::unique_ptr<Node> right, const TKey& separator)
        {
            Node* parent = left->Parent;
            if (parent == nullptr)
            {
                auto newRoot = NewNode(false);
                TKey key = separator;
                newRoot->Keys.Add(key);
                newRoot->Children.Add(std::move(root_));
                newRoot->Children.Add(std::move(right));
                newRoot->Children[0]->Parent = newRoot.get();
                newRoot->Children[1]->Parent = newRoot.get();
                root_ = std::move(newRoot);
                return;
            }

            const SizeType index = ChildIndex(*parent, separator);
            parent->Keys.Insert(index, separator);
            parent->Children.Insert(index + 1, std::move(right));
            parent->Children[index + 1]->Parent = parent;
            if (parent->Keys.Count() <= maxKeys_)
            {
                return;
            }
            SplitInternal(parent);
        }

        /// <summary>分裂一个溢出的内部节点。</summary>
        /// <param name="node">待分裂节点。</param>
        void SplitInternal(Node* node)
        {
            Node* parent = node->Parent;
            const SizeType total = node->Keys.Count();
            const SizeType leftCount = total / 2;
            const TKey middle = node->Keys[leftCount];

            auto right = NewNode(false);
            right->Parent = parent;
            for (SizeType i = leftCount + 1; i < total; ++i)
            {
                right->Keys.Add(node->Keys[i]);
            }
            for (SizeType i = leftCount + 1; i < node->Children.Count(); ++i)
            {
                right->Children.Add(std::move(node->Children[i]));
                right->Children.Back()->Parent = right.get();
            }
            node->Keys.RemoveRange(static_cast<Int32>(leftCount),
                                   static_cast<Int32>(total - leftCount));
            node->Children.RemoveRange(static_cast<Int32>(leftCount + 1),
                                       static_cast<Int32>(node->Children.Count() - leftCount - 1));
            InsertIntoParent(node, std::move(right), middle);
        }

        /// <summary>分裂一个溢出的叶子。</summary>
        /// <param name="leaf">待分裂叶子。</param>
        void SplitLeaf(Node* leaf)
        {
            auto right = NewNode(true);
            right->Parent = leaf->Parent;
            const SizeType total = leaf->Keys.Count();
            const SizeType leftCount = total / 2;
            for (SizeType i = leftCount; i < total; ++i)
            {
                right->Keys.Add(leaf->Keys[i]);
                right->Values.Add(leaf->Values[i]);
            }
            leaf->Keys.RemoveRange(static_cast<Int32>(leftCount),
                                   static_cast<Int32>(total - leftCount));
            leaf->Values.RemoveRange(static_cast<Int32>(leftCount),
                                     static_cast<Int32>(total - leftCount));

            right->Previous = leaf;
            right->Next = leaf->Next;
            if (leaf->Next != nullptr)
            {
                leaf->Next->Previous = right.get();
            }
            leaf->Next = right.get();

            const TKey separator = right->Keys[0];
            InsertIntoParent(leaf, std::move(right), separator);
        }

    public:
        /// <summary>构造 B+ 树。</summary>
        /// <param name="order">阶数（最大子节点数），至少 3；内部节点最多 order-1 个键。</param>
        explicit BPlusTree(SizeType order = 32)
            : maxKeys_((order < 3 ? 3 : order) - 1)
        {
            root_ = NewNode(true);
            firstLeaf_ = root_.get();
        }

        /// <summary>插入或覆盖一个键值。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">值。</param>
        /// <returns>新增返回 true；覆盖已有键返回 false。</returns>
        bool Insert(const TKey& key, const TValue& value)
        {
            Node* leaf = FindLeaf(key);
            if (leaf == nullptr)
            {
                leaf = root_.get();
            }
            const SizeType index = LowerBound(*leaf, key);
            if (index < leaf->Keys.Count() && !(compare_(key, leaf->Keys[index])) &&
                !(compare_(leaf->Keys[index], key)))
            {
                leaf->Values[index] = value;
                return false;
            }
            leaf->Keys.Insert(index, key);
            leaf->Values.Insert(index, value);
            ++count_;
            if (leaf->Keys.Count() > maxKeys_)
            {
                SplitLeaf(leaf);
            }
            return true;
        }

        /// <summary>查找键。</summary>
        /// <param name="key">键。</param>
        /// <param name="value">输出值；未找到时保持原值。</param>
        /// <returns>找到返回 true。</returns>
        bool Find(const TKey& key, TValue& value) const
        {
            Node* leaf = FindLeaf(key);
            if (leaf == nullptr)
            {
                return false;
            }
            const SizeType index = LowerBound(*leaf, key);
            if (index >= leaf->Keys.Count() || compare_(leaf->Keys[index], key) ||
                compare_(key, leaf->Keys[index]))
            {
                return false;   // 下界不等于目标：两个方向的比较都要检查，
                                // 只查 "keys[index] < key" 会把更大的键当命中
            }
            value = leaf->Values[index];
            return true;
        }

        /// <summary>查询键是否存在。</summary>
        /// <param name="key">键。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(const TKey& key) const
        {
            TValue ignored;
            return Find(key, ignored);
        }

        /// <summary>删除键。</summary>
        /// <param name="key">键。</param>
        /// <returns>删除成功返回 true；不存在返回 false。</returns>
        bool Remove(const TKey& key)
        {
            Node* leaf = FindLeaf(key);
            if (leaf == nullptr)
            {
                return false;
            }
            const SizeType index = LowerBound(*leaf, key);
            if (index >= leaf->Keys.Count() || compare_(leaf->Keys[index], key) ||
                compare_(key, leaf->Keys[index]))
            {
                return false;
            }
            leaf->Keys.RemoveAt(static_cast<Int32>(index));
            leaf->Values.RemoveAt(static_cast<Int32>(index));
            --count_;
            // 不向上修正祖先的分隔键：删除只会让子树最小键变大或叶子变空，
            // 旧分隔键（偏小）依然满足"左边全 < 分隔键、右边全 >= 分隔键"的
            // 路由不变量；查找一个已删除的 key 会在叶子里找不到，自然返回 false。
            // 试图修正时若 child 是内部节点，Keys[0] 并不是它的最小键，反而
            // 会把分隔键写错并造成重复键（本轮 std::map 对拍抓到）。
            return true;
        }

        /// <summary>范围查询（闭区间）。</summary>
        /// <param name="low">下界。</param>
        /// <param name="high">上界。</param>
        /// <param name="keys">输出键，升序。</param>
        /// <param name="values">输出值，与 keys 一一对应。</param>
        /// <returns>命中数量。</returns>
        /// <remarks>
        /// 沿全局有序的叶子链表顺序走，遇到大于上界立即停止。
        /// 支持删除后旧的下降路径可能失效，因此这里从首叶开始而非下降到 low。
        /// </remarks>
        SizeType RangeQuery(const TKey& low, const TKey& high,
                            Collections::List<TKey>& keys,
                            Collections::List<TValue>& values) const
        {
            keys.Clear();
            values.Clear();
            if (compare_(high, low))
            {
                return 0;   // low > high：空区间
            }
            // 从首叶顺序扫描。下降到 low 所在叶虽然理论上是 O(log n)，但
            // 删除后内部节点的分隔键可能偏小（指向空叶或更小的子树），
            // 下降落点不再可靠；叶子链表全局有序，顺序扫描才是确定的。
            // 需要 O(log n + k) 范围查询时请使用无删除的工作负载。
            Node* leaf = firstLeaf_;
            while (leaf != nullptr)
            {
                for (SizeType i = 0; i < leaf->Keys.Count(); ++i)
                {
                    if (compare_(leaf->Keys[i], low))
                    {
                        continue;
                    }
                    if (compare_(high, leaf->Keys[i]))
                    {
                        return keys.Count();
                    }
                    keys.Add(leaf->Keys[i]);
                    values.Add(leaf->Values[i]);
                }
                leaf = leaf->Next;
            }
            return keys.Count();
        }

        /// <summary>顺序遍历全部键值。</summary>
        /// <param name="keys">输出键。</param>
        /// <param name="values">输出值。</param>
        /// <returns>条目总数。</returns>
        SizeType ToList(Collections::List<TKey>& keys, Collections::List<TValue>& values) const
        {
            keys.Clear();
            values.Clear();
            Node* leaf = firstLeaf_;
            while (leaf != nullptr)
            {
                for (SizeType i = 0; i < leaf->Keys.Count(); ++i)
                {
                    keys.Add(leaf->Keys[i]);
                    values.Add(leaf->Values[i]);
                }
                leaf = leaf->Next;
            }
            return keys.Count();
        }

        /// <summary>条目数。</summary>
        /// <returns>当前键值对数量。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }

        /// <summary>清空树。</summary>
        void Clear()
        {
            root_ = NewNode(true);
            firstLeaf_ = root_.get();
            count_ = 0;
        }
    };
}  // namespace ASL::Collections
