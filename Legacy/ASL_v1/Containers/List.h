#pragma once

#include "../Memory/Allocator.h"
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <type_traits>
#include <utility>

namespace ASL::Containers
{
    // ============================================================================
    // List<T, Allocator>：双向链表（节点式）
    // 特性：O(1) 任意位置插入/删除、不失效引用、非连续内存。
    // ============================================================================

    template <typename T, typename Allocator = ASL::Memory::FreeAllocator<T>>
    class List
    {
    private:
        using AllocTraits = std::allocator_traits<Allocator>;

        struct Node
        {
            Node* prev;
            Node* next;
            T value;

            template <typename... Args>
            Node(const Node* p, const Node* n, Args&&... args)
                : prev(const_cast<Node*>(p))
                , next(const_cast<Node*>(n))
                , value(std::forward<Args>(args)...)
            {}
        };

        Node* head_;   // 哨兵节点
        size_t size_;
        Allocator allocator_;

        Node* AllocateNode()
        {
            void* memory = std::malloc(sizeof(Node));
            return static_cast<Node*>(memory);
        }

        void DeallocateNode(Node* node) noexcept
        {
            std::free(node);
        }

        template <typename... Args>
        Node* ConstructNode(Node* prev, Node* next, Args&&... args)
        {
            Node* node = AllocateNode();
            new (node) Node(prev, next, std::forward<Args>(args)...);
            return node;
        }

        void Link(Node* prev, Node* next) noexcept
        {
            prev->next = next;
            next->prev = prev;
        }

    public:
        using ValueT = T;
        using AllocatorType = Allocator;
        using Pointer = T*;
        using ConstPointer = const T*;
        using Reference = T&;
        using ConstReference = const T&;
        using SizeType = size_t;
        using DifferenceType = ptrdiff_t;

        class Iterator
        {
        private:
            Node* node_;

            explicit Iterator(Node* node) noexcept
                : node_(node)
            {}

            friend class List;
            friend class ConstIterator;

        public:
            Iterator() noexcept
                : node_(nullptr)
            {}

            Reference operator*() const
            {
                return node_->value;
            }

            Pointer operator->() const
            {
                return &node_->value;
            }

            Iterator& operator++()
            {
                node_ = node_->next;
                return *this;
            }

            Iterator operator++(int)
            {
                Iterator tmp(*this);
                node_ = node_->next;
                return tmp;
            }

            Iterator& operator--()
            {
                node_ = node_->prev;
                return *this;
            }

            Iterator operator--(int)
            {
                Iterator tmp(*this);
                node_ = node_->prev;
                return tmp;
            }

            bool operator==(const Iterator& other) const
            {
                return node_ == other.node_;
            }

            bool operator!=(const Iterator& other) const
            {
                return node_ != other.node_;
            }
        };

        class ConstIterator
        {
        private:
            const Node* node_;

            explicit ConstIterator(const Node* node) noexcept
                : node_(node)
            {}

            friend class List;
            friend class Iterator;

        public:
            ConstIterator() noexcept
                : node_(nullptr)
            {}

            ConstIterator(const Iterator& it) noexcept
                : node_(it.node_)
            {}

            ConstReference operator*() const
            {
                return node_->value;
            }

            ConstPointer operator->() const
            {
                return &node_->value;
            }

            ConstIterator& operator++()
            {
                node_ = node_->next;
                return *this;
            }

            ConstIterator operator++(int)
            {
                ConstIterator tmp(*this);
                node_ = node_->next;
                return tmp;
            }

            ConstIterator& operator--()
            {
                node_ = node_->prev;
                return *this;
            }

            ConstIterator operator--(int)
            {
                ConstIterator tmp(*this);
                node_ = node_->prev;
                return tmp;
            }

            bool operator==(const ConstIterator& other) const
            {
                return node_ == other.node_;
            }

            bool operator!=(const ConstIterator& other) const
            {
                return node_ != other.node_;
            }
        };

        List() noexcept
            : size_(0)
            , allocator_()
        {
            head_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (head_) Node(nullptr, nullptr);
            head_->prev = head_;
            head_->next = head_;
        }

        explicit List(const Allocator& alloc) noexcept
            : size_(0)
            , allocator_(alloc)
        {
            head_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (head_) Node(nullptr, nullptr);
            head_->prev = head_;
            head_->next = head_;
        }

        List(size_t count, const T& value, const Allocator& alloc = Allocator())
            : size_(0)
            , allocator_(alloc)
        {
            head_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (head_) Node(nullptr, nullptr);
            head_->prev = head_;
            head_->next = head_;

            Node* prev = head_;
            for (size_t i = 0; i < count; ++i)
            {
                Node* node = ConstructNode(prev, head_, value);
                Link(prev, node);
                prev = node;
                ++size_;
            }
            Link(prev, head_);
        }

