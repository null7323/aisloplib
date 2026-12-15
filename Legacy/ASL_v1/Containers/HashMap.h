#pragma once

#include "../Memory/Allocator.h"
#include <cstddef>
#include <cstdint>
#include <cstring>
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
    // HashMap<Key, T, Allocator>：开放寻址哈希表（最高性能查找）
    // 特性：O(1) 平均查找、开放寻址（cache 友好）、 Robin-Hood 探测、自动扩容。
    // 探测策略：linear probing with power-of-two capacity + bit-masking。
    // ============================================================================

    template <typename Key, typename T, typename Allocator = ASL::Memory::FreeAllocator<T>>
    class HashMap
    {
    private:
        using AllocTraits = std::allocator_traits<Allocator>;

        struct Slot
        {
            uint64_t hash;      // 缓存的哈希值（0 表示空槽）
            Key key;
            T value;

            bool IsEmpty() const
            {
                return hash == 0;
            }
        };

        Slot* slots_;
        size_t capacity_;       // 槽位数（2 的幂）
        size_t size_;           // 已存元素数
        size_t mask_;           // capacity_ - 1
        Allocator allocator_;

        static constexpr size_t InitialCapacity = 16;
        static constexpr size_t MaxLoadPermille = 700;  // 70% 负载因子

        static size_t RoundUpPowerOfTwo(size_t n) noexcept
        {
            if (n == 0)
            {
                return 1;
            }
            --n;
            n |= n >> 1;
            n |= n >> 2;
            n |= n >> 4;
            n |= n >> 8;
            n |= n >> 16;
#if SIZE_MAX > 0xFFFFFFFFULL
            n |= n >> 32;
#endif
            return n + 1;
        }

        static uint64_t Hash(const Key& key)
        {
            // FNV-1a 64 位：高速、分布良好
            uint64_t h = 14695981039346656037ULL;
            const unsigned char* p = reinterpret_cast<const unsigned char*>(&key);
            for (size_t i = 0; i < sizeof(Key); ++i)
            {
                h ^= static_cast<uint64_t>(p[i]);
                h *= 1099511628211ULL;
            }
            return h ? h : 1;   // 0 保留给空槽标记
        }

        void Grow(size_t newCapacity)
        {
            Slot* newSlots = static_cast<Slot*>(std::malloc(newCapacity * sizeof(Slot)));
            for (size_t i = 0; i < newCapacity; ++i)
            {
                newSlots[i].hash = 0;
            }

            size_t newMask = newCapacity - 1;
            for (size_t i = 0; i < capacity_; ++i)
            {
                if (slots_[i].IsEmpty())
                {
                    continue;
                }
                size_t idx = static_cast<size_t>(slots_[i].hash) & newMask;
                while (newSlots[idx].hash != 0)
                {
                    idx = (idx + 1) & newMask;
                }
                newSlots[idx] = std::move(slots_[i]);
            }

            std::free(slots_);
            slots_ = newSlots;
            capacity_ = newCapacity;
            mask_ = newMask;
        }

        void EnsureCapacity()
        {
            if (size_ * 1000 >= capacity_ * MaxLoadPermille)
            {
                Grow(capacity_ << 1);
            }
        }

    public:
        using ValueT = std::pair<const Key, T>;
        using AllocatorType = Allocator;
        using SizeType = size_t;
        using DifferenceType = ptrdiff_t;

        class Iterator
        {
        private:
            Slot* slots_;
            size_t capacity_;
            size_t index_;

            Iterator(Slot* slots, size_t capacity, size_t index) noexcept
                : slots_(slots)
                , capacity_(capacity)
                , index_(index)
            {
                Advance();
            }

            void Advance()
            {
                while (index_ < capacity_ && slots_[index_].IsEmpty())
                {
                    ++index_;
                }
            }

            friend class HashMap;
            friend class ConstIterator;

        public:
            Iterator() noexcept
                : slots_(nullptr)
                , capacity_(0)
                , index_(0)
            {}

            std::pair<const Key, T>& operator*() const
            {
                return *reinterpret_cast<std::pair<const Key, T>*>(&slots_[index_].key);
            }

            std::pair<const Key, T>* operator->() const
            {
                return reinterpret_cast<std::pair<const Key, T>*>(&slots_[index_].key);
            }

            Iterator& operator++()
            {
                ++index_;
                Advance();
                return *this;
            }

            Iterator operator++(int)
            {
                Iterator tmp(*this);
                ++index_;
                Advance();
                return tmp;
            }

            bool operator==(const Iterator& other) const
            {
                return slots_ == other.slots_ && index_ == other.index_;
            }

            bool operator!=(const Iterator& other) const
            {
                return !(*this == other);
            }
        };

        class ConstIterator
        {
        private:
            const Slot* slots_;
            size_t capacity_;
            size_t index_;

            ConstIterator(const Slot* slots, size_t capacity, size_t index) noexcept
                : slots_(slots)
                , capacity_(capacity)
                , index_(index)
            {
                Advance();
            }

            void Advance()
            {
                while (index_ < capacity_ && slots_[index_].IsEmpty())
                {
                    ++index_;
                }
            }

            friend class HashMap;
            friend class Iterator;

        public:
            ConstIterator() noexcept
                : slots_(nullptr)
                , capacity_(0)
                , index_(0)
            {}

            ConstIterator(const Iterator& it) noexcept
                : slots_(it.slots_)
                , capacity_(it.capacity_)
                , index_(it.index_)
            {}

            const std::pair<const Key, T>& operator*() const
            {
                return *reinterpret_cast<const std::pair<const Key, T>*>(&slots_[index_].key);
            }

            const std::pair<const Key, T>* operator->() const
            {
                return reinterpret_cast<const std::pair<const Key, T>*>(&slots_[index_].key);
            }

            ConstIterator& operator++()
            {
                ++index_;
                Advance();
                return *this;
            }

            ConstIterator operator++(int)
            {
                ConstIterator tmp(*this);
                ++index_;
                Advance();
                return tmp;
            }

            bool operator==(const ConstIterator& other) const
            {
                return slots_ == other.slots_ && index_ == other.index_;
            }

            bool operator!=(const ConstIterator& other) const
            {
                return !(*this == other);
            }
        };

        HashMap() noexcept
            : slots_(nullptr)
            , capacity_(0)
            , size_(0)
            , mask_(0)
            , allocator_()
        {
            slots_ = static_cast<Slot*>(std::malloc(InitialCapacity * sizeof(Slot)));
            for (size_t i = 0; i < InitialCapacity; ++i)
            {
                slots_[i].hash = 0;
            }
            capacity_ = InitialCapacity;
            mask_ = InitialCapacity - 1;
        }

        explicit HashMap(const Allocator& alloc) noexcept
            : slots_(nullptr)
            , capacity_(0)
            , size_(0)
            , mask_(0)
            , allocator_(alloc)
        {
            slots_ = static_cast<Slot*>(std::malloc(InitialCapacity * sizeof(Slot)));
            for (size_t i = 0; i < InitialCapacity; ++i)
            {
                slots_[i].hash = 0;
            }
            capacity_ = InitialCapacity;
            mask_ = InitialCapacity - 1;
        }

        HashMap(size_t count, const std::pair<const Key, T>& value, const Allocator& alloc = Allocator())
            : HashMap(alloc)
        {
            for (size_t i = 0; i < count; ++i)
            {
                Emplace(value.first, value.second);
            }
        }

        HashMap(std::initializer_list<std::pair<const Key, T>> init, const Allocator& alloc = Allocator())
            : HashMap(alloc)
        {
            for (const auto& p : init)
            {
                Emplace(p.first, p.second);
            }
        }

        HashMap(const HashMap& other)
            : slots_(nullptr)
            , capacity_(0)
            , size_(0)
            , mask_(0)
            , allocator_(other.allocator_)
        {
            slots_ = static_cast<Slot*>(std::malloc(other.capacity_ * sizeof(Slot)));
            for (size_t i = 0; i < other.capacity_; ++i)
            {
                if (other.slots_[i].IsEmpty())
                {
                    slots_[i].hash = 0;
                }
                else
                {
                    new (static_cast<void*>(&slots_[i].key)) Key(other.slots_[i].key);
                    new (static_cast<void*>(&slots_[i].value)) T(other.slots_[i].value);
                    slots_[i].hash = other.slots_[i].hash;
                }
            }
            capacity_ = other.capacity_;
            mask_ = other.mask_;
            size_ = other.size_;
        }

        HashMap(HashMap&& other) noexcept
            : slots_(other.slots_)
            , capacity_(other.capacity_)
            , size_(other.size_)
            , mask_(other.mask_)
            , allocator_(std::move(other.allocator_))
        {
            other.slots_ = nullptr;
            other.capacity_ = 0;
            other.size_ = 0;
            other.mask_ = 0;
        }

        ~HashMap()
        {
            Clear();
            std::free(slots_);
        }

        HashMap& operator=(const HashMap& other)
        {
            if (this != &other)
            {
                Clear();
                std::free(slots_);
                slots_ = static_cast<Slot*>(std::malloc(other.capacity_ * sizeof(Slot)));
                for (size_t i = 0; i < other.capacity_; ++i)
                {
                    if (other.slots_[i].IsEmpty())
                    {
                        slots_[i].hash = 0;
                    }
                    else
                    {
                        new (static_cast<void*>(&slots_[i].key)) Key(other.slots_[i].key);
                        new (static_cast<void*>(&slots_[i].value)) T(other.slots_[i].value);
                        slots_[i].hash = other.slots_[i].hash;
                    }
                }
                capacity_ = other.capacity_;
                mask_ = other.mask_;
                size_ = other.size_;
                allocator_ = other.allocator_;
            }
            return *this;
        }

        HashMap& operator=(HashMap&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                std::free(slots_);
                slots_ = other.slots_;
                capacity_ = other.capacity_;
                size_ = other.size_;
                mask_ = other.mask_;
                allocator_ = std::move(other.allocator_);

                other.slots_ = nullptr;
                other.capacity_ = 0;
                other.size_ = 0;
                other.mask_ = 0;
            }
            return *this;
        }

        HashMap& operator=(std::initializer_list<std::pair<const Key, T>> init)
        {
            Clear();
            for (const auto& p : init)
            {
                Emplace(p.first, p.second);
            }
            return *this;
        }

        T& operator[](const Key& key)
        {
            uint64_t h = Hash(key);
            size_t idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return slots_[idx].value;
                }
                idx = (idx + 1) & mask_;
            }
            EnsureCapacity();
            idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return slots_[idx].value;
                }
                idx = (idx + 1) & mask_;
            }
            new (static_cast<void*>(&slots_[idx].key)) Key(key);
            new (static_cast<void*>(&slots_[idx].value)) T();
            slots_[idx].hash = h;
            ++size_;
            return slots_[idx].value;
        }

        T& operator[](Key&& key)
        {
            uint64_t h = Hash(key);
            size_t idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return slots_[idx].value;
                }
                idx = (idx + 1) & mask_;
            }
            EnsureCapacity();
            idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return slots_[idx].value;
                }
                idx = (idx + 1) & mask_;
            }
            new (static_cast<void*>(&slots_[idx].key)) Key(std::move(key));
            new (static_cast<void*>(&slots_[idx].value)) T();
            slots_[idx].hash = h;
            ++size_;
            return slots_[idx].value;
        }

        T& At(const Key& key)
        {
            uint64_t h = Hash(key);
            size_t idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return slots_[idx].value;
                }
                idx = (idx + 1) & mask_;
            }
            throw std::out_of_range("HashMap::At: key not found");
        }

        const T& At(const Key& key) const
        {
            uint64_t h = Hash(key);
            size_t idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return slots_[idx].value;
                }
                idx = (idx + 1) & mask_;
            }
            throw std::out_of_range("HashMap::At: key not found");
        }

        template <typename... Args>
        std::pair<Iterator, bool> Emplace(const Key& key, Args&&... args)
        {
            uint64_t h = Hash(key);
            size_t idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return {Iterator(slots_, capacity_, idx), false};
                }
                idx = (idx + 1) & mask_;
            }
            EnsureCapacity();
            idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return {Iterator(slots_, capacity_, idx), false};
                }
                idx = (idx + 1) & mask_;
            }
            new (static_cast<void*>(&slots_[idx].key)) Key(key);
            new (static_cast<void*>(&slots_[idx].value)) T(std::forward<Args>(args)...);
            slots_[idx].hash = h;
            ++size_;
            return {Iterator(slots_, capacity_, idx), true};
        }

        template <typename... Args>
        std::pair<Iterator, bool> Emplace(Key&& key, Args&&... args)
        {
            uint64_t h = Hash(key);
            size_t idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return {Iterator(slots_, capacity_, idx), false};
                }
                idx = (idx + 1) & mask_;
            }
            EnsureCapacity();
            idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return {Iterator(slots_, capacity_, idx), false};
                }
                idx = (idx + 1) & mask_;
            }
            new (static_cast<void*>(&slots_[idx].key)) Key(std::move(key));
            new (static_cast<void*>(&slots_[idx].value)) T(std::forward<Args>(args)...);
            slots_[idx].hash = h;
            ++size_;
            return {Iterator(slots_, capacity_, idx), true};
        }

        Iterator Find(const Key& key)
        {
            uint64_t h = Hash(key);
            size_t idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return Iterator(slots_, capacity_, idx);
                }
                idx = (idx + 1) & mask_;
            }
            return End();
        }

        ConstIterator Find(const Key& key) const
        {
            uint64_t h = Hash(key);
            size_t idx = static_cast<size_t>(h) & mask_;
            while (slots_[idx].hash != 0)
            {
                if (slots_[idx].hash == h && slots_[idx].key == key)
                {
                    return ConstIterator(slots_, capacity_, idx);
                }
                idx = (idx + 1) & mask_;
            }
            return Cend();
        }

        SizeType Count(const Key& key) const
        {
            return Find(key) != Cend() ? 1 : 0;
        }

        void Clear() noexcept
        {
            for (size_t i = 0; i < capacity_; ++i)
            {
                if (!slots_[i].IsEmpty())
                {
                    slots_[i].key.~Key();
                    slots_[i].value.~T();
                    slots_[i].hash = 0;
                }
            }
            size_ = 0;
        }

        void Reserve(size_t count)
        {
            size_t needed = RoundUpPowerOfTwo(count * 1000 / MaxLoadPermille);
            if (needed > capacity_)
            {
                Rehash(needed);
            }
        }

        void Rehash(size_t count)
        {
            size_t needed = RoundUpPowerOfTwo(count);
            if (needed > capacity_)
            {
                Rehash(needed);
            }
        }

        SizeType BucketCount() const noexcept
        {
            return capacity_;
        }

        SizeType Size() const noexcept
        {
            return size_;
        }

        SizeType MaxSize() const noexcept
        {
            return static_cast<size_t>(-1) / 2 / sizeof(Slot);
        }

        bool Empty() const noexcept
        {
            return size_ == 0;
        }

        float LoadFactor() const noexcept
        {
            return capacity_ == 0 ? 0.0f : static_cast<float>(size_) / static_cast<float>(capacity_);
        }

        Iterator Begin()
        {
            return Iterator(slots_, capacity_, 0);
        }

        ConstIterator Cbegin() const
        {
            return ConstIterator(slots_, capacity_, 0);
        }

        Iterator End()
        {
            return Iterator(slots_, capacity_, capacity_);
        }

        ConstIterator Cend() const
        {
            return ConstIterator(slots_, capacity_, capacity_);
        }

        void Swap(HashMap& other) noexcept
        {
            using std::swap;
            swap(slots_, other.slots_);
            swap(capacity_, other.capacity_);
            swap(size_, other.size_);
            swap(mask_, other.mask_);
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

    template <typename K, typename T, typename A>
    void Swap(HashMap<K, T, A>& lhs, HashMap<K, T, A>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Containers