#pragma once

// ============================================================================
//  ASL/Scripting/EventLoop.h
//  ScriptEventLoop —— 脚本事件循环（微任务队列 + 宏任务定时器）
//
//  覆盖范围
//  --------------------------------------------------------------------------
//  给宿主提供 JS 风格的事件循环原语：queueMicrotask / setTimeout /
//  setInterval / clearTimeout / clearInterval。宿主通过 Pump 推进；
//  回调经 ScriptEngine::Invoke 派发（可重入，VM 会保存/恢复外层栈）。
//  也可以只把本类当 C++ 侧调度器用（不装脚本原语）。
//
//  设计取舍
//  --------------------------------------------------------------------------
//  1. **不建线程**：推进完全由宿主 Pump/RunFor 驱动，与 GUI 消息循环、
//     网络事件源组合时由宿主决定节拍；定时到期待宿主推进时检查。
//  2. **可注入时钟**：默认 steady_clock，测试可注入虚拟时钟做到
//     「advance(35ms) 后精确断言派发次数」，测试零等待、完全确定。
//  3. **顺序语义对齐 JS**：一次 Pump 先清空微任务队列（含回调中新增的，
//     有上限防自哺死循环），再按到期时间升序派发到期的宏任务；
//     repeating 定时器按 due+interval 补排（追赶语义）。
//  4. **有界推进**：微任务每次 Pump 上限 1024、定时器上限 64，
//     防止脚本写 `setInterval(fn,0)` 或自哺 queueMicrotask 卡死宿主；
//     上限可通过 SetMaxWorkPerPump 调整（0 表示仅微任务上限生效）。
//  5. 回调失败不终止循环：记录 ErrorCount / LastError 后继续派发，
//     宿主可据此决定停止或忽略。
//
//  与其他模块的边界
//  --------------------------------------------------------------------------
//  * 依赖 ScriptEngine（Invoke 派发）与 ScriptValue；无平台分支；
//  * GraphicsBinding 的 GUI 事件是即时派发（不进本循环），需要延迟
//    派发时可包一层 setTimeout。
// ============================================================================

#include "ScriptEngine.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <functional>
#include <utility>
#include <vector>

namespace ASL::Scripting
{
    /// <summary>脚本事件循环：微任务（立即）与定时器（到期）两类任务源。</summary>
    class ScriptEventLoop final
    {
    private:
        /// <summary>宏任务（定时器）。</summary>
        struct TimerTask
        {
            /// <summary>定时器 id（SetTimeout/SetInterval 返回值）。</summary>
            UInt64 Id = 0;
            /// <summary>下次到期时刻（时钟秒）。</summary>
            Float64 DueTime = 0.0;
            /// <summary>repeating 的间隔秒（一次性为 0）。</summary>
            Float64 Interval = 0.0;
            /// <summary>是否周期定时器。</summary>
            bool Repeating = false;
            /// <summary>回调（脚本函数或原生可调用值）。</summary>
            ScriptValue Callback;
            /// <summary>派发时附加的实参。</summary>
            std::vector<ScriptValue> Arguments;
            /// <summary>已取消（派发时跳过并回收）。</summary>
            bool Cancelled = false;
        };

        /// <summary>微任务（队列序派发）。</summary>
        struct Microtask
        {
            /// <summary>字段 <c>Callback</c>：保存所属类型的状态。</summary>
            ScriptValue Callback;
            /// <summary>字段 <c>Arguments</c>：保存所属类型的状态。</summary>
            std::vector<ScriptValue> Arguments;
        };

    public:
        /// <summary>时钟函数：返回单调递增的秒数（测试可注入虚拟时钟）。</summary>
        using ClockFunction = std::function<Float64()>;

        /// <summary>构造事件循环并绑定引擎。</summary>
        /// <param name="engine">回调经此引擎派发。</param>
        explicit ScriptEventLoop(ScriptEngine& engine)
            : engine_(engine)
        {
        }

        /// <summary>构造 <c>ScriptEventLoop</c>：按参数初始化实例。</summary>
        /// <param name="arg1">输入参数 <c>const ScriptEventLoop&amp;</c>。</param>
        ScriptEventLoop(const ScriptEventLoop&) = delete;
        /// <summary>函数 <c>operator</c>：按参数完成对应操作。</summary>
        /// <param name="arg1">输入参数 <c>const ScriptEventLoop&amp;</c>。</param>
        /// <returns>操作结果。</returns>
        ScriptEventLoop& operator=(const ScriptEventLoop&) = delete;

