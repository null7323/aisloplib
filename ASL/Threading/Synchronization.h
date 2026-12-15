#pragma once

// ============================================================================
//  ASL/Threading/Synchronization.h
//  同步原语：互斥量、条件变量、信号量、事件、读写锁
//
//  自旋锁与自旋等待在 SpinLock.h（SpinLock / SpinWait），这里只做转发包含。
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 所有类型都是"薄封装"：底层直接用 std 的对应设施（std::mutex、
//     std::condition_variable、std::counting_semaphore、std::shared_mutex），
//     保证与标准库的语义、性能、平台适配完全一致，
//     只在外层补上 .NET 风格的命名与超时语义。
//  2. 统一用 Lock / Unlock / TryLock 三件套命名，
//     因此 LockGuard 可以同时作用于 Mutex、RecursiveMutex、SpinLock、ReadWriteLock。
//  3. 超时接口一律用 Time::TimeSpan，内部换算成 chrono 的纳秒。
// ============================================================================

#include "../Core/Types.h"
#include "../Time/TimeSpan.h"
#include "SpinLock.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <shared_mutex>
#include <semaphore>

#if defined(_MSC_VER) && !defined(__clang__)
    #include <intrin.h>
#endif

namespace ASL::Threading
{
    namespace Implementation
    {
        /// <summary>TimeSpan -&gt; chrono 纳秒（1 tick = 100 ns）</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] inline std::chrono::nanoseconds ToChrono(const Time::TimeSpan& span) noexcept
        {
            return std::chrono::nanoseconds(span.Ticks() * 100);
        }

        /// <summary>CPU 忙等提示：转发到 SpinLock.h 里的统一实现，避免两份 intrinsics</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void PauseCpu() noexcept
        {
            CpuPause();
        }
    }  // namespace Implementation

    // ========================================================================
    //  Mutex
    // ========================================================================
    /// <summary>类型 <c>Mutex</c>：职责与用法见下列公开成员。</summary>
    class Mutex
    {
    private:
        /// <summary>保存 <c>native</c> 的状态；类型与取值范围见声明。</summary>
        std::mutex native;

    public:
        /// <summary>提供 <c>Mutex</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Mutex() = default;

        /// <summary>构造 <c>Mutex</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Mutex&amp;</c>。</param>
        Mutex(const Mutex&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Mutex& operator=(const Mutex&) = delete;

        /// <summary>提供 <c>Lock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Lock()
        {
            native.lock();
        }

        /// <summary>提供 <c>Unlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Unlock()
        {
            native.unlock();
        }

        /// <summary>尝试完成 <c>TryLock</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryLock()
        {
            return native.try_lock();
        }

        /// <summary>供 MutexLock / ConditionVariable 使用的底层互斥量</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] std::mutex& Native() noexcept
        {
            return native;
        }
    };

    // ========================================================================
    //  RecursiveMutex —— 同一线程可重复加锁
    // ========================================================================
    /// <summary>类型 <c>RecursiveMutex</c>：职责与用法见下列公开成员。</summary>
    class RecursiveMutex
    {
    private:
        /// <summary>保存 <c>native</c> 的状态；类型与取值范围见声明。</summary>
        std::recursive_mutex native;

    public:
        /// <summary>提供 <c>RecursiveMutex</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        RecursiveMutex() = default;

        /// <summary>构造 <c>RecursiveMutex</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const RecursiveMutex&amp;</c>。</param>
        RecursiveMutex(const RecursiveMutex&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        RecursiveMutex& operator=(const RecursiveMutex&) = delete;

        /// <summary>提供 <c>Lock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Lock()
        {
            native.lock();
        }

        /// <summary>提供 <c>Unlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Unlock()
        {
            native.unlock();
        }

        /// <summary>尝试完成 <c>TryLock</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryLock()
        {
            return native.try_lock();
        }
    };

    // ========================================================================
    //  LockGuard —— RAII 守卫（对任何提供 Lock / Unlock 的类型都适用）
    // ========================================================================
    template <typename Lockable>
    /// <summary>类型 <c>LockGuard</c>：职责与用法见下列公开成员。</summary>
    class LockGuard
    {
    private:
        /// <summary>保存 <c>lockable</c> 的状态；类型与取值范围见声明。</summary>
        Lockable& lockable;

