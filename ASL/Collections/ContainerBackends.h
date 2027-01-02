#pragma once

// ============================================================================
//  ASL/Collections/ContainerBackends.h
//  可插拔后端：让 Queue / Deque 的语义可以选用不同的底层容器
//
//  为什么不直接改 Queue / Deque
//  --------------------------------------------------------------------------
//  Queue<T> 与 Deque<T> 都是成熟实现，模板参数与 ABI 已被大量代码使用。
//  直接给它们塞第三个「后端」参数会牵动全部成员与现有实例化。
//  这里改用**薄适配器**：只要后端容器提供
//      Count / IsEmpty / operator[] / Front / Back /
//      PushFront / PushBack / PopFront / PopBack / Insert / Erase / Clear
//  就能套上 Queue 或 Deque 的语义，零运行时开销（全部内联转发）。
//
//  开箱即用的组合
//  --------------------------------------------------------------------------
//      ChunkedQueue<T>    = Queue over ChunkedArray  （元素地址稳定）
//      CircularQueue<T>   = Queue over CircularArray （双端 O(1)）
//      ChunkedDeque<T>    = Deque over ChunkedArray
//      CircularDeque<T>   = Deque over CircularArray
//
//  也可以写 QueueWith<T, MyContainer> / DequeWith<T, MyContainer> 自定义。
//  注意：ChunkedArray 的 PushFront / PopFront 是 O(n)（需要搬移），
//  把它当双端队列用时应优先选择 CircularArray。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "ChunkedArray.h"
#include "CircularArray.h"

#include <utility>

namespace ASL::Collections
{
    /// <summary>把任意顺序容器包装成 FIFO 队列。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TContainer">后端容器类型。</typeparam>
    template <typename T, typename TContainer>
    class BackendQueue
    {
    private:
        /// <summary>保存 <c>storage_</c> 的状态；类型与取值范围见声明。</summary>
        TContainer storage_;

    public:
        /// <summary>构造空队列。</summary>
        BackendQueue() = default;

        /// <summary>用已有后端容器构造。</summary>
        /// <param name="storage">后端容器。</param>
        explicit BackendQueue(TContainer storage)
            : storage_(std::move(storage))
        {}

        /// <summary>尾部入队。</summary>
        /// <param name="value">待入队值。</param>
        void Enqueue(const T& value) { storage_.PushBack(value); }

        /// <summary>尾部入队（右值）。</summary>
        /// <param name="value">待入队值。</param>
        void Enqueue(T&& value) { storage_.PushBack(std::move(value)); }

        /// <summary>尝试出队。</summary>
        /// <param name="value">输出参数。</param>
        /// <returns>队列非空并成功取出时返回 true。</returns>
        [[nodiscard]] bool TryDequeue(T& value)
        {
            if (storage_.IsEmpty()) { return false; }
            value = std::move(storage_.Front());
            storage_.PopFront();
            return true;
        }

        /// <summary>出队；队列为空时抛异常。</summary>
        /// <returns>队首元素。</returns>
        [[nodiscard]] T Dequeue()
        {
            if (storage_.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Queue is empty");
            }
            T value = std::move(storage_.Front());
            storage_.PopFront();
            return value;
        }

        /// <summary>查看队首元素。</summary>
        /// <returns>队首元素引用。</returns>
        [[nodiscard]] T& Peek() { return storage_.Front(); }

        /// <summary>查看队首元素（常量）。</summary>
        /// <returns>队首元素常量引用。</returns>
        [[nodiscard]] const T& Peek() const { return storage_.Front(); }

        /// <summary>尝试查看队首元素。</summary>
        /// <param name="value">输出参数。</param>
        /// <returns>队列非空时返回 true。</returns>
        [[nodiscard]] bool TryPeek(T& value) const
        {
            if (storage_.IsEmpty()) { return false; }
            value = storage_.Front();
            return true;
        }

        /// <summary>元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return storage_.Count(); }

        /// <summary>是否为空。</summary>
        /// <returns>为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return storage_.IsEmpty(); }

        /// <summary>清空队列。</summary>
        void Clear() { storage_.Clear(); }

        /// <summary>按下标访问（用于遍历，等同后端容器下标）。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& operator[](SizeType index) { return storage_[index]; }

        /// <summary>按下标访问（常量）。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素常量引用。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const { return storage_[index]; }

        /// <summary>访问底层容器。</summary>
        /// <returns>后端容器引用。</returns>
        [[nodiscard]] TContainer& Storage() noexcept { return storage_; }

        /// <summary>访问底层容器（常量）。</summary>
        /// <returns>后端容器常量引用。</returns>
        [[nodiscard]] const TContainer& Storage() const noexcept { return storage_; }

        /// <summary>与另一个队列交换内容。</summary>
        /// <param name="other">另一个队列。</param>
        void Swap(BackendQueue& other) noexcept { storage_.Swap(other.storage_); }
    };

    /// <summary>把任意顺序容器包装成双端队列语义。</summary>
    /// <typeparam name="T">元素类型。</typeparam>
    /// <typeparam name="TContainer">后端容器类型。</typeparam>
    template <typename T, typename TContainer>
    class BackendDeque
    {
    private:
        /// <summary>保存 <c>storage_</c> 的状态；类型与取值范围见声明。</summary>
        TContainer storage_;

