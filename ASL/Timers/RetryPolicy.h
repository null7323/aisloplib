#pragma once

// ============================================================================
//  ASL/Timers/RetryPolicy.h
//  重试策略与断路器 —— 纯状态计算，不创建线程、不睡眠
//
//  为什么放在 Timers
//  --------------------------------------------------------------------------
//  重试的内核是"这次失败之后还要等多久"，与 TimeSpan / 定时器同域。但本头
//  一行调度代码都没有：睡眠与时钟都由调用方注入（nowMs / sleep 回调），
//  因此单测可以用假时钟精确断言延迟序列，不需要真的等 30 秒。
//
//  四个类型的职责
//  --------------------------------------------------------------------------
//    RetryPolicy    —— 第 N 次失败后该等多久、还该不该再试（退避 + 抖动）；
//    CircuitBreaker —— 熔断状态机（Closed / Open / HalfOpen），只认调用方给的 nowMs；
//    RetryExecutor  —— 把 operation 与 sleep 串成循环；**不碰断路器**，见其文档；
//    RetryTelemetry —— 纯数据载体，由调用方填充，从而让执行器保持无状态。
//
//  计数口径（全文件唯一口径，务必先读）
//  --------------------------------------------------------------------------
//  * MaxAttempts 是"总尝试次数（含首次）"，合法 attempt 取值 1..MaxAttempts；
//  * 所有名为 attempt / failedAttempts 的入参，含义都是"已经失败的次数"，
//    第 1 次失败传 1，第 2 次失败传 2；
//  * 第 MaxAttempts 次失败之后不存在下一次尝试，所以此时 ShouldRetry 返回
//    false，DelayAfterFailure 也返回 -1 —— 而不是返回一个没有任何人会等的
//    延迟值。MaxAttempts 为 3 时：失败 1 次有延迟、失败 2 次有延迟、
//    失败 3 次返回 -1。
//
//  非线程安全
//  --------------------------------------------------------------------------
//  全部成员只做同步计算、不持锁；跨线程共享同一个实例请由调用方加锁。
// ============================================================================

#include "../Core/Delegate.h"
#include "../Core/Types.h"
#include "../String.h"

#include <utility>

namespace ASL::Timers
{
    // ========================================================================
    //  BackoffKind —— 退避曲线
    // ========================================================================
    /// <summary>退避曲线：第 n 次失败后的基础延迟如何随 n 增长（n 从 1 开始）。</summary>
    enum class BackoffKind : UInt8
    {
        /// <summary>固定：每次都是 BaseDelayMs。</summary>
        Fixed = 0,
        /// <summary>线性：BaseDelayMs 乘以 n。</summary>
        Linear = 1,
        /// <summary>指数：BaseDelayMs 乘以 2 的 n-1 次方。</summary>
        Exponential = 2,
    };

    // ========================================================================
    //  RetryOptions
    // ========================================================================
    /// <summary>重试策略的配置。字段默认值即"3 次尝试、指数退避 100ms、上限 30s、不抖动"。</summary>
    struct RetryOptions
    {
        /// <summary>总尝试次数（含首次）；0 按 1 处理，即完全不重试。</summary>
        UInt32 MaxAttempts = 3;

        /// <summary>退避曲线；决定基础延迟随失败次数如何增长。</summary>
        BackoffKind Kind = BackoffKind::Exponential;

        /// <summary>基础延迟（毫秒）；负值按 0 处理。</summary>
        Int64 BaseDelayMs = 100;

        /// <summary>延迟上限（毫秒）；负值表示不设上限，0 表示延迟恒为 0。</summary>
        Int64 MaxDelayMs = 30000;

        /// <summary>抖动幅度，取值 0..1（超出范围会被夹紧）；0 表示不抖动。</summary>
        double JitterRatio = 0.0;

        /// <summary>是否启用抖动；为 false 时 JitterRatio 被忽略。</summary>
        bool UseJitter = false;
    };

    // ========================================================================
    //  RetryPolicy
    // ========================================================================
    /// <summary>
    /// 退避计算器：给定"已失败次数"，给出下一次尝试前的等待毫秒数。
    /// 自身不睡眠、不计数、不持有状态（随机源除外），因此可安全复用。
    /// </summary>
    class RetryPolicy final
    {
    private:
        /// <summary>配置快照；构造后不再变化，Options() 返回它的只读引用。</summary>
        RetryOptions options;

