#pragma once

// ============================================================================
//  Extension/CircuitBreaker.h
//  CircuitBreaker —— 三态熔断器（Closed / Open / HalfOpen）
//
//  与 RetryPolicy 的分工
//  --------------------------------------------------------------------------
//    * RetryPolicy 处理"偶发失败，再试几次"；
//    * CircuitBreaker 处理"下游已经持续失败，别再打过去了"。
//      典型组合：先问 AllowRequest()，通过再让 RetryPolicy 执行。
//
//  状态机
//  --------------------------------------------------------------------------
//    Closed   —— 正常放行；连续失败达到 FailureThreshold 时打开熔断。
//    Open     —— 直接拒绝；经过 OpenDurationMs 后进入 HalfOpen 放一个探测。
//    HalfOpen —— 放行探测请求；连续成功 SuccessThreshold 次回 Closed，
//                任意一次失败立刻重新打开（并重置打开时间）。
//
//  时钟可注入（测试用假时钟，不需要真的等），内部状态由 mutex 保护，
//  多线程安全。Execute 接受返回 bool / void 的操作，抛异常记为失败。
// ============================================================================

#include "../../ASL/Core/Delegate.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <chrono>
#include <exception>
#include <functional>
#include <mutex>
#include <type_traits>
#include <utility>

namespace ASL::Utility
{
    /// <summary>熔断器状态。</summary>
    enum class CircuitState : UInt8
    {
        /// <summary>正常放行。</summary>
        Closed = 0,
        /// <summary>熔断打开，拒绝请求。</summary>
        Open = 1,
        /// <summary>半开，放行探测请求。</summary>
        HalfOpen = 2
    };

    /// <summary>把状态转成可读文本。</summary>
    /// <param name="state">状态。</param>
    /// <returns>状态名。</returns>
    [[nodiscard]] inline const char* ToString(CircuitState state) noexcept
    {
        switch (state)
        {
        case CircuitState::Closed:   return "Closed";
        case CircuitState::Open:     return "Open";
        case CircuitState::HalfOpen: return "HalfOpen";
        default:                     return "Unknown";
        }
    }

    /// <summary>熔断器参数。</summary>
    struct CircuitBreakerOptions
    {
        /// <summary>Closed 状态下连续失败多少次后打开熔断。</summary>
        UInt32 FailureThreshold = 5;
        /// <summary>HalfOpen 状态下连续成功多少次后恢复 Closed。</summary>
        UInt32 SuccessThreshold = 2;
        /// <summary>Open 状态持续多少毫秒后转 HalfOpen。</summary>
        UInt64 OpenDurationMs = 30000;
    };

    /// <summary>一次 Execute 的结果。</summary>
    struct CircuitResult
    {
        /// <summary>请求是否被放行（Open 时为 false，操作根本没执行）。</summary>
        bool Executed = false;
        /// <summary>操作是否成功。</summary>
        bool Succeeded = false;
        /// <summary>本次结束后的熔断器状态。</summary>
        CircuitState State = CircuitState::Closed;
        /// <summary>失败描述（被拒绝时是 "circuit is open"）。</summary>
        String Error;
    };

    /// <summary>三态熔断器。</summary>
    class CircuitBreaker final
    {
    private:
        /// <summary>参数。</summary>
        CircuitBreakerOptions options_;
        /// <summary>保护状态的互斥量。</summary>
        mutable std::mutex mutex_;
        /// <summary>当前状态。</summary>
        CircuitState state_ = CircuitState::Closed;
        /// <summary>连续失败计数。</summary>
        UInt32 failureCount_ = 0;
        /// <summary>HalfOpen 下的连续成功计数。</summary>
        UInt32 successCount_ = 0;
        /// <summary>进入 Open 的逻辑时刻（毫秒）。</summary>
        UInt64 openedAt_ = 0;
        /// <summary>注入的时钟。</summary>
        Delegate<UInt64()> clock_;

        /// <summary>默认时钟：steady_clock 毫秒数。</summary>
        /// <returns>毫秒。</returns>
        static UInt64 DefaultClock()
        {
            return static_cast<UInt64>(
                std::chrono::duration_cast<std::chrono::milliseconds>(
                    std::chrono::steady_clock::now().time_since_epoch()).count());
        }

