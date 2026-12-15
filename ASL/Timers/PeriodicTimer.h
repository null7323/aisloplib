#pragma once

// ============================================================================
//  ASL/Timers/PeriodicTimer.h
//  异步周期计时器（对应 System.Threading.PeriodicTimer）
//
//  用法
//  --------------------------------------------------------------------------
//      Timers::PeriodicTimer timer(Time::TimeSpan::FromMilliseconds(100));
//      while (await timer.WaitForNextTickAsync())   // C++ 里是同步等待 Task
//      {
//          DoWork();
//      }
//
//  为什么不用"每周期回调"而是"拉取"
//  --------------------------------------------------------------------------
//  * 拉取模型天然背压：上一次工作没做完时不会堆积周期事件，
//    下一个 tick 从"工作完成"之后才开始计时（与 .NET 的语义一致）；
//  * 返回值是 Task<bool>：false 表示计时器已释放，循环可以优雅退出。
//
//  实现
//  --------------------------------------------------------------------------
//  一个后台线程按周期唤醒，把所有等待中的 Task 以 true 完成；
//  Dispose 时唤醒线程并用 false 完成剩余等待者。
// ============================================================================

#include "../Collections/List.h"
#include "../Core/Types.h"
#include "../Threading/CancellationToken.h"
#include "../Threading/Task.h"
#include "../Time/TimeSpan.h"
#include "TimerQueue.h"

#include <condition_variable>
#include <cstring>
#include <mutex>
#include <thread>

namespace ASL::Timers
{
    /// <summary>类型 <c>PeriodicTimer</c>：职责与用法见下列公开成员。</summary>
    class PeriodicTimer final
    {
    private:
        /// <summary>保存 <c>syncRoot</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex syncRoot;
        /// <summary>保存 <c>tickCondition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable tickCondition;
        /// <summary>保存 <c>period</c> 的状态；类型与取值范围见声明。</summary>
        Time::TimeSpan period;
        /// <summary>保存 <c>waiters</c> 的状态；类型与取值范围见声明。</summary>
        Collections::List<Threading::Task<bool>> waiters;
        /// <summary>保存 <c>ticker</c> 的状态；类型与取值范围见声明。</summary>
        std::thread ticker;
        /// <summary>保存 <c>disposed</c> 的状态；类型与取值范围见声明。</summary>
        bool disposed;
        /// <summary>保存 <c>stopRequested</c> 的状态；类型与取值范围见声明。</summary>
        bool stopRequested;

        /// <summary>生成一个"已取消"的任务错误</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static Threading::TaskError CanceledError()
        {
            Threading::TaskError error;
            error.failed = true;
            const char* text = "The operation was canceled";
            SizeType index = 0;
            while (text[index] != '\0' && index + 1 < sizeof(error.message))
            {
                error.message[index] = text[index];
                ++index;
            }
            error.message[index] = '\0';
            return error;
        }

        /// <summary>提供 <c>Run</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Run()
        {
            std::unique_lock<std::mutex> lock(syncRoot);
            TimerQueue::Clock::time_point nextTick = TimerQueue::Clock::now() + TimerQueue::ToClockDuration(period);

            while (!stopRequested)
            {
                if (waiters.IsEmpty())
                {
                    // 没有等待者时不必空转：等到有人来等再开始计时
                    tickCondition.wait(lock, [this]() { return stopRequested || !waiters.IsEmpty(); });
                    if (stopRequested)
                    {
                        break;
                    }
                    nextTick = TimerQueue::Clock::now() + TimerQueue::ToClockDuration(period);
                }

                if (tickCondition.wait_until(lock, nextTick, [this]() { return stopRequested; }))
                {
                    break;
                }

                Collections::List<Threading::Task<bool>> ready;
                ready.Swap(waiters);
                lock.unlock();
                for (const Threading::Task<bool>& task : ready)
                {
                    task.Complete(true);
                }
                lock.lock();

                nextTick += TimerQueue::ToClockDuration(period);
                TimerQueue::Clock::time_point now = TimerQueue::Clock::now();
                if (nextTick < now)
                {
                    // 调度延迟超过一个周期时不要补发一连串 tick
                    nextTick = now + TimerQueue::ToClockDuration(period);
                }
            }
        }

    public:
        /// <summary>提供 <c>PeriodicTimer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="tickPeriod">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit PeriodicTimer(Time::TimeSpan tickPeriod)
            : period(tickPeriod)
            , disposed(false)
            , stopRequested(false)
        {
            if (period.Ticks() <= 0)
            {
                period = Time::TimeSpan::FromMilliseconds(1);
            }
            ticker = std::thread([this]() { Run(); });
        }

        /// <summary>提供 <c>~PeriodicTimer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~PeriodicTimer()
        {
            Dispose();
        }

        /// <summary>构造 <c>PeriodicTimer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const PeriodicTimer&amp;</c>。</param>
        PeriodicTimer(const PeriodicTimer&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        PeriodicTimer& operator=(const PeriodicTimer&) = delete;

        /// <summary>提供 <c>Period</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Time::TimeSpan Period() const noexcept
        {
            return period;
        }

        /// <summary>等待下一个 tick；返回 false 表示计时器已释放</summary>
        [[nodiscard]] Threading::Task<bool> WaitForNextTickAsync(
            Threading::CancellationToken token = Threading::CancellationToken())
        {
            Threading::Task<bool> pending = Threading::Task<bool>::CreatePending();

            if (token.IsCancellationRequested())
            {
                pending.Fail(CanceledError());
                return pending;
            }

            {
                std::lock_guard<std::mutex> lock(syncRoot);
                if (disposed)
                {
                    pending.Complete(false);
                    return pending;
                }
                waiters.PushBack(pending);
            }
            tickCondition.notify_all();
            return pending;
        }

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose()
        {
            {
                std::lock_guard<std::mutex> lock(syncRoot);
                if (disposed)
                {
                    return;
                }
                disposed = true;
                stopRequested = true;
            }
            tickCondition.notify_all();
            if (ticker.joinable())
            {
                ticker.join();
            }

            Collections::List<Threading::Task<bool>> remaining;
            {
                std::lock_guard<std::mutex> lock(syncRoot);
                remaining.Swap(waiters);
            }
            for (const Threading::Task<bool>& task : remaining)
            {
                task.Complete(false);
            }
        }

        /// <summary>判断 <c>IsDisposed</c> 描述的条件是否成立。</summary>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        [[nodiscard]] bool IsDisposed() const noexcept
        {
            return disposed;
        }
    };
}  // namespace ASL::Timers