        /// <summary>单次尝试超时（毫秒）；-1 表示不设超时。执行器不解释此值，仅透传。</summary>
        Int64 attemptTimeoutMs;

        /// <summary>
        /// 抖动随机源，约定返回 0..1；为空时使用确定性的 0.5，
        /// 使得"启用抖动但未注入源"等价于不加抖动，便于回归测试。
        /// </summary>
        Delegate<double()> randomSource;

        /// <summary>生效的尝试次数上限：把 0 归一为 1。</summary>
        [[nodiscard]] UInt32 EffectiveMaxAttempts() const noexcept
        {
            return options.MaxAttempts == 0 ? 1u : options.MaxAttempts;
        }

        /// <summary>延迟上限：MaxDelayMs 为负时退化为 Int64 的最大值（即不截断）。</summary>
        [[nodiscard]] Int64 DelayCeiling() const noexcept
        {
            return options.MaxDelayMs >= 0 ? options.MaxDelayMs : NumericLimits::MaxValue<Int64>();
        }

        /// <summary>把 value 夹到 lower..upper 闭区间。</summary>
        [[nodiscard]] static Int64 Clamp(Int64 value, Int64 lower, Int64 upper) noexcept
        {
            if (value < lower)
            {
                return lower;
            }
            if (value > upper)
            {
                return upper;
            }
            return value;
        }

        /// <summary>
        /// 未经抖动、但已按 DelayCeiling 饱和的基础延迟。
        /// 乘法一律走"先判断后相乘"，因此 attempt 再大也不会溢出；
        /// 指数路径的循环次数被上限反向截断（最多约 63 次），不存在按 attempt 线性循环。
        /// </summary>
        [[nodiscard]] Int64 RawDelay(UInt32 attempt) const noexcept
        {
            const Int64 base = options.BaseDelayMs > 0 ? options.BaseDelayMs : 0;
            const Int64 ceiling = DelayCeiling();
            if (base == 0 || ceiling == 0)
            {
                return 0;
            }
            if (base >= ceiling)
            {
                return ceiling;
            }

            switch (options.Kind)
            {
            case BackoffKind::Fixed:
                return base;

            case BackoffKind::Linear:
            {
                const Int64 index = static_cast<Int64>(attempt);
                if (base > ceiling / index)
                {
                    return ceiling;
                }
                return base * index;
            }

            case BackoffKind::Exponential:
            {
                Int64 value = base;
                UInt64 remaining = static_cast<UInt64>(attempt) - 1;
                while (remaining > 0)
                {
                    if (value > ceiling / 2)
                    {
                        return ceiling;
                    }
                    value *= 2;
                    --remaining;
                }
                return value;
            }
            }

            return base;
        }

        /// <summary>
        /// 抖动因子：1 - ratio + 2 * ratio * sample。
        /// sample 为 0 得到 1 - ratio（下界），为 1 得到 1 + ratio（上界）。
        /// </summary>
        [[nodiscard]] double JitterFactor() const
        {
            double ratio = options.JitterRatio;
            if (!(ratio > 0.0))          // NaN 与负数都落到这里
            {
                ratio = 0.0;
            }
            if (ratio > 1.0)
            {
                ratio = 1.0;
            }
            if (ratio <= 0.0)
            {
                return 1.0;
            }

            double sample = 0.5;
            if (!randomSource.IsEmpty())
            {
                const double drawn = randomSource();
                if (!(drawn > 0.0))      // NaN 与负数
                {
                    sample = 0.0;
                }
                else if (drawn > 1.0)
                {
                    sample = 1.0;
                }
                else
                {
                    sample = drawn;
                }
            }
            return 1.0 - ratio + 2.0 * ratio * sample;
        }

    public:
        /// <summary>用一份配置构造；配置按值拷贝，之后修改原对象不影响本实例。</summary>
        /// <param name="options">退避配置，默认值与 RetryOptions 的字段默认值一致。</param>
        explicit RetryPolicy(const RetryOptions& options = RetryOptions())
            : options(options)
            , attemptTimeoutMs(-1)
            , randomSource(nullptr)
        {}

