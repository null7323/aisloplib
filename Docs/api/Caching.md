# ASL API 参考 · Caching

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 7 |
| 类型 / 别名 | 31 |
| 方法 / 函数 | 150 |
| 字段 | 17 |
| 枚举值 | 8 |
| 符号总数 | 206 |
| 已文档化 | 206 |

## 头文件

- `ASL/Caching/CacheKeyPerfKernels.h`
- `ASL/Caching/CacheStrategies.h`
- `ASL/Caching/Caching.h`
- `ASL/Caching/LruTtlCache.h`
- `ASL/Caching/MemoryCache.h`
- `ASL/Caching/ObjectPool.h`
- `ASL/Caching/TieredCache.h`

## ASL/Caching/CacheKeyPerfKernels.h

#### `CacheKeyPerfKernels`（类型）

```cpp
class CacheKeyPerfKernels final {
```

缓存键哈希与过期窗口内核。

#### `CacheKeyPerfKernels::CacheKeyPerfKernels`（方法）

```cpp
CacheKeyPerfKernels()
```

静态类，禁止实例化。

#### `CacheKeyPerfKernels::CacheKeyPerfKernelsHash64`（方法）

```cpp
static UInt64 CacheKeyPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `CacheKeyPerfKernels::CacheKeyPerfKernelsSlidingSum`（方法）

```cpp
static void CacheKeyPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `CacheKeyPerfKernels::CacheKeyPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType CacheKeyPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
## ASL/Caching/CacheStrategies.h

#### `CacheStatistics`（类型）

```cpp
struct CacheStatistics {
```

缓存命中 / 未命中 / 淘汰 / 过期 / 失效的累计计数，以及由此算出的命中率。 各缓存的 Stats() 返回该结构的快照。

#### `CacheStatistics::Hits`（字段）

```cpp
UInt64 Hits
```

TryGet 命中有效条目的次数。

#### `CacheStatistics::Misses`（字段）

```cpp
UInt64 Misses
```

TryGet 时键不存在的次数（过期不计入此项）。

#### `CacheStatistics::Evictions`（字段）

```cpp
UInt64 Evictions
```

因超出容量而被淘汰的条目数。

#### `CacheStatistics::Expirations`（字段）

```cpp
UInt64 Expirations
```

因 TTL 到期而被删除的条目数。

#### `CacheStatistics::Invalidations`（字段）

```cpp
UInt64 Invalidations
```

Remove 成功删除的条目数。

#### `CacheStatistics::HitRate`（方法）

```cpp
double HitRate() const noexcept
```

命中率 = Hits / (Hits + Misses)；两次读取都为 0 时返回 0.0。 过期与主动失效不进入分母，以免让"键不存在"的含义变得模糊。

- 返回：0.0 到 1.0 之间的命中率。
#### `CacheStatistics::ToText`（方法）

```cpp
String ToText() const
```

把全部计数与命中率拼成可读文本，便于日志与测试断言。

- 返回：形如 "CacheStatistics{Hits=.. Misses=.. Evictions=.. Expirations=.. Invalidations=.. HitRate=..}" 的文本。
#### `LruCache`（类型）

```cpp
class LruCache final {
```

定容量的最近最少使用缓存。命中把条目搬到 MRU 端，超容量时淘汰 LRU 端。 内部用 Dictionary 定位、List 记录顺序，容量上限构造后不再改变。

- 类型参数 `TKey`：键类型，需可拷贝且支持 operator== 与 ASL::Hash。
- 类型参数 `TValue`：值类型，需可拷贝。
#### `LruCache::LruCache`（方法）

```cpp
explicit LruCache(SizeType capacity) : capacity(capacity)
```

构造 LRU 缓存。

- 参数 `capacity`：最大条目数；传 0 时 Put 全部丢弃，读永远未命中。
#### `LruCache::TryGet`（方法）

```cpp
bool TryGet(const TKey& key, TValue& out)
```

尝试读取并把命中项移到 MRU 端。

- 参数 `key`：要查找的键。
- 参数 `out`：命中时写入值的引用；未命中时保持原样。
- 返回：键存在返回 true 并计一次 Hits；否则返回 false 并计一次 Misses。
#### `LruCache::Put`（方法）

```cpp
void Put(const TKey& key, const TValue& value)
```

写入或更新条目；已存在时只改值并刷新 MRU 位置，频率语义不涉及本类。

- 参数 `key`：要写入的键。
- 参数 `value`：要写入的值（拷贝）。
- 说明：超容量时淘汰 order 末端的键并计一次 Evictions；capacity 为 0 时直接返回。
#### `LruCache::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

删除指定键。

- 参数 `key`：要删除的键。
- 返回：确实删除了一条返回 true 并计一次 Invalidations；否则返回 false。
#### `LruCache::Clear`（方法）

```cpp
void Clear()
```

清空全部条目；容量与累计统计保持不变。

#### `LruCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回当前条目数。

- 返回：缓存中的键数量。
#### `LruCache::Contains`（方法）

```cpp
bool Contains(const TKey& key) const
```

判断键是否存在；不刷新 MRU 位置，也不影响统计。

- 参数 `key`：要查询的键。
- 返回：存在返回 true，否则返回 false。
#### `LruCache::Stats`（方法）

```cpp
CacheStatistics Stats() const noexcept
```

取累计统计的快照。

- 返回：统计结构的副本。
#### `LfuCache`（类型）

```cpp
class LfuCache final {
```

定容量的最不经常使用缓存。每次命中把频率加一；淘汰时选频率最低者， 频率相同选最早插入者。内部用 Dictionary 存元数据、自增序号记录插入先后。

- 类型参数 `TKey`：键类型，需可拷贝且支持 operator== 与 ASL::Hash。
- 类型参数 `TValue`：值类型，需可拷贝。
#### `LfuCache::LfuCache`（方法）

```cpp
explicit LfuCache(SizeType capacity) : capacity(capacity) , nextSequence(0)
```

构造 LFU 缓存。

- 参数 `capacity`：最大条目数；传 0 时 Put 全部丢弃，读永远未命中。
#### `LfuCache::TryGet`（方法）

```cpp
bool TryGet(const TKey& key, TValue& out)
```

读取值并使该条目的访问频率加一。

- 参数 `key`：要查找的键。
- 参数 `out`：命中时写入值的引用；未命中时保持原样。
- 返回：键存在返回 true 并计一次 Hits；否则返回 false 并计一次 Misses。
#### `LfuCache::Put`（方法）

```cpp
void Put(const TKey& key, const TValue& value)
```

写入或更新条目；更新已有键时保留其频率与插入序号。

- 参数 `key`：要写入的键。
- 参数 `value`：要写入的值（拷贝）。
- 说明：超容量时调用 SelectVictim 淘汰并计一次 Evictions；capacity 为 0 时直接返回。
#### `LfuCache::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

删除指定键。

- 参数 `key`：要删除的键。
- 返回：确实删除了一条返回 true 并计一次 Invalidations；否则返回 false。
#### `LfuCache::Clear`（方法）

```cpp
void Clear()
```

清空全部条目；容量、序号与累计统计保持不变。

#### `LfuCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回当前条目数。

- 返回：缓存中的键数量。
#### `LfuCache::Contains`（方法）

```cpp
bool Contains(const TKey& key) const
```

判断键是否存在；不增加频率，也不影响统计。

- 参数 `key`：要查询的键。
- 返回：存在返回 true，否则返回 false。
#### `LfuCache::Stats`（方法）

```cpp
CacheStatistics Stats() const noexcept
```

取累计统计的快照。

- 返回：统计结构的副本。
#### `TtlCache`（类型）

```cpp
class TtlCache final {
```

不设容量上限、按调用方注入的时刻判定过期的缓存。支持固定过期与滑动过期， 过期条目在读取路径上立即删除并计入 Expirations；也可显式批量 PurgeExpired。

- 类型参数 `TKey`：键类型，需可拷贝且支持 operator== 与 ASL::Hash。
- 类型参数 `TValue`：值类型，需可拷贝。
#### `TtlCache::Set`（方法）

```cpp
void Set(const TKey& key, const TValue& value, Int64 ttlMs, bool sliding = false)
```

写入或覆盖一条带 TTL 的记录；同名键覆盖时不重置其它键的状态。

- 参数 `key`：要写入的键。
- 参数 `value`：要写入的值（拷贝）。
- 参数 `ttlMs`：存活期（毫秒）；<= 0 表示永不过期。
- 参数 `sliding`：为 true 时每次命中把到期时刻推迟到 nowMs + ttlMs。
- 说明：本方法不接收 nowMs：首次 TryGet 或 PurgeExpired 的 nowMs 会被当作起点， 按 ttlMs 锚定绝对到期时刻；ttlMs <= 0 时条目永不过期。
#### `TtlCache::TryGet`（方法）

```cpp
bool TryGet(const TKey& key, TValue& out, Int64 nowMs)
```

读取值；若记录已到期则立即删除并计一次 Expirations。

- 参数 `key`：要查找的键。
- 参数 `out`：命中时写入值的引用；未命中或过期时保持原样。
- 参数 `nowMs`：由调用方注入的当前时刻（毫秒）。
- 返回：命中且未过期返回 true 并计一次 Hits；键不存在计 Misses，过期只计 Expirations，两者都返回 false。
#### `TtlCache::PurgeExpired`（方法）

```cpp
void PurgeExpired(Int64 nowMs)
```

扫描全表删除所有到期记录，每条各计一次 Expirations。

- 参数 `nowMs`：由调用方注入的当前时刻（毫秒）。
- 说明：先收集键再删除，避免遍历中修改字典导致迭代器失效；全表扫描为 O(n)。
#### `TtlCache::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

删除指定键，无论其是否到期。

- 参数 `key`：要删除的键。
- 返回：确实删除了一条返回 true 并计一次 Invalidations；否则返回 false。
#### `TtlCache::Clear`（方法）

```cpp
void Clear()
```

清空全部记录；累计统计保持不变。

#### `TtlCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回当前记录数（含尚未清理的到期记录）。

- 返回：缓存中的键数量。
#### `TtlCache::Stats`（方法）

```cpp
CacheStatistics Stats() const noexcept
```

取累计统计的快照。

- 返回：统计结构的副本。
#### `Memoizer`（类型）

```cpp
class Memoizer final {
```

记忆化包装器：命中直接返回缓存值，未命中调用注入的计算委托并把结果写入内部 LRU。 计算函数只由调用方提供，本类不负责其失败语义；空委托时返回 TValue 默认值。

- 类型参数 `TKey`：键类型，需可拷贝且支持 operator== 与 ASL::Hash。
- 类型参数 `TValue`：值类型，需可拷贝且可默认构造。
#### `Memoizer::Memoizer`（方法）

```cpp
explicit Memoizer(Delegate<TValue(const TKey&)> compute, SizeType capacity = 128) : compute(std::move(compute)) , cache(capacity)
```

构造记忆化包装器。

- 参数 `compute`：未命中时调用的计算委托。
- 参数 `capacity`：内部 LRU 的容量；0 表示每次都重新计算。
#### `Memoizer::Get`（方法）

```cpp
TValue Get(const TKey& key)
```

取值：命中返回缓存副本，未命中调用计算函数并写入缓存。

- 参数 `key`：要取值的键。
- 返回：对应的值；计算委托为空时返回 TValue 默认值。
#### `Memoizer::CachedCount`（方法）

```cpp
SizeType CachedCount() const noexcept
```

返回当前缓存条目数。

- 返回：已记住的键数量。
#### `Memoizer::Stats`（方法）

```cpp
CacheStatistics Stats() const
```

取内部 LRU 的累计统计快照。

- 返回：统计结构的副本。
#### `Memoizer::Clear`（方法）

```cpp
void Clear()
```

清空已记住的全部结果，不影响计算委托与统计。

#### `CachePolicy`（类型）

```cpp
class CachePolicy final {
```

纯配置描述对象：以链式调用收集容量、TTL、滑动过期与最大权重， 只提供只读访问器，由调用方自行把字段套用到具体缓存，不参与缓存构造。

#### `CachePolicy::WithCapacity`（方法）

```cpp
CachePolicy& WithCapacity(SizeType value) noexcept
```

设置期望容量。

- 参数 `value`：最大条目数；0 表示未设置。
- 返回：自身引用，便于链式调用。
#### `CachePolicy::WithTtl`（方法）

```cpp
CachePolicy& WithTtl(Int64 ms) noexcept
```

设置存活期。

- 参数 `ms`：TTL 毫秒数；<= 0 表示不过期。
- 返回：自身引用，便于链式调用。
#### `CachePolicy::WithSlidingExpiration`（方法）

```cpp
CachePolicy& WithSlidingExpiration(bool value) noexcept
```

设置是否启用滑动过期。

- 参数 `value`：true 表示每次命中刷新到期时刻。
- 返回：自身引用，便于链式调用。
#### `CachePolicy::WithMaxWeight`（方法）

```cpp
CachePolicy& WithMaxWeight(UInt64 value) noexcept
```

设置最大权重。

- 参数 `value`：权重上限；0 表示未设置。
- 返回：自身引用，便于链式调用。
#### `CachePolicy::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

读取期望容量。

- 返回：条目数上限；未设置为 0。
#### `CachePolicy::TtlMs`（方法）

```cpp
Int64 TtlMs() const noexcept
```

读取存活期。

- 返回：TTL 毫秒数；<= 0 表示不过期。
#### `CachePolicy::Sliding`（方法）

```cpp
bool Sliding() const noexcept
```

读取滑动过期开关。

- 返回：启用返回 true，否则返回 false。
#### `CachePolicy::MaxWeight`（方法）

```cpp
UInt64 MaxWeight() const noexcept
```

读取最大权重。

- 返回：权重上限；未设置为 0。
#### `CachePolicy::ToText`（方法）

```cpp
String ToText() const
```

把全部配置字段拼成可读文本。

- 返回：形如 "CachePolicy{Capacity=.. TtlMs=.. Sliding=.. MaxWeight=..}" 的文本。
## ASL/Caching/LruTtlCache.h

#### `LruTtlCache`（类型）

```cpp
class LruTtlCache final {
```

定容量的 LRU + TTL 缓存。所有时间参数都是毫秒为单位的绝对时刻 （通常取自 steady_clock），由调用方统一提供。

- 类型参数 `TValue`：值类型，需可拷贝。
#### `LruTtlCache::ValueType`（别名）

```cpp
using ValueType = TValue
```

值类型别名。

#### `LruTtlCache::LruTtlCache`（方法）

```cpp
explicit LruTtlCache(SizeType capacity, Int64 defaultTtlMs = 0) : capacity(capacity) , defaultTtlMs(defaultTtlMs)
```

构造缓存。

- 参数 `capacity`：最大条目数；0 表示不缓存（Put 全部丢弃、读永远未命中）。
- 参数 `defaultTtlMs`：默认存活期（毫秒）；<= 0 表示不过期。
#### `LruTtlCache::LruTtlCache`（方法）

```cpp
LruTtlCache(const LruTtlCache&)
```

拷贝构造（禁止）：索引视图指向链表节点，拷贝会产生悬垂视图。

#### `LruTtlCache::operator`（方法）

```cpp
LruTtlCache& operator=(const LruTtlCache&)
```

拷贝赋值（禁止）。

#### `LruTtlCache::LruTtlCache`（方法）

```cpp
LruTtlCache(LruTtlCache&&) noexcept
```

移动构造（节点地址不变，索引视图仍然有效）。

#### `LruTtlCache::operator`（方法）

```cpp
LruTtlCache& operator=(LruTtlCache&&) noexcept
```

移动赋值（节点地址不变，索引视图仍然有效）。

#### `LruTtlCache::Put`（方法）

```cpp
void Put(StringView key, const TValue& value, Int64 nowMs, Int64 expiresAtMs = 0)
```

写入或更新条目。已存在则更新值与过期时刻并移到 LRU 头部； 否则插入到头部，超出容量时淘汰尾部（淘汰是静默的）。

- 参数 `key`：键（内部会复制一份持有）。
- 参数 `value`：值（拷贝）。
- 参数 `nowMs`：当前时刻（毫秒），用于按默认 TTL 折算过期时刻。
- 参数 `expiresAtMs`：绝对过期时刻（毫秒）；0 表示用默认 TTL。
#### `LruTtlCache::TryGet`（方法）

```cpp
bool TryGet(StringView key, TValue& out, Int64 nowMs)
```

读取命中值，并把该条目移到 LRU 头部。 过期条目按未命中处理，但**不会**被删除（Count 不变）。

- 参数 `key`：键。
- 参数 `out`：命中时写入值的引用；未命中时保持原样。
- 参数 `nowMs`：当前时刻（毫秒）。
- 返回：命中且未过期返回 true。
#### `LruTtlCache::Contains`（方法）

```cpp
bool Contains(StringView key, Int64 nowMs) const
```

判断键是否存在且未过期。 与 TryGet 的区别：**不刷新** LRU 位置（只问在不在，不算使用）， 因此可以被 const 对象调用，也不会把冷条目"保活"。

- 参数 `key`：键。
- 参数 `nowMs`：当前时刻（毫秒）。
- 返回：存在且未过期返回 true。
#### `LruTtlCache::Remove`（方法）

```cpp
bool Remove(StringView key, Int64 nowMs)
```

删除条目。已过期的条目按"不存在"处理：返回 false 且不删除 （与 TryGet 的过期语义保持一致，回收交给 PurgeExpired）。

- 参数 `key`：键。
- 参数 `nowMs`：当前时刻（毫秒）。
- 返回：确实删除了一条未过期条目返回 true。
#### `LruTtlCache::PurgeExpired`（方法）

```cpp
SizeType PurgeExpired(Int64 nowMs)
```

遍历全部条目，删除已过期的，返回删除数量。

- 参数 `nowMs`：当前时刻（毫秒）。
- 返回：被清除的条目数。
#### `LruTtlCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前条目数（包含尚未清理的过期条目）。

- 返回：条目数。
#### `LruTtlCache::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量上限。

- 返回：最大条目数。
#### `LruTtlCache::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部条目（不改变容量与默认 TTL）。

## ASL/Caching/MemoryCache.h

#### `EvictionReason`（类型）

```cpp
enum class EvictionReason : UInt8 {
```

类型 `EvictionReason`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Removed`（枚举值）

```cpp
Removed = 1,      ///< 显式 Remove
```

枚举值 `Removed`。

#### `Replaced`（枚举值）

```cpp
Replaced = 2,     ///< 同名 Set 覆盖
```

枚举值 `Replaced`。

#### `Expired`（枚举值）

```cpp
Expired = 3,      ///< 绝对过期
```

枚举值 `Expired`。

#### `TokenExpired`（枚举值）

```cpp
TokenExpired = 4, ///< 变更令牌触发
```

枚举值 `TokenExpired`。

#### `Capacity`（枚举值）

```cpp
Capacity = 5      ///< 容量淘汰
```

枚举值 `Capacity`。

#### `EvictionReasonExtensions`（类型）

```cpp
class EvictionReasonExtensions {
```

类型 `EvictionReasonExtensions`：职责与用法见下列公开成员。

#### `EvictionReasonExtensions::Name`（方法）

```cpp
static inline const char* Name(EvictionReason reason) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `reason`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChangeToken`（类型）

```cpp
class ChangeToken {
```

类型 `ChangeToken`：职责与用法见下列公开成员。

#### `ChangeToken::~ChangeToken`（方法）

```cpp
virtual ~ChangeToken()
```

提供 `~ChangeToken` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ChangeToken::HasChanged`（方法）

```cpp
virtual bool HasChanged() const
```

判断当前对象是否具有 `HasChanged` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ChangeToken::RegisterChangeCallback`（方法）

```cpp
virtual void RegisterChangeCallback(Delegate<void()> callback)
```

函数 `RegisterChangeCallback`：按参数完成对应操作。

- 参数 `callback`：输入参数 `callback`。
- 返回：操作结果。
#### `ChangeToken::Never`（方法）

```cpp
static Memory::SharedPointer<ChangeToken> Never()
```

永不变化的令牌（用于"只按时间过期"的条目）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NeverChangeToken`（类型）

```cpp
class NeverChangeToken final : public ChangeToken {
```

类型 `NeverChangeToken`：职责与用法见下列公开成员。

#### `NeverChangeToken::HasChanged`（方法）

```cpp
bool HasChanged() const override
```

判断当前对象是否具有 `HasChanged` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NeverChangeToken::RegisterChangeCallback`（方法）

```cpp
void RegisterChangeCallback(Delegate<void()> /*callback*/) override
```

函数 `RegisterChangeCallback`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Delegate<void()> callback`。
- 返回：操作结果。
#### `CancellationChangeToken`（类型）

```cpp
class CancellationChangeToken final : public ChangeToken {
```

类型 `CancellationChangeToken`：职责与用法见下列公开成员。

#### `CancellationChangeToken::CancellationChangeToken`（方法）

```cpp
explicit CancellationChangeToken(Memory::SharedPointer<std::atomic<bool>> sharedFlag) : flag(std::move(sharedFlag))
```

提供 `CancellationChangeToken` 相关的功能；具体语义见实现。

- 参数 `sharedFlag`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationChangeToken::HasChanged`（方法）

```cpp
bool HasChanged() const override
```

判断当前对象是否具有 `HasChanged` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationChangeToken::RegisterChangeCallback`（方法）

```cpp
void RegisterChangeCallback(Delegate<void()> callback) override
```

函数 `RegisterChangeCallback`：按参数完成对应操作。

- 参数 `callback`：输入参数 `callback`。
- 返回：操作结果。
#### `Never`（方法）

```cpp
inline Memory::SharedPointer<ChangeToken> ChangeToken::Never()
```

函数 `Never`：按参数完成对应操作。

- 返回：操作结果。
#### `CancellationChangeTokenSource`（类型）

```cpp
class CancellationChangeTokenSource {
```

由外部代码触发的取消令牌：调用 Cancel() 后所有挂载它的缓存项失效

#### `CancellationChangeTokenSource::CancellationChangeTokenSource`（方法）

```cpp
CancellationChangeTokenSource() : flag(Memory::MakeShared<std::atomic<bool>>(false))
```

提供 `CancellationChangeTokenSource` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationChangeTokenSource::Cancel`（方法）

```cpp
void Cancel() noexcept
```

提供 `Cancel` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationChangeTokenSource::IsCancellationRequested`（方法）

```cpp
bool IsCancellationRequested() const noexcept
```

判断 `IsCancellationRequested` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CancellationChangeTokenSource::Token`（方法）

```cpp
Memory::SharedPointer<ChangeToken> Token() const
```

提供 `Token` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `CacheEntryRemovedArguments`（类型）

```cpp
struct CacheEntryRemovedArguments {
```

类型 `CacheEntryRemovedArguments`：职责与用法见下列公开成员。

#### `CacheEntryRemovedArguments::Key`（字段）

```cpp
String Key
```

保存 `Key` 的状态；类型与取值范围见声明。

#### `CacheEntryRemovedArguments::Value`（字段）

```cpp
std::any Value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `CacheEntryRemovedArguments::Reason`（字段）

```cpp
EvictionReason Reason
```

保存 `Reason` 的状态；类型与取值范围见声明。

#### `CacheEntryRemovedArguments::CacheEntryRemovedArguments`（方法）

```cpp
CacheEntryRemovedArguments() : Reason(EvictionReason::None)
```

提供 `CacheEntryRemovedArguments` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheEntryRemovedArguments::CacheEntryRemovedArguments`（方法）

```cpp
CacheEntryRemovedArguments(const String& key, std::any value, EvictionReason reason) : Key(key) , Value(std::move(value)) , Reason(reason)
```

提供 `CacheEntryRemovedArguments` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `reason`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItemPolicy`（类型）

```cpp
class CacheItemPolicy {
```

类型 `CacheItemPolicy`：职责与用法见下列公开成员。

#### `CacheItemPolicy::HasAbsoluteExpiration`（字段）

```cpp
bool HasAbsoluteExpiration
```

保存 `HasAbsoluteExpiration` 的状态；类型与取值范围见声明。

#### `CacheItemPolicy::AbsoluteExpiration`（字段）

```cpp
Time::DateTime AbsoluteExpiration
```

保存 `AbsoluteExpiration` 的状态；类型与取值范围见声明。

#### `CacheItemPolicy::ChangeMonitors`（字段）

```cpp
Collections::List<Memory::SharedPointer<ChangeToken>> ChangeMonitors
```

保存 `ChangeMonitors` 的状态；类型与取值范围见声明。

#### `CacheItemPolicy::void`（方法）

```cpp
Delegate<void(const CacheEntryRemovedArguments&)> RemovedCallback
```

函数 `void`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const CacheEntryRemovedArguments&`。
#### `CacheItemPolicy::CacheItemPolicy`（方法）

```cpp
CacheItemPolicy() : HasAbsoluteExpiration(false) , SlidingExpiration(Time::TimeSpan::Zero())
```

提供 `CacheItemPolicy` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItemPolicy::SetAbsoluteExpiration`（方法）

```cpp
void SetAbsoluteExpiration(const Time::DateTime& moment)
```

到某个绝对时间点失效

- 参数 `moment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItemPolicy::SetSlidingExpiration`（方法）

```cpp
void SetSlidingExpiration(Time::TimeSpan span)
```

一段时间不访问就失效

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItemPolicy::AddChangeMonitor`（方法）

```cpp
void AddChangeMonitor(Memory::SharedPointer<ChangeToken> token)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `token`：取消令牌；触发后操作应尽快结束。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItem`（类型）

```cpp
class CacheItem {
```

类型 `CacheItem`：职责与用法见下列公开成员。

#### `CacheItem::CacheItem`（方法）

```cpp
CacheItem()
```

提供 `CacheItem` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItem::CacheItem`（方法）

```cpp
CacheItem(const String& key, std::any value) : itemKey(key) , itemValue(std::move(value))
```

提供 `CacheItem` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItem::Key`（方法）

```cpp
const String& Key() const noexcept
```

提供 `Key` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItem::SetKey`（方法）

```cpp
void SetKey(const String& key)
```

设置 `SetKey` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItem::Value`（方法）

```cpp
const std::any& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CacheItem::SetValue`（方法）

```cpp
void SetValue(std::any value)
```

设置 `SetValue` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache`（类型）

```cpp
class MemoryCache {
```

类型 `MemoryCache`：职责与用法见下列公开成员。

#### `MemoryCache::MemoryCache`（方法）

```cpp
explicit MemoryCache(const String& name = String("Default"), SizeType capacityLimit = 1024) : cacheName(name) , capacity(capacityLimit) , sequenceCounter(0) , disposed(false) , stopSweeper(false)
```

提供 `MemoryCache` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `capacityLimit`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::~MemoryCache`（方法）

```cpp
~MemoryCache()
```

提供 `~MemoryCache` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::MemoryCache`（方法）

```cpp
MemoryCache(const MemoryCache&)
```

构造 `MemoryCache`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const MemoryCache&`。
#### `MemoryCache::operator`（方法）

```cpp
MemoryCache& operator=(const MemoryCache&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `MemoryCache::Default`（方法）

```cpp
static MemoryCache& Default()
```

进程级共享实例（对应 MemoryCache.Default）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Count`（方法）

```cpp
SizeType Count() const
```

当前条目数（含尚未被后台线程清理的过期项；需要用"干净"的计数 时先调用 TrimExpired 的效果由后台扫描保证）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `MemoryCache::SetCapacity`（方法）

```cpp
void SetCapacity(SizeType value)
```

设置 `SetCapacity` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Set`（方法）

```cpp
void Set(const String& key, std::any value, const CacheItemPolicy& policy = CacheItemPolicy())
```

设置 `Set` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `policy`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Set`（方法）

```cpp
void Set(const String& key, const T& value, const CacheItemPolicy& policy = CacheItemPolicy())
```

设置 `Set` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `policy`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Add`（方法）

```cpp
bool Add(const String& key, std::any value, const CacheItemPolicy& policy = CacheItemPolicy())
```

仅当 key 不存在时写入；返回是否写入

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `policy`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Add`（方法）

```cpp
bool Add(const String& key, const T& value, const CacheItemPolicy& policy = CacheItemPolicy())
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `policy`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Get`（方法）

```cpp
std::any Get(const String& key)
```

取出值副本；key 不存在或已过期返回空 any

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::TryGetValue`（方法）

```cpp
bool TryGetValue(const String& key, T& value)
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `MemoryCache::Get`（方法）

```cpp
T Get(const String& key, const T& defaultValue)
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `defaultValue`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `MemoryCache::GetOrCreate`（方法）

```cpp
auto GetOrCreate(const String& key, TFactory factory, const CacheItemPolicy& policy = CacheItemPolicy()) -> decltype(factory())
```

存在就取，不存在就用工厂创建一个（工厂只在需要时执行一次）

#### `MemoryCache::Contains`（方法）

```cpp
bool Contains(const String& key)
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MemoryCache::Remove`（方法）

```cpp
bool Remove(const String& key)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Trim`（方法）

```cpp
Int64 Trim(Int32 percent)
```

按百分比裁剪（对应 .NET 的 Trim）

- 参数 `percent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryCache::Dispose`（方法）

```cpp
void Dispose()
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Caching/ObjectPool.h

#### `IPooledObjectPolicy`（类型）

```cpp
class IPooledObjectPolicy {
```

类型 `IPooledObjectPolicy`：职责与用法见下列公开成员。

#### `IPooledObjectPolicy::~IPooledObjectPolicy`（方法）

```cpp
virtual ~IPooledObjectPolicy()
```

提供 `~IPooledObjectPolicy` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPooledObjectPolicy::Create`（方法）

```cpp
virtual T Create()
```

池里没有可用对象时怎么造一个

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IPooledObjectPolicy::Return`（方法）

```cpp
virtual bool Return(T& item)
```

归还前的检查：返回 false 表示这个对象糟蹋了，不再回收

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember`（类型）

```cpp
struct HasClearMember : std::false_type {}
```

类型 `HasClearMember`：职责与用法见下列公开成员。

#### `HasClearMember::HasClearMember`（类型）

```cpp
struct HasClearMember<T, std::void_t<decltype(std::declval<T&>().Clear())>> : std::true_type
```

类型 `HasClearMember`：职责与用法见下列公开成员。

#### `HasClearMember::DefaultPooledObjectPolicy`（类型）

```cpp
class DefaultPooledObjectPolicy final : public IPooledObjectPolicy<T> {
```

默认策略：默认构造；归还时若该类型有 `Clear()` 就顺手清一下。 这一条很重要：池子取出来的对象**带着上一次的内容**（Get 只是把值搬出来）。 StringBuilder / 缓冲这类类型不清空就会把上一次的数据喂给下一次使用， .NET 里这件事由用户自己写的 policy 负责，这里对有 Clear() 的类型自动做掉。

#### `HasClearMember::DefaultPooledObjectPolicy::Create`（方法）

```cpp
T Create() override
```

构造并返回 `Create` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::DefaultPooledObjectPolicy::Return`（方法）

```cpp
bool Return(T& item) override
```

提供 `Return` 相关的功能；具体语义见实现。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::ObjectPool`（类型）

```cpp
class ObjectPool {
```

类型 `ObjectPool`：职责与用法见下列公开成员。

#### `HasClearMember::ObjectPool::~ObjectPool`（方法）

```cpp
virtual ~ObjectPool()
```

提供 `~ObjectPool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::ObjectPool::Get`（方法）

```cpp
virtual T Get()
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HasClearMember::ObjectPool::Return`（方法）

```cpp
virtual void Return(T item)
```

提供 `Return` 相关的功能；具体语义见实现。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::DefaultObjectPool`（类型）

```cpp
class DefaultObjectPool final : public ObjectPool<T> {
```

类型 `DefaultObjectPool`：职责与用法见下列公开成员。

#### `HasClearMember::DefaultObjectPool::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `HasClearMember::DefaultObjectPool::DefaultMaximumCapacity`（方法）

```cpp
static SizeType DefaultMaximumCapacity() noexcept
```

与 .NET 一致的默认容量

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::DefaultObjectPool::DefaultObjectPool`（方法）

```cpp
explicit DefaultObjectPool(Memory::UniquePointer<IPooledObjectPolicy<T>> objectPolicy) : DefaultObjectPool(std::move(objectPolicy), DefaultMaximumCapacity())
```

提供 `DefaultObjectPool` 相关的功能；具体语义见实现。

- 参数 `objectPolicy`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::DefaultObjectPool::DefaultObjectPool`（方法）

```cpp
DefaultObjectPool(Memory::UniquePointer<IPooledObjectPolicy<T>> objectPolicy, SizeType maximumCapacity) : policy(std::move(objectPolicy)) , storage(maximumCapacity == 0 ? 1 : maximumCapacity) , capacity(maximumCapacity == 0 ? 1 : maximumCapacity)
```

提供 `DefaultObjectPool` 相关的功能；具体语义见实现。

- 参数 `objectPolicy`：其类型与用途由方法签名决定。
- 参数 `maximumCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::DefaultObjectPool::DefaultObjectPool`（方法）

```cpp
DefaultObjectPool() : DefaultObjectPool(Memory::MakeUnique<DefaultPooledObjectPolicy<T>>())
```

提供 `DefaultObjectPool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::DefaultObjectPool::~DefaultObjectPool`（方法）

```cpp
~DefaultObjectPool() override
```

提供 `~DefaultObjectPool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::DefaultObjectPool::DefaultObjectPool`（方法）

```cpp
DefaultObjectPool(const DefaultObjectPool&)
```

函数 `DefaultObjectPool`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const DefaultObjectPool&`。
- 返回：操作结果。
#### `HasClearMember::DefaultObjectPool::operator`（方法）

```cpp
DefaultObjectPool& operator=(const DefaultObjectPool&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `HasClearMember::DefaultObjectPool::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `HasClearMember::DefaultObjectPool::AvailableCount`（方法）

```cpp
SizeType AvailableCount() const noexcept
```

池里当前闲置的对象数（采样值，并发下只用于观测）

- 返回：返回计数、长度或容量；空对象返回 0。
#### `HasClearMember::DefaultObjectPool::Get`（方法）

```cpp
T Get() override
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HasClearMember::DefaultObjectPool::Return`（方法）

```cpp
void Return(T item) override
```

提供 `Return` 相关的功能；具体语义见实现。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::ObjectPoolProvider`（类型）

```cpp
class ObjectPoolProvider {
```

类型 `ObjectPoolProvider`：职责与用法见下列公开成员。

#### `HasClearMember::ObjectPoolProvider::ObjectPoolProvider`（方法）

```cpp
ObjectPoolProvider() noexcept : maximumCapacity(0)
```

提供 `ObjectPoolProvider` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::ObjectPoolProvider::ObjectPoolProvider`（方法）

```cpp
explicit ObjectPoolProvider(SizeType capacity) noexcept : maximumCapacity(capacity)
```

提供 `ObjectPoolProvider` 相关的功能；具体语义见实现。

- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::ObjectPoolProvider::MaximumCapacity`（方法）

```cpp
SizeType MaximumCapacity() const noexcept
```

提供 `MaximumCapacity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasClearMember::ObjectPoolProvider::Create`（方法）

```cpp
Memory::UniquePointer<ObjectPool<T>> Create( Memory::UniquePointer<IPooledObjectPolicy<T>> policy) const
```

函数 `Create`：按参数完成对应操作。

- 参数 `policy`：输入参数 `policy`。
- 返回：操作结果。
#### `HasClearMember::ObjectPoolProvider::Create`（方法）

```cpp
Memory::UniquePointer<ObjectPool<T>> Create() const
```

构造并返回 `Create` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Caching/TieredCache.h

#### `TieredCache`（类型）

```cpp
class TieredCache final {
```

两级缓存：L1 进程内 LRU + 可选 L2 外部后端。

- 类型参数 `TValue`：缓存值类型，需要可拷贝。
#### `TieredCache::Backend`（类型）

```cpp
class Backend {
```

L2 后端的抽象接口，由调用方实现。

#### `TieredCache::Backend::~Backend`（方法）

```cpp
virtual ~Backend()
```

析构。

#### `TieredCache::Backend::TryGet`（方法）

```cpp
virtual bool TryGet(const String& key, TValue& value)
```

从后端取值。

- 参数 `key`：键。
- 参数 `value`：输出值。
- 返回：命中时 true。
#### `TieredCache::Backend::Set`（方法）

```cpp
virtual void Set(const String& key, const TValue& value)
```

写入后端。

- 参数 `key`：键。
- 参数 `value`：值。
#### `TieredCache::Backend::Remove`（方法）

```cpp
virtual void Remove(const String& key)
```

从后端删除。

- 参数 `key`：键。
#### `TieredCache::Statistics`（类型）

```cpp
struct Statistics final {
```

命中统计。

#### `TieredCache::Statistics::L1Hits`（字段）

```cpp
UInt64 L1Hits
```

L1 命中次数。

#### `TieredCache::Statistics::L2Hits`（字段）

```cpp
UInt64 L2Hits
```

L1 未命中但 L2 命中次数。

#### `TieredCache::Statistics::Misses`（字段）

```cpp
UInt64 Misses
```

两级都未命中次数。

#### `TieredCache::Statistics::Evictions`（字段）

```cpp
UInt64 Evictions
```

L1 因容量淘汰的次数。

#### `TieredCache::Statistics::Writes`（字段）

```cpp
UInt64 Writes
```

写入次数（含 L1 与 L2）。

#### `TieredCache::Statistics::Count`（字段）

```cpp
SizeType Count
```

当前 L1 条目数。

#### `TieredCache::WriteMode`（类型）

```cpp
enum class WriteMode : UInt8 {
```

写模式。

#### `TieredCache::WriteThrough`（枚举值）

```cpp
WriteThrough = 0
```

同时写 L1 与 L2（默认，语义最直接）。

#### `TieredCache::WriteBack`（枚举值）

```cpp
WriteBack = 1
```

只写 L1，由调用方自己决定何时刷到 L2。

#### `TieredCache::TieredCache`（方法）

```cpp
explicit TieredCache(SizeType l1Capacity = 256) : capacity(l1Capacity == 0 ? 1 : l1Capacity) , backend(nullptr) , mode(WriteMode::WriteThrough)
```

构造。

- 参数 `l1Capacity`：L1 容量，0 会被提升为 1。
#### `TieredCache::TieredCache`（方法）

```cpp
TieredCache(const TieredCache&)
```

构造 `TieredCache`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TieredCache&`。
#### `TieredCache::operator`（方法）

```cpp
TieredCache& operator=(const TieredCache&)
```

禁止拷贝赋值（后端指针与统计都不应被复制）。

#### `TieredCache::~TieredCache`（方法）

```cpp
~TieredCache()
```

析构（不拥有 L2 后端）。

#### `TieredCache::SetBackend`（方法）

```cpp
void SetBackend(Backend* value) noexcept
```

设置 L2 后端（传 nullptr 表示只用 L1）。

- 参数 `value`：后端指针，生命周期由调用方保证。
#### `TieredCache::SetWriteMode`（方法）

```cpp
void SetWriteMode(WriteMode value) noexcept
```

设置写模式。

- 参数 `value`：写模式。
#### `TieredCache::TryGet`（方法）

```cpp
bool TryGet(const String& key, TValue& value)
```

取缓存值：L1 → L2（命中即回填）→ 未命中。

- 参数 `key`：键。
- 参数 `value`：输出值。
- 返回：任一命中时 true。
#### `TieredCache::Set`（方法）

```cpp
void Set(const String& key, const TValue& value, const Collections::List<String>& tags = Collections::List<String>())
```

写入缓存。

- 参数 `key`：键。
- 参数 `value`：值。
- 参数 `tags`：标签（L1 失效用）。
#### `TieredCache::Remove`（方法）

```cpp
bool Remove(const String& key)
```

删除一个键（L1 与 L2 都删）。

- 参数 `key`：键。
- 返回：L1 中原来存在时 true。
#### `TieredCache::ClearL1`（方法）

```cpp
void ClearL1() noexcept
```

清空 L1（不触碰 L2）。

#### `TieredCache::InvalidateTag`（方法）

```cpp
SizeType InvalidateTag(const String& tag)
```

按标签失效 L1 中所有带该标签的条目。

- 参数 `tag`：标签。
- 返回：被移除的条目数。
#### `TieredCache::Count`（方法）

```cpp
SizeType Count() const noexcept
```

L1 当前条目数。

- 返回：条目数。
#### `TieredCache::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

L1 容量。

- 返回：容量。
#### `TieredCache::Contains`（方法）

```cpp
bool Contains(const String& key) const
```

是否含指定键（只查 L1，不触发 L2）。

- 参数 `key`：键。
- 返回：L1 中存在时 true。
#### `TieredCache::GetStatistics`（方法）

```cpp
Statistics GetStatistics() const
```

命中统计快照。

- 返回：统计副本（Count 字段为当前 L1 条目数）。
#### `TieredCache::ResetStatistics`（方法）

```cpp
void ResetStatistics() noexcept
```

清零统计（保留内容）。
