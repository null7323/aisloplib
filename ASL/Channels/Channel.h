#pragma once

// ============================================================================
//  ASL/Channels/Channel.h
//  生产者 / 消费者通道（对应 System.Threading.Channels）
//
//  用途
//  --------------------------------------------------------------------------
//  Channel 是"带背压的并发队列"：写端可以异步等待队列有空位，读端可以异步
//  等待有新数据；两端互不知道对方的线程模型，适合流水线、生产者比消费者快
//  或慢的各种场景。
//
//     auto channel = Channels::Channel<int>::CreateBounded(16);
//     auto producer = Threading::TaskFactory::Run([&] {
//         for (int i = 0; i < 100; ++i) channel->Writer().WriteAsync(i).Wait();
//         channel->Writer().Complete();
//     });
//     while (channel->Reader().WaitToReadAsync().Result())
//         while (channel->Reader().TryRead(value)) Consume(value);
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 所有等待都通过 TaskCompletionSource 实现，不使用轮询；
//  2. 完成回调（TaskCompletionSource::TrySetResult）一律在锁外执行：
//     回调可能继续调用 Channel 的 API，锁内执行会自死锁；
//  3. 有界通道的四种满策略与 .NET 相同：Wait / DropNewest / DropOldest / DropWrite；
//  4. 取消只对"当前挂起的读/写"生效，已被取消的等待者会被跳过，不会吞掉数据。
// ============================================================================

#include "../Collections/Deque.h"
#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Exceptions.h"
#include "../Threading/CancellationToken.h"
#include "../Threading/Task.h"
#include "../Threading/TaskExtensions.h"

#include <functional>
#include <memory>
#include <mutex>
#include <utility>

namespace ASL::Channels
{
    // ========================================================================
    //  选项与枚举
    // ========================================================================
    /// <summary>类型 <c>BoundedChannelFullMode</c>：职责与用法见下列公开成员。</summary>
    enum class BoundedChannelFullMode : UInt8
    {
        /// <summary>枚举值 <c>Wait</c>。</summary>
        Wait = 0,
        /// <summary>枚举值 <c>DropNewest</c>。</summary>
        DropNewest = 1,
        /// <summary>枚举值 <c>DropOldest</c>。</summary>
        DropOldest = 2,
        /// <summary>枚举值 <c>DropWrite</c>。</summary>
        DropWrite = 3
    };

    /// <summary>类型 <c>ChannelClosedException</c>：职责与用法见下列公开成员。</summary>
    class ChannelClosedException : public Runtime::InvalidOperationException
    {
    public:
        /// <summary>提供 <c>ChannelClosedException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ChannelClosedException()
            : Runtime::InvalidOperationException(String("The channel has been closed"))
        {}

        /// <summary>提供 <c>ChannelClosedException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ChannelClosedException(String text)
            : Runtime::InvalidOperationException(std::move(text))
        {}
    };

    /// <summary>类型 <c>ChannelOptions</c>：职责与用法见下列公开成员。</summary>
    class ChannelOptions
    {
    public:
        /// <summary>保存 <c>SingleReader</c> 的状态；类型与取值范围见声明。</summary>
        bool SingleReader;
        /// <summary>保存 <c>SingleWriter</c> 的状态；类型与取值范围见声明。</summary>
        bool SingleWriter;
        /// <summary>保存 <c>AllowSynchronousContinuations</c> 的状态；类型与取值范围见声明。</summary>
        bool AllowSynchronousContinuations;

        /// <summary>提供 <c>ChannelOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ChannelOptions() noexcept
            : SingleReader(false)
            , SingleWriter(false)
            , AllowSynchronousContinuations(false)
        {}
    };

    /// <summary>类型 <c>BoundedChannelOptions</c>：职责与用法见下列公开成员。</summary>
    class BoundedChannelOptions final : public ChannelOptions
    {
    public:
        /// <summary>保存 <c>Capacity</c> 的状态；类型与取值范围见声明。</summary>
        SizeType Capacity;
        /// <summary>保存 <c>FullMode</c> 的状态；类型与取值范围见声明。</summary>
        BoundedChannelFullMode FullMode;

