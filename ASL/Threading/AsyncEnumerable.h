#pragma once

// ============================================================================
//  ASL/Threading/AsyncEnumerable.h
//  协程驱动的异步 —— TaskAwaiter / AsyncTask<T> / AsyncEnumerable<T>
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    await task                → co_await task（Task<T> 自带 operator co_await）
//    async Task<T> 方法        → 返回 AsyncTask<T> 的协程函数
//    IAsyncEnumerable<T>       → Threading::AsyncEnumerable<T>（带 co_yield 的生成器）
//    IAsyncEnumerator<T>       → Threading::AsyncEnumerator<T>
//    IAsyncDisposable          → Threading::AsyncDisposable
//    await foreach             → while (co_await enumerator.MoveNextAsync()) { ... }
//
//  为什么现在才做
//  --------------------------------------------------------------------------
//  这份库此前一直没有异步流：手写状态机不现实，而"把同步调用包一层就叫 Async"
//  只会误导人。C++20 的协程把这件事变得可行——编译器生成状态机，我们只提供
//  promise_type。
//
//  四个刻意的选择
//  --------------------------------------------------------------------------
//  1. **不实现 `for co_await (v : seq)`**。clang 里它的实现是 Coroutine TS 的
//     旧语义（已被 -Wdeprecated-coroutine 标记废弃，而且要求迭代器本身是
//     awaitable），跨编译器行为不一致。这里给显式循环：
//
//         auto enumerator = stream.GetAsyncEnumerator();
//         while (co_await enumerator.MoveNextAsync())
//         {
//             use(enumerator.Current());
//         }
//
//     语义清楚、所有编译器一致，也不必为迭代器再造一套 awaitable。
//
//  2. **状态机是真的会挂起**。MoveNextAsync 返回 Task<bool>：生成器体里只是
//     算一算再 co_yield 时，返回的是已完成的任务；如果它 co_await 了真正的
//     Task（磁盘 IO、线程池任务），返回的任务就还没完成，直到生成器再次产出
//     或结束。不存在"阻塞着假装异步"。
//
//  3. **异常不吞掉**。生成器体里抛出的异常存进 Task<bool>（Task::Fail），
//     被 co_await 时转成 ASL::Exceptions::InvalidOperationException 重新抛出。
//
//  4. **co_await 的挂起是无竞态的**。Task::ContinueWith 的语义是"未完成则登记，
//     已完成则当场执行"，于是 await_ready 之后、登记之前那一瞬间完成任务会变成
//     "在还没挂起时恢复协程"——未定义行为。这里用一个原子量做交接（见
//     TaskAwaiter::await_suspend 的注释），保证两条路径里恰好只有一方恢复协程。
//
//  生命周期约定
//  --------------------------------------------------------------------------
//  AsyncEnumerable 拥有生成器的帧；AsyncEnumerator 只是它的游标。
//  必须保证 **序列比游标活得久**，并且迭代期间不要销毁序列——帧里可能正挂着一个
//  尚未完成的任务。
//
//  AsyncTask 同理：它析构时直接销毁帧。如果那时协程正挂在一个尚未完成的任务上，
//  任务完成后的恢复回调就会踩到已释放的帧。要么用 GetResult()/Wait() 等到完成，
//  要么确保对象析构时它已经跑完。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Runtime/Exceptions.h"
#include "../String.h"
#include "CancellationToken.h"
#include "Task.h"

#include <atomic>
#include <condition_variable>
#include <coroutine>
#include <exception>
#include <mutex>
#include <type_traits>
#include <utility>

namespace ASL::Threading
{
    template <typename T>
    class AsyncTask;

    template <typename T>
    struct AsyncTaskPromise;

    template <typename T>
    class AsyncEnumerable;

    template <typename T>
    struct AsyncGeneratorPromise;

    namespace Implementation
    {
        template <typename T>
        /// <summary>造一个"已经完成"的 Task&lt;T&gt;（协程同步就绪时用）</summary>
        /// <param name="value">任务结果，按值接收后移动进任务；可为 T 的默认值。</param>
        /// <returns>已完成且未失败的 Task，IsCompleted 为 true，co_await 时不挂起。</returns>
        [[nodiscard]] inline Task<T> ReadyTask(T value)
        {
            Task<T> task = Task<T>::CreatePending();
            task.Complete(std::move(value));
            return task;
        }

        template <typename T>
        /// <summary>造一个"已经失败"的 Task&lt;T&gt;</summary>
        /// <param name="error">失败记录，failed 应为 true，message 为诊断文本；按值保存。</param>
        /// <returns>已完成且 IsFaulted 为 true 的任务，co_await 时抛 InvalidOperationException。</returns>
        [[nodiscard]] inline Task<T> FailedTask(TaskError error)
        {
            Task<T> task = Task<T>::CreatePending();
            task.Fail(error);
            return task;
        }

        /// <summary>记录当前异常的文字（不依赖 RTTI）</summary>
        /// <returns>failed 置 true 的 TaskError；无法识别的异常记为 "unknown asynchronous failure"。</returns>
        [[nodiscard]] inline TaskError CaptureError() noexcept
        {
            TaskError error;
            error.failed = true;
            const char* text = "unknown asynchronous failure";
            try
            {
                throw;
            }
            catch (const std::exception& exception)
            {
                text = exception.what();
            }
            catch (...)
            {
                text = "unknown asynchronous failure";
            }

            SizeType index = 0;
            while (text[index] != '\0' && index + 1 < sizeof(error.message))
            {
                error.message[index] = text[index];
                ++index;
            }
            error.message[index] = '\0';
            return error;
        }

