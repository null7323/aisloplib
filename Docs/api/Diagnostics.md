# ASL API 参考 · Diagnostics

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 50 |
| 类型 / 别名 | 146 |
| 方法 / 函数 | 686 |
| 字段 | 141 |
| 枚举值 | 72 |
| 符号总数 | 1045 |
| 已文档化 | 1045 |

## 头文件

- `ASL/Diagnostics/Activity.h`
- `ASL/Diagnostics/Benchmark.h`
- `ASL/Diagnostics/CodeAnalysis.h`
- `ASL/Diagnostics/CounterSnapshot.h`
- `ASL/Diagnostics/Debug.h`
- `ASL/Diagnostics/Diagnostics.h`
- `ASL/Diagnostics/DurationBuckets.h`
- `ASL/Diagnostics/EventLog.h`
- `ASL/Diagnostics/HeapSnapshot.h`
- `ASL/Diagnostics/HexDump.h`
- `ASL/Diagnostics/HistogramBucketIndex.h`
- `ASL/Diagnostics/HistogramKernels.h`
- `ASL/Diagnostics/LatencyHistogram.h`
- `ASL/Diagnostics/LogFieldValue.h`
- `ASL/Diagnostics/LogFormatKernels.h`
- `ASL/Diagnostics/LogLevelCode.h`
- `ASL/Diagnostics/LogLevelName.h`
- `ASL/Diagnostics/LogLevelParse.h`
- `ASL/Diagnostics/LogLinePrefix.h`
- `ASL/Diagnostics/LogRedactLite.h`
- `ASL/Diagnostics/LogRedaction.h`
- `ASL/Diagnostics/LogSampler.h`
- `ASL/Diagnostics/LogSeverity.h`
- `ASL/Diagnostics/LogTemplateHash.h`
- `ASL/Diagnostics/MetricDelta.h`
- `ASL/Diagnostics/MetricPerfKernels.h`
- `ASL/Diagnostics/MetricSummary.h`
- `ASL/Diagnostics/Metrics.h`
- `ASL/Diagnostics/PercentileFromSorted.h`
- `ASL/Diagnostics/PercentileRank.h`
- `ASL/Diagnostics/Process.h`
- `ASL/Diagnostics/PrometheusExporter.h`
- `ASL/Diagnostics/RateFromCounts.h`
- `ASL/Diagnostics/RollingMetricKernels.h`
- `ASL/Diagnostics/SampleSummary.h`
- `ASL/Diagnostics/SeverityThreshold.h`
- `ASL/Diagnostics/StackTrace.h`
- `ASL/Diagnostics/StatusSummary.h`
- `ASL/Diagnostics/Stopwatch.h`
- `ASL/Diagnostics/StopwatchKernels.h`
- `ASL/Diagnostics/TagFilter.h`
- `ASL/Diagnostics/TallyKernels.h`
- `ASL/Diagnostics/Trace.h`
- `ASL/Diagnostics/TraceIdFormat.h`
- `ASL/Diagnostics/Logging/Logging.h`
- `ASL/Diagnostics/Tracing/EventSource.h`
- `Extension/Diagnostics/HealthCheck.h`
- `Extension/Diagnostics/ProgressGroup.h`
- `Extension/Diagnostics/ProgressReporter.h`
- `Extension/Diagnostics/StopwatchScope.h`

## ASL/Diagnostics/Activity.h

#### `ActivityIdGenerator`（类型）

```cpp
class ActivityIdGenerator {
```

活动 id 的随机源：每线程一个实例，生成 id 不需要加锁

#### `ActivityIdGenerator::Random`（方法）

```cpp
static inline Runtime::Random& Random() noexcept
```

提供 `Random` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySpanId`（类型）

```cpp
class ActivitySpanId {
```

类型 `ActivitySpanId`：职责与用法见下列公开成员。

#### `ActivitySpanId::ActivitySpanId`（方法）

```cpp
ActivitySpanId() noexcept
```

提供 `ActivitySpanId` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySpanId::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

全零表示"无父级"

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySpanId::Bytes`（方法）

```cpp
const std::array<Byte, 8>& Bytes() const noexcept
```

提供 `Bytes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySpanId::ToHexString`（方法）

```cpp
String ToHexString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ActivitySpanId::Parse`（方法）

```cpp
static ActivitySpanId Parse(const String& text)
```

16 位十六进制串；非法长度或字符返回空 id

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ActivitySpanId::CreateId`（方法）

```cpp
static ActivitySpanId CreateId()
```

构造并返回 `CreateId` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySpanId::HexDigit`（方法）

```cpp
static int HexDigit(char character) noexcept
```

提供 `HexDigit` 相关的功能；具体语义见实现。

- 参数 `character`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySpanId::operator`（方法）

```cpp
bool operator==(const ActivitySpanId& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ActivitySpanId::operator`（方法）

```cpp
bool operator!=(const ActivitySpanId& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ActivityTraceId`（类型）

```cpp
class ActivityTraceId {
```

类型 `ActivityTraceId`：职责与用法见下列公开成员。

#### `ActivityTraceId::ActivityTraceId`（方法）

```cpp
ActivityTraceId() noexcept
```

提供 `ActivityTraceId` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivityTraceId::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ActivityTraceId::Bytes`（方法）

```cpp
const std::array<Byte, 16>& Bytes() const noexcept
```

提供 `Bytes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivityTraceId::ToHexString`（方法）

```cpp
String ToHexString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ActivityTraceId::Parse`（方法）

```cpp
static ActivityTraceId Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivityTraceId::CreateId`（方法）

```cpp
static ActivityTraceId CreateId()
```

构造并返回 `CreateId` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivityTraceId::operator`（方法）

```cpp
bool operator==(const ActivityTraceId& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ActivityTraceId::operator`（方法）

```cpp
bool operator!=(const ActivityTraceId& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ActivityStatusCode`（类型）

```cpp
enum class ActivityStatusCode : UInt8 {
```

类型 `ActivityStatusCode`：职责与用法见下列公开成员。

#### `Unset`（枚举值）

```cpp
Unset = 0
```

枚举值 `Unset`。

#### `Ok`（枚举值）

```cpp
Ok = 1
```

枚举值 `Ok`。

#### `Error`（枚举值）

```cpp
Error = 2
```

枚举值 `Error`。

#### `ActivityEvent`（类型）

```cpp
struct ActivityEvent {
```

类型 `ActivityEvent`：职责与用法见下列公开成员。

#### `ActivityEvent::Name`（字段）

```cpp
String Name
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `ActivityEvent::Timestamp`（字段）

```cpp
Time::DateTime Timestamp
```

保存 `Timestamp` 的状态；类型与取值范围见声明。

#### `ActivityEvent::Tags`（字段）

```cpp
Collections::Dictionary<String, String> Tags
```

保存 `Tags` 的状态；类型与取值范围见声明。

#### `ActivityEvent::ActivityEvent`（方法）

```cpp
ActivityEvent()
```

提供 `ActivityEvent` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivityEvent::ActivityEvent`（方法）

```cpp
explicit ActivityEvent(String name) : Name(std::move(name)) , Timestamp(Time::DateTime::UtcNow())
```

提供 `ActivityEvent` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity`（类型）

```cpp
class Activity {
```

类型 `Activity`：职责与用法见下列公开成员。

#### `Activity::Activity`（方法）

```cpp
Activity() noexcept : startTimeUtc(Time::DateTime::UtcNow()) , duration(Time::TimeSpan::Zero()) , recording(false) , stopped(false) , status(ActivityStatusCode::Unset) , previous(nullptr)
```

提供 `Activity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Activity`（方法）

```cpp
explicit Activity(String name, bool isRecording = false) : operationName(std::move(name)) , traceId(ActivityTraceId::CreateId()) , spanId(ActivitySpanId::CreateId()) , startTimeUtc(Time::DateTime::UtcNow()) , duration(Time::TimeSpan::Zero()) , recording(isRecording) , stopped(false) , status(Acti...
```

提供 `Activity` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `isRecording`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Activity`（方法）

```cpp
Activity(const Activity&)
```

构造 `Activity`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Activity&`。
#### `Activity::operator`（方法）

```cpp
Activity& operator=(const Activity&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Activity::~Activity`（方法）

```cpp
~Activity()
```

提供 `~Activity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::OperationName`（方法）

```cpp
const String& OperationName() const noexcept
```

提供 `OperationName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::TraceId`（方法）

```cpp
const ActivityTraceId& TraceId() const noexcept
```

输出 `TraceId` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::SetTraceId`（方法）

```cpp
void SetTraceId(const ActivityTraceId& value) noexcept
```

子活动继承父活动的 TraceId 时使用

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::SpanId`（方法）

```cpp
const ActivitySpanId& SpanId() const noexcept
```

提供 `SpanId` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::ParentSpanId`（方法）

```cpp
const ActivitySpanId& ParentSpanId() const noexcept
```

提供 `ParentSpanId` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::SetParentSpanId`（方法）

```cpp
void SetParentSpanId(const ActivitySpanId& value) noexcept
```

设置 `SetParentSpanId` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Id`（方法）

```cpp
String Id() const
```

W3C 形式的活动 id："00-<trace>-<span>-<flags>"

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::ParentId`（方法）

```cpp
const String& ParentId() const noexcept
```

父活动的 id（无父级时为空）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::SetParentId`（方法）

```cpp
void SetParentId(const String& value)
```

设置 `SetParentId` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::StartTimeUtc`（方法）

```cpp
Time::DateTime StartTimeUtc() const noexcept
```

提供 `StartTimeUtc` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Duration`（方法）

```cpp
Time::TimeSpan Duration() const noexcept
```

提供 `Duration` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::IsRecording`（方法）

```cpp
bool IsRecording() const noexcept
```

判断 `IsRecording` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Activity::HasStopped`（方法）

```cpp
bool HasStopped() const noexcept
```

判断当前对象是否具有 `HasStopped` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Activity::Status`（方法）

```cpp
ActivityStatusCode Status() const noexcept
```

提供 `Status` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::SetStatus`（方法）

```cpp
void SetStatus(ActivityStatusCode code, const String& description = String())
```

设置 `SetStatus` 对应的值；校验与副作用见实现。

- 参数 `code`：其类型与用途由方法签名决定。
- 参数 `description`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::StatusDescription`（方法）

```cpp
const String& StatusDescription() const noexcept
```

提供 `StatusDescription` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::SetTag`（方法）

```cpp
void SetTag(const String& key, const String& value)
```

设置 `SetTag` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Tags`（方法）

```cpp
const Collections::Dictionary<String, String>& Tags() const noexcept
```

提供 `Tags` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::AddEvent`（方法）

```cpp
void AddEvent(const ActivityEvent& activityEvent)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `activityEvent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Events`（方法）

```cpp
const Collections::List<ActivityEvent>& Events() const noexcept
```

提供 `Events` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Start`（方法）

```cpp
Activity* Start()
```

设为当前活动，返回自身便于链式调用

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Stop`（方法）

```cpp
void Stop()
```

结束并出栈；重复调用安全

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::Current`（方法）

```cpp
static Activity* Current() noexcept
```

当前线程的活动（无则 nullptr）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::SetCurrent`（方法）

```cpp
static void SetCurrent(Activity* activity) noexcept
```

显式设置当前活动（跨线程传递时用）

- 参数 `activity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activity::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ActivityScope`（类型）

```cpp
class ActivityScope {
```

RAII 包装：离开作用域自动 Stop，异常路径也安全

#### `ActivityScope::ActivityScope`（方法）

```cpp
explicit ActivityScope(Activity* target) noexcept : activity(target)
```

提供 `ActivityScope` 相关的功能；具体语义见实现。

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivityScope::~ActivityScope`（方法）

```cpp
~ActivityScope()
```

提供 `~ActivityScope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivityScope::ActivityScope`（方法）

```cpp
ActivityScope(const ActivityScope&)
```

构造 `ActivityScope`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ActivityScope&`。
#### `ActivityScope::operator`（方法）

```cpp
ActivityScope& operator=(const ActivityScope&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ActivityScope::Get`（方法）

```cpp
Activity* Get() const noexcept
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ActivitySource`（类型）

```cpp
class ActivitySource {
```

类型 `ActivitySource`：职责与用法见下列公开成员。

#### `ActivitySource::ActivitySource`（方法）

```cpp
explicit ActivitySource(String name, String version = String("1.0.0"), bool isRecording = true) : sourceName(std::move(name)) , sourceVersion(std::move(version)) , recording(isRecording)
```

提供 `ActivitySource` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `version`：其类型与用途由方法签名决定。
- 参数 `isRecording`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySource::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySource::Version`（方法）

```cpp
const String& Version() const noexcept
```

提供 `Version` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActivitySource::HasListeners`（方法）

```cpp
bool HasListeners() const noexcept
```

判断当前对象是否具有 `HasListeners` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ActivitySource::StartActivity`（方法）

```cpp
Activity* StartActivity(const String& operationName)
```

创建活动：自动继承当前活动的 TraceId 与 SpanId 作为父级

- 参数 `operationName`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ActivitySource::StopActivity`（方法）

```cpp
void StopActivity(Activity* activity)
```

提供 `StopActivity` 相关的功能；具体语义见实现。

- 参数 `activity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Diagnostics/Benchmark.h

#### `BenchmarkResult`（类型）

```cpp
struct BenchmarkResult {
```

基准用例的统计结果。

#### `BenchmarkResult::Name`（字段）

```cpp
String Name
```

用例名。

#### `BenchmarkResult::IterationsPerBatch`（字段）

```cpp
SizeType IterationsPerBatch
```

每批迭代数。

#### `BenchmarkResult::Batches`（字段）

```cpp
SizeType Batches
```

实际批数。

#### `BenchmarkResult::MedianNanoseconds`（字段）

```cpp
double MedianNanoseconds = 0.0
```

批均值的中位数（纳秒 / 次调用）。

#### `BenchmarkResult::MeanNanoseconds`（字段）

```cpp
double MeanNanoseconds = 0.0
```

批均值的均值。

#### `BenchmarkResult::MinNanoseconds`（字段）

```cpp
double MinNanoseconds = 0.0
```

批均值最小值。

#### `BenchmarkResult::MaxNanoseconds`（字段）

```cpp
double MaxNanoseconds = 0.0
```

批均值最大值。

#### `BenchmarkResult::P95Nanoseconds`（字段）

```cpp
double P95Nanoseconds = 0.0
```

95 分位批均值。

#### `BenchmarkResult::StandardDeviation`（字段）

```cpp
double StandardDeviation = 0.0
```

标准差（批均值）。

#### `BenchmarkResult::OperationsPerSecond`（字段）

```cpp
double OperationsPerSecond = 0.0
```

按中位数折算的每秒调用次数。

#### `BenchmarkOptions`（类型）

```cpp
struct BenchmarkOptions {
```

基准选项。

#### `BenchmarkOptions::WarmupIterations`（字段）

```cpp
SizeType WarmupIterations = 64
```

预热迭代数（不计入统计）。

#### `BenchmarkOptions::IterationsPerBatch`（字段）

```cpp
SizeType IterationsPerBatch = 256
```

每批迭代数。

#### `BenchmarkOptions::Batches`（字段）

```cpp
SizeType Batches = 12
```

批数（决定统计样本量）。

#### `BenchmarkRunner`（类型）

```cpp
class BenchmarkRunner final {
```

基准执行器。

#### `BenchmarkRunner::BenchmarkRunner`（方法）

```cpp
BenchmarkRunner()
```

禁用实例化，运行入口是静态函数。

#### `BenchmarkRunner::Run`（方法）

```cpp
static BenchmarkResult Run(const StringView& name, TCallback callback, const BenchmarkOptions& options = BenchmarkOptions())
```

运行一个基准用例。fn(iterationIndex) 会被反复调用。

- 参数 `name`：用例名。
- 参数 `callback`：被测操作。
- 参数 `options`：选项。
- 类型参数 `TCallback`：可调用对象（接受 SizeType 迭代下标）。
- 返回：统计结果。
#### `BenchmarkRunner::Speedup`（方法）

```cpp
static double Speedup(const BenchmarkResult& baseline, const BenchmarkResult& candidate) noexcept
```

对照两个用例：返回 faster 相对 slower 的加速比（≥1）。

- 参数 `baseline`：基准用例结果。
- 参数 `candidate`：候选用例结果。
- 返回：加速比（baseline.Median / candidate.Median）。
#### `BenchmarkRunner::LoHexDigit`（方法）

```cpp
static char LoHexDigit(UInt8 value) noexcept
```

查表取 4 位值的十六进制小写字符。

- 参数 `value`：低 4 位有效的值。
- 返回：对应十六进制字符。
#### `BenchmarkRunner::FromHexDigit`（方法）

```cpp
static UInt8 FromHexDigit(char value) noexcept
```

十六进制字符转 4 位值；非法字符返回 255。

- 参数 `value`：十六进制字符。
- 返回：0 到 15 的值或 255。
#### `BenchmarkRunner::DecimalDigits`（方法）

```cpp
static SizeType DecimalDigits(UInt64 value) noexcept
```

分支友好的十进制位数计算（按 10 的幂二分）。

- 参数 `value`：无符号整数。
- 返回：十进制位数，0 返回 1。
#### `BenchmarkRunner::WriteDecimal`（方法）

```cpp
static SizeType WriteDecimal(UInt64 value, char* output, SizeType capacity) noexcept
```

把无符号整数写成十进制字节序列（不写结尾空字符）。

- 参数 `value`：无符号整数。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：缓冲区容量。
- 返回：实际写入字符数；容量不足返回 0。
#### `BenchmarkRunner::ParseDecimalPrefix`（方法）

```cpp
static SizeType ParseDecimalPrefix(const char* text, SizeType length, UInt64& value) noexcept
```

解析十进制数字前缀，遇到非数字停止。

- 参数 `text`：输入文本。
- 参数 `length`：输入长度。
- 参数 `value`：输出数值。
- 返回：消费的字符数。
## ASL/Diagnostics/CodeAnalysis.h

#### `AllowNullAttribute`（类型）

```cpp
struct AllowNullAttribute {
```

参数可以为 null（即使类型本身不允许）

#### `AllowNullAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "AllowNull"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `DisallowNullAttribute`（类型）

```cpp
struct DisallowNullAttribute {
```

参数不可以为 null（即使类型本身允许）

#### `DisallowNullAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "DisallowNull"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `MaybeNullAttribute`（类型）

```cpp
struct MaybeNullAttribute {
```

返回值可能为 null

#### `MaybeNullAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "MaybeNull"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `NotNullAttribute`（类型）

```cpp
struct NotNullAttribute {
```

返回值一定不为 null

#### `NotNullAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "NotNull"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `MaybeNullWhenAttribute`（类型）

```cpp
struct MaybeNullWhenAttribute {
```

当方法返回指定布尔值时，返回值可能为 null

#### `MaybeNullWhenAttribute::ReturnValue`（字段）

```cpp
bool ReturnValue
```

保存 `ReturnValue` 的状态；类型与取值范围见声明。

#### `MaybeNullWhenAttribute::MaybeNullWhenAttribute`（方法）

```cpp
explicit constexpr MaybeNullWhenAttribute(bool returnValue) noexcept : ReturnValue(returnValue)
```

提供 `MaybeNullWhenAttribute` 相关的功能；具体语义见实现。

- 参数 `returnValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MaybeNullWhenAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "MaybeNullWhen"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `NotNullWhenAttribute`（类型）

```cpp
struct NotNullWhenAttribute {
```

当方法返回指定布尔值时，返回值一定不为 null（TryGet 模式的常用标注）

#### `NotNullWhenAttribute::ReturnValue`（字段）

```cpp
bool ReturnValue
```

保存 `ReturnValue` 的状态；类型与取值范围见声明。

#### `NotNullWhenAttribute::NotNullWhenAttribute`（方法）

```cpp
explicit constexpr NotNullWhenAttribute(bool returnValue) noexcept : ReturnValue(returnValue)
```

提供 `NotNullWhenAttribute` 相关的功能；具体语义见实现。

- 参数 `returnValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NotNullWhenAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "NotNullWhen"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `NotNullIfNotNullAttribute`（类型）

```cpp
struct NotNullIfNotNullAttribute {
```

当指定参数不为 null 时，返回值也不为 null

#### `NotNullIfNotNullAttribute::ParameterName`（字段）

```cpp
const char* ParameterName
```

保存 `ParameterName` 的状态；类型与取值范围见声明。

#### `NotNullIfNotNullAttribute::NotNullIfNotNullAttribute`（方法）

```cpp
explicit constexpr NotNullIfNotNullAttribute(const char* name) noexcept : ParameterName(name)
```

提供 `NotNullIfNotNullAttribute` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NotNullIfNotNullAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "NotNullIfNotNull"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `DoesNotReturnAttribute`（类型）

```cpp
struct DoesNotReturnAttribute {
```

方法不会正常返回（总是抛异常或终止进程）

#### `DoesNotReturnAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "DoesNotReturn"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `DoesNotReturnIfAttribute`（类型）

```cpp
struct DoesNotReturnIfAttribute {
```

当条件为指定值时，方法不会正常返回

#### `DoesNotReturnIfAttribute::ParameterValue`（字段）

```cpp
bool ParameterValue
```

保存 `ParameterValue` 的状态；类型与取值范围见声明。

#### `DoesNotReturnIfAttribute::DoesNotReturnIfAttribute`（方法）

```cpp
explicit constexpr DoesNotReturnIfAttribute(bool value) noexcept : ParameterValue(value)
```

提供 `DoesNotReturnIfAttribute` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DoesNotReturnIfAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "DoesNotReturnIf"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `MemberNotNullAttribute`（类型）

```cpp
struct MemberNotNullAttribute {
```

方法成功返回后，列出的成员一定不为 null

#### `MemberNotNullAttribute::Member`（字段）

```cpp
const char* Member
```

保存 `Member` 的状态；类型与取值范围见声明。

#### `MemberNotNullAttribute::MemberNotNullAttribute`（方法）

```cpp
explicit constexpr MemberNotNullAttribute(const char* member) noexcept : Member(member)
```

提供 `MemberNotNullAttribute` 相关的功能；具体语义见实现。

- 参数 `member`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemberNotNullAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "MemberNotNull"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `MemberNotNullWhenAttribute`（类型）

```cpp
struct MemberNotNullWhenAttribute {
```

当返回值等于指定布尔值时，列出的成员不为 null

#### `MemberNotNullWhenAttribute::ReturnValue`（字段）

```cpp
bool ReturnValue
```

保存 `ReturnValue` 的状态；类型与取值范围见声明。

#### `MemberNotNullWhenAttribute::Member`（字段）

```cpp
const char* Member
```

保存 `Member` 的状态；类型与取值范围见声明。

#### `MemberNotNullWhenAttribute::MemberNotNullWhenAttribute`（方法）

```cpp
constexpr MemberNotNullWhenAttribute(bool returnValue, const char* member) noexcept : ReturnValue(returnValue) , Member(member)
```

提供 `MemberNotNullWhenAttribute` 相关的功能；具体语义见实现。

- 参数 `returnValue`：其类型与用途由方法签名决定。
- 参数 `member`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemberNotNullWhenAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "MemberNotNullWhen"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `StringSyntaxAttribute`（类型）

```cpp
struct StringSyntaxAttribute {
```

字符串参数的语法（例如 "regex"、"json"、"uri"）

#### `StringSyntaxAttribute::Syntax`（字段）

```cpp
const char* Syntax
```

保存 `Syntax` 的状态；类型与取值范围见声明。

#### `StringSyntaxAttribute::StringSyntaxAttribute`（方法）

```cpp
explicit constexpr StringSyntaxAttribute(const char* syntax) noexcept : Syntax(syntax)
```

提供 `StringSyntaxAttribute` 相关的功能；具体语义见实现。

- 参数 `syntax`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringSyntaxAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "StringSyntax"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `DynamicallyAccessedMembersAttribute`（类型）

```cpp
struct DynamicallyAccessedMembersAttribute {
```

裁剪（trimming）标注：说明会通过反射访问哪些成员

#### `DynamicallyAccessedMembersAttribute::MemberTypes`（字段）

```cpp
UInt32 MemberTypes
```

保存 `MemberTypes` 的状态；类型与取值范围见声明。

#### `DynamicallyAccessedMembersAttribute::DynamicallyAccessedMembersAttribute`（方法）

```cpp
explicit constexpr DynamicallyAccessedMembersAttribute(UInt32 types) noexcept : MemberTypes(types)
```

提供 `DynamicallyAccessedMembersAttribute` 相关的功能；具体语义见实现。

- 参数 `types`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DynamicallyAccessedMembersAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "DynamicallyAccessedMembers"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `SuppressMessageAttribute`（类型）

```cpp
struct SuppressMessageAttribute {
```

抑制某条静态分析警告（只作用于声明处）

#### `SuppressMessageAttribute::Category`（字段）

```cpp
const char* Category
```

保存 `Category` 的状态；类型与取值范围见声明。

#### `SuppressMessageAttribute::CheckId`（字段）

```cpp
const char* CheckId
```

保存 `CheckId` 的状态；类型与取值范围见声明。

#### `SuppressMessageAttribute::SuppressMessageAttribute`（方法）

```cpp
constexpr SuppressMessageAttribute(const char* category, const char* checkId) noexcept : Category(category) , CheckId(checkId)
```

提供 `SuppressMessageAttribute` 相关的功能；具体语义见实现。

- 参数 `category`：其类型与用途由方法签名决定。
- 参数 `checkId`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SuppressMessageAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "SuppressMessage"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `UnconditionalSuppressMessageAttribute`（类型）

```cpp
struct UnconditionalSuppressMessageAttribute {
```

无条件抑制（不参与全局抑制列表）

#### `UnconditionalSuppressMessageAttribute::Category`（字段）

```cpp
const char* Category
```

保存 `Category` 的状态；类型与取值范围见声明。

#### `UnconditionalSuppressMessageAttribute::CheckId`（字段）

```cpp
const char* CheckId
```

保存 `CheckId` 的状态；类型与取值范围见声明。

#### `UnconditionalSuppressMessageAttribute::UnconditionalSuppressMessageAttribute`（方法）

```cpp
constexpr UnconditionalSuppressMessageAttribute(const char* category, const char* checkId) noexcept : Category(category) , CheckId(checkId)
```

构造 `UnconditionalSuppressMessageAttribute`：按参数初始化实例。

- 参数 `category`：输入参数 `category`。
- 参数 `checkId`：输入参数 `checkId`。
#### `UnconditionalSuppressMessageAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "UnconditionalSuppressMessage"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `ExcludeFromCodeCoverageAttribute`（类型）

```cpp
struct ExcludeFromCodeCoverageAttribute {
```

不纳入代码覆盖率统计

#### `ExcludeFromCodeCoverageAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "ExcludeFromCodeCoverage"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `ExperimentalAttribute`（类型）

```cpp
struct ExperimentalAttribute {
```

实验性 API：调用方需显式接受可能变更的风险

#### `ExperimentalAttribute::DiagnosticId`（字段）

```cpp
const char* DiagnosticId
```

保存 `DiagnosticId` 的状态；类型与取值范围见声明。

#### `ExperimentalAttribute::Message`（字段）

```cpp
const char* Message
```

保存 `Message` 的状态；类型与取值范围见声明。

#### `ExperimentalAttribute::ExperimentalAttribute`（方法）

```cpp
constexpr ExperimentalAttribute(const char* diagnosticId, const char* message) noexcept : DiagnosticId(diagnosticId) , Message(message)
```

提供 `ExperimentalAttribute` 相关的功能；具体语义见实现。

- 参数 `diagnosticId`：其类型与用途由方法签名决定。
- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExperimentalAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "Experimental"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `RequiresUnreferencedCodeAttribute`（类型）

```cpp
struct RequiresUnreferencedCodeAttribute {
```

依赖反射/动态代码，裁剪后可能失效

#### `RequiresUnreferencedCodeAttribute::Message`（字段）

```cpp
const char* Message
```

保存 `Message` 的状态；类型与取值范围见声明。

#### `RequiresUnreferencedCodeAttribute::RequiresUnreferencedCodeAttribute`（方法）

```cpp
explicit constexpr RequiresUnreferencedCodeAttribute(const char* message) noexcept : Message(message)
```

提供 `RequiresUnreferencedCodeAttribute` 相关的功能；具体语义见实现。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RequiresUnreferencedCodeAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "RequiresUnreferencedCode"
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `SetsRequiredMembersAttribute`（类型）

```cpp
struct SetsRequiredMembersAttribute {
```

构造函数会设置 required 成员

#### `SetsRequiredMembersAttribute::Name`（字段）

```cpp
static constexpr const char* Name = "SetsRequiredMembers"
```

保存 `Name` 的状态；类型与取值范围见声明。

## ASL/Diagnostics/CounterSnapshot.h

#### `CounterSnapshot`（类型）

```cpp
class CounterSnapshot final {
```

计数器快照工具。

#### `CounterSnapshot::CounterSnapshot`（方法）

```cpp
CounterSnapshot()
```

构造零计数。

#### `CounterSnapshot::Add`（方法）

```cpp
void Add(UInt64 amount) noexcept
```

累加计数。

- 参数 `amount`：增量。
#### `CounterSnapshot::Total`（方法）

```cpp
UInt64 Total() const noexcept
```

读取累计值。

- 返回：累计值。
#### `CounterSnapshot::TakeDelta`（方法）

```cpp
UInt64 TakeDelta() noexcept
```

取自上快照后的增量并更新快照。

- 返回：增量值。
#### `CounterSnapshot::Reset`（方法）

```cpp
void Reset() noexcept
```

清零累计与快照。

## ASL/Diagnostics/Debug.h

#### `EmitDebugText`（方法）

```cpp
inline void EmitDebugText(const char* text, SizeType length, bool toError) noexcept
```

把明文送到平台调试器（Windows）与标准错误（所有平台）

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `toError`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EmitIndent`（方法）

```cpp
inline void EmitIndent(int level) noexcept
```

缩进前缀：每个层级两个空格

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debugger`（类型）

```cpp
class Debugger {
```

类型 `Debugger`：职责与用法见下列公开成员。

#### `Debugger::IsAttached`（方法）

```cpp
static bool IsAttached() noexcept
```

当前进程是否被调试器附加

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debugger::Break`（方法）

```cpp
static void Break() noexcept
```

触发断点；没有调试器时在 Windows 上会转入异常处理

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debugger::Launch`（方法）

```cpp
static bool Launch() noexcept
```

.NET 的 Debugger.Launch 在这里没有跨平台等价物，固定返回 false

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debugger::IsLogging`（方法）

```cpp
static bool IsLogging() noexcept
```

判断 `IsLogging` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Debugger::Log`（方法）

```cpp
static void Log(int level, const char* category, const char* message) noexcept
```

输出 `Log` 对应的日志级别消息。

- 参数 `level`：其类型与用途由方法签名决定。
- 参数 `category`：其类型与用途由方法签名决定。
- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug`（类型）

```cpp
class Debug final {
```

类型 `Debug`：职责与用法见下列公开成员。

#### `Debug::AutoFlush`（方法）

```cpp
static bool AutoFlush() noexcept
```

提供 `AutoFlush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::SetAutoFlush`（方法）

```cpp
static void SetAutoFlush(bool value) noexcept
```

设置 `SetAutoFlush` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::IndentLevel`（方法）

```cpp
static int IndentLevel() noexcept
```

提供 `IndentLevel` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::SetIndentLevel`（方法）

```cpp
static void SetIndentLevel(int level) noexcept
```

设置 `SetIndentLevel` 对应的值；校验与副作用见实现。

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::Indent`（方法）

```cpp
static void Indent() noexcept
```

提供 `Indent` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::Unindent`（方法）

```cpp
static void Unindent() noexcept
```

提供 `Unindent` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::Write`（方法）

```cpp
static void Write(const String& message) noexcept
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::Write`（方法）

```cpp
static void Write(const char* message) noexcept
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::WriteLine`（方法）

```cpp
static void WriteLine() noexcept
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::WriteLine`（方法）

```cpp
static void WriteLine(const String& message) noexcept
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::WriteLine`（方法）

```cpp
static void WriteLine(const char* message) noexcept
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::Assert`（方法）

```cpp
static void Assert(bool condition, const String& message) noexcept
```

断言：仅在 ASL_DEBUG=1 时求值并可能中断

- 参数 `condition`：其类型与用途由方法签名决定。
- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::Assert`（方法）

```cpp
static void Assert(bool condition, const char* message) noexcept
```

提供 `Assert` 相关的功能；具体语义见实现。

- 参数 `condition`：其类型与用途由方法签名决定。
- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::Fail`（方法）

```cpp
static void Fail(const String& message) noexcept
```

无条件失败（对应 Debug.Fail）

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::Flush`（方法）

```cpp
static void Flush() noexcept
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Debug::PrintSeparator`（方法）

```cpp
static void PrintSeparator(char character = '-', int width = 60) noexcept
```

打印分隔线，常用于把一段输出框起来

- 参数 `character`：其类型与用途由方法签名决定。
- 参数 `width`：宽度（元素或像素列数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Diagnostics/Diagnostics.h

#### `EmaMeter`（类型）

```cpp
class EmaMeter final {
```

指数滑动平均计量器（非线程安全，适合单线程统计热点）。

#### `EmaMeter::EmaMeter`（方法）

```cpp
explicit EmaMeter(Float64 alpha = 0.2) noexcept : alpha_(ClampAlpha(alpha))
```

用平滑系数构造计量器。

- 参数 `alpha`：平滑系数（0..1，越大约束越弱；越界被钳制）。
#### `EmaMeter::Reset`（方法）

```cpp
void Reset() noexcept
```

清空计数与均值，回到未采样状态。

#### `EmaMeter::Update`（方法）

```cpp
void Update(Float64 sample) noexcept
```

加入一个样本；首个样本直接作为初值。

- 参数 `sample`：样本值。
#### `EmaMeter::IsPrimed`（方法）

```cpp
bool IsPrimed() const noexcept
```

是否已采样至少一次。

- 返回：已采样返回 true。
#### `EmaMeter::Value`（方法）

```cpp
Float64 Value() const noexcept
```

当前指数平均。

- 返回：均值；未采样时为 0。
#### `EmaMeter::Count`（方法）

```cpp
SizeType Count() const noexcept
```

累计样本数。

- 返回：样本总数。
#### `EmaMeter::Alpha`（方法）

```cpp
Float64 Alpha() const noexcept
```

当前平滑系数。

- 返回：0..1 之间的系数。
#### `EmaMeter::SetAlpha`（方法）

```cpp
void SetAlpha(Float64 alpha) noexcept
```

修改平滑系数。

- 参数 `alpha`：新系数，越界被钳制到 0..1。
#### `EmaMeter::Step`（方法）

```cpp
static Float64 Step(Float64 current, Float64 sample, Float64 alpha) noexcept
```

纯函数形式推进一次均值。

- 参数 `current`：当前均值。
- 参数 `sample`：新样本。
- 参数 `alpha`：平滑系数（越界被钳制）。
- 返回：更新后的均值。
#### `EmaMeter::Mix64`（方法）

```cpp
static UInt64 Mix64(UInt64 value) noexcept
```

Murmur3 64 位雪崩混合（无分支、无随机访问）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `EmaMeter::Mix32`（方法）

```cpp
static UInt64 Mix32(UInt32 value) noexcept
```

32 位整数扩位混合（低位分辨率友好）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `EmaMeter::CombineHash`（方法）

```cpp
static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
```

顺序敏感哈希组合（黄金比例混合）。

- 参数 `seed`：已有哈希。
- 参数 `value`：待混入的值。
- 返回：组合后的哈希。
#### `EmaMeter::HashBytesLite`（方法）

```cpp
static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
```

短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：可选种子。
- 返回：64 位指纹；空输入返回种子混合值。
#### `EmaMeter::HashStringLite`（方法）

```cpp
static UInt64 HashStringLite(const char* text) noexcept
```

以空字符结尾字符串的快速指纹。

- 参数 `text`：输入 C 字符串，可为 nullptr。
- 返回：64 位指纹。
#### `ThroughputStats`（类型）

```cpp
class ThroughputStats final {
```

绑定外部数组的滑动窗口数值统计器。

#### `ThroughputStats::ThroughputStats`（方法）

```cpp
ThroughputStats() noexcept
```

构造未绑定的空统计器。

#### `ThroughputStats::Bind`（方法）

```cpp
bool Bind(UInt64* samples, SizeType capacity) noexcept
```

绑定样本数组并清空统计。

- 参数 `samples`：UInt64 样本数组。
- 参数 `capacity`：窗口容量。
- 返回：参数合法返回 true。
#### `ThroughputStats::Clear`（方法）

```cpp
void Clear() noexcept
```

清空窗口与累计和。

#### `ThroughputStats::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前窗口样本数。

- 返回：不超过容量的样本数。
#### `ThroughputStats::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

窗口容量。

- 返回：绑定容量；未绑定为 0。
#### `ThroughputStats::Add`（方法）

```cpp
bool Add(UInt64 value) noexcept
```

加入一个样本，满窗口时覆盖最旧样本。

- 参数 `value`：样本值。
- 返回：未绑定返回 false；成功返回 true。
#### `ThroughputStats::Sum`（方法）

```cpp
UInt64 Sum() const noexcept
```

窗口内所有样本之和（UInt64 自然回绕）。

- 返回：累加和。
#### `ThroughputStats::Min`（方法）

```cpp
bool Min(UInt64& value) const noexcept
```

窗口最小值。

- 参数 `value`：成功时写入最小值。
- 返回：窗口非空返回 true。
#### `ThroughputStats::Max`（方法）

```cpp
bool Max(UInt64& value) const noexcept
```

窗口最大值。

- 参数 `value`：成功时写入最大值。
- 返回：窗口非空返回 true。
#### `ThroughputStats::Average`（方法）

```cpp
bool Average(double& value) const noexcept
```

计算窗口均值。

- 参数 `value`：成功时写入均值。
- 返回：窗口非空返回 true。
#### `ThroughputStats::ExtractBits`（方法）

```cpp
static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
```

从 64 位字中提取任意位段；width 为 0 返回 0。

- 参数 `value`：源字。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：提取的位段值。
#### `ThroughputStats::InsertBits`（方法）

```cpp
static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
```

把位段写入目标字的指定位置（先清零再写入）。

- 参数 `target`：目标字。
- 参数 `field`：待写入位段。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：更新后的字。
#### `ThroughputStats::BitLength`（方法）

```cpp
static SizeType BitLength(UInt64 value) noexcept
```

整数最高置位位置加一（0 返回 0）。

- 参数 `value`：输入无符号整数。
- 返回：有效二进制位数。
#### `ThroughputStats::RoundUpPow2`（方法）

```cpp
static UInt64 RoundUpPow2(UInt64 value) noexcept
```

向上取整到 2 的幂（不超过 2 的 63 次方）。

- 参数 `value`：输入整数。
- 返回：不小于输入的最小 2 的幂。
#### `ThroughputStats::AlignDown`（方法）

```cpp
static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
```

按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。

- 参数 `value`：输入值。
- 参数 `alignment`：对齐粒度。
- 返回：对齐后的值。
#### `Ewma`（类型）

```cpp
class Ewma final {
```

指数加权移动平均（单状态更新，无分配）。

- 说明：更新式 y += alpha * (x - y) 在 alpha 较小时数值稳定， 且只需一次乘加；另给出由"半衰期样本数"换算 alpha 的辅助函数。
#### `Ewma::Ewma`（方法）

```cpp
Ewma()
```

静态类，禁止实例化。

#### `Ewma::Update`（方法）

```cpp
static double Update(double& state, double sample, double alpha) noexcept
```

更新一次。

- 参数 `state`：当前平均值（就地更新）。
- 参数 `sample`：新样本。
- 参数 `alpha`：平滑系数 (0,1]。
- 返回：更新后的平均值。
#### `Ewma::UpdateAll`（方法）

```cpp
static double UpdateAll(double& state, const double* samples, SizeType count, double alpha) noexcept
```

批量更新。

- 参数 `state`：当前平均值。
- 参数 `samples`：样本数组。
- 参数 `count`：样本数。
- 参数 `alpha`：平滑系数。
- 返回：更新后的平均值。
#### `Ewma::AlphaForSpan`（方法）

```cpp
static double AlphaForSpan(double span) noexcept
```

按等效窗口长度换算 alpha。

- 参数 `span`：等效窗口样本数。
- 返回：alpha = 2/(span+1)；非法输入返回 1。
#### `Ewma::Seed`（方法）

```cpp
static double Seed(const double* samples, SizeType count) noexcept
```

预热：直接用前 n 个样本的算术平均作为初值。

- 参数 `samples`：样本数组。
- 参数 `count`：样本数。
- 返回：初值；空数组返回 0。
#### `Ewma::HammingDistance`（方法）

```cpp
static SizeType HammingDistance(UInt64 left, UInt64 right) noexcept
```

两个 64 位字的汉明距离（SWAR 位计数）。

- 参数 `left`：左侧字。
- 参数 `right`：右侧字。
- 返回：不同位的个数。
#### `Ewma::JaccardBits`（方法）

```cpp
static double JaccardBits(UInt64 left, UInt64 right) noexcept
```

两个位集的 Jaccard 相似度（交集除以并集）。

- 参数 `left`：左侧位集。
- 参数 `right`：右侧位集。
- 返回：0 到 1 的相似度。
#### `Ewma::BoundedLevenshteinLite`（方法）

```cpp
static SizeType BoundedLevenshteinLite(const char* first, SizeType firstLength, const char* second, SizeType secondLength, SizeType limit) noexcept
```

带上限截断的编辑距离（第二串不超过 64 字符，超过上限返回 limit + 1）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度，须不大于 64。
- 参数 `limit`：距离上限。
- 返回：编辑距离；超过上限或未支持长度返回 limit + 1。
#### `Ewma::ApproxSimilarity`（方法）

```cpp
static double ApproxSimilarity(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

基于字节直方图的近似相似度（允许精度损失，线性时间）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：0 到 1 的相似度。
#### `Ewma::CommonPrefixLength`（方法）

```cpp
static SizeType CommonPrefixLength(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

公共前缀长度（每次比较 8 字节块的快速路径）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：公共前缀字符数。
#### `SampleDown`（类型）

```cpp
class SampleDown final {
```

等间隔抽样（保留首尾）。

- 说明：指标序列降采样时最关心趋势与端点；这里用定点步长 （累加而不是每步乘法）选出近似等距的下标，并保证最后一个样本入选。
#### `SampleDown::SampleDown`（方法）

```cpp
SampleDown()
```

静态类，禁止实例化。

#### `SampleDown::Sample`（方法）

```cpp
static SizeType Sample(const Int32* values, SizeType count, Int32* output, SizeType capacity) noexcept
```

抽样到输出数组。

- 参数 `values`：输入序列。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组。
- 参数 `capacity`：输出容量。
- 返回：写入的样本数。
#### `SampleDown::SourceIndex`（方法）

```cpp
static SizeType SourceIndex(SizeType count, SizeType sampleCount, SizeType index) noexcept
```

取指定比例的抽样下标。

- 参数 `count`：元素个数。
- 参数 `sampleCount`：希望样本数。
- 参数 `index`：第 index 个样本的原始下标。
- 返回：调整后的样本数。
#### `SampleDown::Mean`（方法）

```cpp
static double Mean(const Int32* values, SizeType count) noexcept
```

计算平均值（抽样后比较趋势时使用）。

- 参数 `values`：序列。
- 参数 `count`：元素个数。
- 返回：平均值；空序列返回 0。
## ASL/Diagnostics/DurationBuckets.h

#### `DurationBuckets`（类型）

```cpp
class DurationBuckets final {
```

耗时对数量化直方图工具。

#### `DurationBuckets::DurationBuckets`（方法）

```cpp
DurationBuckets()
```

静态类，禁止实例化。

#### `DurationBuckets::Histogram`（类型）

```cpp
struct Histogram {
```

32 桶耗时直方图。

#### `DurationBuckets::Histogram::Buckets`（字段）

```cpp
UInt32 Buckets[32] = {}
```

各桶计数（下标 0 为零耗时，1-31 为二进制量级，32 归入 31）。

#### `DurationBuckets::BucketOf`（方法）

```cpp
static UInt32 BucketOf(UInt64 durationMicros) noexcept
```

计算耗时所属的对数量级桶。

- 参数 `durationMicros`：耗时微秒。
- 返回：桶下标（0-31）。
#### `DurationBuckets::Build`（方法）

```cpp
static SizeType Build(const UInt64* durations, SizeType count, Histogram& histogram) noexcept
```

累计耗时样本到直方图。

- 参数 `durations`：耗时数组。
- 参数 `count`：样本数量。
- 参数 `histogram`：输出直方图（先清零）。
- 返回：输出样本数。
#### `DurationBuckets::UpperBound`（方法）

```cpp
static UInt64 UpperBound(UInt32 bucket) noexcept
```

返回桶上界（含）。

- 参数 `bucket`：桶下标。
- 返回：上界微秒；桶 31 返回最大值。
#### `DurationBuckets::LowerBound`（方法）

```cpp
static UInt64 LowerBound(UInt32 bucket) noexcept
```

返回桶下界（含）。

- 参数 `bucket`：桶下标。
- 返回：下界微秒；桶 0 返回 0。
#### `DurationBuckets::TotalCount`（方法）

```cpp
static SizeType TotalCount(const Histogram& histogram) noexcept
```

统计直方图样本总数。

- 参数 `histogram`：直方图。
- 返回：样本总数。
## ASL/Diagnostics/EventLog.h

#### `EventLogEntryType`（类型）

```cpp
enum class EventLogEntryType : UInt16 {
```

类型 `EventLogEntryType`：职责与用法见下列公开成员。

#### `Error`（枚举值）

```cpp
Error = EVENTLOG_ERROR_TYPE
```

枚举值 `Error`。

#### `Warning`（枚举值）

```cpp
Warning = EVENTLOG_WARNING_TYPE
```

枚举值 `Warning`。

#### `Information`（枚举值）

```cpp
Information = EVENTLOG_INFORMATION_TYPE
```

枚举值 `Information`。

#### `SuccessAudit`（枚举值）

```cpp
SuccessAudit = EVENTLOG_AUDIT_SUCCESS
```

枚举值 `SuccessAudit`。

#### `FailureAudit`（枚举值）

```cpp
FailureAudit = EVENTLOG_AUDIT_FAILURE
```

枚举值 `FailureAudit`。

#### `EventLogEntry`（类型）

```cpp
struct EventLogEntry {
```

一条日志记录（对应 .NET 的 EventLogEntry）

#### `EventLogEntry::EventId`（字段）

```cpp
UInt32 EventId
```

保存 `EventId` 的状态；类型与取值范围见声明。

#### `EventLogEntry::EntryType`（字段）

```cpp
EventLogEntryType EntryType = EventLogEntryType::Information
```

保存 `EntryType` 的状态；类型与取值范围见声明。

#### `EventLogEntry::Category`（字段）

```cpp
UInt16 Category
```

保存 `Category` 的状态；类型与取值范围见声明。

#### `EventLogEntry::TimeGenerated`（字段）

```cpp
Time::DateTime TimeGenerated
```

保存 `TimeGenerated` 的状态；类型与取值范围见声明。

#### `EventLogEntry::Source`（字段）

```cpp
String Source
```

保存 `Source` 的状态；类型与取值范围见声明。

#### `EventLogEntry::Message`（字段）

```cpp
String Message
```

保存 `Message` 的状态；类型与取值范围见声明。

#### `EventLog`（类型）

```cpp
class EventLog {
```

类型 `EventLog`：职责与用法见下列公开成员。

#### `EventLog::EventLog`（方法）

```cpp
EventLog()
```

提供 `EventLog` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::EventLog`（方法）

```cpp
EventLog(String source, String logName = String("Application")) : sourceName(std::move(source)) , log(logName)
```

提供 `EventLog` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `logName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::Source`（方法）

```cpp
const String& Source() const noexcept
```

提供 `Source` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::Log`（方法）

```cpp
const String& Log() const noexcept
```

输出 `Log` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::SetSource`（方法）

```cpp
void SetSource(const String& value)
```

设置 `SetSource` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::SetLog`（方法）

```cpp
void SetLog(const String& value)
```

设置 `SetLog` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::WriteEntry`（方法）

```cpp
void WriteEntry(const String& message, EventLogEntryType type = EventLogEntryType::Information, UInt16 category = 0, UInt32 eventId = 1)
```

写一条事件；失败抛 Runtime::IOException

#### `EventLog::GetEntries`（方法）

```cpp
static Collections::List<EventLogEntry> GetEntries( const String& logName, SizeType maxCount = 64, bool newerFirst = true)
```

读取日志条目（对应 EventLog.GetEntries）； newerFirst 为 true 时从最新一条开始，最多返回 maxCount 条

#### `EventLog::Entries`（方法）

```cpp
Collections::List<EventLogEntry> Entries(SizeType maxCount = 64) const
```

读取当前实例配置的日志（等价于 GetEntries(log)）

- 参数 `maxCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::LogNames`（方法）

```cpp
static Collections::List<String> LogNames()
```

枚举注册表里的日志名（Application / System / Security / 自定义日志）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::LogNameFromSourceName`（方法）

```cpp
static String LogNameFromSourceName(const String& source)
```

事件源注册在哪个日志下（对应 EventLog.LogNameFromSourceName）；找不到返回空串

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventLog::SourceExists`（方法）

```cpp
static bool SourceExists(const String& source)
```

事件源是否存在（对应 EventLog.SourceExists）——任意日志下注册过都算

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Diagnostics/HeapSnapshot.h

#### `HeapSnapshotClockOrigin`（方法）

```cpp
inline std::chrono::steady_clock::time_point HeapSnapshotClockOrigin() noexcept
```

快照时间戳的时间原点。 steady_clock 没有规定的纪元，直接取 time_since_epoch 在不同平台上 含义不同（可能是开机时刻，也可能是任意值）。这里以一个进程内 首次调用时的静态时刻为原点，于是 TimestampMs 的含义是 "自本进程第一次采集快照以来的毫秒数"——单调、可比较、足以算差值。 静态局部变量在 C++11 起由实现保证线程安全的一次性初始化， 且内联函数中的静态局部变量在所有 TU 间共享同一实例。

- 返回：时间原点。
#### `HeapSnapshot`（类型）

```cpp
struct HeapSnapshot final {
```

单个时刻的进程内存快照（值语义，可自由拷贝）。

#### `HeapSnapshot::WorkingSetBytes`（字段）

```cpp
Int64 WorkingSetBytes
```

工作集（物理驻留字节）。

#### `HeapSnapshot::PrivateBytes`（字段）

```cpp
Int64 PrivateBytes
```

私有提交字节（Windows: PrivateUsage；POSIX: 常驻字节）。

#### `HeapSnapshot::PeakWorkingSetBytes`（字段）

```cpp
Int64 PeakWorkingSetBytes
```

峰值工作集字节。

#### `HeapSnapshot::TimestampMs`（字段）

```cpp
Int64 TimestampMs
```

采集时刻（steady_clock，自本进程首次采集起的毫秒数）。

#### `HeapSnapshot::Capture`（方法）

```cpp
static HeapSnapshot Capture()
```

采集当前进程快照。

- 返回：快照；平台不支持时对应字段为 0。
- 说明：三个内存字段来自 Process::GetCurrentProcess()，任何一项为负数 （表示"该平台无法提供此项"）都归 0，避免把哨兵值当成真实占用。 POSIX 下 Process::PeakWorkingSet64() 直接回退为 WorkingSet64()， 所以峰值在工作集之上不会出现"峰值低于当前值"的异常。
#### `HeapSnapshot::FormatBytes`（方法）

```cpp
static String FormatBytes(Int64 bytes)
```

人读格式：B / KiB / MiB / GiB，1024 进制，保留 1 位小数。

- 参数 `bytes`：字节数，可为负。
- 返回：例如 `0 B` / `1.5 KiB` / `1.0 MiB` / `-2.0 KiB`。
- 说明：小于 1024 的绝对值按整数字节输出且不带小数；其余单位固定带 1 位小数。 全程整数运算（先放大 10 倍再四舍五入），既不经过浮点，也不依赖 `std::to_string(double)` 的 6 位小数与当前 locale。
#### `HeapSnapshot::Delta`（方法）

```cpp
HeapSnapshot Delta(const HeapSnapshot& earlier) const
```

相对更早快照的差值（本 - earlier），时间戳同样作差。

- 参数 `earlier`：更早的快照。
- 返回：逐字段相减的结果；字段可能为负（表示回退）。
#### `HeapSnapshot::ToText`（方法）

```cpp
String ToText() const
```

单行摘要。

- 返回：形如 `ws=12.3 MiB private=8.1 MiB peak=14.0 MiB` 的文本。
#### `MemoryTrend`（类型）

```cpp
class MemoryTrend final {
```

环形保存最近若干个快照，并据此给出内存增长趋势。

#### `MemoryTrend::MemoryTrend`（方法）

```cpp
explicit MemoryTrend(SizeType capacity = 32) : capacity_((capacity < 1) ? 1 : capacity)
```

构造并指定保留的样本数上限。

- 参数 `capacity`：保留的最近样本个数；<= 0 钳到 1。
#### `MemoryTrend::Sample`（方法）

```cpp
void Sample(const HeapSnapshot& snapshot)
```

追加一个样本；超出容量时移除最旧的样本。

- 参数 `snapshot`：样本。
#### `MemoryTrend::SampleNow`（方法）

```cpp
void SampleNow()
```

现场采集一次并追加为样本（等价 `Sample(HeapSnapshot::Capture())`）。

#### `MemoryTrend::SampleCount`（方法）

```cpp
SizeType SampleCount() const noexcept
```

当前保存的样本个数。

- 返回：样本个数，0 表示尚未采集。
#### `MemoryTrend::Latest`（方法）

```cpp
const HeapSnapshot& Latest() const
```

最新样本。

- 返回：最近一次追加的样本；无样本时返回函数内静态全 0 快照的引用 （静态局部变量的初始化是线程安全的，引用长期有效）。
#### `MemoryTrend::MedianGrowthBytes`（方法）

```cpp
Int64 MedianGrowthBytes() const
```

相邻样本私有字节增量（后 - 前）的中位数。

- 返回：中位数；正数表示整体在增长。样本少于 2 个时返回 0。
- 说明：中位数比平均值更耐受偶发的峰值样本：一次 GC 或一次大分配不会 单独把结论带偏。增量个数为偶数时取中间两个的算术平均（整数截断）。
#### `MemoryTrend::IsLikelyLeaking`（方法）

```cpp
bool IsLikelyLeaking(Int64 minGrowthBytes = 1024 * 1024) const
```

判定是否疑似内存泄漏。

- 参数 `minGrowthBytes`：最近 3 个样本私有字节总增幅的下限（默认 1 MiB）。
- 返回：满足条件返回 true。
- 说明：条件：样本数 >= 3，最近 3 个样本的私有字节严格单调递增， 且首尾总增幅 >= minGrowthBytes。只是一条经验规则：能过滤掉 "稳定"和"抖动"两类正常进程，但不能替代真正的分配器追踪。
#### `MemoryTrend::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部样本。

#### `Capture`（方法）

```cpp
inline HeapSnapshot HeapSnapshot::Capture()
```

采集当前进程快照。

- 返回：快照；平台不支持时对应字段为 0。
#### `FormatBytes`（方法）

```cpp
inline String HeapSnapshot::FormatBytes(Int64 bytes)
```

人读格式：B / KiB / MiB / GiB，1024 进制，保留 1 位小数。

- 参数 `bytes`：字节数，可为负。
- 返回：格式化文本。
#### `Delta`（方法）

```cpp
inline HeapSnapshot HeapSnapshot::Delta(const HeapSnapshot& earlier) const
```

相对更早快照的差值（本 - earlier）。

- 参数 `earlier`：更早的快照。
- 返回：逐字段相减的结果。
#### `ToText`（方法）

```cpp
inline String HeapSnapshot::ToText() const
```

单行摘要。

- 返回：形如 `ws=12.3 MiB private=8.1 MiB peak=14.0 MiB` 的文本。
## ASL/Diagnostics/HexDump.h

#### `HexDump`（类型）

```cpp
class HexDump final {
```

hexdump 文本生成器。

#### `HexDump::DefaultBytesPerLine`（字段）

```cpp
static constexpr SizeType DefaultBytesPerLine = 16
```

每行默认字节数。

#### `HexDump::HexDump`（方法）

```cpp
HexDump()
```

禁用实例化，格式化都是静态函数。

#### `HexDump::Dump`（方法）

```cpp
static String Dump(const void* data, SizeType length, UInt32 baseAddress = 0, SizeType bytesPerLine = DefaultBytesPerLine)
```

生成 hexdump 文本。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
- 参数 `baseAddress`：首行显示的偏移基数。
- 参数 `bytesPerLine`：每行字节数（≥1）。
- 返回：多行文本（含换行）。
#### `HexDump::Dump`（方法）

```cpp
static String Dump(const Collections::List<Byte>& data, UInt32 baseAddress = 0, SizeType bytesPerLine = DefaultBytesPerLine)
```

生成 hexdump 文本（列表重载）。

- 参数 `data`：数据列表。
- 参数 `baseAddress`：偏移基数。
- 参数 `bytesPerLine`：每行字节数。
- 返回：多行文本。
## ASL/Diagnostics/HistogramBucketIndex.h

#### `HistogramBucketIndex`（类型）

```cpp
class HistogramBucketIndex final {
```

按 2 的幂分桶的直方图索引。

- 说明：延迟/尺寸分布通常跨越多个数量级，按最高有效位分桶即可得到 直观的对数刻度；索引只需一次位宽度计算，无需浮点对数。
#### `HistogramBucketIndex::HistogramBucketIndex`（方法）

```cpp
HistogramBucketIndex()
```

静态类，禁止实例化。

#### `HistogramBucketIndex::Index`（方法）

```cpp
static SizeType Index(UInt64 value, SizeType bucketCount) noexcept
```

取分桶下标。

- 参数 `value`：样本值。
- 参数 `bucketCount`：桶数量上限。
- 返回：桶下标；0 归入 0 号桶，超出上限钳制到最后一个桶。
#### `HistogramBucketIndex::BucketLowerBound`（方法）

```cpp
static UInt64 BucketLowerBound(SizeType bucket) noexcept
```

桶的代表值（该桶下界）。

- 参数 `bucket`：桶下标。
- 返回：下界值。
#### `HistogramBucketIndex::Accumulate`（方法）

```cpp
static SizeType Accumulate(const UInt64* values, SizeType count, SizeType* buckets, SizeType bucketCount)
```

批量统计到计数数组。

- 参数 `values`：样本数组。
- 参数 `count`：样本数。
- 参数 `buckets`：计数数组。
- 参数 `bucketCount`：桶数量。
- 返回：参与统计的样本数。
#### `HistogramBucketIndex::Locate`（方法）

```cpp
static SizeType Locate(const SizeType* buckets, SizeType bucketCount, SizeType targetRank) noexcept
```

求累计样本数达到目标的桶（分位数定位）。

- 参数 `buckets`：计数数组。
- 参数 `bucketCount`：桶数量。
- 参数 `targetRank`：目标累计数。
- 返回：桶下标；未达到返回 bucketCount。
## ASL/Diagnostics/HistogramKernels.h

#### `HistogramKernels`（类型）

```cpp
class HistogramKernels final {
```

样本分桶与滑动统计内核工具。

#### `HistogramKernels::HistogramKernels`（方法）

```cpp
HistogramKernels()
```

静态类，禁止实例化。

#### `HistogramKernels::Bucketize`（方法）

```cpp
static SizeType Bucketize(const Int64* values, SizeType count, Int64 minimum, Int64 maximum, SizeType buckets, UInt32* output) noexcept
```

把 64 位有符号值分桶统计（忽略越界值）。

- 参数 `values`：样本数组。
- 参数 `count`：样本个数。
- 参数 `minimum`：区间下界。
- 参数 `maximum`：区间上界。
- 参数 `buckets`：桶数量。
- 参数 `output`：输出桶计数（先清零）。
- 返回：落入区间内的样本数。
#### `HistogramKernels::MovingAverage`（方法）

```cpp
static SizeType MovingAverage(const UInt64* samples, SizeType count, SizeType window, UInt64* output) noexcept
```

计算无符号样本滑动窗口均值。

- 参数 `samples`：样本数组。
- 参数 `count`：样本个数。
- 参数 `window`：窗口宽度。
- 参数 `output`：输出数组。
- 返回：输出个数；参数非法返回 0。
#### `HistogramKernels::MaxDrawdown`（方法）

```cpp
static bool MaxDrawdown(const UInt64* samples, SizeType count, UInt64& drawdown) noexcept
```

计算最大回撤。

- 参数 `samples`：样本数组。
- 参数 `count`：样本个数。
- 参数 `drawdown`：输出最大回撤值。
- 返回：非空返回 true。
#### `HistogramKernels::CumulativeSum`（方法）

```cpp
static SizeType CumulativeSum(const UInt64* samples, SizeType count, UInt64* output) noexcept
```

计算累计和。

- 参数 `samples`：样本数组。
- 参数 `count`：样本个数。
- 参数 `output`：输出数组。
- 返回：输出个数。
#### `HistogramKernels::CountAbove`（方法）

```cpp
static SizeType CountAbove(const UInt64* samples, SizeType count, UInt64 threshold) noexcept
```

统计严格大于阈值的样本个数。

- 参数 `samples`：样本数组。
- 参数 `count`：样本个数。
- 参数 `threshold`：阈值。
- 返回：个数。
#### `HistogramKernels::PrefixSum`（方法）

```cpp
static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀和扫描：output[i] 为 data[0..i] 之和。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值；length 为 0 时不动作。
#### `HistogramKernels::DiffArray`（方法）

```cpp
static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
```

一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `HistogramKernels::RunningMax`（方法）

```cpp
static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最大值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `HistogramKernels::RunningMin`（方法）

```cpp
static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最小值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `HistogramKernels::RangeSumPrefix`（方法）

```cpp
static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
```

由前缀和数组求闭区间 [from, to] 的元素和。

- 参数 `prefix`：前缀和数组。
- 参数 `length`：数组长度。
- 参数 `from`：起始下标。
- 参数 `to`：结束下标（含）。
- 返回：区间和；参数越界返回 0。
## ASL/Diagnostics/LatencyHistogram.h

#### `LatencyHistogram`（类型）

```cpp
class LatencyHistogram final {
```

延迟分桶与分位数估算工具内核。

#### `LatencyHistogram::LatencyHistogram`（方法）

```cpp
LatencyHistogram()
```

静态类，禁止实例化。

#### `LatencyHistogram::BucketOf`（方法）

```cpp
static bool BucketOf(UInt64 micros, SizeType& bucket) noexcept
```

把微秒延迟映射到对数分桶编号。

- 参数 `micros`：延迟微秒数。
- 参数 `bucket`：输出桶编号。
- 返回：总能映射返回 true。
#### `LatencyHistogram::Record`（方法）

```cpp
static void Record(UInt64 micros, SizeType* counts, SizeType count)
```

记录一次延迟样本到对应分桶。

- 参数 `micros`：延迟微秒数。
- 参数 `counts`：分桶计数数组。
- 参数 `count`：桶数。
- 返回：无返回值。
#### `LatencyHistogram::PercentileBucket`（方法）

```cpp
static SizeType PercentileBucket(const SizeType* counts, SizeType count, UInt32 percent) noexcept
```

按累计分布求指定百分位所在桶。

- 参数 `counts`：分桶计数。
- 参数 `count`：桶数。
- 参数 `percent`：百分位 0..100。
- 返回：桶编号。
## ASL/Diagnostics/LogFieldValue.h

#### `LogFieldValue`（类型）

```cpp
class LogFieldValue final {
```

日志键值提取。

#### `LogFieldValue::LogFieldValue`（方法）

```cpp
LogFieldValue()
```

静态类，禁止实例化。

#### `LogFieldValue::Find`（方法）

```cpp
static StringView Find(StringView text, StringView key) noexcept
```

查找形如 key=value 的字段值（以空白或分号分隔）。

- 参数 `text`：输入文本。
- 参数 `key`：字段名。
- 返回：字段值视图；未找到返回空视图。
#### `LogFieldValue::HasKey`（方法）

```cpp
static bool HasKey(StringView text, StringView key) noexcept
```

判定文本是否含指定字段。

- 参数 `text`：输入文本。
- 参数 `key`：字段名。
- 返回：存在返回 true。
#### `LogFieldValue::FieldCount`（方法）

```cpp
static SizeType FieldCount(StringView text) noexcept
```

统计包含等号的空白或分号分隔片段数。

- 参数 `text`：输入文本。
- 返回：字段数。
#### `LogFieldValue::KeyAt`（方法）

```cpp
static StringView KeyAt(StringView text, SizeType index) noexcept
```

取第 index 个含等号片段的键名。

- 参数 `text`：输入文本。
- 参数 `index`：序号。
- 返回：键名视图。
## ASL/Diagnostics/LogFormatKernels.h

#### `LogFormatKernels`（类型）

```cpp
class LogFormatKernels final {
```

日志前缀与转义内核工具。

#### `LogFormatKernels::LogFormatKernels`（方法）

```cpp
LogFormatKernels()
```

静态类，禁止实例化。

#### `LogFormatKernels::LevelName`（方法）

```cpp
static StringView LevelName(UInt8 level) noexcept
```

把数值日志级别映射为名称。

- 参数 `level`：级别数值（0-5）。
- 返回：名称视图。
#### `LogFormatKernels::FormatPrefix`（方法）

```cpp
static SizeType FormatPrefix(UInt8 level, UInt64 timestamp, String& output)
```

格式化日志前缀 [Level][timestamp]。

- 参数 `level`：级别数值。
- 参数 `timestamp`：时间戳。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `LogFormatKernels::EscapeValue`（方法）

```cpp
static SizeType EscapeValue(StringView text, String& output)
```

转义日志值中的反斜杠、换行、制表符与控制字符。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `LogFormatKernels::CountLinesStartingWith`（方法）

```cpp
static SizeType CountLinesStartingWith(StringView text, StringView prefix) noexcept
```

统计以指定前缀开头的行数。

- 参数 `text`：多行文本。
- 参数 `prefix`：行前缀。
- 返回：匹配行数。
#### `LogFormatKernels::PadRight`（方法）

```cpp
static SizeType PadRight(StringView text, SizeType width, char fill, String& output)
```

右侧填充文本到最小宽度。

- 参数 `text`：输入文本。
- 参数 `width`：目标最小宽度。
- 参数 `fill`：填充字符。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Diagnostics/LogLevelCode.h

#### `LogLevelCode`（类型）

```cpp
class LogLevelCode final {
```

日志级别编码。

#### `LogLevelCode::LogLevelCode`（方法）

```cpp
LogLevelCode()
```

静态类，禁止实例化。

#### `LogLevelCode::Code`（方法）

```cpp
static Int32 Code(StringView level) noexcept
```

把常见日志级别映射为数值（Trace=0 到 Fatal=5，未知返回 -1）。

- 参数 `level`：级别名称。
- 返回：级别编码。
#### `LogLevelCode::AtLeast`（方法）

```cpp
static bool AtLeast(StringView level, Int32 minimum) noexcept
```

判定级别编码不低于阈值。

- 参数 `level`：级别名称。
- 参数 `minimum`：最低编码。
- 返回：满足返回 true。
#### `LogLevelCode::Name`（方法）

```cpp
static StringView Name(Int32 code) noexcept
```

数值编码转级别名称；越界返回空视图。

- 参数 `code`：级别编码。
- 返回：名称视图。
#### `LogLevelCode::IsError`（方法）

```cpp
static bool IsError(StringView level) noexcept
```

判定级别是否为 ERROR 或 FATAL。

- 参数 `level`：级别名称。
- 返回：错误级别返回 true。
## ASL/Diagnostics/LogLevelName.h

#### `LogLevelName`（类型）

```cpp
class LogLevelName final {
```

日志级别名称工具。

#### `LogLevelName::LogLevelName`（方法）

```cpp
LogLevelName()
```

静态类，禁止实例化。

#### `LogLevelName::Name`（方法）

```cpp
static StringView Name(UInt8 level)
```

把数值日志级别映射为名称文本。

- 参数 `level`：级别数值（0 Trace 到 5 Fatal）。
- 返回：级别名称，未知级别返回 Unknown。
## ASL/Diagnostics/LogLevelParse.h

#### `LogLevelParse`（类型）

```cpp
class LogLevelParse final {
```

日志级别名称解析工具。

#### `LogLevelParse::LogLevelParse`（方法）

```cpp
LogLevelParse()
```

静态类，禁止实例化。

#### `LogLevelParse::Parse`（方法）

```cpp
static bool Parse(StringView name, UInt8& level)
```

解析日志级别名称（大小写不敏感，忽略首尾空白）。

- 参数 `name`：级别名称，如 Trace/Debug/Info/Warn/Warning/Error/Fatal。
- 参数 `level`：输出级别数值（0-5）。
- 返回：识别成功返回 true。
## ASL/Diagnostics/LogLinePrefix.h

#### `LogLinePrefix`（类型）

```cpp
class LogLinePrefix final {
```

日志行前缀。

#### `LogLinePrefix::LogLinePrefix`（方法）

```cpp
LogLinePrefix()
```

静态类，禁止实例化。

#### `LogLinePrefix::Make`（方法）

```cpp
static String Make(StringView level, StringView tag) noexcept
```

组合日志前缀 [level] [tag]

- 参数 `level`：级别文本。
- 参数 `tag`：模块标签。
- 返回：前缀文本。
#### `LogLinePrefix::PrefixLength`（方法）

```cpp
static SizeType PrefixLength(StringView level, StringView tag) noexcept
```

计算日志前缀长度。

- 参数 `level`：级别文本。
- 参数 `tag`：模块标签。
- 返回：前缀字符数。
#### `LogLinePrefix::Prepend`（方法）

```cpp
static String Prepend(StringView level, StringView tag, StringView message) noexcept
```

给消息附加日志前缀。

- 参数 `level`：级别文本。
- 参数 `tag`：模块标签。
- 参数 `message`：消息文本。
- 返回：完整日志行。
#### `LogLinePrefix::HasLevel`（方法）

```cpp
static bool HasLevel(StringView line, StringView level) noexcept
```

判定日志行是否以指定级别开头。

- 参数 `line`：日志行。
- 参数 `level`：级别文本。
- 返回：匹配返回 true。
## ASL/Diagnostics/LogRedactLite.h

#### `LogRedactLite`（类型）

```cpp
class LogRedactLite final {
```

日志敏感字段遮蔽。

#### `LogRedactLite::LogRedactLite`（方法）

```cpp
LogRedactLite()
```

静态类，禁止实例化。

#### `LogRedactLite::Apply`（方法）

```cpp
static String Apply(StringView text, StringView secret, char mask) noexcept
```

把文本中所有出现的敏感串替换为等长遮蔽字符。

- 参数 `text`：输入文本。
- 参数 `secret`：敏感串。
- 参数 `mask`：遮蔽字符。
- 返回：脱敏后的文本。
#### `LogRedactLite::Contains`（方法）

```cpp
static bool Contains(StringView text, StringView secret) noexcept
```

判定文本是否包含敏感串。

- 参数 `text`：输入文本。
- 参数 `secret`：敏感串。
- 返回：包含返回 true。
#### `LogRedactLite::Occurrences`（方法）

```cpp
static SizeType Occurrences(StringView text, StringView secret) noexcept
```

统计敏感串非重叠出现次数。

- 参数 `text`：输入文本。
- 参数 `secret`：敏感串。
- 返回：出现次数。
#### `LogRedactLite::MaskTail`（方法）

```cpp
static String MaskTail(StringView text, SizeType visible, char mask) noexcept
```

仅保留前 visible 个字符，其余以 mask 遮蔽。

- 参数 `text`：输入文本。
- 参数 `visible`：可见字符数。
- 参数 `mask`：遮蔽字符。
- 返回：遮蔽结果。
## ASL/Diagnostics/LogRedaction.h

#### `LogRedaction`（类型）

```cpp
class LogRedaction final {
```

日志脱敏与敏感信息检测工具。

#### `LogRedaction::LogRedaction`（方法）

```cpp
LogRedaction()
```

静态类，禁止实例化。

#### `LogRedaction::MaskEmail`（方法）

```cpp
static SizeType MaskEmail(StringView text, String& output)
```

把邮箱地址掩码为 a***@domain。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `LogRedaction::RedactBearer`（方法）

```cpp
static SizeType RedactBearer(StringView text, String& output)
```

把 "Bearer xxx" 中的令牌替换为 ***。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `LogRedaction::LooksSecret`（方法）

```cpp
static bool LooksSecret(StringView token) noexcept
```

按长度与字符集粗判是否疑似密钥（>=16 且含数字和字母）。

- 参数 `token`：候选令牌。
- 返回：疑似返回 true。
## ASL/Diagnostics/LogSampler.h

#### `LogSampler`（类型）

```cpp
class LogSampler final {
```

周期日志采样工具。

#### `LogSampler::LogSampler`（方法）

```cpp
LogSampler()
```

静态类，禁止实例化。

#### `LogSampler::ShouldLog`（方法）

```cpp
static bool ShouldLog(SizeType& counter, SizeType everyN)
```

按调用计数每间隔 N 次放行一次日志。

- 参数 `counter`：调用计数引用，每次调用递增。
- 参数 `everyN`：采样间隔，需大于 0。
- 返回：本次应当记录日志返回 true。
## ASL/Diagnostics/LogSeverity.h

#### `LogSeverityLevel`（类型）

```cpp
enum class LogSeverityLevel : UInt8 {
```

日志严重级别。

#### `Trace`（枚举值）

```cpp
Trace = 0
```

追踪级。

#### `Debug`（枚举值）

```cpp
Debug = 1
```

调试级。

#### `Info`（枚举值）

```cpp
Info = 2
```

信息级。

#### `Warning`（枚举值）

```cpp
Warning = 3
```

警告级。

#### `Error`（枚举值）

```cpp
Error = 4
```

错误级。

#### `Fatal`（枚举值）

```cpp
Fatal = 5
```

致命级。

#### `LogSeverity`（类型）

```cpp
class LogSeverity final {
```

日志级别解析与阈值判断。

#### `LogSeverity::LogSeverity`（方法）

```cpp
LogSeverity()
```

静态类，禁止实例化。

#### `LogSeverity::Parse`（方法）

```cpp
static bool Parse(StringView text, LogSeverityLevel& level) noexcept
```

解析级别名称（大小写不敏感，支持别名）。

- 参数 `text`：名称文本。
- 参数 `level`：输出级别。
- 返回：识别成功返回 true。
#### `LogSeverity::ToString`（方法）

```cpp
static const char* ToString(LogSeverityLevel level) noexcept
```

级别转小写标准名。

- 参数 `level`：级别。
- 返回：静态名称。
#### `LogSeverity::ShouldLog`（方法）

```cpp
static bool ShouldLog(LogSeverityLevel message, LogSeverityLevel threshold) noexcept
```

判断消息是否达到输出阈值。

- 参数 `message`：消息级别。
- 参数 `threshold`：最低输出级别。
- 返回：消息级别不低于阈值返回 true。
#### `LogSeverity::FromInt`（方法）

```cpp
static bool FromInt(Int32 value, LogSeverityLevel& level) noexcept
```

由整数构造级别。

- 参数 `value`：整数 0..5。
- 参数 `level`：输出级别。
- 返回：范围合法返回 true。
## ASL/Diagnostics/LogTemplateHash.h

#### `LogTemplateHash`（类型）

```cpp
class LogTemplateHash final {
```

日志模板归一化与哈希工具内核。

#### `LogTemplateHash::LogTemplateHash`（方法）

```cpp
LogTemplateHash()
```

静态类，禁止实例化。

#### `LogTemplateHash::Normalize`（方法）

```cpp
static SizeType Normalize(StringView message, String& output)
```

把连续数字与十六进制串替换为占位标记以生成日志模板。

- 参数 `message`：输入日志文本。
- 参数 `output`：输出模板（先清空）。
- 返回：输出字节数。
#### `LogTemplateHash::Hash`（方法）

```cpp
static UInt32 Hash(StringView templateText) noexcept
```

计算模板字符串 FNV-1a 哈希。

- 参数 `templateText`：输入模板。
- 返回：32 位哈希。
#### `LogTemplateHash::SameTemplate`（方法）

```cpp
static bool SameTemplate(StringView a, StringView b) noexcept
```

判断两条日志是否属于同一模板。

- 参数 `a`：第一条日志。
- 参数 `b`：第二条日志。
- 返回：模板相同返回 true。
## ASL/Diagnostics/MetricDelta.h

#### `MetricDelta`（类型）

```cpp
class MetricDelta final {
```

计数器样本增量计算工具。

#### `MetricDelta::MetricDelta`（方法）

```cpp
MetricDelta()
```

静态类，禁止实例化。

#### `MetricDelta::Compute`（方法）

```cpp
static SizeType Compute(const UInt64* samples, SizeType count, UInt64* deltas)
```

计算相邻样本之间的非负增量，样本回落时增量记为 0。

- 参数 `samples`：按时间排列的样本数组。
- 参数 `count`：样本个数。
- 参数 `deltas`：输出增量数组，长度至少为 count - 1。
- 返回：输出增量个数；样本不足 2 个返回 0。
## ASL/Diagnostics/MetricPerfKernels.h

#### `MetricPerfKernels`（类型）

```cpp
class MetricPerfKernels final {
```

指标采样与统计内核。

#### `MetricPerfKernels::MetricPerfKernels`（方法）

```cpp
MetricPerfKernels()
```

静态类，禁止实例化。

#### `MetricPerfKernels::MetricPerfKernelsSlidingSum`（方法）

```cpp
static void MetricPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `MetricPerfKernels::MetricPerfKernelsEvaluatePoly`（方法）

```cpp
static double MetricPerfKernelsEvaluatePoly(double x, const double* c) noexcept
```

7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。

- 参数 `x`：求值点。
- 参数 `c`：8 项系数数组（从常数项起）。
- 返回：多项式值。
#### `MetricPerfKernels::MetricPerfKernelsHash64`（方法）

```cpp
static UInt64 MetricPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Diagnostics/MetricSummary.h

#### `MetricSummary`（类型）

```cpp
class MetricSummary final {
```

无符号样本概要统计工具。

#### `MetricSummary::MetricSummary`（方法）

```cpp
MetricSummary()
```

静态类，禁止实例化。

#### `MetricSummary::Compute`（方法）

```cpp
static bool Compute(const UInt64* samples, SizeType count, UInt64& minVal, UInt64& maxVal, UInt64& sum)
```

计算无符号 64 位样本的最小值、最大值与总和。

- 参数 `samples`：样本数组。
- 参数 `count`：样本个数。
- 参数 `minVal`：输出最小值。
- 参数 `maxVal`：输出最大值。
- 参数 `sum`：输出总和。
- 返回：样本非空返回 true。
## ASL/Diagnostics/Metrics.h

#### `MetricTag`（类型）

```cpp
struct MetricTag {
```

类型 `MetricTag`：职责与用法见下列公开成员。

#### `MetricTag::Key`（字段）

```cpp
String Key
```

标签键，例如 "http.method"；与 Value 一起构成一个维度。

#### `MetricTag::Value`（字段）

```cpp
String Value
```

标签值，与 Key 成对；取值基数由调用方控制，本库不为其建索引。

#### `MetricTag::MetricTag`（方法）

```cpp
MetricTag()
```

默认构造空键空值的标签。

#### `MetricTag::MetricTag`（方法）

```cpp
MetricTag(const String& key, const String& value) : Key(key) , Value(value)
```

构造一个键值标签。

- 参数 `key`：标签键，空串合法但没有区分意义；非空约定由调用方保证。
- 参数 `value`：标签值，可为空串。
#### `MetricTags`（别名）

```cpp
using MetricTags = Collections::List<MetricTag>
```

别名 `MetricTags`：等价于声明中的目标类型。

#### `Measurement`（类型）

```cpp
struct Measurement {
```

类型 `Measurement`：职责与用法见下列公开成员。

#### `Measurement::Value`（字段）

```cpp
double Value
```

测量值；用 double 兼容整型增量与浮点采样。

#### `Measurement::Tags`（字段）

```cpp
MetricTags Tags
```

随测量转发的标签列表；不参与本库内部的聚合。

#### `Measurement::Measurement`（方法）

```cpp
Measurement() noexcept : Value(0.0)
```

默认构造值为 0、无标签的测量。

#### `Measurement::Measurement`（方法）

```cpp
Measurement(double value, MetricTags tags) : Value(value) , Tags(std::move(tags))
```

构造一次带标签的测量。

- 参数 `value`：测量值；NaN / Inf 不做校验，原样上报给监听者。
- 参数 `tags`：标签列表，按值移动保存。
#### `InstrumentKind`（类型）

```cpp
enum class InstrumentKind : UInt8 {
```

类型 `InstrumentKind`：职责与用法见下列公开成员。

#### `Counter`（枚举值）

```cpp
Counter = 0
```

枚举值 `Counter`。

#### `UpDownCounter`（枚举值）

```cpp
UpDownCounter = 1
```

枚举值 `UpDownCounter`。

#### `Histogram`（枚举值）

```cpp
Histogram = 2
```

枚举值 `Histogram`。

#### `ObservableGauge`（枚举值）

```cpp
ObservableGauge = 3
```

枚举值 `ObservableGauge`。

#### `instrumentName`（字段）

```cpp
String instrumentName
```

仪表名，创建时固定，供 Name() 读取。

#### `instrumentUnit`（字段）

```cpp
String instrumentUnit
```

单位字符串，可为空；仅作元数据，不参与计算。

#### `instrumentDescription`（字段）

```cpp
String instrumentDescription
```

描述文本，可为空。

#### `meterName`（字段）

```cpp
String meterName
```

所属 Meter 名称，供后端按来源过滤。

#### `instrumentKind`（字段）

```cpp
InstrumentKind instrumentKind
```

仪表类别，决定累加、记录还是拉取语义。

#### `enabledState`（字段）

```cpp
Memory::SharedPointer<std::atomic<bool>> enabledState
```

共享的启用标志；所有句柄看到同一状态，原子读写。

#### `Instrument`（方法）

```cpp
Instrument(const String& name, const String& unit, const String& description, const String& ownerName, InstrumentKind kind) : instrumentName(name) , instrumentUnit(unit) , instrumentDescription(description) , meterName(ownerName) , instrumentKind(kind) , enabledState(Memory::MakeShared<std::atomi...
```

函数 `Instrument`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 参数 `ownerName`：输入参数 `ownerName`。
- 参数 `kind`：输入参数 `kind`。
- 返回：操作结果。
#### `~Instrument`（方法）

```cpp
virtual ~Instrument()
```

虚析构，允许通过内核基类指针释放派生内核。

#### `Instrument`（方法）

```cpp
Instrument(const Instrument&)
```

函数 `Instrument`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Instrument&`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Instrument& operator=(const Instrument&)
```

禁止赋值；内核含原子状态且由多个句柄共享。

#### `Name`（方法）

```cpp
const String& Name() const noexcept
```

读取仪表名。

- 返回：创建时传入名称的常量引用，生命周期随内核。
#### `Unit`（方法）

```cpp
const String& Unit() const noexcept
```

读取单位字符串。

- 返回：创建时传入的单位；空串表示未指定。
#### `Description`（方法）

```cpp
const String& Description() const noexcept
```

读取描述文本。

- 返回：创建时传入的描述；空串表示未指定。
#### `MeterName`（方法）

```cpp
const String& MeterName() const noexcept
```

读取所属 Meter 名称。

- 返回：Meter 的名称，供监听者按来源过滤。
#### `Kind`（方法）

```cpp
InstrumentKind Kind() const noexcept
```

读取仪表类别。

- 返回：创建时固定的 InstrumentKind，决定累加、记录或拉取语义。
#### `IsEnabled`（方法）

```cpp
bool IsEnabled() const noexcept
```

判断仪表是否启用；未启用时 Add / Record / Publish 直接返回。

- 返回：启用标志的当前值；新建仪表默认 true。
#### `SetEnabled`（方法）

```cpp
void SetEnabled(bool value) noexcept
```

设置启用标志，作用于所有共享该内核的句柄。

- 参数 `value`：true 开启上报，false 关闭；关闭期间测量被丢弃，累计量不变。
#### `Publish`（方法）

```cpp
void Publish(double value, const MetricTags& tags)
```

把一次测量送给所有监听者（定义放在 MeterListener 之后）

- 参数 `value`：本次测量的数值，由 Add 的增量或 Record 的采样值转换而来。
- 参数 `tags`：本次测量的标签，原样转发；监听者异常不会影响调用方。
#### `Pull`（方法）

```cpp
virtual void Pull()
```

异步仪表的拉取入口；同步仪表什么都不做

#### `BuildTags`（方法）

```cpp
inline MetricTags BuildTags(const TCollection& source)
```

标签列表 → 上报用的 vector 无关结构，这里直接复用 MetricTags

- 参数 `source`：任意可范围遍历的标签集合，逐项拷贝；空集合得到空标签表。
- 返回：包含 source 全部标签的新 MetricTags。
#### `BuildTags`（方法）

```cpp
inline MetricTags BuildTags(std::initializer_list<MetricTag> source)
```

把 initializer_list 形式的标签拷贝成 MetricTags。

- 参数 `source`：花括号标签列表；传入空列表得到空标签表。
- 返回：包含 source 全部标签的新 MetricTags。
#### `CounterCore`（类型）

```cpp
class CounterCore final : public Instrument {
```

类型 `CounterCore`：职责与用法见下列公开成员。

#### `CounterCore::CounterCore`（方法）

```cpp
CounterCore(const String& name, const String& unit, const String& description, const String& ownerName) : Instrument(name, unit, description, ownerName, InstrumentKind::Counter) , total(0)
```

构造 `CounterCore`：按参数初始化实例。

- 参数 `name`：输入参数 `name`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 参数 `ownerName`：输入参数 `ownerName`。
#### `CounterCore::Add`（方法）

```cpp
void Add(T delta, const MetricTags& tags)
```

原子累加一次增量并上报，仪表禁用时直接返回。

- 参数 `delta`：增量，转为 Int64 后累加；Counter 应为非负，UpDownCounter 可正可负。
- 参数 `tags`：随测量转发给监听者；内核不按标签分组。
#### `CounterCore::Total`（方法）

```cpp
Int64 Total() const noexcept
```

读取累计总量。

- 返回：从创建起的累计和，无滑动窗口；relaxed 读取，并发写入下为某一瞬间值。
#### `UpDownCounterCore`（类型）

```cpp
class UpDownCounterCore final : public Instrument {
```

类型 `UpDownCounterCore`：职责与用法见下列公开成员。

#### `UpDownCounterCore::UpDownCounterCore`（方法）

```cpp
UpDownCounterCore(const String& name, const String& unit, const String& description, const String& ownerName) : Instrument(name, unit, description, ownerName, InstrumentKind::UpDownCounter) , current(0)
```

构造 `UpDownCounterCore`：按参数初始化实例。

- 参数 `name`：输入参数 `name`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 参数 `ownerName`：输入参数 `ownerName`。
#### `UpDownCounterCore::Add`（方法）

```cpp
void Add(T delta, const MetricTags& tags)
```

原子累加一次增量并上报，仪表禁用时直接返回。

- 参数 `delta`：增量，转为 Int64 后累加；Counter 应为非负，UpDownCounter 可正可负。
- 参数 `tags`：随测量转发给监听者；内核不按标签分组。
#### `UpDownCounterCore::Current`（方法）

```cpp
Int64 Current() const noexcept
```

读取当前净值。

- 返回：最后一次原子更新的净值，无滑动窗口；并发写入下不是全局一致快照。
#### `HistogramCore`（类型）

```cpp
class HistogramCore final : public Instrument {
```

类型 `HistogramCore`：职责与用法见下列公开成员。

#### `HistogramCore::HistogramCore`（方法）

```cpp
HistogramCore(const String& name, const String& unit, const String& description, const String& ownerName) : Instrument(name, unit, description, ownerName, InstrumentKind::Histogram) , count(0) , sum(0.0)
```

构造 `HistogramCore`：按参数初始化实例。

- 参数 `name`：输入参数 `name`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 参数 `ownerName`：输入参数 `ownerName`。
#### `HistogramCore::Record`（方法）

```cpp
void Record(T value, const MetricTags& tags)
```

记录一次采样：次数加一、总和以 CAS 累加，然后上报，禁用时直接返回。

- 参数 `value`：采样值，转为 double 累加；NaN / Inf 不校验，会污染总和。
- 参数 `tags`：随测量转发给监听者；内核不按标签分桶。
#### `HistogramCore::Count`（方法）

```cpp
Int64 Count() const noexcept
```

读取累计记录次数。

- 返回：从创建起的记录次数；与 Sum 分开读取，并发下二者不保证是同一快照。
#### `HistogramCore::Sum`（方法）

```cpp
double Sum() const noexcept
```

读取采样值总和。

- 返回：所有采样值之和，无分桶与滑动窗口；若曾记录 NaN 则结果为 NaN。
#### `ObservableGaugeCore`（类型）

```cpp
class ObservableGaugeCore final : public Instrument {
```

类型 `ObservableGaugeCore`：职责与用法见下列公开成员。

#### `ObservableGaugeCore::ObservableGaugeCore`（方法）

```cpp
ObservableGaugeCore(const String& name, const String& unit, const String& description, const String& ownerName, Delegate<T()> valueProvider) : Instrument(name, unit, description, ownerName, InstrumentKind::ObservableGauge) , provider(std::move(valueProvider))
```

构造 `ObservableGaugeCore`：按参数初始化实例。

- 参数 `name`：输入参数 `name`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 参数 `ownerName`：输入参数 `ownerName`。
- 参数 `valueProvider`：输入参数 `valueProvider`。
#### `ObservableGaugeCore::Observe`（方法）

```cpp
void Observe()
```

在取值函数有效且仪表启用时拉取一次当前值并上报（标签为空）。

#### `ObservableGaugeCore::Pull`（方法）

```cpp
void Pull() override
```

监听方拉取入口，直接委托 Observe()。

#### `Counter`（类型）

```cpp
class Counter {
```

类型 `Counter`：职责与用法见下列公开成员。

#### `Counter::Counter`（方法）

```cpp
explicit Counter(Memory::SharedPointer<Implementation::CounterCore<T>> instrumentCore) : core(std::move(instrumentCore))
```

由内核指针构造计数句柄。

- 参数 `instrumentCore`：非空内核指针；为空时 Add / Total 会解引用空指针。
#### `Counter::Add`（方法）

```cpp
void Add(T delta)
```

以空标签累加一次增量，等价于 Add(delta, MetricTags())。

- 参数 `delta`：增量，转为 Int64 参与聚合；Counter 语义上应为非负，UpDownCounter 可为负。
#### `Counter::Add`（方法）

```cpp
void Add(T delta, const MetricTags& tags)
```

累加增量并把标签随测量一起上报给监听者；内核不按标签分桶或聚合。

- 参数 `delta`：增量，转为 Int64；Counter 应为非负，UpDownCounter 可为负。
- 参数 `tags`：随测量转发的标签列表；句柄不持有它，高基数标签不会在库内累积状态。
#### `Counter::Add`（方法）

```cpp
void Add(T delta, std::initializer_list<MetricTag> tags)
```

用初始化列表提供标签的 Add 重载，先构造 MetricTags 再委托给标签版本。

- 参数 `delta`：增量，转为 Int64；Counter 应为非负，UpDownCounter 可为负。
- 参数 `tags`：临时标签列表，拷贝后转发；适合字面量写法。
#### `Counter::Total`（方法）

```cpp
Int64 Total() const noexcept
```

读取内核累计总量。

- 返回：从创建起的累计和，无滑动窗口；并发写入下是读取瞬间的近似值。
#### `Counter::Name`（方法）

```cpp
const String& Name() const noexcept
```

读取仪表名称，用于区分同一 Meter 下的不同指标。

- 返回：创建时传入名称的常量引用，生命周期随共享内核。
#### `Counter::Unit`（方法）

```cpp
const String& Unit() const noexcept
```

读取单位字符串。

- 返回：创建时传入的单位，空串表示未指定。
#### `Counter::Description`（方法）

```cpp
const String& Description() const noexcept
```

读取描述文本。

- 返回：创建时传入的描述，空串表示未指定。
#### `Counter::IsEnabled`（方法）

```cpp
bool IsEnabled() const noexcept
```

读取内核启用状态。

- 返回：当前标志；新建仪表默认 true，可由任一共享句柄关闭。
#### `Counter::SetEnabled`（方法）

```cpp
void SetEnabled(bool value) noexcept
```

设置启用状态，委托给共享内核。

- 参数 `value`：true 开启上报，false 关闭；对所有共享句柄同时生效。
#### `Counter::Info`（方法）

```cpp
const Instrument& Info() const noexcept
```

读取内核仪表对象，以获取 Kind、Unit、MeterName 等元数据。

- 返回：共享内核的常量引用；本句柄析构后仍可由其他持有者保有。
#### `UpDownCounter`（类型）

```cpp
class UpDownCounter {
```

类型 `UpDownCounter`：职责与用法见下列公开成员。

#### `UpDownCounter::UpDownCounter`（方法）

```cpp
explicit UpDownCounter(Memory::SharedPointer<Implementation::UpDownCounterCore<T>> instrumentCore) : core(std::move(instrumentCore))
```

由内核指针构造可增减计数句柄。

- 参数 `instrumentCore`：非空内核指针；为空时 Add / Current 会解引用空指针。
#### `UpDownCounter::Add`（方法）

```cpp
void Add(T delta)
```

以空标签累加一次增量，等价于 Add(delta, MetricTags())。

- 参数 `delta`：增量，转为 Int64 参与聚合；Counter 语义上应为非负，UpDownCounter 可为负。
#### `UpDownCounter::Add`（方法）

```cpp
void Add(T delta, const MetricTags& tags)
```

累加增量并把标签随测量一起上报给监听者；内核不按标签分桶或聚合。

- 参数 `delta`：增量，转为 Int64；Counter 应为非负，UpDownCounter 可为负。
- 参数 `tags`：随测量转发的标签列表；句柄不持有它，高基数标签不会在库内累积状态。
#### `UpDownCounter::Add`（方法）

```cpp
void Add(T delta, std::initializer_list<MetricTag> tags)
```

用初始化列表提供标签的 Add 重载，先构造 MetricTags 再委托给标签版本。

- 参数 `delta`：增量，转为 Int64；Counter 应为非负，UpDownCounter 可为负。
- 参数 `tags`：临时标签列表，拷贝后转发；适合字面量写法。
#### `UpDownCounter::Current`（方法）

```cpp
Int64 Current() const noexcept
```

读取内核当前净值。

- 返回：可增可减的累计净值，无时间窗口；并发写入下是读取瞬间的近似值。
#### `UpDownCounter::Name`（方法）

```cpp
const String& Name() const noexcept
```

读取仪表名称，用于区分同一 Meter 下的不同指标。

- 返回：创建时传入名称的常量引用，生命周期随共享内核。
#### `UpDownCounter::Info`（方法）

```cpp
const Instrument& Info() const noexcept
```

读取内核仪表对象，以获取 Kind、Unit、MeterName 等元数据。

- 返回：共享内核的常量引用；本句柄析构后仍可由其他持有者保有。
#### `Histogram`（类型）

```cpp
class Histogram {
```

类型 `Histogram`：职责与用法见下列公开成员。

#### `Histogram::Histogram`（方法）

```cpp
explicit Histogram(Memory::SharedPointer<Implementation::HistogramCore<T>> instrumentCore) : core(std::move(instrumentCore))
```

由内核指针构造直方图句柄。

- 参数 `instrumentCore`：非空内核指针；为空时 Record / Count / Sum 会解引用空指针。
#### `Histogram::Record`（方法）

```cpp
void Record(T value)
```

以空标签记录一次采样。

- 参数 `value`：采样值，转为 double 累加；仪表禁用时该值被丢弃。
#### `Histogram::Record`（方法）

```cpp
void Record(T value, const MetricTags& tags)
```

记录一次采样并把标签随测量转发给监听者。

- 参数 `value`：采样值，转为 double；NaN / Inf 不校验。
- 参数 `tags`：标签列表，按引用传入不持有；内核不按它分桶。
#### `Histogram::Record`（方法）

```cpp
void Record(T value, std::initializer_list<MetricTag> tags)
```

用初始化列表提供标签的 Record 重载。

- 参数 `value`：采样值，转为 double 累加。
- 参数 `tags`：临时标签列表，拷贝后转发给监听者。
#### `Histogram::Count`（方法）

```cpp
Int64 Count() const noexcept
```

读取累计记录次数。

- 返回：从创建起的记录次数；并发下与 Sum 不构成同一快照。
#### `Histogram::Sum`（方法）

```cpp
double Sum() const noexcept
```

读取采样值总和。

- 返回：所有采样值之和，无分桶与滑动窗口；曾记录 NaN 时结果为 NaN。
#### `Histogram::Name`（方法）

```cpp
const String& Name() const noexcept
```

读取仪表名称，用于区分同一 Meter 下的不同指标。

- 返回：创建时传入名称的常量引用，生命周期随共享内核。
#### `Histogram::Info`（方法）

```cpp
const Instrument& Info() const noexcept
```

读取内核仪表对象，以获取 Kind、Unit、MeterName 等元数据。

- 返回：共享内核的常量引用；本句柄析构后仍可由其他持有者保有。
#### `ObservableGauge`（类型）

```cpp
class ObservableGauge {
```

类型 `ObservableGauge`：职责与用法见下列公开成员。

#### `ObservableGauge::ObservableGauge`（方法）

```cpp
explicit ObservableGauge( Memory::SharedPointer<Implementation::ObservableGaugeCore<T>> instrumentCore) : core(std::move(instrumentCore))
```

构造 `ObservableGauge`：按参数初始化实例。

- 参数 `instrumentCore`：输入参数 `instrumentCore`。
#### `ObservableGauge::Observe`（方法）

```cpp
void Observe()
```

手动触发一次异步仪表拉取；仅取值函数有效且启用时才上报。

#### `ObservableGauge::Name`（方法）

```cpp
const String& Name() const noexcept
```

读取仪表名称，用于区分同一 Meter 下的不同指标。

- 返回：创建时传入名称的常量引用，生命周期随共享内核。
#### `ObservableGauge::Info`（方法）

```cpp
const Instrument& Info() const noexcept
```

读取内核仪表对象，以获取 Kind、Unit、MeterName 等元数据。

- 返回：共享内核的常量引用；本句柄析构后仍可由其他持有者保有。
#### `Meter`（类型）

```cpp
class Meter {
```

类型 `Meter`：职责与用法见下列公开成员。

#### `Meter::Meter`（方法）

```cpp
explicit Meter(const String& name, const String& version = String("1.0.0")) : meterName(name) , meterVersion(version)
```

创建指标来源；名称与版本创建后不可更改。

- 参数 `name`：来源名称，建议全局唯一（如模块或程序集名）。
- 参数 `version`：版本字符串，默认 "1.0.0"。
#### `Meter::Meter`（方法）

```cpp
Meter(const Meter&)
```

构造 `Meter`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Meter&`。
#### `Meter::operator`（方法）

```cpp
Meter& operator=(const Meter&)
```

禁止赋值；Meter 持有互斥量且是仪表的归属身份。

#### `Meter::Name`（方法）

```cpp
const String& Name() const noexcept
```

读取来源名称。

- 返回：构造时传入的名称常量引用。
#### `Meter::Version`（方法）

```cpp
const String& Version() const noexcept
```

读取来源版本。

- 返回：构造时传入的版本字符串；默认 "1.0.0"。
#### `Meter::InstrumentCount`（方法）

```cpp
SizeType InstrumentCount() const
```

读取已登记仪表数量。

- 返回：持锁读取的仪表数；与仪表创建并发时是某一瞬间的近似值。
#### `Meter::CreateCounter`（方法）

```cpp
Counter<T> CreateCounter(const String& name, const String& unit = String(), const String& description = String())
```

函数 `CreateCounter`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 返回：操作结果。
#### `Meter::CreateUpDownCounter`（方法）

```cpp
UpDownCounter<T> CreateUpDownCounter(const String& name, const String& unit = String(), const String& description = String())
```

函数 `CreateUpDownCounter`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 返回：操作结果。
#### `Meter::CreateHistogram`（方法）

```cpp
Histogram<T> CreateHistogram(const String& name, const String& unit = String(), const String& description = String())
```

函数 `CreateHistogram`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 返回：操作结果。
#### `Meter::CreateObservableGauge`（方法）

```cpp
ObservableGauge<T> CreateObservableGauge(const String& name, Delegate<T()> provider, const String& unit = String(), const String& description = String())
```

函数 `CreateObservableGauge`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `provider`：输入参数 `provider`。
- 参数 `unit`：输入参数 `unit`。
- 参数 `description`：输入参数 `description`。
- 返回：操作结果。
#### `Meter::ObserveAll`（方法）

```cpp
void ObserveAll()
```

让所有异步仪表各拉取一次（同步仪表忽略）

- 说明：先在锁内复制仪表列表再逐个拉取，避免持锁回调；取值函数抛出的异常不会被本函数捕获。
#### `MeterListener`（类型）

```cpp
class MeterListener {
```

类型 `MeterListener`：职责与用法见下列公开成员。

#### `MeterListener::void`（方法）

```cpp
Delegate<void(Instrument&, double, const MetricTags&)> MeasurementCallback
```

每次测量的回调：仪表、值、标签

#### `MeterListener::MeterListener`（方法）

```cpp
MeterListener() : started(false)
```

构造未启动的监听器；须调用 Start 才会收到测量。

#### `MeterListener::~MeterListener`（方法）

```cpp
~MeterListener()
```

析构时自动从全局表注销。

#### `MeterListener::MeterListener`（方法）

```cpp
MeterListener(const MeterListener&)
```

构造 `MeterListener`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const MeterListener&`。
#### `MeterListener::operator`（方法）

```cpp
MeterListener& operator=(const MeterListener&)
```

禁止赋值；全局表按地址登记监听器，拷贝语义无意义。

#### `MeterListener::Start`（方法）

```cpp
void Start()
```

注册到全局监听表；重复调用无副作用

#### `MeterListener::Dispose`（方法）

```cpp
void Dispose()
```

从全局监听表注销；未启动或重复调用无副作用。

#### `MeterListener::IsStarted`（方法）

```cpp
bool IsStarted() const noexcept
```

查询监听器是否已注册。

- 返回：true 表示已调用 Start 且未 Dispose；普通 bool 读取，非线程安全。
#### `MeterListener::PublishToAll`（方法）

```cpp
static void PublishToAll(Instrument& instrument, double value, const MetricTags& tags)
```

广播一次测量（内部使用；也可用于手动注入测试数据）

- 参数 `instrument`：产生测量的仪表，传给回调以便按 Kind / MeterName 区分。
- 参数 `value`：测量数值，原样传给回调。
- 参数 `tags`：标签列表，按引用转发；回调不应长期持有它。
#### `Publish`（方法）

```cpp
inline void Instrument::Publish(double value, const MetricTags& tags)
```

函数 `Publish`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `tags`：输入参数 `tags`。
- 返回：操作结果。
## ASL/Diagnostics/PercentileFromSorted.h

#### `PercentileFromSorted`（类型）

```cpp
class PercentileFromSorted final {
```

已排序样本的分位数（线性插值）。

- 说明：采用与常见监控系统一致的线性插值定义：位置 p*(n-1)， 取相邻两点按小数部分加权，因此不需要复制或再排序样本。
#### `PercentileFromSorted::PercentileFromSorted`（方法）

```cpp
PercentileFromSorted()
```

静态类，禁止实例化。

#### `PercentileFromSorted::Value`（方法）

```cpp
static double Value(const double* sorted, SizeType count, double percentile) noexcept
```

计算分位数。

- 参数 `sorted`：升序样本。
- 参数 `count`：样本数。
- 参数 `percentile`：分位（0-100）。
- 返回：分位值；空样本返回 0。
#### `PercentileFromSorted::Median`（方法）

```cpp
static double Median(const double* sorted, SizeType count) noexcept
```

中位数。

- 参数 `sorted`：升序样本。
- 参数 `count`：样本数。
- 返回：中位数。
#### `PercentileFromSorted::InterquartileRange`（方法）

```cpp
static double InterquartileRange(const double* sorted, SizeType count) noexcept
```

四分位距（75% - 25%）。

- 参数 `sorted`：升序样本。
- 参数 `count`：样本数。
- 返回：四分位距。
#### `PercentileFromSorted::IndexOf`（方法）

```cpp
static SizeType IndexOf(SizeType count, double percentile) noexcept
```

取指定分位对应的样本下标（不插值）。

- 参数 `count`：样本数。
- 参数 `percentile`：分位（0-100）。
- 返回：下标。
## ASL/Diagnostics/PercentileRank.h

#### `PercentileRank`（类型）

```cpp
class PercentileRank final {
```

有序样本百分位排名工具。

#### `PercentileRank::PercentileRank`（方法）

```cpp
PercentileRank()
```

静态类，禁止实例化。

#### `PercentileRank::Percent`（方法）

```cpp
static SizeType Percent(const Int32* sorted, SizeType count, Int32 value)
```

计算有序样本中小于等于给定值的元素百分比（0-100）。

- 参数 `sorted`：升序样本数组。
- 参数 `count`：样本个数。
- 参数 `value`：目标值。
- 返回：百分位排名；空样本返回 0。
## ASL/Diagnostics/Process.h

#### `ProcessStartInfo`（类型）

```cpp
class ProcessStartInfo {
```

类型 `ProcessStartInfo`：职责与用法见下列公开成员。

#### `ProcessStartInfo::ProcessStartInfo`（方法）

```cpp
ProcessStartInfo() : CreateNoWindow(true) , UseShellExecute(false) , InheritHandles(false) , RedirectStandardOutput(false) , RedirectStandardError(false) , RedirectStandardInput(false)
```

提供 `ProcessStartInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ProcessStartInfo::ProcessStartInfo`（方法）

```cpp
explicit ProcessStartInfo(String fileName) : FileName(std::move(fileName)) , CreateNoWindow(true) , UseShellExecute(false) , InheritHandles(false) , RedirectStandardOutput(false) , RedirectStandardError(false) , RedirectStandardInput(false)
```

提供 `ProcessStartInfo` 相关的功能；具体语义见实现。

- 参数 `fileName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ProcessPipeHandle`（别名）

```cpp
using ProcessPipeHandle = HANDLE
```

别名 `ProcessPipeHandle`：等价于声明中的目标类型。

#### `CloseProcessPipe`（方法）

```cpp
inline void CloseProcessPipe(ProcessPipeHandle handle) noexcept
```

执行 `CloseProcessPipe` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `handle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ProcessPipeHandle`（别名）

```cpp
using ProcessPipeHandle = int
```

别名 `ProcessPipeHandle`：等价于声明中的目标类型。

#### `CloseProcessPipe`（方法）

```cpp
inline void CloseProcessPipe(ProcessPipeHandle handle) noexcept
```

执行 `CloseProcessPipe` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `handle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PumpProcessPipe`（方法）

```cpp
inline void PumpProcessPipe(ProcessPipeHandle handle, Collections::List<Byte>& sink, std::mutex& mutex, bool& finished) noexcept
```

把管道里的数据一直抽到 EOF，追加进 sink。 必须是"边跑边读"：子进程写满管道缓冲（Windows 默认 64KB）就会阻塞在 write 上，如果父进程等它退出之后才开始读，双方一起卡死。

#### `ProcessRedirectState`（类型）

```cpp
class ProcessRedirectState {
```

重定向的共享状态。 读取线程持有一份 SharedPointer，所以 Process 先析构也不会把状态拆掉—— 线程跑完自然释放。析构里**只 detach 不 join**：子进程要是长期不退出， join 会把调用方（可能是 Process 的析构）直接挂死。

#### `ProcessRedirectState::mutex`（字段）

```cpp
std::mutex mutex
```

保存 `mutex` 的状态；类型与取值范围见声明。

#### `ProcessRedirectState::output`（字段）

```cpp
Collections::List<Byte> output
```

保存 `output` 的状态；类型与取值范围见声明。

#### `ProcessRedirectState::error`（字段）

```cpp
Collections::List<Byte> error
```

保存 `error` 的状态；类型与取值范围见声明。

#### `ProcessRedirectState::outputThread`（字段）

```cpp
std::thread outputThread
```

保存 `outputThread` 的状态；类型与取值范围见声明。

#### `ProcessRedirectState::errorThread`（字段）

```cpp
std::thread errorThread
```

保存 `errorThread` 的状态；类型与取值范围见声明。

#### `ProcessRedirectState::outputFinished`（字段）

```cpp
bool outputFinished = false
```

保存 `outputFinished` 的状态；类型与取值范围见声明。

#### `ProcessRedirectState::errorFinished`（字段）

```cpp
bool errorFinished = false
```

保存 `errorFinished` 的状态；类型与取值范围见声明。

#### `ProcessRedirectState::inputWrite`（字段）

```cpp
ProcessPipeHandle inputWrite = nullptr
```

字段 `inputWrite`：保存所属类型的状态。

#### `ProcessRedirectState::inputWrite`（字段）

```cpp
ProcessPipeHandle inputWrite = -1
```

字段 `inputWrite`：保存所属类型的状态。

#### `ProcessRedirectState::~ProcessRedirectState`（方法）

```cpp
~ProcessRedirectState()
```

提供 `~ProcessRedirectState` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ProcessRedirectState::Detach`（方法）

```cpp
void Detach() noexcept
```

提供 `Detach` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ProcessRedirectState::JoinOutput`（方法）

```cpp
void JoinOutput() noexcept
```

提供 `JoinOutput` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ProcessRedirectState::JoinError`（方法）

```cpp
void JoinError() noexcept
```

提供 `JoinError` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process`（类型）

```cpp
class Process {
```

类型 `Process`：职责与用法见下列公开成员。

#### `Process::Process`（方法）

```cpp
Process() noexcept : processId(0) , nativeHandle(nullptr) , ownsHandle(false) , exitStateKnown(false) , cachedExitCode(0)
```

提供 `Process` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::Process`（方法）

```cpp
explicit Process(UInt32 id) noexcept : processId(id) , nativeHandle(nullptr) , ownsHandle(false) , exitStateKnown(false) , cachedExitCode(0)
```

包装一个已存在的 pid（不接管其生命周期）

- 参数 `id`：外部标识符，用于在堆或表中稳定定位元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::~Process`（方法）

```cpp
~Process()
```

提供 `~Process` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::Process`（方法）

```cpp
Process(const Process&)
```

构造 `Process`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Process&`。
#### `Process::operator`（方法）

```cpp
Process& operator=(const Process&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Process::Process`（方法）

```cpp
Process(Process&& other) noexcept : processId(other.processId) , nativeHandle(other.nativeHandle) , ownsHandle(other.ownsHandle) , exitStateKnown(other.exitStateKnown) , cachedExitCode(other.cachedExitCode) , redirect(std::move(other.redirect))
```

提供 `Process` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::operator`（方法）

```cpp
Process& operator=(Process&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Process::CloseHandleIfOwned`（方法）

```cpp
void CloseHandleIfOwned() noexcept
```

执行 `CloseHandleIfOwned` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::GetCurrentProcess`（方法）

```cpp
static Process GetCurrentProcess()
```

获取 `GetCurrentProcess` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Process::Start`（方法）

```cpp
static Process Start(const ProcessStartInfo& info)
```

启动子进程；失败时返回的 Process 的 Id() == 0

- 参数 `info`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Process::Id`（方法）

```cpp
UInt32 Id() const noexcept
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Process::MainModulePath`（方法）

```cpp
String MainModulePath() const
```

可执行文件全路径

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Process::ProcessName`（方法）

```cpp
String ProcessName() const
```

只取文件名部分（不含目录与扩展名后的内容）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Process::WorkingSet64`（方法）

```cpp
Int64 WorkingSet64() const
```

提供 `WorkingSet64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::PrivateMemorySize64`（方法）

```cpp
Int64 PrivateMemorySize64() const
```

提供 `PrivateMemorySize64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::PeakWorkingSet64`（方法）

```cpp
Int64 PeakWorkingSet64() const
```

提供 `PeakWorkingSet64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::TotalProcessorTime`（方法）

```cpp
Time::TimeSpan TotalProcessorTime() const
```

用户态 + 内核态 CPU 时间

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::StartTime`（方法）

```cpp
Time::DateTime StartTime() const
```

进程启动时间（本地时间）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::ThreadCount`（方法）

```cpp
UInt32 ThreadCount() const
```

提供 `ThreadCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::HasExited`（方法）

```cpp
bool HasExited()
```

判断当前对象是否具有 `HasExited` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Process::ExitCode`（方法）

```cpp
int ExitCode()
```

提供 `ExitCode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::HasRedirectedOutput`（方法）

```cpp
bool HasRedirectedOutput() const noexcept
```

是否有被接管的标准输出

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::HasRedirectedError`（方法）

```cpp
bool HasRedirectedError() const noexcept
```

判断当前对象是否具有 `HasRedirectedError` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Process::StandardOutput`（方法）

```cpp
String StandardOutput() const
```

子进程 stdout 的全部内容（UTF-8）。 会等抽干线程结束——也就是等到子进程关闭 stdout（通常是退出）为止。 想避免等待就先 WaitForExit()。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Process::StandardError`（方法）

```cpp
String StandardError() const
```

提供 `StandardError` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::WriteStandardInput`（方法）

```cpp
bool WriteStandardInput(const Byte* data, SizeType count)
```

往子进程的 stdin 写一段字节；没有重定向 stdin 或写入失败返回 false

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::WriteStandardInput`（方法）

```cpp
bool WriteStandardInput(const String& text)
```

执行 `WriteStandardInput` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::CloseStandardInput`（方法）

```cpp
void CloseStandardInput()
```

关掉子进程的 stdin（子进程读到 EOF 才会结束）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::CapturedResult`（类型）

```cpp
struct CapturedResult {
```

一次性跑完一个命令并取回全部输出（不经过 Shell）

#### `Process::CapturedResult::exitCode`（字段）

```cpp
int exitCode
```

保存 `exitCode` 的状态；类型与取值范围见声明。

#### `Process::CapturedResult::output`（字段）

```cpp
String output
```

保存 `output` 的状态；类型与取值范围见声明。

#### `Process::CapturedResult::error`（字段）

```cpp
String error
```

保存 `error` 的状态；类型与取值范围见声明。

#### `Process::CapturedResult::started`（字段）

```cpp
bool started = false
```

保存 `started` 的状态；类型与取值范围见声明。

#### `Process::Run`（方法）

```cpp
static CapturedResult Run(const ProcessStartInfo& info)
```

提供 `Run` 相关的功能；具体语义见实现。

- 参数 `info`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::WaitForExit`（方法）

```cpp
bool WaitForExit(int milliseconds = -1)
```

提供 `WaitForExit` 相关的功能；具体语义见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Process::Kill`（方法）

```cpp
bool Kill()
```

强制结束

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Diagnostics/PrometheusExporter.h

#### `PrometheusMetricKind`（类型）

```cpp
enum class PrometheusMetricKind : UInt8 {
```

Prometheus 指标类型（决定 # TYPE 行）。

#### `Counter`（枚举值）

```cpp
Counter
```

单调递增计数器（样本名带 _total）。

#### `Gauge`（枚举值）

```cpp
Gauge
```

可增可减的瞬时值。

#### `Histogram`（枚举值）

```cpp
Histogram
```

直方图（_bucket / _sum / _count 三件套）。

#### `Summary`（枚举值）

```cpp
Summary
```

摘要（分位数）。

#### `Untyped`（枚举值）

```cpp
Untyped
```

未声明类型。

#### `PrometheusLabel`（类型）

```cpp
struct PrometheusLabel {
```

一条标签（键 / 值）。

#### `PrometheusLabel::Key`（字段）

```cpp
String Key
```

标签名（导出时规范化）。

#### `PrometheusLabel::Value`（字段）

```cpp
String Value
```

标签值（导出时转义）。

#### `PrometheusLabel::PrometheusLabel`（方法）

```cpp
PrometheusLabel()
```

构造空标签。

#### `PrometheusLabel::PrometheusLabel`（方法）

```cpp
PrometheusLabel(const String& key, const String& value) : Key(key) , Value(value)
```

按键值构造。

- 参数 `key`：标签名。
- 参数 `value`：标签值。
#### `PrometheusLabels`（别名）

```cpp
using PrometheusLabels = Collections::List<PrometheusLabel>
```

标签列表。

#### `PrometheusSeries`（类型）

```cpp
struct PrometheusSeries {
```

一条待导出的样本。

#### `PrometheusSeries::Family`（字段）

```cpp
String Family
```

族名（用于 # HELP / # TYPE；为空时取样本名）。

#### `PrometheusSeries::Name`（字段）

```cpp
String Name
```

样本名（可带 _bucket / _sum / _count / _total 后缀）。

#### `PrometheusSeries::Kind`（字段）

```cpp
PrometheusMetricKind Kind = PrometheusMetricKind::Untyped
```

指标类型。

#### `PrometheusSeries::Help`（字段）

```cpp
String Help
```

帮助文本（为空则不输出 # HELP 行）。

#### `PrometheusSeries::Labels`（字段）

```cpp
PrometheusLabels Labels
```

标签。

#### `PrometheusSeries::Value`（字段）

```cpp
double Value = 0.0
```

样本值。

#### `PrometheusSeries::Order`（字段）

```cpp
SizeType Order
```

同一样本名下的顺序键（histogram 桶按数值升序）。

#### `PrometheusSeries::FamilyOrder`（字段）

```cpp
SizeType FamilyOrder
```

族内分组顺序键（histogram：bucket → sum → count）。

#### `PrometheusSeries::TimestampMs`（字段）

```cpp
Int64 TimestampMs
```

可选的毫秒时间戳。

#### `PrometheusSeries::HasTimestamp`（字段）

```cpp
bool HasTimestamp = false
```

是否输出时间戳。

#### `PrometheusExporter`（类型）

```cpp
class PrometheusExporter final {
```

Prometheus 文本格式导出器（线程安全）。

#### `PrometheusExporter::PrometheusExporter`（方法）

```cpp
PrometheusExporter()
```

构造空导出器。

#### `PrometheusExporter::PrometheusExporter`（方法）

```cpp
PrometheusExporter(const PrometheusExporter&)
```

禁止拷贝。

#### `PrometheusExporter::operator`（方法）

```cpp
PrometheusExporter& operator=(const PrometheusExporter&)
```

禁止拷贝赋值。

#### `PrometheusExporter::Clear`（方法）

```cpp
void Clear()
```

清空所有样本。

#### `PrometheusExporter::SeriesCount`（方法）

```cpp
SizeType SeriesCount() const
```

已登记样本数。

- 返回：样本数。
#### `PrometheusExporter::AddSample`（方法）

```cpp
void AddSample(const String& family, PrometheusMetricKind kind, const String& name, const PrometheusLabels& labels, double value, const String& help = String(), Int64 timestampMs = 0, bool hasTimestamp = false, SizeType order = 0, SizeType familyOrder = 0)
```

登记一条样本（名称与标签自动规范化）。

- 参数 `family`：族名；为空时取样本名。
- 参数 `kind`：指标类型。
- 参数 `name`：样本名。
- 参数 `labels`：标签。
- 参数 `value`：样本值。
- 参数 `help`：帮助文本。
- 参数 `timestampMs`：毫秒时间戳。
- 参数 `hasTimestamp`：是否输出时间戳。
- 参数 `order`：同一样本名内的顺序键。
- 参数 `familyOrder`：族内分组顺序键。
#### `PrometheusExporter::Render`（方法）

```cpp
String Render() const
```

渲染为 Prometheus 文本（末尾带换行）。

- 返回：文本；没有样本时返回空串。
#### `PrometheusExporter::NormalizeMetricName`（方法）

```cpp
static String NormalizeMetricName(StringView text)
```

规范化指标名（保留冒号，其余非法字符转 '_'）。

- 参数 `text`：原始名字。
- 返回：合法名字；空输入返回 "_"。
#### `PrometheusExporter::NormalizeLabelName`（方法）

```cpp
static String NormalizeLabelName(StringView text)
```

规范化标签名（不允许冒号）。

- 参数 `text`：原始名字。
- 返回：合法名字；空输入返回空串。
#### `PrometheusExporter::EscapeLabelValue`（方法）

```cpp
static String EscapeLabelValue(StringView text)
```

转义标签值。

- 参数 `text`：原始值。
- 返回：转义后的值。
#### `PrometheusExporter::EscapeHelp`（方法）

```cpp
static String EscapeHelp(StringView text)
```

转义 HELP 文本（反斜杠与换行）。

- 参数 `text`：原始文本。
- 返回：转义后的文本。
#### `PrometheusExporter::FormatValue`（方法）

```cpp
static String FormatValue(double value)
```

按 Prometheus 规则格式化浮点值。

- 参数 `value`：值。
- 返回：NaN / +Inf / -Inf 或十进制文本。
#### `PrometheusExporter::KindName`（方法）

```cpp
static const char* KindName(PrometheusMetricKind kind) noexcept
```

指标类型名。

- 参数 `kind`：类型。
- 返回：# TYPE 行使用的名字。
#### `PrometheusCollector`（类型）

```cpp
class PrometheusCollector final {
```

把 MeterListener 的测量值累积成可导出的 Prometheus 时序。

#### `PrometheusCollector::DefaultBuckets`（方法）

```cpp
static Collections::List<Float64> DefaultBuckets()
```

Prometheus 默认桶上界（秒）。

- 返回：升序桶列表。
#### `PrometheusCollector::PrometheusCollector`（方法）

```cpp
explicit PrometheusCollector(const Collections::List<Float64>& buckets = DefaultBuckets())
```

按桶上界构造收集器。

- 参数 `buckets`：桶上界；自动排序去重，负数与非有限值丢弃。
#### `PrometheusCollector::PrometheusCollector`（方法）

```cpp
PrometheusCollector(const PrometheusCollector&)
```

禁止拷贝。

#### `PrometheusCollector::operator`（方法）

```cpp
PrometheusCollector& operator=(const PrometheusCollector&)
```

禁止拷贝赋值。

#### `PrometheusCollector::Install`（方法）

```cpp
void Install(MeterListener& listener)
```

接管监听器的回调并启动监听（收集器须比监听器活得久）。

- 参数 `listener`：监听器。
#### `PrometheusCollector::OnMeasurement`（方法）

```cpp
void OnMeasurement(Instrument& instrument, double value, const MetricTags& tags)
```

处理一次测量（也可手动注入）。

- 参数 `instrument`：仪表。
- 参数 `value`：测量值（增量 / 当前值 / 单次观测，依仪表类型而定）。
- 参数 `tags`：标签。
#### `PrometheusCollector::Clear`（方法）

```cpp
void Clear()
```

清空所有累积值。

#### `PrometheusCollector::SeriesCount`（方法）

```cpp
SizeType SeriesCount() const
```

累积的时序数（不含直方图拆分出的桶 / sum / count）。

- 返回：时序数。
#### `PrometheusCollector::Render`（方法）

```cpp
String Render() const
```

渲染当前快照（不清除累积值）。

- 返回：Prometheus 文本。
## ASL/Diagnostics/RateFromCounts.h

#### `RateFromCounts`（类型）

```cpp
class RateFromCounts final {
```

计数速率换算工具。

#### `RateFromCounts::RateFromCounts`（方法）

```cpp
RateFromCounts()
```

静态类，禁止实例化。

#### `RateFromCounts::Compute`（方法）

```cpp
static UInt64 Compute(UInt64 count, UInt64 elapsedMillis)
```

按计数与耗时毫秒换算每秒速率（整数除法）。

- 参数 `count`：完成的事件数。
- 参数 `elapsedMillis`：经过的毫秒数。
- 返回：每秒事件数；耗时为 0 返回 0。
## ASL/Diagnostics/RollingMetricKernels.h

#### `RollingMetricKernels`（类型）

```cpp
class RollingMetricKernels final {
```

滑动窗口指标环形缓冲内核内核。

#### `RollingMetricKernels::RollingMetricKernels`（方法）

```cpp
RollingMetricKernels()
```

静态类，禁止实例化。

#### `RollingMetricKernels::Push`（方法）

```cpp
static bool Push(UInt64* ring, SizeType capacity, SizeType& head, SizeType& count, UInt64 value)
```

向滑动窗口写入样本。

- 参数 `ring`：环形缓冲。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：当前数量。
- 参数 `value`：新样本。
- 返回：容量非零返回 true。
#### `RollingMetricKernels::Mean`（方法）

```cpp
static double Mean(const UInt64* ring, SizeType capacity, SizeType head, SizeType count) noexcept
```

计算窗口样本均值。

- 参数 `ring`：环形缓冲。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：当前数量。
- 返回：均值，空窗口返回 0。
#### `RollingMetricKernels::MinMax`（方法）

```cpp
static bool MinMax(const UInt64* ring, SizeType capacity, SizeType head, SizeType count, UInt64& minValue, UInt64& maxValue) noexcept
```

求窗口最小与最大值。

- 参数 `ring`：环形缓冲。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：当前数量。
- 参数 `minValue`：输出最小值。
- 参数 `maxValue`：输出最大值。
- 返回：非空返回 true。
## ASL/Diagnostics/SampleSummary.h

#### `SampleSummary`（类型）

```cpp
class SampleSummary final {
```

样本概要统计工具工具。

#### `SampleSummary::SampleSummary`（方法）

```cpp
SampleSummary()
```

静态类，禁止实例化。

#### `SampleSummary::Stats`（类型）

```cpp
struct Stats {
```

样本概要统计结果。

#### `SampleSummary::Stats::Min`（字段）

```cpp
UInt64 Min
```

最小值。

#### `SampleSummary::Stats::Max`（字段）

```cpp
UInt64 Max
```

最大值。

#### `SampleSummary::Stats::Mean`（字段）

```cpp
UInt64 Mean
```

整数均值。

#### `SampleSummary::Stats::Last`（字段）

```cpp
UInt64 Last
```

末样本值。

#### `SampleSummary::Stats::Delta`（字段）

```cpp
UInt64 Delta
```

末值减首值（回落时 0）。

#### `SampleSummary::Stats::Count`（字段）

```cpp
SizeType Count
```

样本个数。

#### `SampleSummary::Compute`（方法）

```cpp
static bool Compute(const UInt64* samples, SizeType count, Stats& stats) noexcept
```

计算无符号样本概要。

- 参数 `samples`：样本数组。
- 参数 `count`：样本个数。
- 参数 `stats`：输出统计。
- 返回：非空返回 true。
#### `SampleSummary::Range`（方法）

```cpp
static UInt64 Range(const Stats& stats) noexcept
```

返回极差。

- 参数 `stats`：统计数据。
- 返回：最大值减最小值。
#### `SampleSummary::Normalize`（方法）

```cpp
static SizeType Normalize(const UInt64* samples, SizeType count, UInt32* output, UInt32 scale = 1000) noexcept
```

把样本线性归一化到 [0, scale]。

- 参数 `samples`：样本数组。
- 参数 `count`：样本个数。
- 参数 `output`：输出数组。
- 参数 `scale`：目标上界。
- 返回：输出个数；参数非法返回 0。
#### `SampleSummary::CountGreater`（方法）

```cpp
static SizeType CountGreater(const UInt64* samples, SizeType count, UInt64 threshold) noexcept
```

统计严格大于阈值的样本个数。

- 参数 `samples`：样本数组。
- 参数 `count`：样本个数。
- 参数 `threshold`：阈值。
- 返回：个数。
## ASL/Diagnostics/SeverityThreshold.h

#### `SeverityThreshold`（类型）

```cpp
class SeverityThreshold final {
```

日志级别阈值判定工具。

#### `SeverityThreshold::SeverityThreshold`（方法）

```cpp
SeverityThreshold()
```

静态类，禁止实例化。

#### `SeverityThreshold::Allows`（方法）

```cpp
static bool Allows(UInt8 severity, UInt8 threshold)
```

判断给定严重级别是否达到输出阈值（数值越小越严重）。

- 参数 `severity`：日志严重级别。
- 参数 `threshold`：允许输出的最低严重数值。
- 返回：severity 小于等于 threshold 返回 true。
## ASL/Diagnostics/StackTrace.h

#### `StackFrame`（类型）

```cpp
class StackFrame {
```

类型 `StackFrame`：职责与用法见下列公开成员。

#### `StackFrame::StackFrame`（方法）

```cpp
StackFrame() noexcept : instructionAddress(nullptr) , nativeOffset(0)
```

提供 `StackFrame` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackFrame::StackFrame`（方法）

```cpp
explicit StackFrame(void* address, Int32 offset = 0) noexcept : instructionAddress(address) , nativeOffset(offset)
```

提供 `StackFrame` 相关的功能；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackFrame::Address`（方法）

```cpp
void* Address() const noexcept
```

提供 `Address` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackFrame::GetNativeOffset`（方法）

```cpp
Int32 GetNativeOffset() const noexcept
```

相对所在模块基址的偏移（不可解析时为 0）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackFrame::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `StackFrame::GetModuleName`（方法）

```cpp
String GetModuleName() const
```

所在模块的文件名（不含路径）；解析失败返回空串

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `StackFrame::GetMethodName`（方法）

```cpp
String GetMethodName() const
```

尽力解析的函数名（POSIX: dladdr；Windows 无符号表时返回空串）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `StackFrame::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `StackTrace`（类型）

```cpp
class StackTrace {
```

类型 `StackTrace`：职责与用法见下列公开成员。

#### `StackTrace::MaxFrames`（字段）

```cpp
static constexpr SizeType MaxFrames = 64
```

保存 `MaxFrames` 的状态；类型与取值范围见声明。

#### `StackTrace::StackTrace`（方法）

```cpp
explicit StackTrace(SizeType skipFrames = 1) : frameCount(0)
```

skipFrames：跳过最近的若干帧（默认跳过 StackTrace 自身这一帧）

- 参数 `skipFrames`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackTrace::FrameCount`（方法）

```cpp
SizeType FrameCount() const noexcept
```

提供 `FrameCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackTrace::GetFrame`（方法）

```cpp
const StackFrame& GetFrame(SizeType index) const noexcept
```

获取 `GetFrame` 对应的值；只读，不改变对象状态。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `StackTrace::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Diagnostics/StatusSummary.h

#### `AggregateStatus`（类型）

```cpp
enum class AggregateStatus : UInt8 {
```

聚合状态级别。

#### `Ok`（枚举值）

```cpp
Ok = 0
```

全部正常。

#### `Warning`（枚举值）

```cpp
Warning = 1
```

存在警告。

#### `Error`（枚举值）

```cpp
Error = 2
```

存在错误。

#### `StatusSummary`（类型）

```cpp
class StatusSummary final {
```

状态计数器。

#### `StatusSummary::StatusSummary`（方法）

```cpp
StatusSummary()
```

构造空汇总。

#### `StatusSummary::Add`（方法）

```cpp
void Add(AggregateStatus status) noexcept
```

记录一个状态。

- 参数 `status`：状态。
#### `StatusSummary::Merge`（方法）

```cpp
void Merge(const StatusSummary& other) noexcept
```

合并另一个汇总。

- 参数 `other`：被合并对象。
#### `StatusSummary::Reset`（方法）

```cpp
void Reset() noexcept
```

清空计数。

#### `StatusSummary::OkCount`（方法）

```cpp
SizeType OkCount() const noexcept
```

Ok 数量。

- 返回：计数。
#### `StatusSummary::WarningCount`（方法）

```cpp
SizeType WarningCount() const noexcept
```

Warning 数量。

- 返回：计数。
#### `StatusSummary::ErrorCount`（方法）

```cpp
SizeType ErrorCount() const noexcept
```

Error 数量。

- 返回：计数。
#### `StatusSummary::Total`（方法）

```cpp
SizeType Total() const noexcept
```

总数量。

- 返回：三者之和。
#### `StatusSummary::Worst`（方法）

```cpp
AggregateStatus Worst() const noexcept
```

最差状态。

- 返回：存在错误返回 Error，否则存在警告返回 Warning，否则 Ok。
## ASL/Diagnostics/Stopwatch.h

#### `Time::TimeSpan`（别名）

```cpp
using Time::TimeSpan
```

别名 `Time::TimeSpan`：等价于声明中的目标类型。

#### `QueryPerformanceTicks`（方法）

```cpp
inline Int64 QueryPerformanceTicks() noexcept
```

单调计数器当前值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `QueryPerformanceFrequency`（方法）

```cpp
inline Int64 QueryPerformanceFrequency() noexcept
```

每秒的计数器刻度数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CounterToTimeSpanTicks`（方法）

```cpp
inline Int64 CounterToTimeSpanTicks(Int64 counterDelta) noexcept
```

把计数器差值换算成 TimeSpan tick（100ns）

- 参数 `counterDelta`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch`（类型）

```cpp
class Stopwatch final {
```

类型 `Stopwatch`：职责与用法见下列公开成员。

#### `Stopwatch::Stopwatch`（方法）

```cpp
Stopwatch() noexcept : startCounter(0) , accumulatedTicks(0) , running(false)
```

提供 `Stopwatch` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::StartNew`（方法）

```cpp
static Stopwatch StartNew() noexcept
```

创建并立即开始计时

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::Start`（方法）

```cpp
void Start() noexcept
```

提供 `Start` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::Stop`（方法）

```cpp
void Stop() noexcept
```

提供 `Stop` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::Restart`（方法）

```cpp
void Restart() noexcept
```

清零并继续计时（未在运行则同时开始）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::IsRunning`（方法）

```cpp
bool IsRunning() const noexcept
```

判断 `IsRunning` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Stopwatch::Elapsed`（方法）

```cpp
TimeSpan Elapsed() const noexcept
```

提供 `Elapsed` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::ElapsedTicks`（方法）

```cpp
Int64 ElapsedTicks() const noexcept
```

提供 `ElapsedTicks` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::ElapsedMilliseconds`（方法）

```cpp
double ElapsedMilliseconds() const noexcept
```

提供 `ElapsedMilliseconds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::ElapsedSeconds`（方法）

```cpp
double ElapsedSeconds() const noexcept
```

提供 `ElapsedSeconds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stopwatch::ElapsedMicroseconds`（方法）

```cpp
double ElapsedMicroseconds() const noexcept
```

提供 `ElapsedMicroseconds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScopedTimer`（类型）

```cpp
class ScopedTimer {
```

作用域计时：构造时启动、析构时停止，并把结果累加到目标变量

#### `ScopedTimer::ScopedTimer`（方法）

```cpp
explicit ScopedTimer(double& target) noexcept : targetMilliseconds(&target)
```

提供 `ScopedTimer` 相关的功能；具体语义见实现。

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ScopedTimer::ScopedTimer`（方法）

```cpp
ScopedTimer(const ScopedTimer&)
```

构造 `ScopedTimer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ScopedTimer&`。
#### `ScopedTimer::operator`（方法）

```cpp
ScopedTimer& operator=(const ScopedTimer&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ScopedTimer::~ScopedTimer`（方法）

```cpp
~ScopedTimer()
```

提供 `~ScopedTimer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Diagnostics/StopwatchKernels.h

#### `StopwatchKernels`（类型）

```cpp
class StopwatchKernels final {
```

计时与比例换算内核工具。

#### `StopwatchKernels::StopwatchKernels`（方法）

```cpp
StopwatchKernels()
```

静态类，禁止实例化。

#### `StopwatchKernels::ElapsedMillis`（方法）

```cpp
static UInt64 ElapsedMillis(UInt64 startTicks, UInt64 endTicks, UInt64 ticksPerSecond) noexcept
```

按频率把起止 tick 差换算为毫秒。

- 参数 `startTicks`：起始 tick。
- 参数 `endTicks`：结束 tick。
- 参数 `ticksPerSecond`：每秒 tick 数。
- 返回：毫秒数；参数非法返回 0。
#### `StopwatchKernels::FormatElapsed`（方法）

```cpp
static SizeType FormatElapsed(UInt64 millis, String& output)
```

把毫秒格式化为 mm:ss.mmm。

- 参数 `millis`：毫秒数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `StopwatchKernels::BasisPoints`（方法）

```cpp
static UInt32 BasisPoints(UInt64 part, UInt64 total) noexcept
```

把部分/总量换算为万分比整数。

- 参数 `part`：部分量。
- 参数 `total`：总量。
- 返回：万分比（向下取整）；总量为 0 返回 0。
#### `StopwatchKernels::Average`（方法）

```cpp
static UInt64 Average(UInt64 total, UInt64 count) noexcept
```

计算整数均值。

- 参数 `total`：总量。
- 参数 `count`：计数。
- 返回：均值；计数为 0 返回 0。
#### `StopwatchKernels::SaturatingSub`（方法）

```cpp
static UInt64 SaturatingSub(UInt64 left, UInt64 right) noexcept
```

饱和减法。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：left 大于 right 时为差，否则为 0。
## ASL/Diagnostics/TagFilter.h

#### `TagFilter`（类型）

```cpp
class TagFilter final {
```

标签过滤规则判断。

#### `TagFilter::TagFilter`（方法）

```cpp
TagFilter()
```

静态类，禁止实例化。

#### `TagFilter::Allows`（方法）

```cpp
static bool Allows(StringView tags, StringView include, StringView exclude)
```

判断标签列表是否通过过滤。

- 参数 `tags`：待判定标签（逗号分隔）。
- 参数 `include`：包含列表；空表示不限制。
- 参数 `exclude`：排除列表；命中任一即拒绝。
- 返回：允许通过返回 true。
## ASL/Diagnostics/TallyKernels.h

#### `TallyKernels`（类型）

```cpp
class TallyKernels final {
```

定容键计数与 Top-K 统计内核内核。

#### `TallyKernels::TallyKernels`（方法）

```cpp
TallyKernels()
```

静态类，禁止实例化。

#### `TallyKernels::Record`（方法）

```cpp
static bool Record(UInt64* counts, SizeType capacity, UInt64 key)
```

对指定桶计数加一。

- 参数 `counts`：计数数组。
- 参数 `capacity`：桶容量。
- 参数 `key`：桶下标。
- 返回：下标合法返回 true。
#### `TallyKernels::Total`（方法）

```cpp
static UInt64 Total(const UInt64* counts, SizeType capacity) noexcept
```

求所有桶计数之和。

- 参数 `counts`：计数数组。
- 参数 `capacity`：桶容量。
- 返回：总计数。
#### `TallyKernels::TopKey`（方法）

```cpp
static SizeType TopKey(const UInt64* counts, SizeType capacity) noexcept
```

返回计数最大的桶下标（并列取靠前）。

- 参数 `counts`：计数数组。
- 参数 `capacity`：桶容量。
- 返回：桶下标，空数组返回 0。
## ASL/Diagnostics/Trace.h

#### `TraceEventType`（类型）

```cpp
enum class TraceEventType : Int32 {
```

类型 `TraceEventType`：职责与用法见下列公开成员。

#### `Critical`（枚举值）

```cpp
Critical = 1
```

枚举值 `Critical`。

#### `Error`（枚举值）

```cpp
Error = 2
```

枚举值 `Error`。

#### `Warning`（枚举值）

```cpp
Warning = 3
```

枚举值 `Warning`。

#### `Information`（枚举值）

```cpp
Information = 4
```

枚举值 `Information`。

#### `Verbose`（枚举值）

```cpp
Verbose = 5
```

枚举值 `Verbose`。

#### `Start`（枚举值）

```cpp
Start = 0x0100
```

枚举值 `Start`。

#### `Stop`（枚举值）

```cpp
Stop = 0x0200
```

枚举值 `Stop`。

#### `Suspend`（枚举值）

```cpp
Suspend = 0x0400
```

枚举值 `Suspend`。

#### `Resume`（枚举值）

```cpp
Resume = 0x0800
```

枚举值 `Resume`。

#### `Transfer`（枚举值）

```cpp
Transfer = 0x1000
```

枚举值 `Transfer`。

#### `SourceLevels`（类型）

```cpp
enum class SourceLevels : Int32 {
```

类型 `SourceLevels`：职责与用法见下列公开成员。

#### `Off`（枚举值）

```cpp
Off = 0
```

枚举值 `Off`。

#### `Critical`（枚举值）

```cpp
Critical = 0x01
```

枚举值 `Critical`。

#### `Error`（枚举值）

```cpp
Error = 0x03
```

枚举值 `Error`。

#### `Warning`（枚举值）

```cpp
Warning = 0x07
```

枚举值 `Warning`。

#### `Information`（枚举值）

```cpp
Information = 0x0F
```

枚举值 `Information`。

#### `Verbose`（枚举值）

```cpp
Verbose = 0x1F
```

枚举值 `Verbose`。

#### `All`（枚举值）

```cpp
All = -1
```

枚举值 `All`。

#### `TraceEventTypeExtensions`（类型）

```cpp
class TraceEventTypeExtensions {
```

类型 `TraceEventTypeExtensions`：职责与用法见下列公开成员。

#### `TraceEventTypeExtensions::Name`（方法）

```cpp
static inline const char* Name(TraceEventType type) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceEventTypeExtensions::Bit`（方法）

```cpp
static inline Int32 Bit(TraceEventType type) noexcept
```

事件类型 → 单个位（不是 SourceLevels 的组合值） SourceLevels 的语义是"掩码"：Warning = Critical|Error|Warning。 判断某个事件是否启用必须用"事件对应的那一位"与掩码相与， 而不能拿组合值去与掩码比较（否则 Warning 掩码会错误地放行 Verbose）。

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsEnabled`（方法）

```cpp
inline bool IsEnabled(SourceLevels level, TraceEventType type) noexcept
```

判断 `IsEnabled` 描述的条件是否成立。

- 参数 `level`：其类型与用途由方法签名决定。
- 参数 `type`：类型标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TraceEventCache`（类型）

```cpp
struct TraceEventCache {
```

类型 `TraceEventCache`：职责与用法见下列公开成员。

#### `TraceEventCache::Timestamp`（字段）

```cpp
Time::DateTime Timestamp
```

保存 `Timestamp` 的状态；类型与取值范围见声明。

#### `TraceEventCache::ThreadId`（字段）

```cpp
UInt64 ThreadId
```

保存 `ThreadId` 的状态；类型与取值范围见声明。

#### `TraceEventCache::ProcessId`（字段）

```cpp
UInt32 ProcessId
```

保存 `ProcessId` 的状态；类型与取值范围见声明。

#### `TraceEventCache::TraceEventCache`（方法）

```cpp
TraceEventCache() noexcept : ThreadId(0) , ProcessId(0)
```

输出 `TraceEventCache` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceEventCache::Capture`（方法）

```cpp
static TraceEventCache Capture()
```

提供 `Capture` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener`（类型）

```cpp
class TraceListener {
```

类型 `TraceListener`：职责与用法见下列公开成员。

#### `TraceListener::TraceListener`（方法）

```cpp
explicit TraceListener(String listenerName = String("TraceListener")) : name(std::move(listenerName)) , indentLevel(0)
```

输出 `TraceListener` 对应的日志级别消息。

- 参数 `listenerName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::~TraceListener`（方法）

```cpp
virtual ~TraceListener()
```

提供 `~TraceListener` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::TraceListener`（方法）

```cpp
TraceListener(const TraceListener&)
```

构造 `TraceListener`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TraceListener&`。
#### `TraceListener::operator`（方法）

```cpp
TraceListener& operator=(const TraceListener&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `TraceListener::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::SetName`（方法）

```cpp
void SetName(const String& value)
```

设置 `SetName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::IndentLevel`（方法）

```cpp
int IndentLevel() const noexcept
```

提供 `IndentLevel` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::SetIndentLevel`（方法）

```cpp
void SetIndentLevel(int level) noexcept
```

设置 `SetIndentLevel` 对应的值；校验与副作用见实现。

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::Indent`（方法）

```cpp
void Indent() noexcept
```

提供 `Indent` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::Unindent`（方法）

```cpp
void Unindent() noexcept
```

提供 `Unindent` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::Write`（方法）

```cpp
virtual void Write(const String& message)
```

不带换行

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::WriteLine`（方法）

```cpp
virtual void WriteLine(const String& message)
```

带换行

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::TraceEvent`（方法）

```cpp
virtual void TraceEvent(const TraceEventCache& cache, const String& source, TraceEventType type, int id, const String& message)
```

结构化事件：默认格式 "source [Type id]: message"

#### `TraceListener::TraceData`（方法）

```cpp
virtual void TraceData(const TraceEventCache& cache, const String& source, TraceEventType type, int id, const String& data)
```

原始数据事件（默认按字符串处理）

#### `TraceListener::Flush`（方法）

```cpp
virtual void Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceListener::Close`（方法）

```cpp
virtual void Close()
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DefaultTraceListener`（类型）

```cpp
class DefaultTraceListener final : public TraceListener {
```

类型 `DefaultTraceListener`：职责与用法见下列公开成员。

#### `DefaultTraceListener::DefaultTraceListener`（方法）

```cpp
DefaultTraceListener() : TraceListener(String("Default"))
```

提供 `DefaultTraceListener` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConsoleTraceListener`（类型）

```cpp
class ConsoleTraceListener final : public TraceListener {
```

类型 `ConsoleTraceListener`：职责与用法见下列公开成员。

#### `ConsoleTraceListener::ConsoleTraceListener`（方法）

```cpp
explicit ConsoleTraceListener(bool toStandardError = false) : TraceListener(String("Console")) , useErrorStream(toStandardError)
```

提供 `ConsoleTraceListener` 相关的功能；具体语义见实现。

- 参数 `toStandardError`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConsoleTraceListener::TraceEvent`（方法）

```cpp
void TraceEvent(const TraceEventCache& cache, const String& source, TraceEventType type, int id, const String& message) override
```

函数 `TraceEvent`：按参数完成对应操作。

- 参数 `cache`：输入参数 `cache`。
- 参数 `source`：输入参数 `source`。
- 参数 `type`：输入参数 `type`。
- 参数 `id`：输入参数 `id`。
- 参数 `message`：输入参数 `message`。
- 返回：操作结果。
#### `TextWriterTraceListener`（类型）

```cpp
class TextWriterTraceListener final : public TraceListener {
```

类型 `TextWriterTraceListener`：职责与用法见下列公开成员。

#### `TextWriterTraceListener::TextWriterTraceListener`（方法）

```cpp
explicit TextWriterTraceListener(const String& path) : TraceListener(path.IsEmpty() ? String("Console.Out") : path) , ownsStream(false)
```

path 为空 → 输出到标准输出，方便临时打开

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextWriterTraceListener::~TextWriterTraceListener`（方法）

```cpp
~TextWriterTraceListener() override
```

提供 `~TextWriterTraceListener` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextWriterTraceListener::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断 `IsOpen` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TextWriterTraceListener::Flush`（方法）

```cpp
void Flush() override
```

立即落盘（flush 由调用方在关键点触发，避免每条日志一次 syscall）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TextWriterTraceListener::Close`（方法）

```cpp
void Close() override
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource`（类型）

```cpp
class TraceSource {
```

类型 `TraceSource`：职责与用法见下列公开成员。

#### `TraceSource::TraceSource`（方法）

```cpp
explicit TraceSource(String name, SourceLevels sourceLevel = SourceLevels::Information) : sourceName(std::move(name)) , level(sourceLevel)
```

输出 `TraceSource` 对应的日志级别消息。

- 参数 `name`：名称标识。
- 参数 `sourceLevel`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::~TraceSource`（方法）

```cpp
~TraceSource()
```

提供 `~TraceSource` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::TraceSource`（方法）

```cpp
TraceSource(const TraceSource&)
```

构造 `TraceSource`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TraceSource&`。
#### `TraceSource::operator`（方法）

```cpp
TraceSource& operator=(const TraceSource&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `TraceSource::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::Level`（方法）

```cpp
SourceLevels Level() const noexcept
```

提供 `Level` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::SetLevel`（方法）

```cpp
void SetLevel(SourceLevels value) noexcept
```

设置 `SetLevel` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::AddListener`（方法）

```cpp
void AddListener(TraceListener* listener)
```

注册监听器并移交所有权

- 参数 `listener`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::RemoveListener`（方法）

```cpp
bool RemoveListener(TraceListener* listener)
```

移除 `RemoveListener` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `listener`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::ListenerCount`（方法）

```cpp
SizeType ListenerCount() const noexcept
```

提供 `ListenerCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::ShouldTrace`（方法）

```cpp
bool ShouldTrace(TraceEventType type) const noexcept
```

提供 `ShouldTrace` 相关的功能；具体语义见实现。

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::TraceEvent`（方法）

```cpp
void TraceEvent(TraceEventType type, int id, const String& message)
```

输出 `TraceEvent` 对应的日志级别消息。

- 参数 `type`：类型标识。
- 参数 `id`：外部标识符，用于在堆或表中稳定定位元素。
- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::TraceEvent`（方法）

```cpp
void TraceEvent(TraceEventType type, int id, const char* format, ...)
```

函数 `TraceEvent`：按参数完成对应操作。

- 参数 `type`：输入参数 `type`。
- 参数 `id`：输入参数 `id`。
- 参数 `format`：输入参数 `format`。
- 参数 `arg4`：输入参数 `...`。
- 返回：操作结果。
#### `TraceSource::TraceInformation`（方法）

```cpp
void TraceInformation(const String& message)
```

输出 `TraceInformation` 对应的日志级别消息。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::TraceWarning`（方法）

```cpp
void TraceWarning(const String& message)
```

输出 `TraceWarning` 对应的日志级别消息。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::TraceError`（方法）

```cpp
void TraceError(const String& message)
```

输出 `TraceError` 对应的日志级别消息。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::TraceVerbose`（方法）

```cpp
void TraceVerbose(const String& message)
```

输出 `TraceVerbose` 对应的日志级别消息。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::TraceStart`（方法）

```cpp
void TraceStart(const String& operation)
```

Start/Stop 配对使用，便于在监听器里还原调用区间

- 参数 `operation`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::TraceStop`（方法）

```cpp
void TraceStop(const String& operation)
```

输出 `TraceStop` 对应的日志级别消息。

- 参数 `operation`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TraceSource::Flush`（方法）

```cpp
void Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace`（类型）

```cpp
class Trace final {
```

类型 `Trace`：职责与用法见下列公开成员。

#### `Trace::Source`（方法）

```cpp
static TraceSource& Source() noexcept
```

提供 `Source` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace::WriteLine`（方法）

```cpp
static void WriteLine(const String& message)
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace::WriteLine`（方法）

```cpp
static void WriteLine(const char* message)
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace::WriteError`（方法）

```cpp
static void WriteError(const String& message)
```

执行 `WriteError` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace::WriteWarning`（方法）

```cpp
static void WriteWarning(const String& message)
```

执行 `WriteWarning` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace::WriteInformation`（方法）

```cpp
static void WriteInformation(const String& message)
```

执行 `WriteInformation` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace::WriteVerbose`（方法）

```cpp
static void WriteVerbose(const String& message)
```

执行 `WriteVerbose` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace::SetLevel`（方法）

```cpp
static void SetLevel(SourceLevels level) noexcept
```

设置 `SetLevel` 对应的值；校验与副作用见实现。

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Trace::Flush`（方法）

```cpp
static void Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Diagnostics/TraceIdFormat.h

#### `TraceIdFormat`（类型）

```cpp
class TraceIdFormat final {
```

链路追踪 ID 格式化工具。

#### `TraceIdFormat::TraceIdFormat`（方法）

```cpp
TraceIdFormat()
```

静态类，禁止实例化。

#### `TraceIdFormat::Format`（方法）

```cpp
static SizeType Format(UInt64 high, UInt64 low, String& output)
```

将高低 64 位字组合为 32 位定宽小写十六进制追踪 ID。

- 参数 `high`：高 64 位。
- 参数 `low`：低 64 位。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数，固定为 32。
## ASL/Diagnostics/Logging/Logging.h

#### `LogLevel`（类型）

```cpp
enum class LogLevel : UInt8 {
```

日志严重级别，数值从 0 递增到 6，因此可以直接用 `>=` 与最低级别比较来做阈值过滤。

- 说明：Trace 最啰嗦、Critical 最严重；None 不是一个真实的日志级别，而是"关闭输出"的哨兵值—— 它大于所有级别，把它设为最低级别时不会放过任何记录。数值与 .NET 的 `Microsoft.Extensions.Logging.LogLevel` 一致。
#### `Trace`（枚举值）

```cpp
Trace = 0
```

枚举值 `Trace`。

#### `Debug`（枚举值）

```cpp
Debug = 1
```

枚举值 `Debug`。

#### `Information`（枚举值）

```cpp
Information = 2
```

枚举值 `Information`。

#### `Warning`（枚举值）

```cpp
Warning = 3
```

枚举值 `Warning`。

#### `Error`（枚举值）

```cpp
Error = 4
```

枚举值 `Error`。

#### `Critical`（枚举值）

```cpp
Critical = 5
```

枚举值 `Critical`。

#### `None`（枚举值）

```cpp
None = 6
```

枚举值 `None`。

#### `LogLevelExtensions`（类型）

```cpp
class LogLevelExtensions {
```

固定宽度的级别名（便于列对齐）

#### `LogLevelExtensions::Name`（方法）

```cpp
static inline const char* Name(LogLevel level) noexcept
```

取级别的定宽名字，宽度固定 5 个字符，便于多行日志的方括号列对齐。

- 参数 `level`：任意级别；越界值（不是合法的 LogLevel 枚举值）会落到 default 分支。
- 返回：静态存储期的常量字符串，不需要释放：TRACE / DEBUG / INFO （含补位空格）/ WARN / ERROR / FATAL / NONE ；越界值返回 `?????`。
- 说明：与 .NET 的三字母缩写不同：这里 Error 显示为 ERROR、Critical 显示为 FATAL， 后者更贴近运维直觉，但按名字匹配日志时要注意这一点。
#### `LogLevelExtensions::Color`（方法）

```cpp
static inline Runtime::ConsoleColor Color(LogLevel level) noexcept
```

给级别挑一个控制台前景色：越严重越显眼（黄-红-品红），Trace 用暗灰以免刷屏。

- 参数 `level`：任意级别；越界值落到 default 分支。
- 返回：ConsoleColor 枚举值：Trace=DarkGray、Debug=Gray、Information=White、Warning=Yellow、Error=Red、Critical=Magenta，其余 Gray。
- 说明：只映射颜色、不写控制台；实际着色由 ConsoleLogSink 在 useColor 为 true 时完成。
#### `CurrentThreadId`（方法）

```cpp
inline UInt64 CurrentThreadId() noexcept
```

取当前线程的标识，写入 LogRecord 以便排查并发问题。

- 返回：Windows 下是 GetCurrentThreadId 的 DWORD；POSIX 下是 pthread_self 的整数值（两者都只保证进程内唯一，不保证跨平台可读）。
- 说明：无锁、无分配；POSIX 上把 pthread_t 强转成 UInt64 在部分平台可能损失精度，仅作日志用途。
#### `AppendPadded`（方法）

```cpp
inline void AppendPadded(StringBuilder& builder, UInt64 value, int width)
```

把无符号整数以十进制写入 builder，左补 '0' 到指定宽度（用于时间戳与线程 id）。

- 参数 `builder`：接收输出的构建器，追加写入。
- 参数 `value`：要格式化的非负整数。
- 参数 `width`：最小总宽度；实际位数已超过宽度时原样输出（不截断）。
- 说明：缓冲区固定 24 字节，足够容纳 UInt64 的 20 位十进制；snprintf 失败时静默返回，不写任何内容。
#### `LogRecord`（类型）

```cpp
struct LogRecord {
```

类型 `LogRecord`：职责与用法见下列公开成员。

#### `LogRecord::Level`（字段）

```cpp
LogLevel Level
```

本条日志的严重级别，用于过滤与着色。

#### `LogRecord::Category`（字段）

```cpp
String Category
```

分类名（通常为类型名或模块名），可空；为空时格式化输出会省略分类方括号。

#### `LogRecord::Message`（字段）

```cpp
String Message
```

已格式化好的消息正文（本库不做消息模板与参数替换）。

#### `LogRecord::Timestamp`（字段）

```cpp
Time::DateTime Timestamp
```

记录创建时刻的本地时间；默认构造时为 DateTime 的零值。

#### `LogRecord::ThreadId`（字段）

```cpp
UInt64 ThreadId
```

创建该记录的线程标识；默认构造时为 0。

#### `LogRecord::LogRecord`（方法）

```cpp
LogRecord() noexcept : Level(LogLevel::Information) , ThreadId(0)
```

占位构造：级别取 Information，时间戳与线程 id 留空，供后台线程复用对象再逐字段赋值。

#### `LogRecord::LogRecord`（方法）

```cpp
LogRecord(LogLevel level, String category, String message) : Level(level) , Category(std::move(category)) , Message(std::move(message)) , Timestamp(Time::DateTime::Now()) , ThreadId(Implementation::CurrentThreadId())
```

常用构造：填好级别、分类与消息，并自动打上当前本地时间与当前线程 id。

- 参数 `level`：严重级别；None 也会被原样保存，但 Logger 不会发出 None 的记录。
- 参数 `category`：分类名，按值移动进来，可为空串。
- 参数 `message`：消息正文，按值移动进来；不追加换行，换行由 sink 负责。
#### `ILogSink`（类型）

```cpp
class ILogSink {
```

类型 `ILogSink`：职责与用法见下列公开成员。

#### `ILogSink::ILogSink`（方法）

```cpp
ILogSink()
```

构造函数，无状态；子类不应依赖构造期做 I/O（文件 sink 自己在构造里打开文件）。

#### `ILogSink::ILogSink`（方法）

```cpp
ILogSink(const ILogSink&)
```

禁止拷贝：sink 通常持有互斥量与文件句柄，拷贝会把它们复制成两份。

#### `ILogSink::operator`（方法）

```cpp
ILogSink& operator=(const ILogSink&)
```

禁止拷贝赋值，理由同拷贝构造。

#### `ILogSink::~ILogSink`（方法）

```cpp
virtual ~ILogSink()
```

虚析构：派生 sink 需要在析构里关闭文件或 join 后台线程，必须通过基类指针删除。

#### `ILogSink::Write`（方法）

```cpp
virtual void Write(const LogRecord& record)
```

写一条日志；实现必须自行保证线程安全

- 参数 `record`：已构造好的日志记录（级别、分类、消息、时间戳、线程 id）；只读，sink 不应修改。
- 说明：Logger 在持锁状态下依次调用各 sink，因此实现里不要回调 Logger / LoggerFactory（std::mutex 不可重入，会死锁）； 也不要做长时间阻塞操作——需要重 I/O 时套一层 AsyncLogSink。
#### `ILogSink::Flush`（方法）

```cpp
virtual void Flush()
```

把缓冲刷到目的地（默认无事可做）

- 说明：默认实现为空；文件 sink 调用 fflush，异步 sink 转发给被包装的 sink。LoggerFactory 析构时会调一次。
#### `ILogSink::Name`（方法）

```cpp
virtual const char* Name() const noexcept
```

便于调试的名字

- 返回：静态字符串，用于诊断输出（如 "console" / "file" / "async"）；基类默认返回 "sink"。
#### `LogFormatter`（类型）

```cpp
class LogFormatter {
```

类型 `LogFormatter`：职责与用法见下列公开成员。

#### `LogFormatter::LogFormatter`（方法）

```cpp
explicit LogFormatter(bool includeTimestamp = true, bool includeThread = false) noexcept : timestamp(includeTimestamp) , thread(includeThread)
```

配置默认格式化样式；两个开关都只影响本对象，可安全地在多线程间共享（Format 只读）。

- 参数 `includeTimestamp`：true（默认）在行首输出 `yyyy-MM-dd HH:mm:ss.fff`。
- 参数 `includeThread`：true 在分类之后输出 `[t<线程id>]`；默认 false，减少行宽。
#### `LogFormatter::Format`（方法）

```cpp
String Format(const LogRecord& record) const
```

把一条日志渲染成单行文本，顺序为：时间戳 → [级别] → [分类] → [线程] → 消息。

- 参数 `record`：要格式化的记录；只读，不会被修改。
- 返回：不含换行的单行字符串（换行由各 sink 追加）；分类为空时跳过分类方括号。
- 说明：纯函数、无锁、无 I/O；每次调用分配一个 StringBuilder，按消息长度线性耗时。
#### `ConsoleLogSink`（类型）

```cpp
class ConsoleLogSink : public ILogSink {
```

类型 `ConsoleLogSink`：职责与用法见下列公开成员。

#### `ConsoleLogSink::ConsoleLogSink`（方法）

```cpp
explicit ConsoleLogSink(bool color = true) : useColor(color)
```

创建控制台 sink；构造后即可直接 Write，不需要额外初始化。

- 参数 `color`：true（默认）按级别切换前景色并在写完后复位；false 输出纯文本。
#### `ConsoleLogSink::Write`（方法）

```cpp
void Write(const LogRecord& record) override
```

格式化一行并写到标准输出（WriteLine 自动换行），可选着色。

- 参数 `record`：要输出的记录；只读取，不修改。
- 说明：线程安全（内部持锁）。注意本函数在 Logger 的锁内被调用，因此不要在这里写日志或调用 LoggerFactory。
#### `ConsoleLogSink::Name`（方法）

```cpp
const char* Name() const noexcept override
```

sink 名字。

- 返回：固定返回 `console`。
#### `FileLogSink`（类型）

```cpp
class FileLogSink : public ILogSink {
```

类型 `FileLogSink`：职责与用法见下列公开成员。

#### `FileLogSink::FileLogSink`（方法）

```cpp
FileLogSink(const String& filePath, Int64 maximumBytes = 10 * 1024 * 1024, int maximumFiles = 5) : path(filePath) , maximumBytes(maximumBytes) , maximumFiles(maximumFiles < 1 ? 1 : maximumFiles) , currentBytes(0) , handle(nullptr)
```

maximumBytes <= 0 表示不轮转；maximumFiles 至少为 1

- 参数 `filePath`：目标文件路径；父目录不存在时会尝试逐级创建（创建失败则后续写入被静默丢弃）。
- 参数 `maximumBytes`：单文件字节上限，默认 10 MB；<= 0 表示永不轮转。单位是写入字节数，含行尾换行。
- 参数 `maximumFiles`：保留的历史份数，默认 5；小于 1 会被夹到 1。
- 说明：构造时即打开文件（失败也不抛异常，只是 Write 时什么都不会落盘）；追加模式下不会截断已有内容。
#### `FileLogSink::~FileLogSink`（方法）

```cpp
~FileLogSink() override
```

析构时持锁关闭文件句柄；未写入的数据依赖此前的 fflush（Write 每次都会刷）。

#### `FileLogSink::Write`（方法）

```cpp
void Write(const LogRecord& record) override
```

格式化并追加一行（自带换行），必要时先轮转；句柄丢失时会尝试重新打开。

- 参数 `record`：要写入的记录；只读取，不修改。
- 说明：线程安全（内部持锁），每行一次 fwrite + fflush，因此吞吐受磁盘延迟限制——高频场景请套 AsyncLogSink。 打开失败或写入失败都静默忽略，不会抛异常，也不会重试。
#### `FileLogSink::Flush`（方法）

```cpp
void Flush() override
```

把用户态缓冲刷到操作系统；不 fsync，断电时最后若干行仍可能丢失。

- 说明：线程安全（内部持锁）；句柄为空时什么也不做。
#### `FileLogSink::Name`（方法）

```cpp
const char* Name() const noexcept override
```

sink 名字。

- 返回：固定返回 `file`。
#### `DebugLogSink`（类型）

```cpp
class DebugLogSink : public ILogSink {
```

类型 `DebugLogSink`：职责与用法见下列公开成员。

#### `DebugLogSink::Write`（方法）

```cpp
void Write(const LogRecord& record) override
```

交给调试器输出：Windows 走 OutputDebugStringA（DebugView / VS 输出窗口可见），其它平台写到 stderr。

- 参数 `record`：要输出的记录；只读取，不修改。
- 说明：无锁：两个线程同时写时行内容可能交错，但每条记录仍是一次完整写入。Windows 下未附加调试器时等于丢弃。
#### `DebugLogSink::Name`（方法）

```cpp
const char* Name() const noexcept override
```

sink 名字。

- 返回：固定返回 `debug`。
#### `AsyncLogSink`（类型）

```cpp
class AsyncLogSink : public ILogSink {
```

类型 `AsyncLogSink`：职责与用法见下列公开成员。

#### `AsyncLogSink::AsyncLogSink`（方法）

```cpp
explicit AsyncLogSink(ILogSink& target) : inner(target) , running(true) , dropped(0)
```

包装一个同步 sink 并立即启动后台线程；此后 Write 只入队，业务线程不再等 I/O。

- 参数 `target`：被包装的 sink，按引用保存；调用方必须保证它比本对象活得久。
- 说明：队列无界，因此消费跟不上时内存会持续增长（不会阻塞生产者）。
#### `AsyncLogSink::~AsyncLogSink`（方法）

```cpp
~AsyncLogSink() override
```

析构时自动 Stop()：先停止接收新日志，再等后台线程把队列排空并 Flush 内层 sink。

#### `AsyncLogSink::Write`（方法）

```cpp
void Write(const LogRecord& record) override
```

把记录放入队列后立即返回；已停止时静默丢弃。

- 参数 `record`：要写出的记录，按值复制进队列（因此调用方可以立即修改自己的副本）。
- 说明：不等待 I/O，但会短暂持队列内部的互斥量并做一次记录拷贝，因此每条约一次加锁 + 一次分配的开销。 不做级别过滤，过滤已在 Logger 里完成。
#### `AsyncLogSink::Stop`（方法）

```cpp
void Stop()
```

停止后台线程并等它把剩余日志写完

- 说明：幂等（用 compare_exchange 保证只执行一次）：先关队列让 Dequeue 返回 false，再 join，最后 Flush 内层 sink。
#### `AsyncLogSink::Flush`（方法）

```cpp
void Flush() override
```

直接转发给内层 sink（本对象自身没有缓冲，队列由后台线程消费）。

- 说明：异步语义：队列里尚未消费的记录不会被这次调用刷出，需要确定性落盘请先 Stop。
#### `AsyncLogSink::DroppedCount`（方法）

```cpp
UInt64 DroppedCount() const noexcept
```

被丢弃的记录数。

- 返回：当前实现从不递增该计数，故恒为 0（保留接口以便将来接入队列满策略）。
#### `AsyncLogSink::Name`（方法）

```cpp
const char* Name() const noexcept override
```

sink 名字。

- 返回：固定返回 `async`。
#### `ILogger`（类型）

```cpp
class ILogger {
```

类型 `ILogger`：职责与用法见下列公开成员。

#### `ILogger::~ILogger`（方法）

```cpp
virtual ~ILogger()
```

虚析构：ILogger 由 LoggerFactory 以值返回，派生实现要保证析构里能安全停掉自身资源。

#### `ILogger::Log`（方法）

```cpp
virtual void Log(LogLevel level, const String& message)
```

写出指定级别的日志，是本接口唯一的写入原语。

- 参数 `level`：日志级别；低于 Logger 配置的最低级别时被静默丢弃。
- 参数 `message`：已拼接好的消息正文；本库不做 "{Name}" 之类的模板替换。
- 说明：便利方法（Trace/Debug/...）都转调本函数，因此实现只需在这里做级别判断与分发。 调用可能阻塞在 sink 的 I/O 上（除非套了 AsyncLogSink），不要在持锁路径里写日志。
#### `ILogger::IsEnabled`（方法）

```cpp
virtual bool IsEnabled(LogLevel level) const
```

判断某级别是否会被真正写出，用于在拼接昂贵消息前做短路。

- 参数 `level`：要检查的级别。
- 返回：true 表示该级别会通过过滤；None 恒为 false。
#### `ILogger::Category`（方法）

```cpp
virtual const String& Category() const
```

本 logger 的分类名。

- 返回：创建时传入的分类字符串的常量引用，标识日志来源（通常为类型名或模块名）。
#### `ILogger::Trace`（方法）

```cpp
void Trace(const String& message)
```

写 Trace 级日志：最细粒度的诊断细节，默认最低级别下通常被过滤。

- 参数 `message`：消息正文，按值传入后由 Log 组装成记录。
- 说明：等价于 `Log(LogLevel::Trace, message)`；不做级别预判，过滤在 Log 内部完成。
#### `ILogger::Debug`（方法）

```cpp
void Debug(const String& message)
```

写 Debug 级日志：开发期排障用的中间状态。

- 参数 `message`：消息正文。
#### `ILogger::Information`（方法）

```cpp
void Information(const String& message)
```

写 Information 级日志：正常的业务里程碑，是默认输出的最低级别。

- 参数 `message`：消息正文。
#### `ILogger::Warning`（方法）

```cpp
void Warning(const String& message)
```

写 Warning 级日志：可恢复的异常情况，需要关注但不影响继续运行。

- 参数 `message`：消息正文。
#### `ILogger::Error`（方法）

```cpp
void Error(const String& message)
```

写 Error 级日志：功能失败，需要人工介入排查。

- 参数 `message`：消息正文。
#### `ILogger::Critical`（方法）

```cpp
void Critical(const String& message)
```

写 Critical 级日志：进程级故障或数据损坏风险，格式化时显示为 FATAL。

- 参数 `message`：消息正文。
#### `LoggerCore`（类型）

```cpp
struct LoggerCore {
```

所有 logger 共享同一份配置；logger 本身只是一个轻量的"视图"

#### `LoggerCore::mutex`（字段）

```cpp
mutable std::mutex mutex
```

保护 sinks 与 minimumLevel；Logger::Log 在持锁期间遍历 sink 并写出。

#### `LoggerCore::sinks`（字段）

```cpp
Collections::List<ILogSink*> sinks
```

已注册的 sink 指针（不拥有所有权，顺序即调用顺序）。

#### `LoggerCore::minimumLevel`（字段）

```cpp
LogLevel minimumLevel
```

最低输出级别；低于它的记录被直接丢弃，默认 Information。

#### `LoggerCore::LoggerCore`（方法）

```cpp
LoggerCore() noexcept : minimumLevel(LogLevel::Information)
```

构造共享配置：最低级别取 Information，sink 列表为空（此时写日志什么也不会发生）。

#### `Logger`（类型）

```cpp
class Logger : public ILogger {
```

类型 `Logger`：职责与用法见下列公开成员。

#### `Logger::Logger`（方法）

```cpp
Logger(Implementation::LoggerCore* sharedCore, String categoryName) : core(sharedCore) , category(std::move(categoryName))
```

绑定一份共享配置与分类名；通常通过 LoggerFactory::CreateLogger 获得，而不是直接构造。

- 参数 `sharedCore`：共享配置的地址；允许为 nullptr（此时所有写入与 IsEnabled 都静默失败，便于做空对象）。
- 参数 `categoryName`：分类名，按值移动进来，写入每条日志记录的分类字段。
#### `Logger::IsEnabled`（方法）

```cpp
bool IsEnabled(LogLevel level) const override
```

判断该级别当前是否会真正输出，可在拼接昂贵消息之前调用。

- 参数 `level`：要检查的级别。
- 返回：true 表示等级不低于配置的最低级别且不是 None；core 为 nullptr 时恒为 false。
- 说明：持锁读取最低级别，因此反映的是"此刻"的配置；随后的 Log 调用可能因配置变化而结论不同。
#### `Logger::Category`（方法）

```cpp
const String& Category() const override
```

本 logger 的分类名。

- 返回：创建时传入的分类字符串的常量引用，与 logger 同生命周期。
#### `Logger::Log`（方法）

```cpp
void Log(LogLevel level, const String& message) override
```

按级别过滤后把记录分发给所有已注册的 sink。

- 参数 `level`：日志级别；低于最低级别或等于 None 时直接丢弃。
- 参数 `message`：消息正文，按值复制进 LogRecord。
- 说明：级别判断与写出在同一把锁内完成——不能先调 IsEnabled 再进锁，std::mutex 不可重入会死锁。 因此本函数在持锁期间执行所有 sink 的 I/O，慢 sink 会串行阻塞全部线程；需要吞吐时套 AsyncLogSink。 core 为 nullptr 或未注册 sink 时静默返回。
#### `LoggerFactory`（类型）

```cpp
class LoggerFactory {
```

类型 `LoggerFactory`：职责与用法见下列公开成员。

#### `LoggerFactory::LoggerFactory`（方法）

```cpp
LoggerFactory()
```

创建空工厂：没有任何 sink、最低级别为 Information；此时写日志会被过滤或无人接收。

#### `LoggerFactory::LoggerFactory`（方法）

```cpp
LoggerFactory(const LoggerFactory&)
```

禁止拷贝：Logger 持有指向内部 core 的指针，拷贝会让它们指向错误的实例。

#### `LoggerFactory::operator`（方法）

```cpp
LoggerFactory& operator=(const LoggerFactory&)
```

禁止拷贝赋值，理由同拷贝构造。

#### `LoggerFactory::~LoggerFactory`（方法）

```cpp
~LoggerFactory()
```

析构时对所有已注册 sink 调一次 Flush，尽量把缓冲刷出去（不负责关闭 sink 本身）。

#### `LoggerFactory::AddSink`（方法）

```cpp
LoggerFactory& AddSink(ILogSink& sink)
```

注册一个 sink（不接管所有权，sink 必须比工厂活得久）

- 参数 `sink`：要注册的 sink；按引用保存，同一对象重复注册会被写出多次。
- 返回：工厂自身的引用，便于链式调用（AddSink(a).AddSink(b)）。
- 说明：sink 会在 Logger 的 core 锁内被调用，因此注册后不应再被并发析构；顺序即写日志时的调用顺序。
#### `LoggerFactory::SetMinimumLevel`（方法）

```cpp
LoggerFactory& SetMinimumLevel(LogLevel level)
```

设置全局最低输出级别；对该工厂已创建和将来创建的 logger 同时生效（共享同一份 core）。

- 参数 `level`：最低级别，低于它的记录被丢弃；设为 None 可彻底关闭输出。
- 返回：工厂自身的引用，便于链式调用。
#### `LoggerFactory::MinimumLevel`（方法）

```cpp
LogLevel MinimumLevel() const
```

读取当前最低输出级别。

- 返回：持锁读到的级别值，默认 Information。
#### `LoggerFactory::CreateLogger`（方法）

```cpp
Logger CreateLogger(const String& category)
```

创建 logger；category 通常写类型名或模块名

- 参数 `category`：分类名，写入每条记录的分类字段；空串表示不分类（格式化时省略方括号）。
- 返回：轻量的 Logger 值对象，内部只保存 core 指针与分类名，可自由复制和按值返回。
- 说明：不检查分类是否重复创建；每次调用都返回新对象，但它们共享同一份 sink 配置。
#### `LoggerFactory::FlushAll`（方法）

```cpp
void FlushAll()
```

对已注册的每个 sink 调一次 Flush（按注册顺序，逐个持锁，不加 core 锁）。

- 说明：析构与手动调用都会走这里；重复调用安全。sink 的 Flush 抛异常会向外传播。
#### `LoggerFactory::Default`（方法）

```cpp
static LoggerFactory& Default()
```

进程级默认工厂：方便在任意位置写 Log::Information(...)

- 返回：函数内静态对象的引用；首次调用时构造，进程退出时析构（届时会 FlushAll）。
- 说明：非线程安全的首次初始化由 C++11 的静态局部变量保证，多线程同时首次调用是安全的。
#### `Log`（类型）

```cpp
class Log {
```

类型 `Log`：职责与用法见下列公开成员。

#### `Log::Log`（方法）

```cpp
Log()
```

禁止实例化：本类只作为静态入口，所有成员都是 static。

#### `Log::Information`（方法）

```cpp
static void Information(const String& message)
```

用默认工厂写一条 Information 日志，分类固定为 `ASL`。

- 参数 `message`：消息正文。
- 说明：每次调用都会临时创建一个 Logger（两个字段的小对象），未给默认工厂注册 sink 时什么也不会输出。
#### `Log::Warning`（方法）

```cpp
static void Warning(const String& message)
```

用默认工厂写一条 Warning 日志，分类固定为 `ASL`。

- 参数 `message`：消息正文。
#### `Log::Error`（方法）

```cpp
static void Error(const String& message)
```

用默认工厂写一条 Error 日志，分类固定为 `ASL`。

- 参数 `message`：消息正文。
#### `Log::Critical`（方法）

```cpp
static void Critical(const String& message)
```

用默认工厂写一条 Critical 日志，分类固定为 `ASL`（格式化显示为 FATAL）。

- 参数 `message`：消息正文。
#### `Log::Debug`（方法）

```cpp
static void Debug(const String& message)
```

用默认工厂写一条 Debug 日志，分类固定为 `ASL`。

- 参数 `message`：消息正文。
- 说明：默认最低级别是 Information，因此不调 SetMinimumLevel(Debug) 时这条会被过滤。
## ASL/Diagnostics/Tracing/EventSource.h

#### `EventLevel`（类型）

```cpp
enum class EventLevel : UInt8 {
```

类型 `EventLevel`：职责与用法见下列公开成员。

#### `LogAlways`（枚举值）

```cpp
LogAlways = 0
```

枚举值 `LogAlways`。

#### `Critical`（枚举值）

```cpp
Critical = 1
```

枚举值 `Critical`。

#### `Error`（枚举值）

```cpp
Error = 2
```

枚举值 `Error`。

#### `Warning`（枚举值）

```cpp
Warning = 3
```

枚举值 `Warning`。

#### `Informational`（枚举值）

```cpp
Informational = 4
```

枚举值 `Informational`。

#### `Verbose`（枚举值）

```cpp
Verbose = 5
```

枚举值 `Verbose`。

#### `EventKeywords`（类型）

```cpp
enum class EventKeywords : UInt64 {
```

类型 `EventKeywords`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `All`（枚举值）

```cpp
All = 0xFFFFFFFFFFFFFFFFull
```

枚举值 `All`。

#### `EventOpcode`（类型）

```cpp
enum class EventOpcode : UInt8 {
```

类型 `EventOpcode`：职责与用法见下列公开成员。

#### `Info`（枚举值）

```cpp
Info = 0
```

枚举值 `Info`。

#### `Start`（枚举值）

```cpp
Start = 1
```

枚举值 `Start`。

#### `Stop`（枚举值）

```cpp
Stop = 2
```

枚举值 `Stop`。

#### `DataCollectionStart`（枚举值）

```cpp
DataCollectionStart = 3
```

枚举值 `DataCollectionStart`。

#### `DataCollectionStop`（枚举值）

```cpp
DataCollectionStop = 4
```

枚举值 `DataCollectionStop`。

#### `Extension`（枚举值）

```cpp
Extension = 5
```

枚举值 `Extension`。

#### `Reply`（枚举值）

```cpp
Reply = 6
```

枚举值 `Reply`。

#### `Resume`（枚举值）

```cpp
Resume = 7
```

枚举值 `Resume`。

#### `Suspend`（枚举值）

```cpp
Suspend = 8
```

枚举值 `Suspend`。

#### `Send`（枚举值）

```cpp
Send = 9
```

枚举值 `Send`。

#### `Receive`（枚举值）

```cpp
Receive = 10
```

枚举值 `Receive`。

#### `EventLevelExtensions`（类型）

```cpp
class EventLevelExtensions {
```

级别名称（日志输出时使用）

#### `EventLevelExtensions::Name`（方法）

```cpp
static const char* Name(EventLevel level) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventWrittenEventArgs`（类型）

```cpp
class EventWrittenEventArgs {
```

类型 `EventWrittenEventArgs`：职责与用法见下列公开成员。

#### `EventWrittenEventArgs::SourceName`（字段）

```cpp
String SourceName
```

保存 `SourceName` 的状态；类型与取值范围见声明。

#### `EventWrittenEventArgs::EventName`（字段）

```cpp
String EventName
```

保存 `EventName` 的状态；类型与取值范围见声明。

#### `EventWrittenEventArgs::EventId`（字段）

```cpp
Int32 EventId
```

保存 `EventId` 的状态；类型与取值范围见声明。

#### `EventWrittenEventArgs::Level`（字段）

```cpp
EventLevel Level
```

保存 `Level` 的状态；类型与取值范围见声明。

#### `EventWrittenEventArgs::Keywords`（字段）

```cpp
EventKeywords Keywords
```

保存 `Keywords` 的状态；类型与取值范围见声明。

#### `EventWrittenEventArgs::Opcode`（字段）

```cpp
EventOpcode Opcode
```

保存 `Opcode` 的状态；类型与取值范围见声明。

#### `EventWrittenEventArgs::Message`（字段）

```cpp
String Message
```

保存 `Message` 的状态；类型与取值范围见声明。

#### `EventWrittenEventArgs::EventWrittenEventArgs`（方法）

```cpp
EventWrittenEventArgs() : EventId(0) , Level(EventLevel::Informational) , Keywords(EventKeywords::None) , Opcode(EventOpcode::Info)
```

提供 `EventWrittenEventArgs` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventWrittenEventArgs::EventWrittenEventArgs`（方法）

```cpp
EventWrittenEventArgs(const String& sourceName, const String& eventName, Int32 eventId, EventLevel level, const String& message) : SourceName(sourceName) , EventName(eventName) , EventId(eventId) , Level(level) , Keywords(EventKeywords::None) , Opcode(EventOpcode::Info) , Message(message)
```

构造 `EventWrittenEventArgs`：按参数初始化实例。

- 参数 `sourceName`：输入参数 `sourceName`。
- 参数 `eventName`：输入参数 `eventName`。
- 参数 `eventId`：输入参数 `eventId`。
- 参数 `level`：输入参数 `level`。
- 参数 `message`：输入参数 `message`。
#### `enabled`（字段）

```cpp
bool enabled
```

保存 `enabled` 的状态；类型与取值范围见声明。

#### `RegistryMutex`（方法）

```cpp
static std::mutex& RegistryMutex()
```

提供 `RegistryMutex` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registry`（方法）

```cpp
static Collections::List<EventListener*>& Registry()
```

全局监听表：只保存裸指针，不接管生命周期

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Snapshot`（方法）

```cpp
static Collections::List<EventListener*> Snapshot()
```

提供 `Snapshot` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventListener`（方法）

```cpp
EventListener() : enabled(false)
```

提供 `EventListener` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `~EventListener`（方法）

```cpp
virtual ~EventListener()
```

提供 `~EventListener` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventListener`（方法）

```cpp
EventListener(const EventListener&)
```

函数 `EventListener`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const EventListener&`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
EventListener& operator=(const EventListener&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `EnableEvents`（方法）

```cpp
void EnableEvents()
```

订阅所有事件源

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DisableEvents`（方法）

```cpp
void DisableEvents()
```

提供 `DisableEvents` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsEnabled`（方法）

```cpp
bool IsEnabled() const noexcept
```

判断 `IsEnabled` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OnEventWritten`（方法）

```cpp
virtual void OnEventWritten(const EventWrittenEventArgs& args)
```

订阅者覆写此函数处理事件；异常不会影响事件源

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Dispatch`（方法）

```cpp
static void Dispatch(const EventWrittenEventArgs& args)
```

广播给所有已启用的监听者（供 EventSource 调用）

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `EventSource`（类型）

```cpp
class EventSource {
```

类型 `EventSource`：职责与用法见下列公开成员。

#### `EventSource::EventSource`（方法）

```cpp
explicit EventSource(const String& name) : sourceName(name) , sourceId(Runtime::Guid::NewGuid()) , minimumLevel(static_cast<UInt8>(EventLevel::Informational))
```

提供 `EventSource` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::~EventSource`（方法）

```cpp
virtual ~EventSource()
```

提供 `~EventSource` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::EventSource`（方法）

```cpp
EventSource(const EventSource&)
```

构造 `EventSource`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const EventSource&`。
#### `EventSource::operator`（方法）

```cpp
EventSource& operator=(const EventSource&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `EventSource::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::Id`（方法）

```cpp
const Runtime::Guid& Id() const noexcept
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::EnableEvents`（方法）

```cpp
void EnableEvents(EventLevel level = EventLevel::Informational) noexcept
```

打开事件：低于 level 的事件会被直接丢弃

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::DisableEvents`（方法）

```cpp
void DisableEvents() noexcept
```

提供 `DisableEvents` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::Level`（方法）

```cpp
EventLevel Level() const noexcept
```

提供 `Level` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::IsEnabled`（方法）

```cpp
bool IsEnabled(EventLevel level = EventLevel::Informational) const noexcept
```

该级别的事件是否会被输出（热路径上只有一次原子读）

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::WriteEvent`（方法）

```cpp
void WriteEvent(Int32 eventId, const String& message)
```

执行 `WriteEvent` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `eventId`：其类型与用途由方法签名决定。
- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventSource::WriteEvent`（方法）

```cpp
void WriteEvent(Int32 eventId, EventLevel level, const String& eventName, const String& message)
```

函数 `WriteEvent`：按参数完成对应操作。

- 参数 `eventId`：输入参数 `eventId`。
- 参数 `level`：输入参数 `level`。
- 参数 `eventName`：输入参数 `eventName`。
- 参数 `message`：输入参数 `message`。
- 返回：操作结果。
#### `EventSource::WriteEvent`（方法）

```cpp
void WriteEvent(Int32 eventId, EventLevel level, const String& message)
```

执行 `WriteEvent` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `eventId`：其类型与用途由方法签名决定。
- 参数 `level`：其类型与用途由方法签名决定。
- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventCounter`（类型）

```cpp
class EventCounter {
```

类型 `EventCounter`：职责与用法见下列公开成员。

#### `EventCounter::EventCounter`（方法）

```cpp
EventCounter(const String& name, EventSource& source) noexcept : counterName(name) , owner(&source) , total(0) , observations(0)
```

提供 `EventCounter` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventCounter::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventCounter::Add`（方法）

```cpp
void Add(Int64 value = 1) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventCounter::Total`（方法）

```cpp
Int64 Total() const noexcept
```

提供 `Total` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `EventCounter::Count`（方法）

```cpp
Int64 Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `EventCounter::Mean`（方法）

```cpp
double Mean() const noexcept
```

提供 `Mean` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventCounter::WriteMetric`（方法）

```cpp
void WriteMetric()
```

把当前值作为一次事件写入所属事件源

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventCounter::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## Extension/Diagnostics/HealthCheck.h

#### `HealthStatus`（类型）

```cpp
enum class HealthStatus : UInt8 {
```

健康状态（数值越大越差）。

#### `Healthy`（枚举值）

```cpp
Healthy = 0
```

健康。

#### `Degraded`（枚举值）

```cpp
Degraded = 1
```

降级但仍可用。

#### `Unhealthy`（枚举值）

```cpp
Unhealthy = 2
```

不健康。

#### `HealthCheckResult`（类型）

```cpp
struct HealthCheckResult {
```

单项检查结果。

#### `HealthCheckResult::Name`（字段）

```cpp
String Name
```

检查名。

#### `HealthCheckResult::Status`（字段）

```cpp
HealthStatus Status = HealthStatus::Healthy
```

状态。

#### `HealthCheckResult::Description`（字段）

```cpp
String Description
```

附加说明。

#### `HealthReport`（类型）

```cpp
struct HealthReport {
```

整份健康报告。

#### `HealthReport::Entries`（字段）

```cpp
Collections::List<HealthCheckResult> Entries
```

全部检查条目。

#### `HealthReport::Overall`（字段）

```cpp
HealthStatus Overall = HealthStatus::Healthy
```

最差状态。

#### `HealthReport::HealthyCount`（字段）

```cpp
SizeType HealthyCount
```

健康条目数。

#### `HealthReport::DegradedCount`（字段）

```cpp
SizeType DegradedCount
```

降级条目数。

#### `HealthReport::UnhealthyCount`（字段）

```cpp
SizeType UnhealthyCount
```

不健康条目数。

#### `HealthCheckRegistry`（类型）

```cpp
class HealthCheckRegistry final {
```

健康检查注册表。

#### `HealthCheckRegistry::HealthCheckRegistry`（方法）

```cpp
HealthCheckRegistry()
```

构造空注册表。

#### `HealthCheckRegistry::MakeResult`（方法）

```cpp
static HealthCheckResult MakeResult( const String& name, HealthStatus status, const String& description = String())
```

构造一条检查结果（供自定义回调使用）。

- 参数 `name`：检查名。
- 参数 `status`：状态。
- 参数 `description`：说明。
- 返回：结果对象。
#### `HealthCheckRegistry::Register`（方法）

```cpp
bool Register(const String& name, Delegate<HealthStatus()> check)
```

注册一个只返回状态的检查。

- 参数 `name`：检查名。
- 参数 `check`：检查回调。
- 返回：重名或空回调时 false。
#### `HealthCheckRegistry::RegisterDetailed`（方法）

```cpp
bool RegisterDetailed(const String& name, Delegate<HealthCheckResult()> check)
```

注册一个返回完整结果的检查。

- 参数 `name`：检查名。
- 参数 `check`：检查回调。
- 返回：重名或空回调时 false。
#### `HealthCheckRegistry::Unregister`（方法）

```cpp
bool Unregister(const String& name)
```

注销检查。

- 参数 `name`：检查名。
- 返回：确实移除时 true。
#### `HealthCheckRegistry::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已注册检查数。

- 返回：数量。
#### `HealthCheckRegistry::Names`（方法）

```cpp
Collections::List<String> Names() const
```

全部检查名（按注册顺序）。

- 返回：名字列表。
#### `HealthCheckRegistry::Run`（方法）

```cpp
bool Run(const String& name, HealthCheckResult& result) const
```

执行单个检查。

- 参数 `name`：检查名。
- 参数 `result`：结果输出。
- 返回：找到该检查时 true。
#### `HealthCheckRegistry::RunAll`（方法）

```cpp
HealthReport RunAll() const
```

执行全部检查并聚合。

- 返回：健康报告。
#### `HealthCheckRegistry::Clear`（方法）

```cpp
void Clear() noexcept
```

清空注册表。

## Extension/Diagnostics/ProgressGroup.h

#### `ProgressGroup`（类型）

```cpp
class ProgressGroup final {
```

加权任务进度聚合。

#### `ProgressGroup::ProgressGroup`（方法）

```cpp
ProgressGroup()
```

构造空分组。

#### `ProgressGroup::AddTask`（方法）

```cpp
SizeType AddTask(Float64 weight, const String& name = String())
```

添加子任务。

- 参数 `weight`：权重，必须为正且有限。
- 参数 `name`：任务名，可为空。
- 返回：任务下标；参数非法时返回 InvalidIndex。
#### `ProgressGroup::ReportTask`（方法）

```cpp
bool ReportTask(SizeType index, Float64 fraction)
```

上报子任务进度（只允许单调不减）。

- 参数 `index`：任务下标。
- 参数 `fraction`：完成比例，0 到 1。
- 返回：参数合法且未回退时 true。
#### `ProgressGroup::CompleteTask`（方法）

```cpp
bool CompleteTask(SizeType index)
```

把子任务标记为完成。

- 参数 `index`：任务下标。
- 返回：下标合法时 true。
#### `ProgressGroup::ResetTask`（方法）

```cpp
bool ResetTask(SizeType index)
```

把子任务重置为 0。

- 参数 `index`：任务下标。
- 返回：下标合法时 true。
#### `ProgressGroup::Reset`（方法）

```cpp
void Reset() noexcept
```

重置全部任务比例（保留任务与权重）。

#### `ProgressGroup::Fraction`（方法）

```cpp
Float64 Fraction() const
```

加权总进度（0 到 1）。

- 返回：总进度；无任务时为 0。
#### `ProgressGroup::TaskFraction`（方法）

```cpp
Float64 TaskFraction(SizeType index) const
```

某个任务的完成比例。

- 参数 `index`：任务下标。
- 返回：比例；越界时为 0。
#### `ProgressGroup::TaskWeight`（方法）

```cpp
Float64 TaskWeight(SizeType index) const
```

某个任务的权重。

- 参数 `index`：任务下标。
- 返回：权重；越界时为 0。
#### `ProgressGroup::TaskName`（方法）

```cpp
String TaskName(SizeType index) const
```

某个任务的名字。

- 参数 `index`：任务下标。
- 返回：名字；越界时为空。
#### `ProgressGroup::TaskCount`（方法）

```cpp
SizeType TaskCount() const noexcept
```

任务数量。

- 返回：数量。
#### `ProgressGroup::CompletedTaskCount`（方法）

```cpp
SizeType CompletedTaskCount() const
```

已完成任务数（比例达到 1）。

- 返回：数量。
#### `ProgressGroup::TotalWeight`（方法）

```cpp
Float64 TotalWeight() const noexcept
```

权重总和。

- 返回：总和。
#### `ProgressGroup::Format`（方法）

```cpp
String Format() const
```

格式化总进度。

- 返回：形如 "50.0% (1/3 完成)" 的文本。
## Extension/Diagnostics/ProgressReporter.h

#### `ProgressSnapshot`（类型）

```cpp
struct ProgressSnapshot {
```

一次进度快照。

#### `ProgressSnapshot::Fraction`（字段）

```cpp
Float64 Fraction = 0.0
```

完成比例，0 到 1。

#### `ProgressSnapshot::Percent`（字段）

```cpp
Float64 Percent = 0.0
```

完成百分比，0 到 100。

#### `ProgressSnapshot::ElapsedSeconds`（字段）

```cpp
Float64 ElapsedSeconds = 0.0
```

从首次 Update 起经过的秒数。

#### `ProgressSnapshot::ItemsPerSecond`（字段）

```cpp
Float64 ItemsPerSecond = 0.0
```

平均速率（项 / 秒）。

#### `ProgressSnapshot::SmoothedItemsPerSecond`（字段）

```cpp
Float64 SmoothedItemsPerSecond = 0.0
```

指数加权平滑速率（项 / 秒）。

#### `ProgressSnapshot::EtaSeconds`（字段）

```cpp
Float64 EtaSeconds = -1.0
```

预计剩余秒数；-1 表示无法估计，完成时恒为 0。

#### `ProgressSnapshot::Completed`（字段）

```cpp
Int64 Completed
```

已完成量（裁剪后）。

#### `ProgressSnapshot::Total`（字段）

```cpp
Int64 Total
```

总量。

#### `ProgressSnapshot::IsComplete`（字段）

```cpp
bool IsComplete = false
```

是否已完成。

#### `ProgressReporter`（类型）

```cpp
class ProgressReporter final {
```

进度报告器。

#### `ProgressReporter::ProgressReporter`（方法）

```cpp
explicit ProgressReporter(Int64 total, Float64 smoothing = 0.2) : total_(total), alpha_(smoothing)
```

构造进度报告器。

- 参数 `total`：总量，须大于 0。
- 参数 `smoothing`：平滑系数，须在 0 到 1 之间。
#### `ProgressReporter::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

构造参数是否合法。

- 返回：合法时 true。
#### `ProgressReporter::Total`（方法）

```cpp
Int64 Total() const noexcept
```

总量。

- 返回：总量。
#### `ProgressReporter::Completed`（方法）

```cpp
Int64 Completed() const noexcept
```

当前完成量。

- 返回：完成量。
#### `ProgressReporter::Reset`（方法）

```cpp
bool Reset(Int64 total)
```

重置进度（保留总量与平滑系数）。

- 参数 `total`：新的总量，须大于 0。
- 返回：参数合法时 true。
#### `ProgressReporter::Update`（方法）

```cpp
bool Update(Int64 completed, Float64 nowSeconds, ProgressSnapshot& snapshot)
```

上报一次进度。

- 参数 `completed`：累计完成量，超过总量会裁剪。
- 参数 `nowSeconds`：当前时刻（秒）。
- 参数 `snapshot`：成功时写入快照。
- 返回：参数单调且配置合法时 true。
#### `ProgressReporter::Tick`（方法）

```cpp
bool Tick(Int64 increment, Float64 nowSeconds, ProgressSnapshot& snapshot)
```

按增量上报进度。

- 参数 `increment`：本次新增的完成量，须非负。
- 参数 `nowSeconds`：当前时刻（秒）。
- 参数 `snapshot`：成功时写入快照。
- 返回：成功时 true。
#### `ProgressReporter::Snapshot`（方法）

```cpp
ProgressSnapshot Snapshot() const noexcept
```

取最近一次快照（不推进时间）。

- 返回：快照。
#### `ProgressReporter::FormatDuration`（方法）

```cpp
static String FormatDuration(Float64 seconds)
```

格式化秒数为 MM:SS 或 HH:MM:SS。

- 参数 `seconds`：秒数；负数或非有限返回 --:--。
- 返回：时长文本。
#### `ProgressReporter::Format`（方法）

```cpp
static String Format(const ProgressSnapshot& snapshot)
```

格式化为人类可读的一行进度。

- 参数 `snapshot`：快照。
- 返回：形如 "50.0% (100/200) 10.0/s ETA 00:10" 的文本。
## Extension/Diagnostics/StopwatchScope.h

#### `StopwatchScope`（类型）

```cpp
class StopwatchScope final {
```

作用域计时器；离开作用域时把耗时交给回调或引用。

#### `StopwatchScope::StopwatchScope`（方法）

```cpp
explicit StopwatchScope(double& out) : stopwatch_() , onExit_([&out](double ms) { out = ms; }) , active_(true)
```

构造并把毫秒耗时写到引用。

- 参数 `out`：耗时输出（毫秒）。
#### `StopwatchScope::StopwatchScope`（方法）

```cpp
explicit StopwatchScope(Delegate<void(double)> onExit) : stopwatch_() , onExit_(std::move(onExit)) , active_(true)
```

构造并指定析构回调。

- 参数 `onExit`：接收毫秒数的回调。
#### `StopwatchScope::~StopwatchScope`（方法）

```cpp
~StopwatchScope() noexcept
```

析构：停止计时并触发回调（吞掉回调异常）。

#### `StopwatchScope::StopwatchScope`（方法）

```cpp
StopwatchScope(const StopwatchScope&)
```

不可拷贝。

#### `StopwatchScope::operator`（方法）

```cpp
StopwatchScope& operator=(const StopwatchScope&)
```

不可拷贝赋值。

#### `StopwatchScope::StopwatchScope`（方法）

```cpp
StopwatchScope(StopwatchScope&& other) noexcept : stopwatch_(std::move(other.stopwatch_)) , onExit_(std::move(other.onExit_)) , active_(other.active_)
```

移动构造：所有权转给新对象。

- 参数 `other`：源计时器。
#### `StopwatchScope::operator`（方法）

```cpp
StopwatchScope& operator=(StopwatchScope&&)
```

不可移动赋值（计时起点已在构造时确定）。

#### `StopwatchScope::ElapsedMilliseconds`（方法）

```cpp
double ElapsedMilliseconds() const noexcept
```

查询当前累计耗时（不必等到析构）。

- 返回：毫秒。
#### `StopwatchScope::Restart`（方法）

```cpp
void Restart() noexcept
```

重新从零计时。

#### `StopwatchScope::Complete`（方法）

```cpp
void Complete()
```

提前结束并触发回调；之后析构不再重复触发。
