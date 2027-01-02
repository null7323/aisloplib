#pragma once

// ============================================================================
//  ASL/Collections/CircularArray.h
//  CircularArray<T, Allocator> —— 可增长的双端环形数组
//
//  与既有容器的区别
//  --------------------------------------------------------------------------
//  * CircularBuffer<T> 是**定容覆写**语义（满了 PushBack 会挤掉最老元素）；
//  * Queue<T> 是只能尾进头出的 FIFO 门面；
//  * CircularArray 是通用的**可增长双端序列**：容量按 2 的幂扩张，
//    PushFront / PushBack / PopFront / PopBack 都是均摊 O(1)，
//    随机访问 O(1)，并且支持任意下标的插入与删除。
//
//  实现要点
//  --------------------------------------------------------------------------
//  * head + 逻辑下标按位与（capacity 恒为 2 的幂），避免取模；
//  * 扩容时一次性把元素整理成从 0 开始的线性序列，head 归零；
//  * 插入/删除时先 Reserve 保证容量，避免"占位元素的引用在扩容后失效"。
// ============================================================================

#include "../Core/Traits.h"
#include "../Core/Types.h"
#include "../Memory/Allocator.h"
#include "../Memory/Memory.h"
#include "../Runtime/Exceptions.h"

#include <utility>

namespace ASL::Collections
{
    /// <summary>可增长的双端环形数组。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="Allocator">元素分配器。</typeparam>
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    class CircularArray
    {
    private:
        /// <summary>元素分配器 traits。</summary>
        using AllocTraits = ASL::Memory::AllocatorTraits<Allocator>;
        /// <summary>内存操作工具。</summary>
        using Operations = ASL::Memory::MemoryOperations;

        /// <summary>保存 <c>slots_</c> 的状态；类型与取值范围见声明。</summary>
        T* slots_ = nullptr;
        /// <summary>保存 <c>head_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType head_ = 0;
        /// <summary>保存 <c>elementCount_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType elementCount_ = 0;
        /// <summary>保存 <c>capacity_</c> 的状态；类型与取值范围见声明。</summary>
        SizeType capacity_ = 0;   // 恒为 2 的幂，0 表示尚未分配

        /// <summary>起始容量。</summary>
        static constexpr SizeType MinimumCapacity = 8;

        /// <summary>把容量规整到不小于 requested 的 2 的幂。</summary>
        /// <param name="requested">期望容量。</param>
        /// <returns>规整后的容量。</returns>
        [[nodiscard]] static SizeType NormalizeCapacity(SizeType requested) noexcept
        {
            const SizeType target = requested < MinimumCapacity ? MinimumCapacity : requested;
            return BitOperations::RoundUpToPowerOfTwo(target);
        }

        /// <summary>逻辑下标到物理槽位的映射。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>物理槽位。</returns>
        [[nodiscard]] SizeType Physical(SizeType index) const noexcept
        {
            return (head_ + index) & (capacity_ - 1);
        }

        /// <summary>取逻辑下标对应的元素引用。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& Slot(SizeType index) noexcept { return slots_[Physical(index)]; }

        /// <summary>取逻辑下标对应的常量元素引用。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素常量引用。</returns>
        [[nodiscard]] const T& Slot(SizeType index) const noexcept { return slots_[Physical(index)]; }

        /// <summary>扩容并把元素整理成从 0 开始的线性序列。</summary>
        /// <param name="newCapacity">新的 2 的幂容量。</param>
        void Reallocate(SizeType newCapacity)
        {
            T* fresh = AllocTraits::Allocate(newCapacity);
            if (fresh == nullptr)
            {
                Runtime::ThrowHelpers::ThrowOutOfMemory();
            }
            for (SizeType i = 0; i < elementCount_; ++i)
            {
                Operations::ConstructAt(fresh + i, std::move(Slot(i)));
                Operations::DestroyAt(&Slot(i));
            }
            if (slots_ != nullptr)
            {
                AllocTraits::Deallocate(slots_, capacity_);
            }
            slots_ = fresh;
            capacity_ = newCapacity;
            head_ = 0;
        }

        /// <summary>确保至少能容纳 required 个元素。</summary>
        /// <param name="required">所需容量。</param>
        void EnsureCapacity(SizeType required)
        {
            if (required > capacity_)
            {
                Reallocate(NormalizeCapacity(required));
            }
        }

        /// <summary>销毁所有元素并释放缓冲。</summary>
        void Release() noexcept
        {
            for (SizeType i = 0; i < elementCount_; ++i)
            {
                Operations::DestroyAt(&Slot(i));
            }
            if (slots_ != nullptr)
            {
                AllocTraits::Deallocate(slots_, capacity_);
            }
            slots_ = nullptr;
            head_ = 0;
            elementCount_ = 0;
            capacity_ = 0;
        }

        template <typename TValue>
        /// <summary>在下标处插入的共用实现（尾部占位 + 右移）。</summary>
        /// <param name="index">插入位置。</param>
        /// <param name="value">待插入值。</param>
        void InsertAt(SizeType index, TValue&& value)
        {
            if (index > elementCount_)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("index");
            }
            // 先扩容再取末元素引用，否则 Reallocate 会让引用失效
            EnsureCapacity(elementCount_ + 1);
            if (elementCount_ == 0)
            {
                // 空数组时 head_ 可能停在任意槽位（PopFront 会推进它）。
                // 必须先把 head 归零，否则写入 slots_[0] 与 Slot(0) 读到
                // 的不是同一个位置，会取到已析构槽里的旧值。
                head_ = 0;
                Operations::ConstructAt(slots_, std::forward<TValue>(value));
                elementCount_ = 1;
                return;
            }
            T placeholder = Slot(elementCount_ - 1);
            Operations::ConstructAt(slots_ + Physical(elementCount_), std::move(placeholder));
            ++elementCount_;
            for (SizeType i = elementCount_ - 1; i > index; --i)
            {
                Slot(i) = std::move(Slot(i - 1));
            }
            Slot(index) = std::forward<TValue>(value);
        }

