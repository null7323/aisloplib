#pragma once

// ============================================================================
//  ASL/Collections/Concurrent/SpscRingBuffer.h
//  SpscRingBuffer<T> —— 单生产者 / 单消费者无锁环形缓冲（缓存行对齐）
//  （第 139 轮；对应 Memory/Buffers 建议"缓存行对齐 ring buffer"）
//
//  设计
//  --------------------------------------------------------------------------
//  1. **单调递增 64 位计数器**：head_/tail_ 只增不减，槽位 = 计数器 % 容量
//     ——不需要牺牲一个槽位区分空/满（差值就是元素数），也不需要 ABA 防护
//     （64 位以每纳秒一次操作计要约 584 年才回绕）；
//  2. **缓存行对齐**：head_/tail_ 各自 alignas(64) 独占一条缓存行。无填充时
//     两个 8 字节计数器几乎必然落在同一行——生产者每次发布 tail_ 都会把
//     消费者正在读的 head_ 所在行打成无效（伪共享），吞吐随核数上升反而
//     下降。static_assert 锁死 64 字节布局；
//  3. **内存序**：tail_ 发布用 release（保证槽位赋值先于计数器可见），
//     对端读取用 acquire；计数器自身读取在各自拥有者线程内用 relaxed；
//  4. **SPSC 约定**：TryPush 只允许生产者线程调用、TryPop 只允许消费者
//     线程调用——多生产者或多消费者是未定义行为（需要 MPMC 用
//     Threading::ConcurrentQueue，它是锁 + 条件变量的阻塞式实现）。
//
//  与库内其它环形结构的边界
//  --------------------------------------------------------------------------
//  * `CircularBuffer.h` 是单线程 Boost 风格容器：满了**覆盖最旧**、无线程
//    语义；本类满了 TryPush 返回 false（不覆盖），且天然跨线程；
//  * `Threading/ConcurrentQueue.h` 是 MPMC 阻塞队列（锁 + 条件变量）：
//    多生产者多消费者、空时阻塞；本类是非阻塞无锁 SPSC 专用形态。
//
//  对 T 的要求
//  --------------------------------------------------------------------------
//  默认可构造 + 可拷贝赋值：槽位随缓冲预构造（vector），Push 走赋值、
//  Pop 读走——不做 placement new/destroy，换取实现零脆弱点。
// ============================================================================

#include "../../Core/Types.h"

#include <atomic>
#include <vector>

namespace ASL::Collections::Concurrent
{
    /// <summary>
    /// 单生产者/单消费者无锁环形缓冲：缓存行对齐计数器 + 单调槽位游标。
    /// </summary>
    /// <remarks>
    /// 非阻塞语义：TryPush 在缓冲满时立即返回 false，TryPop 在缓冲空时立即
    /// 返回 false——调用方决定重试策略（自旋让位、退避或休眠）。
    /// <typeparam name="T">元素类型：默认可构造 + 可拷贝赋值。</typeparam>
    /// </remarks>
    template <typename T>
    class SpscRingBuffer final
    {
    private:
        /// <summary>独占一条缓存行的原子计数器（防伪共享）。</summary>
        struct alignas(64) PaddedCounter final
        {
            /// <summary>单调递增值（64 位，永不回绕到实用边界内）。</summary>
            std::atomic<UInt64> Value{0};
        };

        static_assert(sizeof(PaddedCounter) == 64,
                      "PaddedCounter must occupy exactly one cache line");

    public:
        /// <summary>构造指定容量的缓冲。</summary>
        /// <param name="capacity">容量（≥1，不足按 1 处理）。</param>
        explicit SpscRingBuffer(SizeType capacity)
            : storage_(capacity < 1 ? 1 : capacity)
        {
        }

        /// <summary>生产者线程：压入一个元素；缓冲满时立即返回 false。</summary>
        /// <param name="value">元素（拷贝赋值进槽位）。</param>
        /// <returns>成功入队返回 true。</returns>
        bool TryPush(const T& value)
        {
            const UInt64 tail = tail_.Value.load(std::memory_order_relaxed);
            const UInt64 head = head_.Value.load(std::memory_order_acquire);
            if (tail - head >= static_cast<UInt64>(storage_.size()))
            {
                return false;
            }
            // 槽位写必须在发布 tail_ 之前完成（release 保证可见顺序）
            storage_[static_cast<SizeType>(tail % storage_.size())] = value;
            tail_.Value.store(tail + 1, std::memory_order_release);
            return true;
        }

        /// <summary>消费者线程：取出队首元素；缓冲空时立即返回 false。</summary>
        /// <param name="value">取出元素的写回位置。</param>
        /// <returns>成功出队返回 true。</returns>
        bool TryPop(T& value)
        {
            const UInt64 head = head_.Value.load(std::memory_order_relaxed);
            const UInt64 tail = tail_.Value.load(std::memory_order_acquire);
            if (head == tail)
            {
                return false;
            }
            // 读槽位必须在消费 head_ 之前完成对齐（acquire 配对生产者 release）
            value = storage_[static_cast<SizeType>(head % storage_.size())];
            head_.Value.store(head + 1, std::memory_order_release);
            return true;
        }

        /// <summary>当前元素数（SPSC 两线程视角精确；第三方线程读到的是近似值）。</summary>
        [[nodiscard]] SizeType Count() const noexcept
        {
            const UInt64 tail = tail_.Value.load(std::memory_order_acquire);
            const UInt64 head = head_.Value.load(std::memory_order_acquire);
            return static_cast<SizeType>(tail - head);
        }

        /// <summary>容量。</summary>
        [[nodiscard]] SizeType Capacity() const noexcept
        {
            return storage_.size();
        }

        /// <summary>是否为空。</summary>
        [[nodiscard]] bool IsEmpty() const noexcept
        {
            return Count() == 0;
        }

    private:
        /// <summary>槽位存储（随构造全部预构造，Push/Pop 走赋值）。</summary>
        std::vector<T> storage_;
        /// <summary>消费游标（消费者唯一写方，独立缓存行）。</summary>
        PaddedCounter head_;
        /// <summary>生产游标（生产者唯一写方，独立缓存行）。</summary>
        PaddedCounter tail_;
    };
}  // namespace ASL::Collections::Concurrent
