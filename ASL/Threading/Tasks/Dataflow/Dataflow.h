#pragma once

// ============================================================================
//  ASL/Threading/Tasks/Dataflow/Dataflow.h
//  数据流块（对应 System.Threading.Tasks.Dataflow）
//
//    BufferBlock<T>              —— 有界 / 无界的异步缓冲区
//    ActionBlock<T>              —— 对每个元素执行一个动作（自带工作线程）
//    TransformBlock<TInput,TOutput> —— 边转换边输出
//    DataflowBlockOptions        —— 容量、并发度等选项
//
//  与 .NET 的差异
//  --------------------------------------------------------------------------
//  * .NET 的数据流块实现了 SourceBlock/ITargetBlock 接口族，可以任意 LinkTo；
//    这里提供的是最常用的三种具体块，行为对齐、接口简化：
//        Post / TryReceive / Receive / ReceiveAsync / Complete / Completion；
//  * 底层复用 Channels::Channel<T>（同一套 TaskCompletionSource 唤醒机制），
//    因此不需要额外的线程池；
//  * ActionBlock / TransformBlock 各自持有一个工作线程，Complete() 后
//    等待队列排空再退出（与 .NET 的"完成时处理完剩余元素"一致）。
// ============================================================================

#include "../../../Channels/Channel.h"
#include "../../../Collections/List.h"
#include "../../../Core/Delegate.h"
#include "../../../Core/Types.h"
#include "../../CancellationToken.h"
#include "../../Task.h"

#include <atomic>
#include <functional>
#include <thread>
#include <utility>

namespace ASL::Threading::Tasks::Dataflow
{
    // ========================================================================
    //  DataflowBlockOptions
    // ========================================================================
    /// <summary>类型 <c>DataflowBlockOptions</c>：职责与用法见下列公开成员。</summary>
    class DataflowBlockOptions
    {
    public:
        /// <summary>0 表示无界</summary>
        SizeType BoundedCapacity;
        /// <summary>单个块内允许的并发度（ActionBlock 目前串行执行，保留字段以对齐 API）</summary>
        Int32 MaxDegreeOfParallelism;
        /// <summary>名称（诊断用）</summary>
        String Name;

        /// <summary>提供 <c>DataflowBlockOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        DataflowBlockOptions() noexcept
            : BoundedCapacity(0)
            , MaxDegreeOfParallelism(1)
        {}

        /// <summary>提供 <c>DataflowBlockOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="capacity">容量上限。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit DataflowBlockOptions(SizeType capacity) noexcept
            : BoundedCapacity(capacity)
            , MaxDegreeOfParallelism(1)
        {}
    };

    // ========================================================================
    //  BufferBlock<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>BufferBlock</c>：职责与用法见下列公开成员。</summary>
    class BufferBlock
    {
    private:
        /// <summary>保存 <c>channel</c> 的状态；类型与取值范围见声明。</summary>
        Channels::Channel<T> channel;
        /// <summary>保存 <c>completion</c> 的状态；类型与取值范围见声明。</summary>
        Task<void> completion;
        /// <summary>保存 <c>bounded</c> 的状态；类型与取值范围见声明。</summary>
        bool bounded;

    public:
        /// <summary>提供 <c>BufferBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        BufferBlock()
            : channel(Channels::Channel<T>::CreateUnbounded())
            , completion(channel.Writer().Completion())
            , bounded(false)
        {}

        /// <summary>提供 <c>BufferBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="options">可选项；默认值表示采用实现推荐的默认行为。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit BufferBlock(const DataflowBlockOptions& options)
            : channel(options.BoundedCapacity == 0
                          ? Channels::Channel<T>::CreateUnbounded()
                          : Channels::Channel<T>::CreateBounded(options.BoundedCapacity))
            , completion(channel.Writer().Completion())
            , bounded(options.BoundedCapacity != 0)
        {}

