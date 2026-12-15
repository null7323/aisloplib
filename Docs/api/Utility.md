# ASL API 参考 · Utility

> 本页由 `tools/ApiDocGen.py` 从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 21 |
| 类型 / 别名 | 41 |
| 方法 / 函数 | 243 |
| 字段 | 36 |
| 枚举值 | 24 |
| 符号总数 | 344 |
| 已文档化 | 344 |

## 头文件

- `Extension/Utility/CircuitBreaker.h`
- `Extension/Utility/ExpressionEvaluator.h`
- `Extension/Utility/Humanize.h`
- `Extension/Utility/LfuCache.h`
- `Extension/Utility/LruCache.h`
- `Extension/Utility/Money.h`
- `Extension/Utility/NumberWords.h`
- `Extension/Utility/Pagination.h`
- `Extension/Utility/RetryPolicy.h`
- `Extension/Utility/ScopeGuard.h`
- `Extension/Utility/SemanticVersion.h`
- `Extension/Utility/Signal.h`
- `Extension/Utility/StateMachine.h`
- `Extension/Utility/TextTable.h`
- `Extension/Utility/TokenBucket.h`
- `Extension/Utility/Ulid.h`
- `Extension/Utility/UnitConverter.h`
- `Extension/Utility/Utility.h`
- `Extension/Utility/UuidV7.h`
- `Extension/Utility/Validation.h`
- `Extension/Utility/VersionRange.h`

## Extension/Utility/CircuitBreaker.h

#### `CircuitState`（类型）

```cpp
enum class CircuitState : UInt8 {
```

熔断器状态。

#### `Closed`（枚举值）

```cpp
Closed = 0
```

正常放行。

#### `Open`（枚举值）

```cpp
Open = 1
```

熔断打开，拒绝请求。

#### `HalfOpen`（枚举值）

```cpp
HalfOpen = 2
```

半开，放行探测请求。

#### `ToString`（方法）

```cpp
inline const char* ToString(CircuitState state) noexcept
```

把状态转成可读文本。

- 参数 `state`：状态。
- 返回：状态名。
#### `CircuitBreakerOptions`（类型）

```cpp
struct CircuitBreakerOptions {
```

熔断器参数。

#### `CircuitBreakerOptions::FailureThreshold`（字段）

```cpp
UInt32 FailureThreshold = 5
```

Closed 状态下连续失败多少次后打开熔断。

#### `CircuitBreakerOptions::SuccessThreshold`（字段）

```cpp
UInt32 SuccessThreshold = 2
```

HalfOpen 状态下连续成功多少次后恢复 Closed。

#### `CircuitBreakerOptions::OpenDurationMs`（字段）

```cpp
UInt64 OpenDurationMs = 30000
```

Open 状态持续多少毫秒后转 HalfOpen。

#### `CircuitResult`（类型）

```cpp
struct CircuitResult {
```

一次 Execute 的结果。

#### `CircuitResult::Executed`（字段）

```cpp
bool Executed = false
```

请求是否被放行（Open 时为 false，操作根本没执行）。

#### `CircuitResult::Succeeded`（字段）

```cpp
bool Succeeded = false
```

操作是否成功。

#### `CircuitResult::State`（字段）

```cpp
CircuitState State = CircuitState::Closed
```

本次结束后的熔断器状态。

#### `CircuitResult::Error`（字段）

```cpp
String Error
```

失败描述（被拒绝时是 "circuit is open"）。

#### `CircuitBreaker`（类型）

```cpp
class CircuitBreaker final {
```

三态熔断器。

#### `CircuitBreaker::CircuitBreaker`（方法）

```cpp
explicit CircuitBreaker(CircuitBreakerOptions options = CircuitBreakerOptions()) : options_(options)
```

构造熔断器；非法阈值会被夹到至少 1。

- 参数 `options`：参数。
#### `CircuitBreaker::SetClock`（方法）

```cpp
void SetClock(Delegate<UInt64()> clock)
```

注入逻辑时钟（返回毫秒）。

- 参数 `clock`：时钟回调；传空恢复默认。
#### `CircuitBreaker::State`（方法）

```cpp
CircuitState State()
```

查询当前状态（会顺带处理 Open → HalfOpen 的超时转换）。

- 返回：状态。
#### `CircuitBreaker::AllowRequest`（方法）

```cpp
bool AllowRequest()
```

判断是否放行一次请求。

- 返回：允许执行时 true。
#### `CircuitBreaker::RecordSuccess`（方法）

```cpp
void RecordSuccess()
```

记录一次成功。

#### `CircuitBreaker::RecordFailure`（方法）

```cpp
void RecordFailure()
```

记录一次失败。

#### `CircuitBreaker::Execute`（方法）

```cpp
CircuitResult Execute(Operation&& operation)
```

执行操作：先判断是否放行，再按结果更新状态。

- 参数 `operation`：返回 bool 或 void 的可调用对象。
- 返回：执行结果。
#### `CircuitBreaker::Reset`（方法）

```cpp
void Reset()
```

强制回到 Closed 并清零计数。

#### `CircuitBreaker::Options`（方法）

```cpp
CircuitBreakerOptions Options() const noexcept
```

查询参数。

- 返回：参数副本。
## Extension/Utility/ExpressionEvaluator.h

#### `ExpressionError`（类型）

```cpp
enum class ExpressionError : UInt8 {
```

表达式求值错误类别。

#### `None`（枚举值）

```cpp
None
```

成功。

#### `Syntax`（枚举值）

```cpp
Syntax
```

语法错误（非法字符、括号不匹配、缺少操作数）。

#### `UnknownIdentifier`（枚举值）

```cpp
UnknownIdentifier
```

引用了未定义的变量。

#### `UnknownFunction`（枚举值）

```cpp
UnknownFunction
```

调用了未知函数。

#### `ArgumentCount`（枚举值）

```cpp
ArgumentCount
```

函数参数个数不符。

#### `DivisionByZero`（枚举值）

```cpp
DivisionByZero
```

除零或取模零。

#### `DomainError`（枚举值）

```cpp
DomainError
```

函数定义域错误。

#### `NonFinite`（枚举值）

```cpp
NonFinite
```

产生了非有限值（溢出等）。

#### `TooDeep`（枚举值）

```cpp
TooDeep
```

嵌套层级过深。

#### `ExpressionResult`（类型）

```cpp
struct ExpressionResult {
```

一次求值的结果。

#### `ExpressionResult::Success`（字段）

```cpp
bool Success = false
```

是否成功。

#### `ExpressionResult::Value`（字段）

```cpp
Float64 Value = 0.0
```

成功时的数值。

#### `ExpressionResult::Error`（字段）

```cpp
ExpressionError Error = ExpressionError::Syntax
```

错误类别；成功时为 None。

#### `ExpressionResult::Message`（字段）

```cpp
String Message
```

可读的错误说明；成功时为空。

#### `ExpressionEvaluator`（类型）

```cpp
class ExpressionEvaluator final {
```

表达式求值器（持有变量表，可重复求值）。

#### `ExpressionEvaluator::ExpressionEvaluator`（方法）

```cpp
ExpressionEvaluator()
```

构造无变量的求值器。

#### `ExpressionEvaluator::SetVariable`（方法）

```cpp
bool SetVariable(const String& name, Float64 value)
```

设置（或覆盖）变量。

- 参数 `name`：变量名，区分大小写。
- 参数 `value`：数值。
- 返回：名称合法且为有限值时 true。
#### `ExpressionEvaluator::RemoveVariable`（方法）

```cpp
bool RemoveVariable(const String& name)
```

删除变量。

- 参数 `name`：变量名。
- 返回：原本存在时 true。
#### `ExpressionEvaluator::ClearVariables`（方法）

```cpp
void ClearVariables() noexcept
```

清空变量表。

#### `ExpressionEvaluator::VariableCount`（方法）

```cpp
SizeType VariableCount() const noexcept
```

变量数量。

- 返回：数量。
#### `ExpressionEvaluator::TryGetVariable`（方法）