        List(std::initializer_list<T> init, const Allocator& alloc = Allocator())
            : size_(0)
            , allocator_(alloc)
        {
            head_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (head_) Node(nullptr, nullptr);
            head_->prev = head_;
            head_->next = head_;

            Node* prev = head_;
            for (const T& value : init)
            {
                Node* node = ConstructNode(prev, head_, value);
                Link(prev, node);
                prev = node;
                ++size_;
            }
            Link(prev, head_);
        }

        List(const List& other)
            : size_(0)
            , allocator_(other.allocator_)
        {
            head_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (head_) Node(nullptr, nullptr);
            head_->prev = head_;
            head_->next = head_;

            Node* prev = head_;
            for (ConstIterator it = other.Cbegin(); it != other.Cend(); ++it)
            {
                Node* node = ConstructNode(prev, head_, *it);
                Link(prev, node);
                prev = node;
                ++size_;
            }
            Link(prev, head_);
        }

        List(List&& other) noexcept
            : size_(other.size_)
            , allocator_(std::move(other.allocator_))
        {
            head_ = other.head_;
            other.head_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (other.head_) Node(nullptr, nullptr);
            other.head_->prev = other.head_;
            other.head_->next = other.head_;
            other.size_ = 0;
        }

        ~List()
        {
            Clear();
            head_->~Node();
            std::free(head_);
        }

        List& operator=(const List& other)
        {
            if (this != &other)
            {
                Clear();
                Node* prev = head_;
                for (ConstIterator it = other.Cbegin(); it != other.Cend(); ++it)
                {
                    Node* node = ConstructNode(prev, head_, *it);
                    Link(prev, node);
                    prev = node;
                    ++size_;
                }
                Link(prev, head_);
            }
            return *this;
        }

        List& operator=(List&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                head_->~Node();
                std::free(head_);

                head_ = other.head_;
                size_ = other.size_;
                allocator_ = std::move(other.allocator_);

                other.head_ = static_cast<Node*>(std::malloc(sizeof(Node)));
                new (other.head_) Node(nullptr, nullptr);
                other.head_->prev = other.head_;
                other.head_->next = other.head_;
                other.size_ = 0;
            }
            return *this;
        }

        Iterator Begin()
        {
            return Iterator(head_->next);
        }

        ConstIterator Cbegin() const
        {
            return ConstIterator(head_->next);
        }

        Iterator End()
        {
            return Iterator(head_);
        }

        ConstIterator Cend() const
        {
            return ConstIterator(head_);
        }

        bool Empty() const noexcept
        {
            return size_ == 0;
        }

        SizeType Size() const noexcept
        {
            return size_;
        }

        SizeType MaxSize() const noexcept
        {
            return static_cast<size_t>(-1) / 2 / sizeof(Node);
        }

        Reference Front()
        {
            return head_->next->value;
        }

        ConstReference Front() const
        {
            return head_->next->value;
        }

        Reference Back()
        {
            return head_->prev->value;
        }

        ConstReference Back() const
        {
            return head_->prev->value;
        }

        void Push_front(const T& value)
        {
            Node* node = ConstructNode(head_, head_->next, value);
            Link(head_, node);
            Link(node, head_->next);
            ++size_;
        }

        void Push_front(T&& value)
        {
            Node* node = ConstructNode(head_, head_->next, std::move(value));
            Link(head_, node);
            Link(node, head_->next);
            ++size_;
        }

        void Push_back(const T& value)
        {
            Node* node = ConstructNode(head_->prev, head_, value);
            Link(head_->prev, node);
            Link(node, head_);
            ++size_;
        }

        void Push_back(T&& value)
        {
            Node* node = ConstructNode(head_->prev, head_, std::move(value));
            Link(head_->prev, node);
            Link(node, head_);
            ++size_;
        }

        template <typename... Args>
        Iterator Emplace_front(Args&&... args)
        {
            Node* node = ConstructNode(head_, head_->next, std::forward<Args>(args)...);
            Link(head_, node);
            Link(node, head_->next);
            ++size_;
            return Iterator(node);
        }

        template <typename... Args>
        Iterator Emplace_back(Args&&... args)
        {
            Node* node = ConstructNode(head_->prev, head_, std::forward<Args>(args)...);
            Link(head_->prev, node);
            Link(node, head_);
            ++size_;
            return Iterator(node);
        }

        template <typename... Args>
        Iterator Emplace(Iterator pos, Args&&... args)
        {
            Node* before = pos.node_->prev;
            Node* node = ConstructNode(before, pos.node_, std::forward<Args>(args)...);
            Link(before, node);
            Link(node, pos.node_);
            ++size_;
            return Iterator(node);
        }

