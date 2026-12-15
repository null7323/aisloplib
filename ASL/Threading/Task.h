#pragma once

// ============================================================================
//  ASL/Threading/Task.h
//  Task<T> —— 异步任务的结果句柄
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 与 .NET 的 Task 同名同义：Task 是"一个可能还没完成的计算"，
//     Wait 等待完成，Result 取值（未完成时自动阻塞）。
//  2. 共享状态放在堆上并由智能指针管理：Task 可拷贝、可跨线程传递，
//     生命周期跟着最后一个持有者走。
//  3. 任务函数抛出的异常不会被吞掉：ThreadPool 会在工作线程里捕获，
//     存入 Task 后由 Result() 重新抛出（与 std::future 的行为一致）。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Core/Utility.h"
#include "../Memory/Pointer.h"
#include "../Time/TimeSpan.h"

#include <chrono>
#include <condition_variable>
#include <exception>
#include <functional>
#include <mutex>
#include <utility>

namespace ASL::Threading
{
    /// <summary>任务执行期间抛出的异常（避免 std::exception_ptr 需要 RTTI）</summary>
    struct TaskError
    {
        /// <summary>保存 <c>failed</c> 的状态；类型与取值范围见声明。</summary>
        bool failed = false;
        /// <summary>字段 <c>message</c>：保存所属类型的状态。</summary>
        char message[256] = {};
    };

    namespace Implementation
    {
        /// <summary>依次执行完成回调；单个回调抛出的异常被吞掉，不能影响其它等待者</summary>
        inline void RunContinuations(Collections::List<Delegate<void()>>& continuations) noexcept
        {
            for (Delegate<void()>& continuation : continuations)
            {
                try
                {
                    if (continuation)
                    {
                        continuation();
                    }
                }
                catch (...)
                {
                }
            }
            continuations.Clear();
        }

        /// <summary>记录当前异常信息（不依赖 typeid / RTTI）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline TaskError CaptureCurrentError() noexcept
        {
            TaskError error;
            error.failed = true;
            const char* text = "unknown task failure";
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
                text = "unknown task failure";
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
    }  // namespace Implementation

    // ========================================================================
    //  Task<T>
    // ========================================================================
    template <typename T>
    /// <summary>类型 <c>Task</c>：职责与用法见下列公开成员。</summary>
    class Task
    {
    private:
        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            mutable std::mutex mutex;
            /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
            std::condition_variable condition;
            /// <summary>保存 <c>completed</c> 的状态；类型与取值范围见声明。</summary>
            bool completed = false;
            /// <summary>保存 <c>value</c> 的状态；类型与取值范围见声明。</summary>
            Optional<T> value;
            /// <summary>保存 <c>error</c> 的状态；类型与取值范围见声明。</summary>
            TaskError error;
            /// <summary>函数 <c>void</c>：按参数完成对应操作。</summary>
            Collections::List<Delegate<void()>> continuations;
        };

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<State> state;

    public:
        /// <summary>别名 <c>ResultType</c>：等价于声明中的目标类型。</summary>
        using ResultType = T;

        /// <summary>提供 <c>Task</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Task() noexcept = default;

        /// <summary>提供 <c>Task</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="sharedState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Task(Memory::SharedPointer<State> sharedState) noexcept
            : state(std::move(sharedState))
        {}

        /// <summary>供线程池调用的内部构造：创建一份新的共享状态</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Task CreatePending()
        {
            return Task(Memory::MakeShared<State>());
        }

        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return static_cast<bool>(state);
        }

        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const
        {
            if (!state)
            {
                return true;
            }
            std::lock_guard<std::mutex> lock(state->mutex);
            return state->completed;
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait() const
        {
            if (!state)
            {
                return;
            }
            std::unique_lock<std::mutex> lock(state->mutex);
            state->condition.wait(lock, [this]() { return state->completed; });
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(const Time::TimeSpan& timeout) const
        {
            if (!state)
            {
                return true;
            }
            std::unique_lock<std::mutex> lock(state->mutex);
            return state->condition.wait_for(lock, std::chrono::nanoseconds(timeout.Ticks() * 100),
                                             [this]() { return state->completed; });
        }

        /// <summary>取结果；未完成时阻塞。任务失败时返回默认构造的值。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        T Result() const
        {
            if (!state)
            {
                return T();
            }
            std::unique_lock<std::mutex> lock(state->mutex);
            state->condition.wait(lock, [this]() { return state->completed; });
            if (state->value.HasValue())
            {
                return state->value.Value();
            }
            return T();
        }

        /// <summary>任务是否以异常结束</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool IsFaulted() const
        {
            if (!state)
            {
                return false;
            }
            std::lock_guard<std::mutex> lock(state->mutex);
            return state->error.failed;
        }

        /// <summary>输出 <c>Error</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TaskError Error() const
        {
            if (!state)
            {
                return TaskError{};
            }
            std::lock_guard<std::mutex> lock(state->mutex);
            return state->error;
        }

        /// <summary>
        /// 供线程池写入结果 / 标记完成
        /// 注册"完成时回调"：未完成则登记，已完成则立刻在当前线程执行。
        /// 回调里不要再抛异常（内部会吞掉），也不要假设它在哪个线程上运行。
        /// </summary>
        void ContinueWith(Delegate<void()> continuation) const
        {
            if (!state || !continuation)
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (!state->completed)
                {
                    state->continuations.PushBack(std::move(continuation));
                    return;
                }
            }
            continuation();
        }

        /// <summary>提供 <c>Complete</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Complete(T value) const
        {
            if (!state)
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->value = Optional<T>(std::move(value));
                state->completed = true;
            }
            Collections::List<Delegate<void()>> continuations;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                continuations.Swap(state->continuations);
            }
            state->condition.notify_all();
            Implementation::RunContinuations(continuations);
        }

        /// <summary>提供 <c>Fail</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Fail(TaskError error) const
        {
            if (!state)
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->error = error;
                state->completed = true;
            }
            Collections::List<Delegate<void()>> continuations;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                continuations.Swap(state->continuations);
            }
            state->condition.notify_all();
            Implementation::RunContinuations(continuations);
        }
    };

    // ========================================================================
    //  Task<void>
    // ========================================================================
    template <>
    /// <summary>类型 <c>Task</c>：职责与用法见下列公开成员。</summary>
    class Task<void>
    {
    private:
        /// <summary>类型 <c>State</c>：职责与用法见下列公开成员。</summary>
        struct State
        {
            /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
            mutable std::mutex mutex;
            /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
            std::condition_variable condition;
            /// <summary>保存 <c>completed</c> 的状态；类型与取值范围见声明。</summary>
            bool completed = false;
            /// <summary>保存 <c>error</c> 的状态；类型与取值范围见声明。</summary>
            TaskError error;
            /// <summary>函数 <c>void</c>：按参数完成对应操作。</summary>
            Collections::List<Delegate<void()>> continuations;
        };

        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        Memory::SharedPointer<State> state;

    public:
        /// <summary>别名 <c>ResultType</c>：等价于声明中的目标类型。</summary>
        using ResultType = void;

        /// <summary>提供 <c>Task</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Task() noexcept = default;

        /// <summary>提供 <c>Task</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="sharedState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Task(Memory::SharedPointer<State> sharedState) noexcept
            : state(std::move(sharedState))
        {}

        /// <summary>构造并返回 <c>CreatePending</c> 描述的新实例或结果。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Task CreatePending()
        {
            return Task(Memory::MakeShared<State>());
        }

        /// <summary>判断 <c>IsValid</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsValid() const noexcept
        {
            return static_cast<bool>(state);
        }

        /// <summary>判断 <c>IsCompleted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsCompleted() const
        {
            if (!state)
            {
                return true;
            }
            std::lock_guard<std::mutex> lock(state->mutex);
            return state->completed;
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait() const
        {
            if (!state)
            {
                return;
            }
            std::unique_lock<std::mutex> lock(state->mutex);
            state->condition.wait(lock, [this]() { return state->completed; });
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(const Time::TimeSpan& timeout) const
        {
            if (!state)
            {
                return true;
            }
            std::unique_lock<std::mutex> lock(state->mutex);
            return state->condition.wait_for(lock, std::chrono::nanoseconds(timeout.Ticks() * 100),
                                             [this]() { return state->completed; });
        }

        /// <summary>判断 <c>IsFaulted</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsFaulted() const
        {
            if (!state)
            {
                return false;
            }
            std::lock_guard<std::mutex> lock(state->mutex);
            return state->error.failed;
        }

        /// <summary>输出 <c>Error</c> 对应的日志级别消息。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TaskError Error() const
        {
            if (!state)
            {
                return TaskError{};
            }
            std::lock_guard<std::mutex> lock(state->mutex);
            return state->error;
        }

        /// <summary>函数 <c>ContinueWith</c>：按参数完成对应操作。</summary>
        /// <param name="continuation">输入参数 <c>continuation</c>。</param>
        /// <returns>操作结果。</returns>
        void ContinueWith(Delegate<void()> continuation) const
        {
            if (!state || !continuation)
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                if (!state->completed)
                {
                    state->continuations.PushBack(std::move(continuation));
                    return;
                }
            }
            continuation();
        }

        /// <summary>提供 <c>Complete</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Complete() const
        {
            if (!state)
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->completed = true;
            }
            Collections::List<Delegate<void()>> continuations;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                continuations.Swap(state->continuations);
            }
            state->condition.notify_all();
            Implementation::RunContinuations(continuations);
        }

        /// <summary>提供 <c>Fail</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="error">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Fail(TaskError error) const
        {
            if (!state)
            {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                state->error = error;
                state->completed = true;
            }
            Collections::List<Delegate<void()>> continuations;
            {
                std::lock_guard<std::mutex> lock(state->mutex);
                continuations.Swap(state->continuations);
            }
            state->condition.notify_all();
            Implementation::RunContinuations(continuations);
        }
    };
}  // namespace ASL::Threading