    public:
        /// <summary>提供 <c>LockGuard</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit LockGuard(Lockable& target) noexcept
            : lockable(target)
        {
            lockable.Lock();
        }

        /// <summary>接管一个已加锁的锁（调用方保证已持有）</summary>
        /// <param name="target">其类型与用途由方法签名决定。</param>
        /// <param name="adopt_lock_t">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        LockGuard(Lockable& target, std::adopt_lock_t) noexcept
            : lockable(target)
        {}

        /// <summary>构造 <c>LockGuard</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const LockGuard&amp;</c>。</param>
        LockGuard(const LockGuard&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        LockGuard& operator=(const LockGuard&) = delete;

        /// <summary>提供 <c>~LockGuard</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~LockGuard()
        {
            lockable.Unlock();
        }
    };

    // ========================================================================
    //  MutexLock —— 可显式解锁 / 重新加锁的互斥量句柄
    //
    //  条件变量在等待期间必须释放互斥量，因此需要一个"能被解锁再锁上"的对象；
    //  LockGuard 做不到（它是纯 RAII），所以单独提供 MutexLock。
    // ========================================================================
    /// <summary>类型 <c>MutexLock</c>：职责与用法见下列公开成员。</summary>
    class MutexLock
    {
    private:
        /// <summary>保存 <c>native</c> 的状态；类型与取值范围见声明。</summary>
        std::unique_lock<std::mutex> native;

    public:
        /// <summary>提供 <c>MutexLock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="mutex">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit MutexLock(Mutex& mutex)
            : native(mutex.Native())
        {}

        /// <summary>提供 <c>MutexLock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="mutex">其类型与用途由方法签名决定。</param>
        /// <param name="adopt_lock_t">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        MutexLock(Mutex& mutex, std::adopt_lock_t)
            : native(mutex.Native(), std::adopt_lock)
        {}

        /// <summary>构造 <c>MutexLock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const MutexLock&amp;</c>。</param>
        MutexLock(const MutexLock&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        MutexLock& operator=(const MutexLock&) = delete;

        /// <summary>提供 <c>Lock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Lock()
        {
            native.lock();
        }

        /// <summary>提供 <c>Unlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Unlock()
        {
            native.unlock();
        }

        /// <summary>提供 <c>OwnsLock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool OwnsLock() const noexcept
        {
            return native.owns_lock();
        }

        /// <summary>提供 <c>Native</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] std::unique_lock<std::mutex>& Native() noexcept
        {
            return native;
        }
    };

    // ========================================================================
    //  ConditionVariable
    //
    //  与 std::condition_variable 一样，"等待"必须成对地释放 / 重新获取互斥量，
    //  因此这里不直接接受 Mutex&，而是接受一个 MutexLock（持有底层 unique_lock）。
    //
    //      Mutex mutex;
    //      ConditionVariable condition;
    //      MutexLock lock(mutex);
    //      condition.Wait(lock);              // 返回时锁仍然在手上
    // ========================================================================
    /// <summary>类型 <c>ConditionVariable</c>：职责与用法见下列公开成员。</summary>
    class ConditionVariable
    {
    private:
        /// <summary>保存 <c>native</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable native;

    public:
        /// <summary>提供 <c>ConditionVariable</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ConditionVariable() = default;

        /// <summary>构造 <c>ConditionVariable</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ConditionVariable&amp;</c>。</param>
        ConditionVariable(const ConditionVariable&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ConditionVariable& operator=(const ConditionVariable&) = delete;

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="lock">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait(MutexLock& lock)
        {
            native.wait(lock.Native());
        }

        /// <summary>限时等待；被唤醒返回 true，超时返回 false</summary>
        /// <param name="lock">其类型与用途由方法签名决定。</param>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(MutexLock& lock, const Time::TimeSpan& timeout)
        {
            std::cv_status status = native.wait_for(lock.Native(), Implementation::ToChrono(timeout));
            return status == std::cv_status::no_timeout;
        }

        template <typename Predicate>
        /// <summary>带谓词的等待：谓词为真才返回（内部处理虚假唤醒）</summary>
        /// <param name="lock">其类型与用途由方法签名决定。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait(MutexLock& lock, Predicate predicate)
        {
            native.wait(lock.Native(), predicate);
        }

        template <typename Predicate>
        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="lock">其类型与用途由方法签名决定。</param>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(MutexLock& lock, const Time::TimeSpan& timeout, Predicate predicate)
        {
            return native.wait_for(lock.Native(), Implementation::ToChrono(timeout), predicate);
        }

        /// <summary>提供 <c>NotifyOne</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void NotifyOne() noexcept
        {
            native.notify_one();
        }

        /// <summary>提供 <c>NotifyAll</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void NotifyAll() noexcept
        {
            native.notify_all();
        }
    };

