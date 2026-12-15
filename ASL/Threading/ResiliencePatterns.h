#pragma once

// ============================================================================
//  ASL/Threading/ResiliencePatterns.h
//  弹性模式两件套：熔断器（三态）与防抖/节流
//
//  为什么单独补一块
//  --------------------------------------------------------------------------
//  调用外部依赖需要保护：熔断器在连续失败后快速失败，避免雪崩；防抖把
//  短时间内的多次触发合并为一次（搜索框输入），节流按固定间隔放行（滚动事件）。
//  本文件实现确定性状态机，可用 Python 对拍。
//
//  实现要点
//  * CircuitBreaker：Closed -> (失败达阈值) Open -> (尝试) HalfOpen ->
//    (成功) Closed / (失败) Open；
//  * Debounce：每次事件重置计时，静默 delay 后才触发；
//  * Throttle：固定间隔内只放行一次。
//
//  边界
//  --------------------------------------------------------------------------
//  阈值>=1；时间单位毫秒。
// ============================================================================

#include "../Core/Types.h"

namespace ASL::Threading
{
    /// <summary>熔断器状态。</summary>
    enum class CircuitState : Int32
    {
        /// <summary>闭合（正常）。</summary>
        Closed = 0,
        /// <summary>断开（快速失败）。</summary>
        Open = 1,
        /// <summary>半开（试探）。</summary>
        HalfOpen = 2
    };

    /// <summary>熔断器。</summary>
    class CircuitBreaker final
    {
    private:
        /// <summary>失败阈值。</summary>
        Int32 threshold_ = 1;
        /// <summary>当前状态。</summary>
        CircuitState state_ = CircuitState::Closed;
        /// <summary>连续失败数。</summary>
        Int32 failures_ = 0;

    public:
        /// <summary>构造熔断器。</summary>
        /// <param name="failureThreshold">失败阈值。</param>
        explicit CircuitBreaker(Int32 failureThreshold)
            : threshold_(failureThreshold < 1 ? 1 : failureThreshold)
        {
        }

        /// <summary>记录成功。</summary>
        /// <returns>更新后的状态。</returns>
        CircuitState OnSuccess()
        {
            // 只有 HalfOpen 的成功才代表"依赖已恢复"，回到 Closed。
            // Open 状态下正常不该有成功调用（请求被快速失败拦截），
            // 若外部强行调用则不改变状态——这与"断开即拒绝"的语义一致。
            if (state_ == CircuitState::HalfOpen)
            {
                state_ = CircuitState::Closed;
            }
            failures_ = 0;
            return state_;
        }

        /// <summary>记录失败。</summary>
        /// <returns>更新后的状态。</returns>
        CircuitState OnFailure()
        {
            if (state_ == CircuitState::Closed)
            {
                ++failures_;
                if (failures_ >= threshold_) { state_ = CircuitState::Open; }
            }
            else if (state_ == CircuitState::HalfOpen)
            {
                state_ = CircuitState::Open;
            }
            return state_;
        }

        /// <summary>尝试进入半开（仅在断开时有效）。</summary>
        /// <returns>更新后的状态。</returns>
        CircuitState TryHalfOpen()
        {
            if (state_ == CircuitState::Open) { state_ = CircuitState::HalfOpen; }
            return state_;
        }

        /// <summary>当前状态。</summary>
        [[nodiscard]] CircuitState State() const noexcept { return state_; }
        /// <summary>连续失败数。</summary>
        [[nodiscard]] Int32 Failures() const noexcept { return failures_; }
    };

    /// <summary>防抖器。</summary>
    class Debouncer final
    {
    private:
        /// <summary>静默延迟。</summary>
        Int64 delayMilliseconds_ = 1;
        /// <summary>最近一次事件时间。</summary>
        Int64 lastEvent_ = 0;
        /// <summary>是否有待触发事件。</summary>
        bool pending_ = false;

    public:
        /// <summary>构造防抖器。</summary>
        /// <param name="delayMilliseconds">静默延迟。</param>
        explicit Debouncer(Int64 delayMilliseconds)
            : delayMilliseconds_(delayMilliseconds < 1 ? 1 : delayMilliseconds)
        {
        }

        /// <summary>记录一次事件。</summary>
        /// <param name="nowMilliseconds">当前时间。</param>
        /// <returns>若此前有待触发事件且已静默够久，返回 true（表示上一次被"冲掉"并触发）。</returns>
        bool Event(Int64 nowMilliseconds)
        {
            const bool fired = pending_ && (nowMilliseconds - lastEvent_ >= delayMilliseconds_);
            lastEvent_ = nowMilliseconds;
            pending_ = true;
            return fired;
        }

        /// <summary>强制冲刷（返回是否有待触发事件）。</summary>
        /// <returns>有待触发返回 true，并清除。</returns>
        bool Flush()
        {
            const bool fired = pending_;
            pending_ = false;
            return fired;
        }

        /// <summary>是否有待触发事件。</summary>
        [[nodiscard]] bool Pending() const noexcept { return pending_; }
    };

    /// <summary>节流器。</summary>
    class Throttler final
    {
    private:
        /// <summary>最小间隔。</summary>
        Int64 intervalMilliseconds_ = 1;
        /// <summary>上次放行时间。</summary>
        Int64 lastRelease_ = 0;
        /// <summary>是否已放行过。</summary>
        bool released_ = false;

    public:
        /// <summary>构造节流器。</summary>
        /// <param name="intervalMilliseconds">最小间隔。</param>
        explicit Throttler(Int64 intervalMilliseconds)
            : intervalMilliseconds_(intervalMilliseconds < 1 ? 1 : intervalMilliseconds)
        {
        }

        /// <summary>尝试放行。</summary>
        /// <param name="nowMilliseconds">当前时间。</param>
        /// <returns>放行返回 true。</returns>
        bool TryAcquire(Int64 nowMilliseconds)
        {
            if (released_ && nowMilliseconds - lastRelease_ < intervalMilliseconds_)
            {
                return false;
            }
            released_ = true;
            lastRelease_ = nowMilliseconds;
            return true;
        }
    };
}  // namespace ASL::Threading
