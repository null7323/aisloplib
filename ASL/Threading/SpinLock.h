#pragma once

// ============================================================================
//  ASL/Threading/SpinLock.h
//  自旋等待与自旋锁（对应 System.Threading.SpinWait / SpinLock）
//
//  为什么单独一个头文件
//  --------------------------------------------------------------------------
//  SpinWait 与 SpinLock 是彼此的上下游：SpinLock 用 SpinWait 做退避，
//  而 SpinLock::Enter 又是 SpinWait 最常见的调用者。放在一起可以避免
//  Synchronization.h / Interlocked.h 互相包含。
//
//  SpinWait 的退避阶梯（与 .NET 完全一致）
//  --------------------------------------------------------------------------
//    次数 < 10                   ：执行 4·2^n 条 PAUSE，纯用户态、延迟最低
//    次数 >= 10（8 核以上）      ：Thread::YieldThread() 让出时间片；
//                                  每 40 次让出插入一次 sleep(1ms)，
//                                  避免长期把 CPU 烧在无望的重试上
//    单核机器                    ：阈值为 1，直接跳过 PAUSE 阶段
//
//  SpinLock 的语义（与 .NET 一致）
//  --------------------------------------------------------------------------
//  * 默认开启持有者跟踪：重复进入抛 LockRecursionException，
//    未持有就 Exit、或别的线程 Exit 抛 SynchronizationLockException；
//  * Enter 走“先 CAS 一次，失败才进入退避循环”的快路径，
//    无竞争时只有一条 lock cmpxchg，不进任何循环；
//  * Exit 默认带 release 屏障（内存序不能省，否则临界区里的写入
//    可能被重排到解锁之后）；
//  * 因为 C++ 没有 ref 参数的习惯，Enter/TryEnter 同时提供
//    `bool& lockTaken` 与 RAII 的 EnterScope() 两种用法。
// ============================================================================

#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Time/TimeSpan.h"
#include "Thread.h"

#include <atomic>
#include <chrono>
#include <thread>

#if defined(_MSC_VER)
    #include <intrin.h>
#endif

#if defined(Yield)
    // <windows.h> / 某些 SDK 把 Yield 定义成宏，会破坏 SpinWait::Yield 的声明
    #undef Yield
#endif

namespace ASL::Threading
{
    // ========================================================================
    //  异常类型（.NET 里都定义在 System.Threading 下）
    // ========================================================================
    /// <summary>类型 <c>SynchronizationLockException</c>：职责与用法见下列公开成员。</summary>
    class SynchronizationLockException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>SynchronizationLockException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SynchronizationLockException() noexcept
            : Runtime::SystemException(String("Object synchronization method was called from an "
                                              "unsynchronized block of code."))
        {}