    public:
        /// <summary>构造空数组。</summary>
        CircularArray() = default;

        /// <summary>析构，释放全部元素与缓冲。</summary>
        ~CircularArray() { Release(); }

        /// <summary>拷贝构造。</summary>
        /// <param name="other">源数组。</param>
        CircularArray(const CircularArray& other)
        {
            EnsureCapacity(other.elementCount_);
            for (SizeType i = 0; i < other.elementCount_; ++i)
            {
                PushBack(other[i]);
            }
        }

        /// <summary>拷贝赋值。</summary>
        /// <param name="other">源数组。</param>
        /// <returns>自身引用。</returns>
        CircularArray& operator=(const CircularArray& other)
        {
            if (this != &other)
            {
                CircularArray copy(other);
                Swap(copy);
            }
            return *this;
        }

        /// <summary>移动构造。</summary>
        /// <param name="other">源数组。</param>
        CircularArray(CircularArray&& other) noexcept
            : slots_(other.slots_)
            , head_(other.head_)
            , elementCount_(other.elementCount_)
            , capacity_(other.capacity_)
        {
            other.slots_ = nullptr;
            other.head_ = 0;
            other.elementCount_ = 0;
            other.capacity_ = 0;
        }

        /// <summary>移动赋值。</summary>
        /// <param name="other">源数组。</param>
        /// <returns>自身引用。</returns>
        CircularArray& operator=(CircularArray&& other) noexcept
        {
            if (this != &other)
            {
                Release();
                slots_ = other.slots_;
                head_ = other.head_;
                elementCount_ = other.elementCount_;
                capacity_ = other.capacity_;
                other.slots_ = nullptr;
                other.head_ = 0;
                other.elementCount_ = 0;
                other.capacity_ = 0;
            }
            return *this;
        }

        /// <summary>元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return elementCount_; }

        /// <summary>是否为空。</summary>
        /// <returns>为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return elementCount_ == 0; }

