// ============================================================================
//  ASL/Scripting/ReadyQueueFast.h
//  事件循环就绪队列：定长环形 UInt32 ID、O(1) 入队出队与线性移除
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  脚本事件循环与 Promise 调度器需要频繁把就绪任务 ID 入队并按 FIFO
//  取出。通用队列每次扩容可能移动元素；本文件在调用方提供的定长数组上
//  维护环形缓冲，容量固定、失败显式返回 false，并额外支持 Contains 与
//  Remove 用于取消尚未执行的任务。
// ============================================================================
#ifndef ASL_SCRIPTING_READYQUEUEFAST_H
#define ASL_SCRIPTING_READYQUEUEFAST_H

#include "../Core/Types.h"

namespace ASL::Scripting
{
    /// <summary>绑定外部数组的定长 FIFO 就绪 ID 队列。</summary>
    class ReadyQueueFast final
    {
    public:
        /// <summary>构造未绑定的空队列。</summary>
        ReadyQueueFast() noexcept = default;

        /// <summary>绑定外部缓冲并重置队列。</summary>
        /// <param name="storage">UInt32 数组。</param>
        /// <param name="capacity">容量，必须大于 0。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt32* storage, SizeType capacity) noexcept
        {
            if (storage == nullptr || capacity == 0) { return false; }
            storage_ = storage;
            capacity_ = capacity;
            Clear();
            return true;
        }

        /// <summary>清空队列（不改动底层数组）。</summary>
        void Clear() noexcept { head_ = 0; count_ = 0; }

        /// <summary>当前元素数。</summary>
        /// <returns>队列长度。</returns>
        [[nodiscard]] SizeType Count() const noexcept { return count_; }

        /// <summary>队列容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>队列是否为空。</summary>
        /// <returns>长度为 0 返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return count_ == 0; }

        /// <summary>队列是否已满。</summary>
        /// <returns>长度等于容量返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return storage_ == nullptr || count_ == capacity_;
        }

        /// <summary>入队一个任务 ID。</summary>
        /// <param name="id">任务 ID。</param>
        /// <returns>未满返回 true；未绑定或已满返回 false。</returns>
        [[nodiscard]] bool Push(UInt32 id) noexcept
        {
            if (storage_ == nullptr || count_ >= capacity_) { return false; }
            const SizeType tail = (head_ + count_) % capacity_;
            storage_[tail] = id;
            ++count_;
            return true;
        }

        /// <summary>出队最早入队的任务 ID。</summary>
        /// <param name="id">成功时写入任务 ID。</param>
        /// <returns>非空返回 true；空队列返回 false 且不改输出。</returns>
        [[nodiscard]] bool Pop(UInt32& id) noexcept
        {
            if (count_ == 0) { return false; }
            id = storage_[head_];
            head_ = (head_ + 1) % capacity_;
            --count_;
            return true;
        }

        /// <summary>读取队首元素而不出队。</summary>
        /// <param name="id">成功时写入任务 ID。</param>
        /// <returns>非空返回 true。</returns>
        [[nodiscard]] bool Peek(UInt32& id) const noexcept
        {
            if (count_ == 0) { return false; }
            id = storage_[head_];
            return true;
        }

        /// <summary>判断队列是否包含指定 ID。</summary>
        /// <param name="id">目标 ID。</param>
        /// <returns>存在返回 true。</returns>
        [[nodiscard]] bool Contains(UInt32 id) const noexcept
        {
            for (SizeType i = 0; i < count_; ++i)
            {
                if (storage_[(head_ + i) % capacity_] == id) { return true; }
            }
            return false;
        }

        /// <summary>移除队列中第一个匹配的 ID 并前移后续元素。</summary>
        /// <param name="id">目标 ID。</param>
        /// <returns>找到并移除返回 true；未找到返回 false。</returns>
        [[nodiscard]] bool Remove(UInt32 id) noexcept
        {
            for (SizeType i = 0; i < count_; ++i)
            {
                const SizeType pos = (head_ + i) % capacity_;
                if (storage_[pos] != id) { continue; }
                for (SizeType j = i; j + 1 < count_; ++j)
                {
                    const SizeType from = (head_ + j + 1) % capacity_;
                    const SizeType to = (head_ + j) % capacity_;
                    storage_[to] = storage_[from];
                }
                --count_;
                return true;
            }
            return false;
        }

    private:
        UInt32* storage_ = nullptr;
        SizeType capacity_ = 0;
        SizeType head_ = 0;
        SizeType count_ = 0;
    };
}  // namespace ASL::Scripting

#endif  // ASL_SCRIPTING_READYQUEUEFAST_H
