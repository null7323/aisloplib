# ASL API 参考 · Threading

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 25 |
| 类型 / 别名 | 122 |
| 方法 / 函数 | 721 |
| 字段 | 68 |
| 枚举值 | 5 |
| 符号总数 | 916 |
| 已文档化 | 916 |

## 头文件

- `ASL/Threading/AsyncEnumerable.h`
- `ASL/Threading/Barrier.h`
- `ASL/Threading/CancellationToken.h`
- `ASL/Threading/ChannelMpmc.h`
- `ASL/Threading/ConcurrentQueue.h`
- `ASL/Threading/Context.h`
- `ASL/Threading/CountdownEvent.h`
- `ASL/Threading/Deadline.h`
- `ASL/Threading/Interlocked.h`
- `ASL/Threading/Parallel.h`
- `ASL/Threading/RateLimitedQueue.h`
- `ASL/Threading/RateLimiting.h`
- `ASL/Threading/ResiliencePatterns.h`
- `ASL/Threading/Slim.h`
- `ASL/Threading/SpinLock.h`
- `ASL/Threading/SyncBitsPerfKernels.h`
- `ASL/Threading/Synchronization.h`
- `ASL/Threading/Task.h`
- `ASL/Threading/TaskExtensions.h`
- `ASL/Threading/Thread.h`
- `ASL/Threading/ThreadPool.h`
- `ASL/Threading/ThreadPrimitives.h`
- `ASL/Threading/Threading.h`
- `ASL/Threading/WorkStealingPool.h`
- `ASL/Threading/Tasks/Dataflow/Dataflow.h`

## ASL/Threading/AsyncEnumerable.h

#### `ReadyTask`（方法）

```cpp
inline Task<T> ReadyTask(T value)
```

造一个"已经完成"的 Task<T>（协程同步就绪时用）

- 参数 `value`：任务结果，按值接收后移动进任务；可为 T 的默认值。
- 返回：已完成且未失败的 Task，IsCompleted 为 true，co_await 时不挂起。
#### `FailedTask`（方法）

```cpp
inline Task<T> FailedTask(TaskError error)
```

造一个"已经失败"的 Task<T>

- 参数 `error`：失败记录，failed 应为 true，message 为诊断文本；按值保存。
- 返回：已完成且 IsFaulted 为 true 的任务，co_await 时抛 InvalidOperationException。
#### `CaptureError`（方法）

```cpp
inline TaskError CaptureError() noexcept
```

记录当前异常的文字（不依赖 RTTI）

- 返回：failed 置 true 的 TaskError；无法识别的异常记为 "unknown asynchronous failure"。
#### `ThrowTaskError`（方法）

```cpp
inline void ThrowTaskError(const TaskError& error)
```

TaskError → 可抛的异常

#### `TaskAwaiter`（类型）

```cpp
struct TaskAwaiter {
```

类型 `TaskAwaiter`：职责与用法见下列公开成员。

#### `TaskAwaiter::task`（字段）

```cpp
Task<T> task
```

被 co_await 的任务；handedOff 与完成回调无竞态地交接恢复权，保证只恢复一次。

#### `TaskAwaiter::await_ready`（方法）

```cpp
bool await_ready() const noexcept
```

判断任务是否已完成，决定 co_await 能否跳过挂起。

- 返回：任务已完成（含失败）时为 true，直接走 await_resume；否则为 false。
#### `TaskAwaiter::await_suspend`（方法）

```cpp
std::coroutine_handle<> await_suspend(std::coroutine_handle<> continuation)
```

交接协议：原子量 exchange 的结果决定"谁来恢复协程" * 回调先拿到 false（任务当场完成）→ 回调不恢复，由这里返回 continuation 做对称转移； * 这里先拿到 false（任务还没完成）→ 返回 noop 真正挂起， 之后回调拿到 true 再恢复。 两条路径恰好一方拿到 false，不会漏恢复也不会重复恢复。

- 参数 `continuation`：当前协程的恢复句柄；任务完成后由它恢复执行。
- 返回：交接期间任务已完成则返回 continuation 做对称转移；否则登记回调并返回 noop_coroutine 真正挂起。
#### `TaskAwaiter::await_resume`（方法）

```cpp
T await_resume()
```

取出 co_await 的结果，任务失败时转抛异常。

- 返回：任务携带的结果值；任务失败则抛 InvalidOperationException，不返回结果。
#### `TaskAwaiter`（类型）

```cpp
struct TaskAwaiter<void> {
```

类型 `TaskAwaiter`：职责与用法见下列公开成员。

#### `TaskAwaiter::task`（字段）

```cpp
Task<void> task
```

被 co_await 的无结果任务；handedOff 保证完成回调与挂起路径只有一方恢复协程。

#### `TaskAwaiter::await_ready`（方法）

```cpp
bool await_ready() const noexcept
```

判断无结果任务是否已完成，决定 co_await 能否跳过挂起。

- 返回：任务已完成（含失败）时为 true；否则为 false。
#### `TaskAwaiter::await_suspend`（方法）

```cpp
std::coroutine_handle<> await_suspend(std::coroutine_handle<> continuation)
```

无竞态地交接恢复权：任务先完成则登记回调由回调恢复，否则对称转移继续当前协程。

- 参数 `continuation`：当前协程的恢复句柄；任务完成后由它恢复执行。
- 返回：交接期间任务已完成则返回 continuation；否则登记回调并返回 noop_coroutine 真正挂起。
#### `TaskAwaiter::await_resume`（方法）

```cpp
void await_resume()
```

结束对无结果任务的 co_await，任务失败时抛 InvalidOperationException。

#### `co_await`（方法）

```cpp
inline TaskAwaiter<T> operator co_await(Task<T> task) noexcept
```

让 Task<T> 可被 co_await：按值接管任务并构造无竞态 awaiter。

- 参数 `task`：要等待的任务，按值传入后移动进 awaiter；可为空任务。
- 返回：持有该任务的 TaskAwaiter，由编译器驱动挂起与恢复。
#### `AsyncTaskPromise`（类型）

```cpp
struct AsyncTaskPromise {
```

类型 `AsyncTaskPromise`：职责与用法见下列公开成员。

#### `AsyncTaskPromise::value`（字段）

```cpp
Optional<T> value
```

协程 co_return 的结果，只在正常完成时持有值。

#### `AsyncTaskPromise::error`（字段）

```cpp
TaskError error
```

unhandled_exception 捕获的失败记录，failed 为 true 表示异常终止。

#### `AsyncTaskPromise::mutex`（字段）

```cpp
std::mutex mutex
```

保护 completed / continuation 等状态的互斥量，保证等待方与 final_suspend 安全交接。

#### `AsyncTaskPromise::condition`（字段）

```cpp
std::condition_variable condition
```

与 mutex 配合，供 GetResult / Wait 阻塞等待完成通知。

#### `AsyncTaskPromise::continuation`（字段）

```cpp
std::coroutine_handle<> continuation
```

首个等待者的恢复句柄；本实现只支持单一等待者。

#### `AsyncTaskPromise::completed`（字段）

```cpp
bool completed = false
```

协程是否已跑到 final_suspend，在 mutex 保护下写入。

#### `AsyncTaskPromise::started`（字段）

```cpp
bool started = false
```

惰性启动标记，确保 Start 与首次 co_await 只恢复一次协程。

#### `AsyncTaskPromise::get_return_object`（方法）

```cpp
AsyncTask<T> get_return_object() noexcept
```

由 promise 反推协程句柄，构造返回给调用方的 AsyncTask。

- 返回：持有本协程句柄的任务；此时协程停在 initial_suspend，函数体尚未执行。
#### `AsyncTaskPromise::initial_suspend`（方法）

```cpp
std::suspend_always initial_suspend() noexcept
```

惰性启动：创建后先挂起，直到 Start 或首次 co_await 才执行函数体。

- 返回：suspend_always，强制在入口处挂起。
#### `AsyncTaskPromise::FinalAwaiter`（类型）

```cpp
struct FinalAwaiter {
```

类型 `FinalAwaiter`：职责与用法见下列公开成员。

#### `AsyncTaskPromise::FinalAwaiter::promise`（字段）

```cpp
AsyncTaskPromise* promise
```

所属 promise，完成时在其互斥量保护下写入状态并通知等待方。

#### `AsyncTaskPromise::FinalAwaiter::await_ready`（方法）

```cpp
bool await_ready() const noexcept
```

协程结束时总走 await_suspend 完成收尾，故不在此跳过。

- 返回：恒为 false。
#### `AsyncTaskPromise::FinalAwaiter::await_suspend`（方法）

```cpp
std::coroutine_handle<> await_suspend(std::coroutine_handle<>) const noexcept
```

函数 `await_suspend`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `std::coroutine_handle<>`。
- 返回：操作结果。
#### `AsyncTaskPromise::FinalAwaiter::await_resume`（方法）

```cpp
void await_resume() const noexcept
```

通知完成后无需额外动作。

#### `AsyncTaskPromise::final_suspend`（方法）

```cpp
FinalAwaiter final_suspend() noexcept
```

协程退出时挂起并触发 FinalAwaiter，完成状态写入与等待方通知。

- 返回：持有本 promise 的 FinalAwaiter。
#### `AsyncTaskPromise::return_value`（方法）

```cpp
void return_value(T result)
```

接收 co_return 的结果，移动保存到 value 供 GetResult / await_resume 读取。

- 参数 `result`：协程返回的值，按值接收后移动；可为 T 的空对象。
#### `AsyncTaskPromise::unhandled_exception`（方法）

```cpp
void unhandled_exception() noexcept
```

捕获协程体逃逸的异常并转为 TaskError，由 await_resume / GetResult 重抛。

#### `AsyncTaskPromise`（类型）

```cpp
struct AsyncTaskPromise<void> {
```

类型 `AsyncTaskPromise`：职责与用法见下列公开成员。

#### `AsyncTaskPromise::error`（字段）

```cpp
TaskError error
```

unhandled_exception 捕获的失败记录，failed 为 true 表示异常终止。

#### `AsyncTaskPromise::mutex`（字段）

```cpp
std::mutex mutex
```

保护 completed / continuation 等状态的互斥量，保证等待方与 final_suspend 安全交接。

#### `AsyncTaskPromise::condition`（字段）

```cpp
std::condition_variable condition
```

与 mutex 配合，供 GetResult / Wait 阻塞等待完成通知。

#### `AsyncTaskPromise::continuation`（字段）

```cpp
std::coroutine_handle<> continuation
```

首个等待者的恢复句柄；本实现只支持单一等待者。

#### `AsyncTaskPromise::completed`（字段）

```cpp
bool completed = false
```

协程是否已跑到 final_suspend，在 mutex 保护下写入。

#### `AsyncTaskPromise::started`（字段）

```cpp
bool started = false
```

惰性启动标记，确保 Start 与首次 co_await 只恢复一次协程。

#### `AsyncTaskPromise::get_return_object`（方法）

```cpp
AsyncTask<void> get_return_object() noexcept
```

由 promise 反推协程句柄，构造返回给调用方的无结果 AsyncTask。

- 返回：持有本协程句柄的任务；此时协程停在 initial_suspend，函数体尚未执行。
#### `AsyncTaskPromise::initial_suspend`（方法）

```cpp
std::suspend_always initial_suspend() noexcept
```

惰性启动：创建后先挂起，直到 Start 或首次 co_await 才执行函数体。

- 返回：suspend_always，强制在入口处挂起。
#### `AsyncTaskPromise::FinalAwaiter`（类型）

```cpp
struct FinalAwaiter {
```

类型 `FinalAwaiter`：职责与用法见下列公开成员。

#### `AsyncTaskPromise::FinalAwaiter::promise`（字段）

```cpp
AsyncTaskPromise* promise
```

所属 promise，完成时在其互斥量保护下写入状态并通知等待方。

#### `AsyncTaskPromise::FinalAwaiter::await_ready`（方法）

```cpp
bool await_ready() const noexcept
```

协程结束时总走 await_suspend 完成收尾，故不在此跳过。

- 返回：恒为 false。
#### `AsyncTaskPromise::FinalAwaiter::await_suspend`（方法）

```cpp
std::coroutine_handle<> await_suspend(std::coroutine_handle<>) const noexcept
```

函数 `await_suspend`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `std::coroutine_handle<>`。
- 返回：操作结果。
#### `AsyncTaskPromise::FinalAwaiter::await_resume`（方法）

```cpp
void await_resume() const noexcept
```

通知完成后无需额外动作。

#### `AsyncTaskPromise::final_suspend`（方法）

```cpp
FinalAwaiter final_suspend() noexcept
```

协程退出时挂起并触发 FinalAwaiter，完成状态写入与等待方通知。

- 返回：持有本 promise 的 FinalAwaiter。
#### `AsyncTaskPromise::return_void`（方法）

```cpp
void return_void() noexcept
```

协程 co_return 时不保存结果，完成状态仍由 final_suspend 发布。

#### `AsyncTaskPromise::unhandled_exception`（方法）

```cpp
void unhandled_exception() noexcept
```

捕获协程体逃逸的异常并转为 TaskError，由 await_resume / GetResult 重抛。

#### `AsyncTask`（类型）

```cpp
class AsyncTask {
```

类型 `AsyncTask`：职责与用法见下列公开成员。

#### `AsyncTask::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `AsyncTask::PromiseType`（别名）

```cpp
using PromiseType = AsyncTaskPromise<T>
```

别名 `PromiseType`：等价于声明中的目标类型。

#### `AsyncTask::promise_type`（别名）

```cpp
using promise_type = PromiseType
```

别名 `promise_type`：等价于声明中的目标类型。

#### `AsyncTask::HandleType`（别名）

```cpp
using HandleType = std::coroutine_handle<PromiseType>
```

别名 `HandleType`：等价于声明中的目标类型。

#### `AsyncTask::AsyncTask`（方法）

```cpp
explicit AsyncTask(HandleType coroutine) noexcept : handle(coroutine)
```

由协程句柄构造任务，接管该协程帧。

- 参数 `coroutine`：promise 已初始化的协程句柄，通常来自 get_return_object。
#### `AsyncTask::AsyncTask`（方法）

```cpp
AsyncTask() noexcept
```

构造空任务：handle 为 nullptr，IsValid 为 false，GetResult 返回默认值。

#### `AsyncTask::AsyncTask`（方法）

```cpp
AsyncTask(AsyncTask&& other) noexcept : handle(other.handle)
```

移动构造：转移协程帧所有权，并把源对象置为空任务。

- 参数 `other`：被移动的源任务；移动后其 handle 为 nullptr。
#### `AsyncTask::operator`（方法）

```cpp
AsyncTask& operator=(AsyncTask&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `AsyncTask::AsyncTask`（方法）

```cpp
AsyncTask(const AsyncTask&)
```

函数 `AsyncTask`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const AsyncTask&`。
- 返回：操作结果。
#### `AsyncTask::operator`（方法）

```cpp
AsyncTask& operator=(const AsyncTask&)
```

禁用拷贝赋值：协程帧只能有一个所有者。

#### `AsyncTask::~AsyncTask`（方法）

```cpp
~AsyncTask()
```

销毁任务并释放协程帧；若协程仍挂在未完成的任务上，销毁帧不安全，调用前须确保已完成。

#### `AsyncTask::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断对象是否绑定了协程帧。

- 返回：handle 非空时为 true；默认构造或已被移动后为 false。
#### `AsyncTask::IsCompleted`（方法）

```cpp
bool IsCompleted() const noexcept
```

判断任务是否已结束（空任务视为已结束）。

- 返回：无协程帧或协程已 done 时为 true；仍在挂起或执行中为 false。
#### `AsyncTask::Start`（方法）

```cpp
void Start()
```

启动（已启动或已完成则什么都不做）

#### `AsyncTask::GetResult`（方法）

```cpp
T GetResult()
```

阻塞到完成并取结果；失败时抛 InvalidOperationException

- 返回：协程结果值；空任务返回 T()，失败则抛异常而非返回结果。
#### `AsyncTask::Wait`（方法）

```cpp
void Wait()
```

阻塞到任务完成但不取结果；失败时仅等待、不抛异常。

#### `AsyncTask::Awaiter`（类型）

```cpp
struct Awaiter {
```

类型 `Awaiter`：职责与用法见下列公开成员。

#### `AsyncTask::Awaiter::task`（字段）

```cpp
AsyncTask& task
```

被 co_await 的任务引用；awaiter 存活期间任务必须有效。

#### `AsyncTask::Awaiter::await_ready`（方法）

```cpp
bool await_ready() const noexcept
```

判断任务是否已结束，决定 co_await 是否跳过挂起。

- 返回：无协程帧或协程已 done 时为 true；否则为 false。
#### `AsyncTask::Awaiter::await_suspend`（方法）

```cpp
std::coroutine_handle<> await_suspend(std::coroutine_handle<> continuation)
```

惰性任务在"第一次被人 await"时启动：直接把控制权对称转移给任务体， 任务结束时 final_suspend 再把控制权交回 continuation。

- 参数 `continuation`：当前协程的恢复句柄，存入 promise 供任务完成时恢复。
- 返回：首次等待返回任务句柄以启动任务；已启动则返回 noop_coroutine 继续挂起。仅支持单一等待者。
#### `AsyncTask::Awaiter::await_resume`（方法）

```cpp
T await_resume()
```

取出 co_await 的结果，任务失败时转抛异常。

- 返回：协程结果值；promise 未设置值则返回 T()，失败则抛 InvalidOperationException。
#### `AsyncTask::co_await`（方法）

```cpp
Awaiter operator co_await() && noexcept
```

仅在右值上启用 co_await，避免对共享或已销毁的任务重复等待。

- 返回：绑定到本任务的 Awaiter，由编译器驱动挂起与恢复。
#### `get_return_object`（方法）

```cpp
inline AsyncTask<T> AsyncTaskPromise<T>::get_return_object() noexcept
```

函数 `get_return_object`：按参数完成对应操作。

- 返回：操作结果。
#### `AsyncTask`（类型）

```cpp
class AsyncTask<void> {
```

类型 `AsyncTask`：职责与用法见下列公开成员。

#### `AsyncTask::ValueType`（别名）

```cpp
using ValueType = void
```

别名 `ValueType`：等价于声明中的目标类型。

#### `AsyncTask::PromiseType`（别名）

```cpp
using PromiseType = AsyncTaskPromise<void>
```

别名 `PromiseType`：等价于声明中的目标类型。

#### `AsyncTask::promise_type`（别名）

```cpp
using promise_type = PromiseType
```

别名 `promise_type`：等价于声明中的目标类型。

#### `AsyncTask::HandleType`（别名）

```cpp
using HandleType = std::coroutine_handle<PromiseType>
```

别名 `HandleType`：等价于声明中的目标类型。

#### `AsyncTask::AsyncTask`（方法）

```cpp
explicit AsyncTask(HandleType coroutine) noexcept : handle(coroutine)
```

由协程句柄构造任务，接管该协程帧。

- 参数 `coroutine`：promise 已初始化的协程句柄，通常来自 get_return_object。
#### `AsyncTask::AsyncTask`（方法）

```cpp
AsyncTask() noexcept
```

构造空任务：handle 为 nullptr，IsValid 为 false，GetResult 返回默认值。

#### `AsyncTask::AsyncTask`（方法）

```cpp
AsyncTask(AsyncTask&& other) noexcept : handle(other.handle)
```

移动构造：转移协程帧所有权，并把源对象置为空任务。

- 参数 `other`：被移动的源任务；移动后其 handle 为 nullptr。
#### `AsyncTask::operator`（方法）

```cpp
AsyncTask& operator=(AsyncTask&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `AsyncTask::AsyncTask`（方法）

```cpp
AsyncTask(const AsyncTask&)
```

函数 `AsyncTask`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const AsyncTask&`。
- 返回：操作结果。
#### `AsyncTask::operator`（方法）

```cpp
AsyncTask& operator=(const AsyncTask&)
```

禁用拷贝赋值：协程帧只能有一个所有者。

#### `AsyncTask::~AsyncTask`（方法）

```cpp
~AsyncTask()
```

销毁任务并释放协程帧；若协程仍挂在未完成的任务上，销毁帧不安全，调用前须确保已完成。

#### `AsyncTask::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断对象是否绑定了协程帧。

- 返回：handle 非空时为 true；默认构造或已被移动后为 false。
#### `AsyncTask::IsCompleted`（方法）

```cpp
bool IsCompleted() const noexcept
```

判断任务是否已结束（空任务视为已结束）。

- 返回：无协程帧或协程已 done 时为 true；仍在挂起或执行中为 false。
#### `AsyncTask::Start`（方法）

```cpp
void Start()
```

首次恢复协程；已启动、已结束或空任务均不动作。

#### `AsyncTask::GetResult`（方法）

```cpp
void GetResult()
```

阻塞到无结果任务完成，失败时抛 InvalidOperationException。

#### `AsyncTask::Wait`（方法）

```cpp
void Wait()
```

等待任务完成的别名，语义同 GetResult（失败同样抛异常）。

#### `AsyncTask::Awaiter`（类型）

```cpp
struct Awaiter {
```

类型 `Awaiter`：职责与用法见下列公开成员。

#### `AsyncTask::Awaiter::task`（字段）

```cpp
AsyncTask& task
```

被 co_await 的任务引用；awaiter 存活期间任务必须有效。

#### `AsyncTask::Awaiter::await_ready`（方法）

```cpp
bool await_ready() const noexcept
```

判断任务是否已结束，决定 co_await 是否跳过挂起。

- 返回：无协程帧或协程已 done 时为 true；否则为 false。
#### `AsyncTask::Awaiter::await_suspend`（方法）

```cpp
std::coroutine_handle<> await_suspend(std::coroutine_handle<> continuation)
```

首次 co_await 时惰性启动任务：把控制权对称转移给任务体，结束时由 final_suspend 交回 continuation。

- 参数 `continuation`：当前协程的恢复句柄，存入 promise 供任务完成时恢复。
- 返回：首次等待返回任务句柄以启动它；已启动则返回 noop_coroutine 继续挂起。仅支持单一等待者。
#### `AsyncTask::Awaiter::await_resume`（方法）

```cpp
void await_resume()
```

结束 co_await，任务失败时转抛 InvalidOperationException。

#### `AsyncTask::co_await`（方法）

```cpp
Awaiter operator co_await() && noexcept
```

仅在右值上启用 co_await，避免对共享或已销毁的任务重复等待。

- 返回：绑定到本任务的 Awaiter，由编译器驱动挂起与恢复。
#### `get_return_object`（方法）

```cpp
inline AsyncTask<void> AsyncTaskPromise<void>::get_return_object() noexcept
```

函数 `get_return_object`：按参数完成对应操作。

- 返回：操作结果。
#### `AsyncGeneratorPromise`（类型）

```cpp
struct AsyncGeneratorPromise {
```

类型 `AsyncGeneratorPromise`：职责与用法见下列公开成员。

#### `AsyncGeneratorPromise::current`（字段）

```cpp
Optional<T> current
```

当前 co_yield 产出的元素，供 HasCurrent / Current 读取。

#### `AsyncGeneratorPromise::pending`（字段）

```cpp
Task<bool> pending
```

交付给消费者的 Task<bool>；完成即表示一次 MoveNextAsync 结束。

#### `AsyncGeneratorPromise::error`（字段）

```cpp
TaskError error
```

生成器体逃逸的异常，暂存到 final_suspend 再 Fail 给 pending。

#### `AsyncGeneratorPromise::yielded`（字段）

```cpp
bool yielded = false
```

同步产出标记：resume 返回后由 MoveNextAsync 据此交付 true，避免重入正在执行的协程。

#### `AsyncGeneratorPromise::get_return_object`（方法）

```cpp
AsyncEnumerable<T> get_return_object() noexcept
```

由 promise 反推协程句柄，构造返回给调用方的 AsyncEnumerable。

- 返回：拥有该协程帧的序列；此时生成器停在 initial_suspend，尚未产出任何元素。
#### `AsyncGeneratorPromise::initial_suspend`（方法）

```cpp
std::suspend_always initial_suspend() noexcept
```

惰性启动：序列创建后先挂起，首次 MoveNextAsync 才推进生成器。

- 返回：suspend_always，强制在入口处挂起。
#### `AsyncGeneratorPromise::YieldAwaiter`（类型）

```cpp
struct YieldAwaiter {
```

产出点：**必须等协程真正挂起之后再完成任务** 曾经直接在 yield_value 里 Complete(true)：那时协程还在跑， 消费者被同步恢复后马上又调 MoveNextAsync -> resume()，等于恢复一个 正在执行的协程，未定义行为。改成在 await_suspend 里交付就安全了。 同步产出（在 MoveNextAsync 的 resume 调用栈里）不在这里交付， 而是由 MoveNextAsync 在 resume 返回后补上——否则同步生成器会 一路嵌套下去，1000 个元素就把栈吃光。

#### `AsyncGeneratorPromise::YieldAwaiter::promise`（字段）

```cpp
AsyncGeneratorPromise* promise
```

所属生成器 promise，在协程真正挂起后才交付元素。

#### `AsyncGeneratorPromise::YieldAwaiter::await_ready`（方法）

```cpp
bool await_ready() const noexcept
```

总在 await_suspend 中交付，故不在此跳过。

- 返回：恒为 false。
#### `AsyncGeneratorPromise::YieldAwaiter::await_suspend`（方法）

```cpp
void await_suspend(std::coroutine_handle<>) const noexcept
```

函数 `await_suspend`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `std::coroutine_handle<>`。
- 返回：操作结果。
#### `AsyncGeneratorPromise::YieldAwaiter::await_resume`（方法）

```cpp
void await_resume() const noexcept
```

交付元素后无需额外动作。

#### `AsyncGeneratorPromise::yield_value`（方法）

```cpp
YieldAwaiter yield_value(T value)
```

接收 co_yield 的值并标记为已产出，由 YieldAwaiter 在挂起后交付给消费者。

- 参数 `value`：产出的元素，按值接收后移动进 current；yielded 置 true。
#### `AsyncGeneratorPromise::FinalAwaiter`（类型）

```cpp
struct FinalAwaiter {
```

结束点：同样等挂起之后再交付"没有更多元素"（或最后一个异常）。 异常也**不能**在 unhandled_exception 里直接 Fail：那一刻协程还在跑， 完成 pending 会同步恢复消费者，消费者紧接着又调 MoveNextAsync -> resume() 一个正在执行的协程——和 yield_value 当初的坑一模一样， 表现是偶发段错误（10 次里 1 次）。

#### `AsyncGeneratorPromise::FinalAwaiter::promise`（字段）

```cpp
AsyncGeneratorPromise* promise
```

所属生成器 promise，在协程挂起后交付结束或异常。

#### `AsyncGeneratorPromise::FinalAwaiter::await_ready`（方法）

```cpp
bool await_ready() const noexcept
```

总在 await_suspend 中发布结束状态，故不在此跳过。

- 返回：恒为 false。
#### `AsyncGeneratorPromise::FinalAwaiter::await_suspend`（方法）

```cpp
void await_suspend(std::coroutine_handle<>) const noexcept
```

函数 `await_suspend`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `std::coroutine_handle<>`。
- 返回：操作结果。
#### `AsyncGeneratorPromise::FinalAwaiter::await_resume`（方法）

```cpp
void await_resume() const noexcept
```

发布结束或异常后无需额外动作。

#### `AsyncGeneratorPromise::final_suspend`（方法）

```cpp
FinalAwaiter final_suspend() noexcept
```

生成器结束时挂起，由 FinalAwaiter 向消费者发布结束或异常。

- 返回：持有本 promise 的 FinalAwaiter。
#### `AsyncGeneratorPromise::return_void`（方法）

```cpp
void return_void() noexcept
```

生成器 co_return 时清空 current，使 HasCurrent 转为 false。

#### `AsyncGeneratorPromise::unhandled_exception`（方法）

```cpp
void unhandled_exception() noexcept
```

只记录异常，交由 final_suspend 在协程挂起后交付，避免重入正在执行的协程。

#### `AsyncEnumerator`（类型）

```cpp
class AsyncEnumerator {
```

类型 `AsyncEnumerator`：职责与用法见下列公开成员。

#### `AsyncEnumerator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `AsyncEnumerator::PromiseType`（别名）

```cpp
using PromiseType = AsyncGeneratorPromise<T>
```

别名 `PromiseType`：等价于声明中的目标类型。

#### `AsyncEnumerator::HandleType`（别名）

```cpp
using HandleType = std::coroutine_handle<PromiseType>
```

别名 `HandleType`：等价于声明中的目标类型。

#### `AsyncEnumerator::AsyncEnumerator`（方法）

```cpp
AsyncEnumerator(HandleType coroutine, CancellationToken cancellation) noexcept : handle(coroutine) , token(std::move(cancellation))
```

构造绑定到生成器帧的游标；游标不拥有帧，序列必须比游标活得久。

- 参数 `coroutine`：来自序列的生成器协程句柄；可为空以构造空游标。
- 参数 `cancellation`：取消令牌，按值保存；已取消时 MoveNextAsync 直接结束迭代。
#### `AsyncEnumerator::AsyncEnumerator`（方法）

```cpp
AsyncEnumerator() noexcept
```

构造空游标：无帧，IsValid 与 HasCurrent 为 false，MoveNextAsync 恒返回 false。

#### `AsyncEnumerator::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断对象是否绑定了协程帧。

- 返回：handle 非空时为 true；默认构造或已被移动后为 false。
#### `AsyncEnumerator::Cancellation`（方法）

```cpp
const CancellationToken& Cancellation() const noexcept
```

读取本游标使用的取消令牌。

- 返回：构造时传入令牌的常量引用，生命周期随游标。
#### `AsyncEnumerator::HasCurrent`（方法）

```cpp
bool HasCurrent() const noexcept
```

判断游标当前是否停在一个已产出的元素上。

- 返回：游标有效且 current 持有值时为 true；迭代结束或尚未推进时为 false。
#### `AsyncEnumerator::MoveNextAsync`（方法）

```cpp
Task<bool> MoveNextAsync() const
```

推进到下一个元素；返回的任务在有元素时为 true 注意：不允许多个线程同时对同一个游标调用 MoveNextAsync。

- 返回：任务结果为 true 表示产出新元素（用 Current 读取）；false 表示迭代结束、令牌已取消或游标为空。失败时任务携带异常。
#### `AsyncEnumerator::Current`（方法）

```cpp
T& Current() const
```

当前元素（只在 MoveNextAsync 返回 true 后有效）

- 返回：当前元素的引用；仅在 MoveNextAsync 返回 true 后有效，否则访问 Optional 空值属未定义行为。
#### `AsyncEnumerable`（类型）

```cpp
class AsyncEnumerable {
```

类型 `AsyncEnumerable`：职责与用法见下列公开成员。

#### `AsyncEnumerable::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `AsyncEnumerable::EnumeratorType`（别名）

```cpp
using EnumeratorType = AsyncEnumerator<T>
```

别名 `EnumeratorType`：等价于声明中的目标类型。

#### `AsyncEnumerable::PromiseType`（别名）

```cpp
using PromiseType = AsyncGeneratorPromise<T>
```

别名 `PromiseType`：等价于声明中的目标类型。

#### `AsyncEnumerable::promise_type`（别名）

```cpp
using promise_type = PromiseType
```

别名 `promise_type`：等价于声明中的目标类型。

#### `AsyncEnumerable::HandleType`（别名）

```cpp
using HandleType = std::coroutine_handle<PromiseType>
```

别名 `HandleType`：等价于声明中的目标类型。

#### `AsyncEnumerable::AsyncEnumerable`（方法）

```cpp
explicit AsyncEnumerable(HandleType coroutine) noexcept : handle(coroutine)
```

由生成器协程句柄构造序列；序列拥有该帧并在析构时销毁。

- 参数 `coroutine`：生成器 promise 的协程句柄，通常来自 get_return_object。
#### `AsyncEnumerable::AsyncEnumerable`（方法）

```cpp
AsyncEnumerable() noexcept
```

构造空序列：无帧，GetAsyncEnumerator 产出的游标 MoveNextAsync 恒为 false。

#### `AsyncEnumerable::AsyncEnumerable`（方法）

```cpp
AsyncEnumerable(AsyncEnumerable&& other) noexcept : handle(other.handle)
```

移动构造：转移生成器帧所有权，并把源序列置空。

- 参数 `other`：被移动的源序列；移动后其 handle 为 nullptr。
#### `AsyncEnumerable::operator`（方法）

```cpp
AsyncEnumerable& operator=(AsyncEnumerable&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `AsyncEnumerable::AsyncEnumerable`（方法）

```cpp
AsyncEnumerable(const AsyncEnumerable&)
```

函数 `AsyncEnumerable`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const AsyncEnumerable&`。
- 返回：操作结果。
#### `AsyncEnumerable::operator`（方法）

```cpp
AsyncEnumerable& operator=(const AsyncEnumerable&)
```

禁用拷贝赋值：生成器帧不可共享。

#### `AsyncEnumerable::~AsyncEnumerable`（方法）

```cpp
~AsyncEnumerable()
```

销毁序列并释放生成器帧；迭代期间或仍有游标时销毁不安全，须保证序列比游标活得久。

#### `AsyncEnumerable::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断对象是否绑定了协程帧。

- 返回：handle 非空时为 true；默认构造或已被移动后为 false。
#### `AsyncEnumerable::GetAsyncEnumerator`（方法）

```cpp
AsyncEnumerator<T> GetAsyncEnumerator( CancellationToken cancellation = CancellationToken()) const noexcept
```

取游标；序列必须在游标存活期间存活

#### `get_return_object`（方法）

```cpp
inline AsyncEnumerable<T> AsyncGeneratorPromise<T>::get_return_object() noexcept
```

函数 `get_return_object`：按参数完成对应操作。

- 返回：操作结果。
#### `AsyncDisposable`（类型）

```cpp
class AsyncDisposable {
```

类型 `AsyncDisposable`：职责与用法见下列公开成员。

#### `AsyncDisposable::~AsyncDisposable`（方法）

```cpp
virtual ~AsyncDisposable()
```

虚析构，允许通过接口指针安全释放派生资源。

#### `AsyncDisposable::DisposeAsync`（方法）

```cpp
virtual Task<void> DisposeAsync()
```

异步释放资源，对应 System.IAsyncDisposable.DisposeAsync。

- 返回：释放完成时完成的任务；失败任务在 co_await 时抛异常。派生类必须实现。
#### `ForEachAsync`（方法）

```cpp
AsyncTask<void> ForEachAsync(AsyncEnumerable<T>& source, Body body)
```

依次处理每个元素（body 必须返回可 co_await 的对象）

- 参数 `source`：要遍历的序列，非拥有引用；必须在返回任务完成前保持有效。
- 参数 `body`：逐元素调用的异步主体，返回值须可 co_await；其异常会传播到结果任务。
- 返回：任务在所有元素处理完毕后完成；可 co_await，失败时抛 body 或迭代中的异常。
#### `ToListAsync`（方法）

```cpp
AsyncTask<Collections::List<T>> ToListAsync(AsyncEnumerable<T>& source)
```

收成一个 List<T>

- 参数 `source`：要收集的序列，非拥有引用；必须在任务完成前保持有效。
- 返回：任务携带按迭代顺序收集的 List<T>；空序列返回空列表。
#### `SelectAsync`（方法）

```cpp
auto SelectAsync(AsyncEnumerable<T>& source, Selector selector) -> AsyncEnumerable<std::invoke_result_t<Selector, T&>>
```

映射：一边读一边产出

- 参数 `source`：源序列，非拥有引用；惰性读取，不预先缓存全部元素。
- 参数 `selector`：把 T& 映射为目标类型的可调用对象；返回类型决定结果序列的元素类型。
- 返回：惰性异步序列，每次 MoveNextAsync 触发一次源读取与映射。
#### `WhereAsync`（方法）

```cpp
AsyncEnumerable<T> WhereAsync(AsyncEnumerable<T>& source, Predicate predicate)
```

过滤

- 参数 `source`：源序列，非拥有引用；惰性读取。
- 参数 `predicate`：接收 T& 并返回可转 bool 值的可调用对象。
- 返回：惰性异步序列，只产出使 predicate 为 true 的元素。
#### `UseAsync`（方法）

```cpp
AsyncTask<void> UseAsync(T resource, Body body)
```

等价于 C# 的 `await using`：正常结束或抛异常都会 DisposeAsync 析构函数里没法 co_await，所以这里的释放是阻塞等待——与 C# 的 `await using` 在语义上一致（离开作用域前一定释放完），只是当前线程会被占住。

- 参数 `resource`：按值持有的资源，须提供 DisposeAsync；body 接收其引用。
- 参数 `body`：对资源执行的可 co_await 操作，返回值被丢弃。
- 返回：任务在 body 完成且资源释放后完成；正常结束或 body 抛异常都会释放资源，但释放过程是阻塞等待。
## ASL/Threading/Barrier.h

#### `Barrier`（类型）

```cpp
class Barrier {
```

类型 `Barrier`：职责与用法见下列公开成员。

#### `Barrier::Barrier`（方法）

```cpp
explicit Barrier(Int32 participantCountValue) : participantCount(participantCountValue) , currentCount(participantCountValue) , currentPhase(0) , disposed(false)
```

提供 `Barrier` 相关的功能；具体语义见实现。

- 参数 `participantCountValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::Barrier`（方法）

```cpp
Barrier(const Barrier&)
```