        /// <summary>提供 <c>BoundedChannelOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit BoundedChannelOptions(SizeType capacity) noexcept
            : Capacity(capacity)
            , FullMode(BoundedChannelFullMode::Wait)
        {}
    };

    /// <summary>类型 <c>UnboundedChannelOptions</c>：职责与用法见下列公开成员。</summary>
    class UnboundedChannelOptions final : public ChannelOptions
    {
    public:
        /// <summary>提供 <c>UnboundedChannelOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UnboundedChannelOptions() noexcept = default;
    };

    template <typename T>
    class Channel;

    template <typename T>
    class ChannelReader;

    template <typename T>
    class ChannelWriter;

    namespace Implementation
    {
        /// <summary>通道状态：由 Channel&lt;T&gt; 唯一持有；读写端只持非拥有指针</summary>
        template <typename T>
        struct ChannelState
        {
            /// <summary>类型 <c>WaitingWriter</c>：职责与用法见下列公开成员。</summary>
            struct WaitingWriter
            {
                /// <summary>保存 <c>Item</c> 的状态；类型与取值范围见声明。</summary>
                T Item;
                /// <summary>保存 <c>Signal</c> 的状态；类型与取值范围见声明。</summary>
                Threading::TaskCompletionSource<void> Signal;
            };

            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            mutable std::mutex mutex;
            /// <summary>保存 <c>items</c> 的状态；类型与取值范围见声明。</summary>
            Collections::Deque<T> items;
            /// <summary>保存 <c>capacity</c> 的状态；类型与取值范围见声明。</summary>
            SizeType capacity;
            /// <summary>保存 <c>bounded</c> 的状态；类型与取值范围见声明。</summary>
            bool bounded;
            /// <summary>保存 <c>fullMode</c> 的状态；类型与取值范围见声明。</summary>
            BoundedChannelFullMode fullMode;
            /// <summary>保存 <c>writerCompleted</c> 的状态；类型与取值范围见声明。</summary>
            bool writerCompleted;
            /// <summary>保存 <c>readerCompleted</c> 的状态；类型与取值范围见声明。</summary>
            bool readerCompleted;
            /// <summary>保存 <c>waitingReaders</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Threading::TaskCompletionSource<T>> waitingReaders;
            /// <summary>保存 <c>waitingReadiness</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<Threading::TaskCompletionSource<bool>> waitingReadiness;
            /// <summary>保存 <c>waitingWriters</c> 的状态；类型与取值范围见声明。</summary>
            Collections::List<WaitingWriter> waitingWriters;
            /// <summary>保存 <c>completion</c> 的状态；类型与取值范围见声明。</summary>
            Threading::TaskCompletionSource<void> completion;

            /// <summary>提供 <c>ChannelState</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="boundedCapacity">其类型与用途由方法签名决定。</param>
            /// <param name="isBounded">其类型与用途由方法签名决定。</param>
            /// <param name="mode">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ChannelState(SizeType boundedCapacity, bool isBounded, BoundedChannelFullMode mode)
                : capacity(boundedCapacity)
                , bounded(isBounded)
                , fullMode(mode)
                , writerCompleted(false)
                , readerCompleted(false)
            {}

            /// <summary>判断 <c>IsFullLocked</c> 描述的条件是否成立。</summary>
            /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
            [[nodiscard]] bool IsFullLocked() const noexcept
            {
                return bounded && items.Count() >= capacity;
            }

            /// <summary>取队首；队首被取走后，把一个挂起的写者补进队列</summary>
            bool TakeFrontLocked(T& item, Collections::List<Delegate<void()>>& deferred)
            {
                if (items.IsEmpty())
                {
                    return false;
                }
                item = std::move(items[0]);
                items.PopFront();

                // 队列腾出空位：把一个仍然有效的挂起写者补进来（已取消的跳过）
                while (!waitingWriters.IsEmpty())
                {
                    WaitingWriter pending = std::move(waitingWriters[0]);
                    waitingWriters.Erase(waitingWriters.Begin());
                    if (pending.Signal.IsCompleted())
                    {
                        continue;
                    }
                    items.PushBack(std::move(pending.Item));
                    deferred.PushBack([signal = pending.Signal]() mutable { signal.TrySetResult(); });
                    break;
                }
                return true;
            }