        /// <summary>
        /// 第 <paramref name="attempt"/> 次失败之后、下一次尝试之前的等待毫秒数。
        /// </summary>
        /// <param name="attempt">已失败的次数，从 1 开始；0 或超过尝试次数上限时返回 -1。</param>
        /// <returns>
        /// 大于等于 0 的毫秒数（可能为 0，表示立即重试）；不再有下一次尝试时返回 -1。
        /// 抖动在饱和之后施加，最终结果仍被夹在 0..MaxDelayMs 之内，不会越界。
        /// </returns>
        /// <remarks>
        /// 计算顺序：按 Kind 求基础延迟 → 截断到 MaxDelayMs → 乘抖动因子 →
        /// 四舍五入到毫秒 → 再次夹到 0..MaxDelayMs。两次夹紧是必要的：
        /// 抖动可能把已截断的值推高到上限之上。
        /// </remarks>
        Int64 DelayAfterFailure(UInt32 attempt)
        {
            if (attempt == 0 || attempt >= EffectiveMaxAttempts())
            {
                return -1;
            }

            Int64 delay = RawDelay(attempt);
            if (options.UseJitter && delay > 0)
            {
                const double scaled = static_cast<double>(delay) * JitterFactor();
                delay = scaled > 0.0 ? static_cast<Int64>(scaled + 0.5) : 0;
            }
            return Clamp(delay, 0, DelayCeiling());
        }

        /// <summary>设置单次尝试的超时（毫秒）；非正值一律归一为 -1（无超时）。</summary>
        /// <param name="timeoutMs">超时毫秒数；0 与负数都表示不设超时。</param>
        void SetAttemptTimeout(Int64 timeoutMs)
        {
            attemptTimeoutMs = timeoutMs > 0 ? timeoutMs : -1;
        }

        /// <summary>单次尝试的超时（毫秒）；-1 表示无超时。</summary>
        /// <returns>超时毫秒数，或 -1。</returns>
        [[nodiscard]] Int64 AttemptTimeout() const noexcept
        {
            return attemptTimeoutMs;
        }

        /// <summary>
        /// 已失败 <paramref name="failedAttempts"/> 次之后是否还值得再试。
        /// 与 DelayAfterFailure 严格一致：参数为 0 视为"尚未失败"，不做重试判断，返回 false。
        /// </summary>
        /// <param name="failedAttempts">已失败的次数。</param>
        /// <returns>failedAttempts 在 1..MaxAttempts-1 之间时为 true。</returns>
        [[nodiscard]] bool ShouldRetry(UInt32 failedAttempts) const noexcept
        {
            if (failedAttempts == 0)
            {
                return false;
            }
            return failedAttempts < EffectiveMaxAttempts();
        }

        /// <summary>
        /// 注入抖动随机源，约定返回 0..1 的 double。传入空委托即恢复确定性的 0.5，
        /// 此时"启用抖动"不会改变延迟值。
        /// </summary>
        /// <param name="source">随机源；越界返回值会被夹紧，NaN 视为 0。</param>
        void SetRandomSource(Delegate<double()> source)
        {
            randomSource = std::move(source);
        }

        /// <summary>当前配置的只读引用。</summary>
        /// <returns>构造时拷贝进来的配置。</returns>
        [[nodiscard]] const RetryOptions& Options() const noexcept
        {
            return options;
        }
    };

    // ========================================================================
    //  CircuitState
    // ========================================================================
    /// <summary>断路器的三个状态。</summary>
    enum class CircuitState : UInt8
    {
        /// <summary>闭合：正常放行请求，连续失败累加。</summary>
        Closed = 0,
        /// <summary>断开：一律拒绝请求，直到冷却期结束。</summary>
        Open = 1,
        /// <summary>半开：正在放行一次试探请求，等待它的结果。</summary>
        HalfOpen = 2,
    };

    // ========================================================================
    //  CircuitBreaker
    // ========================================================================
    /// <summary>
    /// 熔断状态机。所有时间都由调用方以毫秒时间戳传入，自身不读时钟，
    /// 因此可以在测试里把"冷却 30 秒"压缩成两次函数调用。
    /// </summary>
    /// <remarks>
    /// 状态机语义：
    ///   * Closed：成功清零连续失败；失败累加，达到阈值即转 Open，TrippedCount 加 1；
    ///   * Open：拒绝一切请求；成功与失败记录都被忽略（请求本不该被放行），
    ///     冷却期结束后由 AllowRequest 放行一次并转入 HalfOpen；
    ///   * HalfOpen：只放行过一次试探，等待 RecordSuccess / RecordFailure；
    ///     成功转 Closed 并清零连续失败，失败重新转 Open 并把冷却起点重置为本次时间，
    ///     TrippedCount 再加 1。HalfOpen 不会自行超时退出，必须有一个结果落到这里。
    /// </remarks>
    class CircuitBreaker final
    {
    private:
        /// <summary>连续失败多少次触发熔断；构造时把 0 归一为 1。</summary>
        UInt32 threshold;

