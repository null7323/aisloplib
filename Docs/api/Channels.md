# ASL API 参考 · Channels

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 4 |
| 类型 / 别名 | 15 |
| 方法 / 函数 | 63 |
| 字段 | 18 |
| 枚举值 | 4 |
| 符号总数 | 100 |
| 已文档化 | 100 |

## 头文件

- `ASL/Channels/Channel.h`
- `ASL/Channels/ChannelPerfKernels.h`
- `ASL/Channels/ChannelPipeline.h`
- `ASL/Channels/Channels.h`

## ASL/Channels/Channel.h

#### `BoundedChannelFullMode`（类型）

```cpp
enum class BoundedChannelFullMode : UInt8 {
```

类型 `BoundedChannelFullMode`：职责与用法见下列公开成员。

#### `Wait`（枚举值）

```cpp
Wait = 0
```

枚举值 `Wait`。

#### `DropNewest`（枚举值）

```cpp
DropNewest = 1
```

枚举值 `DropNewest`。

#### `DropOldest`（枚举值）

```cpp
DropOldest = 2
```

枚举值 `DropOldest`。

#### `DropWrite`（枚举值）

```cpp
DropWrite = 3
```

枚举值 `DropWrite`。

#### `ChannelClosedException`（类型）

```cpp
class ChannelClosedException : public Runtime::InvalidOperationException {
```

类型 `ChannelClosedException`：职责与用法见下列公开成员。

#### `ChannelClosedException::ChannelClosedException`（方法）

```cpp
ChannelClosedException() : Runtime::InvalidOperationException(String("The channel has been closed"))
```

提供 `ChannelClosedException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChannelClosedException::ChannelClosedException`（方法）

```cpp
explicit ChannelClosedException(String text) : Runtime::InvalidOperationException(std::move(text))
```

提供 `ChannelClosedException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChannelOptions`（类型）

```cpp
class ChannelOptions {
```

类型 `ChannelOptions`：职责与用法见下列公开成员。

#### `ChannelOptions::SingleReader`（字段）

```cpp
bool SingleReader
```

保存 `SingleReader` 的状态；类型与取值范围见声明。

#### `ChannelOptions::SingleWriter`（字段）

```cpp
bool SingleWriter
```

保存 `SingleWriter` 的状态；类型与取值范围见声明。

#### `ChannelOptions::AllowSynchronousContinuations`（字段）

```cpp
bool AllowSynchronousContinuations
```

保存 `AllowSynchronousContinuations` 的状态；类型与取值范围见声明。

#### `ChannelOptions::ChannelOptions`（方法）

```cpp
ChannelOptions() noexcept : SingleReader(false) , SingleWriter(false) , AllowSynchronousContinuations(false)
```

提供 `ChannelOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BoundedChannelOptions`（类型）

```cpp
class BoundedChannelOptions final : public ChannelOptions {
```

类型 `BoundedChannelOptions`：职责与用法见下列公开成员。

#### `BoundedChannelOptions::Capacity`（字段）

```cpp
SizeType Capacity
```

保存 `Capacity` 的状态；类型与取值范围见声明。

#### `BoundedChannelOptions::FullMode`（字段）

```cpp
BoundedChannelFullMode FullMode
```

保存 `FullMode` 的状态；类型与取值范围见声明。

#### `BoundedChannelOptions::BoundedChannelOptions`（方法）

```cpp
explicit BoundedChannelOptions(SizeType capacity) noexcept : Capacity(capacity) , FullMode(BoundedChannelFullMode::Wait)
```

提供 `BoundedChannelOptions` 相关的功能；具体语义见实现。

- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnboundedChannelOptions`（类型）

```cpp
class UnboundedChannelOptions final : public ChannelOptions {
```

类型 `UnboundedChannelOptions`：职责与用法见下列公开成员。

#### `UnboundedChannelOptions::UnboundedChannelOptions`（方法）

```cpp
UnboundedChannelOptions() noexcept
```

提供 `UnboundedChannelOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChannelState`（类型）

```cpp
struct ChannelState {
```

通道状态：由 Channel<T> 唯一持有；读写端只持非拥有指针

#### `ChannelState::WaitingWriter`（类型）

```cpp
struct WaitingWriter {
```

类型 `WaitingWriter`：职责与用法见下列公开成员。

#### `ChannelState::WaitingWriter::Item`（字段）

```cpp
T Item
```

保存 `Item` 的状态；类型与取值范围见声明。

#### `ChannelState::WaitingWriter::Signal`（字段）

```cpp
Threading::TaskCompletionSource<void> Signal
```

保存 `Signal` 的状态；类型与取值范围见声明。

#### `ChannelState::mutex`（字段）

```cpp
mutable std::mutex mutex
```

保存 `mutex` 的状态；类型与取值范围见声明。

#### `ChannelState::items`（字段）

```cpp
Collections::Deque<T> items
```

保存 `items` 的状态；类型与取值范围见声明。

#### `ChannelState::capacity`（字段）

```cpp
SizeType capacity
```

保存 `capacity` 的状态；类型与取值范围见声明。

#### `ChannelState::bounded`（字段）

```cpp
bool bounded
```

保存 `bounded` 的状态；类型与取值范围见声明。

#### `ChannelState::fullMode`（字段）

```cpp
BoundedChannelFullMode fullMode
```

保存 `fullMode` 的状态；类型与取值范围见声明。

#### `ChannelState::writerCompleted`（字段）

```cpp
bool writerCompleted
```

保存 `writerCompleted` 的状态；类型与取值范围见声明。

#### `ChannelState::readerCompleted`（字段）

```cpp
bool readerCompleted
```

保存 `readerCompleted` 的状态；类型与取值范围见声明。

#### `ChannelState::waitingReaders`（字段）

```cpp
Collections::List<Threading::TaskCompletionSource<T>> waitingReaders
```

保存 `waitingReaders` 的状态；类型与取值范围见声明。

#### `ChannelState::waitingReadiness`（字段）

```cpp
Collections::List<Threading::TaskCompletionSource<bool>> waitingReadiness
```

保存 `waitingReadiness` 的状态；类型与取值范围见声明。

#### `ChannelState::waitingWriters`（字段）

```cpp
Collections::List<WaitingWriter> waitingWriters
```

保存 `waitingWriters` 的状态；类型与取值范围见声明。

#### `ChannelState::completion`（字段）

```cpp
Threading::TaskCompletionSource<void> completion
```

保存 `completion` 的状态；类型与取值范围见声明。

#### `ChannelState::ChannelState`（方法）

```cpp
ChannelState(SizeType boundedCapacity, bool isBounded, BoundedChannelFullMode mode) : capacity(boundedCapacity) , bounded(isBounded) , fullMode(mode) , writerCompleted(false) , readerCompleted(false)
```

提供 `ChannelState` 相关的功能；具体语义见实现。

- 参数 `boundedCapacity`：其类型与用途由方法签名决定。
- 参数 `isBounded`：其类型与用途由方法签名决定。
- 参数 `mode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChannelState::IsFullLocked`（方法）

```cpp
bool IsFullLocked() const noexcept
```

判断 `IsFullLocked` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ChannelState::TakeFrontLocked`（方法）

```cpp
bool TakeFrontLocked(T& item, Collections::List<Delegate<void()>>& deferred)
```

取队首；队首被取走后，把一个挂起的写者补进队列

#### `ChannelState::WakeReadersLocked`（方法）

```cpp
void WakeReadersLocked(Collections::List<Delegate<void()>>& deferred)
```

把队列里的数据交给挂起的读端（可能一次唤醒多个），跳过已取消的等待者

#### `ChannelState::CompleteLocked`（方法）

```cpp
void CompleteLocked(Collections::List<Delegate<void()>>& deferred)
```

完成通道：唤醒所有等待者并让它们观察到 ChannelClosedException

#### `RunDeferred`（方法）

```cpp
inline void RunDeferred(Collections::List<Delegate<void()>>& deferred) noexcept
```

统一在锁外执行延迟完成的动作

#### `ChannelReader`（类型）

```cpp
class ChannelReader {
```

类型 `ChannelReader`：职责与用法见下列公开成员。

#### `ChannelReader::Count`（方法）

```cpp
SizeType Count() const
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ChannelReader::CanCount`（方法）

```cpp
bool CanCount() const noexcept
```

有界通道才能 O(1) 给出剩余容量；无界通道返回 false

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ChannelReader::TryRead`（方法）

```cpp
bool TryRead(T& item)
```

尝试完成 `TryRead` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ChannelReader::TryPeek`（方法）

```cpp
bool TryPeek(T& item) const
```

尝试完成 `TryPeek` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ChannelReader::ReadAsync`（方法）

```cpp
Threading::Task<T> ReadAsync( Threading::CancellationToken token = Threading::CancellationToken())
```

异步读取：没有数据时挂起，通道关闭时以 ChannelClosedException 结束

#### `ChannelReader::WaitToReadAsync`（方法）

```cpp
Threading::Task<bool> WaitToReadAsync( Threading::CancellationToken token = Threading::CancellationToken())
```

等到"有数据可读"或"通道已关闭"；返回 true 表示可以继续 TryRead

#### `ChannelReader::Completion`（方法）

```cpp
Threading::Task<void> Completion() const
```

读端完成信号：通道关闭且数据取空时完成

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ChannelReader::ReadAll`（方法）

```cpp
Collections::List<T> ReadAll()
```

同步读空当前队列（阻塞式消费的收尾）

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ChannelReader::Complete`（方法）

```cpp
void Complete()
```

标记读端结束（写端会观察到 Completion 完成）

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ChannelWriter`（类型）

```cpp
class ChannelWriter {
```

类型 `ChannelWriter`：职责与用法见下列公开成员。

#### `ChannelWriter::TryWrite`（方法）

```cpp
bool TryWrite(const T& item)
```

尝试完成 `TryWrite` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ChannelWriter::WriteAsync`（方法）

```cpp
Threading::Task<void> WriteAsync( const T& item, Threading::CancellationToken token = Threading::CancellationToken())
```

异步写入：有界通道满且策略为 Wait 时挂起

#### `ChannelWriter::TryComplete`（方法）

```cpp
bool TryComplete()
```

关闭写端：等待中的读端会收到 ChannelClosedException

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ChannelWriter::Complete`（方法）

```cpp
void Complete()
```

提供 `Complete` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChannelWriter::Completion`（方法）

```cpp
Threading::Task<void> Completion() const
```

提供 `Completion` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Channel`（类型）

```cpp
class Channel {
```

类型 `Channel`：职责与用法见下列公开成员。

#### `Channel::Channel`（方法）

```cpp
Channel(const Channel&)
```

构造 `Channel`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Channel&`。
#### `Channel::operator`（方法）

```cpp
Channel& operator=(const Channel&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Channel::Channel`（方法）

```cpp
Channel(Channel&&) noexcept
```

构造 `Channel`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Channel&&`。
#### `Channel::operator`（方法）

```cpp
Channel& operator=(Channel&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Channel::CreateUnbounded`（方法）

```cpp
static Channel<T> CreateUnbounded()
```

构造并返回 `CreateUnbounded` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Channel::CreateUnbounded`（方法）

```cpp
static Channel<T> CreateUnbounded( const UnboundedChannelOptions& /*options*/)
```

函数 `CreateUnbounded`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const UnboundedChannelOptions& options`。
- 返回：操作结果。
#### `Channel::CreateBounded`（方法）

```cpp
static Channel<T> CreateBounded(SizeType capacity)
```

构造并返回 `CreateBounded` 描述的新实例或结果。

- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Channel::CreateBounded`（方法）

```cpp
static Channel<T> CreateBounded(const BoundedChannelOptions& options)
```

构造并返回 `CreateBounded` 描述的新实例或结果。

- 参数 `options`：可选项；默认值表示采用实现推荐的默认行为。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Channel::Reader`（方法）

```cpp
ChannelReader<T>& Reader() noexcept
```

读端（引用；Channel 必须比它活得久）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Channel::Writer`（方法）

```cpp
ChannelWriter<T>& Writer() noexcept
```

写端（引用；Channel 必须比它活得久）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Channels/ChannelPerfKernels.h

#### `ChannelPerfKernels`（类型）

```cpp
class ChannelPerfKernels final {
```

通道消息字节与位图内核。

#### `ChannelPerfKernels::ChannelPerfKernels`（方法）

```cpp
ChannelPerfKernels()
```

静态类，禁止实例化。

#### `ChannelPerfKernels::ChannelPerfKernelsCountByte`（方法）

```cpp
static SizeType ChannelPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `ChannelPerfKernels::ChannelPerfKernelsTrailingZeros64`（方法）

```cpp
static int ChannelPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `ChannelPerfKernels::ChannelPerfKernelsHash64`（方法）

```cpp
static UInt64 ChannelPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Channels/ChannelPipeline.h

#### `ChannelPipe`（类型）

```cpp
class ChannelPipe final {
```

类型 `ChannelPipe`：职责与用法见下列公开成员。

#### `ChannelPipe::FanOut`（方法）

```cpp
static Collections::List<ChannelWriter<T>> FanOut( ChannelReader<T>& source, const Collections::List<ChannelWriter<T>>& targets)
```

把源通道当前可读的元素按轮询顺序分发给 targets。

- 参数 `source`：源通道读端；本函数只消费它，不负责完成它。
- 参数 `targets`：目标通道写端列表，按列表顺序轮询。
- 返回：与 targets 内容相同的写端列表（channel 的读写端是非拥有句柄，复制即 共享同一队列），便于调用方继续持有这些目标。
- 说明：1. 分发是严格轮询的：第 1 个元素给 targets[0]，第 2 个给 targets[1]， 依此类推，游标在调用内保持，不会每次都从头开始； 2. 某个目标已满时跳过它去试下一个；只有当**所有**目标都写不进时才停止， 此时未投递的元素仍留在 source 中（背压），不会丢失； 3. 空 targets 直接返回，源通道不被消费； 4. 单线程假设：并发调用同一组 target 时，轮询顺序无法保证交替。
#### `ChannelPipe::FanIn`（方法）

```cpp
static UInt64 FanIn(const Collections::List<ChannelReader<T>*>& sources, ChannelWriter<T>& target, SizeType maxPerRound = 16)
```

把多个源合并到一个目标：每轮对每个源最多取一个元素，按列表顺序轮询。

- 参数 `sources`：源通道读端指针列表；空指针项被跳过。
- 参数 `target`：唯一的目标写端。
- 参数 `maxPerRound`：本次调用最多转发的元素数（0 表示不做事）。
- 返回：实际转发的元素数。
- 说明：1. 「一轮」= 顺序扫过全部源、每源至多一个元素；扫完还有源可读就再来一轮。 这样慢源不会被快源长期饿死，符合轮询合并的直觉； 2. maxPerRound 是**总预算**而不是每源预算：达到预算立即返回，剩余元素留在 各自源中； 3. 目标满时立刻返回当前计数，不消费源（背压，零丢失）； 4. 某一轮一个元素都没拿到即视为源已抽干，提前结束，避免空转。
#### `ChannelPipe::Pump`（方法）

```cpp
static UInt64 Pump(ChannelReader<T>& source, ChannelWriter<T>& target, SizeType maxItems)
```

把一个源直接接到一个目标（单级流水线的最简形式）。

- 参数 `source`：源通道读端。
- 参数 `target`：目标通道写端。
- 参数 `maxItems`：本次调用最多搬运的元素数。
- 返回：实际搬运的元素数。
- 说明：目标写不进就停止本轮，元素留在 source（背压）；源读空也立即返回， 因此本函数永远不会阻塞。返回值小于 maxItems 表示「已搬空或目标满」， 调用方据此决定是继续泵还是让出。
#### `ChannelBatcher`（类型）

```cpp
class ChannelBatcher final {
```

类型 `ChannelBatcher`：职责与用法见下列公开成员。

#### `ChannelBatcher::ChannelBatcher`（方法）

```cpp
explicit ChannelBatcher(SizeType batchSize, Int64 flushIntervalMs = 0) : batchLimit(batchSize == 0 ? 1 : batchSize) , flushIntervalMs(flushIntervalMs > 0 ? flushIntervalMs : 0) , lastFlushMs(0) , clockStarted(false) , emittedBatches(0)
```

构造攒批器。

- 参数 `batchSize`：一批的元素个数；传 0 按 1 处理。
- 参数 `flushIntervalMs`：时间间隔上限（毫秒）；小于等于 0 表示只按数量攒批。计时基准是 Add 传入的 nowMs，构造时并不读时钟，因此时间轴完全由调用方掌控。
#### `ChannelBatcher::Add`（方法）

```cpp
bool Add(const T& item, Int64 nowMs, Collections::List<T>& batch)
```

追加一个元素，必要时输出一批。

- 参数 `item`：要追加的元素，按拷贝保存。
- 参数 `nowMs`：当前时刻（毫秒，单调递增，由调用方提供）。
- 参数 `batch`：输出参数：本次输出时先清空再填入整批元素；不输出时保持原样不动。
- 返回：本次调用是否输出了元素（true 表示 batch 已被重写）。
- 说明：1. 攒满 batchSize 立即输出（数量优先，不看时间）； 2. 未攒满但距上次输出（或首次 Add）已超过 flushIntervalMs 时也输出， 这批可能不足 batchSize——这是「不让元素久等」的兜底； 3. 首次 Add 只负责启动计时，不会因为 nowMs 很大就立刻输出； 4. nowMs 回退（非单调）不会输出，也不会把时间轴改小。
#### `ChannelBatcher::Flush`（方法）

```cpp
Collections::List<T> Flush()
```

强制取出全部待发元素（不足一批也输出），并清空内部缓冲。

- 返回：剩余元素组成的列表；没有剩余时返回空列表。
- 说明：1. 非空输出会累加 BatchCount，与 Add 的输出计数口径一致； 2. 同时重置时间轴：下一次 Add 重新开始计时，避免「刚刚 Flush 过又马上 触发一次间隔输出」； 3. 返回的列表是**独立副本**（内部缓冲已转移到返回值），调用方随意持有。
#### `ChannelBatcher::PendingCount`（方法）

```cpp
SizeType PendingCount() const noexcept
```

当前尚未输出的元素个数。

- 返回：pending 的长度；不触发任何输出判断。
#### `ChannelBatcher::BatchCount`（方法）

```cpp
UInt64 BatchCount() const noexcept
```

累计已输出的批次数（Add 的输出与 Flush 的非空输出都计入）。

- 返回：单调递增的批次数。
#### `ChannelMultiplexer`（类型）

```cpp
class ChannelMultiplexer final {
```

类型 `ChannelMultiplexer`：职责与用法见下列公开成员。

#### `ChannelMultiplexer::AddRoute`（方法）

```cpp
void AddRoute(const TKey& key, ChannelWriter<T> writer)
```

注册一个 key 的目标；key 已存在时覆盖原目标。

- 参数 `key`：路由键。
- 参数 `writer`：该 key 对应的目标写端（按值保存，共享同一队列）。
- 返回：无返回值。
- 说明：键类型需支持 ASL::Hash 与 ASL::EqualTo 的默认实现（整数、枚举、浮点、 指针、平凡可拷贝类型、std::string 等）；自定义类型请特化 ASL::Hash。
#### `ChannelMultiplexer::Dispatch`（方法）

```cpp
bool Dispatch(const T& item, Delegate<TKey(const T&)> selector)
```

用 selector 算出 key 并尝试写入对应目标。

- 参数 `item`：待分发元素。
- 参数 `selector`：从元素提取 key 的同步函数；为空时视为无路由。
- 返回：写入成功返回 true；无路由、selector 为空或目标已满返回 false。
- 说明：1. 只做一次 TryWrite，不重试、不轮询其它目标：分流是「定向往里塞」， 目标满就意味着这个 key 的消费端跟不上； 2. 失败一律计入 Dropped（元素被本组件丢弃），成功计入 Dispatched； 3. 调用方可以用 Dropped 的相对增长判断某个 key 是否需要加容量或加消费者。
#### `ChannelMultiplexer::RouteCount`（方法）

```cpp
SizeType RouteCount() const noexcept
```

当前路由条目数。

- 返回：路由表大小；同一个 key 覆盖不会增加计数。
#### `ChannelMultiplexer::Dispatched`（方法）

```cpp
UInt64 Dispatched() const noexcept
```

累计成功分发的元素数。

- 返回：单调递增的计数。
#### `ChannelMultiplexer::Dropped`（方法）

```cpp
UInt64 Dropped() const noexcept
```

累计被丢弃的元素数（无路由、selector 为空、目标满都计入）。

- 返回：单调递增的计数。
#### `ChannelPipelineBuilder`（类型）

```cpp
class ChannelPipelineBuilder final {
```

类型 `ChannelPipelineBuilder`：职责与用法见下列公开成员。

#### `ChannelPipelineBuilder::ChannelPipelineBuilder`（方法）

```cpp
ChannelPipelineBuilder()
```

构造 `ChannelPipelineBuilder`：按参数初始化实例。

#### `ChannelPipelineBuilder::~ChannelPipelineBuilder`（方法）

```cpp
~ChannelPipelineBuilder()
```

析构：释放本对象持有的全部通道。

- 说明：通道归 builder 所有，Build() 返回的 reader 指针指向这些通道内部的 读端对象，因此 builder 析构（或再次调用 Source 重建）后该指针失效； 需要延长生命周期时请把元素读完再销毁 builder。
#### `ChannelPipelineBuilder::Source`（方法）

```cpp
ChannelPipelineBuilder& Source()
```

起点：创建一个无界通道作为 source。

- 返回：自身引用，便于链式调用。
- 说明：重复调用会丢弃当前整条流水线（包括已追加的各级与未读元素）， 并从一条新的空 source 重新开始。
#### `ChannelPipelineBuilder::Map`（方法）

```cpp
ChannelPipelineBuilder& Map(Delegate<T(const T&)> transform)
```

追加一级同步变换，输出写入一条新的中间通道。

- 参数 `transform`：元素变换函数；为空时该级原样透传（仍占一级）。
- 返回：自身引用，便于链式调用。
- 说明：尚未调用 Source 时会自动补一条 source，因此 Source 可省略。 变换在 Step 中同步执行，抛异常会穿出 Step（本类不吞异常）。
#### `ChannelPipelineBuilder::Where`（方法）

```cpp
ChannelPipelineBuilder& Where(Delegate<bool(const T&)> predicate)
```

追加一级过滤，被过滤掉的元素只计数、不进入下游。

- 参数 `predicate`：保留谓词，返回 true 表示放行；为空时全部放行。
- 返回：自身引用，便于链式调用。
- 说明：未通过的元素在 Step 中被消费并累加到 FilteredCount，不会写入下一级。
#### `ChannelPipelineBuilder::Build`（方法）

```cpp
ChannelReader<T>* Build()
```

结束构建：返回末端通道的读端指针，由调用方负责消费。

- 返回：指向末端 ChannelReader 的非拥有指针，生命周期由本 builder 保证： builder 存活期间始终有效，builder 析构或再次 Source() 后失效。 多次 Build() 返回同一指针。
- 说明：尚未调用 Source 时会自动创建一条只有 source 的流水线（末端即 source）。
#### `ChannelPipelineBuilder::Input`（方法）

```cpp
ChannelWriter<T>& Input()
```

源通道写端：用于向流水线投喂数据。

- 返回：source 的写端引用；builder 析构或 Source() 重建后失效。
#### `ChannelPipelineBuilder::StageCount`（方法）

```cpp
SizeType StageCount() const noexcept
```

已追加的处理级数（Map + Where 的个数，source 不计入）。

- 返回：级数。
#### `ChannelPipelineBuilder::FilteredCount`（方法）

```cpp
UInt64 FilteredCount() const noexcept
```

累计被 Where 丢弃的元素数。

- 返回：单调递增的计数。
#### `ChannelPipelineBuilder::Step`（方法）

```cpp
bool Step()
```

手动推进一级：从末级往前，每级最多搬运一个元素。

- 返回：本次调用是否有推进（至少有一个元素被处理）。
- 说明：1. 顺序是从下游往上游：先把末级空间的占用往下游腾，上游才可能写得进， 因此一次 Step 之后下游不会因为「刚被上游塞满」而卡住； 2. 每一级都遵守背压：下一级写不进时不消费本级输入，元素留在原处； 3. Where 拒绝的元素被消费并计数，这同样算「有推进」； 4. 返回 false 表示整条链路上没有任何元素可动（已抽干或全部卡在下游）， 调用方可以据此结束循环； 5. 单线程假设：多线程并发调用同一 builder 的 Step 会破坏级间顺序。
#### `ChannelPipelineBuilder::Complete`（方法）

```cpp
void Complete()
```

标记输入结束：完成 source 写端，并把完成状态随排空逐级向下游传播。

- 说明：1. 只完成「已经排空」的那一级：某一级还有未处理的元素时，它的下游不会 被提前完成，否则 TryWrite 会失败、尾巴数据被丢掉； 2. 返回后仍需继续 Step 把在途元素推完（或由消费线程消费）， 完全排空后末端 reader 才会观察到关闭； 3. 重复调用无副作用。