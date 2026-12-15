#pragma once

// ============================================================================
//  ASL/Threading/ThreadPool.h
//  ThreadPool —— 固定工作线程数的任务池
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 构造即启动 N 个工作线程（默认取逻辑核心数），全部从同一个
//     ConcurrentQueue 里取任务：无锁竞争之外的调度开销只有一次出队。
//  2. Submit 返回 Task<T>：调用方可以 Wait / Result，也可以完全忽略它
//     实现"发射后不管"。任务抛出的异常被捕获并存进 Task，不会终止进程。
//  3. Stop 采用"先关队列、再 join"的顺序：已入队的任务会执行完，
//     之后工作线程自然退出，不会丢任务。
//  4. 附带 ParallelFor：把 [0, count) 切成若干块并行执行，
//     适合像素处理、批量求和这类数据并行场景。
// ============================================================================

#include "../Collections/Queue.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Time/TimeSpan.h"
#include "ConcurrentQueue.h"
#include "Synchronization.h"
#include "Task.h"
#include "Thread.h"

#include <atomic>
#include <functional>
#include <thread>
#include <tuple>
#include <type_traits>
#include <utility>
#include <vector>

namespace ASL::Threading
{
    namespace Implementation
    {
        template <typename TResult, typename TCallable>
        /// <summary>
        /// 执行可调用体，把结果（或异常）写进 Task。
        ///
        /// 抽成独立函数而不是直接写在 submit 的 lambda 里：lambda + if constexpr +
        /// try/catch 这个组合会让 MSVC /W4 把 catch 块报成 C4702（无法访问的代码），
        /// 明明 callable 是可以抛的。放到普通函数模板里就干净了。
        /// </summary>
        /// <param name="task">其类型与用途由方法签名决定。</param>
        /// <param name="callable">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RunCallableIntoTask(const Task<TResult>& task, TCallable& callable) noexcept
        {
            try
            {
                if constexpr (std::is_void_v<TResult>)
                {
                    callable();
                    task.Complete();
                }
                else
                {
                    auto result = callable();
                    task.Complete(std::move(result));
                }
            }
            catch (...)
            {
                task.Fail(CaptureCurrentError());
            }
        }
    }  // namespace Implementation

    /// <summary>类型 <c>ThreadPool</c>：职责与用法见下列公开成员。</summary>
    class ThreadPool
    {
    public:
        /// <summary>别名 <c>WorkItem</c>：等价于声明中的目标类型。</summary>
        using WorkItem = Delegate<void()>;

    private:
        /// <summary>保存 <c>workers</c> 的状态；类型与取值范围见声明。</summary>
        std::vector<std::thread> workers;
        /// <summary>保存 <c>taskQueue</c> 的状态；类型与取值范围见声明。</summary>
        ConcurrentQueue<WorkItem> taskQueue;
        /// <summary>保存 <c>stateMutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex stateMutex;
        /// <summary>保存 <c>idleCondition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable idleCondition;
        SizeType activeTaskCount;      // 已入队但尚未完成的任务数
        /// <summary>保存 <c>workerCount</c> 的状态；类型与取值范围见声明。</summary>
        SizeType workerCount;
        /// <summary>保存 <c>running</c> 的状态；类型与取值范围见声明。</summary>
        bool running;

        /// <summary>提供 <c>WorkerLoop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void WorkerLoop()
        {
            WorkItem item;
            while (taskQueue.Dequeue(item))
            {
                item();

                {
                    std::lock_guard<std::mutex> lock(stateMutex);
                    if (activeTaskCount > 0)
                    {
                        --activeTaskCount;
                    }
                }
                idleCondition.notify_all();
            }
        }

        /// <summary>提供 <c>StartWorkers</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void StartWorkers(SizeType count)
        {
            workers.reserve(count);
            for (SizeType i = 0; i < count; ++i)
            {
                workers.emplace_back([this]() { WorkerLoop(); });
            }
        }

    public:
        /// <summary>workerCount 为 0 时使用逻辑核心数</summary>
        /// <param name="threadCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ThreadPool(SizeType threadCount = 0)
            : activeTaskCount(0)
            , workerCount(threadCount == 0 ? Thread::HardwareConcurrency() : threadCount)
            , running(true)
        {
            if (workerCount == 0)
            {
                workerCount = 1;
            }
            StartWorkers(workerCount);
        }

