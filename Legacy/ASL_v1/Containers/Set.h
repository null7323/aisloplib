#pragma once

#include "Map.h"
#include <functional>
#include <initializer_list>

namespace ASL::Containers
{
    // ============================================================================
    // Set<Key, Allocator>：基于红黑树的有序集合
    // 特性：O(log n) 查找/插入/删除、有序遍历、元素唯一。
    // ============================================================================

    template <typename Key, typename Allocator = ASL::Memory::FreeAllocator<Key>>
    class Set
    {
    private:
        using MapType = Map<Key, bool, Allocator>;
        MapType map_;

    public:
        using KeyType = Key;
        using ValueT = Key;
        using AllocatorType = Allocator;
        using SizeType = size_t;
        using DifferenceType = ptrdiff_t;

        class Iterator
        {
        private:
            typename MapType::Iterator it_;

            explicit Iterator(const typename MapType::Iterator& it) noexcept
                : it_(it)
            {}

            friend class Set;
            friend class ConstIterator;

        public:
            Iterator() noexcept = default;

            const Key& operator*() const
            {
                return it_->first;
            }

            const Key* operator->() const
            {
                return &it_->first;
            }

            Iterator& operator++()
            {
                ++it_;
                return *this;
            }

            Iterator operator++(int)
            {
                Iterator tmp(*this);
                ++it_;
                return tmp;
            }

            Iterator& operator--()
            {
                --it_;
                return *this;
            }

            Iterator operator--(int)
            {
                Iterator tmp(*this);
                --it_;
                return tmp;
            }

            bool operator==(const Iterator& other) const
            {
                return it_ == other.it_;
            }

            bool operator!=(const Iterator& other) const
            {
                return it_ != other.it_;
            }
        };

        class ConstIterator
        {
        private:
            typename MapType::ConstIterator it_;

            explicit ConstIterator(const typename MapType::ConstIterator& it) noexcept
                : it_(it)
            {}

            friend class Set;
            friend class Iterator;

        public:
            ConstIterator() noexcept = default;

            ConstIterator(const Iterator& it) noexcept
                : it_(it.it_)
            {}

            const Key& operator*() const
            {
                return it_->first;
            }

            const Key* operator->() const
            {
                return &it_->first;
            }

            ConstIterator& operator++()
            {
                ++it_;
                return *this;
            }

            ConstIterator operator++(int)
            {
                ConstIterator tmp(*this);
                ++it_;
                return tmp;
            }

            ConstIterator& operator--()
            {
                --it_;
                return *this;
            }

            ConstIterator operator--(int)
            {
                ConstIterator tmp(*this);
                --it_;
                return tmp;
            }

            bool operator==(const ConstIterator& other) const
            {
                return it_ == other.it_;
            }

            bool operator!=(const ConstIterator& other) const
            {
                return it_ != other.it_;
            }
        };

        Set() noexcept = default;

        explicit Set(const Allocator& alloc) noexcept
            : map_(alloc)
        {}

        Set(std::initializer_list<Key> init, const Allocator& alloc = Allocator())
            : map_(alloc)
        {
            for (const Key& k : init)
            {
                map_.Emplace(k);
            }
        }

        Set(const Set& other) = default;
        Set(Set&& other) noexcept = default;
        Set& operator=(const Set&) = default;
        Set& operator=(Set&&) noexcept = default;
        ~Set() = default;

        Iterator Begin()
        {
            return Iterator(map_.Begin());
        }

        ConstIterator Cbegin() const
        {
            return ConstIterator(map_.Cbegin());
        }

        Iterator End()
        {
            return Iterator(map_.End());
        }

        ConstIterator Cend() const
        {
            return ConstIterator(map_.Cend());
        }

        bool Empty() const noexcept
        {
            return map_.Empty();
        }

        SizeType Size() const noexcept
        {
            return map_.Size();
        }

        SizeType MaxSize() const noexcept
        {
            return map_.MaxSize();
        }

        void Clear() noexcept
        {
            map_.Clear();
        }

        std::pair<Iterator, bool> Emplace(const Key& key)
        {
            auto result = map_.Emplace(key);
            return {Iterator(result.first), result.second};
        }

        template <typename... Args>
        std::pair<Iterator, bool> Emplace(Key&& key, Args&&... args)
        {
            auto result = map_.Emplace(std::move(key), std::forward<Args>(args)...);
            return {Iterator(result.first), result.second};
        }

        void Insert(const Key& key)
        {
            map_.Emplace(key);
        }

        void Insert(Key&& key)
        {
            map_.Emplace(std::move(key));
        }

        void Insert(std::initializer_list<Key> init)
        {
            for (const Key& k : init)
            {
                map_.Emplace(k);
            }
        }

        Iterator Find(const Key& key)
        {
            return Iterator(map_.Find(key));
        }

        ConstIterator Find(const Key& key) const
        {
            return ConstIterator(map_.Find(key));
        }

        SizeType Count(const Key& key) const
        {
            return map_.Count(key);
        }

        SizeType Erase(const Key& key)
        {
            return map_.Erase(key);
        }

        void Erase(Iterator pos) noexcept
        {
            map_.Erase(pos.it_);
        }

        void Swap(Set& other) noexcept
        {
            map_.Swap(other.map_);
        }

        Allocator& GetAllocator() noexcept
        {
            return map_.GetAllocator();
        }

        const Allocator& GetAllocator() const noexcept
        {
            return map_.GetAllocator();
        }
    };

    template <typename K, typename A>
    void Swap(Set<K, A>& lhs, Set<K, A>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Containers