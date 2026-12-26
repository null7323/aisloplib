# ASL API 参考 · Reactive

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 5 |
| 类型 / 别名 | 49 |
| 方法 / 函数 | 178 |
| 字段 | 20 |
| 枚举值 | 0 |
| 符号总数 | 247 |
| 已文档化 | 247 |

## 头文件

- `ASL/Reactive/EventPerfKernels.h`
- `ASL/Reactive/Observable.h`
- `ASL/Reactive/Operators.h`
- `ASL/Reactive/Reactive.h`
- `ASL/Reactive/TimeOperators.h`

## ASL/Reactive/EventPerfKernels.h

#### `EventPerfKernels`（类型）

```cpp
class EventPerfKernels final {
```

事件缓冲扫描与窗口内核。

#### `EventPerfKernels::EventPerfKernels`（方法）

```cpp
EventPerfKernels()
```

静态类，禁止实例化。

#### `EventPerfKernels::EventPerfKernelsSlidingSum`（方法）

```cpp
static void EventPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `EventPerfKernels::EventPerfKernelsCountByte`（方法）

```cpp
static SizeType EventPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `EventPerfKernels::EventPerfKernelsHash64`（方法）

```cpp
static UInt64 EventPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Reactive/Observable.h

#### `Subscription`（类型）

```cpp
class Subscription {
```

类型 `Subscription`：职责与用法见下列公开成员。

#### `Subscription::Subscription`（方法）

```cpp
Subscription() noexcept
```

提供 `Subscription` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subscription::Subscription`（方法）

```cpp
explicit Subscription(Delegate<void()> action) : cancel(Memory::MakeShared<Delegate<void()>>(std::move(action)))
```

构造 `Subscription`：按参数初始化实例。

- 参数 `action`：输入参数 `action`。
#### `Subscription::Subscription`（方法）

```cpp
Subscription(Subscription&& other) noexcept : cancel(std::move(other.cancel))
```

提供 `Subscription` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subscription::operator`（方法）

```cpp
Subscription& operator=(Subscription&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Subscription::Subscription`（方法）

```cpp
Subscription(const Subscription&)
```

构造 `Subscription`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Subscription&`。
#### `Subscription::operator`（方法）

```cpp
Subscription& operator=(const Subscription&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Subscription::~Subscription`（方法）

```cpp
~Subscription()
```

提供 `~Subscription` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subscription::Unsubscribe`（方法）

```cpp
void Unsubscribe()
```

提供 `Unsubscribe` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subscription::IsSubscribed`（方法）

```cpp
bool IsSubscribed() const noexcept
```

判断 `IsSubscribed` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IObserver`（类型）

```cpp
class IObserver {
```

类型 `IObserver`：职责与用法见下列公开成员。

#### `IObserver::~IObserver`（方法）

```cpp
virtual ~IObserver()
```

提供 `~IObserver` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IObserver::OnNext`（方法）

```cpp
virtual void OnNext(const T& value)
```

提供 `OnNext` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IObserver::OnError`（方法）

```cpp
virtual void OnError(const Runtime::Exception& error)
```

提供 `OnError` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IObserver::OnCompleted`（方法）

```cpp
virtual void OnCompleted()
```

提供 `OnCompleted` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IObservable`（类型）

```cpp
class IObservable {
```

类型 `IObservable`：职责与用法见下列公开成员。

#### `IObservable::~IObservable`（方法）

```cpp
virtual ~IObservable()
```

提供 `~IObservable` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IObservable::Subscribe`（方法）

```cpp
virtual Subscription Subscribe(IObserver<T>& observer)
```

提供 `Subscribe` 相关的功能；具体语义见实现。

- 参数 `observer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousObserver`（类型）

```cpp
class AnonymousObserver final : public IObserver<T> {
```

类型 `AnonymousObserver`：职责与用法见下列公开成员。

#### `AnonymousObserver::NextHandler`（别名）

```cpp
using NextHandler = Delegate<void(const T&)>
```

别名 `NextHandler`：等价于声明中的目标类型。

#### `AnonymousObserver::ErrorHandler`（别名）

```cpp
using ErrorHandler = Delegate<void(const Runtime::Exception&)>
```

别名 `ErrorHandler`：等价于声明中的目标类型。

#### `AnonymousObserver::CompletedHandler`（别名）

```cpp
using CompletedHandler = Delegate<void()>
```

别名 `CompletedHandler`：等价于声明中的目标类型。

#### `AnonymousObserver::AnonymousObserver`（方法）

```cpp
AnonymousObserver(NextHandler next, ErrorHandler error, CompletedHandler completed) : onNext(std::move(next)) , onError(std::move(error)) , onCompleted(std::move(completed))
```

提供 `AnonymousObserver` 相关的功能；具体语义见实现。

- 参数 `next`：其类型与用途由方法签名决定。
- 参数 `error`：其类型与用途由方法签名决定。
- 参数 `completed`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

提供 `OnNext` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

提供 `OnError` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

提供 `OnCompleted` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subject`（类型）

```cpp
class Subject : public IObservable<T>, public IObserver<T> {
```

类型 `Subject`：职责与用法见下列公开成员。

#### `Subject::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `Subject::Subject`（方法）

```cpp
Subject()
```

提供 `Subject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subject::~Subject`（方法）

```cpp
~Subject() override
```

提供 `~Subject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subject::Subject`（方法）

```cpp
Subject(const Subject&)
```

构造 `Subject`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Subject&`。
#### `Subject::operator`（方法）

```cpp
Subject& operator=(const Subject&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Subject::ObserverCount`（方法）

```cpp
SizeType ObserverCount() const
```

提供 `ObserverCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subject::IsStopped`（方法）

```cpp
bool IsStopped() const
```

已经终止（完成或出错）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subject::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

提供 `Subscribe` 相关的功能；具体语义见实现。

- 参数 `observer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subject::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

提供 `OnNext` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subject::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

提供 `OnError` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Subject::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

提供 `OnCompleted` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BehaviorSubject`（类型）

```cpp
class BehaviorSubject final : public IObservable<T>, public IObserver<T> {
```

类型 `BehaviorSubject`：职责与用法见下列公开成员。

#### `BehaviorSubject::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `BehaviorSubject::BehaviorSubject`（方法）

```cpp
explicit BehaviorSubject(T initialValue) : latest(std::move(initialValue))
```

提供 `BehaviorSubject` 相关的功能；具体语义见实现。

- 参数 `initialValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BehaviorSubject::Value`（方法）

```cpp
T Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BehaviorSubject::ObserverCount`（方法）

```cpp
SizeType ObserverCount() const
```

提供 `ObserverCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BehaviorSubject::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

提供 `Subscribe` 相关的功能；具体语义见实现。

- 参数 `observer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BehaviorSubject::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

提供 `OnNext` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BehaviorSubject::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

提供 `OnError` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BehaviorSubject::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

提供 `OnCompleted` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousObservable`（类型）

```cpp
class AnonymousObservable final : public IObservable<T> {
```

类型 `AnonymousObservable`：职责与用法见下列公开成员。

#### `AnonymousObservable::SubscribeFunction`（别名）

```cpp
using SubscribeFunction = Delegate<Subscription(IObserver<T>&)>
```

别名 `SubscribeFunction`：等价于声明中的目标类型。

#### `AnonymousObservable::AnonymousObservable`（方法）

```cpp
explicit AnonymousObservable(SubscribeFunction function) : subscribeFunction(std::move(function))
```

提供 `AnonymousObservable` 相关的功能；具体语义见实现。

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousObservable::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

提供 `Subscribe` 相关的功能；具体语义见实现。

- 参数 `observer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Observable`（类型）

```cpp
struct Observable {
```

类型 `Observable`：职责与用法见下列公开成员。

#### `Observable::Create`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Create(SubscribeFunction function)
```

用"订阅时做什么"定义一个流

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Observable::Subscribe`（方法）

```cpp
static Subscription Subscribe(IObservable<T>& source, OnNext onNext)
```

用 lambda 订阅（onNext 必填，onError / onCompleted 可省）

- 参数 `source`：源对象或源数据。
- 参数 `onNext`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Observable::Subscribe`（方法）

```cpp
static Subscription Subscribe(IObservable<T>& source, OnNext onNext, OnError onError)
```

提供 `Subscribe` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `onNext`：其类型与用途由方法签名决定。
- 参数 `onError`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Observable::Subscribe`（方法）

```cpp
static Subscription Subscribe(IObservable<T>& source, OnNext onNext, OnError onError, OnCompleted onCompleted)
```

函数 `Subscribe`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `onNext`：输入参数 `onNext`。
- 参数 `onError`：输入参数 `onError`。
- 参数 `onCompleted`：输入参数 `onCompleted`。
- 返回：操作结果。
#### `Observable::Select`（方法）

```cpp
static auto Select(IObservable<T>& source, Selector selector) -> Memory::UniquePointer<IObservable<std::invoke_result_t<Selector, const T&>>>
```

映射

- 参数 `source`：源对象或源数据。
- 参数 `selector`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Observable::Where`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Where(IObservable<T>& source, Predicate predicate)
```

过滤

#### `Observable::Take`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Take(IObservable<T>& source, SizeType count)
```

只取前 count 个，取满后自动 OnCompleted

- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Observable::FromList`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> FromList(Container values)
```

依次发出容器里的元素，然后 OnCompleted

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Observable::Empty`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Empty()
```

空流：立刻 OnCompleted

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Reactive/Operators.h

#### `SkipObserver`（类型）

```cpp
class SkipObserver final : public IObserver<T> {
```

跳过前若干个值的观察者。

- 类型参数 `T`：元素类型。
#### `SkipObserver::SkipObserver`（方法）

```cpp
SkipObserver(IObserver<T>& target, SizeType count) : downstream(target) , remaining(count)
```

构造。

- 参数 `target`：下游。
- 参数 `count`：跳过的个数。
#### `SkipObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

转发（跳过期内的值丢弃）。

- 参数 `value`：元素。
#### `SkipObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

转发错误。

- 参数 `error`：异常。
#### `SkipObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

转发完成。

#### `DistinctObserver`（类型）

```cpp
class DistinctObserver final : public IObserver<T> {
```

去重观察者（线性表保存已见值）。

- 类型参数 `T`：元素类型。
#### `DistinctObserver::DistinctObserver`（方法）

```cpp
explicit DistinctObserver(IObserver<T>& target) : downstream(target)
```

构造。

- 参数 `target`：下游。
#### `DistinctObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

只转发第一次出现的值。

- 参数 `value`：元素。
#### `DistinctObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

转发错误。

- 参数 `error`：异常。
#### `DistinctObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

转发完成。

#### `ScanObserver`（类型）

```cpp
class ScanObserver final : public IObserver<T> {
```

累积观察者。

- 类型参数 `T`：输入元素类型。
- 类型参数 `TResult`：累积值类型。
#### `ScanObserver::Accumulator`（别名）

```cpp
using Accumulator = Delegate<TResult(TResult, const T&)>
```

累积函数类型。

#### `ScanObserver::ScanObserver`（方法）

```cpp
ScanObserver(IObserver<TResult>& target, TResult seed, Accumulator function) : downstream(target) , accumulated(std::move(seed)) , accumulator(std::move(function))
```

构造。

- 参数 `target`：下游。
- 参数 `seed`：初始值。
- 参数 `function`：累积函数。
#### `ScanObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

累积并转发。

- 参数 `value`：元素。
#### `ScanObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

转发错误。

- 参数 `error`：异常。
#### `ScanObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

转发完成。

#### `CountObserver`（类型）

```cpp
class CountObserver final : public IObserver<T> {
```

计数观察者。

- 类型参数 `T`：元素类型。
#### `CountObserver::CountObserver`（方法）

```cpp
explicit CountObserver(IObserver<SizeType>& target) : downstream(target)
```

构造。

- 参数 `target`：下游。
#### `CountObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

只计数。

- 参数 `value`：元素（未使用）。
#### `CountObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

转发错误。

- 参数 `error`：异常。
#### `CountObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

发出总数并完成。

#### `FirstObserver`（类型）

```cpp
class FirstObserver final : public IObserver<T> {
```

取第一个值后忽略其余。

- 类型参数 `T`：元素类型。
#### `FirstObserver::FirstObserver`（方法）

```cpp
explicit FirstObserver(IObserver<T>& target) : downstream(target)
```

构造。

- 参数 `target`：下游。
#### `FirstObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

取第一个值并立刻完成。

- 参数 `value`：元素。
#### `FirstObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

转发错误。

- 参数 `error`：异常。
#### `FirstObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

没有元素就完成时不发值。

#### `LastObserver`（类型）

```cpp
class LastObserver final : public IObserver<T> {
```

取最后一个值，完成时发出。

- 类型参数 `T`：元素类型。
#### `LastObserver::LastObserver`（方法）

```cpp
explicit LastObserver(IObserver<T>& target) : downstream(target)
```

构造。

- 参数 `target`：下游。
#### `LastObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

记录最新值。

- 参数 `value`：元素。
#### `LastObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

转发错误。

- 参数 `error`：异常。
#### `LastObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

发出最后一个值并完成。

#### `BufferObserver`（类型）

```cpp
class BufferObserver final : public IObserver<T> {
```

把元素按个数打包成列表。

- 类型参数 `T`：元素类型。
#### `BufferObserver::BufferObserver`（方法）

```cpp
BufferObserver(IObserver<Collections::List<T>>& target, SizeType count) : downstream(target) , size(count == 0 ? 1 : count)
```

构造。

- 参数 `target`：下游。
- 参数 `count`：每包元素个数，0 按 1 处理。
#### `BufferObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

攒够一包就发出。

- 参数 `value`：元素。
#### `BufferObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

转发错误。

- 参数 `error`：异常。
#### `BufferObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

把不满一包的部分发出，然后完成。

#### `MergeState`（类型）

```cpp
struct MergeState {
```

多个流共用的合并状态。

- 类型参数 `T`：元素类型。
#### `MergeState::downstream`（字段）

```cpp
IObserver<T>& downstream
```

下游观察者。

#### `MergeState::completed`（字段）

```cpp
SizeType completed
```

已完成的源个数。

#### `MergeState::total`（字段）

```cpp
SizeType total
```

源总数。

#### `MergeState::terminated`（字段）

```cpp
bool terminated = false
```

是否已经终止。

#### `MergeState::MergeState`（方法）

```cpp
MergeState(IObserver<T>& target, SizeType count) : downstream(target) , total(count)
```

构造。

- 参数 `target`：下游。
- 参数 `count`：源总数。
#### `MergeObserver`（类型）

```cpp
class MergeObserver final : public IObserver<T> {
```

合并观察者（多个实例共享同一状态）。

- 类型参数 `T`：元素类型。
#### `MergeObserver::MergeObserver`（方法）

```cpp
explicit MergeObserver(Memory::SharedPointer<MergeState<T>> shared) : state(std::move(shared))
```

构造。

- 参数 `shared`：共享状态。
#### `MergeObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

转发值。

- 参数 `value`：元素。
#### `MergeObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

任意源出错都立即终止。

- 参数 `error`：异常。
#### `MergeObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

全部源完成后才完成。

#### `ZipState`（类型）

```cpp
struct ZipState {
```

Zip 的共享状态：两边的待配对队列。

- 类型参数 `T1`：左侧元素类型。
- 类型参数 `T2`：右侧元素类型。
- 类型参数 `TResult`：结果类型。
#### `ZipState::downstream`（字段）

```cpp
IObserver<TResult>& downstream
```

下游观察者。

#### `ZipState::left`（字段）

```cpp
Collections::List<T1> left
```

左侧待配对值。

#### `ZipState::right`（字段）

```cpp
Collections::List<T2> right
```

右侧待配对值。

#### `ZipState::leftDone`（字段）

```cpp
bool leftDone = false
```

左侧是否完成。

#### `ZipState::rightDone`（字段）

```cpp
bool rightDone = false
```

右侧是否完成。

#### `ZipState::terminated`（字段）

```cpp
bool terminated = false
```

是否已终止。

#### `ZipState::TResult`（方法）

```cpp
Delegate<TResult(const T1&, const T2&)> selector
```

配对函数。

#### `ZipState::ZipState`（方法）

```cpp
ZipState(IObserver<TResult>& target, Delegate<TResult(const T1&, const T2&)> function) : downstream(target) , selector(std::move(function))
```

构造。

- 参数 `target`：下游。
- 参数 `function`：配对函数。
#### `ZipLeftObserver`（类型）

```cpp
class ZipLeftObserver final : public IObserver<T1> {
```

Zip 左侧观察者。

- 类型参数 `T1`：左侧元素类型。
- 类型参数 `T2`：右侧元素类型。
- 类型参数 `TResult`：结果类型。
#### `ZipLeftObserver::ZipLeftObserver`（方法）

```cpp
explicit ZipLeftObserver(Memory::SharedPointer<ZipState<T1, T2, TResult>> shared) : state(std::move(shared))
```

构造。

- 参数 `shared`：共享状态。
#### `ZipLeftObserver::OnNext`（方法）

```cpp
void OnNext(const T1& value) override
```

入队并尝试配对。

- 参数 `value`：元素。
#### `ZipLeftObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

出错即终止。

- 参数 `error`：异常。
#### `ZipLeftObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

左侧完成后，若无待配对值就结束。

#### `ZipRightObserver`（类型）

```cpp
class ZipRightObserver final : public IObserver<T2> {
```

Zip 右侧观察者。

- 类型参数 `T1`：左侧元素类型。
- 类型参数 `T2`：右侧元素类型。
- 类型参数 `TResult`：结果类型。
#### `ZipRightObserver::ZipRightObserver`（方法）

```cpp
explicit ZipRightObserver(Memory::SharedPointer<ZipState<T1, T2, TResult>> shared) : state(std::move(shared))
```

构造。

- 参数 `shared`：共享状态。
#### `ZipRightObserver::OnNext`（方法）

```cpp
void OnNext(const T2& value) override
```

入队并尝试配对。

- 参数 `value`：元素。
#### `ZipRightObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

出错即终止。

- 参数 `error`：异常。
#### `ZipRightObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

右侧完成后，若无待配对值就结束。

#### `CombineState`（类型）

```cpp
struct CombineState {
```

CombineLatest 的共享状态。

- 类型参数 `T1`：左侧元素类型。
- 类型参数 `T2`：右侧元素类型。
- 类型参数 `TResult`：结果类型。
#### `CombineState::downstream`（字段）

```cpp
IObserver<TResult>& downstream
```

下游观察者。

#### `CombineState::hasLeft`（字段）

```cpp
bool hasLeft = false
```

左侧是否已有值。

#### `CombineState::hasRight`（字段）

```cpp
bool hasRight = false
```

右侧是否已有值。

#### `CombineState::leftDone`（字段）

```cpp
bool leftDone = false
```

左侧是否完成。

#### `CombineState::rightDone`（字段）

```cpp
bool rightDone = false
```

右侧是否完成。

#### `CombineState::terminated`（字段）

```cpp
bool terminated = false
```

是否已终止。

#### `CombineState::TResult`（方法）

```cpp
Delegate<TResult(const T1&, const T2&)> selector
```

组合函数。

#### `CombineState::CombineState`（方法）

```cpp
CombineState(IObserver<TResult>& target, Delegate<TResult(const T1&, const T2&)> function) : downstream(target) , selector(std::move(function))
```

构造。

- 参数 `target`：下游。
- 参数 `function`：组合函数。
#### `CombineLeftObserver`（类型）

```cpp
class CombineLeftObserver final : public IObserver<T1> {
```

CombineLatest 左侧观察者。

- 类型参数 `T1`：左侧元素类型。
- 类型参数 `T2`：右侧元素类型。
- 类型参数 `TResult`：结果类型。
#### `CombineLeftObserver::CombineLeftObserver`（方法）

```cpp
explicit CombineLeftObserver(Memory::SharedPointer<CombineState<T1, T2, TResult>> shared) : state(std::move(shared))
```

构造。

- 参数 `shared`：共享状态。
#### `CombineLeftObserver::OnNext`（方法）

```cpp
void OnNext(const T1& value) override
```

更新左侧最新值，两侧都有值时发出组合结果。

- 参数 `value`：元素。
#### `CombineLeftObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

出错即终止。

- 参数 `error`：异常。
#### `CombineLeftObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

两侧都完成后结束。

#### `CombineRightObserver`（类型）

```cpp
class CombineRightObserver final : public IObserver<T2> {
```

CombineLatest 右侧观察者。

- 类型参数 `T1`：左侧元素类型。
- 类型参数 `T2`：右侧元素类型。
- 类型参数 `TResult`：结果类型。
#### `CombineRightObserver::CombineRightObserver`（方法）

```cpp
explicit CombineRightObserver(Memory::SharedPointer<CombineState<T1, T2, TResult>> shared) : state(std::move(shared))
```

构造。

- 参数 `shared`：共享状态。
#### `CombineRightObserver::OnNext`（方法）

```cpp
void OnNext(const T2& value) override
```

更新右侧最新值，两侧都有值时发出组合结果。

- 参数 `value`：元素。
#### `CombineRightObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

出错即终止。

- 参数 `error`：异常。
#### `CombineRightObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

两侧都完成后结束。

#### `CatchObserver`（类型）

```cpp
class CatchObserver final : public IObserver<T> {
```

Catch 观察者：出错时切换到备用流。

- 类型参数 `T`：元素类型。
#### `CatchObserver::FallbackFactory`（别名）

```cpp
using FallbackFactory = Delegate<Memory::UniquePointer<IObservable<T>>(const Runtime::Exception&)>
```

备用流工厂。

#### `CatchObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

转发值。

- 参数 `value`：元素。
#### `CatchObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

出错时订阅备用流，把错误吞掉。

- 参数 `error`：异常。
#### `CatchObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

转发完成。

#### `FinallyObserver`（类型）

```cpp
class FinallyObserver final : public IObserver<T> {
```

Finally 观察者：终态时执行一次动作。

- 类型参数 `T`：元素类型。
#### `FinallyObserver::FinallyObserver`（方法）

```cpp
FinallyObserver(IObserver<T>& target, Delegate<void()> hook) : downstream(target) , action(std::move(hook))
```

构造。

- 参数 `target`：下游。
- 参数 `hook`：终态动作。
#### `FinallyObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

转发值。

- 参数 `value`：元素。
#### `FinallyObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

先执行动作再转发错误。

- 参数 `error`：异常。
#### `FinallyObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

先执行动作再转发完成。

#### `ToVectorObserver`（类型）

```cpp
class ToVectorObserver final : public IObserver<T> {
```

收集所有元素，完成时发出一个列表。

- 类型参数 `T`：元素类型。
#### `ToVectorObserver::ToVectorObserver`（方法）

```cpp
explicit ToVectorObserver(IObserver<Collections::List<T>>& target) : downstream(target)
```

构造。

- 参数 `target`：下游。
#### `ToVectorObserver::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

收集。

- 参数 `value`：元素。
#### `ToVectorObserver::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

转发错误。

- 参数 `error`：异常。
#### `ToVectorObserver::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

发出收集结果并完成。

#### `Operators`（类型）

```cpp
struct Operators {
```

响应式操作符集合（全部同步执行）。

#### `Operators::Make`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Make( Delegate<Subscription(IObserver<T>&)> function)
```

用一个订阅函数包装成可观察对象。

- 参数 `function`：订阅函数。
- 类型参数 `T`：元素类型。
- 返回：新的可观察对象。
#### `Operators::Skip`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Skip(IObservable<T>& source, SizeType count)
```

跳过前 个元素。

- 参数 `source`：源流。
- 参数 `count`：跳过的个数。
- 类型参数 `T`：元素类型。
- 返回：新的可观察对象。
#### `Operators::Distinct`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Distinct(IObservable<T>& source)
```

按相等去重（保留首次出现的顺序）。

- 参数 `source`：源流。
- 类型参数 `T`：元素类型。
- 返回：新的可观察对象。
#### `Operators::Scan`（方法）

```cpp
static Memory::UniquePointer<IObservable<TResult>> Scan( IObservable<T>& source, TResult seed, Accumulator accumulator)
```

累积（每次累积都发一个值）。

- 参数 `source`：源流。
- 参数 `seed`：初始值。
- 参数 `accumulator`：累积函数。
- 类型参数 `T`：输入元素类型。
- 类型参数 `TResult`：累积值类型。
- 返回：新的可观察对象。
#### `Operators::Count`（方法）

```cpp
static Memory::UniquePointer<IObservable<SizeType>> Count(IObservable<T>& source)
```

统计元素个数，完成时发出总数。

- 参数 `source`：源流。
- 类型参数 `T`：元素类型。
- 返回：只含一个 SizeType 的流。
#### `Operators::First`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> First(IObservable<T>& source)
```

只取第一个元素。

- 参数 `source`：源流。
- 类型参数 `T`：元素类型。
- 返回：最多一个元素的流。
#### `Operators::Last`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Last(IObservable<T>& source)
```

只取最后一个元素。

- 参数 `source`：源流。
- 类型参数 `T`：元素类型。
- 返回：最多一个元素的流。
#### `Operators::Buffer`（方法）

```cpp
static Memory::UniquePointer<IObservable<Collections::List<T>>> Buffer( IObservable<T>& source, SizeType size)
```

每 个元素打成一包。

- 参数 `source`：源流。
- 参数 `size`：每包元素个数。
- 类型参数 `T`：元素类型。
- 返回：元素为列表的流。
#### `Operators::Merge`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Merge(IObservable<T>& left, IObservable<T>& right)
```

并行合并两个同类型流，全部完成后才完成。

- 参数 `left`：第一个源。
- 参数 `right`：第二个源。
- 类型参数 `T`：元素类型。
- 返回：合并后的流。
#### `Operators::Zip`（方法）

```cpp
static auto Zip(IObservable<T1>& left, IObservable<T2>& right, Selector selector) -> Memory::UniquePointer<IObservable<std::invoke_result_t<Selector, const T1&, const T2&>>>
```

按下标配对两个流，任一侧不足时结束。

- 参数 `left`：第一个源。
- 参数 `right`：第二个源。
- 参数 `selector`：配对函数。
- 类型参数 `T1`：左侧元素类型。
- 类型参数 `T2`：右侧元素类型。
- 类型参数 `Selector`：配对函数类型。
- 返回：配对结果的流。
#### `Operators::CombineLatest`（方法）

```cpp
static auto CombineLatest(IObservable<T1>& left, IObservable<T2>& right, Selector selector) -> Memory::UniquePointer<IObservable<std::invoke_result_t<Selector, const T1&, const T2&>>>
```

两侧都有值之后，每次任一变化都发出组合结果。

- 参数 `left`：第一个源。
- 参数 `right`：第二个源。
- 参数 `selector`：组合函数。
- 类型参数 `T1`：左侧元素类型。
- 类型参数 `T2`：右侧元素类型。
- 类型参数 `Selector`：组合函数类型。
- 返回：组合结果的流。
#### `Operators::Concat`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Concat(IObservable<T>& left, IObservable<T>& right)
```

先跑完第一个流，再订阅第二个流。

- 参数 `left`：第一个源。
- 参数 `right`：第二个源。
- 类型参数 `T`：元素类型。
- 返回：串行拼接的流。
#### `Operators::Catch`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Catch( IObservable<T>& source, Delegate<Memory::UniquePointer<IObservable<T>>(const Runtime::Exception&)> handler)
```

出错时切换到备用流。

- 参数 `source`：源流。
- 参数 `handler`：由异常生成备用流的函数。
- 类型参数 `T`：元素类型。
- 返回：容错后的流。
#### `Operators::Finally`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Finally(IObservable<T>& source, Delegate<void()> action)
```

在完成或出错时执行一次动作。

- 参数 `source`：源流。
- 参数 `action`：终态动作。
- 类型参数 `T`：元素类型。
- 返回：带终态钩子的流。
#### `Operators::ToVector`（方法）

```cpp
static Memory::UniquePointer<IObservable<Collections::List<T>>> ToVector( IObservable<T>& source)
```

收集所有元素，完成时发出一个列表。

- 参数 `source`：源流。
- 类型参数 `T`：元素类型。
- 返回：只含一个列表的流。
## ASL/Reactive/TimeOperators.h

#### `Timestamped`（类型）

```cpp
struct Timestamped {
```

把元素值与其"被观察到时的虚拟时刻"打包成一个可拷贝的小结构。

- 类型参数 `T`：被包装的元素类型，必须可默认构造且可拷贝。
- 说明：时刻单位是毫秒，取值来自注入的 `VirtualTimeScheduler::NowMs()`， 而不是系统时钟；因此同一段用例重复执行会得到完全相同的时间戳。 没有调度器就没有可比较的时间轴，所以 `TimeOperators::Timestamp` 要求调用方显式传入调度器，不提供"用系统时钟兜底"的重载。
#### `Timestamped::TimestampMs`（字段）

```cpp
Int64 TimestampMs
```

该值到达时间戳操作符时调度器的读数，单位毫秒。

#### `VirtualTimeScheduler`（类型）

```cpp
class VirtualTimeScheduler final {
```

可手动推进的虚拟时钟：登记到期回调，由调用方决定时间何时前进。

- 说明：时间语义：时钟是单个 `Int64` 毫秒计数，只有 `AdvanceBy` 与 `RunUntilIdle` 会修改它；`Schedule(delay, action)` 的到期时间是 `NowMs() + delay`，`delay` 为负时按 0 处理（即"当前这一轮"）。 确定性顺序：所有待办项按 (到期时间, 登记序号) 升序执行，登记序号单调 递增，因此同一时刻登记的多个项严格按登记顺序（FIFO）执行，不依赖容器 布局或堆实现。 重入语义：回调执行期间可以继续 `Schedule` / `Cancel`。若新登记 项的到期时间不晚于"本轮推进的目标时刻"，它会在本次 `AdvanceBy` / `RunUntilIdle` 内继续被取出执行；这既是定时器 自我续期的实现方式（采样、周期重试），也意味着回调里 `Schedule(0, …)` 会立即在同一轮内递归执行——需要"下一轮"语义时请给正的延迟。 句柄契约：`Schedule` 返回的句柄在 `Clear` 之后不会被复用 （编号继续单调递增），因此陈旧的句柄不会误取消新任务； `Cancel` 对不存在或已执行的句柄返回 false。
#### `VirtualTimeScheduler::VirtualTimeScheduler`（方法）

```cpp
VirtualTimeScheduler()
```

构造一个停在 t=0、队列为空的调度器。

#### `VirtualTimeScheduler::VirtualTimeScheduler`（方法）

```cpp
VirtualTimeScheduler(const VirtualTimeScheduler&)
```

构造 `VirtualTimeScheduler`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const VirtualTimeScheduler&`。
#### `VirtualTimeScheduler::operator`（方法）

```cpp
VirtualTimeScheduler& operator=(const VirtualTimeScheduler&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const VirtualTimeScheduler&`。
- 返回：操作结果。
#### `VirtualTimeScheduler::NowMs`（方法）

```cpp
Int64 NowMs() const noexcept
```

当前虚拟时刻，单位毫秒；初始为 0，只会因推进而增大。

- 返回：单调不减的毫秒计数。
#### `VirtualTimeScheduler::Schedule`（方法）

```cpp
UInt64 Schedule(Int64 delayMs, Delegate<void()> action)
```

登记一个在 之后执行的回调。

- 参数 `delayMs`：相对当前时刻的延迟，单位毫秒；负值按 0 处理。
- 参数 `action`：到期时执行的闭包；空闭包也会占位并计入执行数。
- 返回：取消句柄，可交给 `Cancel`；句柄不会重复。
- 说明：只登记不执行：时间不会自己前进，必须由调用方推进。到期时刻相同 的项按登记顺序执行，因此"同一毫秒内的多步操作"完全可预测。
#### `VirtualTimeScheduler::Cancel`（方法）

```cpp
bool Cancel(UInt64 handle)
```

撤销一个尚未执行的登记项。

- 参数 `handle`：`Schedule` 返回的句柄。
- 返回：撤销成功返回 true；句柄不存在或已执行返回 false。
- 说明：可以安全地在任何回调里调用；撤销会立刻释放闭包捕获的资源。
#### `VirtualTimeScheduler::AdvanceBy`（方法）

```cpp
SizeType AdvanceBy(Int64 deltaMs)
```

把时钟向前推进，并按到期顺序执行期间到期的全部项。

- 参数 `deltaMs`：推进的毫秒数；负值按 0 处理（等价于只执行当前到期项）。
- 返回：本轮实际执行的回调个数（含回调里新登记且已到期的项）。
- 说明：目标的到期时间严格大于 `now + deltaMs` 的项会被留下；本轮结束时 时钟一定停在 `now + deltaMs`，即使中途没有执行任何项。 执行回调期间时钟停在该项的到期时刻，因此回调里 `NowMs()` 读到的是 "这一段被推进到的时间"，而不是推进结束时间——时间戳、采样都能据此对齐。
#### `VirtualTimeScheduler::RunUntilIdle`（方法）

```cpp
SizeType RunUntilIdle(SizeType maxSteps = 100000)
```

连续推进直到队列为空，用于"把定时行为一次性跑完"的测试。

- 参数 `maxSteps`：最多执行的回调个数，防止自我续期的定时器造成死循环。
- 返回：实际执行的回调个数；达到 时提前返回。
- 说明：每次执行后都检查步数上限，因此上限是"执行次数"而不是"时间跨度"。 返回时队列可能仍有剩余项（被上限截断），可以用 `PendingCount` 判断。
#### `VirtualTimeScheduler::PendingCount`（方法）

```cpp
SizeType PendingCount() const noexcept
```

尚未执行的登记项数量。

- 返回：队列长度；已取消或已执行的项不计入。
#### `VirtualTimeScheduler::Clear`（方法）

```cpp
void Clear()
```

丢弃全部待办项并把时钟归零，用于复用同一个调度器跑下一段用例。

- 说明：被丢弃的闭包在调用内析构，它们捕获的订阅状态随之释放；已经发出的句柄 全部失效。句柄与序号计数**不**归零，避免旧句柄误伤新登记项。
#### `Ticket`（类型）

```cpp
struct Ticket {
```

定时回调与订阅状态之间的"存活票据"。

- 说明：调度器里的闭包只捕获票据与一个裸指针，不持有观察者状态的强引用， 因此不会出现"状态持有自己的 shared_ptr"这种自引用环。退订时 `Expire` 把票据置为失效并撤销尚未执行的定时项；万一某个定时项 仍被执行（例如已经在执行中），闭包看到失效票据就直接返回， 不会触碰已析构的状态对象。
#### `Ticket::alive`（字段）

```cpp
bool alive = true
```

状态对象是否还活着；失效后定时闭包一律变成空操作。

#### `Ticket::timer`（字段）

```cpp
UInt64 timer
```

当前挂着的单次定时项句柄，0 表示没有。

#### `Ticket::scheduler`（字段）

```cpp
VirtualTimeScheduler* scheduler = nullptr
```

票据所属的调度器；为 nullptr 时不会尝试撤销定时项。

#### `Ticket::CancelTimer`（方法）

```cpp
void CancelTimer()
```

撤销尚未执行的定时项，但保持票据有效。

#### `Ticket::Expire`（方法）

```cpp
void Expire()
```

标记状态对象已失效，并撤销它的定时项。

#### `MakeTicket`（方法）

```cpp
inline Memory::SharedPointer<Ticket> MakeTicket(VirtualTimeScheduler& scheduler)
```

为某个调度器创建一张有效票据。

- 参数 `scheduler`：票据绑定的虚拟时钟。
- 返回：持有该调度器指针的新票据。
#### `ThrottleSource`（类型）

```cpp
class ThrottleSource final : public IObservable<T> {
```

节流操作符：放行一个元素后开一个 `windowMs` 宽的窗口，窗口内的元素全部丢弃。

- 类型参数 `T`：元素类型，必须可拷贝。
- 说明：时间语义：第一个元素到达时**立即**向下游转发（不等待、不缓冲），随后向 调度器登记 `windowMs` 的到期项；该项到期后窗口关闭，下一个元素才能 通过。因此 t=0/50/120/130 推 1/2/3/4（窗口 100）时，1 通过并开窗 [0,100)，2 落在窗口内被丢弃，3 在窗口关闭后通过并开窗 [120,220)， 4 再次被丢弃 —— 下游收到 1、3。 订阅时机：每次 `Subscribe` 都创建独立的窗口状态，因此同一个 `ThrottleSource` 可以同时被多个观察者订阅且互不干扰。 退订时机：退订时窗口状态被标记失效并撤销未到期的定时项；此后上游再推值 也不会回调下游。若下游在 `OnNext` 里退订，本次回调之后不会再开窗。 失败语义：错误与完成都立即透传并关闭窗口；完成后不再接受元素。 `windowMs` 为负时按 0 处理（窗口立即关闭，退化为直通）。
#### `ThrottleSource::ThrottleSource`（方法）

```cpp
ThrottleSource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 window) : source(sourceStream) , scheduler(timeScheduler) , windowMs(window < 0 ? 0 : window)
```

构造节流操作符。

- 参数 `sourceStream`：上游流，按引用持有，不参与生命周期管理。
- 参数 `timeScheduler`：虚拟时钟，窗口到期由它推进。
- 参数 `window`：窗口宽度，单位毫秒；负值按 0 处理。
#### `ThrottleSource::Create`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Create( IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 window)
```

创建节流操作符的工厂，返回类型与 `Operators` 的其它组合子一致。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟。
- 参数 `window`：窗口宽度，单位毫秒。
- 返回：新的可观察对象，由调用方持有。
#### `ThrottleSource::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

订阅上游并安装节流窗口。

- 参数 `observer`：下游观察者；由调用方保证其寿命覆盖订阅期。
- 返回：订阅句柄，析构即退订并撤销待到期窗口。
#### `DebounceSource`（类型）

```cpp
class DebounceSource final : public IObservable<T> {
```

防抖操作符：每次新元素都重置计时器，静默满 `periodMs` 才转发最新值。

- 类型参数 `T`：元素类型，必须可默认构造且可拷贝。
- 说明：时间语义：元素到达时只记录下来（不转发）并向调度器登记 `periodMs` 的到期项；期间若来了新元素，旧到期项被撤销、重新计时。 到期项真正执行时才把"最新的那一个"转发出去，因此快速连续的值只留最后一个。 例如 t=0/50/120 推 1/2/3（周期 100）时，计时器依次被重置到 100/150/220， 只有 t=220 的那次到期生效，下游收到 3。 终止语义：源 `OnCompleted` 时若有未决值，**立即**转发该值再转发完成， 不等待剩余静默期（与 .NET 的 Throttle/Debounce 一致），随后撤销定时项； 源 `OnError` 则丢弃未决值直接透传错误。 退订时机：退订会撤销未到期的定时项并让状态失效，未决值随之丢弃。 `periodMs` 为负时按 0 处理（等价于直通，但通过定时项执行， 仍需要一次时间推进才会发出）。
#### `DebounceSource::DebounceSource`（方法）

```cpp
DebounceSource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 period) : source(sourceStream) , scheduler(timeScheduler) , periodMs(period < 0 ? 0 : period)
```

构造防抖操作符。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟，决定静默期何时结束。
- 参数 `period`：静默期长度，单位毫秒；负值按 0 处理。
#### `DebounceSource::Create`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Create( IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 period)
```

创建防抖操作符的工厂。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟。
- 参数 `period`：静默期长度，单位毫秒。
- 返回：新的可观察对象。
#### `DebounceSource::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

订阅上游并安装防抖计时器。

- 参数 `observer`：下游观察者。
- 返回：订阅句柄，析构即撤销未到期的定时项。
#### `DelaySource`（类型）

```cpp
class DelaySource final : public IObservable<T> {
```

延迟操作符：把每个元素与完成信号都后移 `delayMs` 再转发。

- 类型参数 `T`：元素类型，必须可拷贝（延迟期间要保存一份副本）。
- 说明：时间语义：收到元素时立刻向调度器登记 `delayMs` 的到期项并把值拷贝进去； 下游只在到期项执行时看到它。由于调度器按 (到期时间, 登记序号) 排序， 同一时刻到期的多个延迟值严格保持上游的先后顺序，不会重排。 因此 t=0 连续推 1/2/3 后，下游在 t<100 时一个值都收不到； `AdvanceBy(100)` 一次性执行三个到期项，下游按 1、2、3 顺序收到。 终止语义：完成信号同样延迟 `delayMs`，且它的登记序号晚于所有已登记的 值，所以"值先到、完成后到"的顺序天然保持。错误信号**不**延迟，立即透传 （与 Rx.NET 的 Delay 一致），此时尚未到期的值被丢弃。 退订时机：退订让票据失效并撤销最后一次登记的定时项；残留的到期项在被 调度到时会看到失效票据而直接返回，不会回调已销毁的状态。
#### `DelaySource::DelaySource`（方法）

```cpp
DelaySource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 delay) : source(sourceStream) , scheduler(timeScheduler) , delayMs(delay < 0 ? 0 : delay)
```

构造延迟操作符。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟，负责把到期项放到未来执行。
- 参数 `delay`：延迟时长，单位毫秒；负值按 0 处理（仍需一次推进才转发）。
#### `DelaySource::Create`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Create( IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 delay)
```

创建延迟操作符的工厂。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟。
- 参数 `delay`：延迟时长，单位毫秒。
- 返回：新的可观察对象。
#### `DelaySource::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

订阅上游，把所有信号登记到延迟队列。

- 参数 `observer`：下游观察者。
- 返回：订阅句柄，析构即让残留的延迟项变成空操作。
#### `SampleSource`（类型）

```cpp
class SampleSource final : public IObservable<T> {
```

采样操作符：每隔 `intervalMs` 取"自上次采样以来最新的值"，无新值则不发。

- 类型参数 `T`：元素类型，必须可默认构造且可拷贝。
- 说明：时间语义：订阅时即登记第一个采样点 `now + intervalMs`，以后每个采样点 结束后再登记下一个（自我续期的周期定时器）。采样点若发现"距上次采样后 没有新元素"，就一个值都不发；有则只发最新的那一个，中间值被丢弃。 因此区间 0..300 毫秒、间隔 100 时恰好有 100/200/300 三个采样点；若每个 采样点之前都推过值，下游就收到 3 个值，`Emitted()` 返回 3。 计数语义：`Emitted()` 统计本对象累计发出的采样值个数，每次 `Subscribe` 开始时清零；多个订阅共享同一个计数器，便于测试断言。 终止语义：源完成时如果有未采样的新值，先把它发出再完成（否则最后一个值 会永久丢失）；源出错则直接透传错误并撤销周期定时器。 `intervalMs` 小于等于 0 时按 1 毫秒处理，避免自我续期变成同一时刻的死循环。
#### `SampleSource::SampleSource`（方法）

```cpp
SampleSource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 interval) : source(sourceStream) , scheduler(timeScheduler) , intervalMs(interval <= 0 ? 1 : interval) , emitted(Memory::MakeShared<UInt64>(0))
```

构造采样操作符。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟，决定采样点。
- 参数 `interval`：采样间隔，单位毫秒；小于等于 0 时按 1 处理。
#### `SampleSource::Create`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Create( IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 interval)
```

创建采样操作符的工厂。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟。
- 参数 `interval`：采样间隔，单位毫秒。
- 返回：新的可观察对象。
#### `SampleSource::Emitted`（方法）

```cpp
UInt64 Emitted() const noexcept
```

已经发出的采样值个数，供测试做精确断言。

- 返回：自最近一次 `Subscribe` 以来的累计值。
#### `SampleSource::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

订阅上游并启动周期采样。

- 参数 `observer`：下游观察者。
- 返回：订阅句柄，析构即撤销下一次采样点。
#### `TimeoutSource`（类型）

```cpp
class TimeoutSource final : public IObservable<T> {
```

超时操作符：连续 `timeoutMs` 毫秒没有新元素就以错误终止整条流。

- 类型参数 `T`：元素类型，必须可拷贝（转发时按引用传，无需额外约束）。
- 说明：时间语义：订阅时立即登记 `now + timeoutMs` 的到期项；每收到一个元素就 撤销旧项并重新登记，因此它度量的是"相邻两次元素的间隔"而不是整条流的时长。 到期项执行时说明这段时间内没有元素，于是向下游发 `Runtime::TimeoutException` 并**主动退订上游**，之后不再有任何信号。 失败语义：超时是终态，只能出现一次；上游自己的错误优先（若错误先到， 定时项被撤销，不会再补一个超时错误）。完整消息里带上超时毫秒数，便于定位。 退订时机：下游退订时撤销定时项并退订上游；超时触发时同样先退订上游 再回调下游，保证下游的 `OnError` 里不会再收到值。 `timeoutMs` 为负时按 0 处理（下一次推进时间即超时）。
#### `TimeoutSource::TimeoutSource`（方法）

```cpp
TimeoutSource(IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 timeout) : source(sourceStream) , scheduler(timeScheduler) , timeoutMs(timeout < 0 ? 0 : timeout)
```

构造超时操作符。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟，决定何时判定超时。
- 参数 `timeout`：允许的最大静默间隔，单位毫秒；负值按 0 处理。
#### `TimeoutSource::Create`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Create( IObservable<T>& sourceStream, VirtualTimeScheduler& timeScheduler, Int64 timeout)
```

创建超时操作符的工厂。

- 参数 `sourceStream`：上游流。
- 参数 `timeScheduler`：虚拟时钟。
- 参数 `timeout`：允许的最大静默间隔，单位毫秒。
- 返回：新的可观察对象。
#### `TimeoutSource::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

订阅上游并启动静默计时。

- 参数 `observer`：下游观察者。
- 返回：订阅句柄，析构即撤销计时并退订上游。
#### `RetrySource`（类型）

```cpp
class RetrySource final : public IObservable<T> {
```

重试操作符：源出错时丢弃错误，延迟 `retryDelayMs` 后用一个全新的源重订阅。

- 类型参数 `T`：元素类型。
- 说明：计数语义：`Attempts()` 是"当前订阅已发起的订阅次数"，首次订阅即 1。 `maxRetries` 是允许的**额外**次数，因此 `maxRetries = 2` 时最多 订阅 3 次（首次 + 2 次重试）；第 3 次仍失败就把该错误透传给下游。 时间语义：每次重试都通过调度器登记 `retryDelayMs` 的到期项， **即使延迟为 0 也不会同步递归重订阅**——重试发生在下一次时间推进时。 这样既避免"源在订阅里同步失败"导致的无限递归，也让重试时刻完全可断言。 源的生命周期：每次重试都由工厂创建新的可观察对象，旧的先退订再销毁， 因此每个源实例只被使用一次；工厂返回空指针时视为配置错误，立即以 `Runtime::InvalidOperationException` 终止。 退订时机：下游退订会撤销待执行的重试定时项并退订当前源；此后工厂不会再 被调用，`Attempts()` 保持退订时的读数。中途成功完成或最终透传错误 也会撤销定时项，不会出现"完成后又重订阅"。
#### `RetrySource::SourceFactory`（别名）

```cpp
using SourceFactory = Delegate<Memory::UniquePointer<IObservable<T>>()>
```

源工厂：每次调用都要返回一个尚未被订阅的全新流。

#### `RetrySource::RetrySource`（方法）

```cpp
RetrySource(SourceFactory sourceFactory, VirtualTimeScheduler& timeScheduler, UInt32 maxRetries, Int64 retryDelayMs) : core(Memory::MakeShared<Core>(std::move(sourceFactory), timeScheduler, maxRetries, retryDelayMs))
```

构造重试操作符。

- 参数 `sourceFactory`：生成新源的工厂，必须能重复调用。
- 参数 `timeScheduler`：虚拟时钟，决定重试时刻。
- 参数 `maxRetries`：允许的额外订阅次数；0 表示出错即终止。
- 参数 `retryDelayMs`：两次订阅之间的退避时长，单位毫秒。
#### `RetrySource::Create`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Create( SourceFactory sourceFactory, VirtualTimeScheduler& timeScheduler, UInt32 maxRetries, Int64 retryDelayMs)
```

创建重试操作符的工厂。

- 参数 `sourceFactory`：生成新源的工厂。
- 参数 `timeScheduler`：虚拟时钟。
- 参数 `maxRetries`：允许的额外订阅次数。
- 参数 `retryDelayMs`：退避时长，单位毫秒。
- 返回：新的可观察对象。
#### `RetrySource::Attempts`（方法）

```cpp
UInt32 Attempts() const noexcept
```

当前订阅已经发起的订阅次数（首次订阅即为 1），供测试断言。

- 返回：已发起的订阅次数；退订后保持最后读数。
#### `RetrySource::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

订阅第一个源，并接管后续的重试流程。

- 参数 `observer`：下游观察者。
- 返回：订阅句柄，析构即撤销待执行的重试并退订当前源。
- 说明：本对象同一时刻只服务一个订阅：第二次 `Subscribe` 会重置计数并覆盖 第一个订阅的下游。需要多路并行时请为每路各自创建一个 `RetrySource`。
#### `ReplaySubject`（类型）

```cpp
class ReplaySubject final : public IObservable<T>, public IObserver<T> {
```

记住最近若干个元素的主题：新订阅者先按序收到缓冲区内容，再收到后续的实时值。

- 类型参数 `T`：元素类型，必须可默认构造且可拷贝。
- 说明：缓冲语义：容量为 `bufferSize`，满了淘汰最旧的一个；容量为 0 时按 1 处理（至少保留最新值），因此"完全不留历史"请用普通 `Subject`。 时间窗口：`scheduler` 非空且 `windowMs > 0` 时，一条记录在 缓冲区里待满 `windowMs` 毫秒即视为过期。淘汰是**惰性**的——只在 `OnNext`、`Subscribe` 与 `BufferedCount` 被调用时清理， 因为本模块没有后台线程，也没有内部定时器；时间只由调度器推进。 回放时机：`Subscribe` 先把观察者登记进订阅表，再把缓冲区快照逐条 回放，因此在回放期间上游若继续推值，新值排在这批快照之后到达，不会丢失 （下游可能看到"实时值紧接在快照之后"，但不会漏值）。 终止语义：主题完成/出错后，新订阅者先收完缓冲区快照，再立即收到同样的 终止信号；之后的 `OnNext` 一律忽略。错误在订阅时会以 `Runtime::InvalidOperationException` 复现消息（与 `Subject` 一致）， 因为 `Exception` 持有消息字符串，可以跨订阅重建。 线程模型：与整个时间模块一致，非线程安全；订阅表不设互斥量，要求所有 调用来自同一线程。
#### `ReplaySubject::ValueType`（别名）

```cpp
using ValueType = T
```

元素类型，便于下游泛型代码取用。

#### `ReplaySubject::ReplaySubject`（方法）

```cpp
explicit ReplaySubject(SizeType bufferSize, VirtualTimeScheduler* timeScheduler = nullptr, Int64 window = 0) : capacity(bufferSize == 0 ? 1 : bufferSize) , scheduler(timeScheduler) , windowMs(window)
```

构造回放主题。

- 参数 `bufferSize`：最多保留的元素个数；0 按 1 处理。
- 参数 `timeScheduler`：可选的虚拟时钟；只有同时给出正的 `windowMs` 才会按时间淘汰。
- 参数 `window`：记录有效期，单位毫秒；小于等于 0 表示只按条数淘汰。
#### `ReplaySubject::BufferedCount`（方法）

```cpp
SizeType BufferedCount() const noexcept
```

缓冲区里当前有效的记录条数（会先清理过期项）。

- 返回：不超过 `bufferSize` 的记录数。
#### `ReplaySubject::ObserverCount`（方法）

```cpp
SizeType ObserverCount() const noexcept
```

当前订阅者数量，不含已经终止的情况。

- 返回：订阅表长度。
#### `ReplaySubject::IsStopped`（方法）

```cpp
bool IsStopped() const noexcept
```

主题是否已经终止（完成或出错）。

- 返回：已终止返回 true。
#### `ReplaySubject::OnNext`（方法）

```cpp
void OnNext(const T& value) override
```

把值写入缓冲并转发给所有当前订阅者。

- 参数 `value`：上游元素，会先拷贝进缓冲区。
#### `ReplaySubject::OnError`（方法）

```cpp
void OnError(const Runtime::Exception& error) override
```

以错误终止主题，并把错误转发给当前订阅者。

- 参数 `error`：错误原因，其消息会被保存以便复现给迟到的订阅者。
#### `ReplaySubject::OnCompleted`（方法）

```cpp
void OnCompleted() override
```

正常完成主题，并把完成信号转发给当前订阅者。

#### `ReplaySubject::Subscribe`（方法）

```cpp
Subscription Subscribe(IObserver<T>& observer) override
```

订阅：先回放缓冲区快照，再接收后续实时值。

- 参数 `observer`：下游观察者，必须比返回的订阅句柄活得久。
- 返回：订阅句柄；若主题已终止，返回空句柄（终止信号已同步发出）。
#### `TimeOperators`（类型）

```cpp
struct TimeOperators {
```

时间相关操作符的静态工厂，返回风格与 `Operators` 一致。

- 说明：全部工厂都要求调用方显式给出 `VirtualTimeScheduler`：本模块不读系统时钟， 时间只在调用方推进调度器时前进。返回的可观察对象持有上游与调度器的引用， 三者寿命需满足"调度器不短于订阅、订阅不短于下游观察者"。
#### `TimeOperators::Throttle`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Throttle( IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 windowMs)
```

节流：窗口内只放行第一个元素，其余丢弃。

- 参数 `source`：上游流。
- 参数 `scheduler`：虚拟时钟。
- 参数 `windowMs`：窗口宽度，单位毫秒；负值按 0 处理。
- 类型参数 `T`：元素类型。
- 返回：节流后的流。
#### `TimeOperators::Debounce`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Debounce( IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 periodMs)
```

防抖：静默满 后只发出最新的那个元素。

- 参数 `source`：上游流。
- 参数 `scheduler`：虚拟时钟。
- 参数 `periodMs`：静默期长度，单位毫秒；负值按 0 处理。
- 类型参数 `T`：元素类型。
- 返回：防抖后的流。
#### `TimeOperators::Delay`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Delay( IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 delayMs)
```

延迟：所有元素与完成信号后移 ，顺序不变。

- 参数 `source`：上游流。
- 参数 `scheduler`：虚拟时钟。
- 参数 `delayMs`：延迟时长，单位毫秒；负值按 0 处理。
- 类型参数 `T`：元素类型。
- 返回：延迟后的流。
#### `TimeOperators::Sample`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Sample( IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 intervalMs)
```

采样：每隔 发出期间最新的值，无新值则不发出。

- 参数 `source`：上游流。
- 参数 `scheduler`：虚拟时钟。
- 参数 `intervalMs`：采样间隔，单位毫秒；小于等于 0 时按 1 处理。
- 类型参数 `T`：元素类型。
- 返回：采样后的流；需要计数时直接用 `SampleSource` 的 `Emitted()`。
#### `TimeOperators::Timeout`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Timeout( IObservable<T>& source, VirtualTimeScheduler& scheduler, Int64 timeoutMs)
```

超时：静默超过 就以 `TimeoutException` 终止。

- 参数 `source`：上游流。
- 参数 `scheduler`：虚拟时钟。
- 参数 `timeoutMs`：允许的最大静默间隔，单位毫秒；负值按 0 处理。
- 类型参数 `T`：元素类型。
- 返回：带超时保护的流。
#### `TimeOperators::Retry`（方法）

```cpp
static Memory::UniquePointer<IObservable<T>> Retry( typename RetrySource<T>::SourceFactory sourceFactory, VirtualTimeScheduler& scheduler, UInt32 maxRetries, Int64 retryDelayMs)
```

重试：出错后延迟重订阅新源，最多 次。

- 参数 `sourceFactory`：返回全新源的工厂，会被重复调用。
- 参数 `scheduler`：虚拟时钟，决定重试时刻。
- 参数 `maxRetries`：允许的额外订阅次数。
- 参数 `retryDelayMs`：退避时长，单位毫秒。
- 类型参数 `T`：元素类型。
- 返回：带回退重试的流；需要计数时直接用 `RetrySource` 的 `Attempts()`。
#### `TimeOperators::Timestamp`（方法）

```cpp
static Memory::UniquePointer<IObservable<Timestamped<T>>> Timestamp( IObservable<T>& source, VirtualTimeScheduler& scheduler)
```

时间戳：把每个元素包装成"值 + 到达时的虚拟毫秒数"。

- 参数 `source`：上游流。
- 参数 `scheduler`：虚拟时钟，时间戳直接取它的 `NowMs()`。
- 类型参数 `T`：元素类型。
- 返回：元素为 `Timestamped<T>` 的流。