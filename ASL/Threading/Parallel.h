#pragma once

// ============================================================================
//  ASL/Threading/Parallel.h
//  数据并行循环（对应 System.Threading.Tasks.Parallel）
//
//  两种入口
//  --------------------------------------------------------------------------
//    Parallel::For(count, body)    静态分块，body 只拿下标，适合"每项开销已知
//                                  且均匀"的场景（像素运算、矩阵行）；
//    Parallel::For(from, to, body) 动态领取下标（atomic 计数器）+ 支持 Break /
//                                  Stop / 取消 / 线程局部累加器，适合"每项开销
//                                  差异大"的场景（解析任务、网络请求扇出）。
//
//  调度策略
//  --------------------------------------------------------------------------
//  * 动态领取而不是静态切块：一个慢任务不会让某个线程拖住整轮；
//  * 工作线程数 = min(LogicalCoreCount, 待处理项数)，可用 ParallelOptions
//    显式覆盖（MaxDegreeOfParallelism = 1 退化为串行，便于调试）；
//  * 任何一次迭代抛出异常都会记录第一个异常、请求停止，并在 join 之后
//    原样重抛，这与 .NET 的 AggregateException 不同（C++ 侧只保留首个，
//    避免调用方为了拿错误码再包一层）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "CancellationToken.h"
#include "../Runtime/Exceptions.h"
#include "Interlocked.h"
#include "Thread.h"

#include <atomic>
#include <exception>
#include <functional>
#include <mutex>
#include <thread>
#include <utility>
#include <vector>

namespace ASL::Threading
{
    // ========================================================================
    //  ParallelOptions
    // ========================================================================
    /// <summary>类型 <c>ParallelOptions</c>：职责与用法见下列公开成员。</summary>
    struct ParallelOptions
    {
        /// <summary>-1（默认）= 使用逻辑核心数；1 = 串行执行</summary>
        Int32 MaxDegreeOfParallelism;
        /// <summary>保存 <c>Token</c> 的状态；类型与取值范围见声明。</summary>
        CancellationToken Token;

        /// <summary>提供 <c>ParallelOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ParallelOptions() noexcept
            : MaxDegreeOfParallelism(-1)
        {}

        /// <summary>提供 <c>ParallelOptions</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="token">取消令牌；触发后操作应尽快结束。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ParallelOptions(CancellationToken token) noexcept
            : MaxDegreeOfParallelism(-1)
            , Token(token)
        {}
    };

    // ========================================================================
    //  ParallelLoopState
    // ========================================================================
    /// <summary>类型 <c>ParallelLoopState</c>：职责与用法见下列公开成员。</summary>
    class ParallelLoopState
    {
    private:
        /// <summary>保存 <c>stopRequested</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> stopRequested;
        /// <summary>保存 <c>exceptional</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> exceptional;
        /// <summary>保存 <c>lowestBreak</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<Int64> lowestBreak;

    public:
        /// <summary>提供 <c>ParallelLoopState</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ParallelLoopState() noexcept
            : stopRequested(false)
            , exceptional(false)
            , lowestBreak(-1)
        {}

        /// <summary>立即停止：已经在跑的迭代会跑完，尚未开始的不再调度</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Stop() noexcept
        {
            stopRequested.store(true, std::memory_order_relaxed);
        }

        /// <summary>请求在第 iteration 次迭代之后停止（比 Stop 温和）</summary>
        /// <param name="iteration">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Break(Int64 iteration) noexcept
        {
            Int64 current = lowestBreak.load(std::memory_order_relaxed);
            while (iteration >= 0 && (current < 0 || iteration < current))
            {
                if (lowestBreak.compare_exchange_weak(current, iteration,
                                                      std::memory_order_relaxed))
                {
                    break;
                }
            }
        }

        /// <summary>判断 <c>IsStopped</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsStopped() const noexcept
        {
            return stopRequested.load(std::memory_order_relaxed);
        }

