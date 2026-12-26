# ASL API 参考 · ServiceProcess

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 3 |
| 类型 / 别名 | 12 |
| 方法 / 函数 | 39 |
| 字段 | 12 |
| 枚举值 | 23 |
| 符号总数 | 86 |
| 已文档化 | 86 |

## 头文件

- `ASL/ServiceProcess/ServiceController.h`
- `ASL/ServiceProcess/ServiceMonitor.h`
- `ASL/ServiceProcess/ServicePerfKernels.h`

## ASL/ServiceProcess/ServiceController.h

#### `ServiceControllerStatus`（类型）

```cpp
enum class ServiceControllerStatus : Int32 {
```

服务状态（取值与 SERVICE_STATUS.dwCurrentState 一致）

#### `Stopped`（枚举值）

```cpp
Stopped = 1
```

枚举值 `Stopped`。

#### `StartPending`（枚举值）

```cpp
StartPending = 2
```

枚举值 `StartPending`。

#### `StopPending`（枚举值）

```cpp
StopPending = 3
```

枚举值 `StopPending`。

#### `Running`（枚举值）

```cpp
Running = 4
```

枚举值 `Running`。

#### `ContinuePending`（枚举值）

```cpp
ContinuePending = 5
```

枚举值 `ContinuePending`。

#### `PausePending`（枚举值）

```cpp
PausePending = 6
```

枚举值 `PausePending`。

#### `Paused`（枚举值）

```cpp
Paused = 7
```

枚举值 `Paused`。

#### `ServiceType`（类型）

```cpp
enum class ServiceType : Int32 {
```

服务类型（位标志，与 SERVICE_TYPE 一致）

#### `KernelDriver`（枚举值）

```cpp
KernelDriver = 0x00000001
```

枚举值 `KernelDriver`。

#### `FileSystemDriver`（枚举值）

```cpp
FileSystemDriver = 0x00000002
```

枚举值 `FileSystemDriver`。

#### `Adapter`（枚举值）

```cpp
Adapter = 0x00000004
```

枚举值 `Adapter`。

#### `RecognizerDriver`（枚举值）

```cpp
RecognizerDriver = 0x00000008
```

枚举值 `RecognizerDriver`。

#### `Win32OwnProcess`（枚举值）

```cpp
Win32OwnProcess = 0x00000010
```

枚举值 `Win32OwnProcess`。

#### `Win32ShareProcess`（枚举值）

```cpp
Win32ShareProcess = 0x00000020
```

枚举值 `Win32ShareProcess`。

#### `InteractiveProcess`（枚举值）

```cpp
InteractiveProcess = 0x00000100
```

枚举值 `InteractiveProcess`。

#### `ServiceStartMode`（类型）

```cpp
enum class ServiceStartMode : Int32 {
```

启动类型

#### `Boot`（枚举值）

```cpp
Boot = 0
```

枚举值 `Boot`。

#### `System`（枚举值）

```cpp
System = 1
```

枚举值 `System`。

#### `Automatic`（枚举值）

```cpp
Automatic = 2
```

枚举值 `Automatic`。

#### `Manual`（枚举值）

```cpp
Manual = 3
```

枚举值 `Manual`。

#### `Disabled`（枚举值）

```cpp
Disabled = 4
```

枚举值 `Disabled`。

#### `ServiceController`（类型）

```cpp
class ServiceController {
```

类型 `ServiceController`：职责与用法见下列公开成员。

#### `ServiceController::ServiceController`（方法）

```cpp
ServiceController(const String& name, const String& machine = String()) : serviceName(name) , machineName(machine)
```

提供 `ServiceController` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `machine`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::ServiceName`（方法）

```cpp
const String& ServiceName() const noexcept
```

提供 `ServiceName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::MachineName`（方法）

```cpp
const String& MachineName() const noexcept
```

提供 `MachineName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::DisplayName`（方法）

```cpp
String DisplayName()
```

提供 `DisplayName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::Status`（方法）

```cpp
ServiceControllerStatus Status()
```

提供 `Status` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::Type`（方法）

```cpp
ServiceType Type()
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::StartType`（方法）

```cpp
ServiceStartMode StartType()
```

提供 `StartType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::CanStop`（方法）

```cpp
bool CanStop()
```

该服务是否接受 Stop（对应 CanStop）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::CanPauseAndContinue`（方法）

```cpp
bool CanPauseAndContinue()
```

判断当前对象能否执行 `CanPauseAndContinue` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ServiceController::Refresh`（方法）

```cpp
void Refresh() noexcept
```

丢弃缓存的状态，下次访问重新查询

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ServiceController::Start`（方法）

```cpp
void Start()
```

提供 `Start` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::Stop`（方法）

```cpp
void Stop()
```

