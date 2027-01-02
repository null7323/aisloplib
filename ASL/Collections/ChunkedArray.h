#pragma once

// ============================================================================
//  ASL/Collections/ChunkedArray.h
//  ChunkedArray<T, Allocator, ChunkSize> —— 分块连续数组
//
//  与 List / Deque 的区别
//  --------------------------------------------------------------------------
//  * List<T> 扩容时整体搬迁，已有元素的地址会失效；
//  * Deque<T> 是块表 + 前后双向偏移，两端都是 O(1)，但结构较复杂；
//  * ChunkedArray 把元素放进固定大小的块里，**追加永不搬迁已有元素**，
//    因此指向元素的引用/指针在 PushBack 之后依然有效；随机访问仍是 O(1)。
//    代价是内存不连续，且前端插入/删除是 O(n)（需要搬移元素）。
//
//  适合：需要稳定元素地址的大对象集合、稀疏增长的表、作为 Queue 的后端
//  （只用到 PushBack + PopFront 时，可以配合 CircularArray 比较取舍）。
//
//  接口与 Deque 兼容：Count / operator[] / Front / Back / PushBack / PopBack /
//  PushFront / PopFront / Insert(index) / Erase(index) / RemoveAt / Clear。
// ============================================================================

#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"
#include "../Runtime/Exceptions.h"
#include "List.h"

#include <utility>

namespace ASL::Collections
{
    /// <summary>固定块大小的分块数组；追加不使已有元素地址失效。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="Allocator">元素分配器。</typeparam>
    /// <typeparam name="ChunkSize">每块元素个数，默认 256。</typeparam>
    template <typename T,
              typename Allocator = ASL::Memory::DefaultAllocator<T>,
              SizeType ChunkSize = 256>
    class ChunkedArray
    {
        static_assert(ChunkSize > 0, "ChunkSize must be positive.");

    private:
        /// <summary>元素分配器 traits。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;
        /// <summary>内存操作工具。</summary>
        using Operations = ASL::Memory::MemoryOperations;

        /// <summary>保存 <c>chunks_</c> 的状态；类型与取值范围见声明。</summary>
        List<T*> chunks_;
        /// <summary>保存 <c>elementCount_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount_ = 0;

        /// <summary>确保逻辑下标 index 所在的块已经分配。</summary>
        /// <param name="index">逻辑下标。</param>
        void EnsureChunk(SizeType index)
        {
            const SizeType needed = index / ChunkSize + 1;
            while (chunks_.Count() < needed)
            {
                T* block = AllocTraits::Allocate(ChunkSize);
                if (block == nullptr)
                {
                    Runtime::ThrowHelpers::ThrowOutOfMemory();
                }
                chunks_.Add(block);
            }
        }

        /// <summary>取逻辑下标对应的元素引用。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& Slot(SizeType index) noexcept
        {
            return chunks_[index / ChunkSize][index % ChunkSize];
        }

        /// <summary>取逻辑下标对应的常量元素引用。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素常量引用。</returns>
        [[nodiscard]] const T& Slot(SizeType index) const noexcept
        {
            return chunks_[index / ChunkSize][index % ChunkSize];
        }

        /// <summary>释放所有元素与块。</summary>
        void Release() noexcept
        {
            for (SizeType i = 0; i < elementCount_; ++i)
            {
                Operations::DestroyAt(&Slot(i));
            }
            elementCount_ = 0;
            for (SizeType i = 0; i < chunks_.Count(); ++i)
            {
                AllocTraits::Deallocate(chunks_[i], ChunkSize);
            }
            chunks_.Clear();
        }

        template <typename TValue>
        /// <summary>在下标处插入的共用实现。</summary>
        /// <param name="index">插入位置。</param>
        /// <param name="value">待插入值。</param>
        void InsertAt(SizeType index, TValue&& value)
        {
            if (index > elementCount_)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            if (elementCount_ == 0)
            {
                PushBack(std::forward<TValue>(value));
                return;
            }
            // 用末元素占位，再把 [index, end) 整体右移一格
            PushBack(Slot(elementCount_ - 1));
            for (SizeType i = elementCount_ - 1; i > index; --i)
            {
                Slot(i) = std::move(Slot(i - 1));
            }
            Slot(index) = std::forward<TValue>(value);
        }

    public:
        /// <summary>构造空数组。</summary>
        ChunkedArray() = default;

        /// <summary>析构，释放全部元素与块。</summary>
        ~ChunkedArray()
        {
            Release();
        }

        /// <summary>拷贝构造（逐元素深拷贝）。</summary>
        /// <param name="other">源数组。</param>
        ChunkedArray(const ChunkedArray& other)
        {
            for (SizeType i = 0; i < other.elementCount_; ++i)
            {
                PushBack(other[i]);
            }
        }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">源数组。</param>
        /// <returns>自身引用。</returns>
        ChunkedArray& operator=(const ChunkedArray& other)
        {
            if (this != &other)
            {
                ChunkedArray copy(other);
                Swap(copy);
            }
            return *this;
        }