        /// <summary>读取当前逻辑时刻。</summary>
        /// <returns>毫秒。</returns>
        [[nodiscard]] UInt64 Now() const
        {
            return clock_ ? clock_() : DefaultClock();
        }

        /// <summary>把状态切到 Open，并记录打开时刻。</summary>
        /// <param name="now">当前时刻。</param>
        void Trip(UInt64 now)
        {
            state_ = CircuitState::Open;
            openedAt_ = now;
            failureCount_ = 0;
            successCount_ = 0;
        }

    public:
        /// <summary>构造熔断器；非法阈值会被夹到至少 1。</summary>
        /// <param name="options">参数。</param>
        explicit CircuitBreaker(CircuitBreakerOptions options = CircuitBreakerOptions())
            : options_(options)
        {
            if (options_.FailureThreshold < 1) { options_.FailureThreshold = 1; }
            if (options_.SuccessThreshold < 1) { options_.SuccessThreshold = 1; }
        }

        /// <summary>注入逻辑时钟（返回毫秒）。</summary>
        /// <param name="clock">时钟回调；传空恢复默认。</param>
        void SetClock(Delegate<UInt64()> clock)
        {
            std::lock_guard<std::mutex> lock(mutex_);
            clock_ = std::move(clock);
        }

        /// <summary>查询当前状态（会顺带处理 Open → HalfOpen 的超时转换）。</summary>
        /// <returns>状态。</returns>
        [[nodiscard]] CircuitState State()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            const UInt64 now = Now();
            if (state_ == CircuitState::Open && now >= openedAt_ &&
                now - openedAt_ >= options_.OpenDurationMs)
            {
                state_ = CircuitState::HalfOpen;
                successCount_ = 0;
            }
            return state_;
        }

        /// <summary>判断是否放行一次请求。</summary>
        /// <returns>允许执行时 true。</returns>
        [[nodiscard]] bool AllowRequest()
        {
            return State() != CircuitState::Open;
        }

        /// <summary>记录一次成功。</summary>
        void RecordSuccess()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            if (state_ == CircuitState::HalfOpen)
            {
                ++successCount_;
                if (successCount_ >= options_.SuccessThreshold)
                {
                    state_ = CircuitState::Closed;
                    failureCount_ = 0;
                    successCount_ = 0;
                }
            }
            else if (state_ == CircuitState::Closed)
            {
                failureCount_ = 0;
            }
        }

        /// <summary>记录一次失败。</summary>
        void RecordFailure()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            const UInt64 now = Now();
            if (state_ == CircuitState::HalfOpen)
            {
                Trip(now);
                return;
            }
            ++failureCount_;
            if (failureCount_ >= options_.FailureThreshold)
            {
                Trip(now);
            }
        }

        template <typename Operation>
        /// <summary>执行操作：先判断是否放行，再按结果更新状态。</summary>
        /// <param name="operation">返回 bool 或 void 的可调用对象。</param>
        /// <returns>执行结果。</returns>
        [[nodiscard]] CircuitResult Execute(Operation&& operation)
        {
            CircuitResult result;
            if (!AllowRequest())
            {
                result.Error = String("circuit is open");
                std::lock_guard<std::mutex> lock(mutex_);
                result.State = state_;
                return result;
            }
            result.Executed = true;
            try
            {
                if constexpr (std::is_same_v<std::invoke_result_t<Operation&>, bool>)
                {
                    result.Succeeded = operation();
                    if (!result.Succeeded)
                    {
                        result.Error = String("operation returned false");
                    }
                }
                else
                {
                    operation();
                    result.Succeeded = true;
                }
            }
            catch (const std::exception& ex)
            {
                result.Error = String(ex.what());
            }
            catch (...)
            {
                result.Error = String("unknown exception");
            }
            if (result.Succeeded)
            {
                RecordSuccess();
            }
            else
            {
                RecordFailure();
            }
            result.State = State();
            return result;
        }

        /// <summary>强制回到 Closed 并清零计数。</summary>
        void Reset()
        {
            std::lock_guard<std::mutex> lock(mutex_);
            state_ = CircuitState::Closed;
            failureCount_ = 0;
            successCount_ = 0;
            openedAt_ = 0;
        }

        /// <summary>查询参数。</summary>
        /// <returns>参数副本。</returns>
        [[nodiscard]] CircuitBreakerOptions Options() const noexcept
        {
            return options_;
        }
    };
}
