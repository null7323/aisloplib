#pragma once

#include "../Memory/Allocator.h"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <new>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace ASL::Containers
{
    // ============================================================================
    // Map<Key, T, Allocator>：红黑树有序映射
    // 特性：O(log n) 查找/插入/删除、有序遍历、节点式（引用不失效）。
    // ============================================================================

    template <typename Key, typename T, typename Allocator = ASL::Memory::FreeAllocator<T>>
    class Map
    {
    private:
        using AllocTraits = std::allocator_traits<Allocator>;

        struct Node
        {
            enum class Color { Red, Black };

            Key key;
            T value;
            Node* parent;
            Node* left;
            Node* right;
            Color color;

            template <typename... Args>
            Node(Node* p, Node* l, Node* r, Color c, const Key& k, Args&&... args)
                : key(k)
                , value(std::forward<Args>(args)...)
                , parent(p)
                , left(l)
                , right(r)
                , color(c)
            {}

            template <typename... Args>
            Node(Node* p, Node* l, Node* r, Color c, Key&& k, Args&&... args)
                : key(std::move(k))
                , value(std::forward<Args>(args)...)
                , parent(p)
                , left(l)
                , right(r)
                , color(c)
            {}
        };

        Node* root_;
        Node* sentinel_;   // 哨兵节点（所有空指针指向它）
        size_t size_;
        Allocator allocator_;

        Node* AllocateNode()
        {
            return static_cast<Node*>(std::malloc(sizeof(Node)));
        }

        void DeallocateNode(Node* node) noexcept
        {
            std::free(node);
        }

        void RotateLeft(Node* x)
        {
            Node* y = x->right;
            x->right = y->left;
            if (y->left != sentinel_)
            {
                y->left->parent = x;
            }
            y->parent = x->parent;
            if (x->parent == sentinel_)
            {
                root_ = y;
            }
            else if (x == x->parent->left)
            {
                x->parent->left = y;
            }
            else
            {
                x->parent->right = y;
            }
            y->left = x;
            x->parent = y;
        }

        void RotateRight(Node* x)
        {
            Node* y = x->left;
            x->left = y->right;
            if (y->right != sentinel_)
            {
                y->right->parent = x;
            }
            y->parent = x->parent;
            if (x->parent == sentinel_)
            {
                root_ = y;
            }
            else if (x == x->parent->right)
            {
                x->parent->right = y;
            }
            else
            {
                x->parent->left = y;
            }
            y->right = x;
            x->parent = y;
        }

        void InsertFixup(Node* z)
        {
            while (z->parent->color == Node::Color::Red)
            {
                if (z->parent == z->parent->parent->left)
                {
                    Node* y = z->parent->parent->right;
                    if (y->color == Node::Color::Red)
                    {
                        z->parent->color = Node::Color::Black;
                        y->color = Node::Color::Black;
                        z->parent->parent->color = Node::Color::Red;
                        z = z->parent->parent;
                    }
                    else
                    {
                        if (z == z->parent->right)
                        {
                            z = z->parent;
                            RotateLeft(z);
                        }
                        z->parent->color = Node::Color::Black;
                        z->parent->parent->color = Node::Color::Red;
                        RotateRight(z->parent->parent);
                    }
                }
                else
                {
                    Node* y = z->parent->parent->left;
                    if (y->color == Node::Color::Red)
                    {
                        z->parent->color = Node::Color::Black;
                        y->color = Node::Color::Black;
                        z->parent->parent->color = Node::Color::Red;
                        z = z->parent->parent;
                    }
                    else
                    {
                        if (z == z->parent->left)
                        {
                            z = z->parent;
                            RotateRight(z);
                        }
                        z->parent->color = Node::Color::Black;
                        z->parent->parent->color = Node::Color::Red;
                        RotateLeft(z->parent->parent);
                    }
                }
            }
            root_->color = Node::Color::Black;
        }

        void Transplant(Node* u, Node* v)
        {
            if (u->parent == sentinel_)
            {
                root_ = v;
            }
            else if (u == u->parent->left)
            {
                u->parent->left = v;
            }
            else
            {
                u->parent->right = v;
            }
            v->parent = u->parent;
        }

        Node* Minimum(Node* x) const
        {
            while (x->left != sentinel_)
            {
                x = x->left;
            }
            return x;
        }

        Node* Maximum(Node* x) const
        {
            while (x->right != sentinel_)
            {
                x = x->right;
            }
            return x;
        }

        void DeleteFixup(Node* x)
        {
            while (x != root_ && x->color == Node::Color::Black)
            {
                if (x == x->parent->left)
                {
                    Node* w = x->parent->right;
                    if (w->color == Node::Color::Red)
                    {
                        w->color = Node::Color::Black;
                        x->parent->color = Node::Color::Red;
                        RotateLeft(x->parent);
                        w = x->parent->right;
                    }
                    if (w->left->color == Node::Color::Black && w->right->color == Node::Color::Black)
                    {
                        w->color = Node::Color::Red;
                        x = x->parent;
                    }
                    else
                    {
                        if (w->right->color == Node::Color::Black)
                        {
                            w->left->color = Node::Color::Black;
                            w->color = Node::Color::Red;
                            RotateRight(w);
                            w = x->parent->right;
                        }
                        w->color = x->parent->color;
                        x->parent->color = Node::Color::Black;
                        w->right->color = Node::Color::Black;
                        RotateLeft(x->parent);
                        x = root_;
                    }
                }
                else
                {
                    Node* w = x->parent->left;
                    if (w->color == Node::Color::Red)
                    {
                        w->color = Node::Color::Black;
                        x->parent->color = Node::Color::Red;
                        RotateRight(x->parent);
                        w = x->parent->left;
                    }
                    if (w->right->color == Node::Color::Black && w->left->color == Node::Color::Black)
                    {
                        w->color = Node::Color::Red;
                        x = x->parent;
                    }
                    else
                    {
                        if (w->left->color == Node::Color::Black)
                        {
                            w->right->color = Node::Color::Black;
                            w->color = Node::Color::Red;
                            RotateLeft(w);
                            w = x->parent->left;
                        }
                        w->color = x->parent->color;
                        x->parent->color = Node::Color::Black;
                        w->left->color = Node::Color::Black;
                        RotateRight(x->parent);
                        x = root_;
                    }
                }
            }
            x->color = Node::Color::Black;
        }

        void DestroySubtree(Node* x)
        {
            if (x == sentinel_)
            {
                return;
            }
            DestroySubtree(x->left);
            DestroySubtree(x->right);
            x->~Node();
            std::free(x);
        }

        Node* FindNode(const Key& key) const
        {
            Node* x = root_;
            while (x != sentinel_ && x->key != key)
            {
                x = (key < x->key) ? x->left : x->right;
            }
            return x;
        }

    public:
        using KeyType = Key;
        using MappedType = T;
        using ValueT = std::pair<const Key, T>;
        using AllocatorType = Allocator;
        using Pointer = Node*;
        using ConstPointer = const Node*;
        using SizeType = size_t;
        using DifferenceType = ptrdiff_t;

        class Iterator
        {
        private:
            Node* node_;
            Node* sentinel_;

            Iterator(Node* node, Node* sentinel) noexcept
                : node_(node)
                , sentinel_(sentinel)
            {}

            friend class Map;
            friend class ConstIterator;

        public:
            Iterator() noexcept
                : node_(nullptr)
                , sentinel_(nullptr)
            {}

            std::pair<const Key, T>& operator*() const
            {
                return *reinterpret_cast<std::pair<const Key, T>*>(&node_->key);
            }

            std::pair<const Key, T>* operator->() const
            {
                return reinterpret_cast<std::pair<const Key, T>*>(&node_->key);
            }

            Iterator& operator++()
            {
                if (node_->right != sentinel_)
                {
                    node_ = node_->right;
                    while (node_->left != sentinel_)
                    {
                        node_ = node_->left;
                    }
                }
                else
                {
                    Node* parent = node_->parent;
                    while (parent != sentinel_ && node_ == parent->right)
                    {
                        node_ = parent;
                        parent = parent->parent;
                    }
                    node_ = parent;
                }
                return *this;
            }

            Iterator operator++(int)
            {
                Iterator tmp(*this);
                ++(*this);
                return tmp;
            }

            Iterator& operator--()
            {
                if (node_->left != sentinel_)
                {
                    node_ = node_->left;
                    while (node_->right != sentinel_)
                    {
                        node_ = node_->right;
                    }
                }
                else
                {
                    Node* parent = node_->parent;
                    while (parent != sentinel_ && node_ == parent->left)
                    {
                        node_ = parent;
                        parent = parent->parent;
                    }
                    node_ = parent;
                }
                return *this;
            }

            Iterator operator--(int)
            {
                Iterator tmp(*this);
                --(*this);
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
            const Node* sentinel_;

            ConstIterator(const Node* node, const Node* sentinel) noexcept
                : node_(node)
                , sentinel_(sentinel)
            {}

            friend class Map;
            friend class Iterator;

        public:
            ConstIterator() noexcept
                : node_(nullptr)
                , sentinel_(nullptr)
            {}

            ConstIterator(const Iterator& it) noexcept
                : node_(it.node_)
                , sentinel_(it.sentinel_)
            {}

            const std::pair<const Key, T>& operator*() const
            {
                return *reinterpret_cast<const std::pair<const Key, T>*>(&node_->key);
            }

            const std::pair<const Key, T>* operator->() const
            {
                return reinterpret_cast<const std::pair<const Key, T>*>(&node_->key);
            }

            ConstIterator& operator++()
            {
                if (node_->right != sentinel_)
                {
                    node_ = node_->right;
                    while (node_->left != sentinel_)
                    {
                        node_ = node_->left;
                    }
                }
                else
                {
                    const Node* parent = node_->parent;
                    while (parent != sentinel_ && node_ == parent->right)
                    {
                        node_ = parent;
                        parent = parent->parent;
                    }
                    node_ = parent;
                }
                return *this;
            }

            ConstIterator operator++(int)
            {
                ConstIterator tmp(*this);
                ++(*this);
                return tmp;
            }

            ConstIterator& operator--()
            {
                if (node_->left != sentinel_)
                {
                    node_ = node_->left;
                    while (node_->right != sentinel_)
                    {
                        node_ = node_->right;
                    }
                }
                else
                {
                    const Node* parent = node_->parent;
                    while (parent != sentinel_ && node_ == parent->left)
                    {
                        node_ = parent;
                        parent = parent->parent;
                    }
                    node_ = parent;
                }
                return *this;
            }

            ConstIterator operator--(int)
            {
                ConstIterator tmp(*this);
                --(*this);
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

        Map() noexcept
            : size_(0)
            , allocator_()
        {
            sentinel_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (sentinel_) Node(nullptr, nullptr, nullptr, Node::Color::Black, Key());
            sentinel_->parent = sentinel_;
            sentinel_->left = sentinel_;
            sentinel_->right = sentinel_;
            root_ = sentinel_;
        }

        explicit Map(const Allocator& alloc) noexcept
            : size_(0)
            , allocator_(alloc)
        {
            sentinel_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (sentinel_) Node(nullptr, nullptr, nullptr, Node::Color::Black, Key());
            sentinel_->parent = sentinel_;
            sentinel_->left = sentinel_;
            sentinel_->right = sentinel_;
            root_ = sentinel_;
        }

        Map(std::initializer_list<std::pair<const Key, T>> init, const Allocator& alloc = Allocator())
            : size_(0)
            , allocator_(alloc)
        {
            sentinel_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (sentinel_) Node(nullptr, nullptr, nullptr, Node::Color::Black, Key());
            sentinel_->parent = sentinel_;
            sentinel_->left = sentinel_;
            sentinel_->right = sentinel_;
            root_ = sentinel_;

            for (const auto& p : init)
            {
                operator[](p.first) = p.second;
            }
        }

        Map(const Map& other)
            : size_(0)
            , allocator_(other.allocator_)
        {
            sentinel_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (sentinel_) Node(nullptr, nullptr, nullptr, Node::Color::Black, Key());
            sentinel_->parent = sentinel_;
            sentinel_->left = sentinel_;
            sentinel_->right = sentinel_;
            root_ = sentinel_;

            for (ConstIterator it = other.Cbegin(); it != other.Cend(); ++it)
            {
                emplace_hint_impl(Cend(), it->first, it->second);
            }
        }

        Map(Map&& other) noexcept
            : size_(other.size_)
            , allocator_(std::move(other.allocator_))
        {
            sentinel_ = other.sentinel_;
            root_ = other.root_;
            other.sentinel_ = static_cast<Node*>(std::malloc(sizeof(Node)));
            new (other.sentinel_) Node(nullptr, nullptr, nullptr, Node::Color::Black, Key());
            other.sentinel_->parent = other.sentinel_;
            other.sentinel_->left = other.sentinel_;
            other.sentinel_->right = other.sentinel_;
            other.root_ = other.sentinel_;
            other.size_ = 0;
        }

        ~Map()
        {
            Clear();
            sentinel_->~Node();
            std::free(sentinel_);
        }

        Map& operator=(const Map& other)
        {
            if (this != &other)
            {
                Clear();
                for (ConstIterator it = other.Cbegin(); it != other.Cend(); ++it)
                {
                    emplace_hint_impl(Cend(), it->first, it->second);
                }
            }
            return *this;
        }

        Map& operator=(Map&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                sentinel_->~Node();
                std::free(sentinel_);

                sentinel_ = other.sentinel_;
                root_ = other.root_;
                size_ = other.size_;
                allocator_ = std::move(other.allocator_);

                other.sentinel_ = static_cast<Node*>(std::malloc(sizeof(Node)));
                new (other.sentinel_) Node(nullptr, nullptr, nullptr, Node::Color::Black, Key());
                other.sentinel_->parent = other.sentinel_;
                other.sentinel_->left = other.sentinel_;
                other.sentinel_->right = other.sentinel_;
                other.root_ = other.sentinel_;
                other.size_ = 0;
            }
            return *this;
        }

        T& operator[](const Key& key)
        {
            Node* x = root_;
            Node* parent = sentinel_;
            while (x != sentinel_)
            {
                parent = x;
                if (key < x->key)
                {
                    x = x->left;
                }
                else if (x->key < key)
                {
                    x = x->right;
                }
                else
                {
                    return x->value;
                }
            }
            Node* node = AllocateNode();
            new (node) Node(parent, sentinel_, sentinel_, Node::Color::Red, key);
            node->parent = parent;
            if (parent == sentinel_)
            {
                root_ = node;
            }
            else if (key < parent->key)
            {
                parent->left = node;
            }
            else
            {
                parent->right = node;
            }
            ++size_;
            InsertFixup(node);
            return node->value;
        }

        T& operator[](Key&& key)
        {
            Node* x = root_;
            Node* parent = sentinel_;
            while (x != sentinel_)
            {
                parent = x;
                if (key < x->key)
                {
                    x = x->left;
                }
                else if (x->key < key)
                {
                    x = x->right;
                }
                else
                {
                    return x->value;
                }
            }
            Node* node = AllocateNode();
            new (node) Node(parent, sentinel_, sentinel_, Node::Color::Red, std::move(key));
            node->parent = parent;
            if (parent == sentinel_)
            {
                root_ = node;
            }
            else if (node->key < parent->key)
            {
                parent->left = node;
            }
            else
            {
                parent->right = node;
            }
            ++size_;
            InsertFixup(node);
            return node->value;
        }

        T& At(const Key& key)
        {
            Node* node = FindNode(key);
            if (node == sentinel_)
            {
                throw std::out_of_range("Map::At: key not found");
            }
            return node->value;
        }

        const T& At(const Key& key) const
        {
            Node* node = FindNode(key);
            if (node == sentinel_)
            {
                throw std::out_of_range("Map::At: key not found");
            }
            return node->value;
        }

        T& TryEmplace(const Key& key)
        {
            return operator[](key);
        }

        template <typename... Args>
        std::pair<Iterator, bool> Emplace(const Key& key, Args&&... args)
        {
            Node* x = root_;
            Node* parent = sentinel_;
            while (x != sentinel_)
            {
                parent = x;
                if (key < x->key)
                {
                    x = x->left;
                }
                else if (x->key < key)
                {
                    x = x->right;
                }
                else
                {
                    return {Iterator(x, sentinel_), false};
                }
            }
            Node* node = AllocateNode();
            new (node) Node(parent, sentinel_, sentinel_, Node::Color::Red, key, std::forward<Args>(args)...);
            node->parent = parent;
            if (parent == sentinel_)
            {
                root_ = node;
            }
            else if (node->key < parent->key)
            {
                parent->left = node;
            }
            else
            {
                parent->right = node;
            }
            ++size_;
            InsertFixup(node);
            return {Iterator(node, sentinel_), true};
        }

        template <typename... Args>
        std::pair<Iterator, bool> Emplace(Key&& key, Args&&... args)
        {
            Node* x = root_;
            Node* parent = sentinel_;
            while (x != sentinel_)
            {
                parent = x;
                if (key < x->key)
                {
                    x = x->left;
                }
                else if (x->key < key)
                {
                    x = x->right;
                }
                else
                {
                    return {Iterator(x, sentinel_), false};
                }
            }
            Node* node = AllocateNode();
            new (node) Node(parent, sentinel_, sentinel_, Node::Color::Red, std::move(key), std::forward<Args>(args)...);
            node->parent = parent;
            if (parent == sentinel_)
            {
                root_ = node;
            }
            else if (node->key < parent->key)
            {
                parent->left = node;
            }
            else
            {
                parent->right = node;
            }
            ++size_;
            InsertFixup(node);
            return {Iterator(node, sentinel_), true};
        }

        Iterator Find(const Key& key)
        {
            return Iterator(FindNode(key), sentinel_);
        }

        ConstIterator Find(const Key& key) const
        {
            return ConstIterator(FindNode(key), sentinel_);
        }

        size_t Count(const Key& key) const
        {
            return FindNode(key) != sentinel_ ? 1 : 0;
        }

        void Clear() noexcept
        {
            DestroySubtree(root_);
            root_ = sentinel_;
            size_ = 0;
        }

        void Erase(Iterator pos) noexcept
        {
            Node* z = pos.node_;
            Node* y = z;
            Node* x = nullptr;
            Node* xParent = nullptr;

            if (z->left == sentinel_)
            {
                x = z->right;
                xParent = z->parent;
                Transplant(z, z->right);
            }
            else if (z->right == sentinel_)
            {
                x = z->left;
                xParent = z->parent;
                Transplant(z, z->left);
            }
            else
            {
                y = Minimum(z->right);
                x = y->right;
                if (y->parent == z)
                {
                    xParent = y;
                }
                else
                {
                    xParent = y->parent;
                    Transplant(y, y->right);
                    y->right = z->right;
                    y->right->parent = y;
                }
                Transplant(z, y);
                y->left = z->left;
                y->left->parent = y;
                y->color = z->color;
            }

            if (y->color == Node::Color::Black)
            {
                DeleteFixup(x == nullptr ? sentinel_ : x);
            }
            z->~Node();
            std::free(z);
            --size_;
        }

        size_t Erase(const Key& key)
        {
            Iterator it = Find(key);
            if (it == End())
            {
                return 0;
            }
            Erase(it);
            return 1;
        }

        Iterator Begin()
        {
            return Iterator(root_ == sentinel_ ? sentinel_ : Minimum(root_), sentinel_);
        }

        ConstIterator Cbegin() const
        {
            return ConstIterator(root_ == sentinel_ ? sentinel_ : Minimum(root_), sentinel_);
        }

        Iterator End()
        {
            return Iterator(sentinel_, sentinel_);
        }

        ConstIterator Cend() const
        {
            return ConstIterator(sentinel_, sentinel_);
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

        void Swap(Map& other) noexcept
        {
            using std::swap;
            swap(root_, other.root_);
            swap(sentinel_, other.sentinel_);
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

    private:
        template <typename K, typename... Args>
        void emplace_hint_impl(const Iterator&, const K& key, Args&&... args)
        {
            Node* x = root_;
            Node* parent = sentinel_;
            while (x != sentinel_)
            {
                parent = x;
                if (key < x->key)
                {
                    x = x->left;
                }
                else if (x->key < key)
                {
                    x = x->right;
                }
                else
                {
                    return;
                }
            }
            Node* node = AllocateNode();
            new (node) Node(parent, sentinel_, sentinel_, Node::Color::Red, key, std::forward<Args>(args)...);
            node->parent = parent;
            if (parent == sentinel_)
            {
                root_ = node;
            }
            else if (node->key < parent->key)
            {
                parent->left = node;
            }
            else
            {
                parent->right = node;
            }
            ++size_;
            InsertFixup(node);
        }
    };

    template <typename K, typename T, typename A>
    void Swap(Map<K, T, A>& lhs, Map<K, T, A>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Containers