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
    // Deque<T, ChunkSize, Allocator>：分块双端队列
    // 特性：O(1) 两端插入/删除、分块连续内存（cache 友好）、支持随机访问。
    // ChunkSize 为每块元素数（模板参数，可调优）。
    // ============================================================================

    template <typename T, size_t ChunkSize = 64, typename Allocator = ASL::Memory::FreeAllocator<T>>
    class Deque
    {
        static_assert(ChunkSize > 0, "ChunkSize must be greater than zero.");

    private:
        using AllocTraits = std::allocator_traits<Allocator>;

        struct Chunk
        {
            T data[ChunkSize];
        };

        Chunk** map_;          // 指向各块的指针数组
        size_t mapCapacity_;    // map 容量（块数）
        size_t size_;           // 元素总数
        size_t frontChunk_;     // 第一个含有元素的块索引
        size_t frontOffset_;    // 第一个元素在块内的偏移
        size_t backChunk_;      // 最后一个含有元素的块索引（含）
        size_t backOffset_;     // 最后一个元素在块内的偏移（含）

        Allocator allocator_;

        static constexpr size_t MinMapCapacity = 4;

        Chunk* AllocateChunk()
        {
            void* memory = AllocTraits::Allocate(allocator_, 1);
            // 注：allocator 的 Allocate 语义为元素个数；这里借用其分配原语。
            // 为保证与 FreeAllocator 等兼容，直接用 malloc 分配块。
            (void)memory;
            return static_cast<Chunk*>(std::malloc(sizeof(Chunk)));
        }

        void DeallocateChunk(Chunk* chunk) noexcept
        {
            std::free(chunk);
        }

        void EnsureMapCapacity(size_t requiredChunks)
        {
            if (requiredChunks <= mapCapacity_)
            {
                return;
            }

            size_t newCapacity = mapCapacity_ == 0 ? MinMapCapacity : mapCapacity_;
            while (newCapacity < requiredChunks)
            {
                newCapacity <<= 1;
            }

            Chunk** newMap = static_cast<Chunk**>(std::malloc(newCapacity * sizeof(Chunk*)));
            if (map_ != nullptr)
            {
                std::memcpy(newMap, map_, mapCapacity_ * sizeof(Chunk*));
                std::free(map_);
            }
            map_ = newMap;
            mapCapacity_ = newCapacity;
        }

        void GrowBack()
        {
            size_t nextChunk = backChunk_ + 1;
            if (nextChunk >= mapCapacity_ || map_[nextChunk] == nullptr)
            {
                // 需要分配新块
                if (nextChunk >= mapCapacity_)
                {
                    EnsureMapCapacity(nextChunk + 1);
                }
                map_[nextChunk] = AllocateChunk();
            }
            backChunk_ = nextChunk;
            backOffset_ = 0;
        }

        void GrowFront()
        {
            if (frontChunk_ == 0)
            {
                // 在 map 前部插入：整体平移
                ShiftMapRight(1);
            }
            --frontChunk_;
            map_[frontChunk_] = AllocateChunk();
            backOffset_ = ChunkSize - 1;
        }

        void ShiftMapRight(size_t shift)
        {
            size_t newFront = frontChunk_ + shift;
            if (newFront >= mapCapacity_)
            {
                EnsureMapCapacity(newFront + 1);
            }
            // 将 [frontChunk_, backChunk_] 平移到 [newFront, ...]
            if (frontChunk_ <= backChunk_)
            {
                size_t count = backChunk_ - frontChunk_ + 1;
                std::memmove(&map_[newFront], &map_[frontChunk_], count * sizeof(Chunk*));
                for (size_t i = frontChunk_; i < newFront; ++i)
                {
                    map_[i] = nullptr;
                }
                backChunk_ = newFront + count - 1;
            }
            frontChunk_ = newFront;
        }

        void ShiftMapLeft(size_t shift)
        {
            size_t newFront = frontChunk_ - shift;
            if (frontChunk_ <= backChunk_)
            {
                size_t count = backChunk_ - frontChunk_ + 1;
                std::memmove(&map_[newFront], &map_[frontChunk_], count * sizeof(Chunk*));
            }
            frontChunk_ = newFront;
        }

        void DestroyRange(size_t chunkStart, size_t offsetStart, size_t chunkEnd, size_t offsetEnd)
        {
            if (chunkStart > chunkEnd)
            {
                return;
            }
            if (chunkStart == chunkEnd)
            {
                for (size_t i = offsetStart; i <= offsetEnd; ++i)
                {
                    AllocTraits::Destroy(allocator_, &map_[chunkStart]->data[i]);
                }
                return;
            }
            for (size_t i = offsetStart; i < ChunkSize; ++i)
            {
                AllocTraits::Destroy(allocator_, &map_[chunkStart]->data[i]);
            }
            for (size_t c = chunkStart + 1; c < chunkEnd; ++c)
            {
                for (size_t i = 0; i < ChunkSize; ++i)
                {
                    AllocTraits::Destroy(allocator_, &map_[c]->data[i]);
                }
            }
            for (size_t i = 0; i <= offsetEnd; ++i)
            {
                AllocTraits::Destroy(allocator_, &map_[chunkEnd]->data[i]);
            }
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
            Chunk** map_;
            size_t chunk_;
            size_t offset_;
            size_t chunkSize_;

            Iterator(Chunk** map, size_t chunk, size_t offset, size_t chunkSize) noexcept
                : map_(map)
                , chunk_(chunk)
                , offset_(offset)
                , chunkSize_(chunkSize)
            {}

            friend class Deque;
            friend class ConstIterator;

        public:
            Iterator() noexcept
                : map_(nullptr)
                , chunk_(0)
                , offset_(0)
                , chunkSize_(0)
            {}

            Reference operator*() const
            {
                return map_[chunk_]->data[offset_];
            }

            Pointer operator->() const
            {
                return &map_[chunk_]->data[offset_];
            }

            Iterator& operator++()
            {
                ++offset_;
                if (offset_ == chunkSize_)
                {
                    ++chunk_;
                    offset_ = 0;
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
                if (offset_ == 0)
                {
                    --chunk_;
                    offset_ = chunkSize_ - 1;
                }
                else
                {
                    --offset_;
                }
                return *this;
            }

            Iterator operator--(int)
            {
                Iterator tmp(*this);
                --(*this);
                return tmp;
            }

            Iterator& operator+=(DifferenceType n)
            {
                if (n >= 0)
                {
                    size_t total = offset_ + static_cast<size_t>(n);
                    chunk_ += total / chunkSize_;
                    offset_ = total % chunkSize_;
                }
                else
                {
                    size_t total = static_cast<size_t>(-n) - offset_;
                    chunk_ -= total / chunkSize_;
                    offset_ = chunkSize_ - (total % chunkSize_);
                    if (offset_ == chunkSize_)
                    {
                        offset_ = 0;
                        ++chunk_;
                    }
                }
                return *this;
            }

            Iterator operator+(DifferenceType n) const
            {
                Iterator tmp(*this);
                tmp += n;
                return tmp;
            }

            Iterator operator-(DifferenceType n) const
            {
                return *this + (-n);
            }

            DifferenceType operator-(const Iterator& other) const
            {
                return static_cast<DifferenceType>(
                    (chunk_ - other.chunk_) * chunkSize_ + (offset_ - other.offset_));
            }

            bool operator==(const Iterator& other) const
            {
                return map_ == other.map_ && chunk_ == other.chunk_ && offset_ == other.offset_;
            }

            bool operator!=(const Iterator& other) const
            {
                return !(*this == other);
            }
        };

        class ConstIterator
        {
        private:
            const Chunk* const* map_;
            size_t chunk_;
            size_t offset_;
            size_t chunkSize_;

            ConstIterator(const Chunk* const* map, size_t chunk, size_t offset, size_t chunkSize) noexcept
                : map_(map)
                , chunk_(chunk)
                , offset_(offset)
                , chunkSize_(chunkSize)
            {}

            friend class Deque;
            friend class Iterator;

        public:
            ConstIterator() noexcept
                : map_(nullptr)
                , chunk_(0)
                , offset_(0)
                , chunkSize_(0)
            {}

            ConstIterator(const Iterator& it) noexcept
                : map_(it.map_)
                , chunk_(it.chunk_)
                , offset_(it.offset_)
                , chunkSize_(it.chunkSize_)
            {}

            ConstReference operator*() const
            {
                return map_[chunk_]->data[offset_];
            }

            ConstPointer operator->() const
            {
                return &map_[chunk_]->data[offset_];
            }

            ConstIterator& operator++()
            {
                ++offset_;
                if (offset_ == chunkSize_)
                {
                    ++chunk_;
                    offset_ = 0;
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
                if (offset_ == 0)
                {
                    --chunk_;
                    offset_ = chunkSize_ - 1;
                }
                else
                {
                    --offset_;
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
                return map_ == other.map_ && chunk_ == other.chunk_ && offset_ == other.offset_;
            }

            bool operator!=(const ConstIterator& other) const
            {
                return !(*this == other);
            }
        };

        Deque() noexcept
            : map_(nullptr)
            , mapCapacity_(0)
            , size_(0)
            , frontChunk_(0)
            , frontOffset_(0)
            , backChunk_(0)
            , backOffset_(0)
            , allocator_()
        {}

        explicit Deque(const Allocator& alloc) noexcept
            : map_(nullptr)
            , mapCapacity_(0)
            , size_(0)
            , frontChunk_(0)
            , frontOffset_(0)
            , backChunk_(0)
            , backOffset_(0)
            , allocator_(alloc)
        {}

        Deque(size_t count, const T& value, const Allocator& alloc = Allocator())
            : map_(nullptr)
            , mapCapacity_(0)
            , size_(0)
            , frontChunk_(0)
            , frontOffset_(0)
            , backChunk_(0)
            , backOffset_(0)
            , allocator_(alloc)
        {
            for (size_t i = 0; i < count; ++i)
            {
                Push_back(value);
            }
        }

        Deque(std::initializer_list<T> init, const Allocator& alloc = Allocator())
            : map_(nullptr)
            , mapCapacity_(0)
            , size_(0)
            , frontChunk_(0)
            , frontOffset_(0)
            , backChunk_(0)
            , backOffset_(0)
            , allocator_(alloc)
        {
            for (const T& value : init)
            {
                Push_back(value);
            }
        }

        Deque(const Deque& other)
            : map_(nullptr)
            , mapCapacity_(0)
            , size_(0)
            , frontChunk_(0)
            , frontOffset_(0)
            , backChunk_(0)
            , backOffset_(0)
            , allocator_(other.allocator_)
        {
            for (ConstIterator it = other.Cbegin(); it != other.Cend(); ++it)
            {
                Push_back(*it);
            }
        }

        Deque(Deque&& other) noexcept
            : map_(other.map_)
            , mapCapacity_(other.mapCapacity_)
            , size_(other.size_)
            , frontChunk_(other.frontChunk_)
            , frontOffset_(other.frontOffset_)
            , backChunk_(other.backChunk_)
            , backOffset_(other.backOffset_)
            , allocator_(std::move(other.allocator_))
        {
            other.map_ = nullptr;
            other.mapCapacity_ = 0;
            other.size_ = 0;
        }

        ~Deque()
        {
            Clear();
            if (map_ != nullptr)
            {
                for (size_t i = 0; i < mapCapacity_; ++i)
                {
                    if (map_[i] != nullptr)
                    {
                        DeallocateChunk(map_[i]);
                    }
                }
                std::free(map_);
            }
        }

        Deque& operator=(const Deque& other)
        {
            if (this != &other)
            {
                Clear();
                for (ConstIterator it = other.Cbegin(); it != other.Cend(); ++it)
                {
                    Push_back(*it);
                }
            }
            return *this;
        }

        Deque& operator=(Deque&& other) noexcept
        {
            if (this != &other)
            {
                Clear();
                if (map_ != nullptr)
                {
                    for (size_t i = 0; i < mapCapacity_; ++i)
                    {
                        if (map_[i] != nullptr)
                        {
                            DeallocateChunk(map_[i]);
                        }
                    }
                    std::free(map_);
                }

                map_ = other.map_;
                mapCapacity_ = other.mapCapacity_;
                size_ = other.size_;
                frontChunk_ = other.frontChunk_;
                frontOffset_ = other.frontOffset_;
                backChunk_ = other.backChunk_;
                backOffset_ = other.backOffset_;
                allocator_ = std::move(other.allocator_);

                other.map_ = nullptr;
                other.mapCapacity_ = 0;
                other.size_ = 0;
            }
            return *this;
        }

        void Push_back(const T& value)
        {
            if (size_ == 0)
            {
                EnsureMapCapacity(1);
                map_[0] = AllocateChunk();
                frontChunk_ = 0;
                backChunk_ = 0;
                frontOffset_ = 0;
                backOffset_ = 0;
            }
            else if (backOffset_ + 1 < ChunkSize)
            {
                ++backOffset_;
            }
            else
            {
                GrowBack();
            }
            AllocTraits::Construct(allocator_, &map_[backChunk_]->data[backOffset_], value);
            ++size_;
        }

        void Push_back(T&& value)
        {
            if (size_ == 0)
            {
                EnsureMapCapacity(1);
                map_[0] = AllocateChunk();
                frontChunk_ = 0;
                backChunk_ = 0;
                frontOffset_ = 0;
                backOffset_ = 0;
            }
            else if (backOffset_ + 1 < ChunkSize)
            {
                ++backOffset_;
            }
            else
            {
                GrowBack();
            }
            AllocTraits::Construct(allocator_, &map_[backChunk_]->data[backOffset_], std::move(value));
            ++size_;
        }

        void Push_front(const T& value)
        {
            if (size_ == 0)
            {
                Push_back(value);
                return;
            }
            if (frontOffset_ > 0)
            {
                --frontOffset_;
            }
            else
            {
                GrowFront();
            }
            AllocTraits::Construct(allocator_, &map_[frontChunk_]->data[frontOffset_], value);
            ++size_;
        }

        void Push_front(T&& value)
        {
            if (size_ == 0)
            {
                Push_back(std::move(value));
                return;
            }
            if (frontOffset_ > 0)
            {
                --frontOffset_;
            }
            else
            {
                GrowFront();
            }
            AllocTraits::Construct(allocator_, &map_[frontChunk_]->data[frontOffset_], std::move(value));
            ++size_;
        }

        template <typename... Args>
        void Emplace_back(Args&&... args)
        {
            if (size_ == 0)
            {
                EnsureMapCapacity(1);
                map_[0] = AllocateChunk();
                frontChunk_ = 0;
                backChunk_ = 0;
                frontOffset_ = 0;
                backOffset_ = 0;
            }
            else if (backOffset_ + 1 < ChunkSize)
            {
                ++backOffset_;
            }
            else
            {
                GrowBack();
            }
            AllocTraits::Construct(allocator_, &map_[backChunk_]->data[backOffset_], std::forward<Args>(args)...);
            ++size_;
        }

        void Pop_back() noexcept
        {
            if (size_ == 0)
            {
                return;
            }
            AllocTraits::Destroy(allocator_, &map_[backChunk_]->data[backOffset_]);
            --size_;
            if (size_ == 0)
            {
                frontOffset_ = 0;
                backOffset_ = 0;
            }
            else if (backOffset_ == 0)
            {
                --backChunk_;
                backOffset_ = ChunkSize - 1;
            }
            else
            {
                --backOffset_;
            }
        }

        void Pop_front() noexcept
        {
            if (size_ == 0)
            {
                return;
            }
            AllocTraits::Destroy(allocator_, &map_[frontChunk_]->data[frontOffset_]);
            --size_;
            if (size_ == 0)
            {
                frontOffset_ = 0;
                backOffset_ = 0;
                return;
            }
            if (frontOffset_ + 1 < ChunkSize)
            {
                ++frontOffset_;
            }
            else
            {
                ++frontChunk_;
                frontOffset_ = 0;
            }
        }

        void Clear() noexcept
        {
            if (size_ == 0)
            {
                return;
            }
            DestroyRange(frontChunk_, frontOffset_, backChunk_, backOffset_);
            size_ = 0;
            frontOffset_ = 0;
            backOffset_ = 0;
        }

        Reference Front()
        {
            return map_[frontChunk_]->data[frontOffset_];
        }

        ConstReference Front() const
        {
            return map_[frontChunk_]->data[frontOffset_];
        }

        Reference Back()
        {
            return map_[backChunk_]->data[backOffset_];
        }

        ConstReference Back() const
        {
            return map_[backChunk_]->data[backOffset_];
        }

        Reference At(size_t index)
        {
            size_t chunk = frontChunk_ + (frontOffset_ + index) / ChunkSize;
            size_t offset = (frontOffset_ + index) % ChunkSize;
            return map_[chunk]->data[offset];
        }

        ConstReference At(size_t index) const
        {
            size_t chunk = frontChunk_ + (frontOffset_ + index) / ChunkSize;
            size_t offset = (frontOffset_ + index) % ChunkSize;
            return map_[chunk]->data[offset];
        }

        Reference operator[](size_t index)
        {
            return At(index);
        }

        ConstReference operator[](size_t index) const
        {
            return At(index);
        }

        Iterator Begin()
        {
            return Iterator(map_, frontChunk_, frontOffset_, ChunkSize);
        }

        ConstIterator Cbegin() const
        {
            return ConstIterator(map_, frontChunk_, frontOffset_, ChunkSize);
        }

        Iterator End()
        {
            size_t endChunk = backChunk_;
            size_t endOffset = backOffset_ + 1;
            if (endOffset == ChunkSize)
            {
                endChunk = backChunk_ + 1;
                endOffset = 0;
            }
            return Iterator(map_, endChunk, endOffset, ChunkSize);
        }

        ConstIterator Cend() const
        {
            size_t endChunk = backChunk_;
            size_t endOffset = backOffset_ + 1;
            if (endOffset == ChunkSize)
            {
                endChunk = backChunk_ + 1;
                endOffset = 0;
            }
            return ConstIterator(map_, endChunk, endOffset, ChunkSize);
        }

        bool Empty() const noexcept
        {
            return size_ == 0;
        }

        SizeType Size() const noexcept
        {
            return size_;
        }

        void Swap(Deque& other) noexcept
        {
            using std::swap;
            swap(map_, other.map_);
            swap(mapCapacity_, other.mapCapacity_);
            swap(size_, other.size_);
            swap(frontChunk_, other.frontChunk_);
            swap(frontOffset_, other.frontOffset_);
            swap(backChunk_, other.backChunk_);
            swap(backOffset_, other.backOffset_);
            swap(allocator_, other.allocator_);
        }
    };

    template <typename T, size_t C, typename A>
    void Swap(Deque<T, C, A>& lhs, Deque<T, C, A>& rhs) noexcept
    {
        lhs.Swap(rhs);
    }

}  // namespace ASL::Containers