        /// <summary>判断 <c>IsExceptional</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsExceptional() const noexcept
        {
            return exceptional.load(std::memory_order_relaxed);
        }

        /// <summary>设置 <c>SetExceptional</c> 对应的值；校验与副作用见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetExceptional() noexcept
        {
            exceptional.store(true, std::memory_order_relaxed);
        }

        /// <summary>提供 <c>ShouldExitCurrentIteration</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool ShouldExitCurrentIteration() const noexcept
        {
            return IsStopped() || IsExceptional() || lowestBreak.load(std::memory_order_relaxed) >= 0;
        }

        /// <summary>请求 Break 的最小迭代号；-1 表示没有请求</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 LowestBreakIteration() const noexcept
        {
            return lowestBreak.load(std::memory_order_relaxed);
        }
    };

    // ========================================================================
    //  ParallelLoopResult
    // ========================================================================
    /// <summary>类型 <c>ParallelLoopResult</c>：职责与用法见下列公开成员。</summary>
    struct ParallelLoopResult
    {
        /// <summary>字段 <c>Stop</c>：保存所属类型的状态。</summary>
        bool IsCompleted;            ///< 全部迭代都跑完且没有 Break/Stop
        /// <summary>字段 <c>Break</c>：保存所属类型的状态。</summary>
        Int64 BreakIteration;        ///< Break 的位置；-1 表示未 Break

        /// <summary>提供 <c>ParallelLoopResult</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ParallelLoopResult() noexcept
            : IsCompleted(true)
            , BreakIteration(-1)
        {}

        /// <summary>判断当前对象是否具有 <c>HasBreakIteration</c> 描述的特征或成员。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool HasBreakIteration() const noexcept
        {
            return BreakIteration >= 0;
        }
    };

    namespace Implementation
    {
        /// <summary>计算实际工作线程数：不超过硬件并发，也不超过待处理项数</summary>
        /// <param name="requested">其类型与用途由方法签名决定。</param>
        /// <param name="workItems">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] inline Int32 ResolveDegree(Int32 requested, Int64 workItems) noexcept
        {
            Int32 hardware = static_cast<Int32>(Thread::HardwareConcurrency());
            if (hardware < 1)
            {
                hardware = 1;
            }
            Int32 degree = requested <= 0 ? hardware : requested;
            if (degree < 1)
            {
                degree = 1;
            }
            if (workItems < static_cast<Int64>(degree))
            {
                degree = static_cast<Int32>(workItems);
            }
            return degree;
        }

        /// <summary>迭代体共享的失败上下文</summary>
        struct LoopFailure
        {
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            std::mutex mutex;
            /// <summary>保存 <c>error</c> 的状态；类型与取值范围见声明。</summary>
            std::exception_ptr error;
            std::atomic<bool> canceled{ false };

            /// <summary>提供 <c>Capture</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Capture() noexcept
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (!error)
                {
                    error = std::current_exception();
                }
            }

            /// <summary>提供 <c>Rethrow</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            void Rethrow()
            {
                std::exception_ptr captured;
                {
                    std::lock_guard<std::mutex> lock(mutex);
                    captured = error;
                }
                if (captured)
                {
                    std::rethrow_exception(captured);
                }
                if (canceled.load(std::memory_order_relaxed))
                {
                    Runtime::ThrowHelper::Throw<Runtime::OperationCanceledException>();
                }
            }
        };

        template <typename TWorker>
        /// <summary>启动 degree 个工作线程执行 worker，全部结束后返回</summary>
        /// <param name="degree">其类型与用途由方法签名决定。</param>
        /// <param name="worker">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void RunWorkers(Int32 degree, TWorker worker)
        {
            if (degree <= 1)
            {
                worker();
                return;
            }
            std::vector<std::thread> threads;
            threads.reserve(static_cast<SizeType>(degree));
            for (Int32 i = 0; i < degree; ++i)
            {
                threads.emplace_back(worker);
            }
            for (std::thread& thread : threads)
            {
                thread.join();
            }
        }