```cpp
bool TryGetVariable(const String& name, Float64& value) const
```

读取变量值。

- 参数 `name`：变量名。
- 参数 `value`：找到时写入数值。
- 返回：存在时 true。
#### `ExpressionEvaluator::Evaluate`（方法）

```cpp
ExpressionResult Evaluate(const String& expression) const
```

求值表达式。

- 参数 `expression`：表达式原文。
- 返回：结果或明确的错误类别。
#### `ExpressionEvaluator::TryEvaluate`（方法）

```cpp
bool TryEvaluate(const String& expression, Float64& value) const
```

求值表达式的便捷形式。

- 参数 `expression`：表达式原文。
- 参数 `value`：成功时写入数值。
- 返回：成功时 true。
#### `ExpressionEvaluator::FunctionNames`（方法）

```cpp
static Collections::List<String> FunctionNames()
```

支持的内置函数名列表。

- 返回：按字典序排列的函数名。
## Extension/Utility/Humanize.h

#### `Humanize`（类型）

```cpp
class Humanize final {
```

人类可读格式化静态门面。

#### `Humanize::Bytes`（方法）

```cpp
static String Bytes(UInt64 bytes, Int32 decimals = 1)
```

二进制字节数（1024 进制）。

- 参数 `bytes`：字节数。
- 参数 `decimals`：小数位。
- 返回：如 "1.5 KiB"。
#### `Humanize::DecimalBytes`（方法）

```cpp
static String DecimalBytes(UInt64 bytes, Int32 decimals = 1)
```

十进制字节数（1000 进制）。

- 参数 `bytes`：字节数。
- 参数 `decimals`：小数位。
- 返回：如 "1.5 MB"。
#### `Humanize::Duration`（方法）

```cpp
static String Duration(Float64 seconds)
```

时长。

- 参数 `seconds`：秒数，可为负。
- 返回：如 "1.25 s"、"2m 3s"、"1h 20m"、"3d 4h"。
#### `Humanize::Number`（方法）

```cpp
static String Number(Float64 value, Int32 decimals = 1)
```

数量级（K/M/B/T）。

- 参数 `value`：数值。
- 参数 `decimals`：小数位。
- 返回：如 "1.2K"、"3.4M"。
#### `Humanize::Percent`（方法）

```cpp
static String Percent(Float64 ratio, Int32 decimals = 1)
```

百分比。

- 参数 `ratio`：比例（1.0 表示 100%）。
- 参数 `decimals`：小数位。
- 返回：如 "12.5%"。
#### `Humanize::Relative`（方法）

```cpp
static String Relative(Float64 deltaSeconds)
```

相对时间描述。

- 参数 `deltaSeconds`：与当前时刻的差（正数表示未来）。
- 返回：如 "3 minutes ago"、"in 2 hours"、"just now"。
#### `Humanize::Ordinal`（方法）

```cpp
static String Ordinal(Int64 value)
```

英文序数。

- 参数 `value`：整数。
- 返回：如 "1st"、"2nd"、"11th"。
#### `Humanize::Pluralize`（方法）

```cpp
static String Pluralize(SizeType count, const String& singular, const String& plural = String())
```

按数量选择单复数。

- 参数 `count`：数量。
- 参数 `singular`：单数形式。
- 参数 `plural`：复数形式；为空时自动加 s。
- 返回：合适的形式。
## Extension/Utility/LfuCache.h

#### `LfuCache`（类型）

```cpp
class LfuCache final {
```

最不经常使用缓存（同频次内 LRU）。

#### `LfuCache::EvictionHandler`（别名）

```cpp
using EvictionHandler = void (*)(const TKey&, const TValue&)
```

淘汰回调：键值被移出缓存时调用。

#### `LfuCache::LfuCache`（方法）

```cpp
explicit LfuCache(SizeType maxEntries = 0) : capacity(maxEntries)
```

构造 LFU 缓存；maxEntries 为 0 表示不限制容量。

#### `LfuCache::LfuCache`（方法）

```cpp
LfuCache(const LfuCache&)
```

拷贝构造（禁止）。

#### `LfuCache::operator`（方法）

```cpp
LfuCache& operator=(const LfuCache&)
```

拷贝赋值（禁止）。

#### `LfuCache::~LfuCache`（方法）

```cpp
~LfuCache()
```

析构：释放全部节点。

#### `LfuCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前条目数。

#### `LfuCache::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

#### `LfuCache::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量上限。

#### `LfuCache::HitCount`（方法）

```cpp
UInt64 HitCount() const noexcept
```

命中次数。

#### `LfuCache::MissCount`（方法）

```cpp
UInt64 MissCount() const noexcept
```

未命中次数。

#### `LfuCache::EvictionCount`（方法）

```cpp
UInt64 EvictionCount() const noexcept
```

淘汰次数。

#### `LfuCache::SetEvictionHandler`（方法）

```cpp
void SetEvictionHandler(EvictionHandler handler) noexcept
```

设置淘汰回调。

#### `LfuCache::SetCapacity`（方法）

```cpp
void SetCapacity(SizeType maxEntries)
```

调整容量；缩小时立即淘汰多余条目。

#### `LfuCache::TryGet`（方法）

```cpp
bool TryGet(const TKey& key, TValue& out)
```

命中则写回并提频。

#### `LfuCache::Peek`（方法）

```cpp
const TValue* Peek(const TKey& key) const
```

只读访问，不影响频次与计数。

#### `LfuCache::Frequency`（方法）

```cpp
UInt64 Frequency(const TKey& key) const noexcept
```

键的当前访问频次；不存在返回 0。

#### `LfuCache::Put`（方法）

```cpp
void Put(const TKey& key, const TValue& value)
```

插入或更新键值（拷贝版本）。

#### `LfuCache::Put`（方法）

```cpp
void Put(TKey&& key, TValue&& value)
```

插入或更新键值（移动版本）。

#### `LfuCache::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

删除键并返回是否存在。

#### `LfuCache::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部条目并重置统计。

## Extension/Utility/LruCache.h

#### `LruCache`（类型）

```cpp
class LruCache final {
```

线程不安全的 LRU 缓存：容量满时淘汰最久未使用项。

#### `LruCache::LruCache`（方法）

```cpp
explicit LruCache(SizeType maxEntries) : capacity(maxEntries < 1 ? 1u : maxEntries) , entryCount(0) , headNode(nullptr) , tailNode(nullptr) , index() , hitCount(0) , missCount(0) , onEvict(nullptr)
```

构造指定容量的缓存。

- 参数 `maxEntries`：容量上限；0 会被收成 1（容量 0 的缓存没有意义）。
#### `LruCache::~LruCache`（方法）

```cpp
~LruCache() noexcept
```

析构并释放所有条目。

#### `LruCache::LruCache`（方法）

```cpp
LruCache(const LruCache&)
```

不可拷贝（节点与索引的强所有权）。

#### `LruCache::operator`（方法）

```cpp
LruCache& operator=(const LruCache&)
```

不可拷贝赋值。

#### `LruCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

查询当前条目数。

- 返回：条目数。
#### `LruCache::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

查询是否为空。

- 返回：为空时 true。
#### `LruCache::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

查询容量上限。

- 返回：容量上限。
#### `LruCache::SetCapacity`（方法）

```cpp
void SetCapacity(SizeType maxEntries)
```

调整容量上限；缩小时立刻淘汰最旧条目。

- 参数 `maxEntries`：新容量；0 会被收成 1。
#### `LruCache::SetEvictionHandler`（方法）

```cpp
void SetEvictionHandler(void (*handler)(const TKey&, const TValue&)) noexcept
```

设置淘汰回调；淘汰（含 Clear 与析构之外的缩容路径）时触发。

- 参数 `handler`：回调函数指针；传 nullptr 表示取消。
#### `LruCache::TryGet`（方法）

```cpp
bool TryGet(const TKey& key, TValue& out)
```

读取并提序（命中 = 最新）。

- 参数 `key`：键。
- 参数 `out`：输出值（拷贝）。
- 返回：命中时 true。
#### `LruCache::Peek`（方法）

