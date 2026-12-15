#pragma once

// ============================================================================
//  ASL/Collections/SkewHeap.h
//  斜堆（Skew Heap）：自调整可并堆，摊还 O(1) Merge / O(log n) Pop
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  LeftistHeap 用零路径长度严格保持左偏、PairingHeap 用孩子链两两配对；
//  斜堆是二者的"最简 cousins"：Merge 时**无条件**交换左右子，不需要任何
//  额外字段，摊还复杂度与左偏堆相同，实现最短、常数最小。三者结果已对拍一致。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 节点为二叉堆（左/右孩子），Merge 比较根值后，把较大根并到较小根的右子，
//    然后无条件交换该根的左右子（自调整）；
//  * Push = Merge(单节点)；Pop = Merge(左子, 右子)；
//  * 节点由 owned_ 统一持有、freeList_ 复用已弹出节点，析构迭代释放。
//
//  边界
//  --------------------------------------------------------------------------
//  空堆 Top/Pop 返回 false；禁止拷贝（避免双重释放），允许移动。
// ============================================================================

#include "../Core/Types.h"

#include <functional>
#include <utility>
#include <vector>

namespace ASL::Collections
{
    /// <summary>斜堆（最小堆，可并堆）。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TCompare">严格弱序比较器，默认 std::less。</typeparam>
    template <typename T, typename TCompare = std::less<T>>
    class SkewHeap final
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
        };

        /// <summary>根节点。</summary>
        Node* root_ = nullptr;
        /// <summary>持有并负责释放的全部节点。</summary>
        std::vector<Node*> owned_;
        /// <summary>已弹出、可复用的空闲节点。</summary>
        std::vector<Node*> freeList_;
        /// <summary>元素个数。</summary>
        SizeType count_ = 0;
        /// <summary>比较器。</summary>
        TCompare compare_{};

        /// <summary>合并两棵树。</summary>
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
            a->Right = MergeNodes(a->Right, b);
            std::swap(a->Left, a->Right);   // 斜堆的自调整：无条件交换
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
        SkewHeap() = default;

        /// <summary>禁止拷贝。</summary>
        SkewHeap(const SkewHeap&) = delete;
        /// <summary>禁止拷贝赋值。</summary>
        SkewHeap& operator=(const SkewHeap&) = delete;

        /// <summary>移动构造。</summary>
        /// <param name="other">源堆。</param>
        SkewHeap(SkewHeap&& other) noexcept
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
        SkewHeap& operator=(SkewHeap&& other) noexcept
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
        ~SkewHeap()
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
            node->Left = nullptr;
            node->Right = nullptr;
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
            root_ = MergeNodes(oldRoot->Left, oldRoot->Right);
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

        /// <summary>与另一个堆合并。</summary>
        /// <param name="other">源堆；合并后清空。</param>
        void Merge(SkewHeap& other)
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