    // ========================================================================
    //  Semaphore —— 计数信号量
    //
    //  直接用互斥量 + 条件变量实现，而不是 std::counting_semaphore：
    //  后者不支持"超时等待返回 bool"以外的查询，而且部分标准库实现
    //  在 MSVC 的旧模式下不可用；这里 20 行代码换来完全一致的语义。
    // ========================================================================
    /// <summary>类型 <c>Semaphore</c>：职责与用法见下列公开成员。</summary>
    class Semaphore
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>currentCount</c> 的状态；类型与取值范围见声明。</summary>
        Int64 currentCount;
        /// <summary>保存 <c>maximumCount</c> 的状态；类型与取值范围见声明。</summary>
        Int64 maximumCount;

    public:
        /// <summary>提供 <c>Semaphore</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialCount">其类型与用途由方法签名决定。</param>
        /// <param name="maximumCountValue">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit Semaphore(Int64 initialCount, Int64 maximumCountValue = 0x7FFFFFFFll)
            : currentCount(initialCount)
            , maximumCount(maximumCountValue)
        {}

        /// <summary>构造 <c>Semaphore</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Semaphore&amp;</c>。</param>
        Semaphore(const Semaphore&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Semaphore& operator=(const Semaphore&) = delete;

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait()
        {
            std::unique_lock<std::mutex> lock(mutex);
            condition.wait(lock, [this]() { return currentCount > 0; });
            --currentCount;
        }

        /// <summary>限时等待；成功返回 true</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(const Time::TimeSpan& timeout)
        {
            std::unique_lock<std::mutex> lock(mutex);
            bool acquired = condition.wait_for(lock, Implementation::ToChrono(timeout),
                                               [this]() { return currentCount > 0; });
            if (!acquired)
            {
                return false;
            }
            --currentCount;
            return true;
        }

        /// <summary>尝试完成 <c>TryWait</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryWait()
        {
            std::lock_guard<std::mutex> lock(mutex);
            if (currentCount <= 0)
            {
                return false;
            }
            --currentCount;
            return true;
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <param name="count">元素个数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Release(Int64 count = 1)
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                currentCount += count;
                if (currentCount > maximumCount)
                {
                    currentCount = maximumCount;
                }
            }
            for (Int64 i = 0; i < count; ++i)
            {
                condition.notify_one();
            }
        }

        /// <summary>提供 <c>CurrentCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 CurrentCount() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            return currentCount;
        }
    };

    // ========================================================================
    //  ManualResetEvent —— 置位后保持，直到手动 Reset
    // ========================================================================
    /// <summary>类型 <c>ManualResetEvent</c>：职责与用法见下列公开成员。</summary>
    class ManualResetEvent
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>signaled</c> 的状态；类型与取值范围见声明。</summary>
        bool signaled;

    public:
        /// <summary>提供 <c>ManualResetEvent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit ManualResetEvent(bool initialState = false)
            : signaled(initialState)
        {}