        /// <summary>回调派发所用引擎（Promise 等宿主设施借此创建 Native 回调）。</summary>
        /// <returns>引擎引用。</returns>
        [[nodiscard]] ScriptEngine& Engine() noexcept
        {
            return engine_;
        }

        /// <summary>注入时钟（默认 steady_clock）。</summary>
        /// <param name="clock">时钟函数。</param>
        void SetClock(ClockFunction clock)
        {
            clock_ = std::move(clock);
        }

        /// <summary>当前时钟秒数。</summary>
        [[nodiscard]] Float64 NowSeconds() const { return clock_(); }

        /// <summary>设置每次 Pump 的工作上限。</summary>
        /// <param name="maxTimers">单次 Pump 派发的定时器上限（0 = 无上限）。</param>
        /// <param name="maxMicrotasks">单次 Pump 清空的微任务上限（0 = 无上限）。</param>
        void SetMaxWorkPerPump(SizeType maxTimers, SizeType maxMicrotasks)
        {
            maxTimersPerPump_ = maxTimers;
            maxMicrotasksPerPump_ = maxMicrotasks;
        }

        /// <summary>安排一次性回调（JS setTimeout 语义）。</summary>
        /// <param name="callback">可调用值。</param>
        /// <param name="delayMilliseconds">延迟毫秒（负数按 0 处理，对齐 JS）。</param>
        /// <param name="arguments">派发时传给回调的实参。</param>
        /// <returns>定时器 id（可传给 CancelTimer）。</returns>
        UInt64 SetTimeout(ScriptValue callback, Float64 delayMilliseconds,
                          std::vector<ScriptValue> arguments = std::vector<ScriptValue>())
        {
            return Schedule(std::move(callback), delayMilliseconds, false, std::move(arguments));
        }

        /// <summary>安排周期回调（JS setInterval 语义）。</summary>
        /// <param name="callback">可调用值。</param>
        /// <param name="intervalMilliseconds">间隔毫秒（必须为正）。</param>
        /// <param name="arguments">派发时传给回调的实参。</param>
        /// <returns>定时器 id。</returns>
        UInt64 SetInterval(ScriptValue callback, Float64 intervalMilliseconds,
                           std::vector<ScriptValue> arguments = std::vector<ScriptValue>())
        {
            if (!(intervalMilliseconds > 0.0) || !std::isfinite(intervalMilliseconds))
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Interval must be a positive finite number.", "intervalMilliseconds");
            }
            return Schedule(std::move(callback), intervalMilliseconds, true, std::move(arguments));
        }

        /// <summary>取消定时器（setTimeout/setInterval 通用）。</summary>
        /// <param name="timerId">SetTimeout/SetInterval 返回的 id。</param>
        /// <returns>是否取消了活跃定时器。</returns>
        bool CancelTimer(UInt64 timerId)
        {
            for (TimerTask& task : timers_)
            {
                if (task.Id == timerId && !task.Cancelled)
                {
                    task.Cancelled = true;
                    return true;
                }
            }
            return false;
        }

        /// <summary>入队微任务（JS queueMicrotask 语义：先于宏任务执行）。</summary>
        /// <param name="callback">可调用值。</param>
        /// <param name="arguments">派发实参。</param>
        void QueueMicrotask(ScriptValue callback, std::vector<ScriptValue> arguments = std::vector<ScriptValue>())
        {
            RequireCallable(callback, "callback");
            microtasks_.push_back(Microtask{ std::move(callback), std::move(arguments) });
        }