        /// <summary>核心循环：动态领取 [from, to) 的下标</summary>
        template <typename TBody>
        inline ParallelLoopResult RunLoop(Int64 from, Int64 to, const ParallelOptions& options,
                                          TBody body)
        {
            ParallelLoopResult result;
            if (from >= to)
            {
                return result;
            }

            ParallelLoopState state;
            LoopFailure failure;
            std::atomic<Int64> cursor{ from };
            Int64 total = to - from;
            Int32 degree = ResolveDegree(options.MaxDegreeOfParallelism, total);

            auto worker = [&]()
            {
                while (!state.IsStopped())
                {
                    Int64 index = cursor.fetch_add(1, std::memory_order_relaxed);
                    if (index >= to)
                    {
                        break;
                    }
                    // Break 之后已经调度出去的迭代直接跳过，保证"不再执行新迭代"
                    Int64 breakAt = state.LowestBreakIteration();
                    if (breakAt >= 0 && index >= breakAt)
                    {
                        continue;
                    }
                    if (options.Token.IsCancellationRequested())
                    {
                        failure.canceled.store(true, std::memory_order_relaxed);
                        state.Stop();
                        break;
                    }
                    try
                    {
                        body(index, state);
                    }
                    catch (...)
                    {
                        failure.Capture();
                        state.SetExceptional();
                        state.Stop();
                        break;
                    }
                }
            };

            RunWorkers(degree, worker);

            result.BreakIteration = state.LowestBreakIteration();
            result.IsCompleted = !state.IsStopped() && !state.IsExceptional() &&
                                 result.BreakIteration < 0;
            failure.Rethrow();
            return result;
        }