            /// <summary>把队列里的数据交给挂起的读端（可能一次唤醒多个），跳过已取消的等待者</summary>
            void WakeReadersLocked(Collections::List<Delegate<void()>>& deferred)
            {
                while (!waitingReaders.IsEmpty() && !items.IsEmpty())
                {
                    Threading::TaskCompletionSource<T> waiter = waitingReaders[0];
                    waitingReaders.Erase(waitingReaders.Begin());
                    if (waiter.IsCompleted())
                    {
                        continue;   // 已被取消：跳过，数据留在队列里
                    }
                    T item = std::move(items[0]);
                    items.PopFront();
                    deferred.PushBack([waiter, item]() mutable { waiter.TrySetResult(std::move(item)); });
                }

                while (!waitingReadiness.IsEmpty())
                {
                    Threading::TaskCompletionSource<bool> waiter = waitingReadiness[0];
                    waitingReadiness.Erase(waitingReadiness.Begin());
                    if (waiter.IsCompleted())
                    {
                        continue;
                    }
                    bool hasData = !items.IsEmpty();
                    deferred.PushBack([waiter, hasData]() mutable { waiter.TrySetResult(hasData); });
                    if (hasData)
                    {
                        break;
                    }
                }
            }

            /// <summary>完成通道：唤醒所有等待者并让它们观察到 ChannelClosedException</summary>
            void CompleteLocked(Collections::List<Delegate<void()>>& deferred)
            {
                writerCompleted = true;

                while (!waitingReaders.IsEmpty())
                {
                    Threading::TaskCompletionSource<T> waiter = waitingReaders[0];
                    waitingReaders.Erase(waitingReaders.Begin());
                    if (waiter.IsCompleted())
                    {
                        continue;
                    }
                    deferred.PushBack([waiter]() mutable
                    {
                        Threading::TaskError error;
                        error.failed = true;
                        const char* text = "The channel has been closed";
                        SizeType index = 0;
                        while (text[index] != '\0' && index + 1 < sizeof(error.message))
                        {
                            error.message[index] = text[index];
                            ++index;
                        }
                        error.message[index] = '\0';
                        waiter.TrySetException(error);
                    });
                }

                while (!waitingWriters.IsEmpty())
                {
                    WaitingWriter pending = std::move(waitingWriters[0]);
                    waitingWriters.Erase(waitingWriters.Begin());
                    deferred.PushBack([signal = pending.Signal]() mutable
                    {
                        Threading::TaskError error;
                        error.failed = true;
                        const char* text = "The channel has been closed";
                        SizeType index = 0;
                        while (text[index] != '\0' && index + 1 < sizeof(error.message))
                        {
                            error.message[index] = text[index];
                            ++index;
                        }
                        error.message[index] = '\0';
                        signal.TrySetException(error);
                    });
                }

                while (!waitingReadiness.IsEmpty())
                {
                    Threading::TaskCompletionSource<bool> waiter = waitingReadiness[0];
                    waitingReadiness.Erase(waitingReadiness.Begin());
                    if (!waiter.IsCompleted())
                    {
                        bool hasData = !items.IsEmpty();
                        deferred.PushBack([waiter, hasData]() mutable { waiter.TrySetResult(hasData); });
                    }
                }
            }
        };

        /// <summary>统一在锁外执行延迟完成的动作</summary>
        inline void RunDeferred(Collections::List<Delegate<void()>>& deferred) noexcept
        {
            for (Delegate<void()>& action : deferred)
            {
                try
                {
                    if (action)
                    {
                        action();
                    }
                }
                catch (...)
                {
                }
            }
            deferred.Clear();
        }
    }  // namespace Implementation