        /// <summary>推进一次：清空微任务，再派发所有到期定时器。</summary>
        /// <returns>本次派发的回调总数（含失败的）。</returns>
        /// <remarks>
        /// 顺序语义对齐 JS：微任务先于宏任务；到期定时器按到期时间升序派发。
        /// 回调中新增的微任务/定时器会在同一 Pump 内按上述规则继续处理
        /// （受上限约束）。Pump 不可重入（回调里不应再 Pump）。
        /// </remarks>
        SizeType Pump()
        {
            if (pumping_)
            {
                Runtime::ThrowHelpers::ThrowInvalidOperation(
                    "ScriptEventLoop::Pump must not be re-entered");
            }
            pumping_ = true;
            SizeType dispatched = 0;
            try
            {
                // 1) 微任务：清到空或上限（回调可能继续入队）
                SizeType microtaskBudget = maxMicrotasksPerPump_;
                while (!microtasks_.empty() &&
                       (maxMicrotasksPerPump_ == 0 || microtaskBudget > 0))
                {
                    Microtask task = std::move(microtasks_.front());
                    microtasks_.erase(microtasks_.begin());
                    if (maxMicrotasksPerPump_ != 0) { --microtaskBudget; }
                    ++dispatched;
                    Dispatch(task.Callback, task.Arguments);
                }
                // 2) 到期定时器：按到期时间升序派发（上限独立于微任务计数）
                const Float64 now = NowSeconds();
                std::vector<UInt64> dueIds;
                for (const TimerTask& task : timers_)
                {
                    if (!task.Cancelled && now >= task.DueTime - 1e-12)
                    {
                        dueIds.push_back(task.Id);
                    }
                }
                std::sort(dueIds.begin(), dueIds.end(),
                          [this](UInt64 left, UInt64 right)
                          { return DueTimeOf(left) < DueTimeOf(right); });
                SizeType timerBudget = maxTimersPerPump_;
                for (UInt64 id : dueIds)
                {
                    if (maxTimersPerPump_ != 0 && timerBudget == 0)
                    {
                        break;
                    }
                    if (maxTimersPerPump_ != 0) { --timerBudget; }
                    DispatchTimer(id, now);
                    ++dispatched;
                }
                Reclaim();
            }
            catch (...)
            {
                pumping_ = false;
                throw;
            }
            pumping_ = false;
            return dispatched;
        }

        /// <summary>持续推进直到没有到期工作或超时（宿主驱动的主循环节拍）。</summary>
        /// <param name="maxSeconds">最长推进的墙钟秒数（0 表示不限时）。</param>
        /// <returns>派发的回调总数。</returns>
        /// <remarks>定时器在未来到期时本方法不会忙等——没有到期工作即返回；
        /// 宿主应在返回后自行等待（如消息循环 GetMessage / 网络事件）。
        /// **注意**：maxSeconds=0 时若脚本持续自哺（微任务里再入队微任务），
        /// 本方法会一直推进到队列耗尽为止——自哺队列永不耗尽，调用会被
        /// 卡住；对不可信脚本请传入有限的 maxSeconds 或用 Pump 手动节拍。</remarks>
        SizeType RunFor(Float64 maxSeconds)
        {
            const auto started = std::chrono::steady_clock::now();
            SizeType dispatched = 0;
            while (true)
            {
                dispatched += Pump();
                if (!HasDueWork())
                {
                    break;
                }
                if (maxSeconds > 0.0)
                {
                    const auto elapsed = std::chrono::duration_cast<std::chrono::duration<Float64>>(
                        std::chrono::steady_clock::now() - started).count();
                    if (elapsed >= maxSeconds)
                    {
                        break;
                    }
                }
            }
            return dispatched;
        }

        /// <summary>是否有到期（或可立即执行）的工作。</summary>
        /// <returns>微任务非空或存在到期定时器。</returns>
        [[nodiscard]] bool HasDueWork() const
        {
            if (!microtasks_.empty()) { return true; }
            const Float64 now = NowSeconds();
            for (const TimerTask& task : timers_)
            {
                if (!task.Cancelled && now >= task.DueTime - 1e-12) { return true; }
            }
            return false;
        }

        /// <summary>是否有未取消的定时器（含未来到期）。</summary>
        [[nodiscard]] bool HasTimers() const
        {
            for (const TimerTask& task : timers_)
            {
                if (!task.Cancelled) { return true; }
            }
            return false;
        }

        /// <summary>活跃定时器数（含未来到期，不含已取消）。</summary>
        [[nodiscard]] SizeType PendingTimerCount() const
        {
            SizeType count = 0;
            for (const TimerTask& task : timers_)
            {
                if (!task.Cancelled) { ++count; }
            }
            return count;
        }

        /// <summary>待执行微任务数。</summary>
        [[nodiscard]] SizeType PendingMicrotaskCount() const noexcept
        {
            return static_cast<SizeType>(microtasks_.size());
        }

