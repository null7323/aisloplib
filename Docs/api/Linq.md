# ASL API 参考 · Linq

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 5 |
| 类型 / 别名 | 22 |
| 方法 / 函数 | 186 |
| 字段 | 11 |
| 枚举值 | 25 |
| 符号总数 | 244 |
| 已文档化 | 244 |

## 头文件

- `ASL/Linq/Enumerable.h`
- `ASL/Linq/EnumerableExtensions.h`
- `ASL/Linq/EnumerableMore.h`
- `ASL/Linq/QueryPerfKernels.h`
- `ASL/Linq/Expressions/Expression.h`

## ASL/Linq/Enumerable.h

#### `ElementOf`（别名）

```cpp
using ElementOf = std::decay_t<decltype(*std::declval<const TContainer&>().Begin())>
```

容器元素类型（去掉引用与 cv）

#### `Enumerable`（类型）

```cpp
class Enumerable {
```

类型 `Enumerable`：职责与用法见下列公开成员。

#### `Enumerable::Where`（方法）

```cpp
static Collections::List<Implementation::ElementOf<TContainer>> Where(const TContainer& source, Predicate predicate)
```

过滤

#### `Enumerable::Select`（方法）

```cpp
static auto Select(const TContainer& source, Selector selector)
```

映射

- 参数 `source`：源对象或源数据。
- 参数 `selector`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::Any`（方法）

```cpp
static bool Any(const TContainer& source, Predicate predicate)
```

任意一个满足

- 参数 `source`：源对象或源数据。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::Any`（方法）

```cpp
static bool Any(const TContainer& source)
```

非空

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::All`（方法）

```cpp
static bool All(const TContainer& source, Predicate predicate)
```

全部满足（空序列返回 true，与 .NET 一致）

- 参数 `source`：源对象或源数据。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::Count`（方法）

```cpp
static SizeType Count(const TContainer& source)
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 参数 `source`：源对象或源数据。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Enumerable::Count`（方法）

```cpp
static SizeType Count(const TContainer& source, Predicate predicate)
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 参数 `source`：源对象或源数据。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Enumerable::Sum`（方法）

```cpp
static auto Sum(const TContainer& source)
```

求和（TResult 默认取元素类型）

- 参数 `source`：源对象或源数据。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Enumerable::Sum`（方法）

```cpp
static auto Sum(const TContainer& source, Selector selector)
```

对每个元素取"键"再求和

- 参数 `source`：源对象或源数据。
- 参数 `selector`：其类型与用途由方法签名决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Enumerable::Min`（方法）

```cpp
static auto Min(const TContainer& source)
```

提供 `Min` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::Max`（方法）

```cpp
static auto Max(const TContainer& source)
```

提供 `Max` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::Average`（方法）

```cpp
static double Average(const TContainer& source)
```

提供 `Average` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::First`（方法）

```cpp
static auto First(const TContainer& source, Predicate predicate)
```

提供 `First` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::First`（方法）

```cpp
static auto First(const TContainer& source)
```

提供 `First` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::FirstOrDefault`（方法）

```cpp
static auto FirstOrDefault(const TContainer& source, Predicate predicate, Implementation::ElementOf<TContainer> fallback = {})
```

找不到时返回 fallback，而不是抛异常

#### `Enumerable::Last`（方法）

```cpp
static auto Last(const TContainer& source)
```

提供 `Last` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::Contains`（方法）

```cpp
static bool Contains(const TContainer& source, const TValue& value)
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `source`：源对象或源数据。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Enumerable::Distinct`（方法）

```cpp
static Collections::List<Implementation::ElementOf<TContainer>> Distinct(const TContainer& source)
```

去重（保持首次出现的顺序，需要元素可比较）

#### `Enumerable::OrderBy`（方法）

```cpp
static Collections::List<Implementation::ElementOf<TContainer>> OrderBy(const TContainer& source, KeySelector keySelector)
```

排序（稳定插入排序的物化版本，小序列足够，大序列请直接用 Algorithms::Sort）

#### `Enumerable::OrderByDescending`（方法）

```cpp
static Collections::List<Implementation::ElementOf<TContainer>> OrderByDescending(const TContainer& source, KeySelector keySelector)
```

提供 `OrderByDescending` 相关的功能；具体语义见实现。

#### `Enumerable::Take`（方法）

```cpp
static Collections::List<Implementation::ElementOf<TContainer>> Take(const TContainer& source, SizeType count)
```

前 count 个

#### `Enumerable::Skip`（方法）

```cpp
static Collections::List<Implementation::ElementOf<TContainer>> Skip(const TContainer& source, SizeType count)
```

跳过前 count 个

#### `Enumerable::Concat`（方法）

```cpp
static Collections::List<Implementation::ElementOf<TContainer>> Concat(const TContainer& first, const TOther& second)
```

拼接

#### `Enumerable::Reverse`（方法）

```cpp
static Collections::List<Implementation::ElementOf<TContainer>> Reverse(const TContainer& source)
```

反转

#### `Enumerable::Aggregate`（方法）

```cpp
static TAccumulator Aggregate(const TContainer& source, TAccumulator seed, Function function)
```

聚合：seed 作为初值，逐元素累积

