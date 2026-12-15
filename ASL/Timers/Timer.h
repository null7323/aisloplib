#pragma once

// ============================================================================
//  ASL/Timers/Timer.h
//  基于回调的定时器（对应 System.Threading.Timer 与 System.Timers.Timer）
//
//  三个类型的定位
//  --------------------------------------------------------------------------
//    ITimer        —— 统一的门面（Change / Dispose / Id），便于泛型持有；
//    Timer         —— System.Threading.Timer 的等价物：构造即开始，回调在
//                     调度线程上执行，没有事件、没有 Interval 属性；
//    SystemTimer   —— System.Timers.Timer 的等价物：Enabled / Interval /
//                     AutoReset / Elapsed，适合"开关式"的周期任务。
//
//  注意
//  --------------------------------------------------------------------------
//  回调运行在 TimerQueue 的单一调度线程上，因此：
//    * 回调里不要做长时间阻塞的操作（会推迟其它定时器）；
//    * 需要长任务时请在回调里 post 到 ThreadPool / Parallel，而不是直接跑。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Runtime/Exceptions.h"
#include "../Time/DateTime.h"
#include "../Time/TimeSpan.h"
#include "TimerQueue.h"

#include <atomic>
#include <functional>
#include <mutex>
#include <utility>

namespace ASL::Timers
{
    // ========================================================================
    //  ITimer
    // ========================================================================
    /// <summary>类型 <c>ITimer</c>：职责与用法见下列公开成员。</summary>
    class ITimer
    {
    public:
        /// <summary>提供 <c>~ITimer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~ITimer() = default;

        /// <summary>修改到期时间与周期；dueTime 为负表示暂停</summary>
        /// <param name="dueTime">其类型与用途由方法签名决定。</param>
        /// <param name="period">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual bool Change(Time::TimeSpan dueTime, Time::TimeSpan period) = 0;

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual void Dispose() = 0;

        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual UInt64 Id() const noexcept = 0;
    };

    // ========================================================================
    //  Timer —— System.Threading.Timer
    // ========================================================================
    /// <summary>类型 <c>Timer</c>：职责与用法见下列公开成员。</summary>
    class Timer final : public ITimer
    {
    public:
        /// <summary>别名 <c>Callback</c>：等价于声明中的目标类型。</summary>
        using Callback = Delegate<void()>;

    private:
        /// <summary>保存 <c>syncRoot</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex syncRoot;
        /// <summary>保存 <c>timerId</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 timerId;
        /// <summary>保存 <c>disposed</c> 的状态；类型与取值范围见声明。</summary>
        bool disposed;

    public:
        /// <summary>永不触发的时长（对应 Timeout.InfiniteTimeSpan）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Time::TimeSpan InfiniteTimeSpan() noexcept
        {
            return TimerQueue::InfiniteTimeSpan();
        }

        /// <summary>提供 <c>Timer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Timer() noexcept
            : timerId(0)
            , disposed(false)
        {}

        /// <summary>提供 <c>Timer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="callback">回调函数。</param>
        /// <param name="dueTime">其类型与用途由方法签名决定。</param>
        /// <param name="period">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Timer(Callback callback, Time::TimeSpan dueTime, Time::TimeSpan period)
            : timerId(0)
            , disposed(false)
        {
            timerId = TimerQueue::Shared().Schedule(dueTime, period, std::move(callback));
        }

        /// <summary>提供 <c>~Timer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~Timer() override
        {
            Dispose();
        }

        /// <summary>构造 <c>Timer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const Timer&amp;</c>。</param>
        Timer(const Timer&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        Timer& operator=(const Timer&) = delete;

        /// <summary>提供 <c>Timer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="other">参与比较或合并的另一个对象。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        Timer(Timer&& other) noexcept
            : timerId(other.timerId)
            , disposed(other.disposed)
        {
            other.timerId = 0;
            other.disposed = true;
        }

        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="other">输入参数 <c>other</c>。</param>
        /// <returns>操作结果。</returns>
        Timer& operator=(Timer&& other) noexcept
        {
            if (this != &other)
            {
                Dispose();
                timerId = other.timerId;
                disposed = other.disposed;
                other.timerId = 0;
                other.disposed = true;
            }
            return *this;
        }

        /// <summary>提供 <c>Change</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="dueTime">其类型与用途由方法签名决定。</param>
        /// <param name="period">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Change(Time::TimeSpan dueTime, Time::TimeSpan period) override
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            if (disposed || timerId == 0)
            {
                return false;
            }
            return TimerQueue::Shared().Change(timerId, dueTime, period);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() override
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            if (disposed)
            {
                return;
            }
            if (timerId != 0)
            {
                (void)TimerQueue::Shared().Cancel(timerId);
                timerId = 0;
            }
            disposed = true;
        }

        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 Id() const noexcept override
        {
            return timerId;
        }

        /// <summary>判断 <c>IsDisposed</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDisposed() const noexcept
        {
            return disposed;
        }
    };

    // ========================================================================
    //  ElapsedEventArgs
    // ========================================================================
    /// <summary>类型 <c>ElapsedEventArgs</c>：职责与用法见下列公开成员。</summary>
    struct ElapsedEventArgs
    {
        /// <summary>保存 <c>SignalTime</c> 的状态；类型与取值范围见声明。</summary>
        Time::DateTime SignalTime;

        /// <summary>提供 <c>ElapsedEventArgs</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ElapsedEventArgs()
            : SignalTime(Time::DateTime::Now())
        {}
    };