        /// <summary>累计失败的回调次数。</summary>
        [[nodiscard]] SizeType ErrorCount() const noexcept { return errorCount_; }

        /// <summary>最近一次回调失败的错误文本。</summary>
        [[nodiscard]] const String& LastError() const noexcept { return lastError_; }

        /// <summary>清空全部任务（不清错误统计）。</summary>
        void Clear()
        {
            timers_.clear();
            microtasks_.clear();
        }

        /// <summary>
        /// 安装脚本原语：setTimeout / setInterval / clearTimeout / clearInterval /
        /// queueMicrotask（绑定本循环实例）。
        /// </summary>
        void InstallNatives()
        {
            engine_.RegisterNative("setTimeout", &NativeSetTimeout, this);
            engine_.RegisterNative("setInterval", &NativeSetInterval, this);
            engine_.RegisterNative("clearTimeout", &NativeClearTimer, this);
            engine_.RegisterNative("clearInterval", &NativeClearTimer, this);
            engine_.RegisterNative("queueMicrotask", &NativeQueueMicrotask, this);
        }

    private:
        /// <summary>统一调度入口（校验回调与延迟）。</summary>
        UInt64 Schedule(ScriptValue callback, Float64 delayMilliseconds, bool repeating,
                        std::vector<ScriptValue> arguments)
        {
            RequireCallable(callback, "callback");
            if (!std::isfinite(delayMilliseconds))
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Delay must be a finite number.", "delayMilliseconds");
            }
            const Float64 delay = std::max(delayMilliseconds, 0.0) / 1000.0;
            TimerTask task;
            task.Id = nextTimerId_;
            ++nextTimerId_;
            task.DueTime = NowSeconds() + delay;
            task.Interval = repeating ? std::max(delayMilliseconds, 0.0) / 1000.0 : 0.0;
            task.Repeating = repeating;
            task.Callback = std::move(callback);
            task.Arguments = std::move(arguments);
            const UInt64 id = task.Id;
            timers_.push_back(std::move(task));
            return id;
        }

        /// <summary>按 id 找到期时间（排序用）。</summary>
        [[nodiscard]] Float64 DueTimeOf(UInt64 timerId) const
        {
            for (const TimerTask& task : timers_)
            {
                if (task.Id == timerId) { return task.DueTime; }
            }
            return 0.0;
        }

        /// <summary>派发并补排 repeating 定时器。</summary>
        void DispatchTimer(UInt64 timerId, Float64 now)
        {
            for (TimerTask& task : timers_)
            {
                if (task.Id != timerId || task.Cancelled) { continue; }
                if (task.Repeating)
                {
                    // 下次到期 = 本次到期 + 间隔；若宿主推进跨度超过一个间隔
                    //（时钟跳变 / 长卡顿），从当前时刻起重排，**不突发补发**
                    // 错过的周期（避免一次 Pump 里连环派发卡死宿主）。
                    task.DueTime = task.DueTime + task.Interval;
                    if (task.DueTime < now)
                    {
                        task.DueTime = now + task.Interval;
                    }
                }
                else
                {
                    task.Cancelled = true;   // 一次性：派发后失效
                }
                Dispatch(task.Callback, task.Arguments);
                return;
            }
        }

        /// <summary>经引擎派发一次回调；失败记录错误并继续。</summary>
        void Dispatch(const ScriptValue& callback, const std::vector<ScriptValue>& arguments)
        {
            ScriptModule empty;
            ScriptResult result;
            if (!engine_.Invoke(empty, callback, arguments, result))
            {
                ++errorCount_;
                lastError_ = result.Error;
            }
        }

        /// <summary>回收已取消/已派发的一次性定时器槽位。</summary>
        void Reclaim()
        {
            timers_.erase(std::remove_if(timers_.begin(), timers_.end(),
                                         [](const TimerTask& task) { return task.Cancelled; }),
                          timers_.end());
        }

        /// <summary>校验可调用值。</summary>
        static void RequireCallable(const ScriptValue& value, const char* parameterName)
        {
            if (!value.IsCallable())
            {
                Runtime::ThrowHelpers::ThrowArgument(
                    "Event loop tasks require a callable callback.", parameterName);
            }
        }

        // ---- 脚本原语（context = this）------------------------------------

        /// <summary>setTimeout(fn, delay, ...args) -> id。</summary>
        static ScriptValue NativeSetTimeout(ScriptRuntime& runtime,
                                            const ScriptValue* arguments, SizeType count,
                                            void* context)
        {
            (void)runtime;
            auto* loop = static_cast<ScriptEventLoop*>(context);
            if (loop == nullptr || count < 1)
            {
                Runtime::ThrowHelpers::ThrowArgument("setTimeout needs a callback.", "arguments");
            }
            const Float64 delay = count > 1 ? ScriptRuntime::ToNumber(arguments[1]) : 0.0;
            std::vector<ScriptValue> extra(arguments + (count > 2 ? 2 : count),
                                           arguments + count);
            const UInt64 id = loop->SetTimeout(arguments[0], delay, std::move(extra));
            return ScriptValue::Number(static_cast<Float64>(id));
        }

        /// <summary>setInterval(fn, interval, ...args) -> id。</summary>
        static ScriptValue NativeSetInterval(ScriptRuntime& runtime,
                                             const ScriptValue* arguments, SizeType count,
                                             void* context)
        {
            (void)runtime;
            auto* loop = static_cast<ScriptEventLoop*>(context);
            if (loop == nullptr || count < 1)
            {
                Runtime::ThrowHelpers::ThrowArgument("setInterval needs a callback.", "arguments");
            }
            const Float64 interval = count > 1 ? ScriptRuntime::ToNumber(arguments[1]) : 0.0;
            std::vector<ScriptValue> extra(arguments + (count > 2 ? 2 : count),
                                           arguments + count);
            const UInt64 id = loop->SetInterval(arguments[0], interval, std::move(extra));
            return ScriptValue::Number(static_cast<Float64>(id));
        }

        /// <summary>clearTimeout(id) / clearInterval(id)。</summary>
        static ScriptValue NativeClearTimer(ScriptRuntime& runtime,
                                            const ScriptValue* arguments, SizeType count,
                                            void* context)
        {
            (void)runtime;
            auto* loop = static_cast<ScriptEventLoop*>(context);
            if (loop == nullptr || count < 1)
            {
                return ScriptValue();
            }
            (void)loop->CancelTimer(
                static_cast<UInt64>(ScriptRuntime::ToNumber(arguments[0])));
            return ScriptValue();
        }

        /// <summary>queueMicrotask(fn, ...args)。</summary>
        static ScriptValue NativeQueueMicrotask(ScriptRuntime& runtime,
                                                const ScriptValue* arguments, SizeType count,
                                                void* context)
        {
            (void)runtime;
            auto* loop = static_cast<ScriptEventLoop*>(context);
            if (loop == nullptr || count < 1)
            {
                Runtime::ThrowHelpers::ThrowArgument("queueMicrotask needs a callback.", "arguments");
            }
            std::vector<ScriptValue> extra(arguments + (count > 1 ? 1 : count),
                                           arguments + count);
            loop->QueueMicrotask(arguments[0], std::move(extra));
            return ScriptValue();
        }

        /// <summary>回调派发目标引擎。</summary>
        ScriptEngine& engine_;
        /// <summary>定时器表。</summary>
        std::vector<TimerTask> timers_;
        /// <summary>微任务队列。</summary>
        std::vector<Microtask> microtasks_;
        /// <summary>下一个定时器 id。</summary>
        UInt64 nextTimerId_ = 1;
        /// <summary>时钟（可注入）。</summary>
        ClockFunction clock_ = []
        {
            return std::chrono::duration_cast<std::chrono::duration<Float64>>(
                std::chrono::steady_clock::now().time_since_epoch()).count();
        };
        /// <summary>单次 Pump 定时器派发上限（0 = 无上限）。</summary>
        SizeType maxTimersPerPump_ = 64;
        /// <summary>单次 Pump 微任务上限（0 = 无上限）。</summary>
        SizeType maxMicrotasksPerPump_ = 1024;
        /// <summary>累计失败次数。</summary>
        SizeType errorCount_ = 0;
        /// <summary>最近失败错误文本。</summary>
        String lastError_;
        /// <summary>重入守卫。</summary>
        bool pumping_ = false;
    };
}  // namespace ASL::Scripting