```cpp
const TValue* Peek(const TKey& key) const
```

只读查看，不影响顺序，也不计入命中 / 未命中。

- 参数 `key`：键。
- 返回：指向值的指针；未命中返回 nullptr。
#### `LruCache::Put`（方法）

```cpp
void Put(const TKey& key, const TValue& value)
```

插入或更新；新键且已满时先淘汰最旧条目。

- 参数 `key`：键。
- 参数 `value`：值。
#### `LruCache::Put`（方法）

```cpp
void Put(TKey&& key, TValue&& value)
```

插入或更新（键与值都移动版）。

- 参数 `key`：键。
- 参数 `value`：值。
#### `LruCache::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

移除指定键。

- 参数 `key`：键。
- 返回：键存在时 true。
#### `LruCache::Clear`（方法）

```cpp
void Clear()
```

清空全部条目（逐个走淘汰回调）。

#### `LruCache::HitCount`（方法）

```cpp
UInt64 HitCount() const noexcept
```

命中次数（自构造起累计）。

- 返回：命中次数。
#### `LruCache::MissCount`（方法）

```cpp
UInt64 MissCount() const noexcept
```

未命中次数（自构造起累计）。

- 返回：未命中次数。
## Extension/Utility/Money.h

#### `Money`（类型）

```cpp
class Money final {
```

带币种的货币金额。

#### `Money::Money`（方法）

```cpp
Money()
```

构造零金额（空币种，不能参与运算）。

#### `Money::Money`（方法）

```cpp
Money(Decimal amount, const String& currency) : amount_(amount) , currency_(NormalizeCurrency(currency))
```

由金额与币种构造。

- 参数 `amount`：金额。
- 参数 `currency`：3 字母币种码。
#### `Money::MinorUnitDigits`（方法）

```cpp
static Int32 MinorUnitDigits(const String& code) noexcept
```

币种最小单位位数：JPY/KRW 等为 0，KWD/BHD 等为 3，其余为 2。

- 参数 `code`：币种码（大小写不敏感）。
- 返回：小数位数。
#### `Money::NormalizeCurrencyQuiet`（方法）

```cpp
static String NormalizeCurrencyQuiet(const String& code) noexcept
```

安静版币种规整（非法输入原样返回，供查询用）。

- 参数 `code`：原始币种码。
- 返回：大写币种码或原串。
#### `Money::FromMinorUnits`（方法）

```cpp
static Money FromMinorUnits(Int64 units, const String& currency)
```

由最小单位（分/日元/第纳尔）构造金额。

- 参数 `units`：最小单位数量。
- 参数 `currency`：币种码。
- 返回：金额。
#### `Money::IsValidCurrency`（方法）

```cpp
static bool IsValidCurrency(const String& code) noexcept
```

是否为有效币种码（3 个字母）。

- 参数 `code`：币种码。
- 返回：合法时 true。
#### `Money::TryParse`（方法）

```cpp
static bool TryParse(const String& text, Money& result)
```

解析 "12.34 USD" / "USD 12.34" / "12.34USD" / "-5 EUR"。

- 参数 `text`：输入文本。
- 参数 `result`：输出金额。
- 返回：解析成功时 true。
#### `Money::Amount`（方法）

```cpp
const Decimal& Amount() const noexcept
```

金额。

- 返回：Decimal 金额。
#### `Money::Currency`（方法）

```cpp
const String& Currency() const noexcept
```

币种码。

- 返回：3 字母币种。
#### `Money::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

金额是否为零。

- 返回：为零时 true。
#### `Money::RoundToMinorUnits`（方法）

```cpp
Money RoundToMinorUnits( MidpointRounding mode = MidpointRounding::AwayFromZero) const
```

按币种最小单位四舍五入。

- 参数 `mode`：中点舍入方式，默认远离零。
- 返回：规整后的金额。
#### `Money::ToMinorUnits`（方法）

```cpp
Int64 ToMinorUnits() const
```

转成最小单位的整数（不足一个单位的部分先四舍五入）。

- 返回：最小单位数量。
#### `Money::ToString`（方法）

```cpp
String ToString() const
```

"12.34 USD" 形式；固定到最小单位位数。

- 返回：文本表示。
#### `Money::operator`（方法）

```cpp
Money operator+(const Money& other) const
```

加法（币种必须一致）。

- 参数 `other`：另一个金额。
- 返回：和。
#### `Money::operator`（方法）

```cpp
Money operator-(const Money& other) const
```

减法（币种必须一致）。

- 参数 `other`：另一个金额。
- 返回：差。
#### `Money::operator`（方法）

```cpp
Money operator-() const
```

取负。

- 返回：相反数。
#### `Money::operator`（方法）

```cpp
Money operator*(const Decimal& factor) const
```

乘系数。

- 参数 `factor`：系数。
- 返回：积。
#### `Money::operator`（方法）

```cpp
Money operator/(const Decimal& divisor) const
```

除系数；除数为零抛异常。

- 参数 `divisor`：除数。
- 返回：商。
#### `Money::operator`（方法）

```cpp
bool operator==(const Money& other) const noexcept
```

相等比较（币种一致且金额相等）。

- 参数 `other`：另一个金额。
- 返回：相等时 true。
#### `Money::operator`（方法）

```cpp
bool operator!=(const Money& other) const noexcept
```

不等比较。

- 参数 `other`：另一个金额。
- 返回：不等时 true。
#### `Money::operator`（方法）

```cpp
bool operator<(const Money& other) const
```

小于比较（币种必须一致）。

- 参数 `other`：另一个金额。
- 返回：更小时 true。
#### `Money::Allocate`（方法）

```cpp
static Collections::List<Money> Allocate( const Money& total, const Collections::List<Int32>& ratios)
```

按比例分摊金额：结果各项之和恒等于原金额（最小单位级守恒）， 余数按最大余数法分给前几份。

- 参数 `total`：待分摊金额。
- 参数 `ratios`：比例（正整数，长度 ≥ 1）。
- 返回：与 ratios 等长的分摊结果。
#### `Money::IsAlphaCharacter`（方法）

```cpp
static bool IsAlphaCharacter(char character) noexcept
```

是否为 ASCII 字母。

- 参数 `character`：字符。
- 返回：是字母时 true。
## Extension/Utility/NumberWords.h

#### `NumberWords`（类型）

```cpp
class NumberWords final {
```

整数转文字。

#### `NumberWords::ToChinese`（方法）

```cpp
static String ToChinese(Int64 value)
```

整数转中文小写。

- 参数 `value`：整数。
- 返回：中文数字。
#### `NumberWords::ToChineseUpperCents`（方法）

```cpp
static String ToChineseUpperCents(Int64 cents)
```

以分为单位的人民币大写金额。

- 参数 `cents`：金额（分），可为负。
- 返回：形如 壹佰贰拾叁元肆角伍分 的文本。
#### `NumberWords::ToEnglish`（方法）

```cpp
static String ToEnglish(Int64 value)
```

整数转英文。

- 参数 `value`：整数。
- 返回：英文数字。
## Extension/Utility/Pagination.h

#### `PageRequest`（类型）

```cpp
struct PageRequest {
```

分页请求（偏移 + 上限）。

#### `PageRequest::Offset`（字段）

```cpp
SizeType Offset
```

起始偏移（0 起）。

#### `PageRequest::Limit`（字段）

```cpp
SizeType Limit = 20
```

本页上限。

#### `PageRequest::PageRequest`（方法）

```cpp
PageRequest()
```

默认构造：第 1 页、每页 20 条。

#### `PageRequest::PageRequest`（方法）

```cpp
PageRequest(SizeType offset, SizeType limit) : Offset(offset) , Limit(limit)
```

直接指定偏移与上限。

- 参数 `offset`：起始偏移。
- 参数 `limit`：本页上限。
#### `PageRequest::FromPage`（方法）

```cpp
static PageRequest FromPage(SizeType page, SizeType pageSize, SizeType maxPageSize = 500)
```

由 1 起算的页码构造。