        /// <summary>当前容量（恒为 2 的幂）。</summary>
        /// <returns>容量。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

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

        /// <summary>尾部追加（均摊 O(1)）。</summary>
        /// <param name="value">待追加值。</param>
        void PushBack(const T& value)
        {
            EnsureCapacity(elementCount_ + 1);
            Operations::ConstructAt(slots_ + Physical(elementCount_), value);
            ++elementCount_;
        }

        /// <summary>尾部追加（右值）。</summary>
        /// <param name="value">待追加值。</param>
        void PushBack(T&& value)
        {
            EnsureCapacity(elementCount_ + 1);
            Operations::ConstructAt(slots_ + Physical(elementCount_), std::move(value));
            ++elementCount_;
        }

        /// <summary>头部追加（O(1)）。</summary>
        /// <param name="value">待插入值。</param>
        void PushFront(const T& value)
        {
            EnsureCapacity(elementCount_ + 1);
            head_ = (head_ - 1) & (capacity_ - 1);
            Operations::ConstructAt(slots_ + head_, value);
            ++elementCount_;
        }

        /// <summary>头部追加（右值，O(1)）。</summary>
        /// <param name="value">待插入值。</param>
        void PushFront(T&& value)
        {
            EnsureCapacity(elementCount_ + 1);
            head_ = (head_ - 1) & (capacity_ - 1);
            Operations::ConstructAt(slots_ + head_, std::move(value));
            ++elementCount_;
        }

        /// <summary>删除首元素（O(1)）。</summary>
        void PopFront() noexcept
        {
            if (elementCount_ == 0) { return; }
            Operations::DestroyAt(slots_ + head_);
            head_ = (head_ + 1) & (capacity_ - 1);
            --elementCount_;
        }

        /// <summary>删除末元素（O(1)）。</summary>
        void PopBack() noexcept
        {
            if (elementCount_ == 0) { return; }
            Operations::DestroyAt(&Slot(elementCount_ - 1));
            --elementCount_;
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
            if (index < elementCount_ / 2)
            {
                for (SizeType i = index; i > 0; --i)
                {
                    Slot(i) = std::move(Slot(i - 1));
                }
                PopFront();
            }
            else
            {
                for (SizeType i = index; i + 1 < elementCount_; ++i)
                {
                    Slot(i) = std::move(Slot(i + 1));
                }
                PopBack();
            }
        }

        /// <summary>删除下标处的元素（.NET 风格别名）。</summary>
        /// <param name="index">元素下标。</param>
        void RemoveAt(SizeType index) { Erase(index); }

        /// <summary>清空元素但保留缓冲。</summary>
        void Clear() noexcept
        {
            for (SizeType i = 0; i < elementCount_; ++i)
            {
                Operations::DestroyAt(&Slot(i));
            }
            elementCount_ = 0;
            head_ = 0;
        }

        /// <summary>预留至少 count 个元素的容量。</summary>
        /// <param name="count">期望容量。</param>
        void Reserve(SizeType count) { EnsureCapacity(count); }

        /// <summary>把容量收缩到刚好容纳现有元素。</summary>
        void TrimExcess()
        {
            if (elementCount_ == 0)
            {
                Release();
                return;
            }
            const SizeType target = NormalizeCapacity(elementCount_);
            if (target < capacity_)
            {
                Reallocate(target);
            }
        }

        /// <summary>与另一个数组交换内容。</summary>
        /// <param name="other">另一个数组。</param>
        void Swap(CircularArray& other) noexcept
        {
            T* tempSlots = slots_;
            slots_ = other.slots_;
            other.slots_ = tempSlots;
            const SizeType tempHead = head_;
            head_ = other.head_;
            other.head_ = tempHead;
            const SizeType tempCount = elementCount_;
            elementCount_ = other.elementCount_;
            other.elementCount_ = tempCount;
            const SizeType tempCapacity = capacity_;
            capacity_ = other.capacity_;
            other.capacity_ = tempCapacity;
        }
    };
}  // namespace ASL::Collections