        /// <summary>提供 <c>SynchronizationLockException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SynchronizationLockException(String text) noexcept
            : Runtime::SystemException(std::move(text))
        {}
    };

    /// <summary>类型 <c>LockRecursionException</c>：职责与用法见下列公开成员。</summary>
    class LockRecursionException : public Runtime::SystemException
    {
    public:
        /// <summary>提供 <c>LockRecursionException</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        LockRecursionException() noexcept
            : Runtime::SystemException(String("Recursive acquisition of a lock caused a deadlock."))
        {}

        /// <summary>提供 <c>LockRecursionException</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="text">输入文本（UTF-8 编码）。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit LockRecursionException(String text) noexcept
            : Runtime::SystemException(std::move(text))
        {}
    };

    namespace Implementation
    {
        /// <summary>CPU 忙等提示：超线程上能让出执行资源，比空转快</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void CpuPause() noexcept
        {
#if defined(_MSC_VER)
    #if defined(_M_ARM64) || defined(_M_ARM)
            __yield();
    #elif defined(_M_X64) || defined(_M_IX86)
            _mm_pause();
    #else
            std::atomic_signal_fence(std::memory_order_seq_cst);
    #endif
#elif defined(__x86_64__) || defined(__i386__)
            __builtin_ia32_pause();
#elif defined(__aarch64__) || defined(__arm__)
            asm volatile("yield" ::: "memory");
#else
            std::atomic_signal_fence(std::memory_order_seq_cst);
#endif
        }

        /// <summary>连打 iterations 条暂停指令（对应 .NET 的 Thread.SpinWait(iterations)）</summary>
        /// <param name="iterations">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline void SpinPauseFor(Int32 iterations) noexcept
        {
            for (Int32 i = 0; i < iterations; ++i)
            {
                CpuPause();
            }
        }

        /// <summary>
        /// 稳定的“每线程唯一”令牌（非 0），用作自旋锁的持有者标识。
        /// 不用 OS 线程 id：跨平台取法不统一，而 std::thread::id 的哈希
        /// 只保证“相等则相同”，不保证不碰撞。
        /// </summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline Int32 CurrentThreadToken() noexcept
        {
            static std::atomic<Int32> counter{0};
            thread_local const Int32 token = counter.fetch_add(1, std::memory_order_relaxed) + 1;
            return token;
        }

        /// <summary>何时该从“空转”切换到“让出时间片”</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        inline Int32 SpinYieldThreshold() noexcept
        {
            static const Int32 threshold = (Thread::HardwareConcurrency() <= 1) ? 1 : 10;
            return threshold;
        }

        /// <summary>保存 <c>SpinSleepEvery</c> 的状态；类型与取值范围见声明。</summary>
        inline constexpr Int32 SpinSleepEvery = 20;
    }  // namespace Implementation

    // ========================================================================
    //  SpinWait —— 分级退避的自旋等待
    // ========================================================================
    /// <summary>类型 <c>SpinWait</c>：职责与用法见下列公开成员。</summary>
    class SpinWait
    {
    private:
        /// <summary>保存 <c>spinCount</c> 的状态；类型与取值范围见声明。</summary>
        Int32 spinCount;

    public:
        /// <summary>提供 <c>SpinWait</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        SpinWait() noexcept
            : spinCount(0)
        {}

        /// <summary>已经 SpinOnce 过的次数（到 Int32Max 后不再增长，与 .NET 相同）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int32 Count() const noexcept
        {
            return spinCount;
        }

        /// <summary>下一次 SpinOnce 是否会真正让出 CPU（而不是只打 PAUSE）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool NextSpinWillYield() const noexcept
        {
            return spinCount >= Implementation::SpinYieldThreshold();
        }

        /// <summary>清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Reset() noexcept
        {
            spinCount = 0;
        }

        /// <summary>退避一次。调用方在一个 while 循环里反复调用它。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SpinOnce() noexcept
        {
            if (NextSpinWillYield())
            {
                const Int32 threshold = Implementation::SpinYieldThreshold();
                const Int32 yieldsSoFar = (spinCount >= threshold) ? spinCount - threshold : spinCount;
                if ((yieldsSoFar % Implementation::SpinSleepEvery) ==
                    (Implementation::SpinSleepEvery - 1))
                {
                    Thread::SleepMilliseconds(1);
                }
                else
                {
                    Thread::YieldThread();
                }
            }
            else
            {
                Implementation::SpinPauseFor(4 << spinCount);   // 4, 8, 16, … 2048
            }

            if (spinCount < static_cast<Int32>(0x7FFFFFFF))
            {
                ++spinCount;
            }
        }

        template <typename TPredicate>
        /// <summary>一直等到条件成立（无超时）</summary>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void SpinUntil(TPredicate predicate)
        {
            SpinWait wait;
            while (!predicate())
            {
                wait.SpinOnce();
            }
        }

        template <typename TPredicate>
        /// <summary>带毫秒超时：-1 无限等待，0 只试一次</summary>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool SpinUntil(TPredicate predicate, Int32 millisecondsTimeout)
        {
            if (millisecondsTimeout < -1)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(
                    String("millisecondsTimeout must be -1 or a non-negative value."));
            }
            if (millisecondsTimeout == -1)
            {
                SpinUntil(predicate);
                return true;
            }
            if (millisecondsTimeout == 0)
            {
                return predicate();
            }

            const auto deadline =
                std::chrono::steady_clock::now() + std::chrono::milliseconds(millisecondsTimeout);
            SpinWait wait;
            while (!predicate())
            {
                if (std::chrono::steady_clock::now() >= deadline)
                {
                    return predicate();
                }
                wait.SpinOnce();
            }
            return true;
        }

        template <typename TPredicate>
        /// <summary>带 TimeSpan 超时（-1ms 无限等待）</summary>
        /// <param name="predicate">判定条件；返回 true 的元素被选中。</param>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static bool SpinUntil(TPredicate predicate, const Time::TimeSpan& timeout)
        {
            const Int64 milliseconds = timeout.Ticks() / Time::TimeSpan::TicksPerMillisecond;
            if (milliseconds > 0x7FFFFFFF)
            {
                return SpinUntil(predicate, -1);
            }
            return SpinUntil(predicate, static_cast<Int32>(milliseconds));
        }

        /// <summary>让出当前时间片（对应 .NET SpinWait.Yield）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Yield() noexcept
        {
            Thread::YieldThread();
        }

        /// <summary>睡眠若干毫秒（对应 .NET SpinWait.Sleep）</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static void Sleep(Int32 millisecondsTimeout)
        {
            Thread::SleepMilliseconds(millisecondsTimeout);
        }
    };

    // ========================================================================
    //  SpinLock —— 极短临界区用的用户态锁
    // ========================================================================
    /// <summary>类型 <c>SpinLock</c>：职责与用法见下列公开成员。</summary>
    class SpinLock
    {
    private:
        std::atomic<Int32> owner;   // 0 = 空闲；否则是持有者令牌
        /// <summary>保存 <c>tracking</c> 的状态；类型与取值范围见声明。</summary>
        bool tracking;

    public:
        /// <summary>提供 <c>SpinLock</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="enableThreadOwnerTracking">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SpinLock(bool enableThreadOwnerTracking = true) noexcept
            : owner(0)
            , tracking(enableThreadOwnerTracking)
        {}

        /// <summary>构造 <c>SpinLock</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SpinLock&amp;</c>。</param>
        SpinLock(const SpinLock&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SpinLock& operator=(const SpinLock&) = delete;

        // ---- 查询 ----------------------------------------------------------

        /// <summary>判断 <c>IsHeld</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsHeld() const noexcept
        {
            return owner.load(std::memory_order_acquire) != 0;
        }

        /// <summary>判断 <c>IsThreadOwnerTrackingEnabled</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsThreadOwnerTrackingEnabled() const noexcept
        {
            return tracking;
        }

        /// <summary>判断 <c>IsHeldByCurrentThread</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsHeldByCurrentThread() const
        {
            if (!tracking)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Thread owner tracking is not enabled for this SpinLock."));
            }
            return owner.load(std::memory_order_acquire) == Implementation::CurrentThreadToken();
        }

        /// <summary>持有者令牌（0 表示空闲）。开启跟踪时才有意义。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] Int32 OwnerMarker() const
        {
            if (!tracking)
            {
                Runtime::ThrowHelper::Throw<Runtime::InvalidOperationException>(
                    String("Thread owner tracking is not enabled for this SpinLock."));
            }
            return owner.load(std::memory_order_acquire);
        }

        // ---- 加锁 ----------------------------------------------------------

        /// <summary>Enter：已被本线程持有时抛 LockRecursionException</summary>
        /// <param name="lockTaken">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void Enter(bool& lockTaken)
        {
            if (lockTaken)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("lockTaken must be false on entry."));
            }

            const Int32 token = tracking ? Implementation::CurrentThreadToken() : 1;
            Int32 observed = 0;
            if (owner.compare_exchange_strong(observed, token, std::memory_order_acquire,
                                              std::memory_order_relaxed))
            {
                lockTaken = true;   // 无竞争：一条 cmpxchg 就结束
                return;
            }

            if (tracking && observed == token)
            {
                Runtime::ThrowHelper::Throw<LockRecursionException>(
                    String("The SpinLock is already held by the current thread."));
            }

            SpinWait wait;
            for (;;)
            {
                while (owner.load(std::memory_order_relaxed) != 0)
                {
                    wait.SpinOnce();
                }
                observed = 0;
                if (owner.compare_exchange_weak(observed, token, std::memory_order_acquire,
                                                std::memory_order_relaxed))
                {
                    lockTaken = true;
                    return;
                }
                if (tracking && observed == token)
                {
                    Runtime::ThrowHelper::Throw<LockRecursionException>(
                        String("The SpinLock is already held by the current thread."));
                }
            }
        }

        /// <summary>只尝试一次（等价于 TryLock）</summary>
        /// <param name="lockTaken">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        void TryEnter(bool& lockTaken)
        {
            if (lockTaken)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("lockTaken must be false on entry."));
            }
            const Int32 token = tracking ? Implementation::CurrentThreadToken() : 1;
            Int32 observed = 0;
            if (owner.compare_exchange_strong(observed, token, std::memory_order_acquire,
                                              std::memory_order_relaxed))
            {
                lockTaken = true;
                return;
            }
            if (tracking && observed == token)
            {
                Runtime::ThrowHelper::Throw<LockRecursionException>(
                    String("The SpinLock is already held by the current thread."));
            }
        }

        /// <summary>带毫秒超时的 TryEnter（-1 表示一直等到拿到）</summary>
        /// <param name="millisecondsTimeout">其类型与用途由方法签名决定。</param>
        /// <param name="lockTaken">其类型与用途由方法签名决定。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        bool TryEnter(Int32 millisecondsTimeout, bool& lockTaken)
        {
            if (lockTaken)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentException>(String("lockTaken must be false on entry."));
            }
            if (millisecondsTimeout < -1)
            {
                Runtime::ThrowHelper::Throw<Runtime::ArgumentOutOfRangeException>(
                    String("millisecondsTimeout must be -1 or a non-negative value."));
            }
            if (millisecondsTimeout == 0)
            {
                TryEnter(lockTaken);
                return lockTaken;
            }

            const Int32 token = tracking ? Implementation::CurrentThreadToken() : 1;
            const auto deadline = (millisecondsTimeout < 0)
                                      ? (std::chrono::steady_clock::time_point::max)()
                                      : std::chrono::steady_clock::now() +
                                            std::chrono::milliseconds(millisecondsTimeout);

            SpinWait wait;
            for (;;)
            {
                Int32 observed = 0;
                if (owner.compare_exchange_weak(observed, token, std::memory_order_acquire,
                                                std::memory_order_relaxed))
                {
                    lockTaken = true;
                    return true;
                }
                if (tracking && observed == token)
                {
                    Runtime::ThrowHelper::Throw<LockRecursionException>(
                        String("The SpinLock is already held by the current thread."));
                }
                if (std::chrono::steady_clock::now() >= deadline)
                {
                    return false;
                }
                wait.SpinOnce();
            }
        }

        /// <summary>尝试完成 <c>TryEnter</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <param name="timeout">超时时长（毫秒）；超时后的返回口径见方法说明。</param>
        /// <param name="lockTaken">其类型与用途由方法签名决定。</param>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        bool TryEnter(const Time::TimeSpan& timeout, bool& lockTaken)
        {
            const Int64 milliseconds = timeout.Ticks() / Time::TimeSpan::TicksPerMillisecond;
            if (milliseconds > 0x7FFFFFFF)
            {
                return TryEnter(-1, lockTaken);
            }
            return TryEnter(static_cast<Int32>(milliseconds), lockTaken);
        }

        // ---- 解锁 ----------------------------------------------------------

        /// <summary>提供 <c>Exit</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Exit()
        {
            Exit(true);
        }

        /// <summary>提供 <c>Exit</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="useMemoryBarrier">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Exit(bool useMemoryBarrier)
        {
            if (tracking)
            {
                const Int32 current = owner.load(std::memory_order_relaxed);
                if (current == 0)
                {
                    Runtime::ThrowHelper::Throw<SynchronizationLockException>(
                        String("The SpinLock is not held by any thread."));
                }
                if (current != Implementation::CurrentThreadToken())
                {
                    Runtime::ThrowHelper::Throw<SynchronizationLockException>(
                        String("The SpinLock is held by a different thread."));
                }
            }
            owner.store(0, useMemoryBarrier ? std::memory_order_release
                                            : std::memory_order_relaxed);
        }

        // ---- 与 LockGuard / 泛型锁契约兼容 ---------------------------------

        /// <summary>提供 <c>Lock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Lock()
        {
            bool taken = false;
            Enter(taken);
        }

        /// <summary>提供 <c>Unlock</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Unlock() noexcept
        {
            owner.store(0, std::memory_order_release);
        }

        /// <summary>尝试完成 <c>TryLock</c> 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。</summary>
        /// <returns>成功时返回 <c>true</c> 并写入输出参数；失败返回 <c>false</c>，不抛异常。</returns>
        [[nodiscard]] bool TryLock() noexcept
        {
            Int32 observed = 0;
            const Int32 token = tracking ? Implementation::CurrentThreadToken() : 1;
            return owner.compare_exchange_strong(observed, token, std::memory_order_acquire,
                                                 std::memory_order_relaxed);
        }

        // ---- RAII ----------------------------------------------------------

        /// <summary>类型 <c>Scope</c>：职责与用法见下列公开成员。</summary>
        class Scope
        {
        private:
            /// <summary>保存 <c>gate</c> 的状态；类型与取值范围见声明。</summary>
            SpinLock* gate;
            /// <summary>保存 <c>held</c> 的状态；类型与取值范围见声明。</summary>
            bool held;

        public:
            /// <summary>提供 <c>Scope</c> 相关的功能；具体语义见实现。</summary>
            /// <param name="target">其类型与用途由方法签名决定。</param>
            /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
            explicit Scope(SpinLock& target)
                : gate(&target)
                , held(false)
            {
                gate->Enter(held);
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
                if (held)
                {
                    gate->Exit();
                }
            }
        };

        /// <summary>提供 <c>EnterScope</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Scope EnterScope()
        {
            return Scope(*this);
        }
    };
}  // namespace ASL::Threading
