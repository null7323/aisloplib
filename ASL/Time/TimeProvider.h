#pragma once

// ============================================================================
//  ASL/Time/TimeProvider.h
//  时间来源抽象（对应 .NET 8 的 System.TimeProvider）
//
//  为什么需要它
//  --------------------------------------------------------------------------
//  直接调 DateTime::UtcNow() 的代码没法测："缓存 30 秒后过期"这种逻辑只能靠
//  sleep 来验证，慢且不稳。把"现在几点""什么时候到点"抽成接口之后，测试里换成
//  FakeTimeProvider，一条 Advance(TimeSpan::FromSeconds(31)) 就能把时间推过去，
//  定时器回调立刻按顺序触发，结果是确定的。
//
//  与 .NET 的对应关系
//  --------------------------------------------------------------------------
//    System.TimeProvider.GetUtcNow()        → TimeProvider::GetUtcNow()
//    System.TimeProvider.GetTimestamp()     → TimeProvider::GetTimestamp()
//    System.TimeProvider.TimestampFrequency → TimeProvider::TimestampFrequency()
//    System.TimeProvider.CreateTimer(...)   → TimeProvider::CreateTimer(...)
//    Microsoft.Extensions.Time.Testing.FakeTimeProvider
//                                          → Time::FakeTimeProvider
//
//  单位约定
//  --------------------------------------------------------------------------
//  GetTimestamp() 返回的是**单调**计数（不受系统时间调整影响），单位与
//  TimeSpan 的 tick 一致（100 ns）；TimestampFrequency() 因此是 10^7。
//  这样 `TimeSpan::FromTicks(stop - start)` 直接可用，不需要换算。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../Memory/Pointer.h"
#include "../Timers/Timer.h"
#include "DateTime.h"
#include "TimeSpan.h"

#include <chrono>
#include <cstdint>
#include <functional>
#include <vector>

namespace ASL::Time
{
    // ========================================================================
    //  TimeProvider
    // ========================================================================
    /// <summary>类型 <c>TimeProvider</c>：职责与用法见下列公开成员。</summary>
    class TimeProvider
    {
    public:
        /// <summary>回调形式与 Timers::Timer 一致</summary>
        using TimerCallback = Delegate<void()>;

        /// <summary>提供 <c>~TimeProvider</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        virtual ~TimeProvider() = default;

        /// <summary>系统时间源（进程内单例）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] static TimeProvider& System() noexcept;

        /// <summary>当前 UTC 时间</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual DateTime GetUtcNow() const;

        /// <summary>单调计数（单位：tick，100 ns）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Int64 GetTimestamp() const;

        /// <summary>每秒多少个计数单位</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] virtual Int64 TimestampFrequency() const noexcept;

        /// <summary>从时间戳算经过的时长</summary>
        /// <param name="startingTimestamp">其类型与用途由方法签名决定。</param>
        /// <param name="endingTimestamp">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] TimeSpan GetElapsedTime(Int64 startingTimestamp, Int64 endingTimestamp) const noexcept
        {
            return TimeSpan::FromTicks(endingTimestamp - startingTimestamp);
        }

        /// <summary>建一个定时器；dueTime 为负表示"永不触发"，period 为负表示"只触发一次"</summary>
        [[nodiscard]] virtual Memory::UniquePointer<Timers::ITimer> CreateTimer(TimerCallback callback,
                                                                               TimeSpan dueTime,
                                                                               TimeSpan period);
    };

    // ========================================================================
    //  FakeTimeProvider —— 手动推进的假时钟
    // ========================================================================
    /// <summary>类型 <c>FakeTimeProvider</c>：职责与用法见下列公开成员。</summary>
    class FakeTimeProvider final : public TimeProvider
    {
    public:
        /// <summary>默认起点：2000-01-01T00:00:00Z（与 .NET 的 FakeTimeProvider 一致）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        FakeTimeProvider();

