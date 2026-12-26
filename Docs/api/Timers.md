# ASL API 参考 · Timers

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 6 |
| 类型 / 别名 | 19 |
| 方法 / 函数 | 73 |
| 字段 | 16 |
| 枚举值 | 6 |
| 符号总数 | 114 |
| 已文档化 | 114 |

## 头文件

- `ASL/Timers/PeriodicTimer.h`
- `ASL/Timers/RetryPolicy.h`
- `ASL/Timers/Timer.h`
- `ASL/Timers/TimerQueue.h`
- `ASL/Timers/TimerWheelPerfKernels.h`
- `ASL/Timers/Timers.h`

## ASL/Timers/PeriodicTimer.h

#### `PeriodicTimer`（类型）

```cpp
class PeriodicTimer final {
```

类型 `PeriodicTimer`：职责与用法见下列公开成员。

#### `PeriodicTimer::PeriodicTimer`（方法）

```cpp
explicit PeriodicTimer(Time::TimeSpan tickPeriod) : period(tickPeriod) , disposed(false) , stopRequested(false)
```

提供 `PeriodicTimer` 相关的功能；具体语义见实现。

- 参数 `tickPeriod`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeriodicTimer::~PeriodicTimer`（方法）

```cpp
~PeriodicTimer()
```

提供 `~PeriodicTimer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeriodicTimer::PeriodicTimer`（方法）

```cpp
PeriodicTimer(const PeriodicTimer&)
```

构造 `PeriodicTimer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const PeriodicTimer&`。
#### `PeriodicTimer::operator`（方法）

```cpp
PeriodicTimer& operator=(const PeriodicTimer&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `PeriodicTimer::Period`（方法）

```cpp
Time::TimeSpan Period() const noexcept
```

提供 `Period` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeriodicTimer::WaitForNextTickAsync`（方法）

```cpp
Threading::Task<bool> WaitForNextTickAsync( Threading::CancellationToken token = Threading::CancellationToken())
```

等待下一个 tick；返回 false 表示计时器已释放

#### `PeriodicTimer::Dispose`（方法）

```cpp
void Dispose()
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeriodicTimer::IsDisposed`（方法）

```cpp
bool IsDisposed() const noexcept
```

判断 `IsDisposed` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Timers/RetryPolicy.h

#### `BackoffKind`（类型）

```cpp
enum class BackoffKind : UInt8 {
```

退避曲线：第 n 次失败后的基础延迟如何随 n 增长（n 从 1 开始）。

#### `Fixed`（枚举值）

```cpp
Fixed = 0
```

固定：每次都是 BaseDelayMs。

#### `Linear`（枚举值）

```cpp
Linear = 1
```

线性：BaseDelayMs 乘以 n。

#### `Exponential`（枚举值）

```cpp
Exponential = 2
```

指数：BaseDelayMs 乘以 2 的 n-1 次方。

#### `RetryOptions`（类型）

```cpp
struct RetryOptions {
```

重试策略的配置。字段默认值即"3 次尝试、指数退避 100ms、上限 30s、不抖动"。

#### `RetryOptions::MaxAttempts`（字段）

```cpp
UInt32 MaxAttempts = 3
```

总尝试次数（含首次）；0 按 1 处理，即完全不重试。

#### `RetryOptions::Kind`（字段）

```cpp
BackoffKind Kind = BackoffKind::Exponential
```

退避曲线；决定基础延迟随失败次数如何增长。

#### `RetryOptions::BaseDelayMs`（字段）

```cpp
Int64 BaseDelayMs = 100
```

基础延迟（毫秒）；负值按 0 处理。

#### `RetryOptions::MaxDelayMs`（字段）

```cpp
Int64 MaxDelayMs = 30000
```

延迟上限（毫秒）；负值表示不设上限，0 表示延迟恒为 0。

#### `RetryOptions::JitterRatio`（字段）

```cpp
double JitterRatio = 0.0
```

抖动幅度，取值 0..1（超出范围会被夹紧）；0 表示不抖动。

#### `RetryOptions::UseJitter`（字段）

```cpp
bool UseJitter = false
```

是否启用抖动；为 false 时 JitterRatio 被忽略。

#### `RetryPolicy`（类型）

```cpp
class RetryPolicy final {
```

退避计算器：给定"已失败次数"，给出下一次尝试前的等待毫秒数。 自身不睡眠、不计数、不持有状态（随机源除外），因此可安全复用。

#### `RetryPolicy::RetryPolicy`（方法）

```cpp
explicit RetryPolicy(const RetryOptions& options = RetryOptions()) : options(options) , attemptTimeoutMs(-1) , randomSource(nullptr)
```

用一份配置构造；配置按值拷贝，之后修改原对象不影响本实例。

- 参数 `options`：退避配置，默认值与 RetryOptions 的字段默认值一致。
#### `RetryPolicy::DelayAfterFailure`（方法）

```cpp
Int64 DelayAfterFailure(UInt32 attempt)
```

第 次失败之后、下一次尝试之前的等待毫秒数。

- 参数 `attempt`：已失败的次数，从 1 开始；0 或超过尝试次数上限时返回 -1。
- 返回：大于等于 0 的毫秒数（可能为 0，表示立即重试）；不再有下一次尝试时返回 -1。 抖动在饱和之后施加，最终结果仍被夹在 0..MaxDelayMs 之内，不会越界。
- 说明：计算顺序：按 Kind 求基础延迟 → 截断到 MaxDelayMs → 乘抖动因子 → 四舍五入到毫秒 → 再次夹到 0..MaxDelayMs。两次夹紧是必要的： 抖动可能把已截断的值推高到上限之上。
#### `RetryPolicy::SetAttemptTimeout`（方法）

```cpp
void SetAttemptTimeout(Int64 timeoutMs)
```

设置单次尝试的超时（毫秒）；非正值一律归一为 -1（无超时）。

- 参数 `timeoutMs`：超时毫秒数；0 与负数都表示不设超时。
#### `RetryPolicy::AttemptTimeout`（方法）

```cpp
Int64 AttemptTimeout() const noexcept
```

单次尝试的超时（毫秒）；-1 表示无超时。

- 返回：超时毫秒数，或 -1。
#### `RetryPolicy::ShouldRetry`（方法）

```cpp
bool ShouldRetry(UInt32 failedAttempts) const noexcept
```

已失败 次之后是否还值得再试。 与 DelayAfterFailure 严格一致：参数为 0 视为"尚未失败"，不做重试判断，返回 false。

- 参数 `failedAttempts`：已失败的次数。
- 返回：failedAttempts 在 1..MaxAttempts-1 之间时为 true。
#### `RetryPolicy::SetRandomSource`（方法）

```cpp
void SetRandomSource(Delegate<double()> source)
```

注入抖动随机源，约定返回 0..1 的 double。传入空委托即恢复确定性的 0.5， 此时"启用抖动"不会改变延迟值。

- 参数 `source`：随机源；越界返回值会被夹紧，NaN 视为 0。
#### `RetryPolicy::Options`（方法）

```cpp
const RetryOptions& Options() const noexcept
```

当前配置的只读引用。

- 返回：构造时拷贝进来的配置。
#### `CircuitState`（类型）

```cpp
enum class CircuitState : UInt8 {
```

断路器的三个状态。

#### `Closed`（枚举值）

```cpp
Closed = 0
```

闭合：正常放行请求，连续失败累加。

#### `Open`（枚举值）

```cpp
Open = 1
```

断开：一律拒绝请求，直到冷却期结束。

#### `HalfOpen`（枚举值）

```cpp
HalfOpen = 2
```

半开：正在放行一次试探请求，等待它的结果。

#### `CircuitBreaker`（类型）

```cpp
class CircuitBreaker final {
```

熔断状态机。所有时间都由调用方以毫秒时间戳传入，自身不读时钟， 因此可以在测试里把"冷却 30 秒"压缩成两次函数调用。

- 说明：状态机语义： * Closed：成功清零连续失败；失败累加，达到阈值即转 Open，TrippedCount 加 1； * Open：拒绝一切请求；成功与失败记录都被忽略（请求本不该被放行）， 冷却期结束后由 AllowRequest 放行一次并转入 HalfOpen； * HalfOpen：只放行过一次试探，等待 RecordSuccess / RecordFailure； 成功转 Closed 并清零连续失败，失败重新转 Open 并把冷却起点重置为本次时间， TrippedCount 再加 1。HalfOpen 不会自行超时退出，必须有一个结果落到这里。
#### `CircuitBreaker::CircuitBreaker`（方法）

```cpp
explicit CircuitBreaker(UInt32 failureThreshold = 5, Int64 openDurationMs = 30000) : threshold(failureThreshold == 0 ? 1u : failureThreshold) , openDurationMs(openDurationMs > 0 ? openDurationMs : 0) , state(CircuitState::Closed) , failures(0) , trips(0) , openedAtMs(0)
```

构造断路器，初始为 Closed。

- 参数 `failureThreshold`：连续失败阈值；0 按 1 处理。
- 参数 `openDurationMs`：冷却时长（毫秒）；非正值表示冷却立即结束。
#### `CircuitBreaker::RecordSuccess`（方法）

```cpp
void RecordSuccess(Int64 nowMs)
```

记录一次成功。Closed 下清零连续失败；HalfOpen 下转 Closed 并清零； Open 下忽略 —— 该状态本不该有请求在跑，计数只会污染状态机。

- 参数 `nowMs`：本次成功的完成时刻（毫秒时间戳）。
#### `CircuitBreaker::RecordFailure`（方法）

```cpp
void RecordFailure(Int64 nowMs)
```

记录一次失败。Closed 下累加，达到阈值转 Open；HalfOpen 下立刻重新 Open 并把冷却起点设为 nowMs；Open 下忽略。

- 参数 `nowMs`：本次失败的完成时刻（毫秒时间戳）。
#### `CircuitBreaker::AllowRequest`（方法）

```cpp
bool AllowRequest(Int64 nowMs)
```

请求放行。Closed 直接放行；Open 且已过冷却期则转入 HalfOpen 并放行一次； Open 尚在冷却期、或 HalfOpen 已放行过试探，都返回 false。

- 参数 `nowMs`：请求时刻（毫秒时间戳）。
- 返回：允许这一次请求返回 true，否则返回 false。
- 说明：HalfOpen 只放行一次：第二次调用返回 false，直到 RecordSuccess / RecordFailure 给出结果。这样在单线程模型下不会同时存在两个试探请求。
#### `CircuitBreaker::State`（方法）

```cpp
CircuitState State(Int64 nowMs) const noexcept
```

nowMs 时刻的对外状态。与 AllowRequest 一致地把"Open 且冷却已过"投影成 HalfOpen，但不修改内部状态 —— 真正的转换仍由 AllowRequest / Record* 落实。

- 参数 `nowMs`：观察时刻（毫秒时间戳）。
- 返回：Closed、Open 或 HalfOpen。
#### `CircuitBreaker::ConsecutiveFailures`（方法）

```cpp
UInt32 ConsecutiveFailures() const noexcept
```

当前连续失败次数。

- 返回：Closed 下为累计值（成功即清零），Open 下为触发时的值。
#### `CircuitBreaker::TrippedCount`（方法）

```cpp
UInt64 TrippedCount() const noexcept
```

累计熔断次数（生命周期内，Reset 不清零）。

- 返回：每次从 Closed / HalfOpen 转入 Open 加 1。
#### `CircuitBreaker::Reset`（方法）

```cpp
void Reset()
```

回到 Closed 并清零连续失败与冷却起点；累计熔断次数保留（它是诊断量， 需要完全清零请新建实例）。

#### `RetryResult`（类型）

```cpp
struct RetryResult {
```

一次 RetryExecutor 运行的产出。

#### `RetryResult::Succeeded`（字段）

```cpp
bool Succeeded = false
```

最终是否成功（至少有一次尝试返回 true）。

#### `RetryResult::Attempts`（字段）

```cpp
UInt32 Attempts
```

实际执行的尝试次数，含首次；操作委托为空时为 0。

#### `RetryResult::TotalDelayMs`（字段）

```cpp
Int64 TotalDelayMs
```

策略给出的延迟总和（毫秒）；sleep 为空时也照样累计，便于断言。

#### `RetryResult::LastError`（字段）

```cpp
String LastError
```

最后一次失败的原因；成功时为空串，即使中途失败过。

#### `RetryExecutor`（类型）

```cpp
class RetryExecutor final {
```

把"尝试 + 退避等待"串成循环。只依赖 RetryPolicy 与注入的 sleep， 不读时钟、不睡眠、不检查 CircuitBreaker。

- 说明：与断路器的组合方式（保持单一职责，因此不在内部自动联动）： if (breaker.AllowRequest(now)) { RetryResult result = RetryExecutor::Execute(policy, operation, sleep); if (result.Succeeded) { breaker.RecordSuccess(now); } else { breaker.RecordFailure(now); } } 即：熔断器决定"这一轮要不要跑"，执行器决定"这一轮跑几次、每次隔多久"。 每次尝试的成败由调用方（或 RetryTelemetry）自行计数。
#### `RetryExecutor::Execute`（方法）

```cpp
static RetryResult Execute(RetryPolicy& policy, Delegate<bool(String&)> operation, Delegate<void(Int64)> sleep = nullptr)
```

按策略执行操作。 返回 true 表示成功； 返回 false 时通过 error 带出原因。两次尝试之间调用 sleep(延迟毫秒)。

- 参数 `policy`：退避策略；只读取，不被修改。
- 参数 `operation`：单词尝试；返回 true 结束循环，失败时写 error。
- 参数 `sleep`：等待回调，可为空（空则只累计 TotalDelayMs 而不真正等待）。
- 返回：尝试次数、延迟总和与最终错误。
- 说明：尝试上限取自 policy.Options().MaxAttempts（0 按 1 处理）。延迟为 0 时仍会调用 sleep(0)，让调用方能观察到"策略决定立即重试"。operation 抛出的异常不被捕获， 会直接传播给调用方 —— 需要隔离时请在 operation 内部自行 try/catch。
#### `RetryTelemetry`（类型）

```cpp
struct RetryTelemetry {
```

重试相关的累计计数器。刻意做成纯数据：执行器与策略都不写它， 由调用方在每次尝试后自行累加，从而不引入任何共享状态。

- 说明：计数口径与 RetryResult 对齐：每次尝试结束各加一次 Attempts， 成功再 Successes 加 1，失败再 Failures 加 1，因此满足 Successes 加 Failures 等于 Attempts；SuccessRate 的分母就是 Attempts。 TotalDelayMs 累加策略给出的延迟（与是否真的睡眠无关），CircuitOpens 在 观察到断路器转入 Open 时加 1。
#### `RetryTelemetry::Attempts`（字段）

```cpp
UInt64 Attempts
```

尝试总次数（含重试）。

#### `RetryTelemetry::Successes`（字段）

```cpp
UInt64 Successes
```

成功次数（每次成功尝试计 1）。

#### `RetryTelemetry::Failures`（字段）

```cpp
UInt64 Failures
```

失败次数（每次失败尝试计 1）。

#### `RetryTelemetry::CircuitOpens`（字段）

```cpp
UInt64 CircuitOpens
```

断路器转入 Open 的次数。

#### `RetryTelemetry::TotalDelayMs`（字段）

```cpp
Int64 TotalDelayMs
```

策略给出的延迟总和（毫秒）。

#### `RetryTelemetry::SuccessRate`（方法）

```cpp
double SuccessRate() const noexcept
```

成功率 = Successes / Attempts；一次尝试都没有时为 0.0。

- 返回：0.0 到 1.0 之间的比值。
#### `RetryTelemetry::ToText`（方法）

```cpp
String ToText() const
```

把全部计数与成功率拼成可读文本，便于日志与测试断言。

- 返回：形如 "RetryTelemetry{Attempts=.. Successes=.. Failures=.. CircuitOpens=.. TotalDelayMs=.. SuccessRate=..}" 的文本。
## ASL/Timers/Timer.h

#### `ITimer`（类型）

```cpp
class ITimer {
```

类型 `ITimer`：职责与用法见下列公开成员。

#### `ITimer::~ITimer`（方法）

```cpp
virtual ~ITimer()
```

提供 `~ITimer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ITimer::Change`（方法）

```cpp
virtual bool Change(Time::TimeSpan dueTime, Time::TimeSpan period)
```

修改到期时间与周期；dueTime 为负表示暂停

- 参数 `dueTime`：其类型与用途由方法签名决定。
- 参数 `period`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ITimer::Dispose`（方法）

```cpp
virtual void Dispose()
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ITimer::Id`（方法）

```cpp
virtual UInt64 Id() const noexcept
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer`（类型）

```cpp
class Timer final : public ITimer {
```

类型 `Timer`：职责与用法见下列公开成员。

#### `Timer::Callback`（别名）

```cpp
using Callback = Delegate<void()>
```

别名 `Callback`：等价于声明中的目标类型。

#### `Timer::InfiniteTimeSpan`（方法）

```cpp
static Time::TimeSpan InfiniteTimeSpan() noexcept
```

永不触发的时长（对应 Timeout.InfiniteTimeSpan）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer::Timer`（方法）

```cpp
Timer() noexcept : timerId(0) , disposed(false)
```

提供 `Timer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer::Timer`（方法）

```cpp
Timer(Callback callback, Time::TimeSpan dueTime, Time::TimeSpan period) : timerId(0) , disposed(false)
```

提供 `Timer` 相关的功能；具体语义见实现。

- 参数 `callback`：回调函数。
- 参数 `dueTime`：其类型与用途由方法签名决定。
- 参数 `period`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer::~Timer`（方法）

```cpp
~Timer() override
```

提供 `~Timer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer::Timer`（方法）

```cpp
Timer(const Timer&)
```

构造 `Timer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Timer&`。
#### `Timer::operator`（方法）

```cpp
Timer& operator=(const Timer&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Timer::Timer`（方法）

```cpp
Timer(Timer&& other) noexcept : timerId(other.timerId) , disposed(other.disposed)
```

提供 `Timer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer::operator`（方法）

```cpp
Timer& operator=(Timer&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Timer::Change`（方法）

```cpp
bool Change(Time::TimeSpan dueTime, Time::TimeSpan period) override
```

提供 `Change` 相关的功能；具体语义见实现。

- 参数 `dueTime`：其类型与用途由方法签名决定。
- 参数 `period`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer::Dispose`（方法）

```cpp
void Dispose() override
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer::Id`（方法）

```cpp
UInt64 Id() const noexcept override
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Timer::IsDisposed`（方法）

```cpp
bool IsDisposed() const noexcept
```

判断 `IsDisposed` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ElapsedEventArgs`（类型）

```cpp
struct ElapsedEventArgs {
```

类型 `ElapsedEventArgs`：职责与用法见下列公开成员。

#### `ElapsedEventArgs::SignalTime`（字段）

```cpp
Time::DateTime SignalTime
```

保存 `SignalTime` 的状态；类型与取值范围见声明。

#### `ElapsedEventArgs::ElapsedEventArgs`（方法）

```cpp
ElapsedEventArgs() : SignalTime(Time::DateTime::Now())
```

提供 `ElapsedEventArgs` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer`（类型）

```cpp
class SystemTimer final : public ITimer {
```

类型 `SystemTimer`：职责与用法见下列公开成员。

#### `SystemTimer::ElapsedHandler`（别名）

```cpp
using ElapsedHandler = Delegate<void(const ElapsedEventArgs&)>
```

别名 `ElapsedHandler`：等价于声明中的目标类型。

#### `SystemTimer::SystemTimer`（方法）

```cpp
explicit SystemTimer(double intervalMilliseconds = 100.0) : interval(intervalMilliseconds) , autoReset(true) , enabled(false)
```

提供 `SystemTimer` 相关的功能；具体语义见实现。

- 参数 `intervalMilliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::~SystemTimer`（方法）

```cpp
~SystemTimer() override
```

提供 `~SystemTimer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::SystemTimer`（方法）

```cpp
SystemTimer(const SystemTimer&)
```

构造 `SystemTimer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SystemTimer&`。
#### `SystemTimer::operator`（方法）

```cpp
SystemTimer& operator=(const SystemTimer&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SystemTimer::AddElapsedHandler`（方法）

```cpp
void AddElapsedHandler(ElapsedHandler value)
```

注册到期回调（对应 Elapsed 事件）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::Interval`（方法）

```cpp
double Interval() const noexcept
```

提供 `Interval` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::SetInterval`（方法）

```cpp
void SetInterval(double milliseconds)
```

设置 `SetInterval` 对应的值；校验与副作用见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::AutoReset`（方法）

```cpp
bool AutoReset() const noexcept
```

提供 `AutoReset` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::SetAutoReset`（方法）

```cpp
void SetAutoReset(bool value)
```

设置 `SetAutoReset` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::Enabled`（方法）

```cpp
bool Enabled() const noexcept
```

提供 `Enabled` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::SetEnabled`（方法）

```cpp
void SetEnabled(bool value)
```

设置 `SetEnabled` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::Start`（方法）

```cpp
void Start()
```

提供 `Start` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::Stop`（方法）

```cpp
void Stop()
```

提供 `Stop` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::Change`（方法）

```cpp
bool Change(Time::TimeSpan dueTime, Time::TimeSpan period) override
```

提供 `Change` 相关的功能；具体语义见实现。

- 参数 `dueTime`：其类型与用途由方法签名决定。
- 参数 `period`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::Dispose`（方法）

```cpp
void Dispose() override
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemTimer::Id`（方法）

```cpp
UInt64 Id() const noexcept override
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Timers/TimerQueue.h

#### `TimerQueue`（类型）

```cpp
class TimerQueue {
```

类型 `TimerQueue`：职责与用法见下列公开成员。

#### `TimerQueue::Callback`（别名）

```cpp
using Callback = Delegate<void()>
```

别名 `Callback`：等价于声明中的目标类型。

#### `TimerQueue::Clock`（别名）

```cpp
using Clock = std::chrono::steady_clock
```

别名 `Clock`：等价于声明中的目标类型。

#### `TimerQueue::InfiniteTimeSpan`（方法）

```cpp
static Time::TimeSpan InfiniteTimeSpan() noexcept
```

表示"永不触发"的时长（与 .NET Timeout.InfiniteTimeSpan 一致）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimerQueue::TimerQueue`（方法）

```cpp
TimerQueue(const TimerQueue&)
```

构造 `TimerQueue`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TimerQueue&`。
#### `TimerQueue::operator`（方法）

```cpp
TimerQueue& operator=(const TimerQueue&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `TimerQueue::Shared`（方法）

```cpp
static TimerQueue& Shared()
```

进程级单例：首次使用时创建调度线程

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimerQueue::Schedule`（方法）

```cpp
UInt64 Schedule(Time::TimeSpan dueTime, Time::TimeSpan period, Callback callback)
```

排程一个定时器；dueTime 为负表示不触发，period 为 0 表示只触发一次

- 参数 `dueTime`：其类型与用途由方法签名决定。
- 参数 `period`：其类型与用途由方法签名决定。
- 参数 `callback`：回调函数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimerQueue::Change`（方法）

```cpp
bool Change(UInt64 id, Time::TimeSpan dueTime, Time::TimeSpan period)
```

修改到期时间与周期

- 参数 `id`：外部标识符，用于在堆或表中稳定定位元素。
- 参数 `dueTime`：其类型与用途由方法签名决定。
- 参数 `period`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimerQueue::Cancel`（方法）

```cpp
bool Cancel(UInt64 id)
```

提供 `Cancel` 相关的功能；具体语义见实现。

- 参数 `id`：外部标识符，用于在堆或表中稳定定位元素。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TimerQueue::PendingCount`（方法）

```cpp
SizeType PendingCount() const
```

提供 `PendingCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimerQueue::Shutdown`（方法）

```cpp
void Shutdown()
```

提供 `Shutdown` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimerQueue::ToClockDuration`（方法）

```cpp
static Clock::duration ToClockDuration(Time::TimeSpan span) noexcept
```

TimeSpan（100ns tick）→ steady_clock 时长

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Timers/TimerWheelPerfKernels.h

#### `TimerWheelPerfKernels`（类型）

```cpp
class TimerWheelPerfKernels final {
```

定时轮位图与窗口内核。

#### `TimerWheelPerfKernels::TimerWheelPerfKernels`（方法）

```cpp
TimerWheelPerfKernels()
```

静态类，禁止实例化。

#### `TimerWheelPerfKernels::TimerWheelPerfKernelsTrailingZeros64`（方法）

```cpp
static int TimerWheelPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `TimerWheelPerfKernels::TimerWheelPerfKernelsPopCountWords`（方法）

```cpp
static SizeType TimerWheelPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `TimerWheelPerfKernels::TimerWheelPerfKernelsSlidingSum`（方法）

```cpp
static void TimerWheelPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。