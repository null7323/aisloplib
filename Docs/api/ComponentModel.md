# ASL API 参考 · ComponentModel

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 7 |
| 类型 / 别名 | 41 |
| 方法 / 函数 | 182 |
| 字段 | 16 |
| 枚举值 | 0 |
| 符号总数 | 239 |
| 已文档化 | 239 |

## 头文件

- `ASL/ComponentModel/ChangeTracking.h`
- `ASL/ComponentModel/CommandStack.h`
- `ASL/ComponentModel/ComponentModel.h`
- `ASL/ComponentModel/DataAnnotations.h`
- `ASL/ComponentModel/PropertyPerfKernels.h`
- `ASL/ComponentModel/ServiceProvider.h`
- `ASL/ComponentModel/TypeDescriptor.h`

## ASL/ComponentModel/ChangeTracking.h

#### `PropertyChangeRecord`（类型）

```cpp
struct PropertyChangeRecord {
```

一次属性变更的文本快照，随通知传给每个订阅者。

- 说明：值一律以文本形式携带，便于日志与审计；不保存指向真实属性的指针， 因此通知对象可以在回调返回后继续保存，不会悬垂。
#### `PropertyChangeRecord::PropertyName`（字段）

```cpp
String PropertyName
```

发生变化的属性名；通常是简单名字，也可以是 PropertyPath 形式。

#### `PropertyChangeRecord::HadOldValue`（字段）

```cpp
bool HadOldValue = false
```

调用方是否显式提供了旧值。

- 说明：RaisePropertyChanged 用"旧值参数是否为空串"判定本标志，因此无法区分 "没有旧值"与"旧值本来就是空串"——需要精确表达后者时请自行约定占位文本。
#### `PropertyChangeRecord::OldValue`（字段）

```cpp
String OldValue
```

变更前的值快照；HadOldValue 为 false 时为空串。

#### `PropertyChangeRecord::NewValue`（字段）

```cpp
String NewValue
```

变更后的值快照；调用方未提供时为空串。

#### `ObservableModel`（类型）

```cpp
class ObservableModel {
```

属性变更通知源：派生类在属性写入后调用 RaisePropertyChanged。

- 说明：订阅者按注册顺序同步接收通知，广播前对订阅表做一次快照，因此回调里 增删订阅不会影响本次广播。本类不做内部同步：跨线程共享同一个对象时， 订阅、挂起与触发都需由调用方加锁。
#### `ObservableModel::PropertyChangedHandler`（别名）

```cpp
using PropertyChangedHandler = Delegate<void(ObservableModel&, const PropertyChangeRecord&)>
```

属性变更处理器的签名：第一个参数是通知源，第二个参数是变更快照。

#### `ObservableModel::~ObservableModel`（方法）

```cpp
virtual ~ObservableModel()
```

虚析构：允许通过基类指针销毁派生模型。

#### `ObservableModel::RaisePropertyChanged`（方法）

```cpp
void RaisePropertyChanged(const String& propertyName, const String& oldValue = String(), const String& newValue = String())
```

广播一次属性变更。

- 参数 `propertyName`：变化的属性名，原样放进事件参数，不做校验。
- 参数 `oldValue`：变更前的文本快照；留空表示"未提供旧值"，此时 HadOldValue 为 false。
- 参数 `newValue`：变更后的文本快照；留空表示调用方未提供。
- 说明：通知被挂起时本调用完全不产生副作用（不广播、不计数、不缓存）。 未挂起时先递增 ChangeCount 再广播；即使没有任何订阅者，计数也会增加， 因此 ChangeCount 表示"已接受的通知次数"，而不是"回调执行次数"。 订阅者抛出的异常被吞掉，广播继续；本方法自身不抛异常，不分配除快照外的资源。
#### `ObservableModel::AddPropertyChangedHandler`（方法）

```cpp
void AddPropertyChangedHandler(const PropertyChangedHandler& handler)
```

注册一个属性变更处理器。

- 参数 `handler`：要追加的处理器；空委托会被忽略，不占用订阅槽位。
- 说明：同一可调用体可以重复注册，每次都单独计数、单独调用；本类不提供按处理器 反注册（C++ 的 lambda 没有通用标识），需要退订请在订阅侧自行管理开关。
#### `ObservableModel::ChangeCount`（方法）

```cpp
UInt64 ChangeCount() const noexcept
```

已接受的通知次数（仅在未挂起时递增）。

- 返回：自构造以来成功广播的 RaisePropertyChanged 调用次数。
#### `ObservableModel::SuspendNotifications`（方法）

```cpp
void SuspendNotifications() noexcept
```

挂起通知；可嵌套调用。

- 说明：挂起期间 RaisePropertyChanged 的调用被**丢弃**，不会在 Resume 时补发； 这是"批量修改只关心最终状态"的取舍，需要逐条审计请改在挂起前自行收集。 每次调用都必须与一次 ResumeNotifications 配对。
#### `ObservableModel::ResumeNotifications`（方法）

```cpp
void ResumeNotifications() noexcept
```

恢复通知；与 SuspendNotifications 按次数配对。

- 说明：多余调用（没有对应的挂起）被忽略，不会把深度减成负数。
#### `ObservableModel::NotificationsSuspended`（方法）

```cpp
bool NotificationsSuspended() const noexcept
```

当前是否处于挂起状态。

- 返回：挂起深度大于 0 时为 true。
#### `ChangeTracker`（类型）

```cpp
class ChangeTracker final {
```

脏属性跟踪器：记录属性基线，支持接受与回滚。

- 说明：典型流程：属性首次出现时 Track 记录基线；setter 写入新值后调用 MarkModified 置脏；保存成功调用 AcceptChanges 清脏；放弃修改调用 RejectChanges 取回原值写回。所有值都是文本快照，原值与当前值互不干扰。 回滚契约：RejectChanges 返回的是 Track 记录的**最早原值**，本类不会写回 目标对象；AcceptChanges 只清脏标记，不移动已记录的基线，因此"接受后再次 修改再回滚"仍然回到最初的基线。只有在从未 Track 过、仅 MarkModified 过的 属性上，AcceptChanges 才会把最近记录的值提升为原值（否则回滚无目标）。
#### `ChangeTracker::ChangeTracker`（方法）

```cpp
explicit ChangeTracker(ObservableModel* target = nullptr) : target(target)
```

构造跟踪器并关联目标对象。

- 参数 `target`：被跟踪对象，可为 nullptr；只保存弱引用，不参与生命周期管理。
- 说明：目标指针仅用于把跟踪器与对象关联（诊断/自查），本类的任何方法都不会 通过它读写属性，因此目标提前销毁也不会让跟踪器悬垂。
#### `ChangeTracker::Track`（方法）

```cpp
void Track(const String& propertyName, const String& value)
```

记录属性的原值基线。

- 参数 `propertyName`：属性名，原样作为键；空串也是合法键。
- 参数 `value`：该属性的基线值（文本快照）。
- 说明：同一属性重复 Track 时**只保留最早的旧值**：后续调用只更新"最近已知值"， 不会覆盖基线，也不会清除已置的脏标记。首次记录会把属性计为已跟踪。
#### `ChangeTracker::MarkModified`（方法）

```cpp
void MarkModified(const String& propertyName, const String& newValue = String())
```

把属性标记为已修改，并记录它最近一次的值。