        /// <summary>冷却时长（毫秒）；负值归一为 0，表示冷却立即结束。</summary>
        Int64 openDurationMs;

        /// <summary>当前状态（惰性同步后的值，见 State）。</summary>
        CircuitState state;

        /// <summary>自上次成功（或试探窗口开始）以来的连续失败次数。</summary>
        UInt32 failures;

        /// <summary>累计熔断次数；Reset 不清零，用于观察"历史上触发过几次"。</summary>
        UInt64 trips;

        /// <summary>本次冷却的起点（调用方时间戳）；未处于 Open 时无意义。</summary>
        Int64 openedAtMs;

        /// <summary>在 nowMs 时刻是否已过冷却期（时钟回拨时为假）。</summary>
        [[nodiscard]] bool CooldownElapsed(Int64 nowMs) const noexcept
        {
            return nowMs - openedAtMs >= openDurationMs;
        }

        /// <summary>Open 且已过冷却期时真的转入 HalfOpen，并开始新的观察窗口。</summary>
        void SyncState(Int64 nowMs) noexcept
        {
            if (state == CircuitState::Open && CooldownElapsed(nowMs))
            {
                state = CircuitState::HalfOpen;
                failures = 0;
            }
        }

        /// <summary>转入 Open：记录冷却起点并累加熔断次数。</summary>
        void Trip(Int64 nowMs) noexcept
        {
            state = CircuitState::Open;
            openedAtMs = nowMs;
            ++trips;
        }

    public:
        /// <summary>构造断路器，初始为 Closed。</summary>
        /// <param name="failureThreshold">连续失败阈值；0 按 1 处理。</param>
        /// <param name="openDurationMs">冷却时长（毫秒）；非正值表示冷却立即结束。</param>
        explicit CircuitBreaker(UInt32 failureThreshold = 5, Int64 openDurationMs = 30000)
            : threshold(failureThreshold == 0 ? 1u : failureThreshold)
            , openDurationMs(openDurationMs > 0 ? openDurationMs : 0)
            , state(CircuitState::Closed)
            , failures(0)
            , trips(0)
            , openedAtMs(0)
        {}

        /// <summary>
        /// 记录一次成功。Closed 下清零连续失败；HalfOpen 下转 Closed 并清零；
        /// Open 下忽略 —— 该状态本不该有请求在跑，计数只会污染状态机。
        /// </summary>
        /// <param name="nowMs">本次成功的完成时刻（毫秒时间戳）。</param>
        void RecordSuccess(Int64 nowMs)
        {
            SyncState(nowMs);
            if (state == CircuitState::Open)
            {
                return;
            }
            state = CircuitState::Closed;
            failures = 0;
        }

        /// <summary>
        /// 记录一次失败。Closed 下累加，达到阈值转 Open；HalfOpen 下立刻重新 Open
        /// 并把冷却起点设为 nowMs；Open 下忽略。
        /// </summary>
        /// <param name="nowMs">本次失败的完成时刻（毫秒时间戳）。</param>
        void RecordFailure(Int64 nowMs)
        {
            SyncState(nowMs);
            if (state == CircuitState::Open)
            {
                return;
            }
            if (state == CircuitState::HalfOpen)
            {
                // 试探窗口开始时计数已清零，这里的 1 就是试探本身的那次失败
                ++failures;
                Trip(nowMs);
                return;
            }

            ++failures;
            if (failures >= threshold)
            {
                Trip(nowMs);
            }
        }