    // ========================================================================
    //  SystemTimer —— System.Timers.Timer
    // ========================================================================
    /// <summary>类型 <c>SystemTimer</c>：职责与用法见下列公开成员。</summary>
    class SystemTimer final : public ITimer
    {
    public:
        /// <summary>别名 <c>ElapsedHandler</c>：等价于声明中的目标类型。</summary>
        using ElapsedHandler = Delegate<void(const ElapsedEventArgs&)>;

    private:
        /// <summary>保存 <c>syncRoot</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex syncRoot;
        /// <summary>保存 <c>timer</c> 的状态；类型与取值范围见声明。</summary>
        Timer timer;
        /// <summary>保存 <c>interval</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<double> interval;        // 毫秒
        /// <summary>保存 <c>autoReset</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> autoReset;
        /// <summary>保存 <c>enabled</c> 的状态；类型与取值范围见声明。</summary>
        std::atomic<bool> enabled;
        /// <summary>保存 <c>handler</c> 的状态；类型与取值范围见声明。</summary>
        ElapsedHandler handler;

        //  回调绝不能捕获 this
        //  ------------------------------------------------------------------
        //  TimerQueue 在锁外执行回调，Cancel 与回调之间必然存在竞态窗口。
        //  以前 lambda 捕获 this 再调用 RaiseElapsed()，对象析构之后调度线程
        //  仍可能去加锁 syncRoot —— ASAN 抓到的 stack-use-after-scope 就是它。
        //  现在回调只按值持有 handler 快照和一个指向 enabled 的原子指针；
        //  TimerQueue::Cancel 保证「在途回调结束后对象才被销毁」，所以这个
        //  指针在回调全程有效。回调也不再需要 syncRoot，于是 Stop / Restart
        //  持有 syncRoot 等待在途回调时不会死锁。
        /// <summary>提供 <c>Restart</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Restart()
        {
            // 调用方必须持有 syncRoot
            timer = Timer();
            const double currentInterval = interval.load(std::memory_order_relaxed);
            if (handler == nullptr || currentInterval <= 0.0)
            {
                return;
            }
            const bool reset = autoReset.load(std::memory_order_relaxed);
            Time::TimeSpan due = Time::TimeSpan::FromMilliseconds(static_cast<Int64>(currentInterval));
            Time::TimeSpan period = reset ? due : Time::TimeSpan::Zero();
            ElapsedHandler snapshot = handler;
            std::atomic<bool>* enabledFlag = &enabled;
            timer = Timer([snapshot, reset, enabledFlag]()
            {
                if (!reset)
                {
                    enabledFlag->store(false, std::memory_order_relaxed);
                }
                ElapsedEventArgs arguments;
                snapshot(arguments);
            }, due, period);
        }

    public:
        /// <summary>提供 <c>SystemTimer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="intervalMilliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit SystemTimer(double intervalMilliseconds = 100.0)
            : interval(intervalMilliseconds)
            , autoReset(true)
            , enabled(false)
        {}

        /// <summary>提供 <c>~SystemTimer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~SystemTimer() override
        {
            Dispose();
        }

        /// <summary>构造 <c>SystemTimer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const SystemTimer&amp;</c>。</param>
        SystemTimer(const SystemTimer&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        SystemTimer& operator=(const SystemTimer&) = delete;

        /// <summary>注册到期回调（对应 Elapsed 事件）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AddElapsedHandler(ElapsedHandler value)
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            handler = std::move(value);
        }

        /// <summary>提供 <c>Interval</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] double Interval() const noexcept
        {
            return interval.load(std::memory_order_relaxed);
        }

        /// <summary>设置 <c>SetInterval</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="milliseconds">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetInterval(double milliseconds)
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            interval.store(milliseconds, std::memory_order_relaxed);
            if (enabled.load(std::memory_order_relaxed))
            {
                Restart();
            }
        }

        /// <summary>提供 <c>AutoReset</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool AutoReset() const noexcept
        {
            return autoReset.load(std::memory_order_relaxed);
        }

        /// <summary>设置 <c>SetAutoReset</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetAutoReset(bool value)
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            autoReset.store(value, std::memory_order_relaxed);
            if (enabled.load(std::memory_order_relaxed))
            {
                Restart();
            }
        }

        /// <summary>提供 <c>Enabled</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] bool Enabled() const noexcept
        {
            return enabled.load(std::memory_order_relaxed);
        }

        /// <summary>设置 <c>SetEnabled</c> 对应的值；校验与副作用见实现。</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetEnabled(bool value)
        {
            if (value)
            {
                Start();
            }
            else
            {
                Stop();
            }
        }

        /// <summary>提供 <c>Start</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Start()
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            if (enabled.load(std::memory_order_relaxed) ||
                interval.load(std::memory_order_relaxed) <= 0.0)
            {
                return;
            }
            enabled.store(true, std::memory_order_relaxed);
            Restart();
        }

        /// <summary>提供 <c>Stop</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Stop()
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            enabled.store(false, std::memory_order_relaxed);
            timer.Dispose();
        }

        /// <summary>提供 <c>Change</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="dueTime">其类型与用途由方法签名决定。</param>
        /// <param name="period">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Change(Time::TimeSpan dueTime, Time::TimeSpan period) override
        {
            std::lock_guard<std::mutex> lock(syncRoot);
            return timer.Change(dueTime, period);
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() override
        {
            Stop();
        }

        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 Id() const noexcept override
        {
            return timer.Id();
        }
    };
}  // namespace ASL::Timers
