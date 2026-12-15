#pragma once

// ============================================================================
//  Extension/RetryPolicy.h
//  RetryPolicy —— 指数退避重试策略
//
//  设计
//  --------------------------------------------------------------------------
//    * 操作返回 bool 表示成功，或返回 void 视为成功；抛异常视为一次失败。
//    * 退避：delay = min(InitialDelayMs * BackoffFactor^(attempt-1), MaxDelayMs)，
//      再乘 (1 ± JitterRatio) 的抖动，避免多客户端同步重试造成惊群。
//    * 睡眠与随机源都可注入，测试里用假时钟 / 固定随机数即可完全确定性，
//      不需要真的等几百毫秒。
//    * 不做隐式无限重试：MaxAttempts 至少 1，超过就带着最后一次错误返回。
// ============================================================================

#include "../../ASL/Core/Delegate.h"
#include "../../ASL/Core/Types.h"
#include "../../ASL/String.h"

#include <chrono>
#include <cmath>
#include <functional>
#include <random>
#include <thread>
#include <type_traits>
#include <utility>

namespace ASL::Utility
{
    /// <summary>重试策略参数。</summary>
    struct RetryOptions
    {
        /// <summary>最大尝试次数（含第一次），至少 1。</summary>
        UInt32 MaxAttempts = 3;
        /// <summary>第一次失败后的等待毫秒数。</summary>
        UInt64 InitialDelayMs = 100;
        /// <summary>每次退避的倍率，必须 >= 1。</summary>
        double BackoffFactor = 2.0;
        /// <summary>单次等待上限（毫秒）。</summary>
        UInt64 MaxDelayMs = 30000;
        /// <summary>抖动比例，范围 [0,1]；0 表示不抖动。</summary>
        double JitterRatio = 0.0;
    };

    /// <summary>一次 Execute 的结果。</summary>
    struct RetryOutcome
    {
        /// <summary>最终是否成功。</summary>
        bool Succeeded = false;
        /// <summary>实际尝试次数。</summary>
        UInt32 Attempts = 0;
        /// <summary>累计等待毫秒数（注入假时钟时是逻辑值）。</summary>
        UInt64 TotalDelayMs = 0;
        /// <summary>最后一次失败的描述（无异常时为空）。</summary>
        String LastError;
    };

    /// <summary>指数退避重试策略。</summary>
    class RetryPolicy final
    {
    private:
        /// <summary>策略参数。</summary>
        RetryOptions options_;
        /// <summary>睡眠回调（可注入假时钟）。</summary>
        Delegate<void(UInt64)> sleeper_;
        /// <summary>随机源，返回 [0,1)。</summary>
        Delegate<double()> random_;

        /// <summary>默认随机源：每线程一份 mt19937。</summary>
        /// <returns>[0,1) 的随机数。</returns>
        static double DefaultRandom()
        {
            static thread_local std::mt19937 generator(0x58434Cu);
            static thread_local std::uniform_real_distribution<double> distribution(0.0, 1.0);
            return distribution(generator);
        }

        template <typename Operation>
        /// <summary>调用一次操作，并把它规约成"成功 / 失败"。</summary>
        /// <param name="operation">待执行操作。</param>
        /// <param name="error">失败描述输出。</param>
        /// <returns>成功时 true。</returns>
        static bool RunOnce(Operation& operation, String& error)
        {
            try
            {
                if constexpr (std::is_same_v<std::invoke_result_t<Operation&>, bool>)
                {
                    const bool ok = operation();
                    if (!ok)
                    {
                        error = String("operation returned false");
                    }
                    return ok;
                }
                else
                {
                    operation();
                    return true;
                }
            }
            catch (const std::exception& ex)
            {
                error = String(ex.what());
            }
            catch (...)
            {
                error = String("unknown exception");
            }
            return false;
        }

    public:
        /// <summary>用给定参数构造策略；非法参数会被夹到合法范围。</summary>
        /// <param name="options">策略参数。</param>
        explicit RetryPolicy(RetryOptions options = RetryOptions())
            : options_(options)
        {
            if (options_.MaxAttempts < 1)
            {
                options_.MaxAttempts = 1;
            }
            if (options_.BackoffFactor < 1.0)
            {
                options_.BackoffFactor = 1.0;
            }
            if (options_.JitterRatio < 0.0)
            {
                options_.JitterRatio = 0.0;
            }
            if (options_.JitterRatio > 1.0)
            {
                options_.JitterRatio = 1.0;
            }
        }

        /// <summary>注入睡眠实现（测试里传一个只累加计数的 lambda）。</summary>
        /// <param name="sleeper">接收毫秒数的回调；传空则恢复默认睡眠。</param>
        void SetSleeper(Delegate<void(UInt64)> sleeper)
        {
            sleeper_ = std::move(sleeper);
        }

        /// <summary>注入随机源（测试里传固定值可去掉抖动影响）。</summary>
        /// <param name="random">返回 [0,1) 的回调；传空则恢复默认。</param>
        void SetRandomSource(Delegate<double()> random)
        {
            random_ = std::move(random);
        }

        /// <summary>查询当前参数。</summary>
        /// <returns>参数副本。</returns>
        [[nodiscard]] RetryOptions Options() const noexcept
        {
            return options_;
        }

        /// <summary>计算第 attempt 次失败之后的等待毫秒数（attempt 从 1 开始）。</summary>
        /// <param name="attempt">失败序号。</param>
        /// <returns>等待毫秒数。</returns>
        [[nodiscard]] UInt64 DelayFor(UInt32 attempt) const
        {
            if (attempt < 1)
            {
                attempt = 1;
            }
            const double power = std::pow(options_.BackoffFactor, static_cast<double>(attempt - 1));
            double delay = static_cast<double>(options_.InitialDelayMs) * power;
            const double cap = static_cast<double>(options_.MaxDelayMs);
            if (delay > cap)
            {
                delay = cap;
            }
            if (options_.JitterRatio > 0.0)
            {
                const double sample = random_ ? random_() : DefaultRandom();
                const double factor = 1.0 + (sample * 2.0 - 1.0) * options_.JitterRatio;
                delay *= (factor > 0.0) ? factor : 0.0;
            }
            if (delay > cap)
            {
                delay = cap;
            }
            return static_cast<UInt64>(delay);
        }

        template <typename Operation>
        /// <summary>执行操作，失败时按策略重试。</summary>
        /// <param name="operation">返回 bool 或 void 的可调用对象。</param>
        /// <returns>执行结果（含尝试次数与累计等待）。</returns>
        [[nodiscard]] RetryOutcome Execute(Operation&& operation) const
        {
            RetryOutcome outcome;
            String error;
            for (UInt32 attempt = 1; attempt <= options_.MaxAttempts; ++attempt)
            {
                error = String();
                ++outcome.Attempts;
                if (RunOnce(operation, error))
                {
                    outcome.Succeeded = true;
                    return outcome;
                }
                outcome.LastError = error;
                if (attempt == options_.MaxAttempts)
                {
                    break;
                }
                const UInt64 delay = DelayFor(attempt);
                outcome.TotalDelayMs += delay;
                if (sleeper_)
                {
                    sleeper_(delay);
                }
                else
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(delay));
                }
            }
            outcome.Succeeded = false;
            return outcome;
        }
    };
}