        /// <summary>构造 <c>ThreadPool</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ThreadPool&amp;</c>。</param>
        ThreadPool(const ThreadPool&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ThreadPool& operator=(const ThreadPool&) = delete;

        /// <summary>提供 <c>~ThreadPool</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~ThreadPool()
        {
            Stop(true);
        }

        // --------------------------------------------------------------------
        // 提交任务
        // --------------------------------------------------------------------
        /// <summary>提交并忽略结果</summary>
        /// <param name="item">单个元素。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Post(WorkItem item)
        {
            if (!running)
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(stateMutex);
                ++activeTaskCount;
            }
            if (!taskQueue.Enqueue(std::move(item)))
            {
                std::lock_guard<std::mutex> lock(stateMutex);
                if (activeTaskCount > 0)
                {
                    --activeTaskCount;
                }
            }
        }

        template <typename Callable, typename... Args>
        /// <summary>
        /// 提交并返回 Task&lt;T&gt;；T 为可调用对象的返回类型。
        ///
        /// 可调用对象与参数都被放进 shared_ptr 后再捕获：
        /// Delegate 要求可拷贝，而实参可能是只可移动的（如 UniquePointer），
        /// 这样包装之后两种情况都能提交。
        /// </summary>
        /// <param name="callable">其类型与用途由方法签名决定。</param>
        /// <param name="args">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        auto Submit(Callable&& callable, Args&&... args)
            -> Task<std::invoke_result_t<std::decay_t<Callable>, std::decay_t<Args>...>>
        {
            using CallableType = std::decay_t<Callable>;
            using ResultType = std::invoke_result_t<CallableType, std::decay_t<Args>...>;
            using ArgumentsType = std::tuple<std::decay_t<Args>...>;

            Task<ResultType> task = Task<ResultType>::CreatePending();
            auto callableHolder = Memory::MakeShared<CallableType>(std::forward<Callable>(callable));

            if constexpr (sizeof...(Args) == 0)
            {
                Post([task, callableHolder]() mutable
                {
                    Implementation::RunCallableIntoTask(task, *callableHolder);
                });
            }
            else
            {
                auto argumentsHolder = Memory::MakeShared<ArgumentsType>(std::forward<Args>(args)...);
                Post([task, callableHolder, argumentsHolder]() mutable
                {
                    auto invoke = [&]() -> decltype(auto)
                    {
                        return std::apply(*callableHolder, *argumentsHolder);
                    };
                    Implementation::RunCallableIntoTask(task, invoke);
                });
            }
            return task;
        }

        // --------------------------------------------------------------------
        // 状态与控制
        // --------------------------------------------------------------------
        /// <summary>提供 <c>WorkerCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType WorkerCount() const noexcept
        {
            return workerCount;
        }

        /// <summary>提供 <c>PendingCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType PendingCount() const
        {
            std::lock_guard<std::mutex> lock(stateMutex);
            return activeTaskCount;
        }

        /// <summary>判断 <c>IsRunning</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsRunning() const noexcept
        {
            return running;
        }

        /// <summary>等待所有已提交任务完成</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void WaitIdle()
        {
            std::unique_lock<std::mutex> lock(stateMutex);
            idleCondition.wait(lock, [this]() { return activeTaskCount == 0; });
        }

        /// <summary>提供 <c>WaitIdle</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool WaitIdle(const Time::TimeSpan& timeout)
        {
            std::unique_lock<std::mutex> lock(stateMutex);
            return idleCondition.wait_for(lock, std::chrono::nanoseconds(timeout.Ticks() * 100),
                                          [this]() { return activeTaskCount == 0; });
        }

        /// <summary>停止线程池；waitForPending 为 true 时先执行完已入队的任务</summary>
        /// <param name="waitForPending">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Stop(bool waitForPending = true)
        {
            if (!running)
            {
                return;
            }

            if (waitForPending)
            {
                WaitIdle();
            }

            running = false;
            taskQueue.Close();   // 唤醒所有工作线程
            for (std::thread& worker : workers)
            {
                if (worker.joinable())
                {
                    worker.join();
                }
            }
            workers.clear();
        }
    };

}  // namespace ASL::Threading
