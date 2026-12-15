#pragma once

// ============================================================================
//  ASL/Timers/TimerQueue.h
//  定时器调度器（所有 Timer 共用的单一后台线程）
//
//  设计要点
//  --------------------------------------------------------------------------
//  1. 一个进程只需要一个调度线程：所有 Timer 的到期时间放进同一棵红黑树
//     （std::multimap），线程每次只睡到"最近的一个到期点"，复杂度 O(log n)，
//     不会因为定时器数量增加而线性变慢。
//  2. 回调在锁外执行：定时任务里可以安全地再创建 / 修改定时器，
//     不会自死锁（这一点比"在锁内回调"的实现稳健得多）。
//  3. 周期性定时器在回调前就重新入队：即使回调耗时超过周期，也不会把
//     后续 tick 全部挤在一起，最差退化为"回调结束后立刻再来一次"。
//  4. 回调里抛出的异常被吞掉并丢弃该定时器——调度线程是所有定时器共享的，
//     让一个任务的异常杀死整条线程是不可接受的。
//  5. 取消必须等待「已经取出、正在锁外执行」的那一个回调结束。否则
//     Cancel 返回后对象析构，回调仍在访问对象成员（栈上定时器尤其容易
//     中招，ASAN 会报 stack-use-after-scope）。调度线程自己取消自己时
//     不能等，否则自死锁。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Time/TimeSpan.h"

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <functional>
#include <map>
#include <mutex>
#include <thread>

namespace ASL::Timers
{
    /// <summary>类型 <c>TimerQueue</c>：职责与用法见下列公开成员。</summary>
    class TimerQueue
    {
    public:
        /// <summary>别名 <c>Callback</c>：等价于声明中的目标类型。</summary>
        using Callback = Delegate<void()>;
        /// <summary>别名 <c>Clock</c>：等价于声明中的目标类型。</summary>
        using Clock = std::chrono::steady_clock;

        /// <summary>表示"永不触发"的时长（与 .NET Timeout.InfiniteTimeSpan 一致）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Time::TimeSpan InfiniteTimeSpan() noexcept
        {
            return Time::TimeSpan::FromMilliseconds(-1);
        }

    private:
        /// <summary>类型 <c>Entry</c>：职责与用法见下列公开成员。</summary>
        struct Entry
        {
            /// <summary>保存 <c>id</c> 的状态；类型与取值范围见声明。</summary>
            UInt64 id;
            /// <summary>保存 <c>due</c> 的状态；类型与取值范围见声明。</summary>
            Clock::time_point due;
            /// <summary>保存 <c>period</c> 的状态；类型与取值范围见声明。</summary>
            Clock::duration period;
            /// <summary>保存 <c>callback</c> 的状态；类型与取值范围见声明。</summary>
            Callback callback;
            /// <summary>保存 <c>cancelled</c> 的状态；类型与取值范围见声明。</summary>
            bool cancelled;
        };

        /// <summary>保存 <c>mutex</c> 的状态；类型与取值范围见声明。</summary>
        mutable std::mutex mutex;
        /// <summary>保存 <c>condition</c> 的状态；类型与取值范围见声明。</summary>
        std::condition_variable condition;
        std::map<UInt64, Entry> entries;                  // id → 定时器
        std::multimap<Clock::time_point, UInt64> schedule; // 到期时间 → id
        /// <summary>保存 <c>worker</c> 的状态；类型与取值范围见声明。</summary>
        std::thread worker;
        /// <summary>保存 <c>nextId</c> 的状态；类型与取值范围见声明。</summary>
        UInt64 nextId;
        /// <summary>保存 <c>shutdown</c> 的状态；类型与取值范围见声明。</summary>
        bool shutdown;
        /// <summary>正在锁外执行的回调 id（0 表示没有）；调度线程只有一个，故用标量即可</summary>
        UInt64 activeId;

        /// <summary>提供 <c>TimerQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        TimerQueue()
            : nextId(1)
            , shutdown(false)
            , activeId(0)
        {
            worker = std::thread([this]() { Run(); });
        }

        /// <summary>提供 <c>~TimerQueue</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~TimerQueue()
        {
            Shutdown();
        }

        // --------------------------------------------------------------------
        //  调度线程：睡到最近到期点，执行回调，周期性的重新入队
        // --------------------------------------------------------------------
        /// <summary>提供 <c>Run</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Run()
        {
            std::unique_lock<std::mutex> lock(mutex);
            while (!shutdown)
            {
                if (schedule.empty())
                {
                    condition.wait(lock);
                    continue;
                }

                Clock::time_point now = Clock::now();
                auto earliest = schedule.begin();
                if (now < earliest->first)
                {
                    // 睡到最近到期点；期间若有更早的任务插入，会 notify 唤醒重算
                    condition.wait_until(lock, earliest->first);
                    continue;
                }

                UInt64 id = earliest->second;
                Clock::time_point due = earliest->first;
                schedule.erase(earliest);

                auto entryIt = entries.find(id);
                if (entryIt == entries.end())
                {
                    continue;
                }
                Entry entry = entryIt->second;
                if (entry.cancelled || entry.due != due)
                {
                    // 已被取消，或者 Change 之后旧的时间点被弹出（陈旧记录）
                    continue;
                }

                if (entry.period > Clock::duration::zero())
                {
                    entry.due = now + entry.period;
                    entries[id] = entry;
                    schedule.emplace(entry.due, id);
                }
                else
                {
                    entries.erase(id);
                }

                // 标记在途回调：Cancel(id) 会等它结束后才返回，
                // 保证调用方销毁定时器对象时没有回调还在访问它的成员。
                activeId = id;
                lock.unlock();
                if (entry.callback)
                {
                    try
                    {
                        entry.callback();
                    }
                    catch (...)
                    {
                        // 定时任务异常不能影响其它定时器
                    }
                }
                lock.lock();
                activeId = 0;
                condition.notify_all();
            }
        }