        /// <summary>构造 <c>BufferBlock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const BufferBlock&amp;</c>。</param>
        BufferBlock(const BufferBlock&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        BufferBlock& operator=(const BufferBlock&) = delete;
        /// <summary>构造 <c>BufferBlock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>BufferBlock&amp;&amp;</c>。</param>
        BufferBlock(BufferBlock&&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        BufferBlock& operator=(BufferBlock&&) = delete;

        /// <summary>判断 <c>IsBounded</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsBounded() const noexcept
        {
            return bounded;
        }

        /// <summary>当前缓冲的元素个数</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] SizeType Count()
        {
            return channel.Reader().Count();
        }

        /// <summary>投递一个元素；块已满或已完成时返回 false</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        bool Post(const T& item)
        {
            return channel.Writer().TryWrite(item);
        }

        /// <summary>提供 <c>Post</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Post(T&& item)
        {
            return channel.Writer().TryWrite(item);
        }

        /// <summary>非阻塞接收</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool TryReceive(T& item)
        {
            return channel.Reader().TryRead(item);
        }

        /// <summary>尝试完成 <c>TryPeek</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryPeek(T& item)
        {
            return channel.Reader().TryPeek(item);
        }

        /// <summary>阻塞接收；块已完成且没有数据时返回 false</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool Receive(T& item)
        {
            if (channel.Reader().TryRead(item))
            {
                return true;
            }
            Task<T> pending = channel.Reader().ReadAsync();
            if (pending.IsFaulted())
            {
                return false;   // 已关闭且队列为空
            }
            item = pending.Result();
            return true;
        }

        /// <summary>异步接收</summary>
        /// <param name="token">取消令牌；触发后操作应尽快结束。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] Task<T> ReceiveAsync(CancellationToken token = CancellationToken())
        {
            return channel.Reader().ReadAsync(token);
        }

        /// <summary>一次取走所有已缓冲元素</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] Collections::List<T> TryReceiveAll()
        {
            return channel.Reader().ReadAll();
        }

        /// <summary>标记完成：后续 Post 返回 false，Receive 在取空后失败</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        void Complete()
        {
            channel.Writer().TryComplete();
        }

        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const noexcept
        {
            return completion.IsCompleted();
        }

        /// <summary>提供 <c>Completion</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Task<void> Completion() const
        {
            return completion;
        }
    };

    // ========================================================================
    //  ActionBlock<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>ActionBlock</c>：职责与用法见下列公开成员。</summary>
    class ActionBlock
    {
    private:
        Delegate<void(const T&)> action;
        /// <summary>保存 <c>channel</c> 的状态；类型与取值范围见声明。</summary>
        Channels::Channel<T> channel;
        /// <summary>保存 <c>worker</c> 的状态；类型与取值范围见声明。</summary>
        std::thread worker;
        /// <summary>保存 <c>completed</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> completed;
        /// <summary>保存 <c>completion</c> 的状态；类型与取值范围见声明。</summary>
        Task<void> completion;

        /// <summary>提供 <c>WorkerLoop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WorkerLoop()
        {
            while (true)
            {
                T item{};
                bool hasItem = channel.Reader().TryRead(item);
                if (!hasItem)
                {
                    Task<bool> ready = channel.Reader().WaitToReadAsync();
                    if (!ready.Result())
                    {
                        break;   // 已完成且无数据
                    }
                    continue;
                }
                try
                {
                    action(item);
                }
                catch (...)
                {
                    // 单个元素的异常不影响后续处理（与 .NET 的块级异常隔离一致）
                }
            }
            completed.store(true, std::memory_order_release);
        }

    public:
        /// <summary>构造 <c>ActionBlock</c>：按参数初始化实例。</summary>
        /// <param name="handler">输入参数 <c>handler</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        explicit ActionBlock(Delegate<void(const T&)> handler,
                             const DataflowBlockOptions& options = DataflowBlockOptions())
            : action(std::move(handler))
            , channel(options.BoundedCapacity == 0
                          ? Channels::Channel<T>::CreateUnbounded()
                          : Channels::Channel<T>::CreateBounded(options.BoundedCapacity))
            , completed(false)
            , completion(channel.Writer().Completion())
        {
            worker = std::thread([this]() { WorkerLoop(); });
        }

        /// <summary>提供 <c>~ActionBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ActionBlock()
        {
            Complete();
            if (worker.joinable())
            {
                worker.join();
            }
        }

        /// <summary>构造 <c>ActionBlock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ActionBlock&amp;</c>。</param>
        ActionBlock(const ActionBlock&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ActionBlock& operator=(const ActionBlock&) = delete;

        /// <summary>提供 <c>Post</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Post(const T& item)
        {
            return channel.Writer().TryWrite(item);
        }

        /// <summary>提供 <c>Post</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Post(T&& item)
        {
            return channel.Writer().TryWrite(item);
        }

        /// <summary>标记完成：已入队的元素仍会被处理</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Complete()
        {
            channel.Writer().TryComplete();
        }

        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const noexcept
        {
            // 以通道完成（队列排空且写入端关闭）为准，避免 worker 收尾与查询竞争
            return completion.IsCompleted() || completed.load(std::memory_order_acquire);
        }

        /// <summary>提供 <c>Completion</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Task<void> Completion() const
        {
            return completion;
        }

        /// <summary>提供 <c>InputCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType InputCount()
        {
            return channel.Reader().Count();
        }
    };

    // ========================================================================
    //  TransformBlock<TInput, TOutput>
    // ========================================================================
    template <typename TInput, typename TOutput>
    /// <summary>类型 <c>TransformBlock</c>：职责与用法见下列公开成员。</summary>
    class TransformBlock
    {
    private:
        Delegate<TOutput(const TInput&)> transform;
        /// <summary>保存 <c>input</c> 的状态；类型与取值范围见声明。</summary>
        Channels::Channel<TInput> input;
        /// <summary>保存 <c>output</c> 的状态；类型与取值范围见声明。</summary>
        Channels::Channel<TOutput> output;
        /// <summary>保存 <c>worker</c> 的状态；类型与取值范围见声明。</summary>
        std::thread worker;
        /// <summary>保存 <c>completed</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> completed;

        /// <summary>提供 <c>WorkerLoop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WorkerLoop()
        {
            while (true)
            {
                TInput item{};
                if (!input.Reader().TryRead(item))
                {
                    if (!input.Reader().WaitToReadAsync().Result())
                    {
                        break;
                    }
                    continue;
                }
                try
                {
                    (void)output.Writer().TryWrite(transform(item));
                }
                catch (...)
                {
                    // 转换失败：丢弃该元素
                }
            }
            (void)output.Writer().TryComplete();
            completed.store(true, std::memory_order_release);
        }

    public:
        /// <summary>构造 <c>TransformBlock</c>：按参数初始化实例。</summary>
        /// <param name="transformer">输入参数 <c>transformer</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        explicit TransformBlock(Delegate<TOutput(const TInput&)> transformer,
                                const DataflowBlockOptions& options = DataflowBlockOptions())
            : transform(std::move(transformer))
            , input(options.BoundedCapacity == 0
                        ? Channels::Channel<TInput>::CreateUnbounded()
                        : Channels::Channel<TInput>::CreateBounded(options.BoundedCapacity))
            , output(Channels::Channel<TOutput>::CreateUnbounded())
            , completed(false)
        {
            worker = std::thread([this]() { WorkerLoop(); });
        }

        /// <summary>提供 <c>~TransformBlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~TransformBlock()
        {
            Complete();
            if (worker.joinable())
            {
                worker.join();
            }
        }

        /// <summary>构造 <c>TransformBlock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TransformBlock&amp;</c>。</param>
        TransformBlock(const TransformBlock&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TransformBlock& operator=(const TransformBlock&) = delete;

        /// <summary>提供 <c>Post</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Post(const TInput& item)
        {
            return input.Writer().TryWrite(item);
        }

        /// <summary>尝试完成 <c>TryReceive</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryReceive(TOutput& item)
        {
            return output.Reader().TryRead(item);
        }

        /// <summary>提供 <c>Receive</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Receive(TOutput& item)
        {
            if (output.Reader().TryRead(item))
            {
                return true;
            }
            Task<TOutput> pending = output.Reader().ReadAsync();
            item = pending.Result();
            return true;
        }

        /// <summary>提供 <c>Complete</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Complete()
        {
            input.Writer().TryComplete();
        }

        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const noexcept
        {
            return completed.load(std::memory_order_acquire);
        }

        /// <summary>等待所有输入处理完、输出被取空</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void WaitForCompletion()
        {
            Complete();
            if (worker.joinable())
            {
                worker.join();
            }
        }
    };
}  // namespace ASL::Threading::Tasks::Dataflow