        /// <summary>
        /// 请求放行。Closed 直接放行；Open 且已过冷却期则转入 HalfOpen 并放行一次；
        /// Open 尚在冷却期、或 HalfOpen 已放行过试探，都返回 false。
        /// </summary>
        /// <param name="nowMs">请求时刻（毫秒时间戳）。</param>
        /// <returns>允许这一次请求返回 true，否则返回 false。</returns>
        /// <remarks>
        /// HalfOpen 只放行一次：第二次调用返回 false，直到 RecordSuccess / RecordFailure
        /// 给出结果。这样在单线程模型下不会同时存在两个试探请求。
        /// </remarks>
        [[nodiscard]] bool AllowRequest(Int64 nowMs)
        {
            if (state == CircuitState::Open)
            {
                if (!CooldownElapsed(nowMs))
                {
                    return false;
                }
                state = CircuitState::HalfOpen;
                failures = 0;
                return true;
            }
            return state == CircuitState::Closed;
        }

        /// <summary>
        /// nowMs 时刻的对外状态。与 AllowRequest 一致地把"Open 且冷却已过"投影成
        /// HalfOpen，但不修改内部状态 —— 真正的转换仍由 AllowRequest / Record* 落实。
        /// </summary>
        /// <param name="nowMs">观察时刻（毫秒时间戳）。</param>
        /// <returns>Closed、Open 或 HalfOpen。</returns>
        [[nodiscard]] CircuitState State(Int64 nowMs) const noexcept
        {
            if (state == CircuitState::Open && CooldownElapsed(nowMs))
            {
                return CircuitState::HalfOpen;
            }
            return state;
        }

        /// <summary>当前连续失败次数。</summary>
        /// <returns>Closed 下为累计值（成功即清零），Open 下为触发时的值。</returns>
        [[nodiscard]] UInt32 ConsecutiveFailures() const noexcept
        {
            return failures;
        }

        /// <summary>累计熔断次数（生命周期内，Reset 不清零）。</summary>
        /// <returns>每次从 Closed / HalfOpen 转入 Open 加 1。</returns>
        [[nodiscard]] UInt64 TrippedCount() const noexcept
        {
            return trips;
        }

        /// <summary>
        /// 回到 Closed 并清零连续失败与冷却起点；累计熔断次数保留（它是诊断量，
        /// 需要完全清零请新建实例）。
        /// </summary>
        void Reset()
        {
            state = CircuitState::Closed;
            failures = 0;
            openedAtMs = 0;
        }
    };

    // ========================================================================
    //  RetryResult
    // ========================================================================
    /// <summary>一次 RetryExecutor 运行的产出。</summary>
    struct RetryResult
    {
        /// <summary>最终是否成功（至少有一次尝试返回 true）。</summary>
        bool Succeeded = false;

        /// <summary>实际执行的尝试次数，含首次；操作委托为空时为 0。</summary>
        UInt32 Attempts = 0;

        /// <summary>策略给出的延迟总和（毫秒）；sleep 为空时也照样累计，便于断言。</summary>
        Int64 TotalDelayMs = 0;

        /// <summary>最后一次失败的原因；成功时为空串，即使中途失败过。</summary>
        String LastError;
    };

    // ========================================================================
    //  RetryExecutor
    // ========================================================================
    /// <summary>
    /// 把"尝试 + 退避等待"串成循环。只依赖 RetryPolicy 与注入的 sleep，
    /// 不读时钟、不睡眠、不检查 CircuitBreaker。
    /// </summary>
    /// <remarks>
    /// 与断路器的组合方式（保持单一职责，因此不在内部自动联动）：
    /// <code>
    /// if (breaker.AllowRequest(now))
    /// {
    ///     RetryResult result = RetryExecutor::Execute(policy, operation, sleep);
    ///     if (result.Succeeded) { breaker.RecordSuccess(now); }
    ///     else                  { breaker.RecordFailure(now); }
    /// }
    /// </code>
    /// 即：熔断器决定"这一轮要不要跑"，执行器决定"这一轮跑几次、每次隔多久"。
    /// 每次尝试的成败由调用方（或 RetryTelemetry）自行计数。
    /// </remarks>
    class RetryExecutor final
    {
    public:
        /// <summary>
        /// 按策略执行操作。<paramref name="operation"/> 返回 true 表示成功；
        /// 返回 false 时通过 error 带出原因。两次尝试之间调用 sleep(延迟毫秒)。
        /// </summary>
        /// <param name="policy">退避策略；只读取，不被修改。</param>
        /// <param name="operation">单词尝试；返回 true 结束循环，失败时写 error。</param>
        /// <param name="sleep">等待回调，可为空（空则只累计 TotalDelayMs 而不真正等待）。</param>
        /// <returns>尝试次数、延迟总和与最终错误。</returns>
        /// <remarks>
        /// 尝试上限取自 policy.Options().MaxAttempts（0 按 1 处理）。延迟为 0 时仍会调用
        /// sleep(0)，让调用方能观察到"策略决定立即重试"。operation 抛出的异常不被捕获，
        /// 会直接传播给调用方 —— 需要隔离时请在 operation 内部自行 try/catch。
        /// </remarks>
        static RetryResult Execute(RetryPolicy& policy,
                                   Delegate<bool(String&)> operation,
                                   Delegate<void(Int64)> sleep = nullptr)
        {
            RetryResult result;
            if (operation.IsEmpty())
            {
                result.LastError = String("RetryExecutor: operation delegate is empty");
                return result;
            }

            const UInt32 maxAttempts = policy.Options().MaxAttempts == 0
                                           ? 1u
                                           : policy.Options().MaxAttempts;
            String lastError;
            String error;

            for (UInt32 attempt = 1; attempt <= maxAttempts; ++attempt)
            {
                result.Attempts = attempt;
                error.Clear();
                if (operation(error))
                {
                    result.Succeeded = true;
                    return result;
                }
                lastError = error;

                if (!policy.ShouldRetry(attempt))
                {
                    break;
                }
                const Int64 delay = policy.DelayAfterFailure(attempt);
                if (delay < 0)
                {
                    break;      // 与 ShouldRetry 口径一致；这里只是双保险
                }

                result.TotalDelayMs += delay;
                if (!sleep.IsEmpty())
                {
                    sleep(delay);
                }
            }

            result.LastError = lastError;
            return result;
        }
    };

    // ========================================================================
    //  RetryTelemetry
    // ========================================================================
    /// <summary>
    /// 重试相关的累计计数器。刻意做成纯数据：执行器与策略都不写它，
    /// 由调用方在每次尝试后自行累加，从而不引入任何共享状态。
    /// </summary>
    /// <remarks>
    /// 计数口径与 RetryResult 对齐：每次尝试结束各加一次 Attempts，
    /// 成功再 Successes 加 1，失败再 Failures 加 1，因此满足
    /// Successes 加 Failures 等于 Attempts；SuccessRate 的分母就是 Attempts。
    /// TotalDelayMs 累加策略给出的延迟（与是否真的睡眠无关），CircuitOpens 在
    /// 观察到断路器转入 Open 时加 1。
    /// </remarks>
    struct RetryTelemetry
    {
        /// <summary>尝试总次数（含重试）。</summary>
        UInt64 Attempts = 0;
        /// <summary>成功次数（每次成功尝试计 1）。</summary>
        UInt64 Successes = 0;
        /// <summary>失败次数（每次失败尝试计 1）。</summary>
        UInt64 Failures = 0;
        /// <summary>断路器转入 Open 的次数。</summary>
        UInt64 CircuitOpens = 0;
        /// <summary>策略给出的延迟总和（毫秒）。</summary>
        Int64 TotalDelayMs = 0;

        /// <summary>成功率 = Successes / Attempts；一次尝试都没有时为 0.0。</summary>
        /// <returns>0.0 到 1.0 之间的比值。</returns>
        [[nodiscard]] double SuccessRate() const noexcept
        {
            if (Attempts == 0)
            {
                return 0.0;
            }
            return static_cast<double>(Successes) / static_cast<double>(Attempts);
        }

        /// <summary>把全部计数与成功率拼成可读文本，便于日志与测试断言。</summary>
        /// <returns>形如 "RetryTelemetry{Attempts=.. Successes=.. Failures=.. CircuitOpens=.. TotalDelayMs=.. SuccessRate=..}" 的文本。</returns>
        [[nodiscard]] String ToText() const
        {
            StringBuilder builder;
            builder.Append("RetryTelemetry{Attempts=")
                   .Append(Attempts)
                   .Append(" Successes=")
                   .Append(Successes)
                   .Append(" Failures=")
                   .Append(Failures)
                   .Append(" CircuitOpens=")
                   .Append(CircuitOpens)
                   .Append(" TotalDelayMs=")
                   .Append(TotalDelayMs)
                   .Append(" SuccessRate=")
                   .Append(SuccessRate())
                   .Append("}");
            return builder.ToStringMove();
        }
    };
}  // namespace ASL::Timers