        /// <summary>带线程局部累加器的循环：每个工作线程各自 init / finally</summary>
        template <typename TLocal, typename TInit, typename TBody, typename TFinally>
        inline ParallelLoopResult RunLoopLocal(Int64 from, Int64 to, const ParallelOptions& options,
                                               TInit localInit, TBody body, TFinally localFinally)
        {
            ParallelLoopResult result;
            if (from >= to)
            {
                return result;
            }

            ParallelLoopState state;
            LoopFailure failure;
            std::atomic<Int64> cursor{ from };
            Int64 total = to - from;
            Int32 degree = ResolveDegree(options.MaxDegreeOfParallelism, total);

            auto worker = [&]()
            {
                TLocal local = localInit();
                while (!state.IsStopped())
                {
                    Int64 index = cursor.fetch_add(1, std::memory_order_relaxed);
                    if (index >= to)
                    {
                        break;
                    }
                    Int64 breakAt = state.LowestBreakIteration();
                    if (breakAt >= 0 && index >= breakAt)
                    {
                        continue;
                    }
                    if (options.Token.IsCancellationRequested())
                    {
                        failure.canceled.store(true, std::memory_order_relaxed);
                        state.Stop();
                        break;
                    }
                    try
                    {
                        body(index, state, local);
                    }
                    catch (...)
                    {
                        failure.Capture();
                        state.SetExceptional();
                        state.Stop();
                        break;
                    }
                }
                localFinally(local);
            };

            RunWorkers(degree, worker);

            result.BreakIteration = state.LowestBreakIteration();
            result.IsCompleted = !state.IsStopped() && !state.IsExceptional() &&
                                 result.BreakIteration < 0;
            failure.Rethrow();
            return result;
        }
    }  // namespace Implementation

    // ========================================================================
    //  Parallel
    // ========================================================================
    /// <summary>类型 <c>Parallel</c>：职责与用法见下列公开成员。</summary>
    class Parallel final
    {
    public:
        /// <summary>提供 <c>Parallel</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Parallel() = delete;

        // --------------------------------------------------------------------
        //  For —— 只关心下标
        // --------------------------------------------------------------------
        template <typename TBody>
            requires std::is_invocable_v<TBody, Int32>
        /// <summary>提供 <c>For</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="from">其类型与用途由方法签名决定。</param>
        /// <param name="to">其类型与用途由方法签名决定。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void For(Int32 from, Int32 to, TBody body)
        {
            ParallelOptions options;
            (void)Implementation::RunLoop(from, to, options,
                                          [&body](Int64 index, ParallelLoopState&)
                                          { body(static_cast<Int32>(index)); });
        }

        template <typename TBody>
            requires std::is_invocable_v<TBody, Int32>
        /// <summary>提供 <c>For</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="from">其类型与用途由方法签名决定。</param>
        /// <param name="to">其类型与用途由方法签名决定。</param>
        /// <param name="options">可选项；默认值表示采用实现推荐的默认行为。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void For(Int32 from, Int32 to, const ParallelOptions& options, TBody body)
        {
            (void)Implementation::RunLoop(from, to, options,
                                          [&body](Int64 index, ParallelLoopState&)
                                          { body(static_cast<Int32>(index)); });
        }

        // --------------------------------------------------------------------
        //  For —— 需要 Break / Stop
        // --------------------------------------------------------------------
        template <typename TBody>
            requires std::is_invocable_v<TBody, Int32, ParallelLoopState&>
        /// <summary>提供 <c>For</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="from">其类型与用途由方法签名决定。</param>
        /// <param name="to">其类型与用途由方法签名决定。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static ParallelLoopResult For(Int32 from, Int32 to, TBody body)
        {
            ParallelOptions options;
            return Implementation::RunLoop(from, to, options,
                                           [&body](Int64 index, ParallelLoopState& state)
                                           { body(static_cast<Int32>(index), state); });
        }

        /// <summary>并行 for（可取消版本）：body 额外接收 <c>ParallelLoopState</c> 以请求停止。</summary>
        /// <param name="from">起始下标（含）。</param>
        /// <param name="to">结束下标（不含）。</param>
        /// <param name="options">并行选项（最大并发度等）。</param>
        /// <param name="body">循环体；第二参数可调用 <c>Stop</c>/<c>Break</c>。</param>
        /// <returns>包含是否提前结束与最低迭代号的执行结果。</returns>
        template <typename TBody>
            requires std::is_invocable_v<TBody, Int32, ParallelLoopState&>
        static ParallelLoopResult For(Int32 from, Int32 to, const ParallelOptions& options,
                                      TBody body)
        {
            return Implementation::RunLoop(from, to, options,
                                           [&body](Int64 index, ParallelLoopState& state)
                                           { body(static_cast<Int32>(index), state); });
        }

        // --------------------------------------------------------------------
        //  For<TLocal> —— 每个线程一个局部累加器（无锁归并）
        // --------------------------------------------------------------------
        template <typename TLocal, typename TInit, typename TBody, typename TFinally>
        /// <summary>函数 <c>For</c>：按参数完成对应操作。</summary>
        /// <param name="from">输入参数 <c>from</c>。</param>
        /// <param name="to">输入参数 <c>to</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <param name="localInit">输入参数 <c>localInit</c>。</param>
        /// <param name="body">输入参数 <c>body</c>。</param>
        /// <param name="localFinally">输入参数 <c>localFinally</c>。</param>
        /// <returns>操作结果。</returns>
        static ParallelLoopResult For(Int32 from, Int32 to, const ParallelOptions& options,
                                      TInit localInit, TBody body, TFinally localFinally)
        {
            return Implementation::RunLoopLocal<TLocal>(
                from, to, options, localInit,
                [&body](Int64 index, ParallelLoopState& state, TLocal& local)
                { body(static_cast<Int32>(index), state, local); },
                localFinally);
        }

        // --------------------------------------------------------------------
        //  ForEach
        // --------------------------------------------------------------------
        template <typename T, typename TBody>
        /// <summary>提供 <c>ForEach</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="items">元素序列。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ForEach(const Collections::List<T>& items, TBody body)
        {
            ParallelOptions options;
            (void)Implementation::RunLoop(
                0, static_cast<Int64>(items.Count()), options,
                [&items, &body](Int64 index, ParallelLoopState&)
                { body(items[static_cast<SizeType>(index)]); });
        }

        template <typename T, typename TBody>
        /// <summary>提供 <c>ForEach</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="items">元素序列。</param>
        /// <param name="count">元素个数。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void ForEach(const T* items, SizeType count, TBody body)
        {
            ParallelOptions options;
            (void)Implementation::RunLoop(
                0, static_cast<Int64>(count), options,
                [items, &body](Int64 index, ParallelLoopState&)
                { body(items[static_cast<SizeType>(index)]); });
        }

        template <typename T, typename TBody>
        /// <summary>函数 <c>ForEach</c>：按参数完成对应操作。</summary>
        /// <param name="items">输入参数 <c>items</c>。</param>
        /// <param name="options">输入参数 <c>options</c>。</param>
        /// <param name="body">输入参数 <c>body</c>。</param>
        /// <returns>操作结果。</returns>
        static ParallelLoopResult ForEach(const Collections::List<T>& items,
                                          const ParallelOptions& options, TBody body)
        {
            return Implementation::RunLoop(
                0, static_cast<Int64>(items.Count()), options,
                [&items, &body](Int64 index, ParallelLoopState& state)
                { body(items[static_cast<SizeType>(index)], state); });
        }

        // --------------------------------------------------------------------
        //  For(count) —— 静态分块的轻量数据并行
        // --------------------------------------------------------------------
        template <typename TBody>
        /// <summary>
        /// 把 [0, count) 均分成 workerCount 段并行执行；body 的签名为 void(SizeType index)。
        /// 每次调用都会新建线程，适合"单个元素工作量较大"的场景；
        /// 元素级工作量很小时串行循环更快（线程创建在几十微秒量级）。
        /// </summary>
        /// <param name="count">元素个数。</param>
        /// <param name="body">其类型与用途由方法签名决定。</param>
        /// <param name="workerCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void For(SizeType count, TBody body, SizeType workerCount = 0)
        {
            if (count == 0)
            {
                return;
            }
            if (workerCount == 0)
            {
                workerCount = Thread::HardwareConcurrency();
            }
            if (workerCount > count)
            {
                workerCount = count;
            }
            if (workerCount <= 1)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    body(i);
                }
                return;
            }

            std::atomic<SizeType> nextIndex{ 0 };
            SizeType chunkSize = (count + workerCount - 1) / workerCount;

            std::vector<std::thread> helpers;
            helpers.reserve(workerCount - 1);

            auto work = [&]()
            {
                // 按块领取任务，块内顺序执行，减少原子操作次数
                while (true)
                {
                    SizeType start = nextIndex.fetch_add(chunkSize, std::memory_order_relaxed);
                    if (start >= count)
                    {
                        return;
                    }
                    SizeType end = (start + chunkSize < count) ? (start + chunkSize) : count;
                    for (SizeType i = start; i < end; ++i)
                    {
                        body(i);
                    }
                }
            };

            for (SizeType i = 1; i < workerCount; ++i)
            {
                helpers.emplace_back(work);
            }
            work();   // 当前线程也参与，避免"只发命令不干活"
            for (std::thread& helper : helpers)
            {
                if (helper.joinable())
                {
                    helper.join();
                }
            }
        }

        // --------------------------------------------------------------------
        //  Invoke —— 若干独立动作并行执行
        // --------------------------------------------------------------------
        template <typename... TActions>
        /// <summary>提供 <c>Invoke</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="actions">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Invoke(TActions&&... actions)
        {
            std::vector<std::thread> threads;
            threads.reserve(sizeof...(TActions));
            // 折叠表达式逐项展开：在独立线程里执行各自的动作
            (threads.emplace_back(std::forward<TActions>(actions)), ...);
            for (std::thread& thread : threads)
            {
                thread.join();
            }
        }
    };
}  // namespace ASL::Threading