        /// <summary>构造 <c>ManualResetEvent</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ManualResetEvent&amp;</c>。</param>
        ManualResetEvent(const ManualResetEvent&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ManualResetEvent& operator=(const ManualResetEvent&) = delete;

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

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait()
        {
            std::unique_lock<std::mutex> lock(mutex);
            condition.wait(lock, [this]() { return signaled; });
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(const Time::TimeSpan& timeout)
        {
            std::unique_lock<std::mutex> lock(mutex);
            return condition.wait_for(lock, Implementation::ToChrono(timeout),
                                      [this]() { return signaled; });
        }
    };

    // ========================================================================
    //  AutoResetEvent —— 每次 Set 只放行一个等待者，随后自动复位
    // ========================================================================
    /// <summary>类型 <c>AutoResetEvent</c>：职责与用法见下列公开成员。</summary>
    class AutoResetEvent
    {
    private:
        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        /// <summary>保存 <c>signaled</c> 的状态；类型与取值范围见声明。</summary>
        bool signaled;

    public:
        /// <summary>提供 <c>AutoResetEvent</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="initialState">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit AutoResetEvent(bool initialState = false)
            : signaled(initialState)
        {}

        /// <summary>构造 <c>AutoResetEvent</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const AutoResetEvent&amp;</c>。</param>
        AutoResetEvent(const AutoResetEvent&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        AutoResetEvent& operator=(const AutoResetEvent&) = delete;

        /// <summary>设置 <c>Set</c> 对应的值；校验与副作用见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Set() noexcept
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                signaled = true;
            }
            condition.notify_one();
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Wait()
        {
            std::unique_lock<std::mutex> lock(mutex);
            condition.wait(lock, [this]() { return signaled; });
            signaled = false;
        }

        /// <summary>提供 <c>Wait</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Wait(const Time::TimeSpan& timeout)
        {
            std::unique_lock<std::mutex> lock(mutex);
            bool completed = condition.wait_for(lock, Implementation::ToChrono(timeout),
                                                [this]() { return signaled; });
            if (completed)
            {
                signaled = false;
            }
            return completed;
        }
    };

    // ========================================================================
    //  ReadWriteLock —— 多读单写
    // ========================================================================
    /// <summary>类型 <c>ReadWriteLock</c>：职责与用法见下列公开成员。</summary>
    class ReadWriteLock
    {
    private:
        /// <summary>保存 <c>native</c> 的状态；类型与取值范围见声明。</summary>
        std::shared_mutex native;

    public:
        /// <summary>执行 <c>ReadWriteLock</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ReadWriteLock() = default;

        /// <summary>构造 <c>ReadWriteLock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ReadWriteLock&amp;</c>。</param>
        ReadWriteLock(const ReadWriteLock&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        ReadWriteLock& operator=(const ReadWriteLock&) = delete;

        /// <summary>提供 <c>LockShared</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void LockShared()
        {
            native.lock_shared();
        }

        /// <summary>提供 <c>UnlockShared</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void UnlockShared()
        {
            native.unlock_shared();
        }

        /// <summary>尝试完成 <c>TryLockShared</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryLockShared()
        {
            return native.try_lock_shared();
        }

        /// <summary>提供 <c>Lock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Lock()
        {
            native.lock();
        }

        /// <summary>提供 <c>Unlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Unlock()
        {
            native.unlock();
        }

        /// <summary>尝试完成 <c>TryLock</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryLock()
        {
            return native.try_lock();
        }

        /// <summary>读守卫：构造时加共享锁，析构时释放</summary>
        class ReadGuard
        {
        private:
            /// <summary>保存 <c>owner</c> 的状态；类型与取值范围见声明。</summary>
            ReadWriteLock& owner;

        public:
            /// <summary>执行 <c>ReadGuard</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
            /// <param name="lock">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit ReadGuard(ReadWriteLock& lock) noexcept
                : owner(lock)
            {
                owner.LockShared();
            }

            /// <summary>函数 <c>ReadGuard</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const ReadGuard&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            ReadGuard(const ReadGuard&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            ReadGuard& operator=(const ReadGuard&) = delete;

            /// <summary>提供 <c>~ReadGuard</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~ReadGuard()
            {
                owner.UnlockShared();
            }
        };

        /// <summary>写守卫：构造时加独占锁，析构时释放</summary>
        class WriteGuard
        {
        private:
            /// <summary>保存 <c>owner</c> 的状态；类型与取值范围见声明。</summary>
            ReadWriteLock& owner;

        public:
            /// <summary>执行 <c>WriteGuard</c> 描述的读写或生命周期操作；失败条件见返回值说明。</summary>
            /// <param name="lock">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit WriteGuard(ReadWriteLock& lock) noexcept
                : owner(lock)
            {
                owner.Lock();
            }

            /// <summary>函数 <c>WriteGuard</c>：按参数完成对应操作。</summary>
            /// <param name="arg1">输入参数 <c>const WriteGuard&amp;</c>。</param>
            /// <returns>操作结果。</returns>
            WriteGuard(const WriteGuard&) = delete;
            /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
            WriteGuard& operator=(const WriteGuard&) = delete;

            /// <summary>提供 <c>~WriteGuard</c> 相关的功能；具体语义见实现。</summary>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            ~WriteGuard()
            {
                owner.Unlock();
            }
        };
    };
}  // namespace ASL::Threading