        /// <summary>TaskError → 可抛的异常</summary>
        [[noreturn]] inline void ThrowTaskError(const TaskError& error)
        {
            Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                String(error.message[0] != '\0' ? error.message : "asynchronous operation failed"));
        }
    }  // namespace Implementation

    // ========================================================================
    //  TaskAwaiter —— 让 co_await 接上 Task<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>TaskAwaiter</c>：职责与用法见下列公开成员。</summary>
    struct TaskAwaiter
    {
        /// <summary>被 co_await 的任务；handedOff 与完成回调无竞态地交接恢复权，保证只恢复一次。</summary>
        Task<T> task;
        std::atomic<bool> handedOff{false};

        /// <summary>判断任务是否已完成，决定 co_await 能否跳过挂起。</summary>
        /// <returns>任务已完成（含失败）时为 true，直接走 await_resume；否则为 false。</returns>
        [[nodiscard]] bool await_ready() const noexcept
        {
            return task.IsCompleted();
        }

        /// <summary>
        /// 交接协议：原子量 exchange 的结果决定"谁来恢复协程"
        ///   * 回调先拿到 false（任务当场完成）→ 回调不恢复，由这里返回
        ///     continuation 做对称转移；
        ///   * 这里先拿到 false（任务还没完成）→ 返回 noop 真正挂起，
        ///     之后回调拿到 true 再恢复。
        /// 两条路径恰好一方拿到 false，不会漏恢复也不会重复恢复。
        /// </summary>
        /// <param name="continuation">当前协程的恢复句柄；任务完成后由它恢复执行。</param>
        /// <returns>交接期间任务已完成则返回 continuation 做对称转移；否则登记回调并返回 noop_coroutine 真正挂起。</returns>
        std::coroutine_handle<> await_suspend(std::coroutine_handle<> continuation)
        {
            task.ContinueWith([this, continuation]() {
                if (handedOff.exchange(true))
                {
                    continuation.resume();
                }
            });
            if (handedOff.exchange(true))
            {
                return continuation;
            }
            return std::noop_coroutine();
        }

        /// <summary>取出 co_await 的结果，任务失败时转抛异常。</summary>
        /// <returns>任务携带的结果值；任务失败则抛 InvalidOperationException，不返回结果。</returns>
        T await_resume()
        {
            if (task.IsFaulted())
            {
                Implementation::ThrowTaskError(task.Error());
            }
            return task.Result();
        }
    };

    template <>
    /// <summary>类型 <c>TaskAwaiter</c>：职责与用法见下列公开成员。</summary>
    struct TaskAwaiter<void>
    {
        /// <summary>被 co_await 的无结果任务；handedOff 保证完成回调与挂起路径只有一方恢复协程。</summary>
        Task<void> task;
        std::atomic<bool> handedOff{false};

        /// <summary>判断无结果任务是否已完成，决定 co_await 能否跳过挂起。</summary>
        /// <returns>任务已完成（含失败）时为 true；否则为 false。</returns>
        [[nodiscard]] bool await_ready() const noexcept
        {
            return task.IsCompleted();
        }

        /// <summary>无竞态地交接恢复权：任务先完成则登记回调由回调恢复，否则对称转移继续当前协程。</summary>
        /// <param name="continuation">当前协程的恢复句柄；任务完成后由它恢复执行。</param>
        /// <returns>交接期间任务已完成则返回 continuation；否则登记回调并返回 noop_coroutine 真正挂起。</returns>
        std::coroutine_handle<> await_suspend(std::coroutine_handle<> continuation)
        {
            task.ContinueWith([this, continuation]() {
                if (handedOff.exchange(true))
                {
                    continuation.resume();
                }
            });
            if (handedOff.exchange(true))
            {
                return continuation;
            }
            return std::noop_coroutine();
        }

        /// <summary>结束对无结果任务的 co_await，任务失败时抛 InvalidOperationException。</summary>
        void await_resume()
        {
            if (task.IsFaulted())
            {
                Implementation::ThrowTaskError(task.Error());
            }
        }
    };

    template <typename T>
    /// <summary>让 Task&lt;T&gt; 可被 co_await：按值接管任务并构造无竞态 awaiter。</summary>
    /// <param name="task">要等待的任务，按值传入后移动进 awaiter；可为空任务。</param>
    /// <returns>持有该任务的 TaskAwaiter，由编译器驱动挂起与恢复。</returns>
    [[nodiscard]] inline TaskAwaiter<T> operator co_await(Task<T> task) noexcept
    {
        // 直接构造返回值（保证拷贝消除）；TaskAwaiter 里有 atomic，不可移动
        return TaskAwaiter<T>{std::move(task)};
    }

    // ========================================================================
    //  AsyncTaskPromise<T> —— async Task<T> 的 promise
    //
    //  定义在 AsyncTask 之前（AsyncTask 要用 coroutine_handle<AsyncTaskPromise<T>>
    //  做句柄类型），所以 get_return_object 只有声明，定义放在类后面。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>AsyncTaskPromise</c>：职责与用法见下列公开成员。</summary>
    struct AsyncTaskPromise
    {
        /// <summary>协程 co_return 的结果，只在正常完成时持有值。</summary>
        Optional<T> value;
        /// <summary>unhandled_exception 捕获的失败记录，failed 为 true 表示异常终止。</summary>
        TaskError error;
        /// <summary>保护 completed / continuation 等状态的互斥量，保证等待方与 final_suspend 安全交接。</summary>
        std::mutex mutex;
        /// <summary>与 mutex 配合，供 GetResult / Wait 阻塞等待完成通知。</summary>
        std::condition_variable condition;
        /// <summary>首个等待者的恢复句柄；本实现只支持单一等待者。</summary>
        std::coroutine_handle<> continuation;
        /// <summary>协程是否已跑到 final_suspend，在 mutex 保护下写入。</summary>
        bool completed = false;
        /// <summary>惰性启动标记，确保 Start 与首次 co_await 只恢复一次协程。</summary>
        bool started = false;

        /// <summary>由 promise 反推协程句柄，构造返回给调用方的 AsyncTask。</summary>
        /// <returns>持有本协程句柄的任务；此时协程停在 initial_suspend，函数体尚未执行。</returns>
        AsyncTask<T> get_return_object() noexcept;

        /// <summary>惰性启动：创建后先挂起，直到 Start 或首次 co_await 才执行函数体。</summary>
        /// <returns>suspend_always，强制在入口处挂起。</returns>
        std::suspend_always initial_suspend() noexcept
        {
            return {};
        }

        /// <summary>类型 <c>FinalAwaiter</c>：职责与用法见下列公开成员。</summary>
        struct FinalAwaiter
        {
            /// <summary>所属 promise，完成时在其互斥量保护下写入状态并通知等待方。</summary>
            AsyncTaskPromise* promise;

            /// <summary>协程结束时总走 await_suspend 完成收尾，故不在此跳过。</summary>
            /// <returns>恒为 false。</returns>
            [[nodiscard]] bool await_ready() const noexcept
            {
                return false;
            }

            /// <summary>函数 <c>await_suspend</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>std::coroutine_handle&lt;&gt;</c>。</param>
            /// <returns>操作结果。</returns>
            std::coroutine_handle<> await_suspend(std::coroutine_handle<>) const noexcept
            {
                // 持锁通知：等待方（GetResult）一醒来就可能把整个 AsyncTask 连同
                // 这里的 mutex / condition_variable 一起销毁；在锁外 notify_all 的话，
                // 等待方可能在 notify 还没返回时就析构掉 condvar。
                std::coroutine_handle<> next;
                {
                    std::lock_guard<std::mutex> lock(promise->mutex);
                    promise->completed = true;
                    next = promise->continuation;
                    promise->condition.notify_all();
                }
                return next ? next : std::noop_coroutine();
            }

            /// <summary>通知完成后无需额外动作。</summary>
            void await_resume() const noexcept {}
        };

        /// <summary>协程退出时挂起并触发 FinalAwaiter，完成状态写入与等待方通知。</summary>
        /// <returns>持有本 promise 的 FinalAwaiter。</returns>
        FinalAwaiter final_suspend() noexcept
        {
            return FinalAwaiter{this};
        }

        /// <summary>接收 co_return 的结果，移动保存到 value 供 GetResult / await_resume 读取。</summary>
        /// <param name="result">协程返回的值，按值接收后移动；可为 T 的空对象。</param>
        void return_value(T result)
        {
            value = Optional<T>(std::move(result));
        }

        /// <summary>捕获协程体逃逸的异常并转为 TaskError，由 await_resume / GetResult 重抛。</summary>
        void unhandled_exception() noexcept
        {
            error = Implementation::CaptureError();
        }
    };

    template <>
    /// <summary>类型 <c>AsyncTaskPromise</c>：职责与用法见下列公开成员。</summary>
    struct AsyncTaskPromise<void>
    {
        /// <summary>unhandled_exception 捕获的失败记录，failed 为 true 表示异常终止。</summary>
        TaskError error;
        /// <summary>保护 completed / continuation 等状态的互斥量，保证等待方与 final_suspend 安全交接。</summary>
        std::mutex mutex;
        /// <summary>与 mutex 配合，供 GetResult / Wait 阻塞等待完成通知。</summary>
        std::condition_variable condition;
        /// <summary>首个等待者的恢复句柄；本实现只支持单一等待者。</summary>
        std::coroutine_handle<> continuation;
        /// <summary>协程是否已跑到 final_suspend，在 mutex 保护下写入。</summary>
        bool completed = false;
        /// <summary>惰性启动标记，确保 Start 与首次 co_await 只恢复一次协程。</summary>
        bool started = false;

        /// <summary>由 promise 反推协程句柄，构造返回给调用方的无结果 AsyncTask。</summary>
        /// <returns>持有本协程句柄的任务；此时协程停在 initial_suspend，函数体尚未执行。</returns>
        AsyncTask<void> get_return_object() noexcept;

        /// <summary>惰性启动：创建后先挂起，直到 Start 或首次 co_await 才执行函数体。</summary>
        /// <returns>suspend_always，强制在入口处挂起。</returns>
        std::suspend_always initial_suspend() noexcept
        {
            return {};
        }

        /// <summary>类型 <c>FinalAwaiter</c>：职责与用法见下列公开成员。</summary>
        struct FinalAwaiter
        {
            /// <summary>所属 promise，完成时在其互斥量保护下写入状态并通知等待方。</summary>
            AsyncTaskPromise* promise;

            /// <summary>协程结束时总走 await_suspend 完成收尾，故不在此跳过。</summary>
            /// <returns>恒为 false。</returns>
            [[nodiscard]] bool await_ready() const noexcept
            {
                return false;
            }

            /// <summary>函数 <c>await_suspend</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>std::coroutine_handle&lt;&gt;</c>。</param>
            /// <returns>操作结果。</returns>
            std::coroutine_handle<> await_suspend(std::coroutine_handle<>) const noexcept
            {
                // 同 AsyncTaskPromise<T>：持锁通知
                std::coroutine_handle<> next;
                {
                    std::lock_guard<std::mutex> lock(promise->mutex);
                    promise->completed = true;
                    next = promise->continuation;
                    promise->condition.notify_all();
                }
                return next ? next : std::noop_coroutine();
            }

            /// <summary>通知完成后无需额外动作。</summary>
            void await_resume() const noexcept {}
        };

        /// <summary>协程退出时挂起并触发 FinalAwaiter，完成状态写入与等待方通知。</summary>
        /// <returns>持有本 promise 的 FinalAwaiter。</returns>
        FinalAwaiter final_suspend() noexcept
        {
            return FinalAwaiter{this};
        }

        /// <summary>协程 co_return 时不保存结果，完成状态仍由 final_suspend 发布。</summary>
        void return_void() noexcept {}

        /// <summary>捕获协程体逃逸的异常并转为 TaskError，由 await_resume / GetResult 重抛。</summary>
        void unhandled_exception() noexcept
        {
            /// <summary>函数 <c>CaptureError</c>：按参数完成对应操作。</summary>
            /// <returns>操作结果。</returns>
            error = Implementation::CaptureError();
        }
    };

    // ========================================================================
    //  AsyncTask<T> —— 协程函数的返回类型（对应 async Task<T>）
    //
    //  惰性启动：创建时一行都不执行，第一次 co_await / Start 才开始。
    //  最外层（不在协程里）拿结果用 GetResult()，它阻塞到完成。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>AsyncTask</c>：职责与用法见下列公开成员。</summary>
    class AsyncTask
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;
        /// <summary>别名 <c>PromiseType</c>：等价于声明中的目标类型。</summary>
        using PromiseType = AsyncTaskPromise<T>;
        /// <summary>别名 <c>promise_type</c>：等价于声明中的目标类型。</summary>
        using promise_type = PromiseType;
        /// <summary>别名 <c>HandleType</c>：等价于声明中的目标类型。</summary>
        using HandleType = std::coroutine_handle<PromiseType>;

    private:
        /// <summary>绑定的协程帧句柄；为 nullptr 时对象处于空状态。</summary>
        HandleType handle;

    public:
        /// <summary>由协程句柄构造任务，接管该协程帧。</summary>
        /// <param name="coroutine">promise 已初始化的协程句柄，通常来自 get_return_object。</param>
        explicit AsyncTask(HandleType coroutine) noexcept
            : handle(coroutine)
        {}

        /// <summary>构造空任务：handle 为 nullptr，IsValid 为 false，GetResult 返回默认值。</summary>
        AsyncTask() noexcept = default;

        /// <summary>移动构造：转移协程帧所有权，并把源对象置为空任务。</summary>
        /// <param name="other">被移动的源任务；移动后其 handle 为 nullptr。</param>
        AsyncTask(AsyncTask&& other) noexcept
            : handle(other.handle)
        {
            other.handle = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        AsyncTask& operator=(AsyncTask&& other) noexcept
        {
            if (this != &other)
            {
                if (handle)
                {
                    handle.destroy();
                }
                handle = other.handle;
                other.handle = nullptr;
            }
            return *this;
        }

        /// <summary>函数 <c>AsyncTask</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const AsyncTask&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        AsyncTask(const AsyncTask&) = delete;
        /// <summary>禁用拷贝赋值：协程帧只能有一个所有者。</summary>
        AsyncTask& operator=(const AsyncTask&) = delete;

        /// <summary>销毁任务并释放协程帧；若协程仍挂在未完成的任务上，销毁帧不安全，调用前须确保已完成。</summary>
        ~AsyncTask()
        {
            if (handle)
            {
                handle.destroy();
            }
        }

        /// <summary>判断对象是否绑定了协程帧。</summary>
        /// <returns>handle 非空时为 true；默认构造或已被移动后为 false。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return static_cast<bool>(handle);
        }

        /// <summary>判断任务是否已结束（空任务视为已结束）。</summary>
        /// <returns>无协程帧或协程已 done 时为 true；仍在挂起或执行中为 false。</returns>
        [[nodiscard]] bool IsCompleted() const noexcept
        {
            return !handle || handle.done();
        }

        /// <summary>启动（已启动或已完成则什么都不做）</summary>
        void Start()
        {
            if (handle && !handle.done() && !handle.promise().started)
            {
                handle.promise().started = true;
                handle.resume();
            }
        }

        /// <summary>阻塞到完成并取结果；失败时抛 InvalidOperationException</summary>
        /// <returns>协程结果值；空任务返回 T()，失败则抛异常而非返回结果。</returns>
        T GetResult()
        {
            Start();
            if (!handle)
            {
                return T();
            }
            PromiseType& promise = handle.promise();
            std::unique_lock<std::mutex> lock(promise.mutex);
            promise.condition.wait(lock, [&promise]() { return promise.completed; });
            if (promise.error.failed)
            {
                const TaskError error = promise.error;
                lock.unlock();
                Implementation::ThrowTaskError(error);
            }
            if (promise.value.HasValue())
            {
                return promise.value.Value();
            }
            return T();
        }

        /// <summary>阻塞到任务完成但不取结果；失败时仅等待、不抛异常。</summary>
        void Wait()
        {
            Start();
            if (!handle)
            {
                return;
            }
            PromiseType& promise = handle.promise();
            std::unique_lock<std::mutex> lock(promise.mutex);
            promise.condition.wait(lock, [&promise]() { return promise.completed; });
        }

        /// <summary>类型 <c>Awaiter</c>：职责与用法见下列公开成员。</summary>
        struct Awaiter
        {
            /// <summary>被 co_await 的任务引用；awaiter 存活期间任务必须有效。</summary>
            AsyncTask& task;

            /// <summary>判断任务是否已结束，决定 co_await 是否跳过挂起。</summary>
            /// <returns>无协程帧或协程已 done 时为 true；否则为 false。</returns>
            [[nodiscard]] bool await_ready() const noexcept
            {
                return !task.handle || task.handle.done();
            }

            /// <summary>
            /// 惰性任务在"第一次被人 await"时启动：直接把控制权对称转移给任务体，
            /// 任务结束时 final_suspend 再把控制权交回 continuation。
            /// </summary>
            /// <param name="continuation">当前协程的恢复句柄，存入 promise 供任务完成时恢复。</param>
            /// <returns>首次等待返回任务句柄以启动任务；已启动则返回 noop_coroutine 继续挂起。仅支持单一等待者。</returns>
            std::coroutine_handle<> await_suspend(std::coroutine_handle<> continuation)
            {
                PromiseType& promise = task.handle.promise();
                promise.continuation = continuation;
                if (!promise.started)
                {
                    promise.started = true;
                    return task.handle;
                }
                return std::noop_coroutine();
            }

            /// <summary>取出 co_await 的结果，任务失败时转抛异常。</summary>
            /// <returns>协程结果值；promise 未设置值则返回 T()，失败则抛 InvalidOperationException。</returns>
            T await_resume()
            {
                PromiseType& promise = task.handle.promise();
                if (promise.error.failed)
                {
                    Implementation::ThrowTaskError(promise.error);
                }
                if (promise.value.HasValue())
                {
                    return promise.value.Value();
                }
                return T();
            }
        };

        /// <summary>仅在右值上启用 co_await，避免对共享或已销毁的任务重复等待。</summary>
        /// <returns>绑定到本任务的 Awaiter，由编译器驱动挂起与恢复。</returns>
        [[nodiscard]] Awaiter operator co_await() && noexcept
        {
            return Awaiter{*this};
        }
    };

    template <typename T>
    /// <summary>函数 <c>get_return_object</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline AsyncTask<T> AsyncTaskPromise<T>::get_return_object() noexcept
    {
        return AsyncTask<T>(std::coroutine_handle<AsyncTaskPromise<T>>::from_promise(*this));
    }

    // ========================================================================
    //  AsyncTask<void>
    // ========================================================================
    template <>
    /// <summary>类型 <c>AsyncTask</c>：职责与用法见下列公开成员。</summary>
    class AsyncTask<void>
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = void;
        /// <summary>别名 <c>PromiseType</c>：等价于声明中的目标类型。</summary>
        using PromiseType = AsyncTaskPromise<void>;
        /// <summary>别名 <c>promise_type</c>：等价于声明中的目标类型。</summary>
        using promise_type = PromiseType;
        /// <summary>别名 <c>HandleType</c>：等价于声明中的目标类型。</summary>
        using HandleType = std::coroutine_handle<PromiseType>;

    private:
        /// <summary>绑定的协程帧句柄；为 nullptr 时对象处于空状态。</summary>
        HandleType handle;

    public:
        /// <summary>由协程句柄构造任务，接管该协程帧。</summary>
        /// <param name="coroutine">promise 已初始化的协程句柄，通常来自 get_return_object。</param>
        explicit AsyncTask(HandleType coroutine) noexcept
            : handle(coroutine)
        {}

        /// <summary>构造空任务：handle 为 nullptr，IsValid 为 false，GetResult 返回默认值。</summary>
        AsyncTask() noexcept = default;

        /// <summary>移动构造：转移协程帧所有权，并把源对象置为空任务。</summary>
        /// <param name="other">被移动的源任务；移动后其 handle 为 nullptr。</param>
        AsyncTask(AsyncTask&& other) noexcept
            : handle(other.handle)
        {
            other.handle = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        AsyncTask& operator=(AsyncTask&& other) noexcept
        {
            if (this != &other)
            {
                if (handle)
                {
                    handle.destroy();
                }
                handle = other.handle;
                other.handle = nullptr;
            }
            return *this;
        }

        /// <summary>函数 <c>AsyncTask</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const AsyncTask&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        AsyncTask(const AsyncTask&) = delete;
        /// <summary>禁用拷贝赋值：协程帧只能有一个所有者。</summary>
        AsyncTask& operator=(const AsyncTask&) = delete;

        /// <summary>销毁任务并释放协程帧；若协程仍挂在未完成的任务上，销毁帧不安全，调用前须确保已完成。</summary>
        ~AsyncTask()
        {
            if (handle)
            {
                handle.destroy();
            }
        }

        /// <summary>判断对象是否绑定了协程帧。</summary>
        /// <returns>handle 非空时为 true；默认构造或已被移动后为 false。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return static_cast<bool>(handle);
        }

        /// <summary>判断任务是否已结束（空任务视为已结束）。</summary>
        /// <returns>无协程帧或协程已 done 时为 true；仍在挂起或执行中为 false。</returns>
        [[nodiscard]] bool IsCompleted() const noexcept
        {
            return !handle || handle.done();
        }

        /// <summary>首次恢复协程；已启动、已结束或空任务均不动作。</summary>
        void Start()
        {
            if (handle && !handle.done() && !handle.promise().started)
            {
                handle.promise().started = true;
                handle.resume();
            }
        }

        /// <summary>阻塞到无结果任务完成，失败时抛 InvalidOperationException。</summary>
        void GetResult()
        {
            Start();
            if (!handle)
            {
                return;
            }
            PromiseType& promise = handle.promise();
            std::unique_lock<std::mutex> lock(promise.mutex);
            promise.condition.wait(lock, [&promise]() { return promise.completed; });
            if (promise.error.failed)
            {
                const TaskError error = promise.error;
                lock.unlock();
                Implementation::ThrowTaskError(error);
            }
        }

        /// <summary>等待任务完成的别名，语义同 GetResult（失败同样抛异常）。</summary>
        void Wait()
        {
            GetResult();
        }

        /// <summary>类型 <c>Awaiter</c>：职责与用法见下列公开成员。</summary>
        struct Awaiter
        {
            /// <summary>被 co_await 的任务引用；awaiter 存活期间任务必须有效。</summary>
            AsyncTask& task;

            /// <summary>判断任务是否已结束，决定 co_await 是否跳过挂起。</summary>
            /// <returns>无协程帧或协程已 done 时为 true；否则为 false。</returns>
            [[nodiscard]] bool await_ready() const noexcept
            {
                return !task.handle || task.handle.done();
            }

            /// <summary>首次 co_await 时惰性启动任务：把控制权对称转移给任务体，结束时由 final_suspend 交回 continuation。</summary>
            /// <param name="continuation">当前协程的恢复句柄，存入 promise 供任务完成时恢复。</param>
            /// <returns>首次等待返回任务句柄以启动它；已启动则返回 noop_coroutine 继续挂起。仅支持单一等待者。</returns>
            std::coroutine_handle<> await_suspend(std::coroutine_handle<> continuation)
            {
                PromiseType& promise = task.handle.promise();
                promise.continuation = continuation;
                if (!promise.started)
                {
                    promise.started = true;
                    return task.handle;
                }
                return std::noop_coroutine();
            }

            /// <summary>结束 co_await，任务失败时转抛 InvalidOperationException。</summary>
            void await_resume()
            {
                PromiseType& promise = task.handle.promise();
                if (promise.error.failed)
                {
                    Implementation::ThrowTaskError(promise.error);
                }
            }
        };

        /// <summary>仅在右值上启用 co_await，避免对共享或已销毁的任务重复等待。</summary>
        /// <returns>绑定到本任务的 Awaiter，由编译器驱动挂起与恢复。</returns>
        [[nodiscard]] Awaiter operator co_await() && noexcept
        {
            return Awaiter{*this};
        }
    };

    /// <summary>函数 <c>get_return_object</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline AsyncTask<void> AsyncTaskPromise<void>::get_return_object() noexcept
    {
        return AsyncTask<void>(std::coroutine_handle<AsyncTaskPromise<void>>::from_promise(*this));
    }

    // ========================================================================
    //  AsyncGeneratorPromise<T> —— co_yield 生成器的 promise
    //
    //  定义在 AsyncEnumerable 之前（两个类都要用它做句柄类型），
    //  get_return_object 只有声明。
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>AsyncGeneratorPromise</c>：职责与用法见下列公开成员。</summary>
    struct AsyncGeneratorPromise
    {
        /// <summary>当前 co_yield 产出的元素，供 HasCurrent / Current 读取。</summary>
        Optional<T> current;
        /// <summary>交付给消费者的 Task&lt;bool&gt;；完成即表示一次 MoveNextAsync 结束。</summary>
        Task<bool> pending;
        /// <summary>生成器体逃逸的异常，暂存到 final_suspend 再 Fail 给 pending。</summary>
        TaskError error;
        /// <summary>同步产出标记：resume 返回后由 MoveNextAsync 据此交付 true，避免重入正在执行的协程。</summary>
        bool yielded = false;
        std::atomic<bool> finished{false};
        std::atomic<bool> resuming{false};

        /// <summary>由 promise 反推协程句柄，构造返回给调用方的 AsyncEnumerable。</summary>
        /// <returns>拥有该协程帧的序列；此时生成器停在 initial_suspend，尚未产出任何元素。</returns>
        AsyncEnumerable<T> get_return_object() noexcept;

        /// <summary>惰性启动：序列创建后先挂起，首次 MoveNextAsync 才推进生成器。</summary>
        /// <returns>suspend_always，强制在入口处挂起。</returns>
        std::suspend_always initial_suspend() noexcept
        {
            return {};
        }

        /// <summary>
        /// 产出点：**必须等协程真正挂起之后再完成任务**
        ///
        /// 曾经直接在 yield_value 里 Complete(true)：那时协程还在跑，
        /// 消费者被同步恢复后马上又调 MoveNextAsync -&gt; resume()，等于恢复一个
        /// 正在执行的协程，未定义行为。改成在 await_suspend 里交付就安全了。
        /// 同步产出（在 MoveNextAsync 的 resume 调用栈里）不在这里交付，
        /// 而是由 MoveNextAsync 在 resume 返回后补上——否则同步生成器会
        /// 一路嵌套下去，1000 个元素就把栈吃光。
        /// </summary>
        struct YieldAwaiter
        {
            /// <summary>所属生成器 promise，在协程真正挂起后才交付元素。</summary>
            AsyncGeneratorPromise* promise;

            /// <summary>总在 await_suspend 中交付，故不在此跳过。</summary>
            /// <returns>恒为 false。</returns>
            [[nodiscard]] bool await_ready() const noexcept
            {
                return false;
            }

            /// <summary>函数 <c>await_suspend</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>std::coroutine_handle&lt;&gt;</c>。</param>
            /// <returns>操作结果。</returns>
            void await_suspend(std::coroutine_handle<>) const noexcept
            {
                if (!promise->resuming.load(std::memory_order_acquire) && promise->pending.IsValid())
                {
                    promise->pending.Complete(true);
                }
            }

            /// <summary>交付元素后无需额外动作。</summary>
            void await_resume() const noexcept {}
        };

        /// <summary>接收 co_yield 的值并标记为已产出，由 YieldAwaiter 在挂起后交付给消费者。</summary>
        /// <param name="value">产出的元素，按值接收后移动进 current；yielded 置 true。</param>
        YieldAwaiter yield_value(T value)
        {
            current = Optional<T>(std::move(value));
            yielded = true;
            return YieldAwaiter{this};
        }

        /// <summary>
        /// 结束点：同样等挂起之后再交付"没有更多元素"（或最后一个异常）。
        ///
        /// 异常也**不能**在 unhandled_exception 里直接 Fail：那一刻协程还在跑，
        /// 完成 pending 会同步恢复消费者，消费者紧接着又调 MoveNextAsync -&gt;
        /// resume() 一个正在执行的协程——和 yield_value 当初的坑一模一样，
        /// 表现是偶发段错误（10 次里 1 次）。
        /// </summary>
        struct FinalAwaiter
        {
            /// <summary>所属生成器 promise，在协程挂起后交付结束或异常。</summary>
            AsyncGeneratorPromise* promise;

            /// <summary>总在 await_suspend 中发布结束状态，故不在此跳过。</summary>
            /// <returns>恒为 false。</returns>
            [[nodiscard]] bool await_ready() const noexcept
            {
                return false;
            }

            /// <summary>函数 <c>await_suspend</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>std::coroutine_handle&lt;&gt;</c>。</param>
            /// <returns>操作结果。</returns>
            void await_suspend(std::coroutine_handle<>) const noexcept
            {
                promise->finished.store(true, std::memory_order_release);
                if (promise->resuming.load(std::memory_order_acquire) || !promise->pending.IsValid())
                {
                    return;   // 同步路径交给 MoveNextAsync 在 resume 返回后交付
                }
                if (promise->error.failed)
                {
                    promise->pending.Fail(promise->error);
                    promise->error = TaskError{};
                }
                else
                {
                    promise->pending.Complete(false);
                }
            }

            /// <summary>发布结束或异常后无需额外动作。</summary>
            void await_resume() const noexcept {}
        };

        /// <summary>生成器结束时挂起，由 FinalAwaiter 向消费者发布结束或异常。</summary>
        /// <returns>持有本 promise 的 FinalAwaiter。</returns>
        FinalAwaiter final_suspend() noexcept
        {
            return FinalAwaiter{this};
        }

        /// <summary>生成器 co_return 时清空 current，使 HasCurrent 转为 false。</summary>
        void return_void() noexcept
        {
            current.Reset();
        }

        /// <summary>只记录异常，交由 final_suspend 在协程挂起后交付，避免重入正在执行的协程。</summary>
        void unhandled_exception() noexcept
        {
            // 只记下来，交付交给 final_suspend（那时协程才真正挂起）
            error = Implementation::CaptureError();
        }
    };

    // ========================================================================
    //  AsyncEnumerator<T> —— 异步游标（不拥有帧）
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>AsyncEnumerator</c>：职责与用法见下列公开成员。</summary>
    class AsyncEnumerator
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;
        /// <summary>别名 <c>PromiseType</c>：等价于声明中的目标类型。</summary>
        using PromiseType = AsyncGeneratorPromise<T>;
        /// <summary>别名 <c>HandleType</c>：等价于声明中的目标类型。</summary>
        using HandleType = std::coroutine_handle<PromiseType>;

    private:
        /// <summary>绑定的协程帧句柄；为 nullptr 时对象处于空状态。</summary>
        HandleType handle;
        /// <summary>游标持有的取消令牌；MoveNextAsync 在推进前检查它，已取消则直接结束迭代。</summary>
        CancellationToken token;

    public:
        /// <summary>构造绑定到生成器帧的游标；游标不拥有帧，序列必须比游标活得久。</summary>
        /// <param name="coroutine">来自序列的生成器协程句柄；可为空以构造空游标。</param>
        /// <param name="cancellation">取消令牌，按值保存；已取消时 MoveNextAsync 直接结束迭代。</param>
        AsyncEnumerator(HandleType coroutine, CancellationToken cancellation) noexcept
            : handle(coroutine)
            , token(std::move(cancellation))
        {}

        /// <summary>构造空游标：无帧，IsValid 与 HasCurrent 为 false，MoveNextAsync 恒返回 false。</summary>
        AsyncEnumerator() noexcept = default;

        /// <summary>判断对象是否绑定了协程帧。</summary>
        /// <returns>handle 非空时为 true；默认构造或已被移动后为 false。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return static_cast<bool>(handle);
        }

        /// <summary>读取本游标使用的取消令牌。</summary>
        /// <returns>构造时传入令牌的常量引用，生命周期随游标。</returns>
        [[nodiscard]] const CancellationToken& Cancellation() const noexcept
        {
            return token;
        }

        /// <summary>判断游标当前是否停在一个已产出的元素上。</summary>
        /// <returns>游标有效且 current 持有值时为 true；迭代结束或尚未推进时为 false。</returns>
        [[nodiscard]] bool HasCurrent() const noexcept
        {
            return handle && handle.promise().current.HasValue();
        }

        /// <summary>
        /// 推进到下一个元素；返回的任务在有元素时为 true
        ///
        /// 注意：不允许多个线程同时对同一个游标调用 MoveNextAsync。
        /// </summary>
        /// <returns>任务结果为 true 表示产出新元素（用 Current 读取）；false 表示迭代结束、令牌已取消或游标为空。失败时任务携带异常。</returns>
        Task<bool> MoveNextAsync() const
        {
            if (!handle)
            {
                return Implementation::ReadyTask(false);
            }
            PromiseType& promise = handle.promise();
            if (handle.done() || promise.finished.load(std::memory_order_acquire))
            {
                if (promise.error.failed)
                {
                    const TaskError captured = promise.error;
                    promise.error = TaskError{};
                    return Implementation::FailedTask<bool>(captured);
                }
                return Implementation::ReadyTask(false);
            }
            if (token.IsCancellationRequested())
            {
                return Implementation::ReadyTask(false);
            }

            Task<bool> completion = Task<bool>::CreatePending();
            promise.pending = completion;
            promise.yielded = false;
            promise.resuming.store(true, std::memory_order_release);
            handle.resume();
            promise.resuming.store(false, std::memory_order_release);

            // 同步产出 / 同步结束：此刻协程已经挂起，在这里交付不会重入
            if (promise.yielded)
            {
                promise.yielded = false;
                completion.Complete(true);
            }
            else if (promise.finished.load(std::memory_order_acquire))
            {
                if (promise.error.failed)
                {
                    completion.Fail(promise.error);
                    promise.error = TaskError{};
                }
                else
                {
                    completion.Complete(false);
                }
            }
            return completion;
        }

        /// <summary>当前元素（只在 MoveNextAsync 返回 true 后有效）</summary>
        /// <returns>当前元素的引用；仅在 MoveNextAsync 返回 true 后有效，否则访问 Optional 空值属未定义行为。</returns>
        [[nodiscard]] T& Current() const
        {
            return handle.promise().current.Value();
        }
    };

    // ========================================================================
    //  AsyncEnumerable<T> —— 带 co_yield 的异步生成器
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>AsyncEnumerable</c>：职责与用法见下列公开成员。</summary>
    class AsyncEnumerable
    {
    public:
        /// <summary>别名 <c>ValueType</c>：等价于声明中的目标类型。</summary>
        using ValueType = T;
        /// <summary>别名 <c>EnumeratorType</c>：等价于声明中的目标类型。</summary>
        using EnumeratorType = AsyncEnumerator<T>;
        /// <summary>别名 <c>PromiseType</c>：等价于声明中的目标类型。</summary>
        using PromiseType = AsyncGeneratorPromise<T>;
        /// <summary>别名 <c>promise_type</c>：等价于声明中的目标类型。</summary>
        using promise_type = PromiseType;
        /// <summary>别名 <c>HandleType</c>：等价于声明中的目标类型。</summary>
        using HandleType = std::coroutine_handle<PromiseType>;

    private:
        /// <summary>绑定的协程帧句柄；为 nullptr 时对象处于空状态。</summary>
        HandleType handle;

    public:
        /// <summary>由生成器协程句柄构造序列；序列拥有该帧并在析构时销毁。</summary>
        /// <param name="coroutine">生成器 promise 的协程句柄，通常来自 get_return_object。</param>
        explicit AsyncEnumerable(HandleType coroutine) noexcept
            : handle(coroutine)
        {}

        /// <summary>构造空序列：无帧，GetAsyncEnumerator 产出的游标 MoveNextAsync 恒为 false。</summary>
        AsyncEnumerable() noexcept = default;

        /// <summary>移动构造：转移生成器帧所有权，并把源序列置空。</summary>
        /// <param name="other">被移动的源序列；移动后其 handle 为 nullptr。</param>
        AsyncEnumerable(AsyncEnumerable&& other) noexcept
            : handle(other.handle)
        {
            other.handle = nullptr;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        AsyncEnumerable& operator=(AsyncEnumerable&& other) noexcept
        {
            if (this != &other)
            {
                if (handle)
                {
                    handle.destroy();
                }
                handle = other.handle;
                other.handle = nullptr;
            }
            return *this;
        }

        /// <summary>函数 <c>AsyncEnumerable</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const AsyncEnumerable&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        AsyncEnumerable(const AsyncEnumerable&) = delete;
        /// <summary>禁用拷贝赋值：生成器帧不可共享。</summary>
        AsyncEnumerable& operator=(const AsyncEnumerable&) = delete;

        /// <summary>销毁序列并释放生成器帧；迭代期间或仍有游标时销毁不安全，须保证序列比游标活得久。</summary>
        ~AsyncEnumerable()
        {
            if (handle)
            {
                handle.destroy();
            }
        }

        /// <summary>判断对象是否绑定了协程帧。</summary>
        /// <returns>handle 非空时为 true；默认构造或已被移动后为 false。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return static_cast<bool>(handle);
        }

        /// <summary>取游标；序列必须在游标存活期间存活</summary>
        [[nodiscard]] AsyncEnumerator<T> GetAsyncEnumerator(
            CancellationToken cancellation = CancellationToken()) const noexcept
        {
            return AsyncEnumerator<T>(handle, std::move(cancellation));
        }
    };

    template <typename T>
    /// <summary>函数 <c>get_return_object</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    [[nodiscard]] inline AsyncEnumerable<T> AsyncGeneratorPromise<T>::get_return_object() noexcept
    {
        return AsyncEnumerable<T>(std::coroutine_handle<AsyncGeneratorPromise<T>>::from_promise(*this));
    }

    // ========================================================================
    //  AsyncDisposable —— 对应 IAsyncDisposable
    // ========================================================================
    /// <summary>类型 <c>AsyncDisposable</c>：职责与用法见下列公开成员。</summary>
    class AsyncDisposable
    {
    public:
        /// <summary>虚析构，允许通过接口指针安全释放派生资源。</summary>
        virtual ~AsyncDisposable() = default;

        /// <summary>异步释放资源，对应 System.IAsyncDisposable.DisposeAsync。</summary>
        /// <returns>释放完成时完成的任务；失败任务在 co_await 时抛异常。派生类必须实现。</returns>
        virtual Task<void> DisposeAsync() = 0;
    };

    // ========================================================================
    //  组合子
    // ========================================================================

    template <typename T, typename Body>
    /// <summary>依次处理每个元素（body 必须返回可 co_await 的对象）</summary>
    /// <param name="source">要遍历的序列，非拥有引用；必须在返回任务完成前保持有效。</param>
    /// <param name="body">逐元素调用的异步主体，返回值须可 co_await；其异常会传播到结果任务。</param>
    /// <returns>任务在所有元素处理完毕后完成；可 co_await，失败时抛 body 或迭代中的异常。</returns>
    AsyncTask<void> ForEachAsync(AsyncEnumerable<T>& source, Body body)
    {
        auto enumerator = source.GetAsyncEnumerator();
        while (co_await enumerator.MoveNextAsync())
        {
            co_await body(enumerator.Current());
        }
    }

    template <typename T>
    /// <summary>收成一个 List&lt;T&gt;</summary>
    /// <param name="source">要收集的序列，非拥有引用；必须在任务完成前保持有效。</param>
    /// <returns>任务携带按迭代顺序收集的 List&lt;T&gt;；空序列返回空列表。</returns>
    AsyncTask<Collections::List<T>> ToListAsync(AsyncEnumerable<T>& source)
    {
        Collections::List<T> items;
        auto enumerator = source.GetAsyncEnumerator();
        while (co_await enumerator.MoveNextAsync())
        {
            items.PushBack(enumerator.Current());
        }
        co_return items;
    }

    template <typename T, typename Selector>
    /// <summary>映射：一边读一边产出</summary>
    /// <param name="source">源序列，非拥有引用；惰性读取，不预先缓存全部元素。</param>
    /// <param name="selector">把 T&amp; 映射为目标类型的可调用对象；返回类型决定结果序列的元素类型。</param>
    /// <returns>惰性异步序列，每次 MoveNextAsync 触发一次源读取与映射。</returns>
    auto SelectAsync(AsyncEnumerable<T>& source, Selector selector)
        -> AsyncEnumerable<std::invoke_result_t<Selector, T&>>
    {
        auto enumerator = source.GetAsyncEnumerator();
        while (co_await enumerator.MoveNextAsync())
        {
            co_yield static_cast<std::invoke_result_t<Selector, T&>>(selector(enumerator.Current()));
        }
    }

    template <typename T, typename Predicate>
    /// <summary>过滤</summary>
    /// <param name="source">源序列，非拥有引用；惰性读取。</param>
    /// <param name="predicate">接收 T&amp; 并返回可转 bool 值的可调用对象。</param>
    /// <returns>惰性异步序列，只产出使 predicate 为 true 的元素。</returns>
    AsyncEnumerable<T> WhereAsync(AsyncEnumerable<T>& source, Predicate predicate)
    {
        auto enumerator = source.GetAsyncEnumerator();
        while (co_await enumerator.MoveNextAsync())
        {
            if (predicate(enumerator.Current()))
            {
                co_yield enumerator.Current();
            }
        }
    }

    template <typename T, typename Body>
    /// <summary>
    /// 等价于 C# 的 `await using`：正常结束或抛异常都会 DisposeAsync
    ///
    /// 析构函数里没法 co_await，所以这里的释放是阻塞等待——与 C# 的
    /// `await using` 在语义上一致（离开作用域前一定释放完），只是当前线程会被占住。
    /// </summary>
    /// <param name="resource">按值持有的资源，须提供 DisposeAsync；body 接收其引用。</param>
    /// <param name="body">对资源执行的可 co_await 操作，返回值被丢弃。</param>
    /// <returns>任务在 body 完成且资源释放后完成；正常结束或 body 抛异常都会释放资源，但释放过程是阻塞等待。</returns>
    AsyncTask<void> UseAsync(T resource, Body body)
    {
        struct Finalizer
        {
            /// <summary>要释放的资源引用；由 UseAsync 的局部资源保证其存活。</summary>
            T& target;

            /// <summary>析构时同步等待 DisposeAsync 完成，确保离开作用域前释放完毕；与 C# await using 语义一致，但会占住当前线程。</summary>
            ~Finalizer()
            {
                target.DisposeAsync().Wait();
            }
        };

        Finalizer finalizer{resource};
        co_await body(resource);
        (void)finalizer;
    }
}  // namespace ASL::Threading