- 参数 `source`：源对象或源数据。
- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Enumerable::RemoveAll`（方法）

```cpp
SizeType RemoveAll(TContainer& source, Predicate predicate)
```

只保留满足条件的元素（原地过滤），返回被删除的个数

- 参数 `source`：源对象或源数据。
- 参数 `predicate`：判定条件；返回 true 的元素被选中。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Linq/EnumerableExtensions.h

#### `Grouping`（类型）

```cpp
struct Grouping {
```

类型 `Grouping`：职责与用法见下列公开成员。

#### `Grouping::Key`（字段）

```cpp
TKey Key
```

保存 `Key` 的状态；类型与取值范围见声明。

#### `Grouping::Elements`（字段）

```cpp
Collections::List<TElement> Elements
```

保存 `Elements` 的状态；类型与取值范围见声明。

#### `Grouping::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Indexed`（类型）

```cpp
struct Indexed {
```

类型 `Indexed`：职责与用法见下列公开成员。

#### `Indexed::Index`（字段）

```cpp
SizeType Index
```

保存 `Index` 的状态；类型与取值范围见声明。

#### `Indexed::Item`（字段）

```cpp
TElement Item
```

保存 `Item` 的状态；类型与取值范围见声明。

#### `KeyCount`（类型）

```cpp
struct KeyCount {
```

类型 `KeyCount`：职责与用法见下列公开成员。

#### `KeyCount::Key`（字段）

```cpp
TKey Key
```

保存 `Key` 的状态；类型与取值范围见声明。

#### `KeyCount::Count`（字段）

```cpp
Int64 Count
```

保存 `Count` 的状态；类型与取值范围见声明。

#### `ElementType`（别名）

```cpp
using ElementType = std::decay_t<decltype(*std::declval<const TContainer&>().Begin())>
```

别名 `ElementType`：等价于声明中的目标类型。

#### `EnumerableExtensions`（类型）

```cpp
class EnumerableExtensions {
```

类型 `EnumerableExtensions`：职责与用法见下列公开成员。

#### `EnumerableExtensions::GroupBy`（方法）

```cpp
static auto GroupBy(const TContainer& source, TKeySelector keySelector)
```

提供 `GroupBy` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `keySelector`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerableExtensions::GroupBy`（方法）

```cpp
static auto GroupBy(const TContainer& source, TKeySelector keySelector, TElementSelector elementSelector)
```

函数 `GroupBy`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `keySelector`：输入参数 `keySelector`。
- 参数 `elementSelector`：输入参数 `elementSelector`。
- 返回：操作结果。
#### `EnumerableExtensions::ToDictionary`（方法）

```cpp
static auto ToDictionary(const TContainer& source, TKeySelector keySelector)
```

提供 `ToDictionary` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `keySelector`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `EnumerableExtensions::ToDictionary`（方法）

```cpp
static auto ToDictionary(const TContainer& source, TKeySelector keySelector, TValueSelector valueSelector)
```

函数 `ToDictionary`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `keySelector`：输入参数 `keySelector`。
- 参数 `valueSelector`：输入参数 `valueSelector`。
- 返回：操作结果。
#### `EnumerableExtensions::SelectMany`（方法）

```cpp
static auto SelectMany(const TContainer& source, Selector selector)
```

提供 `SelectMany` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `selector`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerableExtensions::Join`（方法）

```cpp
static auto Join(const TOuter& outer, const TInner& inner, TOuterKey outerKey, TInnerKey innerKey, TResultSelector resultSelector)
```

内连接：键相等的组合按外层顺序输出

#### `EnumerableExtensions::Zip`（方法）

```cpp
static auto Zip(const TFirst& first, const TSecond& second, TResultSelector selector)
```

Zip：按最短序列截断，逐对产出

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `second`：其类型与用途由方法签名决定。
- 参数 `selector`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerableExtensions::Chunk`（方法）

```cpp
static Collections::List<Collections::List<Implementation::ElementType<TContainer>>> Chunk(const TContainer& source, SizeType size)
```

提供 `Chunk` 相关的功能；具体语义见实现。

#### `EnumerableExtensions::TakeLast`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> TakeLast(const TContainer& source, SizeType count)
```

提供 `TakeLast` 相关的功能；具体语义见实现。

#### `EnumerableExtensions::SkipLast`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> SkipLast(const TContainer& source, SizeType count)
```

提供 `SkipLast` 相关的功能；具体语义见实现。

#### `EnumerableExtensions::DefaultIfEmpty`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> DefaultIfEmpty(const TContainer& source)
```

提供 `DefaultIfEmpty` 相关的功能；具体语义见实现。

#### `EnumerableExtensions::Single`（方法）

```cpp
static Implementation::ElementType<TContainer> Single(const TContainer& source)
```

提供 `Single` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerableExtensions::SingleOrDefault`（方法）

```cpp
static Implementation::ElementType<TContainer> SingleOrDefault(const TContainer& source)
```

提供 `SingleOrDefault` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerableExtensions::ElementAt`（方法）

```cpp
static Implementation::ElementType<TContainer> ElementAt(const TContainer& source, SizeType index)
```

提供 `ElementAt` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerableExtensions::ElementAtOrDefault`（方法）

```cpp
static Implementation::ElementType<TContainer> ElementAtOrDefault(const TContainer& source, SizeType index)
```

函数 `ElementAtOrDefault`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `EnumerableExtensions::Index`（方法）

```cpp
static Collections::List<Indexed<Implementation::ElementType<TContainer>>> Index(const TContainer& source)
```

.NET 9 的 Index()：把元素和它的下标配对

#### `EnumerableExtensions::SequenceEqual`（方法）

```cpp
static bool SequenceEqual(const TFirst& first, const TSecond& second)
```

提供 `SequenceEqual` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `second`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerableExtensions::DistinctBy`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> DistinctBy(const TContainer& source, TKeySelector keySelector)
```

提供 `DistinctBy` 相关的功能；具体语义见实现。

#### `EnumerableExtensions::CountBy`（方法）

```cpp
static auto CountBy(const TContainer& source, TKeySelector keySelector)
```

返回 `CountBy` 表示的计数或容量；空对象返回 0。

- 参数 `source`：源对象或源数据。
- 参数 `keySelector`：其类型与用途由方法签名决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `EnumerableExtensions::AggregateBy`（方法）

```cpp
static auto AggregateBy(const TContainer& source, TKeySelector keySelector, TAccumulate seed, TAccumulator accumulator)
```

函数 `AggregateBy`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `keySelector`：输入参数 `keySelector`。
- 参数 `seed`：输入参数 `seed`。
- 参数 `accumulator`：输入参数 `accumulator`。
- 返回：操作结果。
#### `EnumerableExtensions::Range`（方法）

```cpp
static inline Collections::List<Int32> Range(Int32 start, Int32 count)
```

提供 `Range` 相关的功能；具体语义见实现。

- 参数 `start`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerableExtensions::Repeat`（方法）

```cpp
static Collections::List<T> Repeat(const T& value, SizeType count)
```

提供 `Repeat` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Linq/EnumerableMore.h

#### `IsList`（类型）

```cpp
struct IsList : std::false_type {}
```

判断类型是否为 Collections::List；用于 FlattenDeep 的递归展开分支选择。

#### `IsList::IsList`（类型）

```cpp
struct IsList<Collections::List<T>> : std::true_type {}
```

类型 `IsList`：职责与用法见下列公开成员。

#### `IsList::IsList::FlattenLeaf`（类型）

```cpp
struct FlattenLeaf {
```

递归求嵌套列表的最内层叶子类型；非列表类型原样返回。

#### `IsList::IsList::FlattenLeaf::Type`（别名）

```cpp
using Type = T
```

别名 `Type`：等价于声明中的目标类型。

#### `IsList::IsList::FlattenLeaf`（类型）

```cpp
struct FlattenLeaf<Collections::List<T>> {
```

类型 `FlattenLeaf`：职责与用法见下列公开成员。

#### `IsList::IsList::FlattenLeaf::Type`（别名）

```cpp
using Type = typename FlattenLeaf<T>::Type
```

别名 `Type`：等价于声明中的目标类型。

#### `IsList::EnumerableMore`（类型）

```cpp
class EnumerableMore {
```

类型 `EnumerableMore`：职责与用法见下列公开成员。

#### `IsList::EnumerableMore::Chunk`（方法）

```cpp
static Collections::List<Collections::List<Implementation::ElementType<TContainer>>> Chunk(const TContainer& source, SizeType size)
```

按源顺序把元素切成连续的定长块，最后一块允许不足 size。 空输入返回空列表；size 为 0 时返回空列表（不同于 EnumerableExtensions::Chunk 的抛异常策略）。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `size`：每块元素数；为 0 时结果为空。
- 返回：块的有序列表；size 非 0 时块中元素总数等于源元素数。
#### `IsList::EnumerableMore::DistinctBy`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> DistinctBy(const TContainer& source, TKeySelector keySelector)
```

按 keySelector 得到的键去重，同一键只保留首次出现的元素，输出保持源顺序。 空输入返回空列表；键类型须能作为 Dictionary 的键（可哈希且支持 ==）。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `keySelector`：对每个元素计算键的可调用对象。
- 返回：去重后的元素列表，顺序与首次出现顺序一致。
#### `IsList::EnumerableMore::decltype`（方法）

```cpp
static Collections::List<Grouping< std::decay_t<decltype(std::declval<TKeySelector&>()(*std::declval<const TContainer&>().Begin()))>, Implementation::ElementType<TContainer>>> GroupAdjacent(const TContainer& source, TKeySelector keySelector)
```

仅把相邻且键相等的元素合并为一组：组按首次出现顺序输出，组内元素保持源顺序。 相同键若不相邻会产生多个组（与 GroupBy 不同）；空输入返回空列表；键类型须支持 ==。 结果组的类型复用 EnumerableExtensions.h 中的 Grouping。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `keySelector`：对每个元素计算键的可调用对象。
- 返回：相邻分组的有序列表。
#### `IsList::EnumerableMore::Scan`（方法）

```cpp
static Collections::List<TAccumulate> Scan(const TContainer& source, TAccumulate seed, TAccumulator accumulator)
```

前缀折叠（scan）：第 i 项结果等于 accumulator(前一项结果, 第 i 个元素)。 输出 n 项，包含第一步的结果但不包含 seed；空输入返回空列表。 结合顺序固定为自左向右的源顺序，故 accumulator 即便可交换也按此顺序求值； 当 accumulator 不满足交换律时，结果由源顺序决定，调用者需自行保证其结合语义。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `seed`：累加器初值，仅参与第一步计算，不作为输出项。
- 参数 `accumulator`：接收当前累加值与元素并返回新累加值的可调用对象。
- 返回：每一步中间结果构成的有序列表。
#### `IsList::EnumerableMore::TakeWhile`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> TakeWhile(const TContainer& source, TPredicate predicate)
```

从开头连续取满足 predicate 的元素，遇到第一个不满足的元素即停止，该元素及其后继均不输出。 空输入返回空列表且不调用 predicate；全部满足时返回全部元素。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `predicate`：接收元素并返回布尔值的可调用对象。
- 返回：起始连续满足条件的元素列表。
#### `IsList::EnumerableMore::SkipWhile`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> SkipWhile(const TContainer& source, TPredicate predicate)
```

跳过开头连续满足 predicate 的元素，从第一个不满足的元素起输出其后的全部元素，此后不再调用 predicate。 空输入或全部元素均满足时返回空列表。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `predicate`：接收元素并返回布尔值的可调用对象。
- 返回：跳过起始连续满足条件后的剩余元素列表。
#### `IsList::EnumerableMore::TakeUntil`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> TakeUntil(const TContainer& source, TPredicate predicate)
```

取第一个满足 predicate 的元素之前的所有元素：触发元素本身不包含在结果中，遇到后立即停止。 没有元素满足条件时输出全部元素；空输入返回空列表且不调用 predicate。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `predicate`：接收元素并返回布尔值的可调用对象；用于判定触发元素。
- 返回：触发元素之前的元素列表。
#### `IsList::EnumerableMore::SkipUntil`（方法）

```cpp
static Collections::List<Implementation::ElementType<TContainer>> SkipUntil(const TContainer& source, TPredicate predicate)
```

跳过开头元素直至并包含第一个满足 predicate 的触发元素，只输出触发元素之后的元素。 没有元素满足条件时返回空列表；空输入返回空列表且不调用 predicate。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `predicate`：接收元素并返回布尔值的可调用对象；用于判定触发元素。
- 返回：触发元素之后的元素列表。
#### `IsList::EnumerableMore::ZipShortest`（方法）

```cpp
static auto ZipShortest(const TFirst& first, const TSecond& second, TResultSelector selector)
```

逐对取 first 与 second 的元素调用 selector，任一方耗尽即停止，结果按源顺序排列。 任一输入为空返回空列表；结果项数等于两输入长度的较小值。

- 参数 `first`：提供左侧元素的容器，须支持 Begin() 与 End()。
- 参数 `second`：提供右侧元素的容器，须支持 Begin() 与 End()。
- 参数 `selector`：接收左侧元素与右侧元素并返回结果的可调用对象。
- 返回：逐对计算出的结果列表。
#### `IsList::EnumerableMore::ZipLongest`（方法）

```cpp
static auto ZipLongest(const TFirst& first, const TSecond& second, TResultSelector selector, TDefaultA defaultA, TDefaultB defaultB)
```

逐对取 first 与 second 的元素调用 selector，直到两方都耗尽；较短一方用默认值补位。 两输入均为空时返回空列表；结果项数等于两输入长度的较大值，补位项与真实项按源顺序交替排列。 defaultA / defaultB 须可隐式转换为 selector 对应的形参类型（通常与元素类型相同）。

- 参数 `first`：提供左侧元素的容器，须支持 Begin() 与 End()。
- 参数 `second`：提供右侧元素的容器，须支持 Begin() 与 End()。
- 参数 `selector`：接收左侧值与右侧值并返回结果的可调用对象。
- 参数 `defaultA`：左侧耗尽时使用的补位值。
- 参数 `defaultB`：右侧耗尽时使用的补位值。
- 返回：逐对计算出的结果列表，包含补位项。
#### `IsList::EnumerableMore::Flatten`（方法）

```cpp
static auto Flatten(const TContainer& nested)
```

展开一层：外层容器的每个元素都必须是 Collections::List，按外层顺序、内层顺序依次输出其元素。 外层为空或所有内层列表均为空时返回空列表；空的内层列表不产生任何输出项。

- 参数 `nested`：元素类型为 Collections::List 的外层容器，须支持 Begin() 与 End()。
- 返回：内层元素按顺序拼接而成的列表。
#### `IsList::EnumerableMore::FlattenDeep`（方法）

```cpp
static auto FlattenDeep(const TContainer& nested)
```

递归展开任意层嵌套的 Collections::List，按深度优先的源顺序输出叶子元素。 空容器或内层列表全为空时返回空列表；叶子类型由模板递归推导， 例如 List<List<List<Int32>>> 展开为 List<Int32>。 展开深度由 IsList 特化与 if constexpr 在编译期判定，重载用于区分叶子与列表分支。

- 参数 `nested`：可能多层嵌套的容器，须支持 Begin() 与 End()。
- 返回：全部叶子元素按源顺序排列的列表。
#### `IsList::EnumerableMore::Window`（方法）

```cpp
static Collections::List<Collections::List<Implementation::ElementType<TContainer>>> Window(const TContainer& source, SizeType width, SizeType step)
```

以 width 为窗口宽度、step 为起点步长，按起点升序输出所有完整窗口。 尾部不足 width 的窗口被丢弃；空输入或 width 大于元素数时返回空列表； width 为 0 时返回空列表，step 为 0 时按 width 处理（窗口互不重叠）。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `width`：每个窗口的元素数；为 0 时返回空列表。
- 参数 `step`：相邻窗口起点的间隔；为 0 时等价于 width。
- 返回：完整窗口的有序列表。
#### `IsList::EnumerableMore::Pairwise`（方法）

```cpp
static Collections::List<ASL::Pair< Implementation::ElementType<TContainer>, Implementation::ElementType<TContainer>>> Pairwise(const TContainer& source)
```

输出相邻元素构成的对：(e0,e1)、(e1,e2) ……，共 n-1 对，顺序与源一致。 元素对复用 ASL::Pair 的 First / Second；空输入或仅一个元素时返回空列表。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 返回：相邻元素对的有序列表。
#### `IsList::EnumerableMore::decltype`（方法）

```cpp
static Collections::Dictionary< std::decay_t<decltype(std::declval<TKeySelector&>()(*std::declval<const TContainer&>().Begin()))>, SizeType> IndexBy(const TContainer& source, TKeySelector keySelector)
```

建立键到元素下标的 Dictionary，下标从 0 开始计数；同一键重复出现时覆盖为最后一次出现的下标。 空输入返回空字典；键类型须能作为 Dictionary 的键（可哈希且支持 ==）。

- 参数 `source`：提供元素的容器，须支持 Begin() 与 End()。
- 参数 `keySelector`：对每个元素计算键的可调用对象。
- 返回：键到最后出现下标的映射。
#### `IsList::EnumerableMore::Interleave`（方法）

```cpp
static Collections::List<Implementation::ElementType<TFirst>> Interleave(const TFirst& first, const TSecond& second)
```

交替取 first 与 second 的元素：f0、s0、f1、s1 ……，直到两方都耗尽。 一方提前耗尽时只继续输出另一方剩余元素；两输入均为空返回空列表。 两容器元素类型须一致，由编译期 static_assert 检查。

- 参数 `first`：提供左侧元素的容器，须支持 Begin() 与 End()。
- 参数 `second`：提供右侧元素的容器，须支持 Begin() 与 End()。
- 返回：交替排列后的元素列表。
## ASL/Linq/QueryPerfKernels.h

#### `QueryPerfKernels`（类型）

```cpp
class QueryPerfKernels final {
```

查询流窗口与聚合内核。

#### `QueryPerfKernels::QueryPerfKernels`（方法）

```cpp
QueryPerfKernels()
```

静态类，禁止实例化。

#### `QueryPerfKernels::QueryPerfKernelsSlidingSum`（方法）

```cpp
static void QueryPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `QueryPerfKernels::QueryPerfKernelsCountByte`（方法）

```cpp
static SizeType QueryPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `QueryPerfKernels::QueryPerfKernelsHash64`（方法）

```cpp
static UInt64 QueryPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Linq/Expressions/Expression.h

#### `ExpressionType`（类型）

```cpp
enum class ExpressionType : UInt8 {
```

类型 `ExpressionType`：职责与用法见下列公开成员。

#### `Constant`（枚举值）

```cpp
Constant = 0
```

枚举值 `Constant`。

#### `Parameter`（枚举值）

```cpp
Parameter
```

枚举值 `Parameter`。

#### `Add`（枚举值）

```cpp
Add
```

枚举值 `Add`。

#### `Subtract`（枚举值）

```cpp
Subtract
```

枚举值 `Subtract`。

#### `Multiply`（枚举值）

```cpp
Multiply
```

枚举值 `Multiply`。

#### `Divide`（枚举值）

```cpp
Divide
```

枚举值 `Divide`。

#### `Modulo`（枚举值）

```cpp
Modulo
```

枚举值 `Modulo`。

#### `Negate`（枚举值）

```cpp
Negate
```

枚举值 `Negate`。

#### `Equal`（枚举值）

```cpp
Equal
```

枚举值 `Equal`。

#### `NotEqual`（枚举值）

```cpp
NotEqual
```

枚举值 `NotEqual`。

#### `LessThan`（枚举值）

```cpp
LessThan
```

枚举值 `LessThan`。

#### `LessThanOrEqual`（枚举值）

```cpp
LessThanOrEqual
```

枚举值 `LessThanOrEqual`。

#### `GreaterThan`（枚举值）

```cpp
GreaterThan
```

枚举值 `GreaterThan`。

#### `GreaterThanOrEqual`（枚举值）

```cpp
GreaterThanOrEqual
```

枚举值 `GreaterThanOrEqual`。

#### `AndAlso`（枚举值）

```cpp
AndAlso
```

枚举值 `AndAlso`。

#### `OrElse`（枚举值）

```cpp
OrElse
```

枚举值 `OrElse`。

#### `Not`（枚举值）

```cpp
Not
```

枚举值 `Not`。

#### `ExclusiveOr`（枚举值）

```cpp
ExclusiveOr
```

枚举值 `ExclusiveOr`。

#### `Conditional`（枚举值）

```cpp
Conditional
```

枚举值 `Conditional`。

#### `Convert`（枚举值）

```cpp
Convert
```

枚举值 `Convert`。

#### `ExpressionTypeName`（方法）

```cpp
inline const char* ExpressionTypeName(ExpressionType type) noexcept
```

把节点类型枚举映射为稳定英文名称，供调试输出与表达式文本化使用。

- 参数 `type`：待转换的节点类型；传入未列出的枚举值时走兜底分支。
- 返回：返回静态字符串指针，如 `Add`、`Conditional`；未识别的枚举值返回 `Unknown`。
#### `EvalValue`（类型）

```cpp
class EvalValue {
```

类型 `EvalValue`：职责与用法见下列公开成员。

#### `EvalValue::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

类型 `Kind`：职责与用法见下列公开成员。

#### `EvalValue::Null`（枚举值）

```cpp
Null = 0
```

枚举值 `Null`。

#### `EvalValue::Boolean`（枚举值）

```cpp
Boolean
```

枚举值 `Boolean`。

#### `EvalValue::Integer`（枚举值）

```cpp
Integer
```

枚举值 `Integer`。

#### `EvalValue::Number`（枚举值）

```cpp
Number
```

枚举值 `Number`。

#### `EvalValue::Text`（枚举值）

```cpp
Text
```

枚举值 `Text`。

#### `EvalValue::EvalValue`（方法）

```cpp
EvalValue()
```

构造 Null 类型的默认值：数值域均为零、文本为空串，用作未绑定参数的求值结果。

#### `EvalValue::FromBoolean`（方法）

```cpp
static EvalValue FromBoolean(bool value)
```

构造布尔型求值值，把布尔标志封装为动态值。

- 参数 `value`：要封装的布尔值，`true` 或 `false`。
- 返回：返回 `Kind` 为 `Boolean` 的 `EvalValue`。
#### `EvalValue::FromInteger`（方法）

```cpp
static EvalValue FromInteger(Int64 value)
```

构造整数型求值值，以 64 位补码保存，避免表达式求值时溢出到浮点路径。

- 参数 `value`：要封装的整数，可覆盖 `Int64` 全范围。
- 返回：返回 `Kind` 为 `Integer` 的 `EvalValue`。
#### `EvalValue::FromNumber`（方法）

```cpp
static EvalValue FromNumber(double value)
```

构造浮点型求值值，按双精度原样保存，供混合算术和文本转换使用。

- 参数 `value`：要封装的浮点值；`NaN` 与无穷大不做过滤，与数值写出逻辑不同。
- 返回：返回 `Kind` 为 `Number` 的 `EvalValue`。
#### `EvalValue::FromText`（方法）

```cpp
static EvalValue FromText(String value)
```

构造文本型求值值，按值接管字符串缓冲，供比较和字符串化使用。

- 参数 `value`：要封装的文本，按值传入后移动保存；允许为空串。
- 返回：返回 `Kind` 为 `Text` 的 `EvalValue`。
#### `EvalValue::Type`（方法）

```cpp
Kind Type() const noexcept
```

读取当前动态类型标签，决定后续该调用哪个 `AsXxx` 转换函数。

- 返回：返回 `Null`、`Boolean`、`Integer`、`Number` 或 `Text` 之一。
#### `EvalValue::IsNull`（方法）

```cpp
bool IsNull() const noexcept
```

判断是否为默认空值，用于区分未绑定参数与显式写入的零值。

- 返回：`Kind` 为 `Null` 时返回 `true`。
#### `EvalValue::IsInteger`（方法）

```cpp
bool IsInteger() const noexcept
```

判断是否为整数型，决定算术是否走整数路径以避免精度损失。

- 返回：`Kind` 为 `Integer` 时返回 `true`。
#### `EvalValue::IsNumber`（方法）

```cpp
bool IsNumber() const noexcept
```

判断是否为浮点型，与 `IsInteger` 一起用于选择算术分支。

- 返回：`Kind` 为 `Number` 时返回 `true`。
#### `EvalValue::AsBoolean`（方法）

```cpp
bool AsBoolean() const
```

按统一规则把任意动态类型解释为布尔：数值看是否为零，文本看是否为空。

- 返回：返回转换后的布尔值；`Null`、零值与空串为 `false`，其余为 `true`。
#### `EvalValue::AsInt64`（方法）

```cpp
Int64 AsInt64() const
```

把当前值转为 64 位整数：布尔 true 记 1，浮点向零截断，文本走解析转换。

- 返回：返回转换结果；`Null` 或不可解析的文本返回 0。
#### `EvalValue::AsDouble`（方法）

```cpp
double AsDouble() const
```

把当前值转为双精度：布尔 true 记 1.0，整数转换可能丢失低位精度，文本走解析转换。

- 返回：返回转换结果；`Null` 或解析失败返回 0.0。
#### `EvalValue::AsString`（方法）

```cpp
String AsString() const
```

把当前值格式化为文本，供表达式的 `ToString` 与诊断输出使用。

- 返回：返回转换结果：布尔为 `True`/`False`，数值用运行时转换，`Null` 返回空串。
#### `EvalValue::CompareTo`（方法）

```cpp
int CompareTo(const EvalValue& other) const
```

数值 > 布尔 > 文本 的一致比较

- 参数 `other`：参与比较的另一个求值值，可为任意 `Kind`。
- 返回：返回 -1、0、1 分别表示小于、相等、大于：数值与布尔统一按数值比较，文本按字典序，其余按 `Kind` 枚举顺序。
- 说明：跨类别时按 `Kind` 排序而非先做类型转换，避免整数 1 与文本 "1" 被判为相等。
#### `EvalValue::operator`（方法）

```cpp
bool operator==(const EvalValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EvalValue::operator`（方法）

```cpp
bool operator!=(const EvalValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EvaluationContext`（类型）

```cpp
class EvaluationContext {
```

参数绑定表

#### `EvaluationContext::Bind`（方法）

```cpp
void Bind(const String& name, const EvalValue& value)
```

追加一条参数绑定；允许同名重复绑定，查找时最先加入的项优先。

- 参数 `name`：参数名，区分大小写，须与 `Parameter` 节点的 `Name` 一致。
- 参数 `value`：要绑定到该名称的值，可传 `Null` 型值表示未赋值。
#### `EvaluationContext::Lookup`（方法）

```cpp
EvalValue Lookup(const String& name) const
```

按名称在绑定表中线性查找，供 `Parameter` 节点求值时取值。

- 参数 `name`：待查找的参数名，区分大小写。
- 返回：命中时返回首个同名绑定的值；未找到返回 `Null` 型 `EvalValue`。
#### `EvaluationContext::Clear`（方法）

```cpp
void Clear()
```

移除全部参数绑定，使同一个上下文可重复用于多次求值。

#### `ToEvalValue`（方法）

```cpp
EvalValue ToEvalValue(const T& value)
```

C++ 值 -> EvalValue

- 参数 `value`：待封装的 C++ 实参，支持布尔、整型、浮点、`String` 与 C 字符串。
- 返回：返回对应 `Kind` 的求值值；其余类型在编译期触发 `static_assert`。
- 说明：用 `if constexpr` 按 T 在编译期分派，无运行时开销；整型提升到 `Int64`，浮点提升到 `double`。
#### `FromEvalValue`（方法）

```cpp
T FromEvalValue(const EvalValue& value)
```

EvalValue -> C++ 值

- 参数 `value`：求值结果；其 `Kind` 与 T 不匹配时按 `EvalValue` 的转换规则取值。
- 返回：返回 T 类型的值；不支持的 T 在编译期触发 `static_assert`。
- 说明：与 `ToEvalValue` 成对使用，分别承担实参绑定和返回值转换。
#### `Expr`（方法）

```cpp
Expr()
```

构造不持有任何节点的空句柄；`IsValid` 返回 false，节点属性访问走安全默认值。

#### `Expr`（方法）

```cpp
explicit Expr(Memory::SharedPointer<ExpressionNode> node) : nodePointer(std::move(node))
```

用已有节点指针构造句柄，内部共享而非拷贝节点；节点一经构造不再被改写。

- 参数 `node`：指向 `ExpressionNode` 的共享指针，传空指针可构造空句柄。
#### `Expr`（方法）

```cpp
Expr(Int32 value) : Expr(MakeConstant(EvalValue::FromInteger(value)))
```

把 32 位整数包装成 `Constant` 节点，使 `x + 1` 一类表达式可直接书写。

- 参数 `value`：整数常量，按 `Integer` 型保存。
#### `Expr`（方法）

```cpp
Expr(Int64 value) : Expr(MakeConstant(EvalValue::FromInteger(value)))
```

把 64 位整数包装成常量节点，避免大整数被先截断为 32 位。

- 参数 `value`：64 位整数常量，覆盖 `Int64` 全范围。
#### `Expr`（方法）

```cpp
Expr(double value) : Expr(MakeConstant(EvalValue::FromNumber(value)))
```

把双精度浮点包装成常量节点，按 `Number` 型保存。

- 参数 `value`：浮点常量，`NaN` 与无穷大原样保留。
#### `Expr`（方法）

```cpp
Expr(float value) : Expr(MakeConstant(EvalValue::FromNumber(static_cast<double>(value))))
```

把单精度浮点提升为双精度后包装成常量节点。

- 参数 `value`：单精度浮点常量，提升到 `double` 不改变数值。
#### `Expr`（方法）

```cpp
Expr(bool value) : Expr(MakeConstant(EvalValue::FromBoolean(value)))
```

把布尔值包装成常量节点，按 `Boolean` 型保存，供逻辑运算使用。

- 参数 `value`：布尔常量。
#### `Expr`（方法）

```cpp
Expr(const String& value) : Expr(MakeConstant(EvalValue::FromText(value)))
```

把文本包装成常量节点，字符串内容按值拷贝进节点。

- 参数 `value`：文本常量，允许空串。
#### `Expr`（方法）

```cpp
Expr(const char* value) : Expr(MakeConstant(EvalValue::FromText(String(value))))
```

把 C 字符串包装成常量节点，先构造 `String` 再交给文本常量路径。

- 参数 `value`：以空字符结尾的 C 字符串，须为非 `nullptr`。
#### `IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断句柄是否持有节点；空句柄的求值与文本化有安全默认行为，但不可构造复合表达式。

- 返回：内部共享指针非空时返回 `true`。
#### `NodeType`（方法）

```cpp
ExpressionType NodeType() const
```

读取节点的 `ExpressionType` 标签，用于识别常量、参数、二元运算等节点种类。

- 返回：有效时返回实际节点类型；空句柄返回 `Constant` 作为默认值。
#### `ParameterName`（方法）

```cpp
const String& ParameterName() const
```

读取 `Parameter` 节点的参数名，供绑定表按名取值。

- 返回：返回参数名的常量引用；非参数节点或空句柄返回空串的静态引用。
#### `ConstantValue`（方法）

```cpp
EvalValue ConstantValue() const
```

读取 `Constant` 节点保存的求值值。

- 返回：返回常量值的副本；非常量节点或空句柄返回 `Null` 型 `EvalValue`。
#### `ToString`（方法）

```cpp
String ToString() const
```

把表达式渲染为可读文本，供调试与诊断输出。

- 返回：返回节点描述，如 `(x + 1)`；空句柄返回 `null`。
#### `Evaluate`（方法）

```cpp
EvalValue Evaluate(const EvaluationContext& context) const
```

在给定绑定表下递归解释执行表达式，是 `Compile` 生成委托的核心步骤。

- 参数 `context`：为 `Parameter` 节点提供取值的绑定表；缺少绑定时该参数求值为 `Null`。
- 返回：返回求值结果；空句柄直接返回 `Null` 型 `EvalValue`。
- 说明：按节点类型递归下降；短路运算只求值被选中的分支，除零等错误由运行时异常抛出。
#### `Node`（方法）

```cpp
const Memory::SharedPointer<ExpressionNode>& Node() const noexcept
```

读取内部共享节点指针，供工厂函数拼装复合表达式时复用同一节点。

- 返回：返回共享指针的常量引用；空句柄时该指针为空，调用方需先检查 `IsValid`。
#### `operator`（方法）

```cpp
Expr operator+(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator-(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator*(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator/(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator%(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator-() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator==(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator!=(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator<(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator<=(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator>(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator>=(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator&&(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator||(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
Expr operator!() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `MakeConstant`（方法）

```cpp
static Memory::SharedPointer<ExpressionNode> MakeConstant(EvalValue value)
```

创建 `Constant` 节点并按值保存常量，供各常量构造函数复用。

- 参数 `value`：要保存的求值值，按值移动进节点，不与调用方共享缓冲。
- 返回：返回新节点的共享指针。
#### `EvaluateNode`（方法）

```cpp
EvalValue EvaluateNode(const EvaluationContext& context) const
```

把求值转交给实际节点的 `Evaluate`，由节点自身按类型分派。

- 参数 `context`：向下传递的参数绑定表。
- 返回：返回该节点的求值结果；调用前应确保句柄有效。
#### `nodePointer`（字段）

```cpp
Memory::SharedPointer<ExpressionNode> nodePointer
```

指向实际节点的共享指针；多个 `Expr` 可共享同一节点，节点构造后不再修改。

#### `Constant`（方法）

```cpp
Expr Constant(Int32 value)
```

创建保存 32 位整数常量的 `Constant` 节点。

- 参数 `value`：整数常量，按 `Integer` 型保存。
- 返回：返回引用该常量节点的 `Expr`，可作为子表达式参与组合。
#### `Constant`（方法）

```cpp
Expr Constant(Int64 value)
```

创建保存 64 位整数常量的 `Constant` 节点。

- 参数 `value`：64 位整数常量，覆盖 `Int64` 全范围。
- 返回：返回引用该常量节点的 `Expr`。
#### `Constant`（方法）

```cpp
Expr Constant(double value)
```

创建保存双精度浮点常量的 `Constant` 节点。

- 参数 `value`：浮点常量，`NaN` 与无穷大原样保留。
- 返回：返回引用该常量节点的 `Expr`。
#### `Constant`（方法）

```cpp
Expr Constant(bool value)
```

创建保存布尔常量的 `Constant` 节点。

- 参数 `value`：布尔常量，用于逻辑运算与条件测试。
- 返回：返回引用该常量节点的 `Expr`。
#### `Constant`（方法）

```cpp
Expr Constant(const String& value)
```

创建保存文本常量的 `Constant` 节点，按值拷贝内容。

- 参数 `value`：文本常量，允许空串。
- 返回：返回引用该常量节点的 `Expr`。
#### `Constant`（方法）

```cpp
Expr Constant(const char* value)
```

从 C 字符串创建文本常量节点。

- 参数 `value`：以空字符结尾的 C 字符串，须为非 `nullptr`。
- 返回：返回引用该常量节点的 `Expr`。
#### `Parameter`（方法）

```cpp
Expr Parameter(const String& name)
```

创建 `Parameter` 节点，求值时按名称从绑定表取值。

- 参数 `name`：参数名，区分大小写，须与 `EvaluationContext.Bind` 使用的名称一致。
- 返回：返回引用该参数节点的 `Expr`，供组合复合表达式。
#### `Conditional`（方法）

```cpp
Expr Conditional(const Expr& test, const Expr& ifTrue, const Expr& ifFalse)
```

创建三目条件节点：test 求值为真时取 ifTrue，否则取 ifFalse。

- 参数 `test`：条件表达式，求值时按 `AsBoolean` 解释。
- 参数 `ifTrue`：条件为真时求值并返回的子表达式。
- 参数 `ifFalse`：条件为假时求值并返回的子表达式。
- 返回：返回 `Conditional` 节点句柄；只有被选中的分支参与求值。
#### `AndAlso`（方法）

```cpp
Expr AndAlso(const Expr& left, const Expr& right)
```

创建短路逻辑与节点，等价于 `operator&&` 的显式形式。

- 参数 `left`：左侧操作数，按 `AsBoolean` 解释。
- 参数 `right`：右侧操作数；left 为假时不参与求值。
- 返回：返回 `AndAlso` 节点句柄，求值结果为布尔型。
#### `OrElse`（方法）

```cpp
Expr OrElse(const Expr& left, const Expr& right)
```

创建短路逻辑或节点，等价于 `operator||` 的显式形式。

- 参数 `left`：左侧操作数，按 `AsBoolean` 解释。
- 参数 `right`：右侧操作数；left 为真时不参与求值。
- 返回：返回 `OrElse` 节点句柄，求值结果为布尔型。
#### `ExclusiveOr`（方法）

```cpp
Expr ExclusiveOr(const Expr& left, const Expr& right)
```

创建逻辑异或节点，两侧都会求值，结果为两者布尔值不等。

- 参数 `left`：左侧操作数，按 `AsBoolean` 解释。
- 参数 `right`：右侧操作数，按 `AsBoolean` 解释。
- 返回：返回 `ExclusiveOr` 节点句柄，求值结果为布尔型。
#### `Not`（方法）

```cpp
Expr Not(const Expr& operand)
```

创建一元逻辑取反节点。

- 参数 `operand`：被取反的表达式，求值时按 `AsBoolean` 解释。
- 返回：返回 `Not` 节点句柄，求值结果为布尔型。
#### `ExpressionNode`（类型）

```cpp
class ExpressionNode {
```

类型 `ExpressionNode`：职责与用法见下列公开成员。

#### `ExpressionNode::Type`（字段）

```cpp
ExpressionType Type = ExpressionType::Constant
```

节点类型标签，决定求值与文本化走哪个分支，也决定下面哪个域保存有效数据。

#### `ExpressionNode::Children`（字段）

```cpp
Collections::List<Memory::SharedPointer<ExpressionNode>> Children
```

子节点列表：二元节点两个、一元节点一个、条件节点三个，叶子节点为空。

#### `ExpressionNode::ConstantValue`（字段）

```cpp
EvalValue ConstantValue
```

仅 `Constant` 节点使用的常量值，其余节点忽略该域。

#### `ExpressionNode::Name`（字段）

```cpp
String Name
```

仅 `Parameter` 节点使用的参数名，其余节点忽略该域。

#### `ExpressionNode::Evaluate`（方法）

```cpp
EvalValue Evaluate(const EvaluationContext& context) const
```

按 `Type` 分派求值，效果等同于访问者模式对各类节点执行的 Visit。

- 参数 `context`：参数绑定表，供 `Parameter` 节点按名取值。
- 返回：返回本节点的求值结果；未识别的类型返回 `Null` 型值。
- 说明：用 switch 内联分派而非虚调用；新增节点类型时须同步扩展此处和 `Describe`。
#### `ExpressionNode::Describe`（方法）

```cpp
String Describe() const
```

按 `Type` 生成可读文本，供表达式调试输出。

- 返回：返回节点描述，如 `(x + 1)`；常量返回其值、参数返回其名。
- 说明：与 `Evaluate` 构成一对按类型分派的访问入口，不改写节点状态。
#### `MakeBinary`（方法）

```cpp
inline Memory::SharedPointer<ExpressionNode> MakeBinary( ExpressionType type, const Memory::SharedPointer<ExpressionNode>& left, const Memory::SharedPointer<ExpressionNode>& right)
```

函数 `MakeBinary`：按参数完成对应操作。

- 参数 `type`：输入参数 `type`。
- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `MakeUnary`（方法）

```cpp
inline Memory::SharedPointer<ExpressionNode> MakeUnary( ExpressionType type, const Memory::SharedPointer<ExpressionNode>& operand)
```

函数 `MakeUnary`：按参数完成对应操作。

- 参数 `type`：输入参数 `type`。
- 参数 `operand`：输入参数 `operand`。
- 返回：操作结果。
#### `MakeConstant`（方法）

```cpp
inline Memory::SharedPointer<ExpressionNode> Expr::MakeConstant(EvalValue value)
```

函数 `MakeConstant`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `NodeType`（方法）

```cpp
inline ExpressionType Expr::NodeType() const
```

函数 `NodeType`：按参数完成对应操作。

- 返回：操作结果。
#### `ParameterName`（方法）

```cpp
inline const String& Expr::ParameterName() const
```

函数 `ParameterName`：按参数完成对应操作。

- 返回：操作结果。
#### `ConstantValue`（方法）

```cpp
inline EvalValue Expr::ConstantValue() const
```

函数 `ConstantValue`：按参数完成对应操作。

- 返回：操作结果。
#### `ToString`（方法）

```cpp
inline String Expr::ToString() const
```

函数 `ToString`：按参数完成对应操作。

- 返回：操作结果。
#### `EvaluateNode`（方法）

```cpp
inline EvalValue Expr::EvaluateNode(const EvaluationContext& context) const
```

函数 `EvaluateNode`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator+(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator-(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator*(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator/(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator%(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator-() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator==(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator!=(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator<(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator<=(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator>(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator>=(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator&&(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator||(const Expr& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Expr Expr::operator!() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Constant`（方法）

```cpp
inline Expr Constant(Int32 value)
```

创建保存 32 位整数常量的 `Constant` 节点。

- 参数 `value`：整数常量，按 `Integer` 型保存。
- 返回：返回引用该常量节点的 `Expr`，可作为子表达式参与组合。
#### `Constant`（方法）

```cpp
inline Expr Constant(Int64 value)
```

创建保存 64 位整数常量的 `Constant` 节点。

- 参数 `value`：64 位整数常量，覆盖 `Int64` 全范围。
- 返回：返回引用该常量节点的 `Expr`。
#### `Constant`（方法）

```cpp
inline Expr Constant(double value)
```

创建保存双精度浮点常量的 `Constant` 节点。

- 参数 `value`：浮点常量，`NaN` 与无穷大原样保留。
- 返回：返回引用该常量节点的 `Expr`。
#### `Constant`（方法）

```cpp
inline Expr Constant(bool value)
```

创建保存布尔常量的 `Constant` 节点。

- 参数 `value`：布尔常量，用于逻辑运算与条件测试。
- 返回：返回引用该常量节点的 `Expr`。
#### `Constant`（方法）

```cpp
inline Expr Constant(const String& value)
```

创建保存文本常量的 `Constant` 节点，按值拷贝内容。

- 参数 `value`：文本常量，允许空串。
- 返回：返回引用该常量节点的 `Expr`。
#### `Constant`（方法）

```cpp
inline Expr Constant(const char* value)
```

从 C 字符串创建文本常量节点。

- 参数 `value`：以空字符结尾的 C 字符串，须为非 `nullptr`。
- 返回：返回引用该常量节点的 `Expr`。
#### `Parameter`（方法）

```cpp
inline Expr Parameter(const String& name)
```

创建 `Parameter` 节点，求值时按名称从绑定表取值。

- 参数 `name`：参数名，区分大小写，须与 `EvaluationContext.Bind` 使用的名称一致。
- 返回：返回引用该参数节点的 `Expr`，供组合复合表达式。
#### `Conditional`（方法）

```cpp
inline Expr Conditional(const Expr& test, const Expr& ifTrue, const Expr& ifFalse)
```

创建三目条件节点：test 求值为真时取 ifTrue，否则取 ifFalse。

- 参数 `test`：条件表达式，求值时按 `AsBoolean` 解释。
- 参数 `ifTrue`：条件为真时求值并返回的子表达式。
- 参数 `ifFalse`：条件为假时求值并返回的子表达式。
- 返回：返回 `Conditional` 节点句柄；只有被选中的分支参与求值。
#### `AndAlso`（方法）

```cpp
inline Expr AndAlso(const Expr& left, const Expr& right)
```

创建短路逻辑与节点，等价于 `operator&&` 的显式形式。

- 参数 `left`：左侧操作数，按 `AsBoolean` 解释。
- 参数 `right`：右侧操作数；left 为假时不参与求值。
- 返回：返回 `AndAlso` 节点句柄，求值结果为布尔型。
#### `OrElse`（方法）

```cpp
inline Expr OrElse(const Expr& left, const Expr& right)
```

创建短路逻辑或节点，等价于 `operator||` 的显式形式。

- 参数 `left`：左侧操作数，按 `AsBoolean` 解释。
- 参数 `right`：右侧操作数；left 为真时不参与求值。
- 返回：返回 `OrElse` 节点句柄，求值结果为布尔型。
#### `ExclusiveOr`（方法）

```cpp
inline Expr ExclusiveOr(const Expr& left, const Expr& right)
```

创建逻辑异或节点，两侧都会求值，结果为两者布尔值不等。

- 参数 `left`：左侧操作数，按 `AsBoolean` 解释。
- 参数 `right`：右侧操作数，按 `AsBoolean` 解释。
- 返回：返回 `ExclusiveOr` 节点句柄，求值结果为布尔型。
#### `Not`（方法）

```cpp
inline Expr Not(const Expr& operand)
```

创建一元逻辑取反节点。

- 参数 `operand`：被取反的表达式，求值时按 `AsBoolean` 解释。
- 返回：返回 `Not` 节点句柄，求值结果为布尔型。
#### `EvaluateBinary`（方法）

```cpp
inline EvalValue ExpressionNode::EvaluateBinary(const EvaluationContext& context) const
```

函数 `EvaluateBinary`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `EvaluateComparison`（方法）

```cpp
inline EvalValue ExpressionNode::EvaluateComparison(const EvaluationContext& context) const
```

函数 `EvaluateComparison`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `Evaluate`（方法）

```cpp
inline EvalValue ExpressionNode::Evaluate(const EvaluationContext& context) const
```

函数 `Evaluate`：按参数完成对应操作。

- 参数 `context`：输入参数 `context`。
- 返回：操作结果。
#### `Describe`（方法）

```cpp
inline String ExpressionNode::Describe() const
```

函数 `Describe`：按参数完成对应操作。

- 返回：操作结果。
#### `LambdaExpression`（类型）

```cpp
class LambdaExpression {
```

类型 `LambdaExpression`：职责与用法见下列公开成员。

#### `LambdaExpression::Function`（别名）

```cpp
using Function = Delegate<TReturn(TArguments...)>
```

别名 `Function`：等价于声明中的目标类型。

#### `LambdaExpression::LambdaExpression`（方法）

```cpp
LambdaExpression()
```

构造无函数体、无形参的空 lambda；调用 `Compile` 前应先提供两者。

#### `LambdaExpression::LambdaExpression`（方法）

```cpp
LambdaExpression(Expr lambdaBody, Collections::List<Expr> lambdaParameters) : body(std::move(lambdaBody)) , parameters(std::move(lambdaParameters))
```

用表达式体和形参列表构造 lambda。

- 参数 `lambdaBody`：函数体表达式，通常是包含 `Parameter` 节点的复合表达式。
- 参数 `lambdaParameters`：形参表达式列表，按值接管；元素应为 `Parameter` 节点。
#### `LambdaExpression::LambdaExpression`（方法）

```cpp
LambdaExpression(Expr lambdaBody, std::initializer_list<Expr> lambdaParameters) : body(std::move(lambdaBody)) , parameters(lambdaParameters.begin(), lambdaParameters.begin() + lambdaParameters.size())
```

从初始化列表构造形参的重载，便于使用 `{ x, y }` 这样的写法。

- 参数 `lambdaBody`：函数体表达式，通常引用下面列出的形参节点。
- 参数 `lambdaParameters`：形参表达式初始化列表，元素应为 `Parameter` 节点。
#### `LambdaExpression::Body`（方法）

```cpp
const Expr& Body() const noexcept
```

读取函数体表达式句柄。

- 返回：返回内部 `Expr` 的常量引用，生命周期与 lambda 相同。
#### `LambdaExpression::Parameters`（方法）

```cpp
const Collections::List<Expr>& Parameters() const noexcept
```

读取形参表达式列表。

- 返回：返回参数列表的常量引用，元素顺序与委托签名中的参数顺序一致。
#### `LambdaExpression::ParameterCount`（方法）

```cpp
SizeType ParameterCount() const noexcept
```

返回形参数量，供调用方核对实参数目。

- 返回：返回 `parameters` 中的元素个数；空 lambda 返回 0。
#### `LambdaExpression::ToString`（方法）

```cpp
String ToString() const
```

生成 `(p1, p2) => body` 形式的可读文本。

- 返回：返回 lambda 的表达式文本；形参名取自各 `Parameter` 节点。
#### `LambdaExpression::Compile`（方法）

```cpp
Function Compile() const
```

解释执行版 Compile()（对应 Expression<TDelegate>.Compile）

- 返回：返回可调用委托：每次调用新建求值上下文，按位置绑定实参后解释执行函数体。
- 说明：捕获函数体与形参的副本；与 .NET 编译成 IL 不同，这里返回解释执行闭包，无 JIT 但调用开销更高。
#### `LambdaExpression::Invoke`（方法）

```cpp
TReturn Invoke(TArguments... arguments) const
```

一次性编译并调用 lambda，省去调用方手动保存委托。

- 参数 `arguments`：与 `TArguments` 一一对应的实参，按值转发给生成的委托。
- 返回：返回解释执行结果，已由 `FromEvalValue` 转换为 `TReturn`。
- 说明：每次调用都重新构造委托；重复调用同一 lambda 时应缓存 `Compile` 的结果。