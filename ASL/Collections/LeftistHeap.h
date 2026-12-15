#pragma once

// ============================================================================
//  ASL/Collections/LeftistHeap.h
//  左偏堆（可并堆）：Push / Pop / Top / Merge，Merge 为 O(log n)
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  Collections/IndexBinaryHeap 与 PriorityQueue 是数组二叉堆，无法高效合并
//  两个堆（合并要 O(n)）。左偏堆用"零路径长度"保证右路径最短，Merge 只需
//  沿右路径递归，O(log n) 完成，是 Dijkstra 多源合并、可并优先队列、偏序
//  合并的基础结构。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 节点存 (值, 左子指针, 右子指针, 零路径长度 npl)，空指针 npl 记为 0；
//  * Merge：较小根为结果根，递归合并其右子树与另一堆，再交换左右使右子 npl
//    不大于左子，最后更新 npl = 右子 npl + 1；
//  * Push = Merge(单节点)；Pop = Merge(左子, 右子)；
//  * 节点由 owned_ 列表统一持有，析构是迭代 delete 而非递归释放（避免大树
//    左路径变长时递归析构爆栈）；Merge 时把另一堆的节点所有权整体转入。
//
//  边界
//  --------------------------------------------------------------------------
//  空堆 Top/Pop 返回 false；Merge 时另一个堆被转移到本堆并清空；禁止拷贝
//  （会双重释放），允许移动。
// ============================================================================

#include "../Core/Types.h"

#include <functional>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>左偏堆（最小堆，可并堆）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TCompare">严格弱序比较器，默认 std::less。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class LeftistHeap final
    {
    private:
        /// <summary>堆节点。</summary>
        struct Node
        {
            /// <summary>元素值。</summary>
            T Value{};
            /// <summary>左子。</summary>
            Node* Left = nullptr;
            /// <summary>右子。</summary>
            Node* Right = nullptr;
            /// <summary>零路径长度；空指针记 0。</summary>
            SizeType Npl = 1;
        };

        /// <summary>根节点，nullptr 表示空堆。</summary>
        Node* root_ = nullptr;
        /// <summary>本堆持有并负责释放的全部节点（含空闲节点）。</summary>
        std::vector<Node*> owned_;
        /// <summary>已弹出、可复用的空闲节点，避免反复分配。</summary>
        std::vector<Node*> freeList_;
        /// <summary>元素个数。</summary>
        SizeType count_ = 0;
        /// <summary>比较器。</summary>
        TCompare compare_{};

        /// <summary>空指针的零路径长度。</summary>
        /// <param name="node">节点指针。</param>
        /// <returns>npl，空为 0。</returns>
        [[nodiscard]] static SizeType NplOf(const Node* node) noexcept
        {
            return node == nullptr ? 0 : node->Npl;
        }

        /// <summary>合并两棵子树，返回新根。</summary>
        /// <param name="a">子树 a。</param>
        /// <param name="b">子树 b。</param>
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
            a->Right = MergeNodes(a->Right, b);
            if (NplOf(a->Left) < NplOf(a->Right))
            {
                std::swap(a->Left, a->Right);
            }
            a->Npl = NplOf(a->Right) + 1;
            return a;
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
        LeftistHeap() = default;

        /// <summary>禁止拷贝（避免双重释放）。</summary>
        LeftistHeap(const LeftistHeap&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        LeftistHeap& operator=(const LeftistHeap&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源堆。</param>
        LeftistHeap(LeftistHeap&& other) noexcept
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
        LeftistHeap& operator=(LeftistHeap&& other) noexcept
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
        ~LeftistHeap()
        {
            ReleaseAll();
        }

        /// <summary>压入一个元素。</summary>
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
            node->Left = nullptr;
            node->Right = nullptr;
            node->Npl = 1;
            root_ = MergeNodes(root_, node);
            ++count_;
        }

        /// <summary>弹出最小元素。</summary>
        /// <param name="output">被弹出元素值。</param>
        /// <returns>堆非空返回 true。</returns>
        bool Pop(T& output)
        {
            if (root_ == nullptr)
            {
                return false;
            }
            output = root_->Value;
            Node* oldRoot = root_;
            root_ = MergeNodes(root_->Left, root_->Right);
            // 旧根回收到空闲列表供后续 Push 复用（节点仍归 owned_ 统一释放），
            // 避免 Pop 变成 O(n) 的线性摘除，也避免内存随操作次数无限增长。
            oldRoot->Left = nullptr;
            oldRoot->Right = nullptr;
            freeList_.push_back(oldRoot);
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

        /// <summary>与另一个堆合并（另一个堆的所有权转入本堆）。</summary>
        /// <param name="other">另一个堆；合并后它被清空。</param>
        void Merge(LeftistHeap& other)
        {
            if (&other == this)
            {
                return;
            }
            root_ = MergeNodes(root_, other.root_);
            owned_.insert(owned_.end(), other.owned_.begin(), other.owned_.end());
            freeList_.insert(freeList_.end(), other.freeList_.begin(), other.freeList_.end());
            other.owned_.clear();
            other.freeList_.clear();
            count_ += other.count_;
            other.root_ = nullptr;
            other.count_ = 0;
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