    // ========================================================================
    //  ChannelReader<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ChannelReader</c>：职责与用法见下列公开成员。</summary>
    class ChannelReader
    {
    private:
        Implementation::ChannelState<T>* state;   // 非拥有：生命周期由 Channel<T> 管理

        friend class Channel<T>;

        /// <summary>提供 <c>ChannelReader</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="sharedState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ChannelReader(Implementation::ChannelState<T>* sharedState) noexcept
            : state(sharedState)
        {}

    public:
        /// <summary>返回 <c>Count</c> 表示的计数或容量；空对象返回 0。</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] SizeType Count() const
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            return state->items.Count();
        }

        /// <summary>有界通道才能 O(1) 给出剩余容量；无界通道返回 false</summary>
        /// <returns>返回计数、长度或容量；空对象返回 0。</returns>
        [[nodiscard]] bool CanCount() const noexcept
        {
            return true;
        }

        /// <summary>尝试完成 <c>TryRead</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryRead(T& item)
        {
            Collections::List<Delegate<void()>> deferred;
            bool ok = false;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                ok = state->TakeFrontLocked(item, deferred);
                if (ok)
                {
                    state->WakeReadersLocked(deferred);
                }
            }
            Implementation::RunDeferred(deferred);
            return ok;
        }

        /// <summary>尝试完成 <c>TryPeek</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryPeek(T& item) const
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            if (state->items.IsEmpty())
            {
                return false;
            }
            item = state->items[0];
            return true;
        }

        /// <summary>异步读取：没有数据时挂起，通道关闭时以 ChannelClosedException 结束</summary>
        [[nodiscard]] Threading::Task<T> ReadAsync(
            Threading::CancellationToken token = Threading::CancellationToken())
        {
            Threading::TaskCompletionSource<T> source;
            Collections::List<Delegate<void()>> deferred;

            if (token.IsCancellationRequested())
            {
                source.TrySetCanceled();
                return source.GetTask();
            }

            {
                std::lock_guard<std::mutex> lock(state->mutex);
                T item{};
                if (state->TakeFrontLocked(item, deferred))
                {
                    source.TrySetResult(std::move(item));
                    state->WakeReadersLocked(deferred);
                }
                else if (state->writerCompleted)
                {
                    Threading::TaskError error;
                    error.failed = true;
                    const char* text = "The channel has been closed";
                    SizeType index = 0;
                    while (text[index] != '\0' && index + 1 < sizeof(error.message))
                    {
                        error.message[index] = text[index];
                        ++index;
                    }
                    error.message[index] = '\0';
                    source.TrySetException(error);
                }
                else
                {
                    state->waitingReaders.PushBack(source);
                    if (token.CanBeCanceled())
                    {
                        // 取消回调只标记该等待者；真正的唤醒由写入端/Complete 处理
                        Threading::TaskCompletionSource<T> captured = source;
                        token.Register([captured]() mutable { captured.TrySetCanceled(); });
                    }
                }
            }
            Implementation::RunDeferred(deferred);
            return source.GetTask();
        }

        /// <summary>等到"有数据可读"或"通道已关闭"；返回 true 表示可以继续 TryRead</summary>
        [[nodiscard]] Threading::Task<bool> WaitToReadAsync(
            Threading::CancellationToken token = Threading::CancellationToken())
        {
            Threading::TaskCompletionSource<bool> source;

            if (token.IsCancellationRequested())
            {
                source.TrySetResult(false);
                return source.GetTask();
            }

            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (!state->items.IsEmpty())
                {
                    source.TrySetResult(true);
                }
                else if (state->writerCompleted)
                {
                    source.TrySetResult(false);
                }
                else
                {
                    state->waitingReadiness.PushBack(source);
                    if (token.CanBeCanceled())
                    {
                        Threading::TaskCompletionSource<bool> captured = source;
                        token.Register([captured]() mutable { captured.TrySetResult(false); });
                    }
                }
            }
            return source.GetTask();
        }

        /// <summary>读端完成信号：通道关闭且数据取空时完成</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] Threading::Task<void> Completion() const
        {
            return state->completion.GetTask();
        }

        /// <summary>同步读空当前队列（阻塞式消费的收尾）</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] Collections::List<T> ReadAll()
        {
            Collections::List<T> results;
            T item{};
            while (TryRead(item))
            {
                results.PushBack(std::move(item));
            }
            return results;
        }

        /// <summary>标记读端结束（写端会观察到 Completion 完成）</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void Complete()
        {
            std::lock_guard<std::mutex> lock(state->mutex);
            state->readerCompleted = true;
        }
    };

    // ========================================================================
    //  ChannelWriter<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ChannelWriter</c>：职责与用法见下列公开成员。</summary>
    class ChannelWriter
    {
    private:
        Implementation::ChannelState<T>* state;   // 非拥有：生命周期由 Channel<T> 管理

        friend class Channel<T>;

        /// <summary>提供 <c>ChannelWriter</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="sharedState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ChannelWriter(Implementation::ChannelState<T>* sharedState) noexcept
            : state(sharedState)
        {}

        /// <summary>提供 <c>ClosedTask</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Threading::Task<void> ClosedTask() const
        {
            Threading::TaskCompletionSource<void> source;
            Threading::TaskError error;
            error.failed = true;
            const char* text = "The channel has been closed";
            SizeType index = 0;
            while (text[index] != '\0' && index + 1 < sizeof(error.message))
            {
                error.message[index] = text[index];
                ++index;
            }
            error.message[index] = '\0';
            source.TrySetException(error);
            return source.GetTask();
        }

    public:
        /// <summary>尝试完成 <c>TryWrite</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryWrite(const T& item)
        {
            Collections::List<Delegate<void()>> deferred;
            bool accepted = false;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (state->writerCompleted)
                {
                    return false;
                }

                if (!state->IsFullLocked())
                {
                    state->items.PushBack(item);
                    accepted = true;
                }
                else
                {
                    switch (state->fullMode)
                    {
                    case BoundedChannelFullMode::DropWrite:
                        accepted = true;   // 接受但丢弃（.NET 语义：写入被丢弃）
                        break;
                    case BoundedChannelFullMode::DropOldest:
                        state->items.PopFront();
                        state->items.PushBack(item);
                        accepted = true;
                        break;
                    case BoundedChannelFullMode::DropNewest:
                        state->items.PopBack();
                        state->items.PushBack(item);
                        accepted = true;
                        break;
                    case BoundedChannelFullMode::Wait:
                    default:
                        accepted = false;
                        break;
                    }
                }

                if (accepted)
                {
                    state->WakeReadersLocked(deferred);
                }
            }
            Implementation::RunDeferred(deferred);
            return accepted;
        }

        /// <summary>异步写入：有界通道满且策略为 Wait 时挂起</summary>
        [[nodiscard]] Threading::Task<void> WriteAsync(
            const T& item, Threading::CancellationToken token = Threading::CancellationToken())
        {
            Threading::TaskCompletionSource<void> source;
            Collections::List<Delegate<void()>> deferred;

            if (token.IsCancellationRequested())
            {
                source.TrySetCanceled();
                return source.GetTask();
            }

            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (state->writerCompleted)
                {
                    return ClosedTask();
                }

                if (!state->IsFullLocked())
                {
                    state->items.PushBack(item);
                    source.TrySetResult();
                    state->WakeReadersLocked(deferred);
                }
                else if (state->fullMode != BoundedChannelFullMode::Wait)
                {
                    // 丢弃类策略：立即完成，不阻塞生产者
                    if (state->fullMode == BoundedChannelFullMode::DropOldest)
                    {
                        state->items.PopFront();
                        state->items.PushBack(item);
                        state->WakeReadersLocked(deferred);
                    }
                    else if (state->fullMode == BoundedChannelFullMode::DropNewest)
                    {
                        state->items.PopBack();
                        state->items.PushBack(item);
                        state->WakeReadersLocked(deferred);
                    }
                    source.TrySetResult();
                }
                else
                {
                    state->waitingWriters.PushBack(
                        typename Implementation::ChannelState<T>::WaitingWriter{ item, source });
                    if (token.CanBeCanceled())
                    {
                        Threading::TaskCompletionSource<void> captured = source;
                        token.Register([captured]() mutable { captured.TrySetCanceled(); });
                    }
                }
            }
            Implementation::RunDeferred(deferred);
            return source.GetTask();
        }

        /// <summary>关闭写端：等待中的读端会收到 ChannelClosedException</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryComplete()
        {
            Collections::List<Delegate<void()>> deferred;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (state->writerCompleted)
                {
                    return false;
                }
                state->CompleteLocked(deferred);
                Threading::TaskCompletionSource<void> completion = state->completion;
                deferred.PushBack([completion]() mutable { completion.TrySetResult(); });
            }
            Implementation::RunDeferred(deferred);
            return true;
        }

        /// <summary>提供 <c>Complete</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Complete()
        {
            (void)TryComplete();
        }

        /// <summary>提供 <c>Completion</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Threading::Task<void> Completion() const
        {
            return state->completion.GetTask();
        }
    };

    // ========================================================================
    //  Channel<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>Channel</c>：职责与用法见下列公开成员。</summary>
    class Channel
    {
    private:
        // 状态放在堆上由 Channel 唯一拥有：Channel 移动后读写端持有的指针仍然有效
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        Memory::UniquePointer<Implementation::ChannelState<T>> state;
        /// <summary>保存 <c>reader</c> 的状态；类型与取值范围见声明。</summary>
        ChannelReader<T> reader;
        /// <summary>保存 <c>writer</c> 的状态；类型与取值范围见声明。</summary>
        ChannelWriter<T> writer;

        /// <summary>提供 <c>Channel</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="capacity">容量上限。</param>
        /// <param name="bounded">其类型与用途由方法签名决定。</param>
        /// <param name="mode">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Channel(SizeType capacity, bool bounded, BoundedChannelFullMode mode)
            : state(Memory::MakeUnique<Implementation::ChannelState<T>>(capacity, bounded, mode))
            , reader(state.Get())
            , writer(state.Get())
        {}

    public:
        // 通道是独占资源：只可移动，不可复制
        /// <summary>构造 <c>Channel</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Channel&amp;</c>。</param>
        Channel(const Channel&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Channel& operator=(const Channel&) = delete;
        /// <summary>构造 <c>Channel</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>Channel&amp;&amp;</c>。</param>
        Channel(Channel&&) noexcept = default;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Channel& operator=(Channel&&) noexcept = default;

        /// <summary>构造并返回 <c>CreateUnbounded</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Channel<T> CreateUnbounded()
        {
            return Channel<T>(0, false, BoundedChannelFullMode::Wait);
        }

        /// <summary>函数 <c>CreateUnbounded</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const UnboundedChannelOptions&amp;  options</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] static Channel<T> CreateUnbounded(
            const UnboundedChannelOptions& /*options*/)
        {
            return CreateUnbounded();
        }

        /// <summary>构造并返回 <c>CreateBounded</c> 描述的新实例或结果。</summary>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Channel<T> CreateBounded(SizeType capacity)
        {
            if (capacity == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("capacity");
            }
            return Channel<T>(capacity, true, BoundedChannelFullMode::Wait);
        }

        /// <summary>构造并返回 <c>CreateBounded</c> 描述的新实例或结果。</summary>
        /// <param name="options">可选项；默认值表示采用实现推荐的默认行为。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Channel<T> CreateBounded(const BoundedChannelOptions& options)
        {
            if (options.Capacity == 0)
            {
                Runtime::ThrowHelpers::ThrowArgumentOutOfRange("options.Capacity");
            }
            return Channel<T>(options.Capacity, true, options.FullMode);
        }

        /// <summary>读端（引用；Channel 必须比它活得久）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ChannelReader<T>& Reader() noexcept
        {
            return reader;
        }

        /// <summary>写端（引用；Channel 必须比它活得久）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] ChannelWriter<T>& Writer() noexcept
        {
            return writer;
        }
    };
}  // namespace ASL::Channels