- 参数 `page`：页码，从 1 开始。
- 参数 `pageSize`：每页条数。
- 参数 `maxPageSize`：每页上限保护值。
- 返回：分页请求。
#### `PageRequest::Create`（方法）

```cpp
static PageRequest Create(SizeType offset, SizeType limit)
```

由偏移与上限构造（同构造函数，便于链式书写）。

- 参数 `offset`：起始偏移。
- 参数 `limit`：本页上限。
- 返回：分页请求。
#### `PageRequest::PageNumber`（方法）

```cpp
SizeType PageNumber() const noexcept
```

当前页码（1 起；Limit 为 0 时按 1 处理）。

- 返回：页码。
#### `PageRequest::End`（方法）

```cpp
SizeType End() const noexcept
```

本页结束位置（不含）。

- 返回：Offset + Limit。
#### `PageRequest::Clamp`（方法）

```cpp
PageRequest Clamp(SizeType total, SizeType maxLimit = 500) const noexcept
```

把不可信入参收进合法区间：Limit ∈ [1, maxLimit]，Offset 不超过 total。

- 参数 `total`：数据总数。
- 参数 `maxLimit`：每页上限保护值。
- 返回：规整后的请求。
#### `PageResult`（类型）

```cpp
struct PageResult {
```

一页数据及其元信息。

- 类型参数 `T`：元素类型。
#### `PageResult::Items`（字段）

```cpp
Collections::List<T> Items
```

本页元素。

#### `PageResult::Total`（字段）

```cpp
SizeType Total
```

总条数。

#### `PageResult::Offset`（字段）

```cpp
SizeType Offset
```

本页起始偏移。

#### `PageResult::Limit`（字段）

```cpp
SizeType Limit
```

本页上限。

#### `PageResult::PageCount`（方法）

```cpp
SizeType PageCount() const noexcept
```

总页数（Limit 为 0 时返回 0）。

- 返回：页数。
#### `PageResult::HasNext`（方法）

```cpp
bool HasNext() const noexcept
```

是否还有下一页。

- 返回：存在下一页时 true。
#### `PageResult::HasPrevious`（方法）

```cpp
bool HasPrevious() const noexcept
```

是否有上一页。

- 返回：Offset 大于 0 时 true。
#### `PageResult::PageNumber`（方法）

```cpp
SizeType PageNumber() const noexcept
```

当前页码（1 起）。

- 返回：页码。
#### `Page`（方法）

```cpp
PageResult<T> Page(const Collections::List<T>& source, const PageRequest& request)
```

把整表按请求切页。

- 参数 `source`：全量数据。
- 参数 `request`：分页请求（内部会 Clamp）。
- 类型参数 `T`：元素类型。
- 返回：本页结果。
#### `CursorCodec`（类型）

```cpp
class CursorCodec final {
```

不透明游标编解码（"v1.<offset hex>.<checksum>"）。

#### `CursorCodec::Encode`（方法）

```cpp
static String Encode(SizeType offset)
```

把偏移编码成游标。

- 参数 `offset`：起始偏移。
- 返回：游标串。
#### `CursorCodec::TryDecode`（方法）

```cpp
static bool TryDecode(const String& cursor, SizeType& offset)
```

解析游标；校验和不匹配或格式非法时返回 false。

- 参数 `cursor`：游标串。
- 参数 `offset`：输出：起始偏移。
- 返回：解析成功时 true。
## Extension/Utility/RetryPolicy.h

#### `RetryOptions`（类型）

```cpp
struct RetryOptions {
```

重试策略参数。

#### `RetryOptions::MaxAttempts`（字段）

```cpp
UInt32 MaxAttempts = 3
```

最大尝试次数（含第一次），至少 1。

#### `RetryOptions::InitialDelayMs`（字段）

```cpp
UInt64 InitialDelayMs = 100
```

第一次失败后的等待毫秒数。

#### `RetryOptions::BackoffFactor`（字段）

```cpp
double BackoffFactor = 2.0
```

每次退避的倍率，必须 >= 1。

#### `RetryOptions::MaxDelayMs`（字段）

```cpp
UInt64 MaxDelayMs = 30000
```

单次等待上限（毫秒）。

#### `RetryOptions::JitterRatio`（字段）

```cpp
double JitterRatio = 0.0
```

抖动比例，范围 [0,1]；0 表示不抖动。

#### `RetryOutcome`（类型）

```cpp
struct RetryOutcome {
```

一次 Execute 的结果。

#### `RetryOutcome::Succeeded`（字段）

```cpp
bool Succeeded = false
```

最终是否成功。

#### `RetryOutcome::Attempts`（字段）

```cpp
UInt32 Attempts
```

实际尝试次数。

#### `RetryOutcome::TotalDelayMs`（字段）

```cpp
UInt64 TotalDelayMs
```

累计等待毫秒数（注入假时钟时是逻辑值）。

#### `RetryOutcome::LastError`（字段）

```cpp
String LastError
```

最后一次失败的描述（无异常时为空）。

#### `RetryPolicy`（类型）

```cpp
class RetryPolicy final {
```

指数退避重试策略。

#### `RetryPolicy::RetryPolicy`（方法）

```cpp
explicit RetryPolicy(RetryOptions options = RetryOptions()) : options_(options)
```

用给定参数构造策略；非法参数会被夹到合法范围。

- 参数 `options`：策略参数。
#### `RetryPolicy::SetSleeper`（方法）

```cpp
void SetSleeper(Delegate<void(UInt64)> sleeper)
```

注入睡眠实现（测试里传一个只累加计数的 lambda）。

- 参数 `sleeper`：接收毫秒数的回调；传空则恢复默认睡眠。
#### `RetryPolicy::SetRandomSource`（方法）

```cpp
void SetRandomSource(Delegate<double()> random)
```

注入随机源（测试里传固定值可去掉抖动影响）。

- 参数 `random`：返回 [0,1) 的回调；传空则恢复默认。
#### `RetryPolicy::Options`（方法）

```cpp
RetryOptions Options() const noexcept
```

查询当前参数。

- 返回：参数副本。
#### `RetryPolicy::DelayFor`（方法）

```cpp
UInt64 DelayFor(UInt32 attempt) const
```

计算第 attempt 次失败之后的等待毫秒数（attempt 从 1 开始）。

- 参数 `attempt`：失败序号。
- 返回：等待毫秒数。
#### `RetryPolicy::Execute`（方法）

```cpp
RetryOutcome Execute(Operation&& operation) const
```

执行操作，失败时按策略重试。

- 参数 `operation`：返回 bool 或 void 的可调用对象。
- 返回：执行结果（含尝试次数与累计等待）。
## Extension/Utility/ScopeGuard.h

#### `ScopeGuard`（类型）

```cpp
class ScopeGuard final {
```

作用域退出守卫；析构时执行且仅执行一次回调。

- 类型参数 `TAction`：无参可调用对象类型。
#### `ScopeGuard::ScopeGuard`（方法）

```cpp
explicit ScopeGuard(TAction action) : action_(std::move(action)) , active_(true)
```

用回调构造守卫。

- 参数 `action`：退出作用域时要执行的动作。
#### `ScopeGuard::~ScopeGuard`（方法）

```cpp
~ScopeGuard()
```

析构时执行回调（若未被撤销）。

#### `ScopeGuard::ScopeGuard`（方法）

```cpp
ScopeGuard(const ScopeGuard&)
```

禁止拷贝构造：回调的所有权不可复制。

#### `ScopeGuard::operator`（方法）

```cpp
ScopeGuard& operator=(const ScopeGuard&)
```

禁止拷贝赋值：回调的所有权不可复制。

#### `ScopeGuard::ScopeGuard`（方法）

```cpp
ScopeGuard(ScopeGuard&& other) noexcept(std::is_nothrow_move_constructible_v<TAction>) : action_(std::move(other.action_)) , active_(other.active_)
```

移动构造；源对象被撤销，回调的所有权转移给新对象。

- 参数 `other`：被移动的守卫。
#### `ScopeGuard::Dismiss`（方法）

```cpp
void Dismiss() noexcept
```

撤销回调；之后析构不再执行任何动作。

#### `ScopeGuard::IsActive`（方法）

```cpp
bool IsActive() const noexcept
```

查询守卫是否仍会在析构时执行。

- 返回：仍激活时返回 true。
#### `MakeScopeGuard`（方法）

```cpp
ScopeGuard<std::decay_t<TAction>> MakeScopeGuard(TAction&& action)
```

创建作用域退出守卫。

- 参数 `action`：退出作用域时要执行的动作。
- 返回：作用域守卫；必须用变量接住，否则回调会在语句结束时立刻执行。
## Extension/Utility/SemanticVersion.h

#### `SemanticVersion`（类型）

```cpp
struct SemanticVersion final {
```

语义化版本号（major.minor.patch[-prerelease][+build]）。

#### `SemanticVersion::Major`（字段）

```cpp
UInt32 Major
```

主版本号。

#### `SemanticVersion::Minor`（字段）

```cpp
UInt32 Minor
```

次版本号。

#### `SemanticVersion::Patch`（字段）

```cpp
UInt32 Patch
```

修订号。

#### `SemanticVersion::Prerelease`（字段）

```cpp
Collections::List<String> Prerelease
```

预发布标识（"-" 之后、"+" 之前，按 "." 分隔）。

#### `SemanticVersion::Build`（字段）

```cpp
Collections::List<String> Build
```

构建元数据（"+" 之后，按 "." 分隔；不参与比较）。

#### `SemanticVersion::SemanticVersion`（方法）

```cpp
SemanticVersion()
```

构造 0.0.0 版本。

#### `SemanticVersion::SemanticVersion`（方法）

```cpp
SemanticVersion(UInt32 major, UInt32 minor, UInt32 patch) : Major(major) , Minor(minor) , Patch(patch)
```

按主 / 次 / 修订号构造。

- 参数 `major`：主版本号。
- 参数 `minor`：次版本号。
- 参数 `patch`：修订号。
#### `SemanticVersion::IsPrerelease`（方法）

```cpp
bool IsPrerelease() const noexcept
```

判断是否为预发布版本。

- 返回：带预发布标识时 true。
#### `SemanticVersion::TryParse`（方法）

```cpp
static bool TryParse(StringView text, SemanticVersion& result)
```

解析 semver 2.0.0 文本。

- 参数 `text`：版本文本；两端可以有空白。
- 参数 `result`：解析结果（成功时覆写）。
- 返回：解析成功时 true；失败时 result 保持不变。
#### `SemanticVersion::ToString`（方法）

```cpp
String ToString() const
```

格式化为 "major.minor.patch[-pre][+build]"。

- 返回：规范文本。
#### `SemanticVersion::Compare`（方法）

```cpp
static Int32 Compare(const SemanticVersion& left, const SemanticVersion& right)
```

按 semver 优先级比较（构建元数据不参与）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：小于 0 / 等于 0 / 大于 0。
#### `SemanticVersion::operator`（方法）

```cpp
bool operator<(const SemanticVersion& other) const
```

优先级小于比较。

- 参数 `other`：右操作数。
- 返回：自身优先级更低时 true。
#### `SemanticVersion::operator`（方法）

```cpp
bool operator==(const SemanticVersion& other) const
```

优先级相等比较（忽略构建元数据）。

- 参数 `other`：右操作数。
- 返回：优先级相同时 true。
## Extension/Utility/Signal.h

#### `Subscription`（类型）

```cpp
class Subscription final {
```

RAII 订阅令牌。

#### `Subscription::Subscription`（方法）

```cpp
Subscription()
```

构造空令牌。

#### `Subscription::Subscription`（方法）

```cpp
explicit Subscription(Delegate<void()> action) : disconnect_(std::move(action))
```

由断连动作构造令牌。

- 参数 `action`：断连动作。
#### `Subscription::~Subscription`（方法）

```cpp
~Subscription()
```

析构时自动断连。

#### `Subscription::Subscription`（方法）

```cpp
Subscription(Subscription&& other) noexcept
```

移动构造。

- 参数 `other`：源令牌。
#### `Subscription::operator`（方法）

```cpp
Subscription& operator=(Subscription&& other) noexcept
```

移动赋值（先断开当前连接）。

- 参数 `other`：源令牌。
- 返回：自身引用。
#### `Subscription::Subscription`（方法）

```cpp
Subscription(const Subscription&)
```

禁止拷贝。

#### `Subscription::operator`（方法）

```cpp
Subscription& operator=(const Subscription&)
```

禁止拷贝赋值。

#### `Subscription::IsConnected`（方法）

```cpp
bool IsConnected() const noexcept
```

是否仍保持连接。

- 返回：已连接时 true。
#### `Subscription::Disconnect`（方法）

```cpp
void Disconnect() noexcept
```

主动断连（幂等）。

#### `Signal`（类型）

```cpp
class Signal final {
```

类型化信号。

- 类型参数 `Args`：回调参数类型。
#### `Signal::Handler`（别名）

```cpp
using Handler = Delegate<void(Args...)>
```

回调函数类型。

#### `Signal::Signal`（方法）

```cpp
Signal()
```

构造空信号。

#### `Signal::Signal`（方法）

```cpp
Signal(const Signal&)
```

禁止拷贝（回调按对象身份注册）。

#### `Signal::operator`（方法）

```cpp
Signal& operator=(const Signal&)
```

禁止拷贝赋值。

#### `Signal::Subscribe`（方法）

```cpp
UInt64 Subscribe(Handler handler)
```

订阅并返回编号。

- 参数 `handler`：回调函数。
- 返回：订阅编号。
#### `Signal::Connect`（方法）

```cpp
Subscription Connect(Handler handler)
```

订阅并返回 RAII 令牌。

- 参数 `handler`：回调函数。
- 返回：订阅令牌。
#### `Signal::Unsubscribe`（方法）

```cpp
bool Unsubscribe(UInt64 id) noexcept
```

按编号退订。

- 参数 `id`：订阅编号。
- 返回：找到并退订时 true。
#### `Signal::SubscriberCount`（方法）

```cpp
SizeType SubscriberCount() const noexcept
```

活跃订阅数。

- 返回：数量。
#### `Signal::Emit`（方法）

```cpp
void Emit(Args... args) const
```

同步触发所有活跃回调（使用快照）。

- 参数 `args`：回调参数。
#### `Signal::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有订阅。

#### `EventBus`（类型）

```cpp
class EventBus final {
```

按主题与负载类型分发的事件总线。

#### `EventBus::EventBus`（方法）

```cpp
EventBus()
```

构造空总线。

#### `EventBus::EventBus`（方法）

```cpp
EventBus(const EventBus&)
```

禁止拷贝。

#### `EventBus::operator`（方法）

```cpp
EventBus& operator=(const EventBus&)
```

禁止拷贝赋值。

#### `EventBus::Subscribe`（方法）

```cpp
Subscription Subscribe(const String& topic, Delegate<void(const T&)> handler)
```

订阅某主题上类型为 T 的事件。

- 参数 `topic`：主题。
- 参数 `handler`：回调。
- 类型参数 `T`：负载类型。
- 返回：RAII 订阅令牌；回调为空时返回空令牌。
#### `EventBus::Unsubscribe`（方法）

```cpp
bool Unsubscribe(UInt64 id) noexcept
```

按编号退订。

- 参数 `id`：订阅编号。
- 返回：找到并退订时 true。
#### `EventBus::Publish`（方法）

```cpp
SizeType Publish(const String& topic, const T& payload) const
```

向某主题发布类型为 T 的事件。

- 参数 `topic`：主题。
- 参数 `payload`：负载。
- 类型参数 `T`：负载类型。
- 返回：被调用的订阅者数量。
#### `EventBus::SubscriberCount`（方法）

```cpp
SizeType SubscriberCount() const noexcept
```

活跃订阅数。

- 返回：数量。
#### `EventBus::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有订阅。

## Extension/Utility/StateMachine.h

#### `StateMachine`（类型）

```cpp
class StateMachine final {
```

有限状态机。

- 类型参数 `TState`：状态类型。
- 类型参数 `TEvent`：事件类型。
#### `StateMachine::Guard`（别名）

```cpp
using Guard = Delegate<bool()>
```

守卫：返回 true 才允许转移。

#### `StateMachine::Action`（别名）

```cpp
using Action = Delegate<void()>
```

转移动作。

#### `StateMachine::StateMachine`（方法）

```cpp
explicit StateMachine(const TState& initial) : state_(initial)
```

以初始状态构造。

- 参数 `initial`：初始状态。
#### `StateMachine::AddTransition`（方法）

```cpp
void AddTransition(const TState& from, const TEvent& event, const TState& to, Guard guard = Guard(), Action action = Action())
```

添加转移。

- 参数 `from`：起始状态。
- 参数 `event`：触发事件。
- 参数 `to`：目标状态。
- 参数 `guard`：守卫（可空）。
- 参数 `action`：动作（可空）。
#### `StateMachine::State`（方法）

```cpp
const TState& State() const noexcept
```

当前状态。

- 返回：状态引用。
#### `StateMachine::TransitionCount`（方法）

```cpp
SizeType TransitionCount() const noexcept
```

转移表大小。

- 返回：转移数。
#### `StateMachine::CanFire`（方法）

```cpp
bool CanFire(const TEvent& event) const
```

当前事件是否会引发转移（不执行动作）。

- 参数 `event`：事件。
- 返回：可转移时 true。
#### `StateMachine::Fire`（方法）

```cpp
bool Fire(const TEvent& event)
```

触发事件。

- 参数 `event`：事件。
- 返回：发生转移时 true。
#### `StateMachine::Reset`（方法）

```cpp
void Reset(const TState& state)
```

强制重置状态（不执行动作）。

- 参数 `state`：新状态。
#### `StateMachine::ClearTransitions`（方法）

```cpp
void ClearTransitions() noexcept
```

清空转移表（保留当前状态）。

## Extension/Utility/TextTable.h

#### `TextAlign`（类型）

```cpp
enum class TextAlign : UInt8 {
```

单元格对齐方式。

#### `Left`（枚举值）

```cpp
Left = 0
```

左对齐。

#### `Right`（枚举值）

```cpp
Right = 1
```

右对齐。

#### `Center`（枚举值）

```cpp
Center = 2
```

居中对齐。

#### `TextTableColumn`（类型）

```cpp
struct TextTableColumn {
```

表格列定义。

#### `TextTableColumn::Header`（字段）

```cpp
String Header
```

表头文字。

#### `TextTableColumn::Alignment`（字段）

```cpp
TextAlign Alignment = TextAlign::Left
```

对齐方式。

#### `IsContinuation`（方法）

```cpp
inline bool IsContinuation(char value) noexcept
```

判断 UTF-8 续字节。

- 参数 `value`：输入字节。
- 返回：是续字节时返回 true。
#### `DisplayWidth`（方法）

```cpp
inline SizeType DisplayWidth(const String& text) noexcept
```

估算 UTF-8 文本的显示宽度（非 ASCII 码点按 2 列）。

- 参数 `text`：输入文本。
- 返回：显示宽度。
#### `AppendPadded`（方法）

```cpp
inline void AppendPadded(String& target, const String& text, SizeType width, TextAlign alignment)
```

按对齐方式把文本填充到指定显示宽度。

- 参数 `target`：输出缓冲。
- 参数 `text`：单元格文本。
- 参数 `width`：目标显示宽度。
- 参数 `alignment`：对齐方式。
#### `TextTable`（类型）

```cpp
class TextTable final {
```

文本表格构建器。

#### `TextTable::TextTable`（方法）

```cpp
TextTable()
```

构造空表格。

#### `TextTable::AddColumn`（方法）

```cpp
TextTable& AddColumn(const String& header, TextAlign alignment = TextAlign::Left)
```

追加一列。

- 参数 `header`：表头文字。
- 参数 `alignment`：列对齐方式。
- 返回：自身引用，便于链式调用。
#### `TextTable::AddRow`（方法）

```cpp
void AddRow(const Collections::List<String>& cells)
```

追加一行；单元格不足时补空，多余时忽略。

- 参数 `cells`：单元格列表。
#### `TextTable::Render`（方法）

```cpp
String Render() const
```

渲染整个表格（含表头与分隔线）。

- 返回：多行文本。
#### `TextTable::ColumnCount`（方法）

```cpp
SizeType ColumnCount() const noexcept
```

列数。

- 返回：列数。
#### `TextTable::RowCount`（方法）

```cpp
SizeType RowCount() const noexcept
```

数据行数（不含表头）。

- 返回：行数。
#### `TextTable::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有行与列。

## Extension/Utility/TokenBucket.h

#### `TokenBucket`（类型）

```cpp
class TokenBucket final {
```

令牌桶限流器。

#### `TokenBucket::TokenBucket`（方法）

```cpp
explicit TokenBucket(double capacity, double refillPerSecond) : capacity_(capacity > 0.0 ? capacity : 1.0) , refillPerSecond_(refillPerSecond > 0.0 ? refillPerSecond : 0.0) , tokens_(capacity > 0.0 ? capacity : 1.0) , lastMilliseconds_(NowMilliseconds())
```

构造一个装满令牌的桶。

- 参数 `capacity`：桶容量（必须为正）。
- 参数 `refillPerSecond`：每秒补充的令牌数（非负）。
#### `TokenBucket::NowMilliseconds`（方法）

```cpp
static UInt64 NowMilliseconds() noexcept
```

取当前稳态时钟的毫秒值。

- 返回：毫秒数。
#### `TokenBucket::Refill`（方法）

```cpp
void Refill(UInt64 nowMs)
```

按给定时间补充令牌。

- 参数 `nowMs`：当前毫秒数（单调不减）。
#### `TokenBucket::TryConsume`（方法）

```cpp
bool TryConsume(double amount, UInt64 nowMs)
```

尝试消费指定数量的令牌。

- 参数 `amount`：令牌数量。
- 参数 `nowMs`：当前毫秒数。
- 返回：令牌足够并已扣减时返回 true。
#### `TokenBucket::TryConsume`（方法）

```cpp
bool TryConsume(double amount = 1.0)
```

用当前稳态时钟尝试消费令牌。

- 参数 `amount`：令牌数量。
- 返回：令牌足够并已扣减时返回 true。
#### `TokenBucket::Available`（方法）

```cpp
double Available(UInt64 nowMs)
```

查询当前可用令牌数（会先按时间补充）。

- 参数 `nowMs`：当前毫秒数。
- 返回：可用令牌数。
#### `TokenBucket::Capacity`（方法）

```cpp
double Capacity() const noexcept
```

桶容量。

- 返回：容量。
#### `TokenBucket::RefillRate`（方法）

```cpp
double RefillRate() const noexcept
```

每秒补充速率。

- 返回：令牌/秒。
#### `TokenBucket::Reset`（方法）

```cpp
void Reset(UInt64 nowMs)
```

把桶重新装满并重置时间基准。

- 参数 `nowMs`：新的时间基准。
## Extension/Utility/Ulid.h

#### `Alphabet`（方法）

```cpp
inline const char* Alphabet() noexcept
```

Crockford Base32 字母表。

- 返回：字母表常量指针。
#### `DecodeCharacter`（方法）

```cpp
inline int DecodeCharacter(char value) noexcept
```

把一个 ULID 字符解码成 5 位值；非法字符返回 -1。

- 参数 `value`：输入字符。
- 返回：0..31 的值，或 -1。
#### `Encode`（方法）

```cpp
inline void Encode(UInt64 timestampMs, const UInt8* randomness, char* output) noexcept
```

把 48 位时间戳与 80 位随机段编码成 26 个字符。

- 参数 `timestampMs`：Unix 毫秒时间戳（只用低 48 位）。
- 参数 `randomness`：10 字节随机段。
- 参数 `output`：至少 26 字节的输出缓冲。
#### `Decode`（方法）

```cpp
inline bool Decode(const char* input, SizeType length, UInt8* bytes) noexcept
```

把 26 个 ULID 字符解码回 16 字节；同时校验高 2 位为 0。

- 参数 `input`：ULID 文本。
- 参数 `length`：文本长度。
- 参数 `bytes`：16 字节输出缓冲。
- 返回：合法时返回 true。
#### `Timestamp`（方法）

```cpp
inline UInt64 Timestamp(const UInt8* bytes) noexcept
```

从解码后的 16 字节里取出 48 位时间戳。

- 参数 `bytes`：16 字节缓冲。
- 返回：Unix 毫秒时间戳。
#### `NowMilliseconds`（方法）

```cpp
inline UInt64 NowMilliseconds() noexcept
```

取当前 Unix 毫秒时间戳。

- 返回：自 1970-01-01 起的毫秒数。
#### `Ulid`（类型）

```cpp
class Ulid final {
```

ULID 的编解码与生成。

#### `Ulid::Generate`（方法）

```cpp
static String Generate()
```

生成一个新的 ULID（同毫秒内不保证有序）。

- 返回：26 字符 ULID。
#### `Ulid::FromParts`（方法）

```cpp
static String FromParts(UInt64 timestampMs, const UInt8* randomness)
```

用给定的时间戳与随机段编码（便于构造确定性测试向量）。

- 参数 `timestampMs`：Unix 毫秒时间戳。
- 参数 `randomness`：10 字节随机段。
- 返回：26 字符 ULID。
#### `Ulid::IsValid`（方法）

```cpp
static bool IsValid(const String& text)
```

校验 ULID 文本是否合法（长度、字符集、高 2 位）。

- 参数 `text`：待校验文本。
- 返回：合法时返回 true。
#### `Ulid::TimestampMilliseconds`（方法）

```cpp
static UInt64 TimestampMilliseconds(const String& text)
```

从 ULID 中取出时间戳。

- 参数 `text`：ULID 文本。
- 返回：Unix 毫秒时间戳；非法文本返回 0。
#### `Ulid::TryParse`（方法）

```cpp
static bool TryParse(const String& text, UInt64& timestampMs, UInt8* rawBytes)
```

解析 ULID，同时取出时间戳与 16 字节原始位。

- 参数 `text`：ULID 文本。
- 参数 `timestampMs`：输出时间戳。
- 参数 `rawBytes`：输出 16 字节原始位。
- 返回：合法时返回 true。
#### `MonotonicUlidGenerator`（类型）

```cpp
class MonotonicUlidGenerator final {
```

单调 ULID 生成器：同一毫秒内字典序严格递增。

#### `MonotonicUlidGenerator::Next`（方法）

```cpp
String Next()
```

生成下一个 ULID。

- 返回：26 字符 ULID，字典序不小于上一次结果。
## Extension/Utility/UnitConverter.h

#### `UnitDimension`（类型）

```cpp
enum class UnitDimension : UInt8 {
```

量纲（同量纲之间才允许换算）。

#### `Unknown`（枚举值）

```cpp
Unknown
```

未知 / 单位不存在。

#### `Length`（枚举值）

```cpp
Length
```

长度，基准 m。

#### `Mass`（枚举值）

```cpp
Mass
```

质量，基准 kg。

#### `Time`（枚举值）

```cpp
Time
```

时间，基准 s。

#### `Temperature`（枚举值）

```cpp
Temperature
```

温度，基准 K。

#### `DataSize`（枚举值）

```cpp
DataSize
```

数据量，基准 B。

#### `Speed`（枚举值）

```cpp
Speed
```

速度，基准 m/s。

#### `Angle`（枚举值）

```cpp
Angle
```

角度，基准 rad。

#### `Frequency`（枚举值）

```cpp
Frequency
```

频率，基准 Hz。

#### `UnitConverter`（类型）

```cpp
class UnitConverter final {
```

单位换算与量纲查询。

#### `UnitConverter::UnitConverter`（方法）

```cpp
UnitConverter()
```

构造（无状态，保留默认构造以统一风格）。

#### `UnitConverter::TryConvert`（方法）

```cpp
static bool TryConvert(Float64 value, const String& from, const String& to, Float64& result)
```

换算带单位的数值。

- 参数 `value`：源数值。
- 参数 `from`：源单位名。
- 参数 `to`：目标单位名。
- 参数 `result`：成功时写入结果。
- 返回：单位已知、量纲相同且结果有限时 true。
#### `UnitConverter::AreCompatible`（方法）

```cpp
static bool AreCompatible(const String& left, const String& right)
```

两个单位是否同量纲且都已知。

- 参数 `left`：单位名。
- 参数 `right`：单位名。
- 返回：可互换算时 true。
#### `UnitConverter::DimensionOf`（方法）

```cpp
static UnitDimension DimensionOf(const String& unit)
```

查询单位所属量纲。

- 参数 `unit`：单位名。
- 返回：量纲；未知单位返回 Unknown。
#### `UnitConverter::IsKnownUnit`（方法）

```cpp
static bool IsKnownUnit(const String& unit)
```

单位是否可识别（含前缀组合）。

- 参数 `unit`：单位名。
- 返回：可识别时 true。
#### `UnitConverter::TryNormalize`（方法）

```cpp
static bool TryNormalize(const String& unit, String& canonical)
```

取单位的规范名（前缀组合会重建为前缀 + 基准规范名）。

- 参数 `unit`：单位名。
- 参数 `canonical`：成功时写入规范名。
- 返回：可识别时 true。
#### `UnitConverter::TryParseQuantity`（方法）

```cpp
static bool TryParseQuantity(const String& text, Float64& value, String& unit)
```

解析「数值 + 单位」文本，如 "12.5 km"。

- 参数 `text`：数量文本。
- 参数 `value`：成功时写入数值。
- 参数 `unit`：成功时写入单位名原文（已去首尾空白）。
- 返回：数值有限、单位可识别时 true。
#### `UnitConverter::UnitsOf`（方法）

```cpp
static Collections::List<String> UnitsOf(UnitDimension dimension)
```

列出某量纲下显式定义的单位规范名（按字典序）。

- 参数 `dimension`：量纲。
- 返回：规范名列表。
#### `UnitConverter::BaseUnit`（方法）

```cpp
static String BaseUnit(UnitDimension dimension)
```

量纲的基准单位规范名。

- 参数 `dimension`：量纲。
- 返回：基准单位名；Unknown 返回空串。
#### `UnitConverter::DimensionName`（方法）

```cpp
static String DimensionName(UnitDimension dimension)
```

量纲的可读名称。

- 参数 `dimension`：量纲。
- 返回：名称。
#### `UnitConverter::UnitCount`（方法）

```cpp
static SizeType UnitCount()
```

显式定义的单位数量（不含前缀组合）。

- 返回：数量。
## Extension/Utility/UuidV7.h

#### `UuidV7`（类型）

```cpp
class UuidV7 final {
```

UUIDv7 构造、解析与时间戳提取。

#### `UuidV7::UuidV7`（方法）

```cpp
UuidV7()
```

生成一个新的 UUIDv7。

#### `UuidV7::RandAMask`（字段）

```cpp
static constexpr UInt16 RandAMask = 0x0FFFu
```

rand_a 有效位掩码（12 位）。

#### `UuidV7::CurrentTimestampMilliseconds`（方法）

```cpp
static UInt64 CurrentTimestampMilliseconds() noexcept
```

当前 Unix 毫秒时间戳。

#### `UuidV7::FromFields`（方法）

```cpp
static Runtime::Guid FromFields(UInt64 unixTsMs, UInt16 randA, UInt64 randB) noexcept
```

由显式字段构造（用于测试向量与确定性重放）。

- 参数 `unixTsMs`：48 位 Unix 毫秒时间戳，超出部分被截断。
- 参数 `randA`：12 位 rand_a。
- 参数 `randB`：62 位 rand_b，超出部分被截断。
#### `UuidV7::RandomA`（方法）

```cpp
static UInt16 RandomA() noexcept
```

用系统 CSPRNG 生成随机段。

#### `UuidV7::RandomB`（方法）

```cpp
static UInt64 RandomB() noexcept
```

用系统 CSPRNG 生成 62 位 rand_b。

#### `UuidV7::Generate`（方法）

```cpp
static Runtime::Guid Generate()
```

以当前时间生成一个 UUIDv7。

#### `UuidV7::GenerateAt`（方法）

```cpp
static Runtime::Guid GenerateAt(UInt64 unixTsMs)
```

以指定时间戳生成一个 UUIDv7（随机段不保证同毫秒有序）。

#### `UuidV7::Version`（方法）

```cpp
static UInt32 Version(const Runtime::Guid& id) noexcept
```

版本号（合法 UUIDv7 恒为 7）。

#### `UuidV7::Variant`（方法）

```cpp
static UInt32 Variant(const Runtime::Guid& id) noexcept
```

变体字段（合法 UUID 恒为 2，即 0b10）。

#### `UuidV7::IsValid`（方法）

```cpp
static bool IsValid(const Runtime::Guid& id) noexcept
```

是否为合法 UUIDv7（版本 7 + RFC 4122 变体）。

#### `UuidV7::TimestampMilliseconds`（方法）

```cpp
static UInt64 TimestampMilliseconds(const Runtime::Guid& id) noexcept
```

提取 48 位 Unix 毫秒时间戳（不校验版本）。

#### `UuidV7::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Runtime::Guid& result, UInt64& timestampMs)
```

解析文本，校验版本/变体，成功后输出 Guid 与时间戳。

- 参数 `text`：任意 Guid 支持的格式（D/N/B/P/X + 首尾空白）。
- 参数 `result`：解析结果。
- 参数 `timestampMs`：时间戳输出。
- 返回：格式合法且确为 UUIDv7 时 true；失败不修改 result。
#### `MonotonicUuidV7Generator`（类型）

```cpp
class MonotonicUuidV7Generator final {
```

同毫秒内严格单调的 UUIDv7 生成器。

#### `MonotonicUuidV7Generator::MonotonicUuidV7Generator`（方法）

```cpp
MonotonicUuidV7Generator()
```

构造单调 UUIDv7 生成器。

#### `MonotonicUuidV7Generator::Next`（方法）

```cpp
Runtime::Guid Next()
```

以当前时间生成下一个 UUIDv7。

#### `MonotonicUuidV7Generator::NextAt`（方法）

```cpp
Runtime::Guid NextAt(UInt64 unixTsMs)
```

以指定时间戳生成下一个 UUIDv7（便于测试与确定性重放）。

#### `MonotonicUuidV7Generator::LastTimestamp`（方法）

```cpp
UInt64 LastTimestamp() const noexcept
```

当前生成器使用的时间戳（回拨时为借用的未来毫秒）。

#### `MonotonicUuidV7Generator::Reset`（方法）

```cpp
void Reset() noexcept
```

重置内部时钟与序列状态，使后续生成重新基于当前时间。

## Extension/Utility/Validation.h

#### `ValidationError`（类型）

```cpp
struct ValidationError {
```

单条校验错误。

#### `ValidationError::Field`（字段）

```cpp
String Field
```

字段名。

#### `ValidationError::Message`（字段）

```cpp
String Message
```

错误描述。

#### `Validator`（类型）

```cpp
class Validator final {
```

字符串字段校验器。

#### `Validator::Validator`（方法）

```cpp
Validator(const String& field, const String& value) : field_(field), value_(value)
```

由字段名与值构造。

- 参数 `field`：字段名。
- 参数 `value`：被校验值。
#### `Validator::Field`（方法）

```cpp
const String& Field() const noexcept
```

字段名。

- 返回：字段名。
#### `Validator::Value`（方法）

```cpp
const String& Value() const noexcept
```

被校验值。

- 返回：值。
#### `Validator::Required`（方法）

```cpp
Validator& Required(const String& message = String("is required"))
```

值必须非空。

- 参数 `message`：自定义错误消息。
- 返回：自身引用。
#### `Validator::MinLength`（方法）

```cpp
Validator& MinLength(SizeType length)
```

最小长度。

- 参数 `length`：最小长度。
- 返回：自身引用。
#### `Validator::MaxLength`（方法）

```cpp
Validator& MaxLength(SizeType length)
```

最大长度。

- 参数 `length`：最大长度。
- 返回：自身引用。
#### `Validator::LengthBetween`（方法）

```cpp
Validator& LengthBetween(SizeType minimum, SizeType maximum)
```

长度区间（含端点）。

- 参数 `minimum`：最小长度。
- 参数 `maximum`：最大长度。
- 返回：自身引用。
#### `Validator::Numeric`（方法）

```cpp
Validator& Numeric()
```

必须全为数字。

- 返回：自身引用。
#### `Validator::Alphanumeric`（方法）

```cpp
Validator& Alphanumeric()
```

必须全为字母或数字。

- 返回：自身引用。
#### `Validator::EmailLike`（方法）

```cpp
Validator& EmailLike()
```

宽松的邮件格式。

- 返回：自身引用。
#### `Validator::StartsWith`（方法）

```cpp
Validator& StartsWith(const String& prefix)
```

必须以指定前缀开头。

- 参数 `prefix`：前缀。
- 返回：自身引用。
#### `Validator::EndsWith`（方法）

```cpp
Validator& EndsWith(const String& suffix)
```

必须以指定后缀结尾。

- 参数 `suffix`：后缀。
- 返回：自身引用。
#### `Validator::OneOf`（方法）

```cpp
Validator& OneOf(const Collections::List<String>& allowed)
```

值必须在候选集合中。

- 参数 `allowed`：候选集合。
- 返回：自身引用。
#### `Validator::Must`（方法）

```cpp
Validator& Must(const Delegate<bool(const String&)>& predicate, const String& message)
```

自定义谓词规则。

- 参数 `predicate`：通过时返回 true 的谓词。
- 参数 `message`：错误描述。
- 返回：自身引用。
#### `Validator::Include`（方法）

```cpp
Validator& Include(const Validator& other)
```

合并另一个校验器的错误（跨字段汇总）。

- 参数 `other`：另一个校验器。
- 返回：自身引用。
#### `Validator::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否全部规则通过。

- 返回：无错误时 true。
#### `Validator::ErrorCount`（方法）

```cpp
SizeType ErrorCount() const noexcept
```

错误条数。

- 返回：数量。
#### `Validator::Errors`（方法）

```cpp
const Collections::List<ValidationError>& Errors() const noexcept
```

全部错误。

- 返回：错误列表。
#### `Validator::FirstError`（方法）

```cpp
String FirstError() const
```

第一条错误消息；无错误时返回空串。

- 返回：错误消息。
#### `Validator::ThrowIfInvalid`（方法）

```cpp
void ThrowIfInvalid() const
```

存在错误时抛 ArgumentException。

## Extension/Utility/VersionRange.h

#### `VersionRange`（类型）

```cpp
class VersionRange final {
```

semver 版本范围。

#### `VersionRange::VersionRange`（方法）

```cpp
VersionRange()
```

构造一个匹配所有版本的区间。

#### `VersionRange::TryParse`（方法）

```cpp
static bool TryParse(const String& text, VersionRange& result)
```

解析版本范围。

- 参数 `text`：范围文本。
- 参数 `result`：结果输出（失败时不修改）。
- 返回：合法时 true。
#### `VersionRange::Parse`（方法）

```cpp
static VersionRange Parse(const String& text)
```

解析版本范围；失败抛 FormatException。

- 参数 `text`：范围文本。
- 返回：范围。
#### `VersionRange::Contains`（方法）

```cpp
bool Contains(const SemanticVersion& version) const noexcept
```

版本是否落在范围内。

- 参数 `version`：待检查版本。
- 返回：满足时 true。
#### `VersionRange::AlternativeCount`（方法）

```cpp
SizeType AlternativeCount() const noexcept
```

OR 分支数。

- 返回：分支数。