        /// <summary>提供 <c>FakeTimeProvider</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="startUtc">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        explicit FakeTimeProvider(DateTime startUtc);

        /// <summary>获取 <c>GetUtcNow</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] DateTime GetUtcNow() const override;

        /// <summary>获取 <c>GetTimestamp</c> 对应的值；只读，不改变对象状态。</summary>
        /// <returns>返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。</returns>
        [[nodiscard]] Int64 GetTimestamp() const override;

        /// <summary>提供 <c>TimestampFrequency</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] Int64 TimestampFrequency() const noexcept override;

        /// <summary>函数 <c>CreateTimer</c>：按参数完成对应操作。</summary>
        /// <param name="callback">输入参数 <c>callback</c>。</param>
        /// <param name="dueTime">输入参数 <c>dueTime</c>。</param>
        /// <param name="period">输入参数 <c>period</c>。</param>
        /// <returns>操作结果。</returns>
        [[nodiscard]] Memory::UniquePointer<Timers::ITimer> CreateTimer(TimerCallback callback,
                                                                       TimeSpan dueTime,
                                                                       TimeSpan period) override;

        /// <summary>直接改时间（不触发定时器）</summary>
        /// <param name="value">要写入、比较或匹配的值。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void SetUtcNow(DateTime value);

        /// <summary>推进时钟，并按到期顺序触发其间到点的定时器</summary>
        /// <param name="delta">增量；正负号表示方向。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Advance(TimeSpan delta);

        /// <summary>当前挂着的（未被销毁、未暂停的）定时器数量</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] SizeType ActiveTimerCount() const noexcept;

        /// <summary>内部使用：定时器登记 / 注销</summary>
        /// <param name="timer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void RegisterTimer(void* timer) noexcept;
        /// <summary>提供 <c>UnregisterTimer</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="timer">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void UnregisterTimer(void* timer) noexcept;

        /// <summary>类型 <c>TimerState</c>：职责与用法见下列公开成员。</summary>
        struct TimerState
        {
            /// <summary>字段 <c>dueAt</c>：保存所属类型的状态。</summary>
            Int64 dueAt = 0;      ///< 绝对 tick；负表示已暂停
            /// <summary>字段 <c>period</c>：保存所属类型的状态。</summary>
            Int64 period = -1;    ///< 周期 tick；负表示一次性
            /// <summary>保存 <c>active</c> 的状态；类型与取值范围见声明。</summary>
            bool active = false;
        };

        /// <summary>唤醒所有到期时间 &lt;= target 的定时器</summary>
        /// <param name="targetTicks">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void AdvanceTo(Int64 targetTicks);

    private:
        /// <summary>保存 <c>nowTicks</c> 的状态；类型与取值范围见声明。</summary>
        Int64 nowTicks;
        /// <summary>保存 <c>timers</c> 的状态；类型与取值范围见声明。</summary>
        std::vector<void*> timers;

        /// <summary>提供 <c>FireDueTimers</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="targetTicks">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void FireDueTimers(Int64 targetTicks);

        friend class FakeTimer;
    };

    // ========================================================================
    //  FakeTimer —— FakeTimeProvider 发出来的定时器
    // ========================================================================
    /// <summary>类型 <c>FakeTimer</c>：职责与用法见下列公开成员。</summary>
    class FakeTimer final : public Timers::ITimer
    {
    public:
        /// <summary>构造 <c>FakeTimer</c>：按参数初始化实例。</summary>
        /// <param name="owner">输入参数 <c>owner</c>。</param>
        /// <param name="callback">输入参数 <c>callback</c>。</param>
        /// <param name="dueTime">输入参数 <c>dueTime</c>。</param>
        /// <param name="period">输入参数 <c>period</c>。</param>
        FakeTimer(FakeTimeProvider* owner, TimeProvider::TimerCallback callback,
                  TimeSpan dueTime, TimeSpan period);
        /// <summary>提供 <c>~FakeTimer</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        ~FakeTimer() override;