提供 `Stop` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::Pause`（方法）

```cpp
void Pause()
```

提供 `Pause` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::Continue`（方法）

```cpp
void Continue()
```

提供 `Continue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController::GetServices`（方法）

```cpp
static Collections::List<ServiceController> GetServices()
```

枚举本机所有 Win32 服务（不含驱动）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ServiceController`（类型）

```cpp
class ServiceController {
```

类型 `ServiceController`：职责与用法见下列公开成员。

#### `ServiceController::ServiceController`（方法）

```cpp
ServiceController(const String& name, const String& machine = String())
```

提供 `ServiceController` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `machine`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/ServiceProcess/ServiceMonitor.h

#### `ToWide`（方法）

```cpp
inline std::wstring ToWide(const String& text)
```

把 UTF-8 文本转换成宽字符串，供所有带 W 后缀的系统 API 使用。

- 参数 `text`：UTF-8 编码的输入文本。
- 返回：宽字符串；输入为空或转换失败时返回空串。
#### `FromWide`（方法）

```cpp
inline String FromWide(const wchar_t* text, int charCount)
```

把指定长度的宽字符串转换成 UTF-8 文本。

- 参数 `text`：宽字符缓冲区。
- 参数 `charCount`：需要转换的字符数，不含结尾零。
- 返回：UTF-8 文本；指针为空或长度非正时返回空串。
#### `FromWide`（方法）

```cpp
inline String FromWide(const wchar_t* text)
```

把零结尾的宽字符串转换成 UTF-8 文本。

- 参数 `text`：零结尾的宽字符缓冲区。
- 返回：UTF-8 文本；指针为空或空串时返回空串。
#### `FormatWin32Error`（方法）

```cpp
inline String FormatWin32Error(const char* operation, DWORD code)
```

把 Win32 错误码连同操作名格式化成人类可读文本。

- 参数 `operation`：失败操作的名称，例如 OpenService。
- 参数 `code`：GetLastError 取得的错误码。
- 返回：形如 OpenService: Access is denied (Win32 error 5) 的文本。
- 说明：消息正文来自 FormatMessageW，按系统习惯去掉尾部空白与句号；系统没有对应 描述时退回固定短语，并始终附上十进制错误码便于定位。与 ASL::OSLibrary::Windows::Describe 的口径一致，但不引入该模块的重量级头。
#### `ServiceSnapshot`（类型）

```cpp
struct ServiceSnapshot {
```

某一时刻服务状态的只读快照，字段直接映射 Win32 的 SERVICE_* 原始值。

#### `ServiceSnapshot::Name`（字段）

```cpp
String Name
```

服务内部名称，枚举与按名查询都会填充。

#### `ServiceSnapshot::DisplayName`（字段）

```cpp
String DisplayName
```

显示名称；枚举来自 ENUM_SERVICE_STATUS_PROCESS，按名查询来自服务配置。

#### `ServiceSnapshot::Status`（字段）

```cpp
Int32 Status
```

SERVICE_STATUS.dwCurrentState 原值，1 到 7 对应 Stopped 到 Paused。

#### `ServiceSnapshot::ProcessId`（字段）

```cpp
UInt32 ProcessId
```

服务进程标识，来自 SERVICE_STATUS_PROCESS.dwProcessId。

#### `ServiceSnapshot::ServiceType`（字段）

```cpp
UInt32 ServiceType
```

服务类型位标志，例如 Win32OwnProcess 为 0x10。

#### `ServiceSnapshot::StartMode`（字段）

```cpp
UInt32 StartMode
```

启动类型原值，来自 QueryServiceConfig 的 dwStartType；枚举接口不填充，保持 0。

#### `ServiceSnapshot::CanStop`（字段）

```cpp
bool CanStop = false
```

是否接受 SERVICE_CONTROL_STOP，来自 dwControlsAccepted。

#### `ServiceSnapshot::CanPauseAndContinue`（字段）

```cpp
bool CanPauseAndContinue = false
```

是否接受 SERVICE_CONTROL_PAUSE 与 SERVICE_CONTROL_CONTINUE。

#### `ServiceSnapshot::CheckPoint`（字段）

```cpp
UInt64 CheckPoint
```

SERVICE_STATUS.dwCheckPoint，挂起状态下表示已完成的启动步骤。

#### `ServiceSnapshot::WaitHintMs`（字段）

```cpp
UInt64 WaitHintMs
```

SERVICE_STATUS.dwWaitHint，服务期望的下一步等待毫秒数。

#### `ServiceSnapshot::ToText`（方法）

```cpp
String ToText() const
```

把快照格式化成单行可读文本，供日志与断言输出。

- 返回：包含全部字段且保证非空的文本。
#### `ServiceEnumerator`（类型）

```cpp
class ServiceEnumerator final {
```

服务枚举与查询器。持有 SCM 句柄，所有操作均为只读。

#### `ServiceEnumerator::ServiceEnumerator`（方法）

```cpp
ServiceEnumerator() noexcept
```

构造一个尚未连接 SCM 的枚举器。

#### `ServiceEnumerator::~ServiceEnumerator`（方法）

```cpp
~ServiceEnumerator()
```

析构时释放 SCM 句柄；重复 Close 是安全的空操作。

#### `ServiceEnumerator::Open`（方法）

```cpp
bool Open(String& error)
```

连接本机 SCM，只申请查询所需的最小权限。

- 参数 `error`：失败时写入 FormatMessageW 生成的文本，成功时清空。
- 返回：连接成功返回 true；失败返回 false 且 error 非空。
- 说明：若当前已连接，先释放旧句柄再重开。access 为 SC_MANAGER_CONNECT 与 SC_MANAGER_ENUMERATE_SERVICE，不含 SC_MANAGER_CREATE_SERVICE，调用方无需管理员权限。
#### `ServiceEnumerator::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断是否已经成功连接 SCM。

- 返回：句柄有效返回 true，否则返回 false。
#### `ServiceEnumerator::ListAll`（方法）

```cpp
Collections::List<ServiceSnapshot> ListAll(String& error) const
```

枚举本机所有 Win32 服务，返回当前状态的只读快照。

- 参数 `error`：失败时写入可读错误文本，成功时清空。
- 返回：快照列表；未连接或枚举失败时返回空列表并使 error 非空。
- 说明：先以空缓冲区探测所需大小，再分配并调用 EnumServicesStatusEx；若服务列表在两次 调用之间增长导致 ERROR_MORE_DATA，会按返回的字节数扩容并从头重试。启动类型不在 枚举结果中，因此快照的 StartMode 保持 0，需要时请用 Query 单独查询。
#### `ServiceEnumerator::Query`（方法）

```cpp
bool Query(const String& name, ServiceSnapshot& out, String& error) const
```

按内部名称精确查询一个服务的只读状态与配置。

- 参数 `name`：服务内部名称，大小写按 Win32 惯例处理。
- 参数 `out`：成功时写入完整快照，失败时写为空快照。
- 参数 `error`：失败时写入可读错误文本，成功时清空。
- 返回：服务存在且状态查询成功返回 true，否则返回 false。
- 说明：OpenService 只请求 SERVICE_QUERY_STATUS 与 SERVICE_QUERY_CONFIG；状态来自 QueryServiceStatusEx，启动类型与显示名来自 QueryServiceConfig。配置查询是可选的， 失败时保留 Status 等状态字段并令 StartMode 为 0，不把整个查询判为失败。
#### `ServiceEnumerator::Dependents`（方法）

```cpp
Collections::List<ServiceSnapshot> Dependents( const String& name, String& error) const
```

列出直接依赖指定服务的所有服务（EnumDependentServices）。

- 参数 `name`：被依赖服务的内部名称。
- 参数 `error`：失败时写入可读错误文本，成功时清空。
- 返回：依赖服务快照列表；无依赖时返回空列表且 error 为空。
- 说明：只请求 SERVICE_ENUMERATE_DEPENDENTS 与 SERVICE_QUERY_STATUS，并同时枚举活动与 非活动依赖。缓冲处理与 ListAll 一致：空缓冲探测、按 ERROR_MORE_DATA 扩容重试。 依赖项的 PROCESS_INFO 不可用，因此 ProcessId 与 StartMode 保持 0。
#### `ServiceEnumerator::Close`（方法）

```cpp
void Close() noexcept
```

释放 SCM 句柄；重复调用或尚未打开时均为空操作。

#### `ServiceStatusWatcher`（类型）

```cpp
class ServiceStatusWatcher final {
```

服务状态轮询器。只读，不会向服务发送任何控制命令。

#### `ServiceStatusWatcher::ServiceStatusWatcher`（方法）

```cpp
explicit ServiceStatusWatcher(const String& serviceName) : serviceName(serviceName)
```

用服务内部名称构造轮询器，此时尚未访问 SCM。

- 参数 `serviceName`：服务内部名称，例如 Dnscache。
#### `ServiceStatusWatcher::WaitForStatus`（方法）

```cpp
bool WaitForStatus(Int32 targetStatus, Int32 timeoutMs, String& error)
```

轮询直到服务进入目标状态或到达超时时间。

- 参数 `targetStatus`：目标 SERVICE_STATUS.dwCurrentState 原值。
- 参数 `timeoutMs`：最长等待毫秒数，非正值表示只查询一次。
- 参数 `error`：查询失败或超时时写入原因，成功时清空。
- 返回：进入目标状态返回 true；超时或查询失败返回 false 且 error 非空。
- 说明：每轮通过 ServiceEnumerator::Query 只读查询一次，状态匹配即刻返回；未匹配时用 Threading::Thread::SleepMilliseconds 等待最多 50 毫秒再查下一轮。超时时间按 GetTickCount64 计算，不受系统时钟调整影响。进入 WaitForStatus 时计数清零。
#### `ServiceStatusWatcher::Sample`（方法）

```cpp
Collections::List<ServiceSnapshot> Sample( Int32 count, Int32 intervalMs, String& error) const
```

按固定间隔采样服务状态，每次查询的结果追加到返回列表。

- 参数 `count`：采样次数，非正值表示不采样。
- 参数 `intervalMs`：相邻两次采样的间隔毫秒数，非正值表示不等待。
- 参数 `error`：任一轮失败时写入原因，成功时清空。
- 返回：按时间顺序排列的只读快照列表。
- 说明：第一次立即采样，之后每轮开始前等待 intervalMs 毫秒；count 非正时返回空列表。 任一轮查询失败即停止并保留已经采集到的样本，便于调用方分析部分结果。
#### `ServiceStatusWatcher::PollCount`（方法）

```cpp
Int32 PollCount() const noexcept
```

取得最近一次 WaitForStatus 的查询次数。

- 返回：大于或等于 0 的次数；尚未调用 WaitForStatus 时为 0。
#### `ServiceFailureAction`（类型）

```cpp
struct ServiceFailureAction {
```

一次服务失败动作，映射 Win32 的 SC_ACTION。

#### `ServiceFailureAction::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

动作类型，与 SC_ACTION_TYPE 的取值一一对应。

#### `ServiceFailureAction::None`（枚举值）

```cpp
None
```

不执行动作。

#### `ServiceFailureAction::Restart`（枚举值）

```cpp
Restart
```

重启服务。

#### `ServiceFailureAction::Reboot`（枚举值）

```cpp
Reboot
```

重启计算机。

#### `ServiceFailureAction::Command`（枚举值）

```cpp
Command
```

运行配置中指定的命令。

#### `ServiceFailureAction::Action`（字段）

```cpp
Kind Action = Kind::None
```

失败后执行的动作。

#### `ServiceFailureAction::DelayMs`（字段）

```cpp
Int32 DelayMs
```

执行该动作前的延迟毫秒数，来自 SC_ACTION.Delay。

#### `ServiceFailureActions`（类型）

```cpp
class ServiceFailureActions final {
```

服务失败动作的只读查询与描述。

#### `ServiceFailureActions::Query`（方法）

```cpp
static bool Query(const String& serviceName, Collections::List<ServiceFailureAction>& out, String& error)
```

查询 SERVICE_CONFIG_FAILURE_ACTIONS 配置，返回其中登记的动作序列。

- 参数 `serviceName`：服务内部名称。
- 参数 `out`：成功时写入动作列表，失败时清空。
- 参数 `error`：失败时写入可读错误文本，成功时清空。
- 返回：查询成功返回 true，否则返回 false 且 error 非空。
- 说明：OpenService 只请求 SERVICE_QUERY_CONFIG。先以空缓冲探测大小，再按 ERROR_INSUFFICIENT_BUFFER 扩容重试。未配置失败动作时返回空列表且仍视为成功。 服务控制管理器返回的顺序即列表顺序。
#### `ServiceFailureActions::Describe`（方法）

```cpp
static String Describe(SERVICE_FAILURE_ACTIONS* actions)
```

把 QueryServiceConfig2 返回的失败动作结构描述成单行文本。

- 参数 `actions`：已填充的失败动作结构，可以为空指针。
- 返回：包含复位周期与各动作的文本；输入为空时返回空串。
- 说明：只读取传入结构，不访问 SCM、不修改内容。若字段在旧 SDK 中不存在， 对应片段会被跳过并在注释处说明，函数仍返回其余可用信息。
## ASL/ServiceProcess/ServicePerfKernels.h

#### `ServicePerfKernels`（类型）

```cpp
class ServicePerfKernels final {
```

服务状态文本与窗口内核。

#### `ServicePerfKernels::ServicePerfKernels`（方法）

```cpp
ServicePerfKernels()
```

静态类，禁止实例化。

#### `ServicePerfKernels::ServicePerfKernelsCountAsciiClasses`（方法）

```cpp
static void ServicePerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
#### `ServicePerfKernels::ServicePerfKernelsSlidingSum`（方法）

```cpp
static void ServicePerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `ServicePerfKernels::ServicePerfKernelsHash64`（方法）

```cpp
static UInt64 ServicePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。