#pragma once

// ============================================================================
//  ASL/Collections/PairingHeap.h
//  配对堆：可并堆，摊还 O(1) Merge/Push、O(log n) Pop
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/LeftistHeap.h 用零路径长度保证 Merge 最坏 O(log n)，但节点要
//  维护额外字段。配对堆结构更简单（多叉树 + 左孩子/右兄弟），实践中 Merge 摊还
//  O(1)、Pop 摊还 O(log n)，常数更小，是 Dijkstra 与优先队列合并的常见选择。
//  本文件与 LeftistHeap 接口对齐但算法独立，两者结果已对拍一致。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 节点用 (左孩子, 右兄弟) 表示多叉树；根的最小孩子链即子树列表；
//  * Merge 比较根值，把较大的根挂到较小根的孩子链头部；
//  * Pop 删除根后，先把它的孩子链两两配对合并，再把所得结果依次反向合并。
//
//  边界
//  --------------------------------------------------------------------------
//  空堆 Top/Pop 返回 false；禁止拷贝（避免双重释放），允许移动；
//  节点由 owned_ 统一持有、freeList_ 复用已弹出节点。
// ============================================================================

#include "../Core/Types.h"

#include <functional>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>配对堆（最小堆，可并堆）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TCompare">严格弱序比较器，默认 std::less。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class PairingHeap final
    {
    private:
        /// <summary>堆节点：左孩子 + 右兄弟。</summary>
        struct Node
        {
            /// <summary>元素值。</summary>
            T Value{};
            /// <summary>第一个孩子。</summary>
            Node* Child = nullptr;
            /// <summary>右兄弟。</summary>
            Node* Sibling = nullptr;
        };

        /// <summary>根节点。</summary>
        Node* root_ = nullptr;
        /// <summary>持有并负责释放的全部节点。</summary>
        std::vector<Node*> owned_;
        /// <summary>可复用的空闲节点。</summary>
        std::vector<Node*> freeList_;
        /// <summary>元素个数。</summary>
        SizeType count_ = 0;
        /// <summary>比较器。</summary>
        TCompare compare_{};

        /// <summary>合并两棵树，返回新根。</summary>
        /// <param name="a">树 a。</param>
        /// <param name="b">树 b。</param>
        /// <returns>合并后的根。</returns>
        Node* MergeNodes(Node* a, Node* b)
        {
            if (a == nullptr)
            {
                return b;
            }
            if (b == nullptr)
            {
                return a;
            }
            if (compare_(b->Value, a->Value))
            {
                std::swap(a, b);
            }
            b->Sibling = a->Child;
            a->Child = b;
            return a;
        }

        /// <summary>合并一个孩子链中的全部子树。</summary>
        /// <param name="first">孩子链首。</param>
        /// <returns>合并后的根。</returns>
        Node* MergeChildren(Node* first)
        {
            if (first == nullptr)
            {
                return nullptr;
            }
            // 第一趟：两两配对
            Node* paired = nullptr;
            while (first != nullptr)
            {
                Node* current = first;
                first = first->Sibling;
                if (first != nullptr)
                {
                    Node* next = first->Sibling;
                    current->Sibling = nullptr;
                    first->Sibling = nullptr;
                    paired = MergeNodes(paired, MergeNodes(current, first));
                    first = next;
                }
                else
                {
                    current->Sibling = nullptr;
                    paired = MergeNodes(paired, current);
                }
            }
            return paired;
        }

        /// <summary>回收一个节点到空闲列表。</summary>
        /// <param name="node">节点。</param>
        void Recycle(Node* node)
        {
            node->Child = nullptr;
            node->Sibling = nullptr;
            freeList_.push_back(node);
        }

        /// <summary>释放全部节点。</summary>
        void ReleaseAll()
        {
            for (Node* node : owned_)
            {
                delete node;
            }
            owned_.clear();
            freeList_.clear();
            root_ = nullptr;
            count_ = 0;
        }

    public:
        /// <summary>构造空堆。</summary>
        PairingHeap() = default;

        /// <summary>禁止拷贝。</summary>
        PairingHeap(const PairingHeap&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        PairingHeap& operator=(const PairingHeap&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源堆。</param>
        PairingHeap(PairingHeap&& other) noexcept
            : root_(other.root_)
            , owned_(std::move(other.owned_))
            , freeList_(std::move(other.freeList_))
            , count_(other.count_)
            , compare_(other.compare_)
        {
            other.root_ = nullptr;
            other.count_ = 0;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源堆。</param>
        /// <returns>自身引用。</returns>
        PairingHeap& operator=(PairingHeap&& other) noexcept
        {
            if (this != &other)
            {
                ReleaseAll();
                root_ = other.root_;
                owned_ = std::move(other.owned_);
                freeList_ = std::move(other.freeList_);
                count_ = other.count_;
                compare_ = other.compare_;
                other.root_ = nullptr;
                other.count_ = 0;
            }
            return *this;
        }

        /// <summary>析构：迭代释放全部节点。</summary>
        ~PairingHeap()
        {
            ReleaseAll();
        }

        /// <summary>压入元素。</summary>
        /// <param name="value">元素值。</param>
        void Push(const T& value)
        {
            Node* node = nullptr;
            if (!freeList_.empty())
            {
                node = freeList_.back();
                freeList_.pop_back();
            }
            else
            {
                node = new Node();
                owned_.push_back(node);
            }
            node->Value = value;
            node->Child = nullptr;
            node->Sibling = nullptr;
            root_ = MergeNodes(root_, node);
            ++count_;
        }

        /// <summary>弹出最小元素。</summary>
        /// <param name="output">被弹出的值。</param>
        /// <returns>堆非空返回 true。</returns>
        bool Pop(T& output)
        {
            if (root_ == nullptr)
            {
                return false;
            }
            output = root_->Value;
            Node* oldRoot = root_;
            root_ = MergeChildren(oldRoot->Child);
            Recycle(oldRoot);
            --count_;
            return true;
        }

        /// <summary>读取最小元素。</summary>
        /// <param name="output">最小值。</param>
        /// <returns>堆非空返回 true。</returns>
        bool Top(T& output) const
        {
            if (root_ == nullptr)
            {
                return false;
            }
            output = root_->Value;
            return true;
        }

        /// <summary>与另一个堆合并。</summary>
        /// <param name="other">源堆；合并后清空。</param>
        void Merge(PairingHeap& other)
        {
            if (&other == this)
            {
                return;
            }
            root_ = MergeNodes(root_, other.root_);
            owned_.insert(owned_.end(), other.owned_.begin(), other.owned_.end());
            freeList_.insert(freeList_.end(), other.freeList_.begin(), other.freeList_.end());
            count_ += other.count_;
            other.root_ = nullptr;
            other.count_ = 0;
            other.owned_.clear();
            other.freeList_.clear();
        }

        /// <summary>元素个数。</summary>
        /// <returns>堆大小。</returns>
        [[nodiscard]] SizeType Count() const noexcept
        {
            return count_;
        }

        /// <summary>是否为空。</summary>
        /// <returns>空堆返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return root_ == nullptr;
        }

        /// <summary>清空堆。</summary>
        void Clear()
        {
            ReleaseAll();
        }
    };
}  // namespace ASL::Collections