        /// <summary>移动构造。</summary>
        /// <param name="other">源数组。</param>
        ChunkedArray(ChunkedArray&& other) noexcept
            : chunks_(std::move(other.chunks_))
            , elementCount_(other.elementCount_)
        {
            other.elementCount_ = 0;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源数组。</param>
        /// <returns>自身引用。</returns>
        ChunkedArray& operator=(ChunkedArray&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                chunks_ = std::move(other.chunks_);
                elementCount_ = other.elementCount_;
                other.elementCount_ = 0;
            }
            return *this;
        }

        /// <summary>元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount_; }

        /// <summary>是否为空。</summary>
        /// <returns>为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return elementCount_ == 0; }

        /// <summary>当前已分配的总容量（块数 × 块大小）。</summary>
        /// <returns>可容纳的元素个数。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return chunks_.Count() * ChunkSize; }

        /// <summary>已分配的块数。</summary>
        /// <returns>块数。</returns>
        [[nodiscard]] SizeType ChunkCount() const noexcept { return chunks_.Count(); }

        /// <summary>每块的元素个数。</summary>
        /// <returns>编译期常量 ChunkSize。</returns>
        [[nodiscard]] static constexpr SizeType ElementsPerChunk() noexcept { return ChunkSize; }

        /// <summary>按下标访问元素。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& operator[](SizeType index) noexcept { return Slot(index); }

        /// <summary>按下标访问元素（常量）。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素常量引用。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const noexcept { return Slot(index); }

        /// <summary>首元素。</summary>
        /// <returns>首元素引用。</returns>
        [[nodiscard]] T& Front() noexcept { return Slot(0); }

        /// <summary>首元素（常量）。</summary>
        /// <returns>首元素常量引用。</returns>
        [[nodiscard]] const T& Front() const noexcept { return Slot(0); }

        /// <summary>末元素。</summary>
        /// <returns>末元素引用。</returns>
        [[nodiscard]] T& Back() noexcept { return Slot(elementCount_ - 1); }

        /// <summary>末元素（常量）。</summary>
        /// <returns>末元素常量引用。</returns>
        [[nodiscard]] const T& Back() const noexcept { return Slot(elementCount_ - 1); }

        /// <summary>尾部追加（O(1)，不搬迁已有元素）。</summary>
        /// <param name="value">待追加值。</param>
        void PushBack(const T& value)
        {
            EnsureChunk(elementCount_);
            Operations::ConstructAt(&Slot(elementCount_), value);
            ++elementCount_;
        }

        /// <summary>尾部追加（右值）。</summary>
        /// <param name="value">待追加值。</param>
        void PushBack(T&& value)
        {
            EnsureChunk(elementCount_);
            Operations::ConstructAt(&Slot(elementCount_), std::move(value));
            ++elementCount_;
        }

        /// <summary>头部插入（O(n)：需要整体右移）。</summary>
        /// <param name="value">待插入值。</param>
        void PushFront(const T& value) { InsertAt(0, value); }

        /// <summary>头部插入（右值，O(n)）。</summary>
        /// <param name="value">待插入值。</param>
        void PushFront(T&& value) { InsertAt(0, std::move(value)); }

        /// <summary>删除末元素。</summary>
        void PopBack() noexcept
        {
            if (elementCount_ == 0) { return; }
            --elementCount_;
            Operations::DestroyAt(&Slot(elementCount_));
        }

        /// <summary>删除首元素（O(n)：需要整体左移）。</summary>
        void PopFront() noexcept
        {
            if (elementCount_ == 0) { return; }
            for (SizeType i = 0; i + 1 < elementCount_; ++i)
            {
                Slot(i) = std::move(Slot(i + 1));
            }
            PopBack();
        }

        /// <summary>在下标处插入（拷贝版本）。</summary>
        /// <param name="index">插入位置。</param>
        /// <param name="value">待插入值。</param>
        void Insert(SizeType index, const T& value) { InsertAt(index, value); }

        /// <summary>在下标处插入（右值版本）。</summary>
        /// <param name="index">插入位置。</param>
        /// <param name="value">待插入值。</param>
        void Insert(SizeType index, T&& value) { InsertAt(index, std::move(value)); }

        /// <summary>删除下标处的元素。</summary>
        /// <param name="index">元素下标。</param>
        void Erase(SizeType index)
        {
            if (index >= elementCount_)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            for (SizeType i = index; i + 1 < elementCount_; ++i)
            {
                Slot(i) = std::move(Slot(i + 1));
            }
            PopBack();
        }

        /// <summary>删除下标处的元素（.NET 风格别名）。</summary>
        /// <param name="index">元素下标。</param>
        void RemoveAt(SizeType index) { Erase(index); }

        /// <summary>清空所有元素并释放块。</summary>
        void Clear() noexcept { Release(); }

        /// <summary>预留至少 count 个元素的块。</summary>
        /// <param name="count">期望容量。</param>
        void Reserve(SizeType count)
        {
            if (count > 0) { EnsureChunk(count - 1); }
        }

        /// <summary>与另一个数组交换内容。</summary>
        /// <param name="other">另一个数组。</param>
        void Swap(ChunkedArray& other) noexcept
        {
            chunks_.Swap(other.chunks_);
            const SizeType temp = elementCount_;
            elementCount_ = other.elementCount_;
            other.elementCount_ = temp;
        }
    };
}  // namespace ASL::Collections
