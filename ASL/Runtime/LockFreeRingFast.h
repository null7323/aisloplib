// ============================================================================
//  ASL/Runtime/LockFreeRingFast.h
//  单生产者单消费者无锁环形队列：acquire/release 游标与定长 UInt64 存储
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  运行时事件线程与工作线程之间常用单生产者单消费者队列传递任务 ID。
//  互斥锁在高吞吐下引入上下文切换；本文件用两个原子游标配合 acquire/
//  release 内存序实现无锁 SPSC 环形缓冲，容量固定、失败显式返回 false，
//  边界等待由调用方决定，不在库内自旋阻塞。
// ============================================================================
#ifndef ASL_RUNTIME_LOCKFREERINGFAST_H
#define ASL_RUNTIME_LOCKFREERINGFAST_H

#include "../Core/Types.h"

#include <atomic>

namespace ASL::Runtime
{
    /// <summary>单生产者单消费者 UInt64 无锁环形队列。</summary>
    class LockFreeRingFast final
    {
    public:
        /// <summary>构造未绑定的空队列。</summary>
        LockFreeRingFast() noexcept = default;

        /// <summary>绑定外部数组并重置游标（须在无并发访问时调用）。</summary>
        /// <param name="storage">UInt64 数组。</param>
        /// <param name="capacity">容量，必须大于 0。</param>
        /// <returns>参数合法返回 true。</returns>
        [[nodiscard]] bool Bind(UInt64* storage, SizeType capacity) noexcept
        {
            if (storage == nullptr || capacity == 0) { return false; }
            storage_ = storage;
            capacity_ = capacity;
            head_.store(0, std::memory_order_relaxed);
            tail_.store(0, std::memory_order_relaxed);
            return true;
        }

        /// <summary>当前已入队但未出队的数量（并发下为近似值）。</summary>
        /// <returns>约为 tail-head 的元素数。</returns>
        [[nodiscard]] SizeType Size() const noexcept
        {
            const SizeType head = head_.load(std::memory_order_acquire);
            const SizeType tail = tail_.load(std::memory_order_acquire);
            return tail >= head ? tail - head : 0;
        }

        /// <summary>队列容量。</summary>
        /// <returns>绑定容量；未绑定为 0。</returns>
        [[nodiscard]] SizeType Capacity() const noexcept { return capacity_; }

        /// <summary>只读快照判断是否为空（并发下为近似值）。</summary>
        /// <returns>快照为空返回 true。</returns>
        [[nodiscard]] bool IsEmpty() const noexcept { return Size() == 0; }

        /// <summary>只读快照判断是否已满（并发下为近似值）。</summary>
        /// <returns>快照已满或未绑定返回 true。</returns>
        [[nodiscard]] bool IsFull() const noexcept
        {
            return storage_ == nullptr || Size() >= capacity_;
        }

        /// <summary>生产者尝试入队一个值。</summary>
        /// <param name="value">待入队值。</param>
        /// <returns>未满返回 true；已满或未绑定返回 false。</returns>
        [[nodiscard]] bool TryPush(UInt64 value) noexcept
        {
            if (storage_ == nullptr) { return false; }
            const SizeType head = head_.load(std::memory_order_relaxed);
            const SizeType tail = tail_.load(std::memory_order_acquire);
            if (tail - head >= capacity_) { return false; }
            storage_[tail % capacity_] = value;
            tail_.store(tail + 1, std::memory_order_release);
            return true;
        }

        /// <summary>消费者尝试出队一个值。</summary>
        /// <param name="value">成功时写入出队值。</param>
        /// <returns>非空返回 true；空队列或未绑定返回 false。</returns>
        [[nodiscard]] bool TryPop(UInt64& value) noexcept
        {
            if (storage_ == nullptr) { return false; }
            const SizeType head = head_.load(std::memory_order_acquire);
            const SizeType tail = tail_.load(std::memory_order_relaxed);
            if (head >= tail) { return false; }
            value = storage_[head % capacity_];
            head_.store(head + 1, std::memory_order_release);
            return true;
        }

        /// <summary>无并发访问时重置游标。</summary>
        void Reset() noexcept
        {
            head_.store(0, std::memory_order_relaxed);
            tail_.store(0, std::memory_order_relaxed);
        }

    private:
        UInt64* storage_ = nullptr;
        SizeType capacity_ = 0;
        std::atomic<SizeType> head_{ 0 };
        std::atomic<SizeType> tail_{ 0 };
    };
}  // namespace ASL::Runtime

#endif  // ASL_RUNTIME_LOCKFREERINGFAST_H