    public:
        /// <summary>构造 <c>TimerQueue</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const TimerQueue&amp;</c>。</param>
        TimerQueue(const TimerQueue&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        TimerQueue& operator=(const TimerQueue&) = delete;

        /// <summary>进程级单例：首次使用时创建调度线程</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        static TimerQueue& Shared()
        {
            static TimerQueue queue;
            return queue;
        }

        /// <summary>排程一个定时器；dueTime 为负表示不触发，period 为 0 表示只触发一次</summary>
        /// <param name="dueTime">其类型与用途由方法签名决定。</param>
        /// <param name="period">其类型与用途由方法签名决定。</param>
        /// <param name="callback">回调函数。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        UInt64 Schedule(Time::TimeSpan dueTime, Time::TimeSpan period, Callback callback)
        {
            std::lock_guard<std::mutex> lock(mutex);
            UInt64 id = nextId++;

            Entry entry;
            entry.id = id;
            entry.callback = std::move(callback);
            entry.cancelled = false;
            entry.due = Clock::now() + ToClockDuration(dueTime);
            entry.period = ToClockDuration(period);

            if (dueTime.Ticks() < 0)
            {
                // 负数 = 永不触发，只登记以便之后 Change 生效
                entry.cancelled = true;
                entries.emplace(id, std::move(entry));
                return id;
            }

            entries.emplace(id, entry);
            schedule.emplace(entry.due, id);
            condition.notify_all();
            return id;
        }

        /// <summary>修改到期时间与周期</summary>
        /// <param name="id">外部标识符，用于在堆或表中稳定定位元素。</param>
        /// <param name="dueTime">其类型与用途由方法签名决定。</param>
        /// <param name="period">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Change(UInt64 id, Time::TimeSpan dueTime, Time::TimeSpan period)
        {
            std::lock_guard<std::mutex> lock(mutex);
            auto entryIt = entries.find(id);
            if (entryIt == entries.end())
            {
                return false;
            }
            Entry& entry = entryIt->second;
            entry.period = ToClockDuration(period);

            if (dueTime.Ticks() < 0)
            {
                entry.cancelled = true;
            }
            else
            {
                entry.cancelled = false;
                entry.due = Clock::now() + ToClockDuration(dueTime);
                schedule.emplace(entry.due, id);
            }
            condition.notify_all();
            return true;
        }

        /// <summary>提供 <c>Cancel</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="id">外部标识符，用于在堆或表中稳定定位元素。</param>
        /// <returns>条件成立时返回 <c>true</c>，否则返回 <c>false</c>。</returns>
        bool Cancel(UInt64 id)
        {
            std::unique_lock<std::mutex> lock(mutex);
            auto entryIt = entries.find(id);
            const bool existed = (entryIt != entries.end());
            if (existed)
            {
                // 先撤销后续排程，避免周期任务在等待期间又排上下一次 tick
                entryIt->second.cancelled = true;
            }
            // 该 id 的回调可能已经被调度线程取出、正在锁外执行。
            // 等它结束，调用方才能安全销毁定时器对象。回调里自己调用
            // Cancel 时（同一线程）不能等，否则永远等不到自己结束。
            if (activeId == id && worker.get_id() != std::this_thread::get_id())
            {
                condition.wait(lock, [this, id]() { return activeId != id; });
            }
            // wait 会释放锁，期间 entries 可能被调度线程改动，迭代器不可复用
            entryIt = entries.find(id);
            if (entryIt != entries.end())
            {
                entries.erase(entryIt);
            }
            condition.notify_all();
            return existed;
        }

        /// <summary>提供 <c>PendingCount</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType PendingCount() const
        {
            std::lock_guard<std::mutex> lock(mutex);
            SizeType count = 0;
            for (const auto& pair : entries)
            {
                if (!pair.second.cancelled)
                {
                    ++count;
                }
            }
            return count;
        }

        /// <summary>提供 <c>Shutdown</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Shutdown()
        {
            {
                std::lock_guard<std::mutex> lock(mutex);
                if (shutdown)
                {
                    return;
                }
                shutdown = true;
            }
            condition.notify_all();
            if (worker.joinable())
            {
                worker.join();
            }
        }

        /// <summary>TimeSpan（100ns tick）→ steady_clock 时长</summary>
        /// <param name="span">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static Clock::duration ToClockDuration(Time::TimeSpan span) noexcept
        {
            if (span.Ticks() <= 0)
            {
                return Clock::duration::zero();
            }
            return std::chrono::duration_cast<Clock::duration>(std::chrono::nanoseconds(span.Ticks() * 100));
        }
    };
}  // namespace ASL::Timers