        Iterator Insert(Iterator pos, const T& value)
        {
            return Emplace(pos, value);
        }

        Iterator Insert(Iterator pos, T&& value)
        {
            return Emplace(pos, std::move(value));
        }

        Iterator Insert(Iterator pos, size_t count, const T& value)
        {
            Iterator current = pos;
            for (size_t i = 0; i < count; ++i)
            {
                current = Emplace(current, value);
            }
            return current;
        }

        void Pop_front() noexcept
        {
            Node* node = head_->next;
            head_->next = node->next;
            node->next->prev = head_;
            node->~Node();
            std::free(node);
            --size_;
        }

        void Pop_back() noexcept
        {
            Node* node = head_->prev;
            node->prev->next = head_;
            head_->prev = node->prev;
            node->~Node();
            std::free(node);
            --size_;
        }

        Iterator Erase(Iterator pos) noexcept
        {
            Node* node = pos.node_;
            Iterator next(node->next);
            node->prev->next = node->next;
            node->next->prev = node->prev;
            node->~Node();
            std::free(node);
            --size_;
            return next;
        }

        Iterator Erase(Iterator first, Iterator last) noexcept
        {
            while (first != last)
            {
                first = Erase(first);
            }
            return first;
        }

        void Clear() noexcept
        {
            Node* node = head_->next;
            while (node != head_)
            {
                Node* next = node->next;
                node->~Node();
                std::free(node);
                node = next;
            }
            head_->next = head_;
            head_->prev = head_;
            size_ = 0;
        }

        void Splice(Iterator pos, List& other)
        {
            if (other.size_ == 0)
            {
                return;
            }
            Node* before = pos.node_->prev;
            Node* first = other.head_->next;
            Node* last = other.head_->prev;

            Link(before, first);
            Link(last, pos.node_);

            other.head_->next = other.head_;
            other.head_->prev = other.head_;
            size_ += other.size_;
            other.size_ = 0;
        }

        void Splice(Iterator pos, List& other, Iterator it)
        {
            Node* node = it.node_;
            Node* before = pos.node_->prev;
            Link(node->prev, node->next);
            Link(before, node);
            Link(node, pos.node_);
            ++size_;
            --other.size_;
        }

        void Splice(Iterator pos, List& other, Iterator first, Iterator last)
        {
            if (first == last)
            {
                return;
            }
            Node* before = pos.node_->prev;
            Node* firstNode = first.node_;
            Node* lastNode = last.node_->prev;

            Link(firstNode->prev, lastNode->next);
            Link(before, firstNode);
            Link(lastNode, pos.node_);

            size_t count = 0;
            for (Iterator it = first; it != last; ++it)
            {
                ++count;
            }
            size_ += count;
            other.size_ -= count;
        }

        void Remove(const T& value)
        {
            Iterator it = Begin();
            while (it != End())
            {
                if (*it == value)
                {
                    it = Erase(it);
                }
                else
                {
                    ++it;
                }
            }
        }

        template <typename Predicate>
        void Remove_if(Predicate pred)
        {
            Iterator it = Begin();
            while (it != End())
            {
                if (pred(*it))
                {
                    it = Erase(it);
                }
                else
                {
                    ++it;
                }
            }
        }

        void Unique()
        {
            Iterator it = Begin();
            if (it == End())
            {
                return;
            }
            Iterator next = it;
            ++next;
            while (next != End())
            {
                if (*it == *next)
                {
                    next = Erase(next);
                }
                else
                {
                    ++it;
                    ++next;
                }
            }
        }

        void Sort()
        {
            // 简单的插入排序（链表场景下归并排序更优，此处保持简洁）
            if (size_ <= 1)
            {
                return;
            }
            Iterator it = Begin();
            ++it;
            while (it != End())
            {
                Iterator cur = it;
                ++it;
                Iterator j = cur;
                while (j != Begin() && *static_cast<Iterator::node_type*>(j.node_->prev)->value > *cur)
                {
                    // 通过交换值实现（避免节点重链）
                    std::swap(j.node_->value, cur.node_->value);
                    --j;
                }
            }
        }

        void Reverse() noexcept
        {
            Node* current = head_;
            do
            {
                std::swap(current->next, current->prev);
                current = current->prev;
            } while (current != head_);
        }

        void Swap(List& other) noexcept
        {
            using std::swap;
            swap(head_, other.head_);
            swap(size_, other.size_);
            swap(allocator_, other.allocator_);
        }

        Allocator& GetAllocator() noexcept
        {
            return allocator_;
        }

        const Allocator& GetAllocator() const noexcept
        {
            return allocator_;
        }
    };

    template <typename T, typename A>
    void Swap(List<T, A>& lhs, List<T, A>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Containers