构造 `Barrier`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Barrier&`。
#### `Barrier::operator`（方法）

```cpp
Barrier& operator=(const Barrier&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Barrier::ParticipantCount`（方法）

```cpp
Int32 ParticipantCount() const
```

提供 `ParticipantCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::ParticipantsRemaining`（方法）

```cpp
Int32 ParticipantsRemaining() const
```

提供 `ParticipantsRemaining` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::CurrentPhaseNumber`（方法）

```cpp
Int64 CurrentPhaseNumber() const
```

提供 `CurrentPhaseNumber` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::AddParticipant`（方法）

```cpp
void AddParticipant()
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::AddParticipants`（方法）

```cpp
void AddParticipants(Int32 count)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::RemoveParticipant`（方法）

```cpp
void RemoveParticipant()
```

移除 `RemoveParticipant` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::RemoveParticipants`（方法）

```cpp
void RemoveParticipants(Int32 count)
```

移除 `RemoveParticipants` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::SignalAndWait`（方法）

```cpp
Int64 SignalAndWait()
```

到达屏障并等待其它参与者；返回刚完成的阶段号

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::SignalAndWait`（方法）

```cpp
bool SignalAndWait(Time::TimeSpan timeout, Int64& phase)
```

带超时的版本；超时返回 false（但信号已计入）

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 参数 `phase`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Barrier::Dispose`（方法）

```cpp
void Dispose()
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/CancellationToken.h

#### `CancellationState`（类型）

```cpp
struct CancellationState {
```

令牌与源共享的状态

#### `CancellationState::cancelled`（字段）

```cpp
std::atomic<bool> cancelled
```

保存 `cancelled` 的状态；类型与取值范围见声明。

#### `CancellationState::mutex`（字段）

```cpp
mutable std::mutex mutex
```

保存 `mutex` 的状态；类型与取值范围见声明。

#### `CancellationState::void`（方法）

```cpp
Collections::List<Delegate<void()>> callbacks
```

函数 `void`：按参数完成对应操作。

#### `CancellationState::CancellationState`（方法）

```cpp
CancellationState() noexcept : cancelled(false)
```

提供 `CancellationState` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `state`（字段）

```cpp
Memory::SharedPointer<Implementation::CancellationState> state
```

保存 `state` 的状态；类型与取值范围见声明。

#### `CancellationToken`（方法）

```cpp
explicit CancellationToken(Memory::SharedPointer<Implementation::CancellationState> shared) noexcept : state(std::move(shared))
```

提供 `CancellationToken` 相关的功能；具体语义见实现。

- 参数 `shared`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationTokenSource`（字段）

```cpp
friend class CancellationTokenSource
```

字段 `CancellationTokenSource`：保存所属类型的状态。

#### `CancellationToken`（方法）

```cpp
CancellationToken() noexcept
```

默认令牌：永远不会被取消

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CanBeCanceled`（方法）

```cpp
bool CanBeCanceled() const noexcept
```

判断当前对象能否执行 `CanBeCanceled` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsCancellationRequested`（方法）

```cpp
bool IsCancellationRequested() const noexcept
```

判断 `IsCancellationRequested` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ThrowIfCancellationRequested`（方法）

```cpp
void ThrowIfCancellationRequested() const
```

已取消则抛 OperationCanceledException

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Register`（方法）

```cpp
void Register(Delegate<void()> callback) const
```

注册取消回调；若已经取消，回调会立即执行

#### `CancellationTokenSource`（类型）

```cpp
class CancellationTokenSource {
```

类型 `CancellationTokenSource`：职责与用法见下列公开成员。

#### `CancellationTokenSource::CancellationTokenSource`（方法）

```cpp
CancellationTokenSource() : state(Memory::MakeShared<Implementation::CancellationState>()) , disposed(false)
```

提供 `CancellationTokenSource` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationTokenSource::CancellationTokenSource`（方法）

```cpp
CancellationTokenSource(const CancellationTokenSource&)
```

构造 `CancellationTokenSource`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const CancellationTokenSource&`。
#### `CancellationTokenSource::operator`（方法）

```cpp
CancellationTokenSource& operator=(const CancellationTokenSource&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `CancellationTokenSource::~CancellationTokenSource`（方法）

```cpp
~CancellationTokenSource()
```

提供 `~CancellationTokenSource` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CancellationTokenSource::Token`（方法）

```cpp
CancellationToken Token() const noexcept
```

提供 `Token` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `CancellationTokenSource::IsCancellationRequested`（方法）

```cpp
bool IsCancellationRequested() const noexcept
```

判断 `IsCancellationRequested` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationTokenSource::Cancel`（方法）

```cpp
void Cancel()
```

触发取消：置位后依次执行已注册的回调

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationTokenSource::CancelAfter`（方法）

```cpp
void CancelAfter(const Time::TimeSpan& delay)
```

延时取消：到点后自动 Cancel

- 参数 `delay`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationTokenSource::Dispose`（方法）

```cpp
void Dispose()
```

释放：取消并忽略后续请求（与 .NET 的 Dispose 语义一致）

- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Threading/ChannelMpmc.h

#### `ChannelMpmc`（类型）

```cpp
class ChannelMpmc final {
```

有界 MPMC 通道。

#### `ChannelMpmc::ChannelMpmc`（方法）

```cpp
explicit ChannelMpmc(SizeType capacity) : buffer_(capacity < 1 ? 1 : capacity, 0) , capacity_(capacity < 1 ? 1 : capacity)
```

构造通道。

- 参数 `capacity`：容量。
#### `ChannelMpmc::Send`（方法）

```cpp
bool Send(Int64 value)
```

发送。

- 参数 `value`：值。
- 返回：成功返回 true；满返回 false。
#### `ChannelMpmc::Recv`（方法）

```cpp
bool Recv(Int64& output)
```

接收。

- 参数 `output`：输出值。
- 返回：成功返回 true；空返回 false。
#### `ChannelMpmc::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素数。

#### `ChannelMpmc::Empty`（方法）

```cpp
bool Empty() const noexcept
```

是否为空。

## ASL/Threading/ConcurrentQueue.h

#### `ConcurrentQueue`（类型）

```cpp
class ConcurrentQueue {
```

类型 `ConcurrentQueue`：职责与用法见下列公开成员。

#### `ConcurrentQueue::ConcurrentQueue`（方法）

```cpp
ConcurrentQueue() noexcept : closed(false)
```

提供 `ConcurrentQueue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentQueue::ConcurrentQueue`（方法）

```cpp
explicit ConcurrentQueue(SizeType initialCapacity) : queue(initialCapacity) , closed(false)
```

提供 `ConcurrentQueue` 相关的功能；具体语义见实现。

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentQueue::ConcurrentQueue`（方法）

```cpp
ConcurrentQueue(const ConcurrentQueue&)
```

构造 `ConcurrentQueue`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ConcurrentQueue&`。
#### `ConcurrentQueue::operator`（方法）

```cpp
ConcurrentQueue& operator=(const ConcurrentQueue&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ConcurrentQueue::Enqueue`（方法）

```cpp
bool Enqueue(const T& value)
```

入队；队列已关闭时返回 false

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentQueue::Enqueue`（方法）

```cpp
bool Enqueue(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentQueue::Emplace`（方法）

```cpp
bool Emplace(Args&&... args)
```

提供 `Emplace` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentQueue::Dequeue`（方法）

```cpp
bool Dequeue(T& value)
```

阻塞直到取到元素；队列已关闭且为空时返回 false

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentQueue::Dequeue`（方法）

```cpp
bool Dequeue(T& value, const Time::TimeSpan& timeout)
```

限时阻塞；超时或已关闭且为空时返回 false

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentQueue::TryDequeue`（方法）

```cpp
bool TryDequeue(T& value)
```

非阻塞取出

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentQueue::TryPeek`（方法）

```cpp
bool TryPeek(T& value) const
```

尝试完成 `TryPeek` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentQueue::Count`（方法）

```cpp
SizeType Count() const
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ConcurrentQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConcurrentQueue::IsClosed`（方法）

```cpp
bool IsClosed() const
```

判断 `IsClosed` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConcurrentQueue::Close`（方法）

```cpp
void Close()
```

关闭队列：后续 Enqueue 失败，所有阻塞的 Dequeue 被唤醒

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConcurrentQueue::Clear`（方法）

```cpp
void Clear()
```

清空剩余元素

- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Threading/Context.h

#### `ThreadLocal`（类型）

```cpp
class ThreadLocal {
```

类型 `ThreadLocal`：职责与用法见下列公开成员。

#### `ThreadLocal::ThreadLocal`（方法）

```cpp
ThreadLocal() : factory([]() { return T(); })
```

提供 `ThreadLocal` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadLocal::ThreadLocal`（方法）

```cpp
explicit ThreadLocal(Delegate<T()> valueFactory) : factory(std::move(valueFactory))
```

构造 `ThreadLocal`：按参数初始化实例。

- 参数 `valueFactory`：输入参数 `valueFactory`。
#### `ThreadLocal::ThreadLocal`（方法）

```cpp
ThreadLocal(const ThreadLocal&)
```

构造 `ThreadLocal`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ThreadLocal&`。
#### `ThreadLocal::operator`（方法）

```cpp
ThreadLocal& operator=(const ThreadLocal&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ThreadLocal::Value`（方法）

```cpp
T& Value()
```

当前线程的值；首次访问时用工厂创建

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadLocal::Value`（方法）

```cpp
T& Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadLocal::IsValueCreated`（方法）

```cpp
bool IsValueCreated() const
```

当前线程是否已经创建过值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadLocal::Dispose`（方法）

```cpp
void Dispose()
```

丢弃当前线程的值（下次访问会重新创建）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadLocal::DisposeAll`（方法）

```cpp
void DisposeAll()
```

丢弃所有线程的值（析构/重置用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadLocal::TrackedThreadCount`（方法）

```cpp
SizeType TrackedThreadCount() const
```

当前已有值的线程数（诊断用，.NET 没有对应成员）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncLocalStorage`（字段）

```cpp
inline thread_local std::map<const void*, T> AsyncLocalStorage
```

保存 `AsyncLocalStorage` 的状态；类型与取值范围见声明。

#### `AsyncLocal`（类型）

```cpp
class AsyncLocal {
```

类型 `AsyncLocal`：职责与用法见下列公开成员。

#### `AsyncLocal::AsyncLocal`（方法）

```cpp
AsyncLocal() : defaultValue()
```

提供 `AsyncLocal` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncLocal::AsyncLocal`（方法）

```cpp
explicit AsyncLocal(const T& initialValue) : defaultValue(initialValue)
```

提供 `AsyncLocal` 相关的功能；具体语义见实现。

- 参数 `initialValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncLocal::AsyncLocal`（方法）

```cpp
AsyncLocal(const AsyncLocal&)
```

构造 `AsyncLocal`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const AsyncLocal&`。
#### `AsyncLocal::operator`（方法）

```cpp
AsyncLocal& operator=(const AsyncLocal&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `AsyncLocal::Value`（方法）

```cpp
T Value() const
```

读取当前线程的值（未设置时返回默认值）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncLocal::SetValue`（方法）

```cpp
void SetValue(const T& value)
```

设置 `SetValue` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsyncLocal::Clear`（方法）

```cpp
void Clear()
```

清除当前线程的设置，回到默认值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext`（类型）

```cpp
class SynchronizationContext {
```

类型 `SynchronizationContext`：职责与用法见下列公开成员。

#### `SynchronizationContext::~SynchronizationContext`（方法）

```cpp
virtual ~SynchronizationContext()
```

提供 `~SynchronizationContext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext::SynchronizationContext`（方法）

```cpp
SynchronizationContext()
```

提供 `SynchronizationContext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext::SynchronizationContext`（方法）

```cpp
SynchronizationContext(const SynchronizationContext&)
```

构造 `SynchronizationContext`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SynchronizationContext&`。
#### `SynchronizationContext::operator`（方法）

```cpp
SynchronizationContext& operator=(const SynchronizationContext&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SynchronizationContext::Post`（方法）

```cpp
virtual void Post(Delegate<void()> callback)
```

异步投递（默认实现：开一个新线程执行）

#### `SynchronizationContext::Send`（方法）

```cpp
virtual void Send(Delegate<void()> callback)
```

同步执行（默认实现：就地调用）

#### `SynchronizationContext::CreateCopy`（方法）

```cpp
virtual SynchronizationContext* CreateCopy()
```

派生类可返回一个语义相同的副本（.NET 用于把上下文带进新线程）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext::OperationStarted`（方法）

```cpp
void OperationStarted() noexcept
```

提供 `OperationStarted` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext::OperationCompleted`（方法）

```cpp
void OperationCompleted() noexcept
```

提供 `OperationCompleted` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext::PendingOperationCount`（方法）

```cpp
Int32 PendingOperationCount() const noexcept
```

提供 `PendingOperationCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext::Current`（方法）

```cpp
static SynchronizationContext* Current() noexcept
```

当前线程绑定的上下文（没有则为 nullptr）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext::SetSynchronizationContext`（方法）

```cpp
static void SetSynchronizationContext(SynchronizationContext* context) noexcept
```

设置 `SetSynchronizationContext` 对应的值；校验与副作用见实现。

- 参数 `context`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationContext::IsWaitNotificationRequired`（方法）

```cpp
static bool IsWaitNotificationRequired() noexcept
```

是否要求等待（.NET 在 STA 场景返回 true；这里恒为 false）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/CountdownEvent.h

#### `CountdownEvent`（类型）

```cpp
class CountdownEvent {
```

类型 `CountdownEvent`：职责与用法见下列公开成员。

#### `CountdownEvent::CountdownEvent`（方法）

```cpp
explicit CountdownEvent(Int32 initialCountValue) : initialCount(initialCountValue) , currentCount(initialCountValue)
```

提供 `CountdownEvent` 相关的功能；具体语义见实现。

- 参数 `initialCountValue`：其类型与用途由方法签名决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `CountdownEvent::CountdownEvent`（方法）

```cpp
CountdownEvent(const CountdownEvent&)
```

构造 `CountdownEvent`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const CountdownEvent&`。
#### `CountdownEvent::operator`（方法）

```cpp
CountdownEvent& operator=(const CountdownEvent&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `CountdownEvent::InitialCount`（方法）

```cpp
Int32 InitialCount() const noexcept
```

提供 `InitialCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CountdownEvent::CurrentCount`（方法）

```cpp
Int32 CurrentCount() const
```

提供 `CurrentCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CountdownEvent::IsSet`（方法）

```cpp
bool IsSet() const
```

判断 `IsSet` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CountdownEvent::Signal`（方法）

```cpp
bool Signal()
```

计数减 1；返回是否因此归零

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CountdownEvent::Signal`（方法）

```cpp
bool Signal(Int32 count)
```

提供 `Signal` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CountdownEvent::TryAddCount`（方法）

```cpp
bool TryAddCount()
```

尝试完成 `TryAddCount` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `CountdownEvent::TryAddCount`（方法）

```cpp
bool TryAddCount(Int32 count)
```

计数归零后返回 false（.NET 的 TryAddCount 语义）

- 参数 `count`：元素个数。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `CountdownEvent::AddCount`（方法）

```cpp
void AddCount()
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CountdownEvent::AddCount`（方法）

```cpp
void AddCount(Int32 count)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CountdownEvent::Reset`（方法）

```cpp
void Reset()
```

重置为构造时的计数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CountdownEvent::Reset`（方法）

```cpp
void Reset(Int32 count)
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CountdownEvent::Wait`（方法）

```cpp
void Wait()
```

阻塞到计数归零

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CountdownEvent::Wait`（方法）

```cpp
bool Wait(Time::TimeSpan timeout)
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/Deadline.h

#### `Deadline`（类型）

```cpp
class Deadline final {
```

单调时钟上的时间预算。

#### `Deadline::Deadline`（方法）

```cpp
Deadline()
```

构造无限期预算。

#### `Deadline::Infinite`（方法）

```cpp
static Deadline Infinite() noexcept
```

无限期预算（明确语义）。

- 返回：不超时的预算。
#### `Deadline::After`（方法）

```cpp
static Deadline After(Time::TimeSpan budget) noexcept
```

从现在起给定时长。

- 参数 `budget`：预算时长（≤0 表示立即到期）。
- 返回：预算对象。
#### `Deadline::AfterMilliseconds`（方法）

```cpp
static Deadline AfterMilliseconds(Int64 milliseconds) noexcept
```

从现在起给定毫秒数。

- 参数 `milliseconds`：毫秒。
- 返回：预算对象。
#### `Deadline::AtTimestamp`（方法）

```cpp
static Deadline AtTimestamp(Int64 timestamp) noexcept
```

绝对到期时间戳（与 TimeProvider::GetTimestamp 同一时间轴）。

- 参数 `timestamp`：到期刻度。
- 返回：预算对象。
#### `Deadline::IsInfinite`（方法）

```cpp
bool IsInfinite() const noexcept
```

是否不限时。

- 返回：无限期时 true。
#### `Deadline::IsExpired`（方法）

```cpp
bool IsExpired() const noexcept
```

是否已到期（无限期恒为 false）。

- 返回：到期时 true。
#### `Deadline::HasTimeLeft`（方法）

```cpp
bool HasTimeLeft() const noexcept
```

是否还有剩余时间。

- 返回：未到期时 true。
#### `Deadline::Remaining`（方法）

```cpp
Time::TimeSpan Remaining() const noexcept
```

剩余时间（无限期为 TimeSpan::MaxValue，已过期为 0）。

- 返回：剩余时长。
#### `Deadline::RemainingMilliseconds`（方法）

```cpp
double RemainingMilliseconds() const noexcept
```

剩余毫秒数（无限期为 double 最大值）。

- 返回：毫秒。
#### `Deadline::Slice`（方法）

```cpp
Deadline Slice(Int32 parts) const noexcept
```

把剩余预算平分成 parts 份（至少 1 份）。

- 参数 `parts`：份数。
- 返回：每份的预算。
#### `Deadline::SliceFraction`（方法）

```cpp
Deadline SliceFraction(double fraction) const noexcept
```

按比例收紧剩余预算（fraction ∈ (0,1]）。

- 参数 `fraction`：比例。
- 返回：收紧后的预算。
#### `Deadline::Capped`（方法）

```cpp
Deadline Capped(Time::TimeSpan limit) const noexcept
```

取"自身剩余"与"limit"的较小者。

- 参数 `limit`：上限时长。
- 返回：收紧后的预算。
#### `Deadline::ThrowIfExpired`（方法）

```cpp
void ThrowIfExpired() const
```

到期则抛 TimeoutException。

#### `Deadline::ExpiresAt`（方法）

```cpp
Int64 ExpiresAt() const noexcept
```

底层到期时间戳。

- 返回：单调刻度。
#### `Deadline::CurrentTimestamp`（方法）

```cpp
static Int64 CurrentTimestamp() noexcept
```

当前单调时间戳（便于外部自行计算）。

- 返回：单调刻度。
## ASL/Threading/Interlocked.h

#### `Interlocked`（类型）

```cpp
class Interlocked final {
```

类型 `Interlocked`：职责与用法见下列公开成员。

#### `Interlocked::Increment`（方法）

```cpp
static Int32 Increment(Int32& location) noexcept
```

提供 `Increment` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Increment`（方法）

```cpp
static Int64 Increment(Int64& location) noexcept
```

提供 `Increment` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Decrement`（方法）

```cpp
static Int32 Decrement(Int32& location) noexcept
```

提供 `Decrement` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Decrement`（方法）

```cpp
static Int64 Decrement(Int64& location) noexcept
```

提供 `Decrement` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Add`（方法）

```cpp
static Int32 Add(Int32& location, Int32 value) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Add`（方法）

```cpp
static Int64 Add(Int64& location, Int64 value) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Exchange`（方法）

```cpp
static T Exchange(T& location, T value) noexcept
```

提供 `Exchange` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::CompareExchange`（方法）

```cpp
static T CompareExchange(T& location, T value, T comparand) noexcept
```

相等时写入 value，返回读到的原值

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `comparand`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::And`（方法）

```cpp
static Int32 And(Int32& location, Int32 value) noexcept
```

提供 `And` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::And`（方法）

```cpp
static Int64 And(Int64& location, Int64 value) noexcept
```

提供 `And` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Or`（方法）

```cpp
static Int32 Or(Int32& location, Int32 value) noexcept
```

提供 `Or` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Or`（方法）

```cpp
static Int64 Or(Int64& location, Int64 value) noexcept
```

提供 `Or` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Xor`（方法）

```cpp
static Int32 Xor(Int32& location, Int32 value) noexcept
```

提供 `Xor` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Read`（方法）

```cpp
static T Read(const T& location) noexcept
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `location`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Write`（方法）

```cpp
static void Write(T& location, T value) noexcept
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::MemoryBarrier`（方法）

```cpp
static void MemoryBarrier() noexcept
```

提供 `MemoryBarrier` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::AcquireFence`（方法）

```cpp
static void AcquireFence() noexcept
```

提供 `AcquireFence` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::ReleaseFence`（方法）

```cpp
static void ReleaseFence() noexcept
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Interlocked::Pause`（方法）

```cpp
static void Pause() noexcept
```

自旋提示：让超线程核心把执行资源让给同物理核的另一条逻辑线程

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/Parallel.h

#### `ParallelOptions`（类型）

```cpp
struct ParallelOptions {
```

类型 `ParallelOptions`：职责与用法见下列公开成员。

#### `ParallelOptions::MaxDegreeOfParallelism`（字段）

```cpp
Int32 MaxDegreeOfParallelism
```

-1（默认）= 使用逻辑核心数；1 = 串行执行

#### `ParallelOptions::Token`（字段）

```cpp
CancellationToken Token
```

保存 `Token` 的状态；类型与取值范围见声明。

#### `ParallelOptions::ParallelOptions`（方法）

```cpp
ParallelOptions() noexcept : MaxDegreeOfParallelism(-1)
```

提供 `ParallelOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelOptions::ParallelOptions`（方法）

```cpp
explicit ParallelOptions(CancellationToken token) noexcept : MaxDegreeOfParallelism(-1) , Token(token)
```

提供 `ParallelOptions` 相关的功能；具体语义见实现。

- 参数 `token`：取消令牌；触发后操作应尽快结束。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelLoopState`（类型）

```cpp
class ParallelLoopState {
```

类型 `ParallelLoopState`：职责与用法见下列公开成员。

#### `ParallelLoopState::ParallelLoopState`（方法）

```cpp
ParallelLoopState() noexcept : stopRequested(false) , exceptional(false) , lowestBreak(-1)
```

提供 `ParallelLoopState` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelLoopState::Stop`（方法）

```cpp
void Stop() noexcept
```

立即停止：已经在跑的迭代会跑完，尚未开始的不再调度

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelLoopState::Break`（方法）

```cpp
void Break(Int64 iteration) noexcept
```

请求在第 iteration 次迭代之后停止（比 Stop 温和）

- 参数 `iteration`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelLoopState::IsStopped`（方法）

```cpp
bool IsStopped() const noexcept
```

判断 `IsStopped` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ParallelLoopState::IsExceptional`（方法）

```cpp
bool IsExceptional() const noexcept
```

判断 `IsExceptional` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ParallelLoopState::SetExceptional`（方法）

```cpp
void SetExceptional() noexcept
```

设置 `SetExceptional` 对应的值；校验与副作用见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelLoopState::ShouldExitCurrentIteration`（方法）

```cpp
bool ShouldExitCurrentIteration() const noexcept
```

提供 `ShouldExitCurrentIteration` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelLoopState::LowestBreakIteration`（方法）

```cpp
Int64 LowestBreakIteration() const noexcept
```

请求 Break 的最小迭代号；-1 表示没有请求

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelLoopResult`（类型）

```cpp
struct ParallelLoopResult {
```

类型 `ParallelLoopResult`：职责与用法见下列公开成员。

#### `ParallelLoopResult::Stop`（字段）

```cpp
bool IsCompleted; ///< 全部迭代都跑完且没有 Break/Stop
```

字段 `Stop`：保存所属类型的状态。

#### `ParallelLoopResult::Break`（字段）

```cpp
Int64 BreakIteration; ///< Break 的位置；-1 表示未 Break
```

字段 `Break`：保存所属类型的状态。

#### `ParallelLoopResult::ParallelLoopResult`（方法）

```cpp
ParallelLoopResult() noexcept : IsCompleted(true) , BreakIteration(-1)
```

提供 `ParallelLoopResult` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ParallelLoopResult::HasBreakIteration`（方法）

```cpp
bool HasBreakIteration() const noexcept
```

判断当前对象是否具有 `HasBreakIteration` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ResolveDegree`（方法）

```cpp
inline Int32 ResolveDegree(Int32 requested, Int64 workItems) noexcept
```

计算实际工作线程数：不超过硬件并发，也不超过待处理项数

- 参数 `requested`：其类型与用途由方法签名决定。
- 参数 `workItems`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `LoopFailure`（类型）

```cpp
struct LoopFailure {
```

迭代体共享的失败上下文

#### `LoopFailure::mutex`（字段）

```cpp
std::mutex mutex
```

保存 `mutex` 的状态；类型与取值范围见声明。

#### `LoopFailure::error`（字段）

```cpp
std::exception_ptr error
```

保存 `error` 的状态；类型与取值范围见声明。

#### `LoopFailure::Capture`（方法）

```cpp
void Capture() noexcept
```

提供 `Capture` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LoopFailure::Rethrow`（方法）

```cpp
void Rethrow()
```

提供 `Rethrow` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunWorkers`（方法）

```cpp
inline void RunWorkers(Int32 degree, TWorker worker)
```

启动 degree 个工作线程执行 worker，全部结束后返回

- 参数 `degree`：其类型与用途由方法签名决定。
- 参数 `worker`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunLoop`（方法）

```cpp
inline ParallelLoopResult RunLoop(Int64 from, Int64 to, const ParallelOptions& options, TBody body)
```

核心循环：动态领取 [from, to) 的下标

#### `RunLoopLocal`（方法）

```cpp
inline ParallelLoopResult RunLoopLocal(Int64 from, Int64 to, const ParallelOptions& options, TInit localInit, TBody body, TFinally localFinally)
```

带线程局部累加器的循环：每个工作线程各自 init / finally

#### `Parallel`（类型）

```cpp
class Parallel final {
```

类型 `Parallel`：职责与用法见下列公开成员。

#### `Parallel::Parallel`（方法）

```cpp
Parallel()
```

提供 `Parallel` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Parallel::For`（方法）

```cpp
static void For(Int32 from, Int32 to, TBody body)
```

提供 `For` 相关的功能；具体语义见实现。

- 参数 `from`：其类型与用途由方法签名决定。
- 参数 `to`：其类型与用途由方法签名决定。
- 参数 `body`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Parallel::For`（方法）

```cpp
static void For(Int32 from, Int32 to, const ParallelOptions& options, TBody body)
```

提供 `For` 相关的功能；具体语义见实现。

- 参数 `from`：其类型与用途由方法签名决定。
- 参数 `to`：其类型与用途由方法签名决定。
- 参数 `options`：可选项；默认值表示采用实现推荐的默认行为。
- 参数 `body`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Parallel::For`（方法）

```cpp
static ParallelLoopResult For(Int32 from, Int32 to, TBody body)
```

提供 `For` 相关的功能；具体语义见实现。

- 参数 `from`：其类型与用途由方法签名决定。
- 参数 `to`：其类型与用途由方法签名决定。
- 参数 `body`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Parallel::For`（方法）

```cpp
static ParallelLoopResult For(Int32 from, Int32 to, const ParallelOptions& options, TBody body)
```

并行 for（可取消版本）：body 额外接收 `ParallelLoopState` 以请求停止。

- 参数 `from`：起始下标（含）。
- 参数 `to`：结束下标（不含）。
- 参数 `options`：并行选项（最大并发度等）。
- 参数 `body`：循环体；第二参数可调用 `Stop`/`Break`。
- 返回：包含是否提前结束与最低迭代号的执行结果。
#### `Parallel::For`（方法）

```cpp
static ParallelLoopResult For(Int32 from, Int32 to, const ParallelOptions& options, TInit localInit, TBody body, TFinally localFinally)
```

函数 `For`：按参数完成对应操作。

- 参数 `from`：输入参数 `from`。
- 参数 `to`：输入参数 `to`。
- 参数 `options`：输入参数 `options`。
- 参数 `localInit`：输入参数 `localInit`。
- 参数 `body`：输入参数 `body`。
- 参数 `localFinally`：输入参数 `localFinally`。
- 返回：操作结果。
#### `Parallel::ForEach`（方法）

```cpp
static void ForEach(const Collections::List<T>& items, TBody body)
```

提供 `ForEach` 相关的功能；具体语义见实现。

- 参数 `items`：元素序列。
- 参数 `body`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Parallel::ForEach`（方法）

```cpp
static void ForEach(const T* items, SizeType count, TBody body)
```

提供 `ForEach` 相关的功能；具体语义见实现。

- 参数 `items`：元素序列。
- 参数 `count`：元素个数。
- 参数 `body`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Parallel::ForEach`（方法）

```cpp
static ParallelLoopResult ForEach(const Collections::List<T>& items, const ParallelOptions& options, TBody body)
```

函数 `ForEach`：按参数完成对应操作。

- 参数 `items`：输入参数 `items`。
- 参数 `options`：输入参数 `options`。
- 参数 `body`：输入参数 `body`。
- 返回：操作结果。
#### `Parallel::For`（方法）

```cpp
static void For(SizeType count, TBody body, SizeType workerCount = 0)
```

把 [0, count) 均分成 workerCount 段并行执行；body 的签名为 void(SizeType index)。 每次调用都会新建线程，适合"单个元素工作量较大"的场景； 元素级工作量很小时串行循环更快（线程创建在几十微秒量级）。

- 参数 `count`：元素个数。
- 参数 `body`：其类型与用途由方法签名决定。
- 参数 `workerCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Parallel::Invoke`（方法）

```cpp
static void Invoke(TActions&&... actions)
```

提供 `Invoke` 相关的功能；具体语义见实现。

- 参数 `actions`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/RateLimitedQueue.h

#### `RateLimitedQueue`（类型）

```cpp
class RateLimitedQueue final {
```

线程安全的限速队列：`TryPush` 负责有界缓冲，出队侧由令牌桶控制速率。 所有公开方法均可被多个线程并发调用；不抛异常（内存分配失败与构造除外）。

#### `RateLimitedQueue::RateLimitedQueue`（方法）

```cpp
RateLimitedQueue(Int64 capacity, double tokensPerSecond) : capacity_(capacity) , tokensPerSecond_(tokensPerSecond) , tokenCapacity_(CeilToInt64(tokensPerSecond > 1.0 ? tokensPerSecond : 1.0)) , unlimited_(tokensPerSecond <= 0.0) , tokens_(tokenCapacity_) , lastRefillMs_(0)
```

构造一个空的限速队列，令牌桶初始为满。

- 参数 `capacity`：队列最大长度；<= 0 视为无界。
- 参数 `tokensPerSecond`：消费速率（每秒条目数）；<= 0 视为不限速。
#### `RateLimitedQueue::RateLimitedQueue`（方法）

```cpp
RateLimitedQueue(const RateLimitedQueue&)
```

构造 `RateLimitedQueue`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const RateLimitedQueue&`。
#### `RateLimitedQueue::operator`（方法）

```cpp
RateLimitedQueue& operator=(const RateLimitedQueue&)
```

拷贝赋值被禁用（互斥量与条件变量不可复制）。

#### `RateLimitedQueue::TryPush`（方法）

```cpp
bool TryPush(StringView item)
```

入队一个元素；队列已满时立即返回 false，不阻塞。 入队成功后唤醒一个正在 `PopWait` 中等待的消费者。

- 参数 `item`：待入队的内容（按值拷贝进队列）。
- 返回：入队成功返回 true；队列已达 `capacity` 时返回 false。
#### `RateLimitedQueue::TryPop`（方法）

```cpp
bool TryPop(String& out)
```

以 steady_clock 的当前时刻尝试取出一项（生产环境入口）。 队列为空或令牌不足时立即返回 false，不阻塞。

- 参数 `out`：成功时写入取出的元素。
- 返回：取出成功返回 true，否则返回 false。
#### `RateLimitedQueue::TryPopAt`（方法）

```cpp
bool TryPopAt(Int64 nowMs, String& out)
```

按调用方给定的时刻尝试取出一项。 这是**确定性测试入口**：生产代码请用 `TryPop` 或 `PopWait`，仅在单元测试里显式推进虚拟时钟时使用本方法， 以便断言"第 0 毫秒取到、第 1000 毫秒才能再取到"这类令牌行为。

- 参数 `nowMs`：虚拟当前时刻（毫秒），需单调不减才能正确补充令牌。
- 参数 `out`：成功时写入取出的元素。
- 返回：取出成功返回 true；队空或无令牌返回 false。
#### `RateLimitedQueue::PopWait`（方法）

```cpp
bool PopWait(String& out, Int64 timeoutMs)
```

取出一项，最多等待 毫秒。 队列为空时等待入队通知；有数据但令牌不足时等到下一个令牌可用 （两者同时受总超时约束）。 < 0 表示一直等， 0 表示只尝试一次。

- 参数 `out`：成功时写入取出的元素。
- 参数 `timeoutMs`：最长等待毫秒数；< 0 表示无限等待，0 表示不等待。
- 返回：取出成功返回 true；超时返回 false。
#### `RateLimitedQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前排队元素个数（线程安全快照）。

- 返回：队列长度。
#### `RateLimitedQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

队列是否为空（线程安全快照）。

- 返回：为空返回 true。
#### `RateLimitedQueue::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有排队元素。令牌账本保持原样，因此清空后仍需按速率重新积累令牌。

## ASL/Threading/RateLimiting.h

#### `RateLimitLease`（类型）

```cpp
class RateLimitLease {
```

类型 `RateLimitLease`：职责与用法见下列公开成员。

#### `RateLimitLease::~RateLimitLease`（方法）

```cpp
virtual ~RateLimitLease()
```

虚析构：派生租约在析构里归还名额，因此租约必须由智能指针或栈对象持有，不能只留裸指针。

#### `RateLimitLease::IsAcquired`（方法）

```cpp
virtual bool IsAcquired() const noexcept
```

是否真的拿到了许可

- 返回：true 表示许可已授予、调用方可以继续；false 表示被拒绝（配额不足、取消、队列满或限流器已释放）。
- 说明：无锁且 noexcept，可在任意线程反复调用；失败租约恒返回 false，成功租约恒返回 true，值在生命周期内不变。
#### `RateLimitLease::TryGetMetadata`（方法）

```cpp
virtual bool TryGetMetadata(const String& name, String& value) const
```

附加信息（例如拒绝原因、重试时间），没有则返回 false

- 参数 `name`：元数据键名，区分大小写；内置实现只识别 `Reason`。
- 参数 `value`：命中时写入元数据值；未命中时保持调用方传入的原值，不会被清空。
- 返回：true 表示该键存在且已写入 ；基类默认实现恒返回 false。
#### `RateLimitLease::MetadataNames`（方法）

```cpp
virtual Collections::List<String> MetadataNames() const
```

本租约提供哪些元数据键名，供上层枚举（例如日志里打印全部拒绝原因）。

- 返回：键名列表；基类默认返回空列表，失败租约返回只含 `Reason` 的列表。返回值按值传递，调用方可自由修改。
#### `RateLimiterStatistics`（类型）

```cpp
struct RateLimiterStatistics {
```

类型 `RateLimiterStatistics`：职责与用法见下列公开成员。

#### `RateLimiterStatistics::CurrentAvailablePermits`（字段）

```cpp
Int64 CurrentAvailablePermits
```

当前剩余可用许可数；含义随策略变化：并发=剩余名额，令牌桶=桶内令牌，固定窗口=窗口剩余，滑动窗口=总额度减已用。

#### `RateLimiterStatistics::CurrentQueuedCount`（字段）

```cpp
Int64 CurrentQueuedCount
```

当前排队等待的请求个数（快照值，读取后可能立刻变化）。

#### `RateLimiterStatistics::TotalSuccessfulLeases`（字段）

```cpp
Int64 TotalSuccessfulLeases
```

累计成功授予的租约次数；按"次"计，一次申请多个许可也只加 1。

#### `RateLimiterStatistics::TotalFailedLeases`（字段）

```cpp
Int64 TotalFailedLeases
```

累计因配额不足而被 TryAcquireCore 拒绝的次数；取消、队列满、释放不计入。

#### `RateLimiterStatistics::RateLimiterStatistics`（方法）

```cpp
RateLimiterStatistics() noexcept : CurrentAvailablePermits(0) , CurrentQueuedCount(0) , TotalSuccessfulLeases(0) , TotalFailedLeases(0)
```

全字段清零的默认构造，通常在 GetStatistics 里先造一份再逐字段填充。

#### `RateLimitClock`（别名）

```cpp
using RateLimitClock = std::chrono::steady_clock
```

单调时钟（不受系统时间调整影响）

#### `Now`（方法）

```cpp
inline RateLimitClock::time_point Now() noexcept
```

取单调时钟的当前时刻，用于计算补充周期与窗口推进。

- 返回：steady_clock 时间点；只能与本进程内其它时间点相减，不能换算成日历时间。
#### `ToNanoseconds`（方法）

```cpp
inline std::chrono::nanoseconds ToNanoseconds(Time::TimeSpan span) noexcept
```

把本库的 TimeSpan（100 ns 为 1 tick，与 .NET 一致）换算成 std::chrono::nanoseconds。

- 参数 `span`：时长，允许为 0 或负数；换算不做溢出检查，极端值会回绕。
- 返回：等价的纳秒时长，1 tick = 100 ns。
#### `FailedLease`（类型）

```cpp
class FailedLease final : public RateLimitLease {
```

已经放弃的许可：IsAcquired() 恒为 false

#### `FailedLease::FailedLease`（方法）

```cpp
FailedLease() : reason("Rate limit exceeded")
```

用内置原因 `Rate limit exceeded` 构造失败租约，供 Acquire 的快速失败路径使用。

#### `FailedLease::FailedLease`（方法）

```cpp
explicit FailedLease(const String& text) : reason(text)
```

用自定义原因构造失败租约，原因可通过 `Reason` 元数据读回，便于区分取消 / 队列满 / 已释放。

- 参数 `text`：拒绝原因文本；即使为空串，`Reason` 键依然存在（TryGetMetadata 返回 true）。
#### `FailedLease::IsAcquired`（方法）

```cpp
bool IsAcquired() const noexcept override
```

表示"没有拿到许可"：无归还动作，析构不触碰任何限流器状态。

- 返回：恒为 false。
#### `FailedLease::TryGetMetadata`（方法）

```cpp
bool TryGetMetadata(const String& name, String& value) const override
```

读取拒绝原因，键名固定为 `Reason`。

- 参数 `name`：键名；只有与 `Reason` 完全相等（区分大小写）才会命中。
- 参数 `value`：命中时写入原因文本；未命中时不动 。
- 返回：true 表示 name 为 `Reason`；其它键一律返回 false。
#### `FailedLease::MetadataNames`（方法）

```cpp
Collections::List<String> MetadataNames() const override
```

枚举元数据键，固定只有一个 `Reason`。

- 返回：每次调用新建的列表，调用方可自由修改而不影响租约。
#### `PermitLease`（类型）

```cpp
class PermitLease final : public RateLimitLease {
```

真正拿到许可的租约：析构时通过 release 回调归还名额

#### `PermitLease::PermitLease`（方法）

```cpp
PermitLease(Delegate<void(Int32)> releaseCallback, Int32 permits) : release(std::move(releaseCallback)) , permitCount(permits)
```

登记归还回调与许可个数；构造完成即视为"已持有许可"，析构时自动归还。

- 参数 `releaseCallback`：析构时调用的归还函数，参数为许可个数；空委托表示不归还（仅用于测试或永不过期的许可）。
- 参数 `permits`：占用的许可个数，通常 >= 1；<= 0 时析构不做任何事。
#### `PermitLease::~PermitLease`（方法）

```cpp
~PermitLease() override
```

析构时把 permitCount 个许可交还给限流器，这是许可归还的唯一时机（RAII）。

#### `PermitLease::PermitLease`（方法）

```cpp
PermitLease(const PermitLease&)
```

禁止拷贝：两份持有同一批许可会在析构时重复归还，破坏计数。

#### `PermitLease::operator`（方法）

```cpp
PermitLease& operator=(const PermitLease&)
```

禁止拷贝赋值：同样是为了避免重复归还与回调被覆盖。

#### `PermitLease::IsAcquired`（方法）

```cpp
bool IsAcquired() const noexcept override
```

成功租约的标识。

- 返回：恒为 true；租约一旦构造出来就代表许可已扣减。
#### `PermitLease::PermitCount`（方法）

```cpp
Int32 PermitCount() const noexcept
```

本租约占用的许可个数，用于统计或按份额归还。

- 返回：构造时传入的 permits 原值。
#### `MakeFailedLease`（方法）

```cpp
inline Memory::SharedPointer<RateLimitLease> MakeFailedLease(const String& reason)
```

构造一个带原因的失败租约，并包装成共享指针返回（内部 make_shared，一次分配）。

- 参数 `reason`：拒绝原因，写入租约的 `Reason` 元数据，例如 "Queue full" / "Canceled" / "Disposed"。
- 返回：新分配的失败租约，IsAcquired() 为 false；调用方无需手动释放。
#### `PendingRequest`（类型）

```cpp
struct PendingRequest {
```

排队中的一个请求

#### `PendingRequest::Permits`（字段）

```cpp
Int32 Permits
```

该请求申请的许可个数，兑现时原样传给 TryAcquireCore。

#### `PendingRequest::Canceled`（字段）

```cpp
bool Canceled
```

取消标记：由 CancellationToken 的回调置位，工作线程看到后以 "Canceled" 失败租约兑现。

#### `PendingRequest::Completion`（字段）

```cpp
TaskCompletionSource<Memory::SharedPointer<RateLimitLease>> Completion
```

完成源：工作线程通过它把租约（或失败租约）交给等待者，重复置结果会被忽略。

#### `PendingRequest::PendingRequest`（方法）

```cpp
explicit PendingRequest(Int32 permits) : Permits(permits) , Canceled(false)
```

创建排队请求：取消标记初始为 false，完成源保持默认构造状态。

- 参数 `permits`：申请的许可个数，队列不做合法性校验（由 TryAcquireCore 在兑现时校验）。
#### `RateLimiter`（类型）

```cpp
class RateLimiter {
```

类型 `RateLimiter`：职责与用法见下列公开成员。

#### `RateLimiter::~RateLimiter`（方法）

```cpp
virtual ~RateLimiter()
```

析构时调用 Dispose()：join 工作线程并把剩余排队请求以失败租约结束，避免线程泄漏。

#### `RateLimiter::RateLimiter`（方法）

```cpp
RateLimiter(const RateLimiter&)
```

禁止拷贝：内部持有线程、互斥量与条件变量，复制没有意义。

#### `RateLimiter::operator`（方法）

```cpp
RateLimiter& operator=(const RateLimiter&)
```

禁止拷贝赋值，理由同拷贝构造。

#### `RateLimiter::Acquire`（方法）

```cpp
Memory::SharedPointer<RateLimitLease> Acquire(Int32 permitCount = 1)
```

立即尝试，不排队：拿不到就返回 IsAcquired() == false 的租约

- 参数 `permitCount`：申请的许可个数，默认 1；非正值由各策略抛 ArgumentOutOfRangeException。
- 返回：成功时返回 PermitLease（IsAcquired() 为 true，析构即归还）； 失败时返回带 `Rate limit exceeded` 原因的失败租约。永不返回空指针。
- 说明：单次尝试，不做等待与重试；需要排队请用 AcquireAsync。限流器已释放时抛 ObjectDisposedException。
#### `RateLimiter::AttemptAcquire`（方法）

```cpp
Memory::SharedPointer<RateLimitLease> AttemptAcquire(Int32 permitCount = 1)
```

与 Acquire 同义（.NET 里 AttemptAcquire 强调的是"不等待"）

- 参数 `permitCount`：申请的许可个数，默认 1。
- 返回：与 `Acquire(permitCount)` 完全相同的租约（成功或失败）。
#### `RateLimiter::AcquireAsync`（方法）

```cpp
Task<Memory::SharedPointer<RateLimitLease>> AcquireAsync( Int32 permitCount = 1, CancellationToken token = CancellationToken())
```

排队等待许可；返回的 Task 完成时给出租约（取消时给出失败租约）

- 参数 `permitCount`：申请的许可个数，默认 1；非正值在真正尝试时抛 ArgumentOutOfRangeException。
- 参数 `token`：取消令牌；已取消则立即返回原因为 `Canceled` 的失败租约，排队中被取消则在轮到时以同样原因兑现。
- 返回：可能已完成的 Task；结果为租约（IsAcquired() 指示成功与否），失败原因可能是 `Canceled`、`Queue full` 或 `Rate limit exceeded`，永不返回空指针。
- 说明：此刻就能拿到许可时不入队，直接返回已完成的 Task。 队列长度达到 QueueLimit（> 0）时立即以 "Queue full" 失败，调用方不会被阻塞。 取消只置位标记、由工作线程回收，避免跨线程删除正在被使用的队列元素；因此取消到兑现之间有一个轮询周期的延迟。
#### `RateLimiter::WaitAndAcquireAsync`（方法）

```cpp
Task<Memory::SharedPointer<RateLimitLease>> WaitAndAcquireAsync( Int32 permitCount = 1, CancellationToken token = CancellationToken())
```

语义等同于 AcquireAsync（本库不区分同步/异步两条路径）

- 参数 `permitCount`：申请的许可个数，默认 1。
- 参数 `token`：取消令牌，语义与 AcquireAsync 相同。
- 返回：与 `AcquireAsync(permitCount, token)` 相同的 Task。
#### `RateLimiter::GetStatistics`（方法）

```cpp
virtual RateLimiterStatistics GetStatistics() const
```

取统计快照；基类只填排队数，各策略覆盖后补充许可数与成功/失败计数。

- 返回：新建的统计结构，各字段为加锁读取的瞬时值，彼此之间不保证严格一致。
#### `RateLimiter::Dispose`（方法）

```cpp
void Dispose()
```

释放内部线程与排队请求（之后调用 Acquire 会抛 ObjectDisposedException）

- 说明：幂等：已释放时直接返回。顺序为置 stopping → 唤醒并 join 工作线程 → 剩余请求以 "Disposed" 失败租约兑现。 之后不会再新建工作线程。注意不可在工作线程的回调里调用本函数（join 自己 → 死锁）。
#### `ConcurrencyLimiterOptions`（类型）

```cpp
struct ConcurrencyLimiterOptions {
```

类型 `ConcurrencyLimiterOptions`：职责与用法见下列公开成员。

#### `ConcurrencyLimiterOptions::PermitLimit`（字段）

```cpp
Int32 PermitLimit
```

同时允许持有的许可总数（并发度上限），必须 >= 1。

#### `ConcurrencyLimiterOptions::QueueLimit`（字段）

```cpp
SizeType QueueLimit
```

排队上限，单位是个；0 表示不限。

#### `ConcurrencyLimiterOptions::ConcurrencyLimiterOptions`（方法）

```cpp
explicit ConcurrencyLimiterOptions(Int32 permitLimit = 1, SizeType queueLimit = 0) noexcept : PermitLimit(permitLimit) , QueueLimit(queueLimit)
```

构造选项，两个字段都带默认值（1 个许可、不排队）。

- 参数 `permitLimit`：同时允许的最大许可数；真正校验发生在 ConcurrencyLimiter 构造时（<= 0 抛异常）。
- 参数 `queueLimit`：排队上限，0 表示不限。
#### `ConcurrencyLimiter`（类型）

```cpp
class ConcurrencyLimiter final : public RateLimiter {
```

类型 `ConcurrencyLimiter`：职责与用法见下列公开成员。

#### `ConcurrencyLimiter::ConcurrencyLimiter`（方法）

```cpp
explicit ConcurrencyLimiter(const ConcurrencyLimiterOptions& options) : RateLimiter(options.QueueLimit) , state(Memory::MakeShared<State>())
```

按选项创建并发限流器：许可池初始为满（PermitLimit 个），计数清零。

- 参数 `options`：选项；`PermitLimit <= 0` 时抛 ArgumentOutOfRangeException，QueueLimit 原样透传。
#### `ConcurrencyLimiter::ConcurrencyLimiter`（方法）

```cpp
explicit ConcurrencyLimiter(Int32 permitLimit, SizeType queueLimit = 0) : ConcurrencyLimiter(ConcurrencyLimiterOptions(permitLimit, queueLimit))
```

便捷构造：直接给出许可上限与排队上限，等价于先造 options 再委托。

- 参数 `permitLimit`：同时允许的最大许可数，必须 > 0，否则抛 ArgumentOutOfRangeException。
- 参数 `queueLimit`：排队上限，0 表示不限。
#### `ConcurrencyLimiter::PermitLimit`（方法）

```cpp
Int32 PermitLimit() const noexcept
```

许可上限（即最大并发度）。

- 返回：构造时指定的 PermitLimit，之后不变；无锁读取。
#### `ConcurrencyLimiter::GetStatistics`（方法）

```cpp
RateLimiterStatistics GetStatistics() const override
```

取并发限流器的统计快照（基类排队数 + 剩余许可 + 成功/失败计数）。

- 返回：各字段在同一把状态锁内读取，因此相互一致；排队数仍来自独立的队列锁。
#### `TokenBucketRateLimiterOptions`（类型）

```cpp
struct TokenBucketRateLimiterOptions {
```

类型 `TokenBucketRateLimiterOptions`：职责与用法见下列公开成员。

#### `TokenBucketRateLimiterOptions::TokenLimit`（字段）

```cpp
Int32 TokenLimit
```

桶容量上限，同时也是初始令牌数；必须 > 0。

#### `TokenBucketRateLimiterOptions::TokensPerPeriod`（字段）

```cpp
Int32 TokensPerPeriod
```

每个补充周期新增的令牌数；必须 > 0。

#### `TokenBucketRateLimiterOptions::ReplenishmentPeriod`（字段）

```cpp
Time::TimeSpan ReplenishmentPeriod
```

补充周期；构造选项时 <= 0 会被替换成 1 秒，避免除零与无意义的无限补充。

#### `TokenBucketRateLimiterOptions::QueueLimit`（字段）

```cpp
SizeType QueueLimit
```

排队上限，0 表示不限。

#### `TokenBucketRateLimiterOptions::AutoReplenishment`（字段）

```cpp
bool AutoReplenishment
```

是否按时间自动补充令牌；false 时由调用方按自己的节奏调 Replenish()。

#### `TokenBucketRateLimiterOptions::TokenBucketRateLimiterOptions`（方法）

```cpp
explicit TokenBucketRateLimiterOptions(Int32 tokenLimit = 1, Int32 tokensPerPeriod = 1, Time::TimeSpan replenishmentPeriod = Time::TimeSpan(), SizeType queueLimit = 0, bool autoReplenishment = true) noexcept : TokenLimit(tokenLimit) , TokensPerPeriod(tokensPerPeriod) , ReplenishmentPeriod(repleni...
```

构造令牌桶选项；周期非正时兜底为 1 秒，其余参数原样保存（合法性在限流器构造时校验）。

- 参数 `tokenLimit`：桶容量与初始令牌数，默认 1。
- 参数 `tokensPerPeriod`：每周期补充的令牌数，默认 1。
- 参数 `replenishmentPeriod`：补充周期；为 0 或负数时改用 1 秒。
- 参数 `queueLimit`：排队上限，0 表示不限。
- 参数 `autoReplenishment`：true（默认）按时间自动补充。
#### `TokenBucketRateLimiter`（类型）

```cpp
class TokenBucketRateLimiter final : public RateLimiter {
```

类型 `TokenBucketRateLimiter`：职责与用法见下列公开成员。

#### `TokenBucketRateLimiter::TokenBucketRateLimiter`（方法）

```cpp
explicit TokenBucketRateLimiter(const TokenBucketRateLimiterOptions& options) : RateLimiter(options.QueueLimit) , state(Memory::MakeShared<State>())
```

按选项创建令牌桶：桶初始为满（TokenLimit 个令牌），补充基线时刻取构造时刻。

- 参数 `options`：选项；TokenLimit 或 TokensPerPeriod 非正时抛 ArgumentOutOfRangeException，周期已在选项构造里兜底。
#### `TokenBucketRateLimiter::TokenBucketRateLimiter`（方法）

```cpp
TokenBucketRateLimiter(Int32 tokenLimit, Int32 tokensPerPeriod, Time::TimeSpan period) : TokenBucketRateLimiter(TokenBucketRateLimiterOptions(tokenLimit, tokensPerPeriod, period))
```

便捷构造：直接给出桶容量、每周期补充量与周期，等价于先造 options 再委托。

- 参数 `tokenLimit`：桶容量与初始令牌数，必须 > 0。
- 参数 `tokensPerPeriod`：每周期补充量，必须 > 0。
- 参数 `period`：补充周期；非正值由选项构造函数替换为 1 秒。
#### `TokenBucketRateLimiter::Replenish`（方法）

```cpp
void Replenish()
```

手动补充：AutoReplenishment = false 时由调用方按自己的节奏调用， 每次补 TokensPerPeriod 个令牌（不超过桶容量）

- 说明：线程安全（内部加锁），补充后唤醒排队线程；与自动补充互不干扰——AutoReplenishment 为 true 时调用它同样有效。 每次调用只加一份 TokensPerPeriod，不按经过的时间折算（要按时间折算就依赖自动补充）。
#### `TokenBucketRateLimiter::GetStatistics`（方法）

```cpp
RateLimiterStatistics GetStatistics() const override
```

取令牌桶统计快照。

- 返回：CurrentAvailablePermits 为桶内令牌数，但不会触发惰性补充，因此可能比"此刻真实可用"偏少。
#### `FixedWindowRateLimiterOptions`（类型）

```cpp
struct FixedWindowRateLimiterOptions {
```

类型 `FixedWindowRateLimiterOptions`：职责与用法见下列公开成员。

#### `FixedWindowRateLimiterOptions::PermitLimit`（字段）

```cpp
Int32 PermitLimit
```

每个固定窗口内允许的许可数；必须 > 0。

#### `FixedWindowRateLimiterOptions::Window`（字段）

```cpp
Time::TimeSpan Window
```

窗口长度；构造选项时 <= 0 会被替换成 1 分钟。

#### `FixedWindowRateLimiterOptions::QueueLimit`（字段）

```cpp
SizeType QueueLimit
```

排队上限，0 表示不限。

#### `FixedWindowRateLimiterOptions::AutoReplenishment`（字段）

```cpp
bool AutoReplenishment
```

是否按时间自动推进窗口；false 时需调用 AdvanceWindow() 手动清零。

#### `FixedWindowRateLimiterOptions::FixedWindowRateLimiterOptions`（方法）

```cpp
explicit FixedWindowRateLimiterOptions(Int32 permitLimit = 1, Time::TimeSpan window = Time::TimeSpan(), SizeType queueLimit = 0, bool autoReplenishment = true) noexcept : PermitLimit(permitLimit) , Window(window.Ticks() > 0 ? window : Time::TimeSpan::FromMinutes(1)) , QueueLimit(queueLimit) , Aut...
```

构造固定窗口选项；窗口非正时兜底为 1 分钟，其余参数原样保存。

- 参数 `permitLimit`：每个窗口内的许可数，默认 1。
- 参数 `window`：窗口长度；为 0 或负数时改用 1 分钟。
- 参数 `queueLimit`：排队上限，0 表示不限。
- 参数 `autoReplenishment`：true（默认）按时间自动推进窗口。
#### `FixedWindowRateLimiter`（类型）

```cpp
class FixedWindowRateLimiter final : public RateLimiter {
```

类型 `FixedWindowRateLimiter`：职责与用法见下列公开成员。

#### `FixedWindowRateLimiter::FixedWindowRateLimiter`（方法）

```cpp
explicit FixedWindowRateLimiter(const FixedWindowRateLimiterOptions& options) : RateLimiter(options.QueueLimit) , state(Memory::MakeShared<State>())
```

按选项创建固定窗口限流器：窗口从构造时刻开始计时，配额初始为满。

- 参数 `options`：选项；PermitLimit 非正时抛 ArgumentOutOfRangeException，窗口长度已在选项构造里兜底。
#### `FixedWindowRateLimiter::FixedWindowRateLimiter`（方法）

```cpp
FixedWindowRateLimiter(Int32 permitLimit, Time::TimeSpan window) : FixedWindowRateLimiter(FixedWindowRateLimiterOptions(permitLimit, window))
```

便捷构造：直接给出每窗口配额与窗口长度，等价于先造 options 再委托。

- 参数 `permitLimit`：每窗口许可数，必须 > 0。
- 参数 `window`：窗口长度；非正值由选项构造函数替换为 1 分钟。
#### `FixedWindowRateLimiter::AdvanceWindow`（方法）

```cpp
void AdvanceWindow()
```

手动推进窗口：AutoReplenishment = false 时由调用方驱动

- 说明：线程安全；把剩余配额重置为 PermitLimit、窗口起点设为当前时刻，并唤醒排队线程。无条件执行，不判断是否真的跨界。
#### `FixedWindowRateLimiter::GetStatistics`（方法）

```cpp
RateLimiterStatistics GetStatistics() const override
```

取固定窗口统计快照。

- 返回：CurrentAvailablePermits 为窗口内剩余配额；已跨界但尚未被获取路径推进时，它仍是旧窗口的值。
#### `SlidingWindowRateLimiterOptions`（类型）

```cpp
struct SlidingWindowRateLimiterOptions {
```

类型 `SlidingWindowRateLimiterOptions`：职责与用法见下列公开成员。

#### `SlidingWindowRateLimiterOptions::PermitLimit`（字段）

```cpp
Int32 PermitLimit
```

整个窗口（所有段合计）允许的许可数；必须 > 0。

#### `SlidingWindowRateLimiterOptions::Window`（字段）

```cpp
Time::TimeSpan Window
```

窗口总长度；构造选项时 <= 0 会被替换成 1 分钟。

#### `SlidingWindowRateLimiterOptions::SegmentsPerWindow`（字段）

```cpp
Int32 SegmentsPerWindow
```

窗口划分的段数；必须 > 0，每段时长 = Window / SegmentsPerWindow，段越多越平滑但状态越大。

#### `SlidingWindowRateLimiterOptions::QueueLimit`（字段）

```cpp
SizeType QueueLimit
```

排队上限，0 表示不限。

#### `SlidingWindowRateLimiterOptions::AutoReplenishment`（字段）

```cpp
bool AutoReplenishment
```

是否按时间自动滑动；false 时窗口不会前进（需外部驱动，当前无公开的推进接口）。

#### `SlidingWindowRateLimiterOptions::SlidingWindowRateLimiterOptions`（方法）

```cpp
explicit SlidingWindowRateLimiterOptions(Int32 permitLimit = 1, Time::TimeSpan window = Time::TimeSpan(), Int32 segmentsPerWindow = 2, SizeType queueLimit = 0, bool autoReplenishment = true) noexcept : PermitLimit(permitLimit) , Window(window.Ticks() > 0 ? window : Time::TimeSpan::FromMinutes(1))...
```

构造滑动窗口选项；窗口非正时兜底为 1 分钟，段数原样保存（合法性在限流器构造时校验）。

- 参数 `permitLimit`：整窗口许可总数，默认 1。
- 参数 `window`：窗口总长度；为 0 或负数时改用 1 分钟。
- 参数 `segmentsPerWindow`：段数，默认 2；必须 > 0。
- 参数 `queueLimit`：排队上限，0 表示不限。
- 参数 `autoReplenishment`：true（默认）按时间自动滑动。
#### `SlidingWindowRateLimiter`（类型）

```cpp
class SlidingWindowRateLimiter final : public RateLimiter {
```

滑动窗口：把窗口切成 N 段，每段到期后归还该段的配额

#### `SlidingWindowRateLimiter::SlidingWindowRateLimiter`（方法）

```cpp
explicit SlidingWindowRateLimiter(const SlidingWindowRateLimiterOptions& options) : RateLimiter(options.QueueLimit) , state(Memory::MakeShared<State>())
```

按选项创建滑动窗口限流器：段数组全零（配额满），当前段从构造时刻开始。

- 参数 `options`：选项；PermitLimit 或 SegmentsPerWindow 非正时抛 ArgumentOutOfRangeException。
#### `SlidingWindowRateLimiter::SlidingWindowRateLimiter`（方法）

```cpp
SlidingWindowRateLimiter(Int32 permitLimit, Time::TimeSpan window, Int32 segments = 2) : SlidingWindowRateLimiter(SlidingWindowRateLimiterOptions(permitLimit, window, segments))
```

便捷构造：直接给出整窗口配额、窗口长度与段数，等价于先造 options 再委托。

- 参数 `permitLimit`：整窗口许可总数，必须 > 0。
- 参数 `window`：窗口总长度；非正值由选项构造函数替换为 1 分钟。
- 参数 `segments`：段数，默认 2；必须 > 0，否则构造时抛 ArgumentOutOfRangeException。
#### `SlidingWindowRateLimiter::GetStatistics`（方法）

```cpp
RateLimiterStatistics GetStatistics() const override
```

取滑动窗口统计快照。

- 返回：CurrentAvailablePermits 为各段配额之和的余额；读取时不推进段，因此可能比"此刻真实可用"偏少。
## ASL/Threading/ResiliencePatterns.h

#### `CircuitState`（类型）

```cpp
enum class CircuitState : Int32 {
```

熔断器状态。

#### `Closed`（枚举值）

```cpp
Closed = 0
```

闭合（正常）。

#### `Open`（枚举值）

```cpp
Open = 1
```

断开（快速失败）。

#### `HalfOpen`（枚举值）

```cpp
HalfOpen = 2
```

半开（试探）。

#### `CircuitBreaker`（类型）

```cpp
class CircuitBreaker final {
```

熔断器。

#### `CircuitBreaker::CircuitBreaker`（方法）

```cpp
explicit CircuitBreaker(Int32 failureThreshold) : threshold_(failureThreshold < 1 ? 1 : failureThreshold)
```

构造熔断器。

- 参数 `failureThreshold`：失败阈值。
#### `CircuitBreaker::OnSuccess`（方法）

```cpp
CircuitState OnSuccess()
```

记录成功。

- 返回：更新后的状态。
#### `CircuitBreaker::OnFailure`（方法）

```cpp
CircuitState OnFailure()
```

记录失败。

- 返回：更新后的状态。
#### `CircuitBreaker::TryHalfOpen`（方法）

```cpp
CircuitState TryHalfOpen()
```

尝试进入半开（仅在断开时有效）。

- 返回：更新后的状态。
#### `CircuitBreaker::State`（方法）

```cpp
CircuitState State() const noexcept
```

当前状态。

#### `CircuitBreaker::Failures`（方法）

```cpp
Int32 Failures() const noexcept
```

连续失败数。

#### `Debouncer`（类型）

```cpp
class Debouncer final {
```

防抖器。

#### `Debouncer::Debouncer`（方法）

```cpp
explicit Debouncer(Int64 delayMilliseconds) : delayMilliseconds_(delayMilliseconds < 1 ? 1 : delayMilliseconds)
```

构造防抖器。

- 参数 `delayMilliseconds`：静默延迟。
#### `Debouncer::Event`（方法）

```cpp
bool Event(Int64 nowMilliseconds)
```

记录一次事件。

- 参数 `nowMilliseconds`：当前时间。
- 返回：若此前有待触发事件且已静默够久，返回 true（表示上一次被"冲掉"并触发）。
#### `Debouncer::Flush`（方法）

```cpp
bool Flush()
```

强制冲刷（返回是否有待触发事件）。

- 返回：有待触发返回 true，并清除。
#### `Debouncer::Pending`（方法）

```cpp
bool Pending() const noexcept
```

是否有待触发事件。

#### `Throttler`（类型）

```cpp
class Throttler final {
```

节流器。

#### `Throttler::Throttler`（方法）

```cpp
explicit Throttler(Int64 intervalMilliseconds) : intervalMilliseconds_(intervalMilliseconds < 1 ? 1 : intervalMilliseconds)
```

构造节流器。

- 参数 `intervalMilliseconds`：最小间隔。
#### `Throttler::TryAcquire`（方法）

```cpp
bool TryAcquire(Int64 nowMilliseconds)
```

尝试放行。

- 参数 `nowMilliseconds`：当前时间。
- 返回：放行返回 true。
## ASL/Threading/Slim.h

#### `WaitHandle`（类型）

```cpp
class WaitHandle {
```

类型 `WaitHandle`：职责与用法见下列公开成员。

#### `WaitHandle::Infinite`（字段）

```cpp
static constexpr Int32 Infinite = -1
```

无限等待（对应 .NET WaitHandle.Infinite）

#### `WaitHandle::WaitTimeout`（字段）

```cpp
static constexpr Int32 WaitTimeout = 258
```

WaitAny 因超时返回的值

#### `WaitHandle::~WaitHandle`（方法）

```cpp
virtual ~WaitHandle()
```

提供 `~WaitHandle` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WaitHandle::WaitHandle`（方法）

```cpp
WaitHandle(const WaitHandle&)
```

构造 `WaitHandle`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const WaitHandle&`。
#### `WaitHandle::operator`（方法）

```cpp
WaitHandle& operator=(const WaitHandle&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `WaitHandle::WaitOne`（方法）

```cpp
virtual bool WaitOne()
```

无限等待

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WaitHandle::WaitOne`（方法）

```cpp
virtual bool WaitOne(Int32 millisecondsTimeout)
```

带毫秒超时：-1 无限、0 只探测

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WaitHandle::WaitOne`（方法）

```cpp
bool WaitOne(const Time::TimeSpan& timeout)
```

提供 `WaitOne` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WaitDeadline`（方法）

```cpp
inline std::chrono::steady_clock::time_point WaitDeadline( Int32 millisecondsTimeout) noexcept
```

把毫秒超时换算成截止时刻

#### `ValidateTimeout`（方法）

```cpp
inline void ValidateTimeout(Int32 millisecondsTimeout)
```

校验输入是否满足 `ValidateTimeout` 描述的约束。

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventWaitHandle`（类型）

```cpp
class EventWaitHandle : public WaitHandle {
```

类型 `EventWaitHandle`：职责与用法见下列公开成员。

#### `EventWaitHandle::EventWaitHandle`（方法）

```cpp
explicit EventWaitHandle(bool initialState = false, bool manual = true) : signaled(initialState) , manualReset(manual)
```

提供 `EventWaitHandle` 相关的功能；具体语义见实现。

- 参数 `initialState`：其类型与用途由方法签名决定。
- 参数 `manual`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventWaitHandle::Set`（方法）

```cpp
void Set() noexcept
```

设置 `Set` 对应的值；校验与副作用见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventWaitHandle::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventWaitHandle::IsSet`（方法）

```cpp
bool IsSet() const noexcept
```

判断 `IsSet` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `EventWaitHandle::WaitOne`（方法）

```cpp
bool WaitOne() override
```

提供 `WaitOne` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventWaitHandle::WaitOne`（方法）

```cpp
bool WaitOne(Int32 millisecondsTimeout) override
```

提供 `WaitOne` 相关的功能；具体语义见实现。

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EventWaitHandle::WaitAny`（方法）

```cpp
static Int32 WaitAny(WaitHandle* const* handles, SizeType count, Int32 millisecondsTimeout = Infinite)
```

等待任意一个句柄；返回被置位的下标，超时返回 WaitTimeout

#### `EventWaitHandle::WaitAll`（方法）

```cpp
static bool WaitAll(WaitHandle* const* handles, SizeType count, Int32 millisecondsTimeout = Infinite)
```

等待全部句柄

#### `ManualResetEventSlim`（类型）

```cpp
class ManualResetEventSlim {
```

类型 `ManualResetEventSlim`：职责与用法见下列公开成员。

#### `ManualResetEventSlim::ManualResetEventSlim`（方法）

```cpp
explicit ManualResetEventSlim(bool initialState = false) noexcept : signaled(initialState)
```

提供 `ManualResetEventSlim` 相关的功能；具体语义见实现。

- 参数 `initialState`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEventSlim::ManualResetEventSlim`（方法）

```cpp
ManualResetEventSlim(const ManualResetEventSlim&)
```

构造 `ManualResetEventSlim`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ManualResetEventSlim&`。
#### `ManualResetEventSlim::operator`（方法）

```cpp
ManualResetEventSlim& operator=(const ManualResetEventSlim&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ManualResetEventSlim::Set`（方法）

```cpp
void Set() noexcept
```

设置 `Set` 对应的值；校验与副作用见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEventSlim::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEventSlim::IsSet`（方法）

```cpp
bool IsSet() const noexcept
```

判断 `IsSet` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ManualResetEventSlim::Wait`（方法）

```cpp
void Wait()
```

提供 `Wait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEventSlim::Wait`（方法）

```cpp
bool Wait(Int32 millisecondsTimeout)
```

返回 false 表示超时

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEventSlim::Wait`（方法）

```cpp
bool Wait(const Time::TimeSpan& timeout)
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SemaphoreSlim`（类型）

```cpp
class SemaphoreSlim {
```

类型 `SemaphoreSlim`：职责与用法见下列公开成员。

#### `SemaphoreSlim::SemaphoreSlim`（方法）

```cpp
explicit SemaphoreSlim(Int32 initialCount, Int32 maxCount = 0x7FFFFFFF) : currentCount(initialCount) , maximumCount(maxCount)
```

提供 `SemaphoreSlim` 相关的功能；具体语义见实现。

- 参数 `initialCount`：其类型与用途由方法签名决定。
- 参数 `maxCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SemaphoreSlim::SemaphoreSlim`（方法）

```cpp
SemaphoreSlim(const SemaphoreSlim&)
```

构造 `SemaphoreSlim`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SemaphoreSlim&`。
#### `SemaphoreSlim::operator`（方法）

```cpp
SemaphoreSlim& operator=(const SemaphoreSlim&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SemaphoreSlim::CurrentCount`（方法）

```cpp
Int32 CurrentCount() const
```

提供 `CurrentCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SemaphoreSlim::Wait`（方法）

```cpp
void Wait()
```

提供 `Wait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SemaphoreSlim::Wait`（方法）

```cpp
bool Wait(Int32 millisecondsTimeout)
```

返回 false 表示超时

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SemaphoreSlim::Wait`（方法）

```cpp
bool Wait(const Time::TimeSpan& timeout)
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SemaphoreSlim::Release`（方法）

```cpp
Int32 Release(Int32 releaseCount = 1)
```

释放（计数加一，可一次加多个）；返回释放后的计数

- 参数 `releaseCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor`（类型）

```cpp
class Monitor {
```

类型 `Monitor`：职责与用法见下列公开成员。

#### `Monitor::Monitor`（方法）

```cpp
Monitor()
```

提供 `Monitor` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::Monitor`（方法）

```cpp
Monitor(const Monitor&)
```

构造 `Monitor`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Monitor&`。
#### `Monitor::operator`（方法）

```cpp
Monitor& operator=(const Monitor&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Monitor::Enter`（方法）

```cpp
void Enter()
```

提供 `Enter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::TryEnter`（方法）

```cpp
bool TryEnter()
```

尝试完成 `TryEnter` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Monitor::TryEnter`（方法）

```cpp
bool TryEnter(Int32 millisecondsTimeout)
```

尝试完成 `TryEnter` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Monitor::Exit`（方法）

```cpp
void Exit()
```

提供 `Exit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::Wait`（方法）

```cpp
bool Wait(Int32 millisecondsTimeout = WaitHandle::Infinite)
```

释放锁并等待 Pulse；返回 false 表示超时（返回时锁已重新持有）

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::Wait`（方法）

```cpp
bool Wait(const Time::TimeSpan& timeout)
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::Pulse`（方法）

```cpp
void Pulse()
```

唤醒一个等待者（无等待者时是空操作）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::PulseAll`（方法）

```cpp
void PulseAll()
```

唤醒全部等待者

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::Scope`（类型）

```cpp
class Scope {
```

RAII 作用域（相当于 C# 的 lock (monitor) { ... }）

#### `Monitor::Scope::Scope`（方法）

```cpp
explicit Scope(Monitor& monitor) : target(&monitor)
```

提供 `Scope` 相关的功能；具体语义见实现。

- 参数 `monitor`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::Scope::Scope`（方法）

```cpp
Scope(const Scope&)
```

函数 `Scope`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Scope&`。
- 返回：操作结果。
#### `Monitor::Scope::operator`（方法）

```cpp
Scope& operator=(const Scope&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Monitor::Scope::~Scope`（方法）

```cpp
~Scope()
```

提供 `~Scope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Monitor::EnterScope`（方法）

```cpp
Scope EnterScope()
```

提供 `EnterScope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LockRecursionPolicy`（类型）

```cpp
enum class LockRecursionPolicy : UInt8 {
```

类型 `LockRecursionPolicy`：职责与用法见下列公开成员。

#### `NoRecursion`（枚举值）

```cpp
NoRecursion = 0
```

枚举值 `NoRecursion`。

#### `SupportsRecursion`（枚举值）

```cpp
SupportsRecursion = 1
```

枚举值 `SupportsRecursion`。

#### `ReaderWriterLockSlim`（类型）

```cpp
class ReaderWriterLockSlim {
```

类型 `ReaderWriterLockSlim`：职责与用法见下列公开成员。

#### `ReaderWriterLockSlim::ReaderWriterLockSlim`（方法）

```cpp
explicit ReaderWriterLockSlim( LockRecursionPolicy recursionPolicy = LockRecursionPolicy::NoRecursion) : policy(recursionPolicy)
```

构造 `ReaderWriterLockSlim`：按参数初始化实例。

- 参数 `recursionPolicy`：输入参数 `recursionPolicy`。
#### `ReaderWriterLockSlim::ReaderWriterLockSlim`（方法）

```cpp
ReaderWriterLockSlim(const ReaderWriterLockSlim&)
```

构造 `ReaderWriterLockSlim`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ReaderWriterLockSlim&`。
#### `ReaderWriterLockSlim::operator`（方法）

```cpp
ReaderWriterLockSlim& operator=(const ReaderWriterLockSlim&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ReaderWriterLockSlim::RecursionPolicy`（方法）

```cpp
LockRecursionPolicy RecursionPolicy() const noexcept
```

提供 `RecursionPolicy` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::IsReadLockHeld`（方法）

```cpp
bool IsReadLockHeld() const
```

判断 `IsReadLockHeld` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ReaderWriterLockSlim::IsWriteLockHeld`（方法）

```cpp
bool IsWriteLockHeld() const
```

判断 `IsWriteLockHeld` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ReaderWriterLockSlim::IsUpgradeableReadLockHeld`（方法）

```cpp
bool IsUpgradeableReadLockHeld() const
```

判断 `IsUpgradeableReadLockHeld` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ReaderWriterLockSlim::CurrentReadCount`（方法）

```cpp
Int32 CurrentReadCount() const
```

提供 `CurrentReadCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::WaitingReadCount`（方法）

```cpp
Int32 WaitingReadCount() const
```

提供 `WaitingReadCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::WaitingWriteCount`（方法）

```cpp
Int32 WaitingWriteCount() const
```

提供 `WaitingWriteCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::EnterReadLock`（方法）

```cpp
void EnterReadLock()
```

提供 `EnterReadLock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::TryEnterReadLock`（方法）

```cpp
bool TryEnterReadLock(Int32 millisecondsTimeout)
```

尝试完成 `TryEnterReadLock` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ReaderWriterLockSlim::ExitReadLock`（方法）

```cpp
void ExitReadLock()
```

提供 `ExitReadLock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::EnterWriteLock`（方法）

```cpp
void EnterWriteLock()
```

提供 `EnterWriteLock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::TryEnterWriteLock`（方法）

```cpp
bool TryEnterWriteLock(Int32 millisecondsTimeout)
```

尝试完成 `TryEnterWriteLock` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ReaderWriterLockSlim::ExitWriteLock`（方法）

```cpp
void ExitWriteLock()
```

提供 `ExitWriteLock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::EnterUpgradeableReadLock`（方法）

```cpp
void EnterUpgradeableReadLock()
```

提供 `EnterUpgradeableReadLock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReaderWriterLockSlim::TryEnterUpgradeableReadLock`（方法）

```cpp
bool TryEnterUpgradeableReadLock(Int32 millisecondsTimeout)
```

尝试完成 `TryEnterUpgradeableReadLock` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ReaderWriterLockSlim::ExitUpgradeableReadLock`（方法）

```cpp
void ExitUpgradeableReadLock()
```

提供 `ExitUpgradeableReadLock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/SpinLock.h

#### `SynchronizationLockException`（类型）

```cpp
class SynchronizationLockException : public Runtime::SystemException {
```

类型 `SynchronizationLockException`：职责与用法见下列公开成员。

#### `SynchronizationLockException::SynchronizationLockException`（方法）

```cpp
SynchronizationLockException() noexcept : Runtime::SystemException(String("Object synchronization method was called from an " "unsynchronized block of code."))
```

提供 `SynchronizationLockException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SynchronizationLockException::SynchronizationLockException`（方法）

```cpp
explicit SynchronizationLockException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `SynchronizationLockException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LockRecursionException`（类型）

```cpp
class LockRecursionException : public Runtime::SystemException {
```

类型 `LockRecursionException`：职责与用法见下列公开成员。

#### `LockRecursionException::LockRecursionException`（方法）

```cpp
LockRecursionException() noexcept : Runtime::SystemException(String("Recursive acquisition of a lock caused a deadlock."))
```

提供 `LockRecursionException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LockRecursionException::LockRecursionException`（方法）

```cpp
explicit LockRecursionException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `LockRecursionException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuPause`（方法）

```cpp
inline void CpuPause() noexcept
```

CPU 忙等提示：超线程上能让出执行资源，比空转快

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinPauseFor`（方法）

```cpp
inline void SpinPauseFor(Int32 iterations) noexcept
```

连打 iterations 条暂停指令（对应 .NET 的 Thread.SpinWait(iterations)）

- 参数 `iterations`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CurrentThreadToken`（方法）

```cpp
inline Int32 CurrentThreadToken() noexcept
```

稳定的“每线程唯一”令牌（非 0），用作自旋锁的持有者标识。 不用 OS 线程 id：跨平台取法不统一，而 std::thread::id 的哈希 只保证“相等则相同”，不保证不碰撞。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinYieldThreshold`（方法）

```cpp
inline Int32 SpinYieldThreshold() noexcept
```

何时该从“空转”切换到“让出时间片”

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinSleepEvery`（字段）

```cpp
inline constexpr Int32 SpinSleepEvery = 20
```

保存 `SpinSleepEvery` 的状态；类型与取值范围见声明。

#### `SpinWait`（类型）

```cpp
class SpinWait {
```

类型 `SpinWait`：职责与用法见下列公开成员。

#### `SpinWait::SpinWait`（方法）

```cpp
SpinWait() noexcept : spinCount(0)
```

提供 `SpinWait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::Count`（方法）

```cpp
Int32 Count() const noexcept
```

已经 SpinOnce 过的次数（到 Int32Max 后不再增长，与 .NET 相同）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::NextSpinWillYield`（方法）

```cpp
bool NextSpinWillYield() const noexcept
```

下一次 SpinOnce 是否会真正让出 CPU（而不是只打 PAUSE）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::SpinOnce`（方法）

```cpp
void SpinOnce() noexcept
```

退避一次。调用方在一个 while 循环里反复调用它。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::SpinUntil`（方法）

```cpp
static void SpinUntil(TPredicate predicate)
```

一直等到条件成立（无超时）

- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::SpinUntil`（方法）

```cpp
static bool SpinUntil(TPredicate predicate, Int32 millisecondsTimeout)
```

带毫秒超时：-1 无限等待，0 只试一次

- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::SpinUntil`（方法）

```cpp
static bool SpinUntil(TPredicate predicate, const Time::TimeSpan& timeout)
```

带 TimeSpan 超时（-1ms 无限等待）

- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::Yield`（方法）

```cpp
static void Yield() noexcept
```

让出当前时间片（对应 .NET SpinWait.Yield）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinWait::Sleep`（方法）

```cpp
static void Sleep(Int32 millisecondsTimeout)
```

睡眠若干毫秒（对应 .NET SpinWait.Sleep）

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinLock`（类型）

```cpp
class SpinLock {
```

类型 `SpinLock`：职责与用法见下列公开成员。

#### `SpinLock::SpinLock`（方法）

```cpp
explicit SpinLock(bool enableThreadOwnerTracking = true) noexcept : owner(0) , tracking(enableThreadOwnerTracking)
```

提供 `SpinLock` 相关的功能；具体语义见实现。

- 参数 `enableThreadOwnerTracking`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinLock::SpinLock`（方法）

```cpp
SpinLock(const SpinLock&)
```

构造 `SpinLock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SpinLock&`。
#### `SpinLock::operator`（方法）

```cpp
SpinLock& operator=(const SpinLock&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SpinLock::IsHeld`（方法）

```cpp
bool IsHeld() const noexcept
```

判断 `IsHeld` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SpinLock::IsThreadOwnerTrackingEnabled`（方法）

```cpp
bool IsThreadOwnerTrackingEnabled() const noexcept
```

判断 `IsThreadOwnerTrackingEnabled` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SpinLock::IsHeldByCurrentThread`（方法）

```cpp
bool IsHeldByCurrentThread() const
```

判断 `IsHeldByCurrentThread` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SpinLock::OwnerMarker`（方法）

```cpp
Int32 OwnerMarker() const
```

持有者令牌（0 表示空闲）。开启跟踪时才有意义。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SpinLock::Enter`（方法）

```cpp
void Enter(bool& lockTaken)
```

Enter：已被本线程持有时抛 LockRecursionException

- 参数 `lockTaken`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SpinLock::TryEnter`（方法）

```cpp
void TryEnter(bool& lockTaken)
```

只尝试一次（等价于 TryLock）

- 参数 `lockTaken`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SpinLock::TryEnter`（方法）

```cpp
bool TryEnter(Int32 millisecondsTimeout, bool& lockTaken)
```

带毫秒超时的 TryEnter（-1 表示一直等到拿到）

- 参数 `millisecondsTimeout`：其类型与用途由方法签名决定。
- 参数 `lockTaken`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SpinLock::TryEnter`（方法）

```cpp
bool TryEnter(const Time::TimeSpan& timeout, bool& lockTaken)
```

尝试完成 `TryEnter` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 参数 `lockTaken`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SpinLock::Exit`（方法）

```cpp
void Exit()
```

提供 `Exit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinLock::Exit`（方法）

```cpp
void Exit(bool useMemoryBarrier)
```

提供 `Exit` 相关的功能；具体语义见实现。

- 参数 `useMemoryBarrier`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinLock::Lock`（方法）

```cpp
void Lock()
```

提供 `Lock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinLock::Unlock`（方法）

```cpp
void Unlock() noexcept
```

提供 `Unlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinLock::TryLock`（方法）

```cpp
bool TryLock() noexcept
```

尝试完成 `TryLock` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SpinLock::Scope`（类型）

```cpp
class Scope {
```

类型 `Scope`：职责与用法见下列公开成员。

#### `SpinLock::Scope::Scope`（方法）

```cpp
explicit Scope(SpinLock& target) : gate(&target) , held(false)
```

提供 `Scope` 相关的功能；具体语义见实现。

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinLock::Scope::Scope`（方法）

```cpp
Scope(const Scope&)
```

函数 `Scope`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Scope&`。
- 返回：操作结果。
#### `SpinLock::Scope::operator`（方法）

```cpp
Scope& operator=(const Scope&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SpinLock::Scope::~Scope`（方法）

```cpp
~Scope()
```

提供 `~Scope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SpinLock::EnterScope`（方法）

```cpp
Scope EnterScope()
```

提供 `EnterScope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/SyncBitsPerfKernels.h

#### `SyncBitsPerfKernels`（类型）

```cpp
class SyncBitsPerfKernels final {
```

同步位图与等待统计内核。

#### `SyncBitsPerfKernels::SyncBitsPerfKernels`（方法）

```cpp
SyncBitsPerfKernels()
```

静态类，禁止实例化。

#### `SyncBitsPerfKernels::SyncBitsPerfKernelsPopCountWords`（方法）

```cpp
static SizeType SyncBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `SyncBitsPerfKernels::SyncBitsPerfKernelsTrailingZeros64`（方法）

```cpp
static int SyncBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `SyncBitsPerfKernels::SyncBitsPerfKernelsSlidingSum`（方法）

```cpp
static void SyncBitsPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
## ASL/Threading/Synchronization.h

#### `ToChrono`（方法）

```cpp
inline std::chrono::nanoseconds ToChrono(const Time::TimeSpan& span) noexcept
```

TimeSpan -> chrono 纳秒（1 tick = 100 ns）

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PauseCpu`（方法）

```cpp
inline void PauseCpu() noexcept
```

CPU 忙等提示：转发到 SpinLock.h 里的统一实现，避免两份 intrinsics

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Mutex`（类型）

```cpp
class Mutex {
```

类型 `Mutex`：职责与用法见下列公开成员。

#### `Mutex::Mutex`（方法）

```cpp
Mutex()
```

提供 `Mutex` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Mutex::Mutex`（方法）

```cpp
Mutex(const Mutex&)
```

构造 `Mutex`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Mutex&`。
#### `Mutex::operator`（方法）

```cpp
Mutex& operator=(const Mutex&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Mutex::Lock`（方法）

```cpp
void Lock()
```

提供 `Lock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Mutex::Unlock`（方法）

```cpp
void Unlock()
```

提供 `Unlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Mutex::TryLock`（方法）

```cpp
bool TryLock()
```

尝试完成 `TryLock` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Mutex::Native`（方法）

```cpp
std::mutex& Native() noexcept
```

供 MutexLock / ConditionVariable 使用的底层互斥量

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `RecursiveMutex`（类型）

```cpp
class RecursiveMutex {
```

类型 `RecursiveMutex`：职责与用法见下列公开成员。

#### `RecursiveMutex::RecursiveMutex`（方法）

```cpp
RecursiveMutex()
```

提供 `RecursiveMutex` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RecursiveMutex::RecursiveMutex`（方法）

```cpp
RecursiveMutex(const RecursiveMutex&)
```

构造 `RecursiveMutex`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const RecursiveMutex&`。
#### `RecursiveMutex::operator`（方法）

```cpp
RecursiveMutex& operator=(const RecursiveMutex&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `RecursiveMutex::Lock`（方法）

```cpp
void Lock()
```

提供 `Lock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RecursiveMutex::Unlock`（方法）

```cpp
void Unlock()
```

提供 `Unlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RecursiveMutex::TryLock`（方法）

```cpp
bool TryLock()
```

尝试完成 `TryLock` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `LockGuard`（类型）

```cpp
class LockGuard {
```

类型 `LockGuard`：职责与用法见下列公开成员。

#### `LockGuard::LockGuard`（方法）

```cpp
explicit LockGuard(Lockable& target) noexcept : lockable(target)
```

提供 `LockGuard` 相关的功能；具体语义见实现。

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LockGuard::LockGuard`（方法）

```cpp
LockGuard(Lockable& target, std::adopt_lock_t) noexcept : lockable(target)
```

接管一个已加锁的锁（调用方保证已持有）

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `adopt_lock_t`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LockGuard::LockGuard`（方法）

```cpp
LockGuard(const LockGuard&)
```

构造 `LockGuard`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const LockGuard&`。
#### `LockGuard::operator`（方法）

```cpp
LockGuard& operator=(const LockGuard&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `LockGuard::~LockGuard`（方法）

```cpp
~LockGuard()
```

提供 `~LockGuard` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MutexLock`（类型）

```cpp
class MutexLock {
```

类型 `MutexLock`：职责与用法见下列公开成员。

#### `MutexLock::MutexLock`（方法）

```cpp
explicit MutexLock(Mutex& mutex) : native(mutex.Native())
```

提供 `MutexLock` 相关的功能；具体语义见实现。

- 参数 `mutex`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MutexLock::MutexLock`（方法）

```cpp
MutexLock(Mutex& mutex, std::adopt_lock_t) : native(mutex.Native(), std::adopt_lock)
```

提供 `MutexLock` 相关的功能；具体语义见实现。

- 参数 `mutex`：其类型与用途由方法签名决定。
- 参数 `adopt_lock_t`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MutexLock::MutexLock`（方法）

```cpp
MutexLock(const MutexLock&)
```

构造 `MutexLock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const MutexLock&`。
#### `MutexLock::operator`（方法）

```cpp
MutexLock& operator=(const MutexLock&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `MutexLock::Lock`（方法）

```cpp
void Lock()
```

提供 `Lock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MutexLock::Unlock`（方法）

```cpp
void Unlock()
```

提供 `Unlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MutexLock::OwnsLock`（方法）

```cpp
bool OwnsLock() const noexcept
```

提供 `OwnsLock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MutexLock::Native`（方法）

```cpp
std::unique_lock<std::mutex>& Native() noexcept
```

提供 `Native` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConditionVariable`（类型）

```cpp
class ConditionVariable {
```

类型 `ConditionVariable`：职责与用法见下列公开成员。

#### `ConditionVariable::ConditionVariable`（方法）

```cpp
ConditionVariable()
```

提供 `ConditionVariable` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConditionVariable::ConditionVariable`（方法）

```cpp
ConditionVariable(const ConditionVariable&)
```

构造 `ConditionVariable`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ConditionVariable&`。
#### `ConditionVariable::operator`（方法）

```cpp
ConditionVariable& operator=(const ConditionVariable&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ConditionVariable::Wait`（方法）

```cpp
void Wait(MutexLock& lock)
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `lock`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConditionVariable::Wait`（方法）

```cpp
bool Wait(MutexLock& lock, const Time::TimeSpan& timeout)
```

限时等待；被唤醒返回 true，超时返回 false

- 参数 `lock`：其类型与用途由方法签名决定。
- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConditionVariable::Wait`（方法）

```cpp
void Wait(MutexLock& lock, Predicate predicate)
```

带谓词的等待：谓词为真才返回（内部处理虚假唤醒）

- 参数 `lock`：其类型与用途由方法签名决定。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConditionVariable::Wait`（方法）

```cpp
bool Wait(MutexLock& lock, const Time::TimeSpan& timeout, Predicate predicate)
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `lock`：其类型与用途由方法签名决定。
- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConditionVariable::NotifyOne`（方法）

```cpp
void NotifyOne() noexcept
```

提供 `NotifyOne` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConditionVariable::NotifyAll`（方法）

```cpp
void NotifyAll() noexcept
```

提供 `NotifyAll` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Semaphore`（类型）

```cpp
class Semaphore {
```

类型 `Semaphore`：职责与用法见下列公开成员。

#### `Semaphore::Semaphore`（方法）

```cpp
explicit Semaphore(Int64 initialCount, Int64 maximumCountValue = 0x7FFFFFFFll) : currentCount(initialCount) , maximumCount(maximumCountValue)
```

提供 `Semaphore` 相关的功能；具体语义见实现。

- 参数 `initialCount`：其类型与用途由方法签名决定。
- 参数 `maximumCountValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Semaphore::Semaphore`（方法）

```cpp
Semaphore(const Semaphore&)
```

构造 `Semaphore`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Semaphore&`。
#### `Semaphore::operator`（方法）

```cpp
Semaphore& operator=(const Semaphore&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Semaphore::Wait`（方法）

```cpp
void Wait()
```

提供 `Wait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Semaphore::Wait`（方法）

```cpp
bool Wait(const Time::TimeSpan& timeout)
```

限时等待；成功返回 true

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Semaphore::TryWait`（方法）

```cpp
bool TryWait()
```

尝试完成 `TryWait` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Semaphore::Release`（方法）

```cpp
void Release(Int64 count = 1)
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Semaphore::CurrentCount`（方法）

```cpp
Int64 CurrentCount() const
```

提供 `CurrentCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEvent`（类型）

```cpp
class ManualResetEvent {
```

类型 `ManualResetEvent`：职责与用法见下列公开成员。

#### `ManualResetEvent::ManualResetEvent`（方法）

```cpp
explicit ManualResetEvent(bool initialState = false) : signaled(initialState)
```

提供 `ManualResetEvent` 相关的功能；具体语义见实现。

- 参数 `initialState`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEvent::ManualResetEvent`（方法）

```cpp
ManualResetEvent(const ManualResetEvent&)
```

构造 `ManualResetEvent`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ManualResetEvent&`。
#### `ManualResetEvent::operator`（方法）

```cpp
ManualResetEvent& operator=(const ManualResetEvent&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ManualResetEvent::Set`（方法）

```cpp
void Set() noexcept
```

设置 `Set` 对应的值；校验与副作用见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEvent::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEvent::IsSet`（方法）

```cpp
bool IsSet() const noexcept
```

判断 `IsSet` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ManualResetEvent::Wait`（方法）

```cpp
void Wait()
```

提供 `Wait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ManualResetEvent::Wait`（方法）

```cpp
bool Wait(const Time::TimeSpan& timeout)
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AutoResetEvent`（类型）

```cpp
class AutoResetEvent {
```

类型 `AutoResetEvent`：职责与用法见下列公开成员。

#### `AutoResetEvent::AutoResetEvent`（方法）

```cpp
explicit AutoResetEvent(bool initialState = false) : signaled(initialState)
```

提供 `AutoResetEvent` 相关的功能；具体语义见实现。

- 参数 `initialState`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AutoResetEvent::AutoResetEvent`（方法）

```cpp
AutoResetEvent(const AutoResetEvent&)
```

构造 `AutoResetEvent`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const AutoResetEvent&`。
#### `AutoResetEvent::operator`（方法）

```cpp
AutoResetEvent& operator=(const AutoResetEvent&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `AutoResetEvent::Set`（方法）

```cpp
void Set() noexcept
```

设置 `Set` 对应的值；校验与副作用见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AutoResetEvent::Wait`（方法）

```cpp
void Wait()
```

提供 `Wait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AutoResetEvent::Wait`（方法）

```cpp
bool Wait(const Time::TimeSpan& timeout)
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock`（类型）

```cpp
class ReadWriteLock {
```

类型 `ReadWriteLock`：职责与用法见下列公开成员。

#### `ReadWriteLock::ReadWriteLock`（方法）

```cpp
ReadWriteLock()
```

执行 `ReadWriteLock` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock::ReadWriteLock`（方法）

```cpp
ReadWriteLock(const ReadWriteLock&)
```

构造 `ReadWriteLock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ReadWriteLock&`。
#### `ReadWriteLock::operator`（方法）

```cpp
ReadWriteLock& operator=(const ReadWriteLock&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ReadWriteLock::LockShared`（方法）

```cpp
void LockShared()
```

提供 `LockShared` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock::UnlockShared`（方法）

```cpp
void UnlockShared()
```

提供 `UnlockShared` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock::TryLockShared`（方法）

```cpp
bool TryLockShared()
```

尝试完成 `TryLockShared` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ReadWriteLock::Lock`（方法）

```cpp
void Lock()
```

提供 `Lock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock::Unlock`（方法）

```cpp
void Unlock()
```

提供 `Unlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock::TryLock`（方法）

```cpp
bool TryLock()
```

尝试完成 `TryLock` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ReadWriteLock::ReadGuard`（类型）

```cpp
class ReadGuard {
```

读守卫：构造时加共享锁，析构时释放

#### `ReadWriteLock::ReadGuard::ReadGuard`（方法）

```cpp
explicit ReadGuard(ReadWriteLock& lock) noexcept : owner(lock)
```

执行 `ReadGuard` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `lock`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock::ReadGuard::ReadGuard`（方法）

```cpp
ReadGuard(const ReadGuard&)
```

函数 `ReadGuard`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ReadGuard&`。
- 返回：操作结果。
#### `ReadWriteLock::ReadGuard::operator`（方法）

```cpp
ReadGuard& operator=(const ReadGuard&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ReadWriteLock::ReadGuard::~ReadGuard`（方法）

```cpp
~ReadGuard()
```

提供 `~ReadGuard` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock::WriteGuard`（类型）

```cpp
class WriteGuard {
```

写守卫：构造时加独占锁，析构时释放

#### `ReadWriteLock::WriteGuard::WriteGuard`（方法）

```cpp
explicit WriteGuard(ReadWriteLock& lock) noexcept : owner(lock)
```

执行 `WriteGuard` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `lock`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadWriteLock::WriteGuard::WriteGuard`（方法）

```cpp
WriteGuard(const WriteGuard&)
```

函数 `WriteGuard`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const WriteGuard&`。
- 返回：操作结果。
#### `ReadWriteLock::WriteGuard::operator`（方法）

```cpp
WriteGuard& operator=(const WriteGuard&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ReadWriteLock::WriteGuard::~WriteGuard`（方法）

```cpp
~WriteGuard()
```

提供 `~WriteGuard` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/Task.h

#### `TaskError`（类型）

```cpp
struct TaskError {
```

任务执行期间抛出的异常（避免 std::exception_ptr 需要 RTTI）

#### `TaskError::failed`（字段）

```cpp
bool failed = false
```

保存 `failed` 的状态；类型与取值范围见声明。

#### `TaskError::message`（字段）

```cpp
char message[256] = {}
```

字段 `message`：保存所属类型的状态。

#### `RunContinuations`（方法）

```cpp
inline void RunContinuations(Collections::List<Delegate<void()>>& continuations) noexcept
```

依次执行完成回调；单个回调抛出的异常被吞掉，不能影响其它等待者

#### `CaptureCurrentError`（方法）

```cpp
inline TaskError CaptureCurrentError() noexcept
```

记录当前异常信息（不依赖 typeid / RTTI）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task`（类型）

```cpp
class Task {
```

类型 `Task`：职责与用法见下列公开成员。

#### `Task::ResultType`（别名）

```cpp
using ResultType = T
```

别名 `ResultType`：等价于声明中的目标类型。

#### `Task::Task`（方法）

```cpp
Task() noexcept
```

提供 `Task` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::Task`（方法）

```cpp
explicit Task(Memory::SharedPointer<State> sharedState) noexcept : state(std::move(sharedState))
```

提供 `Task` 相关的功能；具体语义见实现。

- 参数 `sharedState`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::CreatePending`（方法）

```cpp
static Task CreatePending()
```

供线程池调用的内部构造：创建一份新的共享状态

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Task::IsCompleted`（方法）

```cpp
bool IsCompleted() const
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Task::Wait`（方法）

```cpp
void Wait() const
```

提供 `Wait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::Wait`（方法）

```cpp
bool Wait(const Time::TimeSpan& timeout) const
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::Result`（方法）

```cpp
T Result() const
```

取结果；未完成时阻塞。任务失败时返回默认构造的值。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::IsFaulted`（方法）

```cpp
bool IsFaulted() const
```

任务是否以异常结束

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::Error`（方法）

```cpp
TaskError Error() const
```

输出 `Error` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::ContinueWith`（方法）

```cpp
void ContinueWith(Delegate<void()> continuation) const
```

供线程池写入结果 / 标记完成 注册"完成时回调"：未完成则登记，已完成则立刻在当前线程执行。 回调里不要再抛异常（内部会吞掉），也不要假设它在哪个线程上运行。

#### `Task::Complete`（方法）

```cpp
void Complete(T value) const
```

提供 `Complete` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::Fail`（方法）

```cpp
void Fail(TaskError error) const
```

提供 `Fail` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task`（类型）

```cpp
class Task<void> {
```

类型 `Task`：职责与用法见下列公开成员。

#### `Task::ResultType`（别名）

```cpp
using ResultType = void
```

别名 `ResultType`：等价于声明中的目标类型。

#### `Task::Task`（方法）

```cpp
Task() noexcept
```

提供 `Task` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::Task`（方法）

```cpp
explicit Task(Memory::SharedPointer<State> sharedState) noexcept : state(std::move(sharedState))
```

提供 `Task` 相关的功能；具体语义见实现。

- 参数 `sharedState`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::CreatePending`（方法）

```cpp
static Task CreatePending()
```

构造并返回 `CreatePending` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Task::IsCompleted`（方法）

```cpp
bool IsCompleted() const
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Task::Wait`（方法）

```cpp
void Wait() const
```

提供 `Wait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::Wait`（方法）

```cpp
bool Wait(const Time::TimeSpan& timeout) const
```

提供 `Wait` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::IsFaulted`（方法）

```cpp
bool IsFaulted() const
```

判断 `IsFaulted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Task::Error`（方法）

```cpp
TaskError Error() const
```

输出 `Error` 对应的日志级别消息。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::ContinueWith`（方法）

```cpp
void ContinueWith(Delegate<void()> continuation) const
```

函数 `ContinueWith`：按参数完成对应操作。

- 参数 `continuation`：输入参数 `continuation`。
- 返回：操作结果。
#### `Task::Complete`（方法）

```cpp
void Complete() const
```

提供 `Complete` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Task::Fail`（方法）

```cpp
void Fail(TaskError error) const
```

提供 `Fail` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/TaskExtensions.h

#### `TaskCompletionSource`（类型）

```cpp
class TaskCompletionSource {
```

类型 `TaskCompletionSource`：职责与用法见下列公开成员。

#### `TaskCompletionSource::TaskCompletionSource`（方法）

```cpp
TaskCompletionSource() : task(Task<T>::CreatePending()) , completed(Memory::MakeShared<std::atomic<bool>>(false))
```

提供 `TaskCompletionSource` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskCompletionSource::GetTask`（方法）

```cpp
Task<T> GetTask() const noexcept
```

取回可等待的句柄（.NET 里是同名的 Task 属性；C++ 里用 GetTask 避免与类型名冲突）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskCompletionSource::IsCompleted`（方法）

```cpp
bool IsCompleted() const noexcept
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TaskCompletionSource::TrySetResult`（方法）

```cpp
bool TrySetResult(T value)
```

尝试完成 `TrySetResult` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TaskCompletionSource::SetResult`（方法）

```cpp
void SetResult(T value)
```

设置 `SetResult` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskCompletionSource::TrySetException`（方法）

```cpp
bool TrySetException(const TaskError& error)
```

尝试完成 `TrySetException` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TaskCompletionSource::TrySetCanceled`（方法）

```cpp
bool TrySetCanceled()
```

尝试完成 `TrySetCanceled` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TaskCompletionSource`（类型）

```cpp
class TaskCompletionSource<void> {
```

类型 `TaskCompletionSource`：职责与用法见下列公开成员。

#### `TaskCompletionSource::TaskCompletionSource`（方法）

```cpp
TaskCompletionSource() : task(Task<void>::CreatePending()) , completed(Memory::MakeShared<std::atomic<bool>>(false))
```

提供 `TaskCompletionSource` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskCompletionSource::GetTask`（方法）

```cpp
Task<void> GetTask() const noexcept
```

获取 `GetTask` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TaskCompletionSource::IsCompleted`（方法）

```cpp
bool IsCompleted() const noexcept
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TaskCompletionSource::TrySetResult`（方法）

```cpp
bool TrySetResult()
```

尝试完成 `TrySetResult` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TaskCompletionSource::SetResult`（方法）

```cpp
void SetResult()
```

设置 `SetResult` 对应的值；校验与副作用见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskCompletionSource::TrySetException`（方法）

```cpp
bool TrySetException(const TaskError& error)
```

尝试完成 `TrySetException` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TaskCompletionSource::TrySetCanceled`（方法）

```cpp
bool TrySetCanceled()
```

尝试完成 `TrySetCanceled` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ValueTask`（类型）

```cpp
class ValueTask {
```

已完成的值直接内联保存，避免为同步路径分配共享状态

#### `ValueTask::ValueTask`（方法）

```cpp
ValueTask() noexcept : hasValue(false)
```

提供 `ValueTask` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ValueTask::ValueTask`（方法）

```cpp
explicit ValueTask(T result) : value(std::move(result)) , hasValue(true)
```

提供 `ValueTask` 相关的功能；具体语义见实现。

- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ValueTask::ValueTask`（方法）

```cpp
explicit ValueTask(Task<T> source) : task(std::move(source)) , hasValue(false)
```

提供 `ValueTask` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ValueTask::IsCompletedSuccessfully`（方法）

```cpp
bool IsCompletedSuccessfully() const
```

判断 `IsCompletedSuccessfully` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ValueTask::AsTask`（方法）

```cpp
Task<T> AsTask() const
```

提供 `AsTask` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ValueTask::Result`（方法）

```cpp
T Result() const
```

提供 `Result` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ValueTask::Wait`（方法）

```cpp
void Wait() const
```

提供 `Wait` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskFactory`（类型）

```cpp
class TaskFactory {
```

类型 `TaskFactory`：职责与用法见下列公开成员。

#### `TaskFactory::Run`（方法）

```cpp
static Task<void> Run(TAction action)
```

在独立线程上运行一个动作。异常会被捕获进 Task，不会终止进程。

- 参数 `action`：对每个元素执行的回调。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskFactory::Run`（方法）

```cpp
static auto Run(TFunction function) -> Task<std::invoke_result_t<TFunction>>
```

函数 `requires`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `!std::is_void_v<std::invoke_result_t<TFunction>>`。
- 参数 `function`：其类型与用途由方法签名决定。
- 返回：操作结果。
#### `TaskFactory::Delay`（方法）

```cpp
static Task<void> Delay(Time::TimeSpan delay)
```

延时完成；复用 TimerQueue 的调度线程

- 参数 `delay`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskFactory::WhenAll`（方法）

```cpp
static Task<std::vector<T>> WhenAll(const std::vector<Task<T>>& tasks)
```

等待全部完成；任一任务失败不会中断等待，结果里保留各自的错误

- 参数 `tasks`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskFactory::WhenAll`（方法）

```cpp
static Task<void> WhenAll(const std::vector<Task<void>>& tasks)
```

提供 `WhenAll` 相关的功能；具体语义见实现。

- 参数 `tasks`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskFactory::WhenAny`（方法）

```cpp
static Task<SizeType> WhenAny(const std::vector<Task<T>>& tasks)
```

任意一个完成即返回它的下标

- 参数 `tasks`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskFactory::WhenEach`（方法）

```cpp
static Task<void> WhenEach(const std::vector<Task<T>>& tasks, THandler handler)
```

每完成一个就回调一次；全部完成后返回的 Task 才完成

- 参数 `tasks`：其类型与用途由方法签名决定。
- 参数 `handler`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskStatics`（类型）

```cpp
class TaskStatics {
```

类型 `TaskStatics`：职责与用法见下列公开成员。

#### `TaskStatics::Run`（方法）

```cpp
static Task<void> Run(TAction action)
```

提供 `Run` 相关的功能；具体语义见实现。

- 参数 `action`：对每个元素执行的回调。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskStatics::Delay`（方法）

```cpp
static Task<void> Delay(Time::TimeSpan delay)
```

提供 `Delay` 相关的功能；具体语义见实现。

- 参数 `delay`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TaskStatics::Delay`（方法）

```cpp
static Task<void> Delay(Int64 milliseconds)
```

提供 `Delay` 相关的功能；具体语义见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/Thread.h

#### `Thread`（类型）

```cpp
class Thread {
```

类型 `Thread`：职责与用法见下列公开成员。

#### `Thread::Body`（别名）

```cpp
using Body = Delegate<void()>
```

工作函数类型

#### `Thread::Thread`（方法）

```cpp
Thread() noexcept : completion(nullptr)
```

提供 `Thread` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Thread`（方法）

```cpp
explicit Thread(Body work) noexcept : body(std::move(work)) , completion(nullptr)
```

提供 `Thread` 相关的功能；具体语义见实现。

- 参数 `work`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Thread`（方法）

```cpp
explicit Thread(Callable&& callable) noexcept : body(std::forward<Callable>(callable)) , completion(nullptr)
```

提供 `Thread` 相关的功能；具体语义见实现。

- 参数 `callable`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::~Thread`（方法）

```cpp
~Thread()
```

提供 `~Thread` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Thread`（方法）

```cpp
Thread(const Thread&)
```

构造 `Thread`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Thread&`。
#### `Thread::operator`（方法）

```cpp
Thread& operator=(const Thread&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Thread::Thread`（方法）

```cpp
Thread(Thread&&)
```

构造 `Thread`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Thread&&`。
#### `Thread::operator`（方法）

```cpp
Thread& operator=(Thread&&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Thread::SetBody`（方法）

```cpp
void SetBody(Body work) noexcept
```

设置 `SetBody` 对应的值；校验与副作用见实现。

- 参数 `work`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::SetName`（方法）

```cpp
void SetName(const String& name)
```

设置 `SetName` 对应的值；校验与副作用见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Start`（方法）

```cpp
bool Start()
```

启动线程；已在运行或未设置工作函数时返回 false

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Join`（方法）

```cpp
bool Join()
```

等待线程结束（无限期）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Join`（方法）

```cpp
bool Join(const Time::TimeSpan& timeout)
```

等待线程结束；超时返回 false（线程继续运行，之后仍可再次 Join）

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Detach`（方法）

```cpp
void Detach()
```

放弃等待所有权（线程继续独立运行）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::IsStarted`（方法）

```cpp
bool IsStarted() const noexcept
```

判断 `IsStarted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Thread::IsAlive`（方法）

```cpp
bool IsAlive() const noexcept
```

线程是否仍在运行

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Thread::Id`（方法）

```cpp
std::thread::id Id() const noexcept
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::YieldThread`（方法）

```cpp
static void YieldThread() noexcept
```

让出当前时间片。 注意：Windows 的 <windows.h> 把 Yield 定义成了宏，因此这里叫 YieldThread。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::Sleep`（方法）

```cpp
static void Sleep(const Time::TimeSpan& duration)
```

当前线程休眠

- 参数 `duration`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::SleepMilliseconds`（方法）

```cpp
static void SleepMilliseconds(Int64 milliseconds)
```

提供 `SleepMilliseconds` 相关的功能；具体语义见实现。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::HardwareConcurrency`（方法）

```cpp
static SizeType HardwareConcurrency() noexcept
```

逻辑核心数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Thread::CurrentId`（方法）

```cpp
static UInt64 CurrentId() noexcept
```

当前线程的标识（可用于日志 / 调试）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/ThreadPool.h

#### `RunCallableIntoTask`（方法）

```cpp
void RunCallableIntoTask(const Task<TResult>& task, TCallable& callable) noexcept
```

执行可调用体，把结果（或异常）写进 Task。 抽成独立函数而不是直接写在 submit 的 lambda 里：lambda + if constexpr + try/catch 这个组合会让 MSVC /W4 把 catch 块报成 C4702（无法访问的代码）， 明明 callable 是可以抛的。放到普通函数模板里就干净了。

- 参数 `task`：其类型与用途由方法签名决定。
- 参数 `callable`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadPool`（类型）

```cpp
class ThreadPool {
```

类型 `ThreadPool`：职责与用法见下列公开成员。

#### `ThreadPool::WorkItem`（别名）

```cpp
using WorkItem = Delegate<void()>
```

别名 `WorkItem`：等价于声明中的目标类型。

#### `ThreadPool::ThreadPool`（方法）

```cpp
explicit ThreadPool(SizeType threadCount = 0) : activeTaskCount(0) , workerCount(threadCount == 0 ? Thread::HardwareConcurrency() : threadCount) , running(true)
```

workerCount 为 0 时使用逻辑核心数

- 参数 `threadCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadPool::ThreadPool`（方法）

```cpp
ThreadPool(const ThreadPool&)
```

构造 `ThreadPool`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ThreadPool&`。
#### `ThreadPool::operator`（方法）

```cpp
ThreadPool& operator=(const ThreadPool&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ThreadPool::~ThreadPool`（方法）

```cpp
~ThreadPool()
```

提供 `~ThreadPool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadPool::Post`（方法）

```cpp
void Post(WorkItem item)
```

提交并忽略结果

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadPool::Submit`（方法）

```cpp
auto Submit(Callable&& callable, Args&&... args) -> Task<std::invoke_result_t<std::decay_t<Callable>, std::decay_t<Args>...>>
```

提交并返回 Task<T>；T 为可调用对象的返回类型。 可调用对象与参数都被放进 shared_ptr 后再捕获： Delegate 要求可拷贝，而实参可能是只可移动的（如 UniquePointer）， 这样包装之后两种情况都能提交。

- 参数 `callable`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadPool::WorkerCount`（方法）

```cpp
SizeType WorkerCount() const noexcept
```

提供 `WorkerCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadPool::PendingCount`（方法）

```cpp
SizeType PendingCount() const
```

提供 `PendingCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadPool::IsRunning`（方法）

```cpp
bool IsRunning() const noexcept
```

判断 `IsRunning` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ThreadPool::WaitIdle`（方法）

```cpp
void WaitIdle()
```

等待所有已提交任务完成

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ThreadPool::WaitIdle`（方法）

```cpp
bool WaitIdle(const Time::TimeSpan& timeout)
```

提供 `WaitIdle` 相关的功能；具体语义见实现。

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThreadPool::Stop`（方法）

```cpp
void Stop(bool waitForPending = true)
```

停止线程池；waitForPending 为 true 时先执行完已入队的任务

- 参数 `waitForPending`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Threading/ThreadPrimitives.h

#### `FuturePromiseLite`（类型）

```cpp
class FuturePromiseLite final {
```

Future/Promise 共享状态。

#### `FuturePromiseLite::FuturePromiseLite`（方法）

```cpp
FuturePromiseLite()
```

构造未就绪状态。

#### `FuturePromiseLite::Set`（方法）

```cpp
bool Set(Int64 value)
```

设置值（仅首次成功）。

- 参数 `value`：值。
- 返回：首次设置返回 true。
#### `FuturePromiseLite::Get`（方法）

```cpp
bool Get(Int64& output) const
```

取值。

- 参数 `output`：输出值。
- 返回：已就绪返回 true。
#### `FuturePromiseLite::IsReady`（方法）

```cpp
bool IsReady() const noexcept
```

是否就绪。

#### `CyclicBarrier`（类型）

```cpp
class CyclicBarrier final {
```

循环栅栏。

#### `CyclicBarrier::CyclicBarrier`（方法）

```cpp
explicit CyclicBarrier(UInt32 parties) : parties_(parties < 1 ? 1 : parties)
```

构造栅栏。

- 参数 `parties`：参与方数量。
#### `CyclicBarrier::Arrive`（方法）

```cpp
UInt32 Arrive()
```

一个参与方到达。

- 返回：触发时返回新代号（>=1）；否则返回 0。
#### `CyclicBarrier::Generation`（方法）

```cpp
UInt32 Generation() const noexcept
```

已完成代数。

#### `CyclicBarrier::Waiting`（方法）

```cpp
UInt32 Waiting() const noexcept
```

当前等待数。

#### `CyclicBarrier::Parties`（方法）

```cpp
UInt32 Parties() const noexcept
```

参与方数量。

#### `CountDownLatch`（类型）

```cpp
class CountDownLatch final {
```

倒计数闩。

#### `CountDownLatch::CountDownLatch`（方法）

```cpp
explicit CountDownLatch(UInt32 initial) : count_(initial) , initial_(initial)
```

构造闩。

- 参数 `initial`：初始计数。
#### `CountDownLatch::CountDown`（方法）

```cpp
UInt32 CountDown()
```

计数减一。

- 返回：减后计数。
#### `CountDownLatch::IsReady`（方法）

```cpp
bool IsReady() const noexcept
```

是否已归零。

#### `CountDownLatch::Count`（方法）

```cpp
UInt32 Count() const noexcept
```

剩余计数。

#### `CountDownLatch::Initial`（方法）

```cpp
UInt32 Initial() const noexcept
```

初始计数。

#### `CountDownLatch::Reset`（方法）

```cpp
void Reset()
```

重新装载。

#### `SequenceLock`（类型）

```cpp
class SequenceLock final {
```

顺序锁模板。

- 类型参数 `T`：平凡可复制的数据类型。
#### `SequenceLock::DefaultRetries`（字段）

```cpp
static constexpr UInt32 DefaultRetries = 64
```

TryLoad 默认重试次数。

#### `SequenceLock::SequenceLock`（方法）

```cpp
SequenceLock() noexcept : sequence_(0), value_
```

构造零初始化数据。

#### `SequenceLock::SequenceLock`（方法）

```cpp
explicit SequenceLock(const T& initial) noexcept : sequence_(0), value_(initial)
```

用给定初值构造。

- 参数 `initial`：初始值。
#### `SequenceLock::SequenceLock`（方法）

```cpp
SequenceLock(const SequenceLock&)
```

构造 `SequenceLock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SequenceLock&`。
#### `SequenceLock::operator`（方法）

```cpp
SequenceLock& operator=(const SequenceLock&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const SequenceLock&`。
- 返回：操作结果。
#### `SequenceLock::SequenceLock`（方法）

```cpp
SequenceLock(SequenceLock&&)
```

构造 `SequenceLock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `SequenceLock&&`。
#### `SequenceLock::operator`（方法）

```cpp
SequenceLock& operator=(SequenceLock&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `SequenceLock&&`。
- 返回：操作结果。
#### `SequenceLock::Store`（方法）

```cpp
void Store(const T& value) noexcept
```

写入一个新快照（只允许单写者）。

- 参数 `value`：要写入的值。
#### `SequenceLock::TryLoad`（方法）

```cpp
bool TryLoad(T& value, UInt32 retries = DefaultRetries) const noexcept
```

尝试读取一致快照。

- 参数 `value`：输出；失败时保持原值。
- 参数 `retries`：最多尝试次数。
- 返回：读到一致快照时返回 true。
#### `SequenceLock::Load`（方法）

```cpp
T Load() const noexcept
```

读取一致快照，重试直到成功。

- 返回：读取到的值。
#### `SequenceLock::IsWriting`（方法）

```cpp
bool IsWriting() const noexcept
```

查询当前是否处于写入中（序号为奇数）。

- 返回：写入中返回 true。
#### `HazardPointer`（类型）

```cpp
class HazardPointer final {
```

危险指针登记表。

#### `HazardPointer::HazardPointer`（方法）

```cpp
explicit HazardPointer(SizeType slotCount) : hazards_(slotCount < 1 ? 1 : slotCount, 0)
```

构造登记表。

- 参数 `slotCount`：槽位数量。
#### `HazardPointer::Protect`（方法）

```cpp
void Protect(SizeType slot, UInt64 pointer)
```

登记一个指针。

- 参数 `slot`：槽位。
- 参数 `pointer`：指针值。
#### `HazardPointer::Clear`（方法）

```cpp
void Clear(SizeType slot)
```

清除一个槽位。

- 参数 `slot`：槽位。
#### `HazardPointer::Retire`（方法）

```cpp
void Retire(UInt64 pointer)
```

把指针加入退休列表。

- 参数 `pointer`：指针值。
#### `HazardPointer::Scan`（方法）

```cpp
UInt64 Scan()
```

扫描并回收未被登记的退休指针。

- 返回：本次回收数量。
#### `HazardPointer::HazardCount`（方法）

```cpp
UInt64 HazardCount() const noexcept
```

当前有效登记数。

#### `HazardPointer::RetiredCount`（方法）

```cpp
SizeType RetiredCount() const noexcept
```

退休列表长度。

#### `HazardPointer::TotalReclaimed`（方法）

```cpp
UInt64 TotalReclaimed() const noexcept
```

累计回收数。

#### `TokenBucketLimiter`（类型）

```cpp
class TokenBucketLimiter final {
```

线程安全的令牌桶限流器。桶在构造时即为满；每次获取按经过的时间补充令牌， 补充量封顶于容量。内部使用 `std::mutex` 保护状态。

#### `TokenBucketLimiter::TokenBucketLimiter`（方法）

```cpp
TokenBucketLimiter(UInt32 capacity, double refillPerSecond) noexcept : capacity_(capacity) , refillPerSecond_(refillPerSecond) , tokens_(static_cast<double>(capacity)) , lastRefillMs_(0)
```

构造一个满桶的限流器。

- 参数 `capacity`：桶容量，必须大于 0。
- 参数 `refillPerSecond`：每秒补充的令牌数，必须大于 0。
#### `TokenBucketLimiter::TryAcquire`（方法）

```cpp
bool TryAcquire(UInt32 tokens = 1)
```

尝试用 steady_clock 的当前时刻获取令牌。

- 参数 `tokens`：要获取的令牌数，默认为 1。
- 返回：获取成功返回 true，否则返回 false。
#### `TokenBucketLimiter::TryAcquireAt`（方法）

```cpp
bool TryAcquireAt(Int64 nowMs, UInt32 tokens = 1)
```

尝试在给定时刻获取令牌（确定性版本，便于测试）。 若 大于容量，直接返回 false 且不扣除任何令牌。

- 参数 `nowMs`：当前时刻（毫秒）。
- 参数 `tokens`：要获取的令牌数，默认为 1。
- 返回：获取成功返回 true，否则返回 false。
#### `TokenBucketLimiter::Available`（方法）

```cpp
double Available(Int64 nowMs) const
```

返回在给定时刻先按时间补充后的可用令牌数。 该调用会推进补充状态（与 `TryAcquireAt` 一致）。

- 参数 `nowMs`：当前时刻（毫秒）。
- 返回：补充后可用的令牌数（含小数）。
#### `TokenBucketLimiter::Capacity`（方法）

```cpp
UInt32 Capacity() const noexcept
```

获取桶容量。

- 返回：构造时指定的容量。
#### `TokenBucketLimiter::Reset`（方法）

```cpp
void Reset() noexcept
```

将桶恢复为满。不改变上次补充时刻，因此后续基于同一时间轴的 `TryAcquireAt` 调用仍然连续。

#### `CountingSemaphore`（类型）

```cpp
class CountingSemaphore final {
```

线程安全的轻量级计数信号量。每次 `Wait` 成功消耗一个许可， 每次 `Release` 归还一个或多个许可；计数为 0 时 Wait 阻塞， 直到有许可被释放或等待超时。

- 说明：有限容量由构造参数 maxCount（大于 0 时）指定；maxCount <= 0 表示无限容量。 本类不可拷贝、不可移动。
#### `CountingSemaphore::CountingSemaphore`（方法）

```cpp
explicit CountingSemaphore(Int32 initialCount, Int32 maxCount) : mutex_() , condition_() , currentCount_(0) , maxCount_(maxCount)
```

构造信号量，并对参数做钳制： initialCount < 0 时钳为 0； maxCount <= 0 时视为无限容量，文档与实现均不检查 Release 上界； maxCount > 0 且 initialCount > maxCount 时，initialCount 钳到 maxCount。

- 参数 `initialCount`：初始许可数，负数按 0 处理。
- 参数 `maxCount`：最大许可数；小于或等于 0 表示无限容量。
#### `CountingSemaphore::CountingSemaphore`（方法）

```cpp
CountingSemaphore(const CountingSemaphore&)
```

构造 `CountingSemaphore`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const CountingSemaphore&`。
#### `CountingSemaphore::operator`（方法）

```cpp
CountingSemaphore& operator=(const CountingSemaphore&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const CountingSemaphore&`。
- 返回：操作结果。
#### `CountingSemaphore::CountingSemaphore`（方法）

```cpp
CountingSemaphore(CountingSemaphore&&)
```

构造 `CountingSemaphore`：按参数初始化实例。

- 参数 `arg1`：输入参数 `CountingSemaphore&&`。
#### `CountingSemaphore::operator`（方法）

```cpp
CountingSemaphore& operator=(CountingSemaphore&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `CountingSemaphore&&`。
- 返回：操作结果。
#### `CountingSemaphore::Wait`（方法）

```cpp
void Wait()
```

阻塞等待并消耗一个许可；计数为 0 时在条件变量上休眠直到被唤醒。

- 说明：使用谓词形式的 `wait`，天然免疫虚假唤醒与其他线程抢先消耗许可的情况。
#### `CountingSemaphore::WaitForMilliseconds`（方法）

```cpp
bool WaitForMilliseconds(Int64 timeoutMs)
```

在指定毫秒数内尝试等待并消耗一个许可。 timeoutMs <= 0 时立即尝试一次，不进入条件变量等待。

- 参数 `timeoutMs`：等待时限（毫秒）；小于或等于 0 表示立即尝试。
- 返回：成功取得许可返回 true；超时仍未取得返回 false。
#### `CountingSemaphore::Release`（方法）

```cpp
void Release(Int32 count = 1)
```

释放（归还）指定数量的许可，并唤醒所有等待者。 这是本类少数允许抛异常的场景之一：若有限容量下计数将超过 maxCount， 抛 `std::invalid_argument`；count < 1 亦抛同类异常。 无限容量（maxCount <= 0）时不检查上界。

- 参数 `count`：要归还的许可数，必须至少为 1。
- 异常 `std::invalid_argument`：count < 1，或释放后计数超过有限 maxCount。
#### `CountingSemaphore::CurrentCount`（方法）

```cpp
Int32 CurrentCount() const noexcept
```

返回当前可用许可数；读取在锁保护下完成。

- 返回：当前许可数。
#### `Lock`（类型）

```cpp
class Lock {
```

类型 `Lock`：职责与用法见下列公开成员。

#### `Lock::Lock`（方法）

```cpp
Lock() noexcept : ownerThread(0) , recursionDepth(0)
```

提供 `Lock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lock::Lock`（方法）

```cpp
Lock(const Lock&)
```

构造 `Lock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Lock&`。
#### `Lock::operator`（方法）

```cpp
Lock& operator=(const Lock&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Lock::Scope`（类型）

```cpp
class Scope {
```

类型 `Scope`：职责与用法见下列公开成员。

#### `Lock::Scope::Scope`（方法）

```cpp
explicit Scope(Lock& target) noexcept : gate(&target)
```

提供 `Scope` 相关的功能；具体语义见实现。

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lock::Scope::~Scope`（方法）

```cpp
~Scope()
```

提供 `~Scope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lock::Scope::Scope`（方法）

```cpp
Scope(const Scope&)
```

函数 `Scope`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Scope&`。
- 返回：操作结果。
#### `Lock::Scope::operator`（方法）

```cpp
Scope& operator=(const Scope&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Lock::Scope::Scope`（方法）

```cpp
Scope(Scope&& other) noexcept : gate(other.gate)
```

提供 `Scope` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lock::Scope::operator`（方法）

```cpp
Scope& operator=(Scope&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Lock::Enter`（方法）

```cpp
void Enter()
```

提供 `Enter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lock::TryEnter`（方法）

```cpp
bool TryEnter()
```

尝试完成 `TryEnter` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Lock::Exit`（方法）

```cpp
void Exit()
```

提供 `Exit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lock::EnterScope`（方法）

```cpp
Scope EnterScope()
```

提供 `EnterScope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lock::IsHeldByCurrentThread`（方法）

```cpp
bool IsHeldByCurrentThread() const noexcept
```

当前线程是否持有此锁（诊断用；判断本身是近似快照）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lock::RecursionDepth`（方法）

```cpp
Int32 RecursionDepth() const noexcept
```

提供 `RecursionDepth` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LockGuardScope`（类型）

```cpp
class LockGuardScope {
```

与 std::lock_guard 同类，但作用在 Lock 上（不需要写 EnterScope）

#### `LockGuardScope::LockGuardScope`（方法）

```cpp
explicit LockGuardScope(Lock& target) noexcept : gate(target)
```

提供 `LockGuardScope` 相关的功能；具体语义见实现。

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LockGuardScope::~LockGuardScope`（方法）

```cpp
~LockGuardScope()
```

提供 `~LockGuardScope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LockGuardScope::LockGuardScope`（方法）

```cpp
LockGuardScope(const LockGuardScope&)
```

构造 `LockGuardScope`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const LockGuardScope&`。
#### `LockGuardScope::operator`（方法）

```cpp
LockGuardScope& operator=(const LockGuardScope&)
```

保存 `operator` 的状态；类型与取值范围见声明。

## ASL/Threading/WorkStealingPool.h

#### `WorkStealingPool`（类型）

```cpp
class WorkStealingPool final {
```

工作窃取任务池（单线程语义模型）。

#### `WorkStealingPool::WorkStealingPool`（方法）

```cpp
explicit WorkStealingPool(SizeType workerCount) : queues_(workerCount < 1 ? 1 : workerCount)
```

构造任务池。

- 参数 `workerCount`：worker 数。
#### `WorkStealingPool::Push`（方法）

```cpp
void Push(SizeType worker, Int64 task)
```

提交任务到指定 worker 的尾部。

- 参数 `worker`：worker 下标。
- 参数 `task`：任务标识。
#### `WorkStealingPool::PopLocal`（方法）

```cpp
Int64 PopLocal(SizeType worker)
```

本地取任务（LIFO，从尾部）。

- 参数 `worker`：worker 下标。
- 返回：任务标识；空返回 -1。
#### `WorkStealingPool::Steal`（方法）

```cpp
Int64 Steal(SizeType thief)
```

从最长的其他队列头部窃取（FIFO）。

- 参数 `thief`：窃取者下标。
- 返回：任务标识；无可窃取返回 -1。
#### `WorkStealingPool::TotalTasks`（方法）

```cpp
SizeType TotalTasks() const noexcept
```

总任务数。

## ASL/Threading/Tasks/Dataflow/Dataflow.h

#### `DataflowBlockOptions`（类型）

```cpp
class DataflowBlockOptions {
```

类型 `DataflowBlockOptions`：职责与用法见下列公开成员。

#### `DataflowBlockOptions::BoundedCapacity`（字段）

```cpp
SizeType BoundedCapacity
```

0 表示无界

#### `DataflowBlockOptions::MaxDegreeOfParallelism`（字段）

```cpp
Int32 MaxDegreeOfParallelism
```

单个块内允许的并发度（ActionBlock 目前串行执行，保留字段以对齐 API）

#### `DataflowBlockOptions::Name`（字段）

```cpp
String Name
```

名称（诊断用）

#### `DataflowBlockOptions::DataflowBlockOptions`（方法）

```cpp
DataflowBlockOptions() noexcept : BoundedCapacity(0) , MaxDegreeOfParallelism(1)
```

提供 `DataflowBlockOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataflowBlockOptions::DataflowBlockOptions`（方法）

```cpp
explicit DataflowBlockOptions(SizeType capacity) noexcept : BoundedCapacity(capacity) , MaxDegreeOfParallelism(1)
```

提供 `DataflowBlockOptions` 相关的功能；具体语义见实现。

- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BufferBlock`（类型）

```cpp
class BufferBlock {
```

类型 `BufferBlock`：职责与用法见下列公开成员。

#### `BufferBlock::BufferBlock`（方法）

```cpp
BufferBlock() : channel(Channels::Channel<T>::CreateUnbounded()) , completion(channel.Writer().Completion()) , bounded(false)
```

提供 `BufferBlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BufferBlock::BufferBlock`（方法）

```cpp
explicit BufferBlock(const DataflowBlockOptions& options) : channel(options.BoundedCapacity == 0 ? Channels::Channel<T>::CreateUnbounded() : Channels::Channel<T>::CreateBounded(options.BoundedCapacity)) , completion(channel.Writer().Completion()) , bounded(options.BoundedCapacity != 0)
```

提供 `BufferBlock` 相关的功能；具体语义见实现。

- 参数 `options`：可选项；默认值表示采用实现推荐的默认行为。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BufferBlock::BufferBlock`（方法）

```cpp
BufferBlock(const BufferBlock&)
```

构造 `BufferBlock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BufferBlock&`。
#### `BufferBlock::operator`（方法）

```cpp
BufferBlock& operator=(const BufferBlock&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `BufferBlock::BufferBlock`（方法）

```cpp
BufferBlock(BufferBlock&&)
```

构造 `BufferBlock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `BufferBlock&&`。
#### `BufferBlock::operator`（方法）

```cpp
BufferBlock& operator=(BufferBlock&&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `BufferBlock::IsBounded`（方法）

```cpp
bool IsBounded() const noexcept
```

判断 `IsBounded` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BufferBlock::Count`（方法）

```cpp
SizeType Count()
```

当前缓冲的元素个数

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BufferBlock::Post`（方法）

```cpp
bool Post(const T& item)
```

投递一个元素；块已满或已完成时返回 false

- 参数 `item`：单个元素。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BufferBlock::Post`（方法）

```cpp
bool Post(T&& item)
```

提供 `Post` 相关的功能；具体语义见实现。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BufferBlock::TryReceive`（方法）

```cpp
bool TryReceive(T& item)
```

非阻塞接收

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BufferBlock::TryPeek`（方法）

```cpp
bool TryPeek(T& item)
```

尝试完成 `TryPeek` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `BufferBlock::Receive`（方法）

```cpp
bool Receive(T& item)
```

阻塞接收；块已完成且没有数据时返回 false

- 参数 `item`：单个元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `BufferBlock::ReceiveAsync`（方法）

```cpp
Task<T> ReceiveAsync(CancellationToken token = CancellationToken())
```

异步接收

- 参数 `token`：取消令牌；触发后操作应尽快结束。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `BufferBlock::TryReceiveAll`（方法）

```cpp
Collections::List<T> TryReceiveAll()
```

一次取走所有已缓冲元素

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `BufferBlock::Complete`（方法）

```cpp
void Complete()
```

标记完成：后续 Post 返回 false，Receive 在取空后失败

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `BufferBlock::IsCompleted`（方法）

```cpp
bool IsCompleted() const noexcept
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BufferBlock::Completion`（方法）

```cpp
Task<void> Completion() const
```

提供 `Completion` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActionBlock`（类型）

```cpp
class ActionBlock {
```

类型 `ActionBlock`：职责与用法见下列公开成员。

#### `ActionBlock::ActionBlock`（方法）

```cpp
explicit ActionBlock(Delegate<void(const T&)> handler, const DataflowBlockOptions& options = DataflowBlockOptions()) : action(std::move(handler)) , channel(options.BoundedCapacity == 0 ? Channels::Channel<T>::CreateUnbounded() : Channels::Channel<T>::CreateBounded(options.BoundedCapacity)) , comp...
```

构造 `ActionBlock`：按参数初始化实例。

- 参数 `handler`：输入参数 `handler`。
- 参数 `options`：输入参数 `options`。
#### `ActionBlock::~ActionBlock`（方法）

```cpp
~ActionBlock()
```

提供 `~ActionBlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActionBlock::ActionBlock`（方法）

```cpp
ActionBlock(const ActionBlock&)
```

构造 `ActionBlock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ActionBlock&`。
#### `ActionBlock::operator`（方法）

```cpp
ActionBlock& operator=(const ActionBlock&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ActionBlock::Post`（方法）

```cpp
bool Post(const T& item)
```

提供 `Post` 相关的功能；具体语义见实现。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActionBlock::Post`（方法）

```cpp
bool Post(T&& item)
```

提供 `Post` 相关的功能；具体语义见实现。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActionBlock::Complete`（方法）

```cpp
void Complete()
```

标记完成：已入队的元素仍会被处理

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActionBlock::IsCompleted`（方法）

```cpp
bool IsCompleted() const noexcept
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ActionBlock::Completion`（方法）

```cpp
Task<void> Completion() const
```

提供 `Completion` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ActionBlock::InputCount`（方法）

```cpp
SizeType InputCount()
```

提供 `InputCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransformBlock`（类型）

```cpp
class TransformBlock {
```

类型 `TransformBlock`：职责与用法见下列公开成员。

#### `TransformBlock::TransformBlock`（方法）

```cpp
explicit TransformBlock(Delegate<TOutput(const TInput&)> transformer, const DataflowBlockOptions& options = DataflowBlockOptions()) : transform(std::move(transformer)) , input(options.BoundedCapacity == 0 ? Channels::Channel<TInput>::CreateUnbounded() : Channels::Channel<TInput>::CreateBounded(op...
```

构造 `TransformBlock`：按参数初始化实例。

- 参数 `transformer`：输入参数 `transformer`。
- 参数 `options`：输入参数 `options`。
#### `TransformBlock::~TransformBlock`（方法）

```cpp
~TransformBlock()
```

提供 `~TransformBlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransformBlock::TransformBlock`（方法）

```cpp
TransformBlock(const TransformBlock&)
```

构造 `TransformBlock`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TransformBlock&`。
#### `TransformBlock::operator`（方法）

```cpp
TransformBlock& operator=(const TransformBlock&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `TransformBlock::Post`（方法）

```cpp
bool Post(const TInput& item)
```

提供 `Post` 相关的功能；具体语义见实现。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransformBlock::TryReceive`（方法）

```cpp
bool TryReceive(TOutput& item)
```

尝试完成 `TryReceive` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TransformBlock::Receive`（方法）

```cpp
bool Receive(TOutput& item)
```

提供 `Receive` 相关的功能；具体语义见实现。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransformBlock::Complete`（方法）

```cpp
void Complete()
```

提供 `Complete` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TransformBlock::IsCompleted`（方法）

```cpp
bool IsCompleted() const noexcept
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TransformBlock::WaitForCompletion`（方法）

```cpp
void WaitForCompletion()
```

等待所有输入处理完、输出被取空

- 返回：条件成立时返回 `true`，否则返回 `false`。