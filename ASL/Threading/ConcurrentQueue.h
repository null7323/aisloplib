#pragma once

// ============================================================================
//  ASL/Threading/ConcurrentQueue.h
//  ConcurrentQueue<T> —— 多生产者 / 多消费者的阻塞队列
//
//  何时使用：
//    * 线程池的任务队列、日志队列、生产者-消费者流水线
//    * 需要"空队列时阻塞等待、关闭时唤醒所有人"的场合
//
//  实现要点：
//  1. 一把互斥量 + 一个条件变量：临界区里只做入队 / 出队，
//     真正的处理在锁外完成，因此不会有"持锁执行用户代码"的问题。
//  2. 关闭语义（Close）：关闭后所有阻塞的 Dequeue 立即返回 false，
//     队列里剩余元素仍可被取完——这是生产者退出时的正确收尾方式。
//  3. 内部复用 Collections::Queue（环形缓冲），避免每帧都做内存分配。
// ============================================================================

#include "../Collections/Queue.h"
#include "../Core/Types.h"
#include "../Time/TimeSpan.h"

#include <condition_variable>
#include <mutex>
#include <utility>

namespace ASL::Threading
{
    template <typename T>
    /// <summary>类型 <c>ConcurrentQueue</c>：职责与用法见下列公开成员。</summary>
    class ConcurrentQueue
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>notEmpty</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable notEmpty;
        /// <summary>保存 <c>queue</c> 的状态；类型与取值范围见声明。</summary>
        Collections::Queue<T> queue;
        /// <summary>保存 <c>closed</c> 的状态；类型与取值范围见声明。</summary>
        bool closed;

    public:
        /// <summary>提供 <c>ConcurrentQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConcurrentQueue() noexcept
            : closed(false)
        {}

        /// <summary>提供 <c>ConcurrentQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCapacity">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ConcurrentQueue(SizeType initialCapacity)
            : queue(initialCapacity)
            , closed(false)
        {}

        /// <summary>构造 <c>ConcurrentQueue</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ConcurrentQueue&amp;</c>。</param>
        ConcurrentQueue(const ConcurrentQueue&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ConcurrentQueue& operator=(const ConcurrentQueue&) = delete;

        // --------------------------------------------------------------------
        // 入队
        // --------------------------------------------------------------------
        /// <summary>入队；队列已关闭时返回 false</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Enqueue(const T& value)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (closed)
                {
                    return false;
                }
                queue.Enqueue(value);
            }
            notEmpty.notify_one();
            return true;
        }

        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Enqueue(T&& value)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (closed)
                {
                    return false;
                }
                queue.Enqueue(std::move(value));
            }
            notEmpty.notify_one();
            return true;
        }

        template <typename... Args>
        /// <summary>提供 <c>Emplace</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Emplace(Args&&... args)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (closed)
                {
                    return false;
                }
                queue.Emplace(std::forward<Args>(args)...);
            }
            notEmpty.notify_one();
            return true;
        }

        // --------------------------------------------------------------------
        // 出队
        // --------------------------------------------------------------------
        /// <summary>阻塞直到取到元素；队列已关闭且为空时返回 false</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Dequeue(T& value)
        {
            std::unique_lock<std::mutex> lock(mutex);
            notEmpty.wait(lock, [this]() { return closed || !queue.IsEmpty(); });
            if (queue.IsEmpty())
            {
                return false;   // 已关闭且没有剩余元素
            }
            value = queue.Dequeue();
            return true;
        }

        /// <summary>限时阻塞；超时或已关闭且为空时返回 false</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Dequeue(T& value, const Time::TimeSpan& timeout)
        {
            std::unique_lock<std::mutex> lock(mutex);
            bool ready = notEmpty.wait_for(lock, std::chrono::nanoseconds(timeout.Ticks() * 100),
                                           [this]() { return closed || !queue.IsEmpty(); });
            if (!ready || queue.IsEmpty())
            {
                return false;
            }
            value = queue.Dequeue();
            return true;
        }

        /// <summary>非阻塞取出</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool TryDequeue(T& value)
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (queue.IsEmpty())
            {
                return false;
            }
            value = queue.Dequeue();
            return true;
        }

        /// <summary>尝试完成 <c>TryPeek</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryPeek(T& value) const
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (queue.IsEmpty())
            {
                return false;
            }
            value = queue.Peek();
            return true;
        }

        // --------------------------------------------------------------------
        // 状态与控制
        // --------------------------------------------------------------------
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return queue.Count();
        }

        /// <summary>判断 <c>IsEmpty</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsEmpty() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return queue.IsEmpty();
        }

        /// <summary>判断 <c>IsClosed</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsClosed() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return closed;
        }

        /// <summary>关闭队列：后续 Enqueue 失败，所有阻塞的 Dequeue 被唤醒</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Close()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                closed = true;
            }
            notEmpty.notify_all();
        }

        /// <summary>清空剩余元素</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Clear()
        {
            std::lock_guard<std::mutex> lock(mutex);
            queue.Clear();
        }
    };
}  // namespace ASL::Threading