        /// <summary>构造 <c>FakeTimer</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const FakeTimer&amp;</c>。</param>
        FakeTimer(const FakeTimer&) = delete;
        /// <summary>保存 <c>operator</c> 的状态；类型与取值范围见声明。</summary>
        FakeTimer& operator=(const FakeTimer&) = delete;

        /// <summary>提供 <c>Change</c> 相关的功能；具体语义见实现。</summary>
        /// <param name="dueTime">其类型与用途由方法签名决定。</param>
        /// <param name="period">其类型与用途由方法签名决定。</param>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        bool Change(TimeSpan dueTime, TimeSpan period) override;

        /// <summary>释放当前对象持有的资源；释放后对象不应再被使用。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Dispose() override;

        /// <summary>提供 <c>Id</c> 相关的功能；具体语义见实现。</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] UInt64 Id() const noexcept override
        {
            return static_cast<UInt64>(reinterpret_cast<std::uintptr_t>(this) & 0xFFFFFFFFu);
        }

        /// <summary>当前状态（测试里可以直接看）</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        [[nodiscard]] const FakeTimeProvider::TimerState& State() const noexcept
        {
            return state;
        }

        /// <summary>由 provider 调用：真正触发一次并重排</summary>
        /// <returns>返回操作结果或计算值；失败条件见方法说明。</returns>
        void Fire();

    private:
        /// <summary>保存 <c>provider</c> 的状态；类型与取值范围见声明。</summary>
        FakeTimeProvider* provider;
        /// <summary>保存 <c>callback</c> 的状态；类型与取值范围见声明。</summary>
        TimeProvider::TimerCallback callback;
        /// <summary>保存 <c>state</c> 的状态；类型与取值范围见声明。</summary>
        FakeTimeProvider::TimerState state;
        /// <summary>保存 <c>disposed</c> 的状态；类型与取值范围见声明。</summary>
        bool disposed = false;
    };

    // ========================================================================
    //  内联实现
    // ========================================================================
    /// <summary>函数 <c>System</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline TimeProvider& TimeProvider::System() noexcept
    {
        static TimeProvider instance;
        return instance;
    }

    /// <summary>函数 <c>GetUtcNow</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DateTime TimeProvider::GetUtcNow() const
    {
        return DateTime::UtcNow();
    }

    /// <summary>函数 <c>GetTimestamp</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Int64 TimeProvider::GetTimestamp() const
    {
        // 单调来源：steady_clock（底层是 QPC / CLOCK_MONOTONIC），换算到 100ns
        using namespace std::chrono;
        const auto elapsed = steady_clock::now().time_since_epoch();
        return static_cast<Int64>(duration_cast<nanoseconds>(elapsed).count() / 100);
    }

    /// <summary>函数 <c>TimestampFrequency</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Int64 TimeProvider::TimestampFrequency() const noexcept
    {
        return TimeSpan::TicksPerSecond;
    }

    /// <summary>函数 <c>CreateTimer</c>：按参数完成对应操作。</summary>
    /// <param name="callback">输入参数 <c>callback</c>。</param>
    /// <param name="dueTime">输入参数 <c>dueTime</c>。</param>
    /// <param name="period">输入参数 <c>period</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::UniquePointer<Timers::ITimer> TimeProvider::CreateTimer(TimerCallback callback,
                                                                          TimeSpan dueTime,
                                                                          TimeSpan period)
    {
        return Memory::MakeUnique<Timers::Timer>(std::move(callback), dueTime, period);
    }

    // ------------------------------------------------------------------------
    /// <summary>函数 <c>FakeTimeProvider</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline FakeTimeProvider::FakeTimeProvider()
        // 注意：本库的 DateTime 以 1970-01-01 为原点（Unix 纪元），不是 .NET 的 0001-01-01
        : FakeTimeProvider(DateTime::FromUnixTimeSeconds(946684800LL))   // 2000-01-01T00:00:00Z
    {}

    /// <summary>函数 <c>FakeTimeProvider</c>：按参数完成对应操作。</summary>
    /// <param name="startUtc">输入参数 <c>startUtc</c>。</param>
    /// <returns>操作结果。</returns>
    inline FakeTimeProvider::FakeTimeProvider(DateTime startUtc)
        : nowTicks(startUtc.Ticks())
    {}

    /// <summary>函数 <c>GetUtcNow</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline DateTime FakeTimeProvider::GetUtcNow() const
    {
        return DateTime::FromTicks(nowTicks, DateTimeKind::Utc);
    }

    /// <summary>函数 <c>GetTimestamp</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Int64 FakeTimeProvider::GetTimestamp() const
    {
        return nowTicks;
    }

    /// <summary>函数 <c>TimestampFrequency</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline Int64 FakeTimeProvider::TimestampFrequency() const noexcept
    {
        return TimeSpan::TicksPerSecond;
    }

    /// <summary>函数 <c>CreateTimer</c>：按参数完成对应操作。</summary>
    /// <param name="callback">输入参数 <c>callback</c>。</param>
    /// <param name="dueTime">输入参数 <c>dueTime</c>。</param>
    /// <param name="period">输入参数 <c>period</c>。</param>
    /// <returns>操作结果。</returns>
    inline Memory::UniquePointer<Timers::ITimer> FakeTimeProvider::CreateTimer(TimerCallback callback,
                                                                              TimeSpan dueTime,
                                                                              TimeSpan period)
    {
        return Memory::MakeUnique<FakeTimer>(this, std::move(callback), dueTime, period);
    }

    /// <summary>函数 <c>SetUtcNow</c>：按参数完成对应操作。</summary>
    /// <param name="value">输入参数 <c>value</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FakeTimeProvider::SetUtcNow(DateTime value)
    {
        nowTicks = value.Ticks();
    }

    /// <summary>函数 <c>Advance</c>：按参数完成对应操作。</summary>
    /// <param name="delta">输入参数 <c>delta</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FakeTimeProvider::Advance(TimeSpan delta)
    {
        const Int64 target = nowTicks + delta.Ticks();
        FireDueTimers(target);
        if (target > nowTicks)
        {
            nowTicks = target;
        }
    }

    /// <summary>函数 <c>AdvanceTo</c>：按参数完成对应操作。</summary>
    /// <param name="targetTicks">输入参数 <c>targetTicks</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FakeTimeProvider::AdvanceTo(Int64 targetTicks)
    {
        FireDueTimers(targetTicks);
        if (targetTicks > nowTicks)
        {
            nowTicks = targetTicks;
        }
    }

    /// <summary>函数 <c>ActiveTimerCount</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline SizeType FakeTimeProvider::ActiveTimerCount() const noexcept
    {
        SizeType count = 0;
        for (void* timer : timers)
        {
            if (static_cast<FakeTimer*>(timer)->State().active)
            {
                ++count;
            }
        }
        return count;
    }

    /// <summary>函数 <c>RegisterTimer</c>：按参数完成对应操作。</summary>
    /// <param name="timer">输入参数 <c>timer</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FakeTimeProvider::RegisterTimer(void* timer) noexcept
    {
        timers.push_back(timer);
    }

    /// <summary>函数 <c>UnregisterTimer</c>：按参数完成对应操作。</summary>
    /// <param name="timer">输入参数 <c>timer</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FakeTimeProvider::UnregisterTimer(void* timer) noexcept
    {
        for (SizeType i = 0; i < timers.size(); ++i)
        {
            if (timers[i] == timer)
            {
                timers.erase(timers.begin() + static_cast<std::ptrdiff_t>(i));
                return;
            }
        }
    }

    /// <summary>函数 <c>FireDueTimers</c>：按参数完成对应操作。</summary>
    /// <param name="targetTicks">输入参数 <c>targetTicks</c>。</param>
    /// <returns>操作结果。</returns>
    inline void FakeTimeProvider::FireDueTimers(Int64 targetTicks)
    {
        // 每次都重新挑"最早到点"的那一个，触发后它可能重排 / 被销毁 / 新增定时器，
        // 所以不能在遍历时缓存指针列表
        while (true)
        {
            FakeTimer* next = nullptr;
            for (void* timer : timers)
            {
                auto* candidate = static_cast<FakeTimer*>(timer);
                const TimerState& state = candidate->State();
                if (!state.active || state.dueAt < 0 || state.dueAt > targetTicks)
                {
                    continue;
                }
                if (next == nullptr || state.dueAt < next->State().dueAt)
                {
                    next = candidate;
                }
            }
            if (next == nullptr)
            {
                return;
            }

            // 先把时钟推到它的到期时刻，回调里读 GetUtcNow() 才是对的
            if (next->State().dueAt > nowTicks)
            {
                nowTicks = next->State().dueAt;
            }
            next->Fire();
        }
    }

    // ------------------------------------------------------------------------
    /// <summary>函数 <c>FakeTimer</c>：按参数完成对应操作。</summary>
    /// <param name="owner">输入参数 <c>owner</c>。</param>
    /// <param name="timerCallback">输入参数 <c>timerCallback</c>。</param>
    /// <param name="dueTime">输入参数 <c>dueTime</c>。</param>
    /// <param name="period">输入参数 <c>period</c>。</param>
    /// <returns>操作结果。</returns>
    inline FakeTimer::FakeTimer(FakeTimeProvider* owner, TimeProvider::TimerCallback timerCallback,
                                TimeSpan dueTime, TimeSpan period)
        : provider(owner)
        , callback(std::move(timerCallback))
    {
        state.dueAt = dueTime.Ticks() < 0 ? -1 : provider->GetTimestamp() + dueTime.Ticks();
        state.period = period.Ticks() > 0 ? period.Ticks() : -1;
        state.active = state.dueAt >= 0;
        provider->RegisterTimer(this);
    }

    /// <summary>函数 <c>~FakeTimer</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline FakeTimer::~FakeTimer()
    {
        if (provider != nullptr)
        {
            provider->UnregisterTimer(this);
        }
    }

    /// <summary>函数 <c>Change</c>：按参数完成对应操作。</summary>
    /// <param name="dueTime">输入参数 <c>dueTime</c>。</param>
    /// <param name="period">输入参数 <c>period</c>。</param>
    /// <returns>操作结果。</returns>
    inline bool FakeTimer::Change(TimeSpan dueTime, TimeSpan period)
    {
        if (disposed)
        {
            return false;
        }
        state.dueAt = dueTime.Ticks() < 0 ? -1 : provider->GetTimestamp() + dueTime.Ticks();
        state.period = period.Ticks() > 0 ? period.Ticks() : -1;
        state.active = state.dueAt >= 0;
        return true;
    }

    /// <summary>函数 <c>Dispose</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void FakeTimer::Dispose()
    {
        if (!disposed)
        {
            disposed = true;
            state.active = false;
            if (provider != nullptr)
            {
                provider->UnregisterTimer(this);
                provider = nullptr;
            }
        }
    }

    /// <summary>函数 <c>Fire</c>：按参数完成对应操作。</summary>
    /// <returns>操作结果。</returns>
    inline void FakeTimer::Fire()
    {
        if (disposed || !state.active)
        {
            return;
        }

        // 先排下一次，再回调：回调里可能 Dispose / Change，这里不覆盖它的决定
        const Int64 currentDue = state.dueAt;
        if (state.period > 0)
        {
            state.dueAt = currentDue + state.period;
            // 落后太多时跳到"当前时间之后"，避免一次 Advance 里连爆很多次
            while (state.dueAt <= provider->GetTimestamp())
            {
                state.dueAt += state.period;
            }
        }
        else
        {
            state.active = false;
            state.dueAt = -1;
        }

        if (callback)
        {
            callback();
        }
    }
}  // namespace ASL::Time
