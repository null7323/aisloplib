#pragma once

// ============================================================================
//  ASL/Collections/FibonacciHeap.h
//  斐波那契堆：Insert O(1)、Minimum O(1)、PopMin O(log n) 摊还
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/ 下已有 AVL/RedBlack/BinaryHeap/PairingHeap，但缺斐波那契堆
//  ——Dijkstra/Prim 在稠密图上的理论最优选择。本文件实现最小堆核心操作
//  （Insert/Minimum/PopMin），用节点下标池 + 循环双向链表，可用 Python
//  排序列表独立对拍。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 根链表与孩子链表都是循环双向链表（prev/next 存节点下标）；
//  * Insert 并入根链表并更新 minimum_；
//  * PopMin 先把最小节点的孩子全部提升到根链表，再 consolidate 合并同度根。
//
//  边界
//  --------------------------------------------------------------------------
//  空堆 Minimum/PopMin 返回 false/-1；键为 Int64。
// ============================================================================

#include "../Core/Types.h"

#include <vector>

namespace ASL::Collections
{
    /// <summary>斐波那契最小堆。</summary>
    class FibonacciHeap final
    {
    private:
        /// <summary>堆节点。</summary>
        struct Node
        {
            /// <summary>键值。</summary>
            Int64 Key = 0;
            /// <summary>孩子数。</summary>
            SizeType Degree = 0;
            /// <summary>第一个孩子下标，None 表示无。</summary>
            SizeType Child = static_cast<SizeType>(-1);
            /// <summary>循环双向链表前驱。</summary>
            SizeType Prev = static_cast<SizeType>(-1);
            /// <summary>循环双向链表后继。</summary>
            SizeType Next = static_cast<SizeType>(-1);
        };

        static constexpr SizeType None = static_cast<SizeType>(-1);

        /// <summary>节点池。</summary>
        std::vector<Node> nodes_;
        /// <summary>根链表头。</summary>
        SizeType root_ = None;
        /// <summary>最小键节点。</summary>
        SizeType minimum_ = None;
        /// <summary>元素数。</summary>
        SizeType count_ = 0;

        /// <summary>把节点接到链表 head 前（循环链表）。</summary>
        /// <param name="index">节点。</param>
        /// <param name="head">链表头（引用更新）。</param>
        void AddToList(SizeType index, SizeType& head)
        {
            if (head == None)
            {
                head = index;
                nodes_[index].Prev = nodes_[index].Next = index;
            }
            else
            {
                const SizeType tail = nodes_[head].Prev;
                nodes_[index].Next = head;
                nodes_[index].Prev = tail;
                nodes_[tail].Next = index;
                nodes_[head].Prev = index;
                head = index;
            }
        }

        /// <summary>从链表移除节点。</summary>
        /// <param name="index">节点。</param>
        /// <param name="head">链表头（引用更新）。</param>
        void RemoveFromList(SizeType index, SizeType& head)
        {
            if (nodes_[index].Next == index)
            {
                head = None;
            }
            else
            {
                nodes_[nodes_[index].Prev].Next = nodes_[index].Next;
                nodes_[nodes_[index].Next].Prev = nodes_[index].Prev;
                if (head == index)
                {
                    head = nodes_[index].Next;
                }
            }
            nodes_[index].Prev = nodes_[index].Next = None;
        }

        /// <summary>把 child 挂到 parent 的孩子链表。</summary>
        /// <param name="parent">父。</param>
        /// <param name="child">子。</param>
        void Link(SizeType parent, SizeType child)
        {
            AddToList(child, nodes_[parent].Child);
            ++nodes_[parent].Degree;
        }

        /// <summary>合并同度根。</summary>
        void Consolidate()
        {
            if (root_ == None)
            {
                minimum_ = None;
                return;
            }
            // 先快照当前根链表（consolidate 会修改它）
            std::vector<SizeType> roots;
            SizeType cursor = root_;
            do
            {
                roots.push_back(cursor);
                cursor = nodes_[cursor].Next;
            } while (cursor != root_);

            std::vector<SizeType> degreeTable(64, None);
            for (SizeType x : roots)
            {
                SizeType degree = nodes_[x].Degree;
                while (degree < degreeTable.size() && degreeTable[degree] != None)
                {
                    SizeType y = degreeTable[degree];
                    if (nodes_[y].Key < nodes_[x].Key)
                    {
                        const SizeType temp = x; x = y; y = temp;
                    }
                    RemoveFromList(y, root_);
                    Link(x, y);
                    degreeTable[degree] = None;
                    degree = nodes_[x].Degree;
                }
                if (degree < degreeTable.size())
                {
                    degreeTable[degree] = x;
                }
            }
            // 重建根链与 minimum
            root_ = None;
            minimum_ = None;
            for (SizeType candidate : degreeTable)
            {
                if (candidate != None)
                {
                    AddToList(candidate, root_);
                    if (minimum_ == None || nodes_[candidate].Key < nodes_[minimum_].Key)
                    {
                        minimum_ = candidate;
                    }
                }
            }
        }

    public:
        /// <summary>构造空堆。</summary>
        FibonacciHeap() = default;

        /// <summary>插入一个键。</summary>
        /// <param name="key">键值。</param>
        void Insert(Int64 key)
        {
            Node node;
            node.Key = key;
            const SizeType index = static_cast<SizeType>(nodes_.size());
            nodes_.push_back(node);
            AddToList(index, root_);
            if (minimum_ == None || key < nodes_[minimum_].Key)
            {
                minimum_ = index;
            }
            ++count_;
        }

        /// <summary>取最小键。</summary>
        /// <param name="output">输出。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Minimum(Int64& output) const
        {
            if (minimum_ == None)
            {
                return false;
            }
            output = nodes_[minimum_].Key;
            return true;
        }

        /// <summary>弹出最小键。</summary>
        /// <param name="output">输出。</param>
        /// <returns>非空返回 true。</returns>
        bool PopMin(Int64& output)
        {
            if (minimum_ == None)
            {
                return false;
            }
            output = nodes_[minimum_].Key;
            const SizeType oldMin = minimum_;

            // 把 oldMin 的孩子提升到根链表（先快照再逐个插入）
            if (nodes_[oldMin].Child != None)
            {
                std::vector<SizeType> children;
                SizeType cursor = nodes_[oldMin].Child;
                do
                {
                    children.push_back(cursor);
                    cursor = nodes_[cursor].Next;
                } while (cursor != nodes_[oldMin].Child);
                for (SizeType child : children)
                {
                    AddToList(child, root_);
                }
                nodes_[oldMin].Child = None;
                nodes_[oldMin].Degree = 0;
            }

            RemoveFromList(oldMin, root_);
            minimum_ = root_;
            Consolidate();
            --count_;
            return true;
        }

        /// <summary>元素数。</summary>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }
    };
}  // namespace ASL::Collections