- 参数 `propertyName`：属性名；不存在时自动创建一条"无原值"的记录。
- 参数 `newValue`：修改后的文本快照；原样保存，可为空串。
- 说明：本调用不会创建原值基线：没有 Track 过的属性只能标记为脏，RejectChanges 时不会产生写回项（凭空写回空串会破坏真实数据）。重复调用只更新最近值。
#### `ChangeTracker::IsModified`（方法）

```cpp
bool IsModified(const String& propertyName) const
```

判断单个属性是否处于已修改状态。

- 参数 `propertyName`：属性名；未跟踪的属性返回 false。
- 返回：该属性存在且被 MarkModified 置脏时为 true。
#### `ChangeTracker::HasChanges`（方法）

```cpp
bool HasChanges() const noexcept
```

判断是否存在任何未接受的修改。

- 返回：至少一个属性被置脏时为 true。
#### `ChangeTracker::ModifiedProperties`（方法）

```cpp
Collections::List<String> ModifiedProperties() const
```

列出所有已修改的属性名。

- 返回：按字典序升序排列的新列表；没有修改时为空列表。
- 说明：只返回属性名，不返回值；需要原值请配合 TryGetOriginal 逐个读取。
#### `ChangeTracker::TryGetOriginal`（方法）

```cpp
bool TryGetOriginal(const String& propertyName, String& out) const
```

读取属性最早记录的原值。

- 参数 `propertyName`：属性名。
- 参数 `out`：输出：原值快照；成功时才写入。
- 返回：属性存在且有原值基线时为 true；未跟踪或只有脏标记时为 false。
#### `ChangeTracker::AcceptChanges`（方法）

```cpp
void AcceptChanges()
```

接受当前状态：清空全部脏标记。

- 说明：对已经有原值的属性，基线保持不变——回滚目标始终是 Track 记录的最早值， MarkModified 不移动基线。对只有脏标记、从未 Track 的属性，把它最近一次 MarkModified 的值提升为原值，使后续 RejectChanges 有明确的写回目标。 接受后 HasChanges 为 false，ModifiedProperties 为空。
#### `ChangeTracker::RejectChanges`（方法）

```cpp
Collections::List<Pair<String, String>> RejectChanges()
```

回滚：交出需要写回的原值，并清空脏标记。

- 返回：按属性名升序排列的 (属性名, 原值) 列表；只包含既有脏标记又有原值的属性。 返回空列表表示没有可写回的项。
- 说明：本方法**不修改目标对象**，也不修改已记录的基线：调用方应遍历返回值，用 自己的属性访问器把原值写回。只有脏标记、没有原值的属性会被静默跳过 （没有可写回的目标值），但其脏标记同样被清除。
#### `ChangeTracker::TrackedCount`（方法）

```cpp
SizeType TrackedCount() const noexcept
```

已跟踪的属性总数（含干净属性与无原值的属性）。

- 返回：跟踪表中的记录条数。
#### `ChangeSetEntry`（类型）

```cpp
struct ChangeSetEntry {
```

一条属性变更记录：属性名与新旧值快照。

#### `ChangeSetEntry::PropertyName`（字段）

```cpp
String PropertyName
```

发生变化的属性名。

#### `ChangeSetEntry::OldValue`（字段）

```cpp
String OldValue
```

变更前的值；空串表示未提供。

#### `ChangeSetEntry::NewValue`（字段）

```cpp
String NewValue
```

变更后的值；空串表示未提供。

#### `ChangeSet`（类型）

```cpp
class ChangeSet final {
```

有序的变更集合，可序列化为 JSON 或批量回放为通知。

- 说明：集合按属性的首次出现顺序保存条目；同一属性再次 Add 时原地覆盖新旧值， 不新增条目，也不改变它原来的位置。
#### `ChangeSet::Add`（方法）

```cpp
void Add(const ChangeSetEntry& entry)
```

加入一条变更；同一属性后者覆盖前者。

- 参数 `entry`：要记录的变更条目，按值复制。
- 说明：覆盖只更新 OldValue 与 NewValue，位置保持首次加入时的顺序。
#### `ChangeSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

变更条目数量（按属性去重后）。

- 返回：当前集合中的条目数。
#### `ChangeSet::Entries`（方法）

```cpp
Collections::List<ChangeSetEntry> Entries() const
```

取全部条目的副本。

- 返回：按首次加入顺序排列的新列表；修改返回值不影响集合本身。
#### `ChangeSet::ToJson`（方法）

```cpp
String ToJson() const
```

序列化为紧凑 JSON 数组。

- 返回：形如 `[{"property":"A","old":"1","new":"2"}]` 的文本；空集合为 `[]`。 字符串按 JSON 规则转义：双引号、反斜杠、制表/回车/换行等控制字符都会被替换， 其余小于 0x20 的字符写成 `\u00XX`。
- 说明：固定使用小写十六进制；不做换行与缩进，便于直接嵌入日志行。
#### `ChangeSet::ApplyTo`（方法）

```cpp
void ApplyTo(ObservableModel& target) const
```

把集合中的条目依次回放为属性变更通知。

- 参数 `target`：接收通知的对象；本方法只调用 RaisePropertyChanged，不写属性。
- 说明：每条记录用 OldValue 与 NewValue 原样触发通知，因此目标对象上的订阅者会收到 与原始变化一致的快照；目标处于挂起状态时，这些通知同样按挂起规则被丢弃。 本方法不校验条目与目标属性是否匹配，属性名按字符串透传。
#### `ChangeSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空集合，保留已分配的容量。

#### `PropertyPath`（类型）

```cpp
class PropertyPath final {
```

点分属性路径工具：解析、父路径、叶子名与祖先判定。

- 说明：路径由点分隔的段组成，例如 `A.B.C`。每段必须以 ASCII 字母或下划线 开头，后续只能是字母、数字或下划线；空串、空段、首尾点以及包含其他字符 的路径都视为非法。所有方法都是静态且不抛异常，非法输入以 false 或空串报告。
#### `PropertyPath::TryParse`（方法）

```cpp
static bool TryParse(const String& path, Collections::List<String>& segments)
```

把路径拆成段。

- 参数 `path`：待解析路径，如 `A.B.C`。
- 参数 `segments`：输出：成功时填入各段，失败时被清空。
- 返回：路径非空且每段都合法时为 true。
- 说明：解析成功时 的内容整体替换（不追加）； 失败时它保持为空列表，调用方可以安全地复用同一个列表反复解析。
#### `PropertyPath::Parent`（方法）

```cpp
static String Parent(const String& path)
```

取父路径。

- 参数 `path`：属性路径。
- 返回：去掉最后一段后的路径，如 `A.B.C` 得到 `A.B`； 单段路径（没有父级）或非法路径返回空串。
#### `PropertyPath::Leaf`（方法）

```cpp
static String Leaf(const String& path)
```

取最后一段（叶子名）。

- 参数 `path`：属性路径。
- 返回：最后一段，如 `A.B.C` 得到 `C`；非法路径返回空串。
#### `PropertyPath::IsDescendantOf`（方法）

```cpp
static bool IsDescendantOf(const String& path, const String& ancestor)
```

判断路径是否位于另一路径之下。

- 参数 `path`：待判定的路径。
- 参数 `ancestor`：候选祖先路径；空串表示根，任何合法路径都是它的后代。
- 返回：path 合法、ancestor 为空或合法，且 path 的段数严格多于 ancestor、 前缀逐段相等时为 true；两者相同不算后代关系。
- 说明：按段比较而不是字符串前缀，因此 `A.BC` 不是 `A.B` 的后代。
## ASL/ComponentModel/CommandStack.h

#### `CommandStack`（类型）

```cpp
class CommandStack final {
```

状态 TState 上的撤销/重做历史。

#### `CommandStack::Command`（别名）

```cpp
using Command = std::function<void(TState&)>
```

对状态执行一次修改。

#### `CommandStack::Record`（类型）

```cpp
struct Record {
```

一对正向与逆向命令。

#### `CommandStack::Record::Do`（字段）

```cpp
Command Do
```

正向操作。

#### `CommandStack::Record::Undo`（字段）

```cpp
Command Undo
```

逆向操作。

#### `CommandStack::CommandStack`（方法）

```cpp
CommandStack()
```

构造 `CommandStack`：按参数初始化实例。

#### `CommandStack::CommandStack`（方法）

```cpp
CommandStack(const CommandStack&)
```

构造 `CommandStack`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const CommandStack&`。
#### `CommandStack::operator`（方法）

```cpp
CommandStack& operator=(const CommandStack&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const CommandStack&`。
- 返回：操作结果。
#### `CommandStack::CommandStack`（方法）

```cpp
CommandStack(CommandStack&&)
```

构造 `CommandStack`：按参数初始化实例。

- 参数 `arg1`：输入参数 `CommandStack&&`。
#### `CommandStack::operator`（方法）

```cpp
CommandStack& operator=(CommandStack&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `CommandStack&&`。
- 返回：操作结果。
#### `CommandStack::Execute`（方法）

```cpp
void Execute(TState& state, Command doCommand, Command undoCommand)
```

执行一条命令并记录逆操作。

#### `CommandStack::Undo`（方法）

```cpp
bool Undo(TState& state)
```

撤销一步；无历史时返回 false。

#### `CommandStack::Redo`（方法）

```cpp
bool Redo(TState& state)
```

重做一步；无可重做记录时返回 false。

#### `CommandStack::BeginBatch`（方法）

```cpp
void BeginBatch()
```

开始批量事务；其间 Execute 只进缓冲，不进历史。

#### `CommandStack::EndBatch`（方法）

```cpp
void EndBatch()
```

结束批量事务并合并为一条历史；空事务无副作用。

#### `CommandStack::SetLimit`（方法）

```cpp
void SetLimit(SizeType limit) noexcept
```

设置撤销深度上限；立即裁掉多余的最旧记录。

#### `CommandStack::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部历史与未结束的批量缓冲。

#### `CommandStack::CanUndo`（方法）

```cpp
bool CanUndo() const noexcept
```

是否可撤销。

#### `CommandStack::CanRedo`（方法）

```cpp
bool CanRedo() const noexcept
```

是否可重做。

#### `CommandStack::UndoCount`（方法）

```cpp
SizeType UndoCount() const noexcept
```

撤销历史长度。

#### `CommandStack::RedoCount`（方法）

```cpp
SizeType RedoCount() const noexcept
```

重做历史长度。

#### `CommandStack::IsBatching`（方法）

```cpp
bool IsBatching() const noexcept
```

是否处于批量事务中。

## ASL/ComponentModel/ComponentModel.h

#### `PropertyChangedEventArgs`（类型）

```cpp
class PropertyChangedEventArgs {
```

类型 `PropertyChangedEventArgs`：职责与用法见下列公开成员。

#### `PropertyChangedEventArgs::PropertyChangedEventArgs`（方法）

```cpp
explicit PropertyChangedEventArgs(const String& name) : propertyName(name)
```

提供 `PropertyChangedEventArgs` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyChangedEventArgs::PropertyName`（方法）

```cpp
const String& PropertyName() const noexcept
```

提供 `PropertyName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableObject`（类型）

```cpp
class ObservableObject {
```

可观察对象：派生类在属性变化后调用 RaisePropertyChanged

#### `ObservableObject::PropertyChangedHandler`（别名）

```cpp
using PropertyChangedHandler = Delegate<void(const PropertyChangedEventArgs&)>
```

别名 `PropertyChangedHandler`：等价于声明中的目标类型。

#### `ObservableObject::ObservableObject`（方法）

```cpp
ObservableObject()
```

提供 `ObservableObject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableObject::~ObservableObject`（方法）

```cpp
virtual ~ObservableObject()
```

提供 `~ObservableObject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableObject::PropertyChanged`（方法）

```cpp
void PropertyChanged(PropertyChangedHandler handler)
```

提供 `PropertyChanged` 相关的功能；具体语义见实现。

- 参数 `handler`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableObject::ClearPropertyChangedHandlers`（方法）

```cpp
void ClearPropertyChangedHandlers()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableObject::HandlerCount`（方法）

```cpp
SizeType HandlerCount() const
```

提供 `HandlerCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Progress`（类型）

```cpp
class Progress {
```

类型 `Progress`：职责与用法见下列公开成员。

#### `Progress::Handler`（别名）

```cpp
using Handler = Delegate<void(const T&)>
```

别名 `Handler`：等价于声明中的目标类型。

#### `Progress::Dispatcher`（别名）

```cpp
using Dispatcher = Delegate<void(Delegate<void()>)>
```

别名 `Dispatcher`：等价于声明中的目标类型。

#### `Progress::Progress`（方法）

```cpp
explicit Progress(Handler reportHandler, Dispatcher dispatcherFunction = Dispatcher()) : handler(std::move(reportHandler)) , dispatcher(std::move(dispatcherFunction))
```

提供 `Progress` 相关的功能；具体语义见实现。

- 参数 `reportHandler`：其类型与用途由方法签名决定。
- 参数 `dispatcherFunction`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Progress::Report`（方法）

```cpp
void Report(const T& value)
```

回报进度

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncCompletedEventArgs`（类型）

```cpp
class AsyncCompletedEventArgs {
```

类型 `AsyncCompletedEventArgs`：职责与用法见下列公开成员。

#### `AsyncCompletedEventArgs::AsyncCompletedEventArgs`（方法）

```cpp
AsyncCompletedEventArgs() noexcept : canceled(false)
```

提供 `AsyncCompletedEventArgs` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncCompletedEventArgs::AsyncCompletedEventArgs`（方法）

```cpp
AsyncCompletedEventArgs(bool wasCanceled, String errorMessage) : canceled(wasCanceled) , error(std::move(errorMessage))
```

提供 `AsyncCompletedEventArgs` 相关的功能；具体语义见实现。

- 参数 `wasCanceled`：其类型与用途由方法签名决定。
- 参数 `errorMessage`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncCompletedEventArgs::Cancelled`（方法）

```cpp
bool Cancelled() const noexcept
```

提供 `Cancelled` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `AsyncCompletedEventArgs::Error`（方法）

```cpp
const String& Error() const noexcept
```

输出 `Error` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncCompletedEventArgs::HasError`（方法）

```cpp
bool HasError() const noexcept
```

判断当前对象是否具有 `HasError` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BackgroundWorker`（类型）

```cpp
class BackgroundWorker {
```

类型 `BackgroundWorker`：职责与用法见下列公开成员。

#### `BackgroundWorker::WorkerFunction`（别名）

```cpp
using WorkerFunction = Delegate<void(Progress<Int32>&, const std::atomic<bool>&)>
```

后台工作体：参数是"回报进度"与"是否已请求取消"

#### `BackgroundWorker::BackgroundWorker`（方法）

```cpp
BackgroundWorker() : cancellationPending(false) , running(false) , reportsProgress(true)
```

提供 `BackgroundWorker` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BackgroundWorker::~BackgroundWorker`（方法）

```cpp
~BackgroundWorker()
```

提供 `~BackgroundWorker` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BackgroundWorker::BackgroundWorker`（方法）

```cpp
BackgroundWorker(const BackgroundWorker&)
```

构造 `BackgroundWorker`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BackgroundWorker&`。
#### `BackgroundWorker::operator`（方法）

```cpp
BackgroundWorker& operator=(const BackgroundWorker&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `BackgroundWorker::WorkerReportsProgress`（方法）

```cpp
bool WorkerReportsProgress() const noexcept
```

提供 `WorkerReportsProgress` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BackgroundWorker::SetWorkerReportsProgress`（方法）

```cpp
void SetWorkerReportsProgress(bool value) noexcept
```

设置 `SetWorkerReportsProgress` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BackgroundWorker::IsBusy`（方法）

```cpp
bool IsBusy() const noexcept
```

判断 `IsBusy` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BackgroundWorker::CancellationPending`（方法）

```cpp
bool CancellationPending() const noexcept
```

提供 `CancellationPending` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BackgroundWorker::SetWorker`（方法）

```cpp
void SetWorker(WorkerFunction function)
```

设置 `SetWorker` 对应的值；校验与副作用见实现。

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BackgroundWorker::RunWorkerCompleted`（方法）

```cpp
void RunWorkerCompleted(Delegate<void(const AsyncCompletedEventArgs&)> handler)
```

函数 `RunWorkerCompleted`：按参数完成对应操作。

- 参数 `handler`：输入参数 `handler`。
- 返回：操作结果。
#### `BackgroundWorker::ProgressChanged`（方法）

```cpp
void ProgressChanged(Delegate<void(Int32)> handler)
```

函数 `ProgressChanged`：按参数完成对应操作。

- 参数 `handler`：输入参数 `handler`。
- 返回：操作结果。
#### `BackgroundWorker::RunWorkerAsync`（方法）

```cpp
void RunWorkerAsync()
```

启动；已在运行则抛 InvalidOperationException

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BackgroundWorker::CancelAsync`（方法）

```cpp
void CancelAsync()
```

请求取消（不会强杀线程，工作体需要自己检查标志）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BackgroundWorker::WaitForCompletion`（方法）

```cpp
void WaitForCompletion()
```

等待当前轮次结束

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/ComponentModel/DataAnnotations.h

#### `ValidationResult`（类型）

```cpp
class ValidationResult {
```

类型 `ValidationResult`：职责与用法见下列公开成员。

#### `ValidationResult::ErrorMessage`（字段）

```cpp
String ErrorMessage
```

失败原因文案；为空串表示校验通过。

#### `ValidationResult::MemberNames`（字段）

```cpp
Collections::List<String> MemberNames
```

出错成员的路径列表（通常是属性名）；可为空，表示不区分具体成员。

#### `ValidationResult::ValidationResult`（方法）

```cpp
ValidationResult()
```

构造"通过"的结果（对应 .NET 的 `ValidationResult.Success`）。

- 说明：本类型用"`ErrorMessage` 为空"表示成功，因此默认构造即成功态。
#### `ValidationResult::ValidationResult`（方法）

```cpp
explicit ValidationResult(const String& message) : ErrorMessage(message)
```

用一条错误文案构造失败结果。

- 参数 `message`：失败原因；传空串会得到一个"通过"的结果（不校验非空）。
#### `ValidationResult::ValidationResult`（方法）

```cpp
ValidationResult(const String& message, const String& memberName) : ErrorMessage(message)
```

用错误文案与出错成员名构造失败结果。

- 参数 `message`：失败原因，通常来自 `BuildErrorMessage`。
- 参数 `memberName`：出错成员名，追加到 `MemberNames`；可为空串（仍会占用一个元素）。
#### `ValidationResult::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断结果是否为"通过"。

- 返回：`ErrorMessage` 为空时为 true。
- 说明：只看错误文案，不看 `MemberNames`：手工塞了成员名但文案为空的结果仍算通过。
#### `ValidationContext`（类型）

```cpp
class ValidationContext {
```

类型 `ValidationContext`：职责与用法见下列公开成员。

#### `ValidationContext::DisplayName`（字段）

```cpp
String DisplayName
```

被校验对象的显示名（通常是属性名或字段名）

#### `ValidationContext::MemberName`（字段）

```cpp
String MemberName
```

被校验成员的路径（可为空）

#### `ValidationContext::ObjectInstance`（字段）

```cpp
const void* ObjectInstance
```

被校验对象的指针（可为空；自定义特性可用来做跨字段校验）

#### `ValidationContext::ValidationContext`（方法）

```cpp
ValidationContext() noexcept : ObjectInstance(nullptr)
```

构造不含任何信息的上下文。显示名与成员名均为空，出错文案会退回 "value"。

#### `ValidationContext::ValidationContext`（方法）

```cpp
explicit ValidationContext(const String& displayName) : DisplayName(displayName) , ObjectInstance(nullptr)
```

只指定显示名的上下文（最常见用法：校验单个字段）。

- 参数 `displayName`：用于错误文案的字段名，可为空串（此时文案使用 "value"）。
#### `ValidationContext::ValidationContext`（方法）

```cpp
ValidationContext(const String& displayName, const void* instance) : DisplayName(displayName) , ObjectInstance(instance)
```

同时指定显示名与所属对象，便于自定义特性做跨字段校验。

- 参数 `displayName`：用于错误文案的字段名，可为空串。
- 参数 `instance`：被校验对象的地址，可为 nullptr；本类只保存指针，不参与生命周期管理。
#### `ValidationException`（类型）

```cpp
class ValidationException : public Runtime::Exception {
```

类型 `ValidationException`：职责与用法见下列公开成员。

#### `ValidationException::ValidationException`（方法）

```cpp
explicit ValidationException(const String& message) : Runtime::Exception(message)
```

只用一条消息构造异常，不携带结构化结果。

- 参数 `message`：异常消息，通常取第一条失败文案。
#### `ValidationException::ValidationException`（方法）

```cpp
ValidationException(const String& message, Collections::List<ValidationResult> validationResults) : Runtime::Exception(message) , results(std::move(validationResults))
```

构造异常并接管全部失败结果。

- 参数 `message`：异常消息。
- 参数 `validationResults`：失败结果列表，被移入异常对象（调用方之后不可再用原列表内容）。
#### `ValidationException::Results`（方法）

```cpp
const Collections::List<ValidationResult>& Results() const noexcept
```

取随异常携带的失败结果。

- 返回：结果列表的常量引用，生命周期与异常对象相同；`Results()[0]` 即消息来源（若存在）。
- 说明：返回引用而非副本，避免在异常路径上再分配；如需长期保存请自行复制。
#### `ValidationAttribute`（类型）

```cpp
class ValidationAttribute {
```

类型 `ValidationAttribute`：职责与用法见下列公开成员。

#### `ValidationAttribute::ErrorMessage`（字段）

```cpp
String ErrorMessage
```

自定义错误消息；为空时使用特性自带的默认文案

#### `ValidationAttribute::~ValidationAttribute`（方法）

```cpp
virtual ~ValidationAttribute()
```

虚析构：允许通过基类指针管理派生特性（例如放进 `List<ValidationAttribute*>`）。

#### `ValidationAttribute::IsValid`（方法）

```cpp
virtual bool IsValid(const String& value) const
```

校验字符串值（默认放行，交给子类覆盖）

- 参数 `value`：待校验文本，通常来自配置或表单输入。
- 返回：基类恒为 true；子类在值不满足约束时返回 false。
- 说明：派生类只需覆盖与自己相关的重载，其余形态会退化为"转成文本再校验"。
#### `ValidationAttribute::IsValid`（方法）

```cpp
virtual bool IsValid(Int64 value) const
```

校验 64 位整数；默认转成文本后走字符串规则

- 参数 `value`：待校验整数（如计数、ID 或 JSON 数值）。
- 返回：转成十进制文本后交给 `IsValid(const String&)` 的结果。
- 说明：便于只为文本实现了一次校验的特性也能直接吃数值；对数值敏感的约束应覆盖本重载。
#### `ValidationAttribute::IsValid`（方法）

```cpp
virtual bool IsValid(double value) const
```

校验浮点数；默认转成文本后走字符串规则

- 参数 `value`：待校验浮点数。
- 返回：转成文本后交给 `IsValid(const String&)` 的结果。
- 说明：文本化使用 `StringBuilder` 的默认数字格式，存在精度与小数点差异；区间类校验请覆盖本重载。
#### `ValidationAttribute::TryValidate`（方法）

```cpp
bool TryValidate(const String& value, const ValidationContext& context, ValidationResult& result) const
```

校验并把失败原因写入 result（成功时 result 被清空）

- 参数 `value`：待校验文本。
- 参数 `context`：校验上下文，失败时从中取 `DisplayName` 拼文案、`MemberName` 填成员路径。
- 参数 `result`：输出：成功时被重置为空结果，失败时为"文案 + 成员路径"的新结果。
- 返回：校验通过时为 true。
- 说明：无论成功失败都会覆盖 ，可复用同一个对象连续校验多个值； 不抛异常，适合批量校验场景（聚合全部失败项）。
#### `ValidationAttribute::TryValidate`（方法）

```cpp
bool TryValidate(Int64 value, const ValidationContext& context, ValidationResult& result) const
```

校验整数并写入失败原因（成功时 被清空）。

- 参数 `value`：待校验整数。
- 参数 `context`：校验上下文，用于生成文案与成员路径。
- 参数 `result`：输出：覆盖为本次的结果。
- 返回：校验通过时为 true。
- 说明：与字符串重载语义一致，只是走 `IsValid(Int64)`；避免先把整数手工转成文本。
#### `ValidationAttribute::TryValidate`（方法）

```cpp
bool TryValidate(double value, const ValidationContext& context, ValidationResult& result) const
```

校验浮点数并写入失败原因（成功时 被清空）。

- 参数 `value`：待校验浮点数。
- 参数 `context`：校验上下文，用于生成文案与成员路径。
- 参数 `result`：输出：覆盖为本次的结果。
- 返回：校验通过时为 true。
#### `ValidationAttribute::Validate`（方法）

```cpp
void Validate(const String& value, const ValidationContext& context) const
```

失败时抛 ValidationException（与 .NET 的 Validate 对应）

- 参数 `value`：待校验文本。
- 参数 `context`：校验上下文，用于生成异常消息中的字段名。
- 说明：与 .NET 的差异：异常只带消息，`ValidationException::Results()` 为空； 需要结构化结果请改用 `TryValidate(const String&, const ValidationContext&, ValidationResult&)` 或 `Validator::ValidateValue`。
#### `ValidationAttribute::TypeName`（方法）

```cpp
virtual const char* TypeName() const noexcept
```

特性的类型名（诊断输出用）

- 返回：稳定的 ASCII 类型名；派生类覆盖后返回自身名称，便于日志与错误归因。
- 说明：不使用 RTTI，因此在无 RTTI 的构建下依然可用。
#### `RequiredAttribute`（类型）

```cpp
class RequiredAttribute final : public ValidationAttribute {
```

类型 `RequiredAttribute`：职责与用法见下列公开成员。

#### `RequiredAttribute::AllowEmptyStrings`（字段）

```cpp
bool AllowEmptyStrings
```

为 true 时允许空字符串（但 null 仍然不允许）

- 说明：注意实现细节：空串在检查该标志**之前**就被判为不合格，因此它实际只放宽 "非空但全为空白"的输入；这与 .NET 中"允许空串"的语义不同。
#### `RequiredAttribute::RequiredAttribute`（方法）

```cpp
RequiredAttribute() : AllowEmptyStrings(false)
```

构造必填校验，默认不接受空串，也把全空白视为未填写。

#### `RequiredAttribute::IsValid`（方法）

```cpp
bool IsValid(const String& value) const override
```

校验值是否"已填写"。

- 参数 `value`：待校验文本；空串一律不合格。
- 返回：含至少一个非空白字符时为 true；全空白或空串为 false。
- 说明：空白集合固定为空格、制表符、回车、换行（不含其他 Unicode 空白）； `AllowEmptyStrings` 为 true 时只跳过"全空白"判定。
#### `RequiredAttribute::TypeName`（方法）

```cpp
const char* TypeName() const noexcept override
```

返回特性名 `"RequiredAttribute"`。

- 返回：固定的 ASCII 字面量，不需要释放。
#### `StringLengthAttribute`（类型）

```cpp
class StringLengthAttribute final : public ValidationAttribute {
```

类型 `StringLengthAttribute`：职责与用法见下列公开成员。

#### `StringLengthAttribute::StringLengthAttribute`（方法）

```cpp
explicit StringLengthAttribute(SizeType maximum) : maximumLength(maximum) , minimumLengthValue(0)
```

构造"最长不超过 N"的长度校验，下限为 0。

- 参数 `maximum`：最大长度（含）；为 0 时只接受空串。
- 说明：最大值不做上限检查；若 小于后续设置的最小长度，则任何值都不合格。
#### `StringLengthAttribute::StringLengthAttribute`（方法）

```cpp
StringLengthAttribute(SizeType maximum, SizeType minimum) : maximumLength(maximum) , minimumLengthValue(minimum)
```

构造带上下限的长度校验（对应 .NET 的 StringLength(int, MinimumLength = ...)）。

- 参数 `maximum`：最大长度（含）。
- 参数 `minimum`：最小长度（含）。
- 说明：不校验 ≤ ，顺序颠倒时结果恒为不合格。
#### `StringLengthAttribute::SetMinimumLength`（方法）

```cpp
void SetMinimumLength(SizeType value) noexcept
```

调整最小长度（对应 .NET 的 MinimumLength 可写属性）。

- 参数 `value`：新的最小长度（含），0 表示不设下限。
#### `StringLengthAttribute::MaximumLength`（方法）

```cpp
SizeType MaximumLength() const noexcept
```

读取最大长度。

- 返回：构造时传入的上限（含）。
#### `StringLengthAttribute::MinimumLength`（方法）

```cpp
SizeType MinimumLength() const noexcept
```

读取最小长度。

- 返回：当前下限（含）；未设置过时为 0。
#### `StringLengthAttribute::IsValid`（方法）

```cpp
bool IsValid(const String& value) const override
```

校验长度是否落在 [最小, 最大] 闭区间内。

- 参数 `value`：待校验文本；按字节/码元计数，非 UTF-8 语义。
- 返回：长度在区间内时为 true。
- 说明：计数口径是 `String::Length()`（字符单元），多字节字符按实际存储字节计，与"用户可见字符数"可能不同。
#### `StringLengthAttribute::TypeName`（方法）

```cpp
const char* TypeName() const noexcept override
```

返回特性名 `"StringLengthAttribute"`。

- 返回：固定的 ASCII 字面量。
#### `MinLengthAttribute`（类型）

```cpp
class MinLengthAttribute final : public ValidationAttribute {
```

类型 `MinLengthAttribute`：职责与用法见下列公开成员。

#### `MinLengthAttribute::MinLengthAttribute`（方法）

```cpp
explicit MinLengthAttribute(SizeType minimum) : minimumLength(minimum)
```

构造"至少 N 个字符"的下限校验，不设上限。

- 参数 `minimum`：最小长度（含）；为 0 时任何输入都通过。
#### `MinLengthAttribute::IsValid`（方法）

```cpp
bool IsValid(const String& value) const override
```

校验长度是否不小于下限。

- 参数 `value`：待校验文本；空串只在 `minimumLength` 为 0 时通过。
- 返回：长度 ≥ 下限时为 true。
#### `MinLengthAttribute::TypeName`（方法）

```cpp
const char* TypeName() const noexcept override
```

返回特性名 `"MinLengthAttribute"`。

- 返回：固定的 ASCII 字面量。
#### `MaxLengthAttribute`（类型）

```cpp
class MaxLengthAttribute final : public ValidationAttribute {
```

类型 `MaxLengthAttribute`：职责与用法见下列公开成员。

#### `MaxLengthAttribute::MaxLengthAttribute`（方法）

```cpp
explicit MaxLengthAttribute(SizeType maximum) : maximumLength(maximum)
```

构造"至多 N 个字符"的上限校验，不设下限。

- 参数 `maximum`：最大长度（含）；为 0 时只接受空串。
#### `MaxLengthAttribute::IsValid`（方法）

```cpp
bool IsValid(const String& value) const override
```

校验长度是否不超过上限。

- 参数 `value`：待校验文本。
- 返回：长度 ≤ 上限时为 true。
#### `MaxLengthAttribute::TypeName`（方法）

```cpp
const char* TypeName() const noexcept override
```

返回特性名 `"MaxLengthAttribute"`。

- 返回：固定的 ASCII 字面量。
#### `RangeAttribute`（类型）

```cpp
class RangeAttribute final : public ValidationAttribute {
```

类型 `RangeAttribute`：职责与用法见下列公开成员。

#### `RangeAttribute::RangeAttribute`（方法）

```cpp
RangeAttribute(double minimumValue, double maximumValue) : minimum(minimumValue) , maximum(maximumValue)
```

用浮点上下界构造区间校验（对应 .NET 的 Range(double, double)）。

- 参数 `minimumValue`：下界（含）。
- 参数 `maximumValue`：上界（含）。
- 说明：不校验下界 ≤ 上界；顺序颠倒时任何值都不合格。边界比较采用双精度，过大整数会有精度损失。
#### `RangeAttribute::RangeAttribute`（方法）

```cpp
RangeAttribute(Int32 minimumValue, Int32 maximumValue) : minimum(static_cast<double>(minimumValue)) , maximum(static_cast<double>(maximumValue))
```

用 32 位整数上下界构造区间校验。

- 参数 `minimumValue`：下界（含）。
- 参数 `maximumValue`：上界（含）。
- 说明：内部转为 double 保存，32 位范围内可精确表示，无精度问题。
#### `RangeAttribute::RangeAttribute`（方法）

```cpp
RangeAttribute(Int64 minimumValue, Int64 maximumValue) : minimum(static_cast<double>(minimumValue)) , maximum(static_cast<double>(maximumValue))
```

用 64 位整数上下界构造区间校验。

- 参数 `minimumValue`：下界（含）。
- 参数 `maximumValue`：上界（含）。
- 说明：内部转 double 保存，超过 2^53 的整数无法精确表示，边界附近的极端值可能误判； 需要精确的 64 位区间请自行实现特性。
#### `RangeAttribute::Minimum`（方法）

```cpp
double Minimum() const noexcept
```

读取下界。

- 返回：构造时传入的下界（含），已转换为 double。
#### `RangeAttribute::Maximum`（方法）

```cpp
double Maximum() const noexcept
```

读取上界。

#### `RangeAttribute::IsValid`（方法）

```cpp
bool IsValid(Int64 value) const override
```

校验整数是否在 [下界, 上界] 内。

- 参数 `value`：待校验整数，先按 double 转换再比较。
- 返回：在闭区间内时为 true。
#### `RangeAttribute::IsValid`（方法）

```cpp
bool IsValid(double value) const override
```

校验浮点数是否在 [下界, 上界] 内。

- 参数 `value`：待校验浮点数。
- 返回：在闭区间内时为 true。
- 说明：NaN 与任何边界比较均为 false，因此 NaN 会被判为不合格；±Inf 按数值大小正常比较。
#### `RangeAttribute::IsValid`（方法）

```cpp
bool IsValid(const String& value) const override
```

文本形态：能解析成数字就按数值比较，否则判为不合法

- 参数 `value`：待校验文本，如来自配置文件或查询串。
- 返回：解析成功且落在闭区间内时为 true；空串或含非法字符时为 false。
- 说明：解析器只接受"可选正负号 + 十进制数字 + 至多一个小数点"，不支持空白、 科学计数法、千分位与十六进制；因此 `"1e3"`、`" 5"` 都会被判为不合格。
#### `RangeAttribute::TypeName`（方法）

```cpp
const char* TypeName() const noexcept override
```

返回特性名 `"RangeAttribute"`。

- 返回：固定的 ASCII 字面量。
#### `RegularExpressionAttribute`（类型）

```cpp
class RegularExpressionAttribute final : public ValidationAttribute {
```

类型 `RegularExpressionAttribute`：职责与用法见下列公开成员。

#### `RegularExpressionAttribute::RegularExpressionAttribute`（方法）

```cpp
explicit RegularExpressionAttribute(const String& expression) : pattern(expression) , compiled(expression)
```

用正则模式构造校验特性（对应 .NET 的 RegularExpressionAttribute）。

- 参数 `expression`：正则模式串；在构造时一次性编译，之后不可更改。
- 说明：编译发生在构造期，因此把特性对象做成静态或长期复用的成员能显著省掉重复编译； 模式非法时的行为由 `Text::Regex` 构造函数决定（通常抛异常）。
#### `RegularExpressionAttribute::Pattern`（方法）

```cpp
const String& Pattern() const noexcept
```

取构造时传入的原始模式串。

- 返回：模式串的常量引用，生命周期与本对象相同；便于拼装错误消息或日志。
#### `RegularExpressionAttribute::IsValid`（方法）

```cpp
bool IsValid(const String& value) const override
```

判断文本是否匹配模式。

- 参数 `value`：待校验文本。
- 返回：匹配时为 true；空串**直接返回 true**（视为"未填写"，交给必填校验处理）。
- 说明：语义与 .NET 一致：空值不参与格式校验，因此本特性无法表达"必须非空且匹配"， 该组合需与 `RequiredAttribute` 联合使用。 是否要求整串匹配取决于模式本身（请自行使用 ^ 与 $ 锚定）。
#### `RegularExpressionAttribute::TypeName`（方法）

```cpp
const char* TypeName() const noexcept override
```

返回特性名 `"RegularExpressionAttribute"`。

- 返回：固定的 ASCII 字面量。
#### `CompareAttribute`（类型）

```cpp
class CompareAttribute final : public ValidationAttribute {
```

类型 `CompareAttribute`：职责与用法见下列公开成员。

#### `CompareAttribute::ValidationAttribute::IsValid`（别名）

```cpp
using ValidationAttribute::IsValid
```

别名 `ValidationAttribute::IsValid`：等价于声明中的目标类型。

#### `CompareAttribute::CompareAttribute`（方法）

```cpp
explicit CompareAttribute(const String& otherName) : otherDisplayName(otherName)
```

构造相等性校验，记录被比较字段的名称。

- 参数 `otherName`：另一个字段的名称，只作展示用途，不参与比较。
#### `CompareAttribute::IsValid`（方法）

```cpp
bool IsValid(const String& value, const String& other) const
```

两个值是否一致（由调用方提供另一个值）

- 参数 `value`：当前字段的值。
- 参数 `other`：与之比较的另一个值，需调用方自行取出后传入。
- 返回：两串完全相同（区分大小写、逐字节比较）时为 true。
- 说明：这是**非虚的重载**，基类的单参数 `IsValid` 仍是默认放行 true， 因此 `TryValidate` / `Validate` 对 CompareAttribute 恒成功； 必须显式调用这个双参数版本才能得到真实结果。
#### `CompareAttribute::OtherDisplayName`（方法）

```cpp
const String& OtherDisplayName() const noexcept
```

取被比较字段的显示名。

- 返回：构造时传入的名称引用；可用于生成"两次输入不一致"的提示。
#### `CompareAttribute::TypeName`（方法）

```cpp
const char* TypeName() const noexcept override
```

返回特性名 `"CompareAttribute"`。

- 返回：固定的 ASCII 字面量。
#### `Validator`（类型）

```cpp
class Validator {
```

类型 `Validator`：职责与用法见下列公开成员。

#### `Validator::TryValidateValue`（方法）

```cpp
static bool TryValidateValue( const String& value, const Collections::List<ValidationAttribute*>& attributes, const ValidationContext& context, Collections::List<ValidationResult>& results)
```

依次运行所有特性；任一失败就把结果追加到 results

- 参数 `value`：待校验文本，会被原样传给每个特性。
- 参数 `attributes`：特性指针列表；其中的 nullptr 元素被跳过，空列表视为全部通过。
- 参数 `context`：校验上下文，所有特性共用同一份显示名与成员路径。
- 参数 `results`：输出：追加（不覆盖）所有失败结果；调用方通常传入空列表以收集全部问题。
- 返回：全部特性都通过（或列表为空）时为 true；只要有一条失败即为 false。
- 说明：采用"跑完全部特性"的策略而非短路，便于一次给出所有错误； 复杂度为 O(特性数 × 单次校验开销)，不发生活跃的堆分配（结果除外）。 本类方法均为静态且无共享状态，天然可重入，但传入的 不可与其他线程共享。
#### `Validator::TryValidateValue`（方法）

```cpp
static bool TryValidateValue( Int64 value, const Collections::List<ValidationAttribute*>& attributes, const ValidationContext& context, Collections::List<ValidationResult>& results)
```

依次用所有特性校验整数，并把失败结果追加到 results。

- 参数 `value`：待校验整数。
- 参数 `attributes`：特性指针列表；nullptr 元素被跳过。
- 参数 `context`：校验上下文。
- 参数 `results`：输出：追加所有失败结果，不清空原内容。
- 返回：全部通过时为 true。
- 说明：与字符串重载同策略（不短路、跳过空指针）；适合校验 ID、数量这类数值字段。
#### `Validator::ValidateValue`（方法）

```cpp
static void ValidateValue(const String& value, const Collections::List<ValidationAttribute*>& attributes, const ValidationContext& context)
```

失败时抛 ValidationException

- 参数 `value`：待校验文本。
- 参数 `attributes`：特性指针列表；nullptr 元素被跳过。
- 参数 `context`：校验上下文。
- 说明：异常消息取第一条失败文案，全部失败结果通过 `ValidationException::Results()` 一并带出； 若列表为空却判定失败（如特性返回 false 但未生成结果），消息退化为 "Validation failed"。 另有整数版本可按需补充；当前只提供文本入口。
## ASL/ComponentModel/PropertyPerfKernels.h

#### `PropertyPerfKernels`（类型）

```cpp
class PropertyPerfKernels final {
```

属性名解析与数值缩放内核。

#### `PropertyPerfKernels::PropertyPerfKernels`（方法）

```cpp
PropertyPerfKernels()
```

静态类，禁止实例化。

#### `PropertyPerfKernels::PropertyPerfKernelsParseUInt32`（方法）

```cpp
static bool PropertyPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `PropertyPerfKernels::PropertyPerfKernelsHash64`（方法）

```cpp
static UInt64 PropertyPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `PropertyPerfKernels::PropertyPerfKernelsPrefixSum`（方法）

```cpp
static void PropertyPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
## ASL/ComponentModel/ServiceProvider.h

#### `ServiceProvider`（类型）

```cpp
class ServiceProvider final {
```

轻量异构服务容器。

#### `ServiceProvider::TypeId`（别名）

```cpp
using TypeId = UInt64
```

服务类型标识。

#### `ServiceProvider::Factory`（别名）

```cpp
using Factory = std::function<void*(ServiceProvider&)>
```

工厂签名：接收当前容器以便解析依赖，返回新建对象裸指针。

#### `ServiceProvider::Deleter`（别名）

```cpp
using Deleter = void (*)(void*)
```

对象释放器（与具体类型配对）。

#### `ServiceProvider::ServiceProvider`（方法）

```cpp
ServiceProvider()
```

构造 `ServiceProvider`：按参数初始化实例。

#### `ServiceProvider::ServiceProvider`（方法）

```cpp
explicit ServiceProvider(ServiceProvider* parent) noexcept : parent_(parent)
```

构造子容器；解析失败时回落到 parent。

#### `ServiceProvider::ServiceProvider`（方法）

```cpp
ServiceProvider(const ServiceProvider&)
```

构造 `ServiceProvider`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ServiceProvider&`。
#### `ServiceProvider::operator`（方法）

```cpp
ServiceProvider& operator=(const ServiceProvider&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ServiceProvider&`。
- 返回：操作结果。
#### `ServiceProvider::ServiceProvider`（方法）

```cpp
ServiceProvider(ServiceProvider&&)
```

构造 `ServiceProvider`：按参数初始化实例。

- 参数 `arg1`：输入参数 `ServiceProvider&&`。
#### `ServiceProvider::operator`（方法）

```cpp
ServiceProvider& operator=(ServiceProvider&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `ServiceProvider&&`。
- 返回：操作结果。
#### `ServiceProvider::TypeOf`（方法）

```cpp
static TypeId TypeOf() noexcept
```

获取类型 T 的稳定标识（无 RTTI）。

#### `ServiceProvider::~ServiceProvider`（方法）

```cpp
~ServiceProvider()
```

析构时释放所有由容器分配的对象。

#### `ServiceProvider::RegisterSingleton`（方法）

```cpp
bool RegisterSingleton(StringView name, Args&&... args)
```

注册单例；参数在首次解析时用于构造 T。

#### `ServiceProvider::RegisterFactory`（方法）

```cpp
bool RegisterFactory(StringView name, TFactory&& factory, bool singleton = true)
```

注册工厂；工厂返回的对象由容器接管。

- 参数 `singleton`：true 为单例（只构造一次），false 为瞬态。
#### `ServiceProvider::RegisterInstance`（方法）

```cpp
bool RegisterInstance(StringView name, T* instance)
```

注册外部实例（借用语义，容器不释放）。

#### `ServiceProvider::Resolve`（方法）

```cpp
T* Resolve(StringView name)
```

解析服务；失败返回 nullptr（含循环依赖）。

#### `ServiceProvider::TryResolve`（方法）

```cpp
bool TryResolve(StringView name, T*& out)
```

安全解析：成功写入 out 并返回 true。

#### `ServiceProvider::Contains`（方法）

```cpp
bool Contains(StringView name) const
```

是否已注册（含父容器）。

#### `ServiceProvider::Count`（方法）

```cpp
SizeType Count() const noexcept
```

本容器的注册数（不含父容器）。

#### `ServiceProvider::Parent`（方法）

```cpp
ServiceProvider* Parent() const noexcept
```

父容器指针（可为空）。

#### `ServiceProvider::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有注册并释放容器分配的对象。

## ASL/ComponentModel/TypeDescriptor.h

#### `PropertyDescriptor`（类型）

```cpp
class PropertyDescriptor {
```

类型 `PropertyDescriptor`：职责与用法见下列公开成员。

#### `PropertyDescriptor::PropertyDescriptor`（方法）

```cpp
PropertyDescriptor()
```

提供 `PropertyDescriptor` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptor::PropertyDescriptor`（方法）

```cpp
explicit PropertyDescriptor(const Reflection::FieldInfo& fieldInfo) noexcept : field(&fieldInfo)
```

提供 `PropertyDescriptor` 相关的功能；具体语义见实现。

- 参数 `fieldInfo`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptor::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PropertyDescriptor::Name`（方法）

```cpp
const char* Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptor::DisplayName`（方法）

```cpp
const char* DisplayName() const noexcept
```

对应 PropertyDescriptor.DisplayName（这里与 Name 相同）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptor::PropertyTypeName`（方法）

```cpp
std::string_view PropertyTypeName() const noexcept
```

提供 `PropertyTypeName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptor::Kind`（方法）

```cpp
Reflection::FieldKind Kind() const noexcept
```

提供 `Kind` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptor::IsReadOnly`（方法）

```cpp
bool IsReadOnly() const noexcept
```

判断 `IsReadOnly` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PropertyDescriptor::GetValue`（方法）

```cpp
String GetValue(const void* instance) const
```

以文本形式读取字段值

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PropertyDescriptor::SetValue`（方法）

```cpp
bool SetValue(void* instance, const String& text) const
```

以文本形式写回字段值；失败返回 false

- 参数 `instance`：其类型与用途由方法签名决定。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PropertyDescriptor::SizeInBytes`（方法）

```cpp
SizeType SizeInBytes() const noexcept
```

返回 `SizeInBytes` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `PropertyDescriptorCollection`（类型）

```cpp
class PropertyDescriptorCollection {
```

类型 `PropertyDescriptorCollection`：职责与用法见下列公开成员。

#### `PropertyDescriptorCollection::PropertyDescriptorCollection`（方法）

```cpp
PropertyDescriptorCollection()
```

提供 `PropertyDescriptorCollection` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptorCollection::Add`（方法）

```cpp
void Add(const PropertyDescriptor& descriptor)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `descriptor`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptorCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `PropertyDescriptorCollection::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PropertyDescriptorCollection::operator`（方法）

```cpp
PropertyDescriptor& operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `PropertyDescriptorCollection::operator`（方法）

```cpp
const PropertyDescriptor& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `PropertyDescriptorCollection::Find`（方法）

```cpp
PropertyDescriptor* Find(const String& name)
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `PropertyDescriptorCollection::Find`（方法）

```cpp
const PropertyDescriptor* Find(const String& name) const
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `PropertyDescriptorCollection::IndexOf`（方法）

```cpp
SizeType IndexOf(const String& name) const
```

提供 `IndexOf` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptorCollection::Begin`（方法）

```cpp
Collections::List<PropertyDescriptor>::Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PropertyDescriptorCollection::End`（方法）

```cpp
Collections::List<PropertyDescriptor>::Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeConverter`（类型）

```cpp
class TypeConverter {
```

类型 `TypeConverter`：职责与用法见下列公开成员。

#### `TypeConverter::TypeConverter`（方法）

```cpp
TypeConverter()
```

提供 `TypeConverter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeConverter::~TypeConverter`（方法）

```cpp
virtual ~TypeConverter()
```

提供 `~TypeConverter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeConverter::CanConvertFromText`（方法）

```cpp
virtual bool CanConvertFromText() const noexcept
```

判断当前对象能否执行 `CanConvertFromText` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TypeConverter::CanConvertToText`（方法）

```cpp
virtual bool CanConvertToText() const noexcept
```

判断当前对象能否执行 `CanConvertToText` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TypeConverter::ConvertToText`（方法）

```cpp
virtual String ConvertToText(const void* instance) const
```

提供 `ConvertToText` 相关的功能；具体语义见实现。

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeConverter::ConvertFromText`（方法）

```cpp
virtual bool ConvertFromText(const String& text, void* instance) const
```

提供 `ConvertFromText` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeDescriptor`（类型）

```cpp
class TypeDescriptor {
```

类型 `TypeDescriptor`：职责与用法见下列公开成员。

#### `TypeDescriptor::GetProperties`（方法）

```cpp
static PropertyDescriptorCollection GetProperties()
```

按类型取属性集合（依赖已登记的反射信息）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeDescriptor::GetProperties`（方法）

```cpp
static PropertyDescriptorCollection GetProperties( const Reflection::TypeInfo& typeInfo)
```

函数 `GetProperties`：按参数完成对应操作。

- 参数 `typeInfo`：输入参数 `typeInfo`。
- 返回：操作结果。
#### `TypeDescriptor::GetClassName`（方法）

```cpp
static String GetClassName()
```

获取 `GetClassName` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TypeDescriptor::GetProperty`（方法）

```cpp
static PropertyDescriptor GetProperty(const String& name)
```

对应 TypeDescriptor.GetProperties(instance)[name]

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TypeDescriptor::Describe`（方法）

```cpp
static String Describe(const T& instance)
```

把已登记类型的实例转成 "Type { A=1, B=2 }"

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TypeDescriptor::GetPropertyNames`（方法）

```cpp
static Collections::List<String> GetPropertyNames()
```

列出属性名（对应 TypeDescriptor.GetProperties 的 Keys）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。