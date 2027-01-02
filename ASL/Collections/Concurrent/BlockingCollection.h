#pragma once

// ============================================================================
//  ASL/Collections/Concurrent/BlockingCollection.h
//  阻塞式生产者/消费者集合（对应 System.Collections.Concurrent.BlockingCollection）
//
//  语义
//  --------------------------------------------------------------------------
//  * Add 在容量满时阻塞，Take 在为空时阻塞，所以调用方不需要自己写条件变量；
//  * CompleteAdding 之后 Add 抛异常、Take 在取空后抛异常（.NET 语义），
//    消费者可以据此优雅退出；
//  * TryAdd / TryTake 带超时，返回 false 而不抛异常——适合"后台线程 + 退出标志"
//    的服务循环；
//  * .NET 的 GetConsumingEnumerable 在 C++ 里用 ConsumeAll(handler) 代替，
//    语义相同（一直取到集合完成且取空）。
// ============================================================================

#include "../../Core/Types.h"
#include "../../Runtime/Exceptions.h"
#include "../../Time/TimeSpan.h"
#include "../Deque.h"
#include "../List.h"

#include <chrono>
#include <condition_variable>
#include <mutex>

namespace ASL::Collections::Concurrent
{
    template <typename T>
    /// <summary>类型 <c>BlockingCollection</c>：职责与用法见下列公开成员。</summary>
    class BlockingCollection
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>notEmpty</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable notEmpty;
        /// <summary>保存 <c>notFull</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable notFull;
        /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
        Deque<T> items;
        SizeType boundedCapacity;   ///< 0 表示无界
        /// <summary>保存 <c>addingCompleted</c> 的状态；类型与取值范围见声明。</summary>
        bool addingCompleted;

        /// <summary>提供 <c>ToNanoseconds</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回格式化后的文本；失败或对象为空时返回空串。</returns>
        static std::chrono::nanoseconds ToNanoseconds(Time::TimeSpan span) noexcept
        {
            return std::chrono::nanoseconds(span.Ticks() * 100);
        }

    public:
        /// <summary>提供 <c>BlockingCollection</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BlockingCollection() noexcept
            : boundedCapacity(0)
            , addingCompleted(false)
        {}

        /// <summary>提供 <c>BlockingCollection</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit BlockingCollection(SizeType capacity)
            : boundedCapacity(capacity)
            , addingCompleted(false)
        {}

        /// <summary>构造 <c>BlockingCollection</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BlockingCollection&amp;</c>。</param>
        BlockingCollection(const BlockingCollection&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        BlockingCollection& operator=(const BlockingCollection&) = delete;

        // --------------------------------------------------------------------
        // 状态
        // --------------------------------------------------------------------
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return items.Count();
        }

        /// <summary>判断 <c>IsAddingCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsAddingCompleted() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return addingCompleted;
        }

        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return addingCompleted && items.IsEmpty();
        }

        /// <summary>提供 <c>BoundedCapacity</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType BoundedCapacity() const noexcept
        {
            return boundedCapacity;
        }

        // --------------------------------------------------------------------
        // 写入
        // --------------------------------------------------------------------
        /// <summary>向当前对象追加内容；容量不足时的扩容策略由实现决定。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Add(const T& item)
        {
            std::unique_lock<std::mutex> lock(mutex);
            if (boundedCapacity > 0)
            {
                notFull.wait(lock, [this]()
                             { return addingCompleted || items.Count() < boundedCapacity; });
            }
            if (addingCompleted)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Adding is completed");
            }
            items.PushBack(item);
            lock.unlock();
            notEmpty.notify_one();
        }

        /// <summary>尝试完成 <c>TryAdd</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryAdd(const T& item, Time::TimeSpan timeout)
        {
            std::unique_lock<std::mutex> lock(mutex);
            if (boundedCapacity > 0)
            {
                bool space = notFull.wait_for(lock, ToNanoseconds(timeout), [this]()
                                              { return addingCompleted || items.Count() < boundedCapacity; });
                if (!space)
                {
                    return false;
                }
            }
            if (addingCompleted)
            {
                return false;
            }
            items.PushBack(item);
            lock.unlock();
            notEmpty.notify_one();
            return true;
        }

        // --------------------------------------------------------------------
        // 读取
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Take</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] T Take()
        {
            std::unique_lock<std::mutex> lock(mutex);
            notEmpty.wait(lock, [this]() { return !items.IsEmpty() || addingCompleted; });
            if (items.IsEmpty())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("The collection has completed");
            }
            T item = std::move(items[0]);
            items.PopFront();
            lock.unlock();
            notFull.notify_one();
            return item;
        }

        /// <summary>尝试完成 <c>TryTake</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryTake(T& item, Time::TimeSpan timeout)
        {
            std::unique_lock<std::mutex> lock(mutex);
            bool ready = notEmpty.wait_for(lock, ToNanoseconds(timeout), [this]()
                                           { return !items.IsEmpty() || addingCompleted; });
            if (!ready || items.IsEmpty())
            {
                return false;
            }
            item = std::move(items[0]);
            items.PopFront();
            lock.unlock();
            notFull.notify_one();
            return true;
        }

        /// <summary>尝试完成 <c>TryPeek</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryPeek(T& item) const
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (items.IsEmpty())
            {
                return false;
            }
            item = items[0];
            return true;
        }

        // --------------------------------------------------------------------
        // 收尾
        // --------------------------------------------------------------------
        /// <summary>提供 <c>CompleteAdding</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CompleteAdding()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                addingCompleted = true;
            }
            notEmpty.notify_all();
            notFull.notify_all();
        }

        template <typename THandler>
        /// <summary>消费直到"已完成且取空"</summary>
        /// <param name="handler">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ConsumeAll(THandler handler)
        {
            Time::TimeSpan pollTimeout = Time::TimeSpan::FromMilliseconds(100);
            while (true)
            {
                T item{};
                if (!TryTake(item, pollTimeout))
                {
                    if (IsCompleted())
                    {
                        return;
                    }
                    continue;
                }
                handler(item);
            }
        }

        /// <summary>提供 <c>CopyTo</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="destination">目标对象或目标缓冲区。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void CopyTo(List<T>& destination) const
        {
            std::lock_guard<std::mutex> lock(mutex);
            const SizeType itemsCount = items.Count();
            for (SizeType i = 0; i < itemsCount; ++i)
            {
                destination.PushBack(items[i]);
            }
        }
    };
}  // namespace ASL::Collections::Concurrent
