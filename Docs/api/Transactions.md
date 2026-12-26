# ASL API 参考 · Transactions

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 5 |
| 类型 / 别名 | 38 |
| 方法 / 函数 | 159 |
| 字段 | 16 |
| 枚举值 | 44 |
| 符号总数 | 257 |
| 已文档化 | 257 |

## 头文件

- `ASL/Transactions/Replication.h`
- `ASL/Transactions/Saga.h`
- `ASL/Transactions/TransactionProtocols.h`
- `ASL/Transactions/Transactions.h`
- `ASL/Transactions/WalPerfKernels.h`

## ASL/Transactions/Replication.h

#### `ToHex16`（方法）

```cpp
inline String ToHex16(UInt64 value)
```

把无符号整数写成 16 位小写十六进制。

- 参数 `value`：待写出的值。
- 返回：恰好 16 个字符的十六进制串。
#### `TryParseHex16`（方法）

```cpp
inline bool TryParseHex16(const String& text, SizeType offset, UInt64& value)
```

解析 16 位十六进制串。

- 参数 `text`：UTF-8 文本。
- 参数 `offset`：起始下标。
- 参数 `value`：输出值。
- 返回：成功返回 true。
#### `LamportClock`（类型）

```cpp
struct LamportClock final {
```

Lamport 逻辑时钟：只保证「因果在后则计数更大」，不区分并发。

- 说明：单计数器无法给出全序：两个节点可能产生相同的计数，而它们之间并无因果关系。 因此凡是用它做「最后写入者」裁决的地方，都必须再绑定一个节点 id 作为平局 依据——本文件的 `LwwRegister` 就是这么做的，单独比较计数是不安全的。
#### `LamportClock::Counter`（字段）

```cpp
UInt64 Counter
```

当前计数。

#### `LamportClock::Node`（字段）

```cpp
String Node
```

拥有该时钟的节点标识（用于全序平局裁决）。

#### `LamportClock::Tick`（方法）

```cpp
UInt64 Tick() noexcept
```

本地事件：计数自增。

- 返回：自增后的计数。
#### `LamportClock::Merge`（方法）

```cpp
UInt64 Merge(UInt64 remoteCounter) noexcept
```

收到远程事件后推进本地时钟（Lamport 1987 的合并规则）。

- 参数 `remoteCounter`：远程计数。
- 返回：合并后的计数（恒大于两边的输入）。
#### `LamportClock::Observe`（方法）

```cpp
void Observe(UInt64 remoteCounter) noexcept
```

只观察远程计数而不产生本地事件（用于批量接收后统一推进）。

- 参数 `remoteCounter`：远程计数。
#### `TimestampOrder`（类型）

```cpp
enum class TimestampOrder : UInt8 {
```

Lamport 时间戳的全序比较结果。

#### `Equal`（枚举值）

```cpp
Equal = 0
```

两个时间戳完全相等（计数与节点都相同）。

#### `Less`（枚举值）

```cpp
Less = 1
```

左侧在前。

#### `Greater`（枚举值）

```cpp
Greater = 2
```

左侧在后。

#### `CompareTimestamps`（方法）

```cpp
inline TimestampOrder CompareTimestamps(UInt64 leftCounter, const String& leftNode, UInt64 rightCounter, const String& rightNode)
```

把 (计数, 节点) 当作全序键来比较。

- 参数 `leftCounter`：左侧计数。
- 参数 `leftNode`：左侧节点标识。
- 参数 `rightCounter`：右侧计数。
- 参数 `rightNode`：右侧节点标识。
- 返回：比较结果。
- 说明：先比计数；计数相等时按节点 id 的字节序比较。这个平局规则必须是全序且 与节点无关（所有副本看到同一对时间戳都得到同一结论），否则「最后写入者胜」 会在不同副本上选出不同的赢家。
#### `ClockRelation`（类型）

```cpp
enum class ClockRelation : UInt8 {
```

两个向量的因果序关系。

#### `Equal`（枚举值）

```cpp
Equal = 0
```

两边每个分量都相等。

#### `Before`（枚举值）

```cpp
Before = 1
```

左侧每个分量 ≤ 右侧且至少一个严格小于。

#### `After`（枚举值）

```cpp
After = 2
```

右侧每个分量 ≤ 左侧且至少一个严格小于。

#### `Concurrent`（枚举值）

```cpp
Concurrent = 3
```

存在互不包含的分量：两边并发，无法定序。

#### `VectorClock`（类型）

```cpp
class VectorClock final {
```

按节点计数的向量时钟。

- 说明：只有它能回答「这两次写入是否并发」。LamportClock 会把并发也排成先后， 从而在不该覆盖的时候覆盖数据；向量时钟则明确返回 Concurrent，让调用方 走 CRDT 合并而不是覆盖。
#### `VectorClock::Tick`（方法）

```cpp
UInt64 Tick(const String& node)
```

本节点计数自增。

- 参数 `node`：节点标识，空串视为非法并被忽略。
- 返回：自增后的该节点计数；节点为空时返回 0。
#### `VectorClock::Set`（方法）

```cpp
void Set(const String& node, UInt64 value)
```

设置某节点的计数（不递增，用于反序列化或强制对齐）。

- 参数 `node`：节点标识。
- 参数 `value`：目标计数。
#### `VectorClock::Count`（方法）

```cpp
UInt64 Count(const String& node) const
```

读取某节点的计数。

- 参数 `node`：节点标识。
- 返回：计数；未出现的节点为 0。
#### `VectorClock::Merge`（方法）

```cpp
void Merge(const VectorClock& other)
```

合并另一个向量时钟（逐节点取最大值）。

- 参数 `other`：另一个时钟。
#### `VectorClock::Relation`（方法）

```cpp
ClockRelation Relation(const VectorClock& other) const
```

判断与另一个时钟的因果关系。

- 参数 `other`：另一个时钟。
- 返回：四态关系之一。
#### `VectorClock::ComponentCount`（方法）

```cpp
SizeType ComponentCount() const noexcept
```

节点数。

- 返回：已记录的非零分量个数。
#### `VectorClock::ToMap`（方法）

```cpp
Collections::Dictionary<String, UInt64> ToMap() const
```

导出为「节点 → 计数」的副本（便于传输与调试输出）。

- 返回：有序的键值列表。
#### `VectorClock::FromMap`（方法）

```cpp
void FromMap(const Collections::Dictionary<String, UInt64>& map)
```

从「节点 → 计数」导入，已存在分量取较大值。

- 参数 `map`：待导入的映射。
#### `VectorClock::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部分量。

#### `VectorClock::ToString`（方法）

```cpp
String ToString() const
```

确定性文本表示：按节点排序后的 `node=hex` 列表。

- 返回：形如 `a=0000000000000001,b=0000000000000002` 的串。
- 说明：排序是必要的：两个副本合并后若只是插入顺序不同，逐字节比较会误判不等。 这里自己排一遍，保证「状态相同 ⇒ 串相同」。
#### `VectorClock::TryParse`（方法）

```cpp
bool TryParse(const String& text)
```

从 ToString 的格式恢复。

- 参数 `text`：文本。
- 返回：解析成功返回 true；格式不符时保持原状。
#### `VectorClock::Equals`（方法）

```cpp
bool Equals(const VectorClock& other) const
```

逐分量的结构相等（与 ToString 等价，但避免临时串）。

- 参数 `other`：另一个时钟。
- 返回：所有分量相等时返回 true。
#### `LwwRegister`（类型）

```cpp
class LwwRegister final {
```

最后写入者胜寄存器：并发写由 (时间戳, 节点) 全序决定赢家。

- 类型参数 `T`：值类型，需要可拷贝与可比较。
#### `LwwRegister::LwwRegister`（方法）

```cpp
LwwRegister()
```

默认构造：无值，时间戳为 0。

#### `LwwRegister::LwwRegister`（方法）

```cpp
LwwRegister(const T& value, UInt64 counter, const String& node) : value_(value) , counter_(counter) , node_(node) , present_(true)
```

用初值与初值时间戳构造。

- 参数 `value`：初值。
- 参数 `counter`：初值时间戳。
- 参数 `node`：写入者节点。
#### `LwwRegister::Assign`（方法）

```cpp
void Assign(const T& value, LamportClock& clock)
```

写入新值，时间戳自增（本地事件）。

- 参数 `value`：新值。
- 参数 `clock`：本地时钟，会被 Tick 一次。
#### `LwwRegister::Merge`（方法）

```cpp
bool Merge(const LwwRegister& other)
```

合并另一个寄存器，按 (时间戳, 节点) 全序取胜者。

- 参数 `other`：另一个寄存器。
- 返回：本对象是否发生了变化。
- 说明：平局时不会「都保留」——寄存器只能有一个值。选择「时间戳大者胜， 相等则节点 id 大者胜」，两边副本执行同一规则因此结论一致。
#### `LwwRegister::Value`（方法）

```cpp
const T& Value() const noexcept
```

当前值（未写入过时返回默认构造值）。

- 返回：值。
#### `LwwRegister::HasValue`（方法）

```cpp
bool HasValue() const noexcept
```

是否已经写入过。

- 返回：写入过返回 true。
#### `LwwRegister::Counter`（方法）

```cpp
UInt64 Counter() const noexcept
```

赢家时间戳计数。

- 返回：计数。
#### `LwwRegister::Node`（方法）

```cpp
const String& Node() const noexcept
```

赢家节点。

- 返回：节点标识。
#### `GCounter`（类型）

```cpp
class GCounter final {
```

只增计数器（每个节点只能增加自己的分量）。

#### `GCounter::Increment`（方法）

```cpp
void Increment(const String& node, UInt64 amount = 1)
```

本节点分量自增。

- 参数 `node`：节点标识，空串被忽略。
- 参数 `amount`：增量。
#### `GCounter::Merge`（方法）

```cpp
bool Merge(const GCounter& other)
```

合并（逐节点取 max）。

- 参数 `other`：另一个计数器。
- 返回：本对象是否发生变化。
#### `GCounter::Value`（方法）

```cpp
UInt64 Value() const
```

总值（所有节点分量之和）。

- 返回：合计。
#### `GCounter::Count`（方法）

```cpp
UInt64 Count(const String& node) const
```

某节点的分量。

- 参数 `node`：节点标识。
- 返回：该节点分量。
#### `GCounter::ToString`（方法）

```cpp
String ToString() const
```

确定性文本（排序后的 node=hex 列表）。

- 返回：文本表示。
#### `GCounter::Equals`（方法）

```cpp
bool Equals(const GCounter& other) const
```

结构相等。

- 参数 `other`：另一个计数器。
- 返回：全部分量相同时返回 true。
#### `PNCounter`（类型）

```cpp
class PNCounter final {
```

正负计数器：一对只增计数器，合并后可能为负。

#### `PNCounter::Increment`（方法）

```cpp
void Increment(const String& node, UInt64 amount = 1)
```

增量（对正分量操作）。

- 参数 `node`：节点标识。
- 参数 `amount`：增量。
#### `PNCounter::Decrement`（方法）

```cpp
void Decrement(const String& node, UInt64 amount = 1)
```

减量（对负分量操作）。

- 参数 `node`：节点标识。
- 参数 `amount`：减量。
#### `PNCounter::Merge`（方法）

```cpp
bool Merge(const PNCounter& other)
```

合并两个计数器。

- 参数 `other`：另一个计数器。
- 返回：本对象是否发生变化。
#### `PNCounter::Value`（方法）

```cpp
Int64 Value() const
```

当前值（可为负）。

- 返回：有符号合计。
#### `PNCounter::ToString`（方法）

```cpp
String ToString() const
```

确定性文本（正负两段）。

- 返回：形如 `p:a=1|n:a=2` 的串。
#### `PNCounter::Equals`（方法）

```cpp
bool Equals(const PNCounter& other) const
```

结构相等。

- 参数 `other`：另一个计数器。
- 返回：两段都相等时返回 true。
#### `OrSet`（类型）

```cpp
class OrSet final {
```

观察移除集合（add-wins）：Add 生成唯一标签，Remove 只删已观察到的标签。

- 类型参数 `T`：元素类型，需要可比较且可哈希（本实现用线性查找比较）。
- 说明：关键语义：删除不是「把元素抹掉」，而是「删掉我这一侧确实见过的那些标签」。 于是 A 的 Add（标签 A1）与 B 的 Remove（B 只见过 A0 或什么都没见过）合并后， 元素仍然存在——这正是分布式「加 vs 删」并发时应当保留数据的选择。 初版常见错误是把 Remove 写成「整个元素移除」，那样会丢掉别人刚加进去的副本。
#### `OrSet::Add`（方法）

```cpp
String Add(const T& value, const String& node, UInt64 sequence)
```

添加元素，并在本节点生成一个唯一标签。

- 参数 `value`：元素。
- 参数 `node`：节点标识（与序号共同构成标签）。
- 参数 `sequence`：该节点内的单调序号（调用方保证唯一）。
- 返回：生成的标签文本。
#### `OrSet::Remove`（方法）

```cpp
SizeType Remove(const T& value)
```

移除本副本观察到的该元素的全部标签。

- 参数 `value`：元素。
- 返回：被移除的标签数；0 表示本副本没见过它（因此不产生任何效果）。
#### `OrSet::Merge`（方法）

```cpp
bool Merge(const OrSet& other)
```

合并另一个副本（按标签取并集）。

- 参数 `other`：另一个副本。
- 返回：本对象是否发生变化。
#### `OrSet::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

是否包含元素。

- 参数 `value`：元素。
- 返回：含至少一个标签时返回 true。
#### `OrSet::Elements`（方法）

```cpp
Collections::List<T> Elements() const
```

去重后的元素列表（按首次出现顺序）。

- 返回：元素列表。
#### `OrSet::TagCount`（方法）

```cpp
SizeType TagCount() const noexcept
```

标签总数（并非元素个数：同一元素可有多个标签）。

- 返回：标签数。
#### `OrSet::ToString`（方法）

```cpp
String ToString() const
```

确定性文本：按标签排序后的 `tag` 列表。

- 返回：文本表示。
#### `OrSet::Equals`（方法）

```cpp
bool Equals(const OrSet& other) const
```

结构相等（标签集合相同即相等）。

- 参数 `other`：另一个副本。
- 返回：标签集合相同时返回 true。
#### `LwwSetBias`（类型）

```cpp
enum class LwwSetBias : UInt8 {
```

LWW 集合的平局策略。

#### `AddWins`（枚举值）

```cpp
AddWins = 0
```

时间戳相等时保留元素（add-wins）。

#### `RemoveWins`（枚举值）

```cpp
RemoveWins = 1
```

时间戳相等时移除元素（remove-wins）。

#### `LwwElementSet`（类型）

```cpp
class LwwElementSet final {
```

元素级 LWW 集合：增删各带时间戳，合并取较大者。

- 类型参数 `T`：元素类型。
- 说明：与 OrSet 的区别：OrSet 只增标签，语义上是 add-wins 且不会「真正删除」； LWW 集合为每个元素保存一个时间戳，删除也是带时间戳的事件，因此**能够真正 让删除生效**，代价是依赖时钟（并发时按全序裁决，可能丢掉一侧的写）。 需要「删除必须最终生效」时选它，需要「绝不丢新增」时选 OrSet。
#### `LwwElementSet::LwwElementSet`（方法）

```cpp
explicit LwwElementSet(LwwSetBias bias = LwwSetBias::AddWins) noexcept : bias_(bias)
```

构造。

- 参数 `bias`：平局策略，默认 add-wins。
#### `LwwElementSet::Add`（方法）

```cpp
void Add(const T& value, UInt64 counter, const String& node)
```

带时间戳地加入元素。

- 参数 `value`：元素。
- 参数 `counter`：时间戳计数。
- 参数 `node`：写入节点。
#### `LwwElementSet::Remove`（方法）

```cpp
void Remove(const T& value, UInt64 counter, const String& node)
```

带时间戳地移除元素。

- 参数 `value`：元素。
- 参数 `counter`：时间戳计数。
- 参数 `node`：写入节点。
#### `LwwElementSet::Merge`（方法）

```cpp
bool Merge(const LwwElementSet& other)
```

合并另一个集合。

- 参数 `other`：另一个集合。
- 返回：本对象是否发生变化。
#### `LwwElementSet::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

是否包含元素（存在且时间戳为「加入」）。

- 参数 `value`：元素。
- 返回：包含返回 true。
#### `LwwElementSet::Elements`（方法）

```cpp
Collections::List<T> Elements() const
```

当前存活的元素列表（按首次出现顺序）。

- 返回：元素列表。
#### `LwwElementSet::EntryCount`（方法）

```cpp
SizeType EntryCount() const noexcept
```

条目总数（含已移除的墓碑）。

- 返回：条目数。
#### `LwwElementSet::ToString`（方法）

```cpp
String ToString() const
```

确定性文本：按元素首次出现顺序输出 `present:counter:node`。

- 返回：文本表示。
#### `LwwElementSet::Equals`（方法）

```cpp
bool Equals(const LwwElementSet& other) const
```

结构相等。

- 参数 `other`：另一个集合。
- 返回：条目顺序与时间戳都相同时返回 true。
## ASL/Transactions/Saga.h

#### `Saga`（类型）

```cpp
class Saga final {
```

补偿事务：正向执行 + 失败时逆序补偿。

#### `Saga::Action`（别名）

```cpp
using Action = Delegate<void()>
```

正向动作。

#### `Saga::Compensation`（别名）

```cpp
using Compensation = Delegate<void()>
```

补偿动作。

#### `Saga::CompensationFailureHandler`（别名）

```cpp
using CompensationFailureHandler = Delegate<void(SizeType, const Runtime::Exception&)>
```

补偿失败回调：参数为步骤下标与异常。

#### `Saga::State`（类型）

```cpp
enum class State : UInt8 {
```

Saga 的生命周期状态。

#### `Saga::NotStarted`（枚举值）

```cpp
NotStarted = 0
```

尚未执行。

#### `Saga::Running`（枚举值）

```cpp
Running
```

正在执行。

#### `Saga::Completed`（枚举值）

```cpp
Completed
```

所有步骤成功。

#### `Saga::Compensated`（枚举值）

```cpp
Compensated
```

失败且已完成补偿。

#### `Saga::Failed`（枚举值）

```cpp
Failed
```

失败但补偿尚未发生（理论上不会停留在此状态）。

#### `Saga::Saga`（方法）

```cpp
Saga()
```

构造空 Saga。

#### `Saga::Saga`（方法）

```cpp
Saga(const Saga&)
```

构造 `Saga`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Saga&`。
#### `Saga::operator`（方法）

```cpp
Saga& operator=(const Saga&)
```

禁止拷贝赋值。

#### `Saga::Saga`（方法）

```cpp
Saga(Saga&&) noexcept
```

允许移动（步骤表与状态整体转移）。

#### `Saga::operator`（方法）

```cpp
Saga& operator=(Saga&&) noexcept
```

允许移动赋值。

#### `Saga::~Saga`（方法）

```cpp
~Saga()
```

析构。

#### `Saga::AddStep`（方法）

```cpp
void AddStep(const String& name, Action forward, Compensation backward)
```

追加一个步骤。

- 参数 `name`：步骤名，用于诊断。
- 参数 `forward`：正向动作，可为空表示"无事可做"。
- 参数 `backward`：补偿动作，可为空表示"无需补偿"。
#### `Saga::Execute`（方法）

```cpp
bool Execute(bool compensateFailedStep = true)
```

顺序执行所有步骤；失败时自动补偿。

- 参数 `compensateFailedStep`：失败步骤本身是否也参与补偿，默认 true。
- 返回：全部成功时 true。
#### `Saga::Compensate`（方法）

```cpp
SizeType Compensate()
```

手动补偿已经成功的步骤（用于超时、外部取消等场景）。

- 返回：本次实际执行的补偿步骤数。
#### `Saga::StepCount`（方法）

```cpp
SizeType StepCount() const noexcept
```

步骤总数。

- 返回：步骤数。
#### `Saga::ExecutedCount`（方法）

```cpp
SizeType ExecutedCount() const noexcept
```

已成功执行的步骤数。

- 返回：步骤数。
#### `Saga::FailedStepIndex`（方法）

```cpp
Int64 FailedStepIndex() const noexcept
```

失败步骤下标，-1 表示没有失败。

- 返回：下标或 -1。
#### `Saga::FailedStepName`（方法）

```cpp
const String& FailedStepName() const noexcept
```

失败步骤名，没有失败时为空串。

- 返回：名字。
#### `Saga::GetState`（方法）

```cpp
State GetState() const noexcept
```

当前状态。

- 返回：状态。
#### `Saga::CompensationFailureCount`（方法）

```cpp
SizeType CompensationFailureCount() const noexcept
```

补偿失败的次数（补偿动作本身抛异常的次数）。

- 返回：次数。
#### `Saga::SetCompensationFailureHandler`（方法）

```cpp
void SetCompensationFailureHandler(CompensationFailureHandler handler)
```

设置补偿失败回调。

- 参数 `handler`：回调，参数为步骤下标与异常。
## ASL/Transactions/TransactionProtocols.h

#### `Number`（方法）

```cpp
inline String Number(Int64 value)
```

把整数转成 `String`，仅用于拼接诊断日志。

- 参数 `value`：要格式化的整数，含负数。
- 返回：十进制文本，不带前导零与正号。
#### `Label`（方法）

```cpp
inline String Label(const String& name)
```

参与者名字的可读形式：空名字替换成占位符，避免日志出现空字段。

- 参数 `name`：调用方登记的参与者名字，允许为空。
- 返回：非空文本：原名字，或 `<unnamed>`。
#### `CompensationStack`（类型）

```cpp
class CompensationStack final {
```

类型 `CompensationStack`：职责与用法见下列公开成员。

#### `CompensationStack::Push`（方法）

```cpp
void Push(const String& description, Delegate<bool()> compensate)
```

压入一个补偿动作，它将在栈顶等待执行。

- 参数 `description`：步骤描述，只用于日志与人工排障，允许为空。
- 参数 `compensate`：撤销动作；返回 true 表示撤销成功，允许为空（表示无需撤销）。
- 说明：压栈顺序即正向执行顺序，补偿时的执行顺序与之相反。
#### `CompensationStack::CompensateAll`（方法）

```cpp
SizeType CompensateAll()
```

从栈顶向下依次执行全部补偿动作，直到栈被清空。

- 返回：撤销成功的项数；失败的项只计入 FailedCount，不计入返回值。
- 说明：某一项失败后仍继续补偿其余项，这是本类的核心约定：正向副作用已经落下， 停下来只会扩大不一致的范围。调用方应结合 FailedCount 判断是否需要人工介入。
#### `CompensationStack::CompensateTo`（方法）

```cpp
SizeType CompensateTo(SizeType depth)
```

只补偿栈中较新的部分，保留栈底 项不撤销。

- 参数 `depth`：保留的深度：下标小于它的项留在栈里，深度大于等于当前深度时不做任何事。
- 返回：撤销成功的项数。
- 说明：用于"部分回退"（例如只撤销本次请求新增的步骤，而保留事务开始前就存在的 步骤），失败处理与 CompensateAll 完全一致：继续、计数、不中断。
#### `CompensationStack::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

当前栈深度，即尚未补偿的项数。

- 返回：区间 [0, 已压入项数] 内的计数。
#### `CompensationStack::FailedCount`（方法）

```cpp
SizeType FailedCount() const noexcept
```

累计补偿失败次数，跨多次补偿调用累加。

- 返回：返回 false 或抛异常的补偿动作总数；只由 Clear 归零。
#### `CompensationStack::Descriptions`（方法）

```cpp
Collections::List<String> Descriptions() const
```

按压栈顺序（从底到顶）导出描述文本，供日志或断言使用。

- 返回：与当前栈深度等长的新列表；没有描述时对应位置是空串。
#### `CompensationStack::Clear`（方法）

```cpp
void Clear() noexcept
```

丢弃全部补偿项并把失败计数归零，回到刚构造的状态。

- 说明：不执行任何补偿动作；已登记的撤销机会就此放弃，请确认确实不再需要。
#### `ParticipantVote`（类型）

```cpp
enum class ParticipantVote : UInt8 {
```

类型 `ParticipantVote`：职责与用法见下列公开成员。

#### `Commit`（枚举值）

```cpp
Commit = 0
```

参与者确认已把修改写入持久化日志，随时可以提交。

#### `Abort`（枚举值）

```cpp
Abort = 1
```

参与者无法提交（约束冲突、资源不足等），协调者必须整体回滚。

#### `ReadOnly`（枚举值）

```cpp
ReadOnly = 2
```

参与者确认自己没有产生任何需要提交的修改，可跳过第二阶段。

#### `CoordinatorState`（类型）

```cpp
enum class CoordinatorState : UInt8 {
```

类型 `CoordinatorState`：职责与用法见下列公开成员。

#### `Init`（枚举值）

```cpp
Init = 0
```

尚未开始，或已被 Reset 恢复到可执行状态。

#### `Preparing`（枚举值）

```cpp
Preparing = 1
```

第一阶段进行中：正在收集投票，尚未做出任何决策。

#### `Prepared`（枚举值）

```cpp
Prepared = 2
```

投票已收齐且方向为提交，即将下发 Commit 指令。

#### `Committing`（枚举值）

```cpp
Committing = 3
```

第二阶段进行中：正在向各参与者下发 Commit。

#### `Committed`（枚举值）

```cpp
Committed = 4
```

所有需要提交的参与者都确认成功，事务原子生效。

#### `Aborting`（枚举值）

```cpp
Aborting = 5
```

第二阶段进行中：正在向各参与者下发 Rollback。

#### `Aborted`（枚举值）

```cpp
Aborted = 6
```

回滚指令已下发完毕，事务未生效。

#### `InDoubt`（枚举值）

```cpp
InDoubt = 7
```

提交阶段出现失败：部分参与者已提交、部分没有，结果未知且不可回滚。

#### `Participant`（类型）

```cpp
struct Participant final {
```

一个 2PC 参与者：三个回调分别对应两个阶段的三条指令。

#### `Participant::Name`（字段）

```cpp
String Name
```

参与者名字，用于日志、决策表与错误信息；允许为空（日志显示为占位符）。

#### `Participant::ParticipantVote`（方法）

```cpp
Delegate<ParticipantVote()> Prepare
```

第一阶段回调：返回本参与者的投票，不允许有副作用地提前提交。

#### `Participant::bool`（方法）

```cpp
Delegate<bool()> Commit
```

第二阶段提交回调：返回 true 表示修改已生效；仅在投票为 Commit 时被调用。

#### `Participant::bool`（方法）

```cpp
Delegate<bool()> Rollback
```

第二阶段回滚回调：返回 true 表示撤销干净；投票为 Abort 时对全体调用。

#### `TwoPhaseCommitCoordinator`（类型）

```cpp
class TwoPhaseCommitCoordinator final {
```

协调多个参与者完成两阶段提交，并如实记录每一步决策。

#### `TwoPhaseCommitCoordinator::AddParticipant`（方法）

```cpp
void AddParticipant(const Participant& participant)
```

登记一个参与者，登记顺序决定投票与下发的顺序。

- 参数 `participant`：参与者定义（三个回调按值拷贝进来）。
- 说明：重复登记同名参与者不会被去重：名字只用于诊断，不承担唯一标识的职责。
#### `TwoPhaseCommitCoordinator::Execute`（方法）

```cpp
bool Execute(Collections::List<String>& log, String& error)
```

执行完整的两阶段提交，并把过程逐条写入日志。

- 参数 `log`：调用方提供的日志容器，本方法只在尾部追加，不清空已有内容。
- 参数 `error`：失败原因；成功时被清空。提交阶段失败时其中包含失败的参与者名字。
- 返回：事务整体提交成功时为 true；任何回滚或结果未知的情况都返回 false。
- 说明：状态迁移：Init → Preparing → Prepared → Committing → Committed， 或 Init → Preparing → Aborting → Aborted， 或 Init → Preparing → Prepared → Committing → InDoubt。 已执行过的协调者再次调用会直接失败，必须先 Reset 才能复用。 没有任何参与者时视作空事务直接提交成功，日志会记一条说明。
#### `TwoPhaseCommitCoordinator::State`（方法）

```cpp
CoordinatorState State() const noexcept
```

当前所处的协议阶段。

- 返回：提交成功后为 Committed；回滚后为 Aborted；提交阶段失败后为 InDoubt。
#### `TwoPhaseCommitCoordinator::Decisions`（方法）

```cpp
Collections::List<String> Decisions() const
```

导出本次执行中各参与者的投票，形如 `name=Commit`。

- 返回：与参与者登记顺序一致的字符串列表；未执行过时为空。
- 说明：记录的是第一阶段收到的票，也就是这次事务的"决策依据"，不会因为第二阶段 的执行结果而改写；第二阶段是否成功要看 State 与日志。
#### `TwoPhaseCommitCoordinator::ParticipantCount`（方法）

```cpp
SizeType ParticipantCount() const noexcept
```

已登记的参与者数量。

- 返回：参与者列表的长度。
#### `TwoPhaseCommitCoordinator::Reset`（方法）

```cpp
void Reset() noexcept
```

把协调者恢复到可以再次执行的 Init 状态。

- 说明：只清空状态与决策记录，**保留参与者登记**，便于对同一组参与者重跑； 若确实想换人，请另建一个协调者对象。日志是调用方持有的，不在此清空。
#### `IdempotencyRecord`（类型）

```cpp
struct IdempotencyRecord {
```

一条幂等记录：键、首次结果与有效期。

#### `IdempotencyRecord::Key`（字段）

```cpp
String Key
```

幂等键，由调用方保证业务上唯一（如订单号 + 操作名）。

#### `IdempotencyRecord::Result`（字段）

```cpp
String Result
```

首次执行成功时序列化下来的结果，重放时原样返回。

#### `IdempotencyRecord::CreatedAtMs`（字段）

```cpp
Int64 CreatedAtMs
```

写入该记录的时刻（毫秒时间戳），由调用方传入。

#### `IdempotencyRecord::ExpiresAtMs`（字段）

```cpp
Int64 ExpiresAtMs
```

失效时刻（毫秒时间戳）；0 表示永不过期。

#### `IdempotencyStore`（类型）

```cpp
class IdempotencyStore final {
```

带 TTL 的幂等键表，支持"执行一次"语义。

#### `IdempotencyStore::Remember`（方法）

```cpp
bool Remember(const String& key, const String& result, Int64 nowMs, Int64 ttlMs = 0)
```

写入或覆盖一条幂等记录。

- 参数 `key`：幂等键；为空时拒绝写入。
- 参数 `result`：首次执行成功的结果，重放时原样返回。
- 参数 `nowMs`：当前时刻的毫秒时间戳，作为记录的生效时刻。
- 参数 `ttlMs`：生存期（毫秒）；0 或不大于 0 表示永不过期。
- 返回：写入成功返回 true；键为空返回 false 且不做任何修改。
- 说明：键已存在时按"后写覆盖"处理：结果与有效期都更新，生效时刻取本次 nowMs。 覆盖不会让旧记录先过期，因此可以用于主动刷新缓存结果。
#### `IdempotencyStore::TryGet`（方法）

```cpp
bool TryGet(const String& key, Int64 nowMs, String& result)
```

查询幂等键对应的历史结果。

- 参数 `key`：幂等键；为空时直接判定未命中。
- 参数 `nowMs`：当前时刻的毫秒时间戳，用于判定是否过期。
- 参数 `result`：命中时写入历史结果；未命中时保持不变。
- 返回：命中且未过期返回 true；未命中或已过期返回 false。
- 说明：过期项在本次查询中就地删除，这样表不会随着时间推移无限增长；删除之后 该键再次出现时会被当作首次执行。
#### `IdempotencyStore::ExecuteOnce`（方法）

```cpp
bool ExecuteOnce(const String& key, Int64 nowMs, Int64 ttlMs, Delegate<bool(String&)> execute, String& result, bool& wasCached)
```

执行一次：命中缓存直接回放结果，未命中才调用业务动作并记住结果。

- 参数 `key`：幂等键；为空时直接失败，不调用业务动作。
- 参数 `nowMs`：当前时刻的毫秒时间戳。
- 参数 `ttlMs`：写入记录的生存期；0 表示永不过期。
- 参数 `execute`：业务动作，返回 true 表示执行成功并把结果写进参数。
- 参数 `result`：输出：缓存回放的结果，或本次执行产生的结果。
- 参数 `wasCached`：输出：本次是否走了缓存回放（true 表示业务动作未被调用）。
- 返回：最终拿到可用结果时为 true；业务动作失败或键无效时为 false。
- 说明：业务动作返回 false 或抛异常时**不写记录**，因此同样的键可以立即重试， 不会把一次临时故障变成永久结论。此时 result 保持调用前的内容不变。
#### `IdempotencyStore::Remove`（方法）

```cpp
bool Remove(const String& key)
```

删除一个幂等键，让它下次被当作首次执行。

- 参数 `key`：要删除的键。
- 返回：确实删除了一条记录时为 true；键为空或不存在时为 false。
#### `IdempotencyStore::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前保存的记录条数，含尚未被清理的过期项。

- 返回：记录数量。
#### `IdempotencyStore::HitCount`（方法）

```cpp
UInt64 HitCount() const noexcept
```

累计命中次数，用于观察重复请求的比例。

- 返回：命中总次数；只由 Clear 归零。
#### `IdempotencyStore::PurgeExpired`（方法）

```cpp
SizeType PurgeExpired(Int64 nowMs)
```

批量清除已过期的记录。

- 参数 `nowMs`：当前时刻的毫秒时间戳。
- 返回：本次删除的记录条数。
- 说明：命中计数不受影响；永不过期的记录永远不会被这里删除。
#### `IdempotencyStore::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部记录并把命中计数归零。

- 说明：清空后所有键都会被当作首次执行，请确认确实不再需要幂等保护。
#### `OutboxStatus`（类型）

```cpp
enum class OutboxStatus : UInt8 {
```

类型 `OutboxStatus`：职责与用法见下列公开成员。

#### `Pending`（枚举值）

```cpp
Pending = 0
```

已入队、等待投递；DispatchPending 只会处理这一状态。

#### `Dispatched`（枚举值）

```cpp
Dispatched = 1
```

投递方确认下游已接收；终态，不会被重试。

#### `Failed`（枚举值）

```cpp
Failed = 2
```

投递失败；保留错误与尝试次数，等待 Retry 重新排队或人工处理。

#### `OutboxMessage`（类型）

```cpp
struct OutboxMessage {
```

一条待投递消息，同时承担"投递状态"的持久化形态。

#### `OutboxMessage::Id`（字段）

```cpp
UInt64 Id
```

出站编号，由 Enqueue 单调递增分配，从 1 开始；0 表示未分配。

#### `OutboxMessage::Topic`（字段）

```cpp
String Topic
```

消息主题（下游路由键），允许为空但通常应当有意义。

#### `OutboxMessage::Payload`（字段）

```cpp
String Payload
```

消息体，序列化后的文本；本层不解释其内容。

#### `OutboxMessage::Status`（字段）

```cpp
OutboxStatus Status = OutboxStatus::Pending
```

当前投递状态。

#### `OutboxMessage::CreatedAtMs`（字段）

```cpp
Int64 CreatedAtMs
```

入队时刻的毫秒时间戳，供超时判定与排查乱序。

#### `OutboxMessage::Attempts`（字段）

```cpp
UInt32 Attempts
```

已经失败的投递尝试次数；成功投递不会清零，便于观察重试过程。

#### `OutboxMessage::LastError`（字段）

```cpp
String LastError
```

最后一次失败的原因文本，成功投递后清空。

#### `Outbox`（类型）

```cpp
class Outbox final {
```

事务性发件箱：入队零 IO，投递与重试分离。

#### `Outbox::Enqueue`（方法）

```cpp
UInt64 Enqueue(const String& topic, const String& payload, Int64 nowMs)
```

把一条消息追加到发件箱。

- 参数 `topic`：消息主题，供下游路由；为空时拒绝入队。
- 参数 `payload`：消息体，按值拷贝保存。
- 参数 `nowMs`：入队时刻的毫秒时间戳，写入 CreatedAtMs。
- 返回：新消息的出站编号（从 1 开始递增）；主题为空时返回 0 且不入队。
- 说明：本方法不做任何 IO，也不检查下游是否可达，因此可以安全地放在业务事务 提交的同一临界区里：只要业务提交了，消息就必然已在箱中。
#### `Outbox::DispatchPending`（方法）

```cpp
SizeType DispatchPending(Delegate<bool(const OutboxMessage&, String&)> dispatch, SizeType maxMessages, String& error)
```

把处于 Pending 的消息依次交给投递回调。

- 参数 `dispatch`：投递回调；第一个参数是消息只读副本，第二个参数用于写回失败原因。
- 参数 `maxMessages`：本次最多尝试的消息条数；0 表示不限制（处理全部 Pending）。
- 参数 `error`：回调抛异常时写入的说明；业务性失败走消息自身的 LastError。
- 返回：本次投递成功的条数；失败条数等于尝试数减去返回值。
- 说明：回调返回 true 记为 Dispatched 并清空 LastError；返回 false 记为 Failed、 Attempts 加一并保存原因，交由 Retry 重新排队。投递回调**不应**调用 Enqueue：本方法按快照遍历，新增消息不会进入本轮。
#### `Outbox::Retry`（方法）

```cpp
SizeType Retry(SizeType maxMessages, UInt32 maxAttempts)
```

把还可以重试的失败消息重新排回 Pending。

- 参数 `maxMessages`：本次最多重置的条数；0 表示不限制。
- 参数 `maxAttempts`：允许的总尝试次数上界：Attempts 已经达到它的消息不再重置。
- 返回：实际被重置回 Pending 的条数。
- 说明：保留 LastError 作为上次失败的诊断线索，下一次投递失败会覆盖它； 达到 maxAttempts 的消息停在 Failed，需要人工或死信流程处理。
#### `Outbox::Messages`（方法）

```cpp
Collections::List<OutboxMessage> Messages(OutboxStatus status) const
```

按状态导出消息副本，供监控或重放使用。

- 参数 `status`：要筛选的状态。
- 返回：保持入队顺序的消息副本；没有匹配项时返回空列表。
#### `Outbox::Count`（方法）

```cpp
SizeType Count(OutboxStatus status) const
```

统计某个状态下的消息条数。

- 参数 `status`：要统计的状态。
- 返回：匹配的消息数量。
#### `Outbox::Clear`（方法）

```cpp
void Clear() noexcept
```

丢弃全部消息并把出站编号归零。

- 说明：这是内存实现的"清空表"，只应在测试或明确放弃这些消息时调用；编号重新 从 1 开始，外部若已按编号做过记录，需要自行处理编号复用。
#### `TransactionLog`（类型）

```cpp
class TransactionLog final {
```

按追加顺序保存协议日志行，供回放与断言。

#### `TransactionLog::Append`（方法）

```cpp
void Append(const String& entry)
```

追加一行日志，不做去重也不做换行处理。

- 参数 `entry`：日志内容；允许为空行，允许自带换行。
#### `TransactionLog::Entries`（方法）

```cpp
const Collections::List<String>& Entries() const noexcept
```

只读访问全部日志行，索引顺序即写入顺序。

- 返回：内部容器的常量引用，生命周期与本对象相同；后续 Append 可能使其失效。
#### `TransactionLog::Count`（方法）

```cpp
SizeType Count() const noexcept
```

日志行数。

- 返回：已经追加的行数。
#### `TransactionLog::Join`（方法）

```cpp
String Join(const String& separator = String("\n")) const
```

把全部日志行用分隔符连接成一段文本。

- 参数 `separator`：行间分隔符，默认换行；允许为空串。
- 返回：连接后的新字符串；没有日志时返回空串。
#### `TransactionLog::Clear`（方法）

```cpp
void Clear() noexcept
```

清空日志，回到零行状态。

## ASL/Transactions/Transactions.h

#### `IsolationLevel`（类型）

```cpp
enum class IsolationLevel : UInt8 {
```

类型 `IsolationLevel`：职责与用法见下列公开成员。

#### `ReadUncommitted`（枚举值）

```cpp
ReadUncommitted = 0
```

枚举值 `ReadUncommitted`。

#### `ReadCommitted`（枚举值）

```cpp
ReadCommitted = 1
```

枚举值 `ReadCommitted`。

#### `RepeatableRead`（枚举值）

```cpp
RepeatableRead = 2
```

枚举值 `RepeatableRead`。

#### `Serializable`（枚举值）

```cpp
Serializable = 3
```

枚举值 `Serializable`。

#### `Snapshot`（枚举值）

```cpp
Snapshot = 4
```

枚举值 `Snapshot`。

#### `Chaos`（枚举值）

```cpp
Chaos = 5
```

枚举值 `Chaos`。

#### `TransactionStatus`（类型）

```cpp
enum class TransactionStatus : UInt8 {
```

类型 `TransactionStatus`：职责与用法见下列公开成员。

#### `Active`（枚举值）

```cpp
Active = 0
```

枚举值 `Active`。

#### `Committed`（枚举值）

```cpp
Committed = 1
```

枚举值 `Committed`。

#### `RolledBack`（枚举值）

```cpp
RolledBack = 2
```

枚举值 `RolledBack`。

#### `Aborted`（枚举值）

```cpp
Aborted = 3
```

枚举值 `Aborted`。

#### `InDoubt`（枚举值）

```cpp
InDoubt = 4
```

枚举值 `InDoubt`。

#### `TransactionScopeOption`（类型）

```cpp
enum class TransactionScopeOption : UInt8 {
```

类型 `TransactionScopeOption`：职责与用法见下列公开成员。

#### `Required`（枚举值）

```cpp
Required = 0
```

枚举值 `Required`。

#### `RequiresNew`（枚举值）

```cpp
RequiresNew = 1
```

枚举值 `RequiresNew`。

#### `Suppress`（枚举值）

```cpp
Suppress = 2
```

枚举值 `Suppress`。

#### `EnlistmentOptions`（类型）

```cpp
enum class EnlistmentOptions : UInt8 {
```

类型 `EnlistmentOptions`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `EnlistDuringPrepareRequired`（枚举值）

```cpp
EnlistDuringPrepareRequired = 1
```

枚举值 `EnlistDuringPrepareRequired`。

#### `TransactionException`（类型）

```cpp
class TransactionException : public Runtime::SystemException {
```

类型 `TransactionException`：职责与用法见下列公开成员。

#### `TransactionException::TransactionException`（方法）

```cpp
TransactionException() noexcept : Runtime::SystemException(String("Transaction error"))
```

提供 `TransactionException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionException::TransactionException`（方法）

```cpp
explicit TransactionException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `TransactionException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionAbortedException`（类型）

```cpp
class TransactionAbortedException : public TransactionException {
```

类型 `TransactionAbortedException`：职责与用法见下列公开成员。

#### `TransactionAbortedException::TransactionAbortedException`（方法）

```cpp
TransactionAbortedException() noexcept : TransactionException(String("The transaction has aborted"))
```

提供 `TransactionAbortedException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionAbortedException::TransactionAbortedException`（方法）

```cpp
explicit TransactionAbortedException(String text) noexcept : TransactionException(std::move(text))
```

提供 `TransactionAbortedException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionInDoubtException`（类型）

```cpp
class TransactionInDoubtException : public TransactionException {
```

类型 `TransactionInDoubtException`：职责与用法见下列公开成员。

#### `TransactionInDoubtException::TransactionInDoubtException`（方法）

```cpp
explicit TransactionInDoubtException(String text) noexcept : TransactionException(std::move(text))
```

提供 `TransactionInDoubtException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `~IEnlistmentNotification`（方法）

```cpp
virtual ~IEnlistmentNotification()
```

提供 `~IEnlistmentNotification` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Prepare`（方法）

```cpp
virtual void Prepare(PreparingEnlistment& preparingEnlistment)
```

提供 `Prepare` 相关的功能；具体语义见实现。

- 参数 `preparingEnlistment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Commit`（方法）

```cpp
virtual void Commit()
```

提供 `Commit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rollback`（方法）

```cpp
virtual void Rollback()
```

提供 `Rollback` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InDoubt`（方法）

```cpp
virtual void InDoubt()
```

提供 `InDoubt` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PreparingEnlistment`（类型）

```cpp
class PreparingEnlistment {
```

类型 `PreparingEnlistment`：职责与用法见下列公开成员。

#### `PreparingEnlistment::PreparingEnlistment`（方法）

```cpp
PreparingEnlistment(bool& prepared) noexcept : preparedFlag(prepared)
```

提供 `PreparingEnlistment` 相关的功能；具体语义见实现。

- 参数 `prepared`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PreparingEnlistment::Prepared`（方法）

```cpp
void Prepared() noexcept
```

表示本登记项已准备好；不调用则视为失败

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PreparingEnlistment::ForceRollback`（方法）

```cpp
void ForceRollback() noexcept
```

主动要求回滚

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction`（类型）

```cpp
class Transaction {
```

类型 `Transaction`：职责与用法见下列公开成员。

#### `Transaction::Transaction`（方法）

```cpp
Transaction()
```

提供 `Transaction` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::Transaction`（方法）

```cpp
explicit Transaction(IsolationLevel level) noexcept : isolation(level)
```

提供 `Transaction` 相关的功能；具体语义见实现。

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::~Transaction`（方法）

```cpp
virtual ~Transaction()
```

提供 `~Transaction` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::Transaction`（方法）

```cpp
Transaction(const Transaction&)
```

构造 `Transaction`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Transaction&`。
#### `Transaction::operator`（方法）

```cpp
Transaction& operator=(const Transaction&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Transaction::Current`（方法）

```cpp
static Transaction* Current() noexcept
```

提供 `Current` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::Status`（方法）

```cpp
TransactionStatus Status() const noexcept
```

提供 `Status` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::Level`（方法）

```cpp
IsolationLevel Level() const noexcept
```

提供 `Level` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::IsCompleted`（方法）

```cpp
bool IsCompleted() const noexcept
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Transaction::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::SetName`（方法）

```cpp
void SetName(const String& value)
```

设置 `SetName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::CreationTime`（方法）

```cpp
DateTime CreationTime() const noexcept
```

提供 `CreationTime` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::EnlistVolatile`（方法）

```cpp
void EnlistVolatile(IEnlistmentNotification* notification, EnlistmentOptions options = EnlistmentOptions::None)
```

函数 `EnlistVolatile`：按参数完成对应操作。

- 参数 `notification`：输入参数 `notification`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `Transaction::void`（方法）

```cpp
DelegateList<void()>::Token EnlistRollback(Delegate<void()> action)
```

轻量回滚钩子：提交时不调用，回滚时按登记的**逆序**调用

#### `Transaction::CancelRollback`（方法）

```cpp
bool CancelRollback(DelegateList<void()>::Token token)
```

取消一个尚未结算的回滚钩子。

#### `Transaction::Rollback`（方法）

```cpp
void Rollback()
```

主动回滚（任何一方都可以发起）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Transaction::EnlistmentCount`（方法）

```cpp
SizeType EnlistmentCount() const noexcept
```

提供 `EnlistmentCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ambient`（字段）

```cpp
inline thread_local Transaction* Transaction::ambient = nullptr
```

字段 `ambient`：保存所属类型的状态。

#### `ambientDepth`（字段）

```cpp
inline thread_local SizeType Transaction::ambientDepth
```

字段 `ambientDepth`：保存所属类型的状态。

#### `CommittableTransaction`（类型）

```cpp
class CommittableTransaction final : public Transaction {
```

类型 `CommittableTransaction`：职责与用法见下列公开成员。

#### `CommittableTransaction::CommittableTransaction`（方法）

```cpp
CommittableTransaction()
```

提供 `CommittableTransaction` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CommittableTransaction::CommittableTransaction`（方法）

```cpp
explicit CommittableTransaction(IsolationLevel level) : Transaction(level)
```

提供 `CommittableTransaction` 相关的功能；具体语义见实现。

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CommittableTransaction::Commit`（方法）

```cpp
void Commit()
```

显式提交（Scope 之外使用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CommittableTransaction::RollbackTransaction`（方法）

```cpp
void RollbackTransaction()
```

提供 `RollbackTransaction` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope`（类型）

```cpp
class TransactionScope {
```

类型 `TransactionScope`：职责与用法见下列公开成员。

#### `TransactionScope::TransactionScope`（方法）

```cpp
TransactionScope() : TransactionScope(TransactionScopeOption::Required)
```

提供 `TransactionScope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope::TransactionScope`（方法）

```cpp
explicit TransactionScope(TransactionScopeOption option) : previous(Transaction::ambient) , previousDepth(Transaction::ambientDepth)
```

提供 `TransactionScope` 相关的功能；具体语义见实现。

- 参数 `option`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope::TransactionScope`（方法）

```cpp
TransactionScope(TransactionScopeOption option, IsolationLevel level) : previous(Transaction::ambient) , previousDepth(Transaction::ambientDepth)
```

提供 `TransactionScope` 相关的功能；具体语义见实现。

- 参数 `option`：其类型与用途由方法签名决定。
- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope::TransactionScope`（方法）

```cpp
TransactionScope(const TransactionScope&)
```

构造 `TransactionScope`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TransactionScope&`。
#### `TransactionScope::operator`（方法）

```cpp
TransactionScope& operator=(const TransactionScope&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `TransactionScope::~TransactionScope`（方法）

```cpp
~TransactionScope()
```

提供 `~TransactionScope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope::Complete`（方法）

```cpp
void Complete()
```

标记本层成功；最外层析构时才真正提交

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope::Current`（方法）

```cpp
Transaction* Current() const noexcept
```

当前作用域里的事务（可能是加入的父事务）。 注意：不能直接读 Transaction::ambient —— 内层 RequiresNew 会把它换掉， 那样外层 scope 读到的就是别人的事务了。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope::IsComplete`（方法）

```cpp
bool IsComplete() const noexcept
```

判断 `IsComplete` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TransactionScope::Dispose`（方法）

```cpp
void Dispose()
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope::HasTimedOut`（方法）

```cpp
bool HasTimedOut() const noexcept
```

判断当前对象是否具有 `HasTimedOut` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TransactionScope::SetTimeoutSeconds`（方法）

```cpp
void SetTimeoutSeconds(Int32 seconds) noexcept
```

设置 `SetTimeoutSeconds` 对应的值；校验与副作用见实现。

- 参数 `seconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransactionScope::TimeoutSeconds`（方法）

```cpp
Int32 TimeoutSeconds() const noexcept
```

提供 `TimeoutSeconds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Transactions/WalPerfKernels.h

#### `WalPerfKernels`（类型）

```cpp
class WalPerfKernels final {
```

日志编码与校验哈希内核。

#### `WalPerfKernels::WalPerfKernels`（方法）

```cpp
WalPerfKernels()
```

静态类，禁止实例化。

#### `WalPerfKernels::WalPerfKernelsEncodeHex`（方法）

```cpp
static void WalPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
#### `WalPerfKernels::WalPerfKernelsHash64`（方法）

```cpp
static UInt64 WalPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `WalPerfKernels::WalPerfKernelsCountByte`（方法）

```cpp
static SizeType WalPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。