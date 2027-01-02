#pragma once

// ============================================================================
//  ASL/Threading/Slim.h
//  等待句柄与轻量同步原语（对应 System.Threading 的
//  WaitHandle / EventWaitHandle / ManualResetEventSlim / SemaphoreSlim /
//  Monitor / ReaderWriterLockSlim）
//
//  与 Synchronization.h 的分工
//  --------------------------------------------------------------------------
//  Synchronization.h 里是“重量级、每次都进内核”的那一档（Mutex /
//  Semaphore / ManualResetEvent / AutoResetEvent / ReadWriteLock）。
//  本文件是 .NET 里带 "Slim" 与 "WaitHandle" 的那一档：
//
//    * WaitHandle              —— 等待句柄基类（WaitOne 家族 + WaitAny/WaitAll）
//    * EventWaitHandle         —— 手动/自动复位事件，可做 WaitHandle 多态
//    * ManualResetEventSlim    —— 先自旋后阻塞，适合“短等待、偶发竞争”
//    * SemaphoreSlim           —— 计数信号量，带超时与最大计数
//    * Monitor                 —— 可重入锁 + Wait/Pulse/PulseAll（.NET 的 lock 语义）
//    * ReaderWriterLockSlim    —— 读/写/可升级读三种模式 + 递归策略
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 所有等待都遵循 .NET 的超时约定：-1 无限等待、0 只探测一次、
//     返回 false 表示超时（而不是抛异常）。
//  2. 快路径先自旋（SpinWait 分级退避），慢路径才进条件变量，
//     避免“刚释放就被唤醒”的上下文切换抖动。
//  3. 释放侧一律 notify_all：这些原语不保证 FIFO，虚假唤醒由谓词循环兜住。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Time/TimeSpan.h"
#include "SpinLock.h"
#include "Thread.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <map>
#include <mutex>
#include <thread>

namespace ASL::Threading
{
    // ========================================================================
    //  WaitHandle —— 等待句柄基类
    // ========================================================================
    /// <summary>类型 <c>WaitHandle</c>：职责与用法见下列公开成员。</summary>
    class WaitHandle
    {
    public:
        /// <summary>无限等待（对应 .NET WaitHandle.Infinite）</summary>
        static constexpr Int32 Infinite = -1;

        /// <summary>WaitAny 因超时返回的值</summary>
        static constexpr Int32 WaitTimeout = 258;

        /// <summary>提供 <c>~WaitHandle</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~WaitHandle() = default;

        /// <summary>构造 <c>WaitHandle</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const WaitHandle&amp;</c>。</param>
        WaitHandle(const WaitHandle&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        WaitHandle& operator=(const WaitHandle&) = delete;

        /// <summary>无限等待</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual bool WaitOne() = 0;

        /// <summary>带毫秒超时：-1 无限、0 只探测</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual bool WaitOne(Int32 millisecondsTimeout) = 0;

        /// <summary>提供 <c>WaitOne</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool WaitOne(const Time::TimeSpan& timeout)
        {
            const Int64 milliseconds = timeout.Ticks() / Time::TimeSpan::TicksPerMillisecond;
            if (milliseconds > 0x7FFFFFFF)
            {
                return WaitOne();
            }
            return WaitOne(static_cast<Int32>(milliseconds));
        }

    protected:
        /// <summary>提供 <c>WaitHandle</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        WaitHandle() = default;
    };

    namespace Implementation
    {
        /// <summary>把毫秒超时换算成截止时刻</summary>
        [[nodiscard]] inline std::chrono::steady_clock::time_point WaitDeadline(
            Int32 millisecondsTimeout) noexcept
        {
            return (millisecondsTimeout == WaitHandle::Infinite)
                       ? (std::chrono::steady_clock::time_point::max)()
                       : std::chrono::steady_clock::now() +
                             std::chrono::milliseconds(millisecondsTimeout);
        }

        /// <summary>校验输入是否满足 <c>ValidateTimeout</c> 描述的约束。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void ValidateTimeout(Int32 millisecondsTimeout)
        {
            if (millisecondsTimeout < WaitHandle::Infinite)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(
                    String("millisecondsTimeout must be -1 or a non-negative value."));
            }
        }
    }  // namespace Implementation

    // ========================================================================
    //  EventWaitHandle —— 手动 / 自动复位事件
    // ========================================================================
    /// <summary>类型 <c>EventWaitHandle</c>：职责与用法见下列公开成员。</summary>
    class EventWaitHandle : public WaitHandle
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>signaled</c> 的状态；类型与取值范围见声明。</summary>
        bool signaled;
        /// <summary>保存 <c>manualReset</c> 的状态；类型与取值范围见声明。</summary>
        bool manualReset;

    public:
        /// <summary>提供 <c>EventWaitHandle</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialState">其类型与用途由方法签名决定。</param>
        /// <param name="manual">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit EventWaitHandle(bool initialState = false, bool manual = true)
            : signaled(initialState)
            , manualReset(manual)
        {}

        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set() noexcept
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                signaled = true;
            }
            condition.notify_all();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            std::lock_guard<std::mutex> lock(mutex);
            signaled = false;
        }

        /// <summary>判断 <c>IsSet</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSet() const noexcept
        {
            std::lock_guard<std::mutex> lock(mutex);
            return signaled;
        }

        /// <summary>提供 <c>WaitOne</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool WaitOne() override
        {
            std::unique_lock<std::mutex> lock(mutex);
            condition.wait(lock, [this]() { return signaled; });
            if (!manualReset)
            {
                signaled = false;
            }
            return true;
        }

        /// <summary>提供 <c>WaitOne</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool WaitOne(Int32 millisecondsTimeout) override
        {
            Implementation::ValidateTimeout(millisecondsTimeout);
            if (millisecondsTimeout == Infinite)
            {
                return WaitOne();
            }

            std::unique_lock<std::mutex> lock(mutex);
            bool ready = true;
            if (millisecondsTimeout == 0)
            {
                ready = signaled;
            }
            else
            {
                ready = condition.wait_for(lock, std::chrono::milliseconds(millisecondsTimeout),
                                           [this]() { return signaled; });
            }
            if (!ready)
            {
                return false;
            }
            if (!manualReset)
            {
                signaled = false;
            }
            return true;
        }

        /// <summary>等待任意一个句柄；返回被置位的下标，超时返回 WaitTimeout</summary>
        [[nodiscard]] static Int32 WaitAny(WaitHandle* const* handles, SizeType count,
                                           Int32 millisecondsTimeout = Infinite)
        {
            if (handles == nullptr || count == 0)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("handles must not be empty."));
            }
            Implementation::ValidateTimeout(millisecondsTimeout);
            const auto deadline = Implementation::WaitDeadline(millisecondsTimeout);
            SpinWait wait;
            for (;;)
            {
                for (SizeType i = 0; i < count; ++i)
                {
                    if (handles[i]->WaitOne(0))
                    {
                        return static_cast<Int32>(i);
                    }
                }
                if (std::chrono::steady_clock::now() >= deadline)
                {
                    return WaitTimeout;
                }
                wait.SpinOnce();
            }
        }

        /// <summary>等待全部句柄</summary>
        [[nodiscard]] static bool WaitAll(WaitHandle* const* handles, SizeType count,
                                         Int32 millisecondsTimeout = Infinite)
        {
            if (handles == nullptr || count == 0)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("handles must not be empty."));
            }
            Implementation::ValidateTimeout(millisecondsTimeout);
            const auto deadline = Implementation::WaitDeadline(millisecondsTimeout);
            for (SizeType i = 0; i < count; ++i)
            {
                Int32 budget = Infinite;
                if (millisecondsTimeout != Infinite)
                {
                    const auto remaining = std::chrono::duration_cast<std::chrono::milliseconds>(
                        deadline - std::chrono::steady_clock::now()).count();
                    budget = static_cast<Int32>(remaining < 0 ? 0 : remaining);
                }
                if (!handles[i]->WaitOne(budget))
                {
                    return false;
                }
            }
            return true;
        }
    };

    // ========================================================================
    //  ManualResetEventSlim —— 先自旋后阻塞的手动复位事件
    // ========================================================================
    /// <summary>类型 <c>ManualResetEventSlim</c>：职责与用法见下列公开成员。</summary>
    class ManualResetEventSlim
    {
    private:
        /// <summary>保存 <c>signaled</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> signaled;
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;

    public:
        /// <summary>提供 <c>ManualResetEventSlim</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ManualResetEventSlim(bool initialState = false) noexcept
            : signaled(initialState)
        {}

        /// <summary>构造 <c>ManualResetEventSlim</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ManualResetEventSlim&amp;</c>。</param>
        ManualResetEventSlim(const ManualResetEventSlim&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ManualResetEventSlim& operator=(const ManualResetEventSlim&) = delete;

        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set() noexcept
        {
            if (signaled.exchange(true, std::memory_order_acq_rel))
            {
                return;   // 已经置位：不必唤醒
            }
            condition.notify_all();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            signaled.store(false, std::memory_order_release);
        }

        /// <summary>判断 <c>IsSet</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsSet() const noexcept
        {
            return signaled.load(std::memory_order_acquire);
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait()
        {
            (void)Wait(WaitHandle::Infinite);
        }

        /// <summary>返回 false 表示超时</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(Int32 millisecondsTimeout)
        {
            Implementation::ValidateTimeout(millisecondsTimeout);
            if (signaled.load(std::memory_order_acquire))
            {
                return true;
            }
            if (millisecondsTimeout == 0)
            {
                return false;
            }

            // 快路径：短等待先自旋，避免立刻进内核
            const auto deadline = Implementation::WaitDeadline(millisecondsTimeout);
            const Int32 spinBudget = (millisecondsTimeout == WaitHandle::Infinite)
                                         ? 40
                                         : (millisecondsTimeout < 40 ? millisecondsTimeout : 40);
            SpinWait wait;
            for (Int32 i = 0; i < spinBudget; ++i)
            {
                if (signaled.load(std::memory_order_acquire))
                {
                    return true;
                }
                wait.SpinOnce();
                if (deadline != (std::chrono::steady_clock::time_point::max)() &&
                    std::chrono::steady_clock::now() >= deadline)
                {
                    return signaled.load(std::memory_order_acquire);
                }
            }

            std::unique_lock<std::mutex> lock(mutex);
            const auto ready = [this]() { return signaled.load(std::memory_order_acquire); };
            if (millisecondsTimeout == WaitHandle::Infinite)
            {
                condition.wait(lock, ready);
                return true;
            }
            return condition.wait_until(lock, deadline, ready);
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(const Time::TimeSpan& timeout)
        {
            const Int64 milliseconds = timeout.Ticks() / Time::TimeSpan::TicksPerMillisecond;
            return Wait(milliseconds > 0x7FFFFFFF ? -1 : static_cast<Int32>(milliseconds));
        }
    };

    // ========================================================================
    //  SemaphoreSlim —— 计数信号量（快路径直接扣减，慢路径阻塞）
    // ========================================================================
    /// <summary>类型 <c>SemaphoreSlim</c>：职责与用法见下列公开成员。</summary>
    class SemaphoreSlim
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>currentCount</c> 的状态；类型与取值范围见声明。</summary>
        Int32 currentCount;
        /// <summary>保存 <c>maximumCount</c> 的状态；类型与取值范围见声明。</summary>
        Int32 maximumCount;

    public:
        /// <summary>提供 <c>SemaphoreSlim</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCount">其类型与用途由方法签名决定。</param>
        /// <param name="maxCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SemaphoreSlim(Int32 initialCount, Int32 maxCount = 0x7FFFFFFF)
            : currentCount(initialCount)
            , maximumCount(maxCount)
        {
            if (initialCount < 0 || maxCount <= 0 || initialCount > maxCount)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(
                    String("initialCount must be within [0, maxCount]."));
            }
        }

        /// <summary>构造 <c>SemaphoreSlim</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SemaphoreSlim&amp;</c>。</param>
        SemaphoreSlim(const SemaphoreSlim&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SemaphoreSlim& operator=(const SemaphoreSlim&) = delete;

        /// <summary>提供 <c>CurrentCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 CurrentCount() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return currentCount;
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait()
        {
            (void)Wait(WaitHandle::Infinite);
        }

        /// <summary>返回 false 表示超时</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(Int32 millisecondsTimeout)
        {
            Implementation::ValidateTimeout(millisecondsTimeout);

            // 快路径：一次扣减成功就不进条件变量
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (currentCount > 0)
                {
                    --currentCount;
                    return true;
                }
                if (millisecondsTimeout == 0)
                {
                    return false;
                }
            }

            std::unique_lock<std::mutex> lock(mutex);
            const auto ready = [this]() { return currentCount > 0; };
            bool acquired = true;
            if (millisecondsTimeout == WaitHandle::Infinite)
            {
                condition.wait(lock, ready);
            }
            else
            {
                acquired = condition.wait_for(lock,
                                              std::chrono::milliseconds(millisecondsTimeout), ready);
            }
            if (!acquired)
            {
                return false;
            }
            --currentCount;
            return true;
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(const Time::TimeSpan& timeout)
        {
            const Int64 milliseconds = timeout.Ticks() / Time::TimeSpan::TicksPerMillisecond;
            return Wait(milliseconds > 0x7FFFFFFF ? -1 : static_cast<Int32>(milliseconds));
        }

        /// <summary>释放（计数加一，可一次加多个）；返回释放后的计数</summary>
        /// <param name="releaseCount">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Int32 Release(Int32 releaseCount = 1)
        {
            if (releaseCount < 1)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(
                    String("releaseCount must be at least 1."));
            }
            Int32 result = 0;
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (currentCount > maximumCount - releaseCount)
                {
                    Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                        String("SemaphoreSlim count would exceed the maximum."));
                }
                currentCount += releaseCount;
                result = currentCount;
            }
            condition.notify_all();
            return result;
        }
    };

    // ========================================================================
    //  Monitor —— 可重入锁 + Wait / Pulse / PulseAll
    //
    //  与 .NET 的差异：.NET 把锁挂在对象头（Monitor.Enter(obj)），C++ 对象
    //  没有对象头，因此这里把“锁对象”显式化：每个 Monitor 实例就是一把锁。
    //  语义（可重入、Wait 原子地释放并重新获取、Pulse 放行一个）保持一致。
    //
    //  Wait/Pulse 必须**在持有锁时**调用，与 .NET 的要求相同。
    // ========================================================================
    /// <summary>类型 <c>Monitor</c>：职责与用法见下列公开成员。</summary>
    class Monitor
    {
    private:
        /// <summary>保存 <c>gate</c> 的状态；类型与取值范围见声明。</summary>
        std::recursive_mutex gate;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable_any condition;
        Int32 waitCount = 0;      // 正在 Wait 里（已释放锁）的线程数
        Int32 wakePermits = 0;    // Pulse 发出的“唤醒券”，防止虚假唤醒吃掉通知

    public:
        /// <summary>提供 <c>Monitor</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Monitor() = default;

        /// <summary>构造 <c>Monitor</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Monitor&amp;</c>。</param>
        Monitor(const Monitor&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Monitor& operator=(const Monitor&) = delete;

        /// <summary>提供 <c>Enter</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Enter()
        {
            gate.lock();
        }

        /// <summary>尝试完成 <c>TryEnter</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryEnter()
        {
            return gate.try_lock();
        }

        /// <summary>尝试完成 <c>TryEnter</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryEnter(Int32 millisecondsTimeout)
        {
            Implementation::ValidateTimeout(millisecondsTimeout);
            if (millisecondsTimeout == WaitHandle::Infinite)
            {
                gate.lock();
                return true;
            }
            const auto deadline = Implementation::WaitDeadline(millisecondsTimeout);
            SpinWait wait;
            for (;;)
            {
                if (gate.try_lock())
                {
                    return true;
                }
                if (std::chrono::steady_clock::now() >= deadline)
                {
                    return gate.try_lock();
                }
                wait.SpinOnce();
            }
        }

        /// <summary>提供 <c>Exit</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Exit()
        {
            gate.unlock();
        }

        /// <summary>释放锁并等待 Pulse；返回 false 表示超时（返回时锁已重新持有）</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(Int32 millisecondsTimeout = WaitHandle::Infinite)
        {
            Implementation::ValidateTimeout(millisecondsTimeout);
            std::unique_lock<std::recursive_mutex> lock(gate, std::adopt_lock);
            ++waitCount;
            const auto ready = [this]() { return wakePermits > 0; };
            bool signaled = true;
            if (millisecondsTimeout == WaitHandle::Infinite)
            {
                condition.wait(lock, ready);
            }
            else
            {
                signaled = condition.wait_for(lock, std::chrono::milliseconds(millisecondsTimeout),
                                              ready);
            }
            --waitCount;
            if (signaled && wakePermits > 0)
            {
                --wakePermits;
            }
            lock.release();   // 锁仍由调用方持有，不要在这里解锁
            return signaled;
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(const Time::TimeSpan& timeout)
        {
            const Int64 milliseconds = timeout.Ticks() / Time::TimeSpan::TicksPerMillisecond;
            return Wait(milliseconds > 0x7FFFFFFF ? -1 : static_cast<Int32>(milliseconds));
        }

        /// <summary>唤醒一个等待者（无等待者时是空操作）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Pulse()
        {
            if (waitCount == 0 || wakePermits >= waitCount)
            {
                return;
            }
            ++wakePermits;
            condition.notify_one();
        }

        /// <summary>唤醒全部等待者</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void PulseAll()
        {
            if (waitCount == 0)
            {
                return;
            }
            wakePermits = waitCount;
            condition.notify_all();
        }

        /// <summary>RAII 作用域（相当于 C# 的 lock (monitor) { ... }）</summary>
        class Scope
        {
        private:
            /// <summary>保存 <c>target</c> 的状态；类型与取值范围见声明。</summary>
            Monitor* target;

        public:
            /// <summary>提供 <c>Scope</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="monitor">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit Scope(Monitor& monitor)
                : target(&monitor)
            {
                target->Enter();
            }

            /// <summary>函数 <c>Scope</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const Scope&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            Scope(const Scope&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            Scope& operator=(const Scope&) = delete;

            /// <summary>提供 <c>~Scope</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~Scope()
            {
                target->Exit();
            }
        };

        /// <summary>提供 <c>EnterScope</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Scope EnterScope()
        {
            return Scope(*this);
        }
    };

    // ========================================================================
    //  ReaderWriterLockSlim —— 读 / 写 / 可升级读
    // ========================================================================
    /// <summary>类型 <c>LockRecursionPolicy</c>：职责与用法见下列公开成员。</summary>
    enum class LockRecursionPolicy : UInt8
    {
        /// <summary>枚举值 <c>NoRecursion</c>。</summary>
        NoRecursion = 0,
        /// <summary>枚举值 <c>SupportsRecursion</c>。</summary>
        SupportsRecursion = 1
    };

    /// <summary>类型 <c>ReaderWriterLockSlim</c>：职责与用法见下列公开成员。</summary>
    class ReaderWriterLockSlim
    {
    private:
        /// <summary>保存 <c>gate</c> 的状态；类型与取值范围见声明。</summary>
        std::mutex gate;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>policy</c> 的状态；类型与取值范围见声明。</summary>
        LockRecursionPolicy policy;

        Int32 readerCount = 0;          // 普通读者（不含可升级读）
        bool upgradeableHeld = false;   // 可升级读是否被占用
        /// <summary>保存 <c>writerHeld</c> 的状态；类型与取值范围见声明。</summary>
        bool writerHeld = false;

        /// <summary>保存 <c>writeRecursion</c> 的状态；类型与取值范围见声明。</summary>
        Int32 writeRecursion = 0;
        /// <summary>保存 <c>writerOwner</c> 的状态；类型与取值范围见声明。</summary>
        std::thread::id writerOwner;
        /// <summary>保存 <c>upgradeableOwner</c> 的状态；类型与取值范围见声明。</summary>
        std::thread::id upgradeableOwner;
        std::map<std::thread::id, Int32> readerDepths;   // 每个线程的读锁重入深度

        /// <summary>保存 <c>waitingReaders</c> 的状态；类型与取值范围见声明。</summary>
        Int32 waitingReaders = 0;
        /// <summary>保存 <c>waitingWriters</c> 的状态；类型与取值范围见声明。</summary>
        Int32 waitingWriters = 0;

    public:
        /// <summary>构造 <c>ReaderWriterLockSlim</c>：按参数初始化实例。</summary>
        /// <param name="recursionPolicy">输入参数 <c>recursionPolicy</c>。</param>
        explicit ReaderWriterLockSlim(
            LockRecursionPolicy recursionPolicy = LockRecursionPolicy::NoRecursion)
            : policy(recursionPolicy)
        {}

        /// <summary>构造 <c>ReaderWriterLockSlim</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ReaderWriterLockSlim&amp;</c>。</param>
        ReaderWriterLockSlim(const ReaderWriterLockSlim&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ReaderWriterLockSlim& operator=(const ReaderWriterLockSlim&) = delete;

        /// <summary>提供 <c>RecursionPolicy</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] LockRecursionPolicy RecursionPolicy() const noexcept
        {
            return policy;
        }

        /// <summary>判断 <c>IsReadLockHeld</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsReadLockHeld() const
        {
            std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(gate));
            const auto self = std::this_thread::get_id();
            const auto found = readerDepths.find(self);
            return found != readerDepths.end() && found->second > 0;
        }

        /// <summary>判断 <c>IsWriteLockHeld</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsWriteLockHeld() const
        {
            std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(gate));
            return writeRecursion > 0 && writerOwner == std::this_thread::get_id();
        }

        /// <summary>判断 <c>IsUpgradeableReadLockHeld</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsUpgradeableReadLockHeld() const
        {
            std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(gate));
            return upgradeableHeld && upgradeableOwner == std::this_thread::get_id();
        }

        /// <summary>提供 <c>CurrentReadCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 CurrentReadCount() const
        {
            std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(gate));
            return readerCount + (upgradeableHeld ? 1 : 0);
        }

        /// <summary>提供 <c>WaitingReadCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 WaitingReadCount() const
        {
            std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(gate));
            return waitingReaders;
        }

        /// <summary>提供 <c>WaitingWriteCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 WaitingWriteCount() const
        {
            std::lock_guard<std::mutex> lock(const_cast<std::mutex&>(gate));
            return waitingWriters;
        }

        // ---- 读锁 ----------------------------------------------------------

        /// <summary>提供 <c>EnterReadLock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnterReadLock()
        {
            if (!EnterReadLockCore(WaitHandle::Infinite))
            {
                Runtime::ThrowHelper::Throw<Runtime::TimeoutException>(String("Failed to acquire the read lock."));
            }
        }

        /// <summary>尝试完成 <c>TryEnterReadLock</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryEnterReadLock(Int32 millisecondsTimeout)
        {
            Implementation::ValidateTimeout(millisecondsTimeout);
            return EnterReadLockCore(millisecondsTimeout);
        }

        /// <summary>提供 <c>ExitReadLock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ExitReadLock()
        {
            std::lock_guard<std::mutex> lock(gate);
            const auto self = std::this_thread::get_id();
            const auto found = readerDepths.find(self);
            if (found == readerDepths.end() || found->second <= 0)
            {
                Runtime::ThrowHelper::Throw<SynchronizationLockException>(
                    String("ExitReadLock without a matching EnterReadLock."));
            }
            if (--found->second == 0)
            {
                readerDepths.erase(found);
            }
            --readerCount;
            condition.notify_all();
        }

        // ---- 写锁 ----------------------------------------------------------

        /// <summary>提供 <c>EnterWriteLock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnterWriteLock()
        {
            if (!EnterWriteLockCore(WaitHandle::Infinite))
            {
                Runtime::ThrowHelper::Throw<Runtime::TimeoutException>(String("Failed to acquire the write lock."));
            }
        }

        /// <summary>尝试完成 <c>TryEnterWriteLock</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryEnterWriteLock(Int32 millisecondsTimeout)
        {
            Implementation::ValidateTimeout(millisecondsTimeout);
            return EnterWriteLockCore(millisecondsTimeout);
        }

        /// <summary>提供 <c>ExitWriteLock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ExitWriteLock()
        {
            std::lock_guard<std::mutex> lock(gate);
            if (writeRecursion <= 0 || writerOwner != std::this_thread::get_id())
            {
                Runtime::ThrowHelper::Throw<SynchronizationLockException>(
                    String("ExitWriteLock without a matching EnterWriteLock."));
            }
            if (--writeRecursion == 0)
            {
                writerHeld = false;
                writerOwner = std::thread::id();
                condition.notify_all();
            }
        }

        // ---- 可升级读锁 ----------------------------------------------------

        /// <summary>提供 <c>EnterUpgradeableReadLock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void EnterUpgradeableReadLock()
        {
            if (!EnterUpgradeableCore(WaitHandle::Infinite))
            {
                Runtime::ThrowHelper::Throw<Runtime::TimeoutException>(
                    String("Failed to acquire the upgradeable read lock."));
            }
        }

        /// <summary>尝试完成 <c>TryEnterUpgradeableReadLock</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryEnterUpgradeableReadLock(Int32 millisecondsTimeout)
        {
            Implementation::ValidateTimeout(millisecondsTimeout);
            return EnterUpgradeableCore(millisecondsTimeout);
        }

        /// <summary>提供 <c>ExitUpgradeableReadLock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void ExitUpgradeableReadLock()
        {
            std::lock_guard<std::mutex> lock(gate);
            if (!upgradeableHeld || upgradeableOwner != std::this_thread::get_id())
            {
                Runtime::ThrowHelper::Throw<SynchronizationLockException>(
                    String("ExitUpgradeableReadLock without a matching enter."));
            }
            upgradeableHeld = false;
            upgradeableOwner = std::thread::id();
            condition.notify_all();
        }

    private:
        /// <summary>提供 <c>EnterReadLockCore</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool EnterReadLockCore(Int32 millisecondsTimeout)
        {
            const auto self = std::this_thread::get_id();
            std::unique_lock<std::mutex> lock(gate);

            // 重入判定
            const auto existing = readerDepths.find(self);
            if (existing != readerDepths.end() && existing->second > 0)
            {
                if (policy == LockRecursionPolicy::NoRecursion)
                {
                    Runtime::ThrowHelper::Throw<LockRecursionException>(
                        String("Recursive read lock acquisition is not allowed."));
                }
                ++existing->second;
                ++readerCount;
                return true;
            }

            const auto ready = [this]() { return !writerHeld && waitingWriters == 0; };
            if (millisecondsTimeout == 0)
            {
                if (!ready())
                {
                    return false;
                }
            }
            else
            {
                ++waitingReaders;
                bool acquired = true;
                if (millisecondsTimeout == WaitHandle::Infinite)
                {
                    condition.wait(lock, ready);
                }
                else
                {
                    acquired = condition.wait_until(lock, Implementation::WaitDeadline(
                                                              millisecondsTimeout), ready);
                }
                --waitingReaders;
                if (!acquired)
                {
                    return false;
                }
            }
            ++readerCount;
            ++readerDepths[self];
            return true;
        }

        /// <summary>提供 <c>EnterWriteLockCore</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool EnterWriteLockCore(Int32 millisecondsTimeout)
        {
            const auto self = std::this_thread::get_id();
            std::unique_lock<std::mutex> lock(gate);

            if (writeRecursion > 0 && writerOwner == self)
            {
                if (policy == LockRecursionPolicy::NoRecursion)
                {
                    Runtime::ThrowHelper::Throw<LockRecursionException>(
                        String("Recursive write lock acquisition is not allowed."));
                }
                ++writeRecursion;
                return true;
            }

            const auto ready = [this, &self]() {
                if (writerHeld)
                {
                    return false;
                }
                // 可升级读的持有者可以就地升级：除了它自己那一个“读者”外没有别的读者
                if (upgradeableHeld && upgradeableOwner == self)
                {
                    return readerCount == 0;
                }
                return readerCount == 0 && !upgradeableHeld;
            };

            if (millisecondsTimeout == 0)
            {
                if (!ready())
                {
                    return false;
                }
            }
            else
            {
                ++waitingWriters;
                bool acquired = true;
                if (millisecondsTimeout == WaitHandle::Infinite)
                {
                    condition.wait(lock, ready);
                }
                else
                {
                    acquired = condition.wait_until(lock, Implementation::WaitDeadline(
                                                              millisecondsTimeout), ready);
                }
                --waitingWriters;
                if (!acquired)
                {
                    return false;
                }
            }
            writerHeld = true;
            writerOwner = self;
            ++writeRecursion;
            return true;
        }

        /// <summary>提供 <c>EnterUpgradeableCore</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool EnterUpgradeableCore(Int32 millisecondsTimeout)
        {
            const auto self = std::this_thread::get_id();
            std::unique_lock<std::mutex> lock(gate);

            if (upgradeableHeld && upgradeableOwner == self)
            {
                Runtime::ThrowHelper::Throw<LockRecursionException>(
                    String("The upgradeable read lock is already held by this thread."));
            }

            const auto ready = [this]() { return !writerHeld && !upgradeableHeld; };
            if (millisecondsTimeout == 0)
            {
                if (!ready())
                {
                    return false;
                }
            }
            else
            {
                bool acquired = true;
                if (millisecondsTimeout == WaitHandle::Infinite)
                {
                    condition.wait(lock, ready);
                }
                else
                {
                    acquired = condition.wait_until(lock, Implementation::WaitDeadline(
                                                              millisecondsTimeout), ready);
                }
                if (!acquired)
                {
                    return false;
                }
            }
            upgradeableHeld = true;
            upgradeableOwner = self;
            return true;
        }
    };
}  // namespace ASL::Threading
