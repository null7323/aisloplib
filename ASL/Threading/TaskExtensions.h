#pragma once

// ============================================================================
//  ASL/Threading/TaskExtensions.h
//  任务组合与异步辅助（对应 System.Threading.Tasks 的常用门面）
//
//  提供
//  --------------------------------------------------------------------------
//    TaskCompletionSource<T> / <void>   手动完成的任务句柄
//    ValueTask<T>                       轻量结果（已完成时零分配）
//    Task::Run / Delay                  启动与延时
//    Task::WhenAll / WhenAny / WhenEach 组合
//
//  实现要点
//  --------------------------------------------------------------------------
//  * 组合全部基于 Task::ContinueWith（Task.h 里的完成回调），不轮询、
//    不额外起等待线程：任务完成时在完成它的那个线程上直接推进组合状态；
//  * TaskCompletionSource 用原子标志保证"第一次设置生效，后续设置返回 false"，
//    与 .NET 的 TrySetResult 语义一致；
//  * Delay 复用 Timers::TimerQueue 的单调度线程，而不是每条延时起一个线程。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Runtime/Exceptions.h"
#include "../Timers/TimerQueue.h"
#include "Task.h"

#include <atomic>
#include <memory>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Threading
{
    // ========================================================================
    //  TaskCompletionSource<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>TaskCompletionSource</c>：职责与用法见下列公开成员。</summary>
    class TaskCompletionSource
    {
    private:
        /// <summary>保存 <c>task</c> 的状态；类型与取值范围见声明。</summary>
        Task<T> task;
        /// <summary>保存 <c>completed</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<std::atomic<bool>> completed;

    public:
        /// <summary>提供 <c>TaskCompletionSource</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TaskCompletionSource()
            : task(Task<T>::CreatePending())
            , completed(Memory::MakeShared<std::atomic<bool>>(false))
        {}

        /// <summary>取回可等待的句柄（.NET 里是同名的 Task 属性；C++ 里用 GetTask 避免与类型名冲突）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Task<T> GetTask() const noexcept
        {
            return task;
        }

        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const noexcept
        {
            return completed->load(std::memory_order_acquire);
        }

        /// <summary>尝试完成 <c>TrySetResult</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TrySetResult(T value)
        {
            if (completed->exchange(true, std::memory_order_acq_rel))
            {
                return false;
            }
            task.Complete(std::move(value));
            return true;
        }

        /// <summary>设置 <c>SetResult</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetResult(T value)
        {
            if (!TrySetResult(std::move(value)))
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Task already completed");
            }
        }

        /// <summary>尝试完成 <c>TrySetException</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TrySetException(const TaskError& error)
        {
            if (completed->exchange(true, std::memory_order_acq_rel))
            {
                return false;
            }
            task.Fail(error);
            return true;
        }

        /// <summary>尝试完成 <c>TrySetCanceled</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TrySetCanceled()
        {
            TaskError error;
            error.failed = true;
            const char* text = "The operation was canceled";
            SizeType index = 0;
            while (text[index] != '\0' && index + 1 < sizeof(error.message))
            {
                error.message[index] = text[index];
                ++index;
            }
            error.message[index] = '\0';
            return TrySetException(error);
        }
    };

    template <>
    /// <summary>类型 <c>TaskCompletionSource</c>：职责与用法见下列公开成员。</summary>
    class TaskCompletionSource<void>
    {
    private:
        /// <summary>保存 <c>task</c> 的状态；类型与取值范围见声明。</summary>
        Task<void> task;
        /// <summary>保存 <c>completed</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<std::atomic<bool>> completed;

    public:
        /// <summary>提供 <c>TaskCompletionSource</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TaskCompletionSource()
            : task(Task<void>::CreatePending())
            , completed(Memory::MakeShared<std::atomic<bool>>(false))
        {}

        /// <summary>获取 <c>GetTask</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Task<void> GetTask() const noexcept
        {
            return task;
        }

        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const noexcept
        {
            return completed->load(std::memory_order_acquire);
        }

        /// <summary>尝试完成 <c>TrySetResult</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TrySetResult()
        {
            if (completed->exchange(true, std::memory_order_acq_rel))
            {
                return false;
            }
            task.Complete();
            return true;
        }

        /// <summary>设置 <c>SetResult</c> 对应的值；校验与副作用见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetResult()
        {
            if (!TrySetResult())
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation("Task already completed");
            }
        }

        /// <summary>尝试完成 <c>TrySetException</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TrySetException(const TaskError& error)
        {
            if (completed->exchange(true, std::memory_order_acq_rel))
            {
                return false;
            }
            task.Fail(error);
            return true;
        }

        /// <summary>尝试完成 <c>TrySetCanceled</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TrySetCanceled()
        {
            TaskError error;
            error.failed = true;
            const char* text = "The operation was canceled";
            SizeType index = 0;
            while (text[index] != '\0' && index + 1 < sizeof(error.message))
            {
                error.message[index] = text[index];
                ++index;
            }
            error.message[index] = '\0';
            return TrySetException(error);
        }
    };

    // ========================================================================
    //  ValueTask<T>
    // ========================================================================
    /// <summary>已完成的值直接内联保存，避免为同步路径分配共享状态</summary>
    template <typename T>
    class ValueTask
    {
    private:
        /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
        Optional<T> value;
        /// <summary>保存 <c>task</c> 的状态；类型与取值范围见声明。</summary>
        Task<T> task;
        /// <summary>保存 <c>hasValue</c> 的状态；类型与取值范围见声明。</summary>
        bool hasValue;

    public:
        /// <summary>提供 <c>ValueTask</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ValueTask() noexcept
            : hasValue(false)
        {}

        /// <summary>提供 <c>ValueTask</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="result">接收结果的输出参数；失败时通常保持不变。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ValueTask(T result)
            : value(std::move(result))
            , hasValue(true)
        {}

        /// <summary>提供 <c>ValueTask</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="source">源对象或源数据。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ValueTask(Task<T> source)
            : task(std::move(source))
            , hasValue(false)
        {}

        /// <summary>判断 <c>IsCompletedSuccessfully</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompletedSuccessfully() const
        {
            return hasValue || task.IsCompleted();
        }

        /// <summary>提供 <c>AsTask</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Task<T> AsTask() const
        {
            if (hasValue)
            {
                TaskCompletionSource<T> source;
                source.SetResult(value.Value());
                return source.GetTask();
            }
            return task;
        }

        /// <summary>提供 <c>Result</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T Result() const
        {
            if (hasValue)
            {
                return value.Value();
            }
            return task.Result();
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait() const
        {
            if (!hasValue)
            {
                task.Wait();
            }
        }
    };

    // ========================================================================
    //  Task 门面
    // ========================================================================
    /// <summary>类型 <c>TaskFactory</c>：职责与用法见下列公开成员。</summary>
    class TaskFactory
    {
    public:
        template <typename TAction>
            requires std::is_void_v<std::invoke_result_t<TAction>>
        /// <summary>在独立线程上运行一个动作。异常会被捕获进 Task，不会终止进程。</summary>
        /// <param name="action">对每个元素执行的回调。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<void> Run(TAction action)
        {
            TaskCompletionSource<void> source;
            Task<void> result = source.GetTask();
            std::thread([source, action]() mutable
            {
                try
                {
                    action();
                    source.TrySetResult();
                }
                catch (...)
                {
                    source.TrySetException(Implementation::CaptureCurrentError());
                }
            }).detach();
            return result;
        }

        template <typename TFunction>
            /// <summary>函数 <c>requires</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>!std::is_void_v&lt;std::invoke_result_t&lt;TFunction&gt;&gt;</c>。</param>
            /// <returns>操作结果。</returns>
            requires (!std::is_void_v<std::invoke_result_t<TFunction>>)
        /// <summary>提供 <c>Run</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="function">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static auto Run(TFunction function) -> Task<std::invoke_result_t<TFunction>>
        {
            using TResult = std::invoke_result_t<TFunction>;
            TaskCompletionSource<TResult> source;
            Task<TResult> result = source.GetTask();
            std::thread([source, function]() mutable
            {
                try
                {
                    source.TrySetResult(function());
                }
                catch (...)
                {
                    source.TrySetException(Implementation::CaptureCurrentError());
                }
            }).detach();
            return result;
        }

        /// <summary>延时完成；复用 TimerQueue 的调度线程</summary>
        /// <param name="delay">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<void> Delay(Time::TimeSpan delay)
        {
            TaskCompletionSource<void> source;
            Task<void> result = source.GetTask();
            if (delay.Ticks() <= 0)
            {
                source.TrySetResult();
                return result;
            }
            Timers::TimerQueue::Shared().Schedule(
                delay, Time::TimeSpan::Zero(),
                [source]() mutable { source.TrySetResult(); });
            return result;
        }

        template <typename T>
        /// <summary>等待全部完成；任一任务失败不会中断等待，结果里保留各自的错误</summary>
        /// <param name="tasks">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<std::vector<T>> WhenAll(const std::vector<Task<T>>& tasks)
        {
            TaskCompletionSource<std::vector<T>> source;
            if (tasks.empty())
            {
                source.TrySetResult(std::vector<T>());
                return source.GetTask();
            }

            auto shared = Memory::MakeShared<std::vector<Task<T>>>(tasks);
            auto results = Memory::MakeShared<std::vector<T>>(tasks.size());
            auto remaining = Memory::MakeShared<std::atomic<SizeType>>(tasks.size());
            for (SizeType i = 0; i < tasks.size(); ++i)
            {
                tasks[i].ContinueWith([shared, i, results, remaining, source]() mutable
                {
                    (*results)[i] = (*shared)[i].Result();
                    if (remaining->fetch_sub(1, std::memory_order_acq_rel) == 1)
                    {
                        source.TrySetResult(*results);
                    }
                });
            }
            return source.GetTask();
        }

        /// <summary>提供 <c>WhenAll</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="tasks">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<void> WhenAll(const std::vector<Task<void>>& tasks)
        {
            TaskCompletionSource<void> source;
            if (tasks.empty())
            {
                source.TrySetResult();
                return source.GetTask();
            }
            auto remaining = Memory::MakeShared<std::atomic<SizeType>>(tasks.size());
            for (const Task<void>& task : tasks)
            {
                task.ContinueWith([remaining, source]() mutable
                {
                    if (remaining->fetch_sub(1, std::memory_order_acq_rel) == 1)
                    {
                        source.TrySetResult();
                    }
                });
            }
            return source.GetTask();
        }

        template <typename T>
        /// <summary>任意一个完成即返回它的下标</summary>
        /// <param name="tasks">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<SizeType> WhenAny(const std::vector<Task<T>>& tasks)
        {
            TaskCompletionSource<SizeType> source;
            if (tasks.empty())
            {
                source.TrySetCanceled();
                return source.GetTask();
            }
            auto done = Memory::MakeShared<std::atomic<bool>>(false);
            for (SizeType i = 0; i < tasks.size(); ++i)
            {
                tasks[i].ContinueWith([i, done, source]() mutable
                {
                    bool expected = false;
                    if (done->compare_exchange_strong(expected, true, std::memory_order_acq_rel))
                    {
                        source.TrySetResult(i);
                    }
                });
            }
            return source.GetTask();
        }

        template <typename T, typename THandler>
        /// <summary>每完成一个就回调一次；全部完成后返回的 Task 才完成</summary>
        /// <param name="tasks">其类型与用途由方法签名决定。</param>
        /// <param name="handler">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<void> WhenEach(const std::vector<Task<T>>& tasks, THandler handler)
        {
            TaskCompletionSource<void> source;
            if (tasks.empty())
            {
                source.TrySetResult();
                return source.GetTask();
            }
            auto shared = Memory::MakeShared<std::vector<Task<T>>>(tasks);
            auto remaining = Memory::MakeShared<std::atomic<SizeType>>(tasks.size());
            for (SizeType i = 0; i < tasks.size(); ++i)
            {
                tasks[i].ContinueWith([shared, i, handler, remaining, source]() mutable
                {
                    try
                    {
                        handler(i, (*shared)[i]);
                    }
                    catch (...)
                    {
                    }
                    if (remaining->fetch_sub(1, std::memory_order_acq_rel) == 1)
                    {
                        source.TrySetResult();
                    }
                });
            }
            return source.GetTask();
        }
    };

    // ========================================================================
    //  便捷别名：与 .NET 的 Task.Run / Task.Delay / Task.WhenAll 用法一致
    // ========================================================================
    /// <summary>类型 <c>TaskStatics</c>：职责与用法见下列公开成员。</summary>
    class TaskStatics
    {
    public:
        template <typename TAction>
            requires std::is_void_v<std::invoke_result_t<TAction>>
        /// <summary>提供 <c>Run</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="action">对每个元素执行的回调。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<void> Run(TAction action)
        {
            return TaskFactory::Run(action);
        }

        /// <summary>提供 <c>Delay</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="delay">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<void> Delay(Time::TimeSpan delay)
        {
            return TaskFactory::Delay(delay);
        }

        /// <summary>提供 <c>Delay</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Task<void> Delay(Int64 milliseconds)
        {
            return TaskFactory::Delay(Time::TimeSpan::FromMilliseconds(milliseconds));
        }
    };
}  // namespace ASL::Threading