    public:
        /// <summary>构造空双端队列。</summary>
        BackendDeque() = default;

        /// <summary>用已有后端容器构造。</summary>
        /// <param name="storage">后端容器。</param>
        explicit BackendDeque(TContainer storage)
            : storage_(std::move(storage))
        {}

        /// <summary>元素个数。</summary>
        /// <returns>元素个数。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return storage_.Count(); }

        /// <summary>是否为空。</summary>
        /// <returns>为空时返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return storage_.IsEmpty(); }

        /// <summary>按下标访问。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素引用。</returns>
        [[nodiscard]] T& operator[](SizeType index) { return storage_[index]; }

        /// <summary>按下标访问（常量）。</summary>
        /// <param name="index">逻辑下标。</param>
        /// <returns>元素常量引用。</returns>
        [[nodiscard]] const T& operator[](SizeType index) const { return storage_[index]; }

        /// <summary>首元素。</summary>
        /// <returns>首元素引用。</returns>
        [[nodiscard]] T& Front() { return storage_.Front(); }

        /// <summary>首元素（常量）。</summary>
        /// <returns>首元素常量引用。</returns>
        [[nodiscard]] const T& Front() const { return storage_.Front(); }

        /// <summary>末元素。</summary>
        /// <returns>末元素引用。</returns>
        [[nodiscard]] T& Back() { return storage_.Back(); }

        /// <summary>末元素（常量）。</summary>
        /// <returns>末元素常量引用。</returns>
        [[nodiscard]] const T& Back() const { return storage_.Back(); }

        /// <summary>头部追加。</summary>
        /// <param name="value">待插入值。</param>
        void PushFront(const T& value) { storage_.PushFront(value); }

        /// <summary>头部追加（右值）。</summary>
        /// <param name="value">待插入值。</param>
        void PushFront(T&& value) { storage_.PushFront(std::move(value)); }

        /// <summary>尾部追加。</summary>
        /// <param name="value">待追加值。</param>
        void PushBack(const T& value) { storage_.PushBack(value); }

        /// <summary>尾部追加（右值）。</summary>
        /// <param name="value">待追加值。</param>
        void PushBack(T&& value) { storage_.PushBack(std::move(value)); }

        /// <summary>删除首元素。</summary>
        void PopFront() { storage_.PopFront(); }

        /// <summary>删除末元素。</summary>
        void PopBack() { storage_.PopBack(); }

        /// <summary>在下标处插入。</summary>
        /// <param name="index">插入位置。</param>
        /// <param name="value">待插入值。</param>
        void Insert(SizeType index, const T& value) { storage_.Insert(index, value); }

        /// <summary>在下标处插入（右值）。</summary>
        /// <param name="index">插入位置。</param>
        /// <param name="value">待插入值。</param>
        void Insert(SizeType index, T&& value) { storage_.Insert(index, std::move(value)); }

        /// <summary>删除下标处元素。</summary>
        /// <param name="index">元素下标。</param>
        void Erase(SizeType index) { storage_.Erase(index); }

        /// <summary>删除下标处元素（.NET 风格别名）。</summary>
        /// <param name="index">元素下标。</param>
        void RemoveAt(SizeType index) { storage_.RemoveAt(index); }

        /// <summary>清空。</summary>
        void Clear() { storage_.Clear(); }

        /// <summary>访问底层容器。</summary>
        /// <returns>后端容器引用。</returns>
        [[nodiscard]] TContainer& Storage() noexcept { return storage_; }

        /// <summary>访问底层容器（常量）。</summary>
        /// <returns>后端容器常量引用。</returns>
        [[nodiscard]] const TContainer& Storage() const noexcept { return storage_; }

        /// <summary>与另一个双端队列交换内容。</summary>
        /// <param name="other">另一个双端队列。</param>
        void Swap(BackendDeque& other) noexcept { storage_.Swap(other.storage_); }
    };

    /// <summary>把 TContainer 作为 Queue 的后端。</summary>
    template <typename T, typename TContainer>
    using QueueWith = BackendQueue<T, TContainer>;

    /// <summary>把 TContainer 作为 Deque 的后端。</summary>
    template <typename T, typename TContainer>
    using DequeWith = BackendDeque<T, TContainer>;

    /// <summary>以 ChunkedArray 为后端的 FIFO 队列（元素地址稳定）。</summary>
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    using ChunkedQueue = BackendQueue<T, ChunkedArray<T, Allocator>>;

    /// <summary>以 CircularArray 为后端的 FIFO 队列（双端均摊 O(1)）。</summary>
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    using CircularQueue = BackendQueue<T, CircularArray<T, Allocator>>;

    /// <summary>以 ChunkedArray 为后端的双端队列。</summary>
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    using ChunkedDeque = BackendDeque<T, ChunkedArray<T, Allocator>>;

    /// <summary>以 CircularArray 为后端的双端队列。</summary>
    template <typename T, typename Allocator = ASL::Memory::DefaultAllocator<T>>
    using CircularDeque = BackendDeque<T, CircularArray<T, Allocator>>;
}  // namespace ASL::Collections
