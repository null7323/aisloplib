# ASL API 参考 · Collections

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 124 |
| 类型 / 别名 | 400 |
| 方法 / 函数 | 2576 |
| 字段 | 77 |
| 枚举值 | 5 |
| 符号总数 | 3058 |
| 已文档化 | 3058 |

## 头文件

- `ASL/Collections/AdvancedMaps.h`
- `ASL/Collections/Array.h`
- `ASL/Collections/ArraySegment.h`
- `ASL/Collections/BPlusTree.h`
- `ASL/Collections/BTree.h`
- `ASL/Collections/BinaryHeapOps.h`
- `ASL/Collections/BinarySearchBounds.h`
- `ASL/Collections/BitArray.h`
- `ASL/Collections/BitMatrix.h`
- `ASL/Collections/BitsetCount.h`
- `ASL/Collections/BitsetKernels.h`
- `ASL/Collections/BitsetPerfKernels.h`
- `ASL/Collections/BitsetRangeOps.h`
- `ASL/Collections/BlockBitsetKernels.h`
- `ASL/Collections/BlockRangeSum.h`
- `ASL/Collections/BloomFilter.h`
- `ASL/Collections/BoundedStack.h`
- `ASL/Collections/BucketCounter.h`
- `ASL/Collections/ByteHistogram.h`
- `ASL/Collections/ByteHistogramKernels.h`
- `ASL/Collections/ChunkedArray.h`
- `ASL/Collections/CircularArray.h`
- `ASL/Collections/CircularBuffer.h`
- `ASL/Collections/CircularShiftLite.h`
- `ASL/Collections/Collections.h`
- `ASL/Collections/CompactBitStructures.h`
- `ASL/Collections/ConsecutiveGroups.h`
- `ASL/Collections/ContainerBackends.h`
- `ASL/Collections/CountingBloomFilter.h`
- `ASL/Collections/CuckooFilter.h`
- `ASL/Collections/DaryHeap.h`
- `ASL/Collections/DenseQueueKernels.h`
- `ASL/Collections/Deque.h`
- `ASL/Collections/Dictionary.h`
- `ASL/Collections/DisjointSet.h`
- `ASL/Collections/DoubleEndedPriorityQueue.h`
- `ASL/Collections/DynamicBitset.h`
- `ASL/Collections/EwahBitmap.h`
- `ASL/Collections/FenwickTree.h`
- `ASL/Collections/FibonacciHeap.h`
- `ASL/Collections/FixedCapacityMap.h`
- `ASL/Collections/FlatMap.h`
- `ASL/Collections/FlatSet.h`
- `ASL/Collections/FlatSetKernels.h`
- `ASL/Collections/FlattenIndex.h`
- `ASL/Collections/ForwardLinkedList.h`
- `ASL/Collections/FreeIndexPool.h`
- `ASL/Collections/FreeSlotBitset.h`
- `ASL/Collections/GapBuffer.h`
- `ASL/Collections/GapBufferBatch.h`
- `ASL/Collections/HashSet.h`
- `ASL/Collections/HeapsAndQueues.h`
- `ASL/Collections/IndexBinaryHeap.h`
- `ASL/Collections/IndexPoolKernels.h`
- `ASL/Collections/InsertionSortLite.h`
- `ASL/Collections/IntMapKernels.h`
- `ASL/Collections/IntValueIndex.h`
- `ASL/Collections/IntervalTree.h`
- `ASL/Collections/LeftistHeap.h`
- `ASL/Collections/LinkedList.h`
- `ASL/Collections/List.h`
- `ASL/Collections/MergeAdjacentRanges.h`
- `ASL/Collections/OrderedDictionary.h`
- `ASL/Collections/PackedBitset.h`
- `ASL/Collections/PairingHeap.h`
- `ASL/Collections/PartitionIndex.h`
- `ASL/Collections/PersistentSegmentTree.h`
- `ASL/Collections/PersistentStructures.h`
- `ASL/Collections/PersistentVector.h`
- `ASL/Collections/PriorityBucketQueue.h`
- `ASL/Collections/PriorityQueue.h`
- `ASL/Collections/PriorityRingKernels.h`
- `ASL/Collections/Queue.h`
- `ASL/Collections/RadixHeap.h`
- `ASL/Collections/RadixTree.h`
- `ASL/Collections/RangeCompressor.h`
- `ASL/Collections/RangeQueries.h`
- `ASL/Collections/RangeSetKernels.h`
- `ASL/Collections/RingAverage.h`
- `ASL/Collections/RingBufferKernels.h`
- `ASL/Collections/RingIndex.h`
- `ASL/Collections/RingQueueOps.h`
- `ASL/Collections/RingShiftBytes.h`
- `ASL/Collections/RobinHoodHash.h`
- `ASL/Collections/Rope.h`
- `ASL/Collections/RoundRobinSelector.h`
- `ASL/Collections/SkewHeap.h`
- `ASL/Collections/SkipList.h`
- `ASL/Collections/SlidingWindowMin.h`
- `ASL/Collections/SmallMapKernels.h`
- `ASL/Collections/SmallMapLinear.h`
- `ASL/Collections/SmallOrderedSet.h`
- `ASL/Collections/SortedDictionary.h`
- `ASL/Collections/SortedList.h`
- `ASL/Collections/SortedSet.h`
- `ASL/Collections/Span.h`
- `ASL/Collections/SparseSet.h`
- `ASL/Collections/Specialized.h`
- `ASL/Collections/SpecializedContainers.h`
- `ASL/Collections/SplayTree.h`
- `ASL/Collections/SqrtDecomposition.h`
- `ASL/Collections/Stack.h`
- `ASL/Collections/StaticVector.h`
- `ASL/Collections/Succinct.h`
- `ASL/Collections/Treap.h`
- `ASL/Collections/WaveletMatrix.h`
- `ASL/Collections/WindowRanges.h`
- `ASL/Collections/Concurrent/BlockingCollection.h`
- `ASL/Collections/Concurrent/Concurrent.h`
- `ASL/Collections/Concurrent/ConcurrentBag.h`
- `ASL/Collections/Concurrent/ConcurrentDictionary.h`
- `ASL/Collections/Concurrent/ConcurrentStack.h`
- `ASL/Collections/Concurrent/SpscRingBuffer.h`
- `ASL/Collections/Frozen/Frozen.h`
- `ASL/Collections/Frozen/FrozenDictionary.h`
- `ASL/Collections/Frozen/FrozenSet.h`
- `ASL/Collections/Immutable/Immutable.h`
- `ASL/Collections/Implementation/KeyExtractor.h`
- `ASL/Collections/Implementation/OpenAddressTable.h`
- `ASL/Collections/Implementation/RedBlackTree.h`
- `ASL/Collections/ObjectModel/KeyedCollection.h`
- `ASL/Collections/ObjectModel/ObjectModel.h`
- `ASL/Collections/ObjectModel/ObservableCollection.h`
- `ASL/Collections/ObjectModel/ReadOnlyCollection.h`

## ASL/Collections/AdvancedMaps.h

#### `IntervalMap`（类型）

```cpp
class IntervalMap final {
```

区间映射。

#### `IntervalMap::IntervalMap`（方法）

```cpp
IntervalMap()
```

构造空映射。

#### `IntervalMap::Insert`（方法）

```cpp
bool Insert(Int64 low, Int64 high, Int64 value)
```

插入区间（覆盖相交部分）。

- 参数 `low`：左端。
- 参数 `high`：右端。
- 参数 `value`：值。
- 返回：合法返回 true。
#### `IntervalMap::Query`（方法）

```cpp
bool Query(Int64 point, Int64& output) const
```

点查询。

- 参数 `point`：查询点。
- 参数 `output`：输出值。
- 返回：命中返回 true。
#### `IntervalMap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

区间数。

#### `BidirectionalMap`（类型）

```cpp
class BidirectionalMap final {
```

双向双射哈希映射。

#### `BidirectionalMap::BidirectionalMap`（方法）

```cpp
BidirectionalMap()
```

提供 `BidirectionalMap` 相关的功能；具体语义见实现。

#### `BidirectionalMap::Add`（方法）

```cpp
bool Add(const TLeft& left, const TRight& right)
```

加入一对映射（双射保证：任一侧已存在即失败）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：成功时 true。
#### `BidirectionalMap::TryGetByLeft`（方法）

```cpp
const TRight* TryGetByLeft(const TLeft& left) const
```

按左值查右值。

- 参数 `left`：左值。
- 返回：右值指针；不存在返回 nullptr。
#### `BidirectionalMap::TryGetByRight`（方法）

```cpp
const TLeft* TryGetByRight(const TRight& right) const
```

按右值查左值。

- 参数 `right`：右值。
- 返回：左值指针；不存在返回 nullptr。
#### `BidirectionalMap::RemoveByLeft`（方法）

```cpp
bool RemoveByLeft(const TLeft& left)
```

按左值删除。

- 参数 `left`：左值。
- 返回：存在并已删除时 true。
#### `BidirectionalMap::RemoveByRight`（方法）

```cpp
bool RemoveByRight(const TRight& right)
```

按右值删除。

- 参数 `right`：右值。
- 返回：存在并已删除时 true。
#### `BidirectionalMap::ContainsLeft`（方法）

```cpp
bool ContainsLeft(const TLeft& left) const
```

左值是否存在。

- 参数 `left`：左值。
- 返回：存在时 true。
#### `BidirectionalMap::ContainsRight`（方法）

```cpp
bool ContainsRight(const TRight& right) const
```

右值是否存在。

- 参数 `right`：右值。
- 返回：存在时 true。
#### `BidirectionalMap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

映射对数。

- 返回：对数。
#### `BidirectionalMap::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `MultiDictionary`（类型）

```cpp
class MultiDictionary final {
```

一键多值哈希字典。

#### `MultiDictionary::MultiDictionary`（方法）

```cpp
MultiDictionary()
```

提供 `MultiDictionary` 相关的功能；具体语义见实现。

#### `MultiDictionary::Add`（方法）

```cpp
void Add(const K& key, const V& value)
```

追加一对映射。

- 参数 `key`：键。
- 参数 `value`：值。
#### `MultiDictionary::RemovePair`（方法）

```cpp
bool RemovePair(const K& key, const V& value)
```

删除具体一对 (key, value)；该键值列表空后整键移除。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：对存在并已删除时 true。
#### `MultiDictionary::RemoveKey`（方法）

```cpp
bool RemoveKey(const K& key)
```

删除整键（含全部值）。

- 参数 `key`：键。
- 返回：键存在时 true。
#### `MultiDictionary::TryGetValues`（方法）

```cpp
const List<V>* TryGetValues(const K& key) const
```

取某键的只读值列表。

- 参数 `key`：键。
- 返回：值列表指针；键不存在返回 nullptr。
#### `MultiDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const K& key) const
```

键是否存在。

- 参数 `key`：键。
- 返回：存在时 true。
#### `MultiDictionary::ContainsPair`（方法）

```cpp
bool ContainsPair(const K& key, const V& value) const
```

具体一对 (key, value) 是否存在。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：存在时 true。
#### `MultiDictionary::ValueCount`（方法）

```cpp
SizeType ValueCount(const K& key) const
```

某键的值个数（键不存在为 0）。

- 参数 `key`：键。
- 返回：值个数。
#### `MultiDictionary::KeyCount`（方法）

```cpp
SizeType KeyCount() const noexcept
```

键个数。

- 返回：不同键的数量。
#### `MultiDictionary::PairCount`（方法）

```cpp
SizeType PairCount() const noexcept
```

映射对总数（含重复对）。

- 返回：对数。
#### `MultiDictionary::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

#### `LinkedHashKey`（类型）

```cpp
struct LinkedHashKey {
```

保序哈希表的默认哈希器：优先用键的 GetHashCode，否则退回 ASL::Hash。

- 类型参数 `TKey`：键类型。
#### `LinkedHashKey::operator`（方法）

```cpp
SizeType operator()(const TKey& key) const noexcept
```

计算键的哈希值。

- 参数 `key`：键。
- 返回：哈希值。
#### `LinkedHashMap`（类型）

```cpp
class LinkedHashMap final {
```

保序哈希表：按插入顺序遍历，查找接近 O(1)。

- 类型参数 `TKey`：键类型，需可哈希与相等比较。
- 类型参数 `TValue`：值类型。
- 类型参数 `THash`：键哈希器，默认自动适配 GetHashCode / ASL::Hash。
#### `LinkedHashMap::Put`（方法）

```cpp
bool Put(const TKey& key, const TValue& value)
```

插入或覆盖键值。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新增返回 true；覆盖已有键返回 false（位置不变）。
#### `LinkedHashMap::TryGet`（方法）

```cpp
bool TryGet(const TKey& key, TValue& value) const
```

查找键对应的值。

- 参数 `key`：键。
- 参数 `value`：输出值；未找到时保持原值。
- 返回：找到返回 true。
#### `LinkedHashMap::Contains`（方法）

```cpp
bool Contains(const TKey& key) const
```

查询键是否存在。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `LinkedHashMap::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

删除键。

- 参数 `key`：键。
- 返回：删除成功返回 true；不存在返回 false。
#### `LinkedHashMap::Keys`（方法）

```cpp
SizeType Keys(Collections::List<TKey>& keys) const
```

按插入顺序导出键。

- 参数 `keys`：输出键列表。
- 返回：键数量。
#### `LinkedHashMap::ToLists`（方法）

```cpp
SizeType ToLists(Collections::List<TKey>& keys, Collections::List<TValue>& values) const
```

按插入顺序导出键与值。

- 参数 `keys`：输出键列表。
- 参数 `values`：输出值列表，与 keys 一一对应。
- 返回：条目数量。
#### `LinkedHashMap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

条目数量。

- 返回：当前键值对数。
#### `LinkedHashMap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：无条目返回 true。
#### `LinkedHashMap::Clear`（方法）

```cpp
void Clear()
```

清空映射。

#### `LruCacheTtl`（类型）

```cpp
class LruCacheTtl final {
```

TTL + LRU 缓存。

#### `LruCacheTtl::LruCacheTtl`（方法）

```cpp
LruCacheTtl(SizeType capacity, Int64 ttl) : capacity_(capacity < 1 ? 1 : capacity) , ttl_(ttl)
```

构造缓存。

- 参数 `capacity`：容量。
- 参数 `ttl`：存活时间。
#### `LruCacheTtl::Put`（方法）

```cpp
void Put(Int64 key, Int64 value, Int64 now)
```

写入。

- 参数 `key`：键。
- 参数 `value`：值。
- 参数 `now`：当前时间。
#### `LruCacheTtl::Get`（方法）

```cpp
bool Get(Int64 key, Int64 now, Int64& value)
```

读取。

- 参数 `key`：键。
- 参数 `now`：当前时间。
- 参数 `value`：输出值。
- 返回：命中且未过期返回 true。
#### `LruCacheTtl::Count`（方法）

```cpp
SizeType Count(Int64 now) const
```

有效条目数。

- 参数 `now`：当前时间。
- 返回：未过期条目数。
## ASL/Collections/Array.h

#### `Array`（类型）

```cpp
class Array {
```

类型 `Array`：职责与用法见下列公开成员。

#### `Array::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `Array::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `Array::DifferenceType`（别名）

```cpp
using DifferenceType = Pointer
```

别名 `DifferenceType`：等价于声明中的目标类型。

#### `Array::Reference`（别名）

```cpp
using Reference = T&
```

别名 `Reference`：等价于声明中的目标类型。

#### `Array::ConstReference`（别名）

```cpp
using ConstReference = const T&
```

别名 `ConstReference`：等价于声明中的目标类型。

#### `Array::Pointer`（别名）

```cpp
using Pointer = T*
```

别名 `Pointer`：等价于声明中的目标类型。

#### `Array::ConstPointer`（别名）

```cpp
using ConstPointer = const T*
```

别名 `ConstPointer`：等价于声明中的目标类型。

#### `Array::Iterator`（别名）

```cpp
using Iterator = T*
```

别名 `Iterator`：等价于声明中的目标类型。

#### `Array::ConstIterator`（别名）

```cpp
using ConstIterator = const T*
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `Array::ReverseIterator`（别名）

```cpp
using ReverseIterator = std::reverse_iterator<Iterator>
```

别名 `ReverseIterator`：等价于声明中的目标类型。

#### `Array::ConstReverseIterator`（别名）

```cpp
using ConstReverseIterator = std::reverse_iterator<ConstIterator>
```

别名 `ConstReverseIterator`：等价于声明中的目标类型。

#### `Array::Array`（方法）

```cpp
Array() noexcept
```

默认构造：平凡类型不初始化（与 std::array 语义一致），避免无用开销

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::Array`（方法）

```cpp
Array(std::initializer_list<T> init)
```

提供 `Array` 相关的功能；具体语义见实现。

- 参数 `init`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::operator`（方法）

```cpp
Reference operator[](SizeType index) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Array::operator`（方法）

```cpp
ConstReference operator[](SizeType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Array::At`（方法）

```cpp
Reference At(SizeType index) noexcept
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::At`（方法）

```cpp
ConstReference At(SizeType index) const noexcept
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::Front`（方法）

```cpp
Reference Front() noexcept
```

提供 `Front` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Array::Front`（方法）

```cpp
ConstReference Front() const noexcept
```

提供 `Front` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Array::Back`（方法）

```cpp
Reference Back() noexcept
```

提供 `Back` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Array::Back`（方法）

```cpp
ConstReference Back() const noexcept
```

提供 `Back` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Array::Data`（方法）

```cpp
Pointer Data() noexcept
```

提供 `Data` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::Data`（方法）

```cpp
ConstPointer Data() const noexcept
```

提供 `Data` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::Count`（方法）

```cpp
static constexpr SizeType Count()noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Array::SizeInBytes`（方法）

```cpp
static constexpr SizeType SizeInBytes() noexcept
```

返回 `SizeInBytes` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Array::IsEmpty`（方法）

```cpp
static constexpr bool IsEmpty() noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Array::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::RBegin`（方法）

```cpp
ReverseIterator RBegin() noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::RBegin`（方法）

```cpp
ConstReverseIterator RBegin() const noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::REnd`（方法）

```cpp
ReverseIterator REnd() noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::REnd`（方法）

```cpp
ConstReverseIterator REnd() const noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::Fill`（方法）

```cpp
void Fill(const T& value)
```

用同一个值填满整个数组

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::Reverse`（方法）

```cpp
void Reverse() noexcept
```

原地反转

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::Swap`（方法）

```cpp
void Swap(Array& other) noexcept
```

逐元素交换

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::AsSpan`（方法）

```cpp
Span<T, N> AsSpan() noexcept
```

转为 Span 视图

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::AsSpan`（方法）

```cpp
Span<const T, N> AsSpan() const noexcept
```

提供 `AsSpan` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Array::operator`（方法）

```cpp
bool operator==(const Array& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Array::operator`（方法）

```cpp
bool operator!=(const Array& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Array::operator`（方法）

```cpp
bool operator<(const Array& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Swap`（方法）

```cpp
inline void Swap(Array<T, N>& lhs, Array<T, N>& rhs) noexcept
```

逐元素交换两个数组

- 参数 `lhs`：其类型与用途由方法签名决定。
- 参数 `rhs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/ArraySegment.h

#### `ArraySegment`（类型）

```cpp
class ArraySegment {
```

类型 `ArraySegment`：职责与用法见下列公开成员。

#### `ArraySegment::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `ArraySegment::ValueType`（别名）

```cpp
using ValueType = typename std::remove_cv<T>::type
```

别名 `ValueType`：等价于声明中的目标类型。

#### `ArraySegment::Pointer`（别名）

```cpp
using Pointer = T*
```

别名 `Pointer`：等价于声明中的目标类型。

#### `ArraySegment::Reference`（别名）

```cpp
using Reference = T&
```

别名 `Reference`：等价于声明中的目标类型。

#### `ArraySegment::Iterator`（别名）

```cpp
using Iterator = T*
```

别名 `Iterator`：等价于声明中的目标类型。

#### `ArraySegment::ConstIterator`（别名）

```cpp
using ConstIterator = const T*
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `ArraySegment::ArraySegment`（方法）

```cpp
constexpr ArraySegment() noexcept
```

提供 `ArraySegment` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::ArraySegment`（方法）

```cpp
ArraySegment(T* array, SizeType count) noexcept : underlying(array) , underlyingCount(count) , segmentOffset(0) , segmentCount(count)
```

整个数组作为一个区间

- 参数 `array`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::ArraySegment`（方法）

```cpp
constexpr ArraySegment(T* array, SizeType offset, SizeType count) noexcept : underlying(array) , underlyingCount(offset + count) , segmentOffset(offset) , segmentCount(count)
```

数组中的 [offset, offset + count) 区间。 原生指针不携带长度，所以底层数组长度按 offset+count 记； 若需要 Array() 返回更大的原始数组，请用 Span / List 构造。

- 参数 `array`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::ArraySegment`（方法）

```cpp
ArraySegment(T (&array)[N]) noexcept : ArraySegment(array, N)
```

构造 `ArraySegment`：按参数初始化实例。

- 参数 `arg1`：输入参数 `T (&array)[N]`。
#### `ArraySegment::ArraySegment`（方法）

```cpp
explicit ArraySegment(const Span<T>& span) noexcept : ArraySegment(span.Data(), span.Count())
```

提供 `ArraySegment` 相关的功能；具体语义见实现。

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::ArraySegment`（方法）

```cpp
explicit ArraySegment(List<ValueType>& list) noexcept : ArraySegment(list.Data(), list.Count())
```

提供 `ArraySegment` 相关的功能；具体语义见实现。

- 参数 `list`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::Empty`（方法）

```cpp
static ArraySegment Empty() noexcept
```

提供 `Empty` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::Array`（方法）

```cpp
Span<T> Array() const noexcept
```

提供 `Array` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::Offset`（方法）

```cpp
constexpr SizeType Offset() const noexcept
```

提供 `Offset` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::Count`（方法）

```cpp
constexpr SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ArraySegment::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ArraySegment::AsSpan`（方法）

```cpp
Span<T> AsSpan() const noexcept
```

提供 `AsSpan` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::AsReadOnlySpan`（方法）

```cpp
Span<const T> AsReadOnlySpan() const noexcept
```

提供 `AsReadOnlySpan` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::operator`（方法）

```cpp
operator Span<T>() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `ArraySegment::operator`（方法）

```cpp
Reference operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ArraySegment::At`（方法）

```cpp
Reference At(SizeType index) const
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::Front`（方法）

```cpp
Reference Front() const
```

提供 `Front` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ArraySegment::Back`（方法）

```cpp
Reference Back() const
```

提供 `Back` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ArraySegment::Begin`（方法）

```cpp
Iterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::End`（方法）

```cpp
Iterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::begin`（方法）

```cpp
Iterator begin() const noexcept
```

提供 `begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::end`（方法）

```cpp
Iterator end() const noexcept
```

提供 `end` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::Slice`（方法）

```cpp
ArraySegment Slice(SizeType index) const
```

提供 `Slice` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::Slice`（方法）

```cpp
ArraySegment Slice(SizeType index, SizeType count) const
```

提供 `Slice` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::ToArray`（方法）

```cpp
List<ValueType> ToArray() const
```

对应 .NET 的 T[] ToArray()；ASL 的固定数组是 Array<T,N>（编译期长度）， 运行期长度只能用 List<T>，所以返回 List<T>。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArraySegment::ToList`（方法）

```cpp
List<ValueType> ToList() const
```

提供 `ToList` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ArraySegment::Equals`（方法）

```cpp
bool Equals(const ArraySegment& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ArraySegment::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ArraySegment::operator`（方法）

```cpp
bool operator==(const ArraySegment& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ArraySegment::operator`（方法）

```cpp
bool operator!=(const ArraySegment& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `MakeArraySegment`（方法）

```cpp
inline ArraySegment<T> MakeArraySegment(T* array, SizeType count) noexcept
```

对应 ArraySegment<T>.Empty 的便捷构造

- 参数 `array`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Collections::ArraySegment`（别名）

```cpp
using Collections::ArraySegment
```

别名 `Collections::ArraySegment`：等价于声明中的目标类型。

## ASL/Collections/BPlusTree.h

#### `BPlusTree`（类型）

```cpp
class BPlusTree final {
```

B+ 树，按 key 有序存储，支持高效范围查询。

- 类型参数 `TKey`：键类型，必须可用 `TCompare` 比较。
- 类型参数 `TValue`：值类型。
- 类型参数 `TCompare`：键比较器，默认 std::less。
- 说明：复制会深拷贝整棵树（unique_ptr 树不可共享），因此大树上应优先移动。
#### `BPlusTree::BPlusTree`（方法）

```cpp
explicit BPlusTree(SizeType order = 32) : maxKeys_((order < 3 ? 3 : order) - 1)
```

构造 B+ 树。

- 参数 `order`：阶数（最大子节点数），至少 3；内部节点最多 order-1 个键。
#### `BPlusTree::Insert`（方法）

```cpp
bool Insert(const TKey& key, const TValue& value)
```

插入或覆盖一个键值。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新增返回 true；覆盖已有键返回 false。
#### `BPlusTree::Find`（方法）

```cpp
bool Find(const TKey& key, TValue& value) const
```

查找键。

- 参数 `key`：键。
- 参数 `value`：输出值；未找到时保持原值。
- 返回：找到返回 true。
#### `BPlusTree::Contains`（方法）

```cpp
bool Contains(const TKey& key) const
```

查询键是否存在。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `BPlusTree::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

删除键。

- 参数 `key`：键。
- 返回：删除成功返回 true；不存在返回 false。
#### `BPlusTree::RangeQuery`（方法）

```cpp
SizeType RangeQuery(const TKey& low, const TKey& high, Collections::List<TKey>& keys, Collections::List<TValue>& values) const
```

范围查询（闭区间）。

- 参数 `low`：下界。
- 参数 `high`：上界。
- 参数 `keys`：输出键，升序。
- 参数 `values`：输出值，与 keys 一一对应。
- 返回：命中数量。
- 说明：沿全局有序的叶子链表顺序走，遇到大于上界立即停止。 支持删除后旧的下降路径可能失效，因此这里从首叶开始而非下降到 low。
#### `BPlusTree::ToList`（方法）

```cpp
SizeType ToList(Collections::List<TKey>& keys, Collections::List<TValue>& values) const
```

顺序遍历全部键值。

- 参数 `keys`：输出键。
- 参数 `values`：输出值。
- 返回：条目总数。
#### `BPlusTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

条目数。

- 返回：当前键值对数量。
#### `BPlusTree::Clear`（方法）

```cpp
void Clear()
```

清空树。

## ASL/Collections/BTree.h

#### `BTreeNode`（类型）

```cpp
struct BTreeNode final {
```

B-Tree 的物理节点。keys[i] 与 values[i] 成对出现；内部节点有 keys.size()+1 个 children，叶子节点的 children 为空。

- 类型参数 `Key`：键类型。
- 类型参数 `Value`：关联值类型。
- 说明：用 std::optional<Value> 存放关联值，是为了让 Value 不必可默认构造： 分裂/借位/合并时只是搬运 optional，不需要占位用的默认 Value。 这是对 CLRS 中"每个关键字携带一个卫星数据"的存储层实现选择。
#### `BTreeNode::keys`（字段）

```cpp
std::vector<Key> keys
```

升序排列的关键字序列。

#### `BTreeNode::values`（字段）

```cpp
std::vector<std::optional<Value>> values
```

与 keys 一一对应的关联值（用 optional 避免要求默认构造）。

#### `BTreeNode::children`（字段）

```cpp
std::vector<BTreeNode*> children
```

子女指针；叶子为空，内部节点长度为 keys.size()+1。

#### `BTreeNode::leaf`（字段）

```cpp
bool leaf = true
```

是否为叶子。

#### `BTree`（类型）

```cpp
class BTree final {
```

B-Tree：m 阶平衡查找树，采用 CLRS 第 18 章 minimum degree t 定义。 查找 / 插入 / 删除均为 O(log_t n)，中序遍历按 Compare 升序。

- 类型参数 `Key`：键类型，需可由 Compare 比较。
- 类型参数 `Value`：关联值类型，需可拷贝构造 / 拷贝赋值。
- 类型参数 `Compare`：严格弱序比较器，默认 std::less<Key>。
- 类型参数 `MinDegree`：最小度 t，必须 >= 2；默认 32（适合内存索引）。
#### `BTree::BTree`（方法）

```cpp
BTree()
```

构造空树。

- 说明：对应 CLRS 的 B-TREE-CREATE：分配一个 0 关键字的叶子作为根。 这里延迟到首次 Insert 才真正 new，使得 Clear() 后仍可继续插入， 且 noexcept 的 Clear 不会因分配而抛异常。
#### `BTree::~BTree`（方法）

```cpp
~BTree()
```

析构：递归释放所有节点。

#### `BTree::BTree`（方法）

```cpp
BTree(const BTree&)
```

构造 `BTree`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BTree&`。
#### `BTree::operator`（方法）

```cpp
BTree& operator=(const BTree&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const BTree&`。
- 返回：操作结果。
#### `BTree::BTree`（方法）

```cpp
BTree(BTree&&)
```

构造 `BTree`：按参数初始化实例。

- 参数 `arg1`：输入参数 `BTree&&`。
#### `BTree::operator`（方法）

```cpp
BTree& operator=(BTree&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `BTree&&`。
- 返回：操作结果。
#### `BTree::Insert`（方法）

```cpp
bool Insert(const Key& key, const Value& value)
```

插入键值对；若键已存在返回 false，且不改动原有值（INSERT 语义）。

- 参数 `key`：待插入的键。
- 参数 `value`：待插入的关联值。
- 返回：真正插入了新键返回 true；键已存在返回 false。
- 说明：采用 CLRS B-TREE-INSERT 的自顶向下分裂：若根已满先分裂根（树长高一层）， 随后 InsertNonFull 保证下探经过的每个节点都不是满节点，从而插入永远不会 产生超过 2t-1 个关键字的节点，所有叶子深度保持一致。
#### `BTree::InsertOrAssign`（方法）

```cpp
bool InsertOrAssign(const Key& key, const Value& value)
```

插入或覆盖：键不存在则插入，键存在则用 value 覆盖其关联值（ASSIGN / upsert 语义）。

- 参数 `key`：待插入或更新的键。
- 参数 `value`：写入的关联值。
- 返回：插入了新键返回 true；覆盖已有键的值返回 false。
- 说明：与 std::map::insert_or_assign 一致：返回值表示"是否发生了插入"。 分裂策略与 Insert 完全相同，仅在命中已有键时改为写入而非拒绝。
#### `BTree::Remove`（方法）

```cpp
bool Remove(const Key& key)
```

删除指定键。

- 参数 `key`：待删除的键。
- 返回：删除成功返回 true；键不存在返回 false。
- 说明：CLRS B-TREE-DELETE：下探前用 Fill 保证子进程至少有 t 个关键字， 因此除根之外的节点删除后不会低于 t-1 个关键字。命中内部节点关键字时， 用前驱/后继替换或先将两个子女合并（含 parent 分隔关键字）再递归删除。 若根被删空且仍有子女，则将其唯一子女提升为新根，树高随之减一。
#### `BTree::TryGet`（方法）

```cpp
bool TryGet(const Key& key, Value& value) const
```

查找指定键并取出其关联值。

- 参数 `key`：待查找的键。
- 参数 `value`：命中时写入关联值的输出参数。
- 返回：找到返回 true，否则返回 false。
- 说明：沿 CLRS B-TREE-SEARCH 的路径下降：节点内二分定位（O(log t)）， 每层选一个子女（共 O(log_t n) 层），命中即取值。
#### `BTree::Contains`（方法）

```cpp
bool Contains(const Key& key) const
```

判断指定键是否存在。

- 参数 `key`：待查找的键。
- 返回：存在返回 true，否则返回 false。
- 说明：与 TryGet 共用同一条查找路径，只是不做值的拷贝。
#### `BTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回元素个数，O(1)。

- 返回：当前键值对数量。
- 说明：用计数器而非遍历，因为树的节点是分散分配的，遍历成本 O(n)。
#### `BTree::Clear`（方法）

```cpp
void Clear() noexcept
```

清空整棵树。

- 说明：空树满足"所有叶子同深度"的不变量（只有一个隐式叶子层）。 释放后 root 置空，下次 Insert 会重新分配一个叶子根，故本函数可为 noexcept。
#### `BTree::ForEach`（方法）

```cpp
void ForEach(Visitor&& visitor) const
```

中序遍历所有键值对，按 Compare 升序；支持 visitor 返回 bool 提前终止。

- 参数 `visitor`：访问器，可接收 (const Key&, const Value&) 或 (const Key&)； 返回 bool 时，false 表示停止遍历，其余返回类型表示始终继续。
- 说明：B-Tree 的查找树性质（CLRS 性质 2）保证：对任意节点，左子女全部关键字 < 本节点关键字 < 右子女全部关键字，因此"左子女 → 本关键字 → 右子女"的中序序列天然升序。
#### `BTree::Height`（方法）

```cpp
UInt32 Height() const noexcept
```

返回树高（根节点记为 1，空树为 0）。

- 返回：根到叶的节点层数。
- 说明：沿最左路径即可测得高度。由于所有叶子同深度，任何路径长度都等于树高； 该值应为 O(log_t n)，可用于调试时验证平衡不变量。
## ASL/Collections/BinaryHeapOps.h

#### `BinaryHeapOps`（类型）

```cpp
class BinaryHeapOps final {
```

二叉堆下沉与建堆工具。

#### `BinaryHeapOps::BinaryHeapOps`（方法）

```cpp
BinaryHeapOps()
```

静态类，禁止实例化。

#### `BinaryHeapOps::SiftDown`（方法）

```cpp
static SizeType SiftDown(Int32* data, SizeType count, SizeType index, bool maxHeap = true)
```

在二叉堆中对指定下标执行下沉调整（原地）。

- 参数 `data`：堆数组。
- 参数 `count`：元素个数。
- 参数 `index`：起始下标。
- 参数 `maxHeap`：true 为大根堆，false 为小根堆。
- 返回：元素最终停留的下标；参数非法返回原下标。
#### `BinaryHeapOps::Heapify`（方法）

```cpp
static SizeType Heapify(Int32* data, SizeType count, bool maxHeap = true)
```

原地把数组整理为二叉堆。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 参数 `maxHeap`：true 为大根堆，false 为小根堆。
- 返回：堆元素个数；空数组返回 0。
#### `BinaryHeapOps::BlMin`（方法）

```cpp
static Int32 BlMin(Int32 left, Int32 right) noexcept
```

无分支最小值（算术选择，适合不可预测数据）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：较小者。
#### `BinaryHeapOps::BlMax`（方法）

```cpp
static Int32 BlMax(Int32 left, Int32 right) noexcept
```

无分支最大值（算术选择）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：较大者。
#### `BinaryHeapOps::BlClamp`（方法）

```cpp
static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
```

无分支区间钳位（lower 不大于 upper）。

- 参数 `value`：待钳位值。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：钳位结果。
#### `BinaryHeapOps::BlAbs`（方法）

```cpp
static Int32 BlAbs(Int32 value) noexcept
```

无分支绝对值（INT32_MIN 按位返回其本身）。

- 参数 `value`：输入整数。
- 返回：绝对值。
#### `BinaryHeapOps::BlSign`（方法）

```cpp
static Int32 BlSign(Int32 value) noexcept
```

无分支符号函数：负数 -1，零 0，正数 1。

- 参数 `value`：输入整数。
- 返回：符号值。
## ASL/Collections/BinarySearchBounds.h

#### `BinarySearchBounds`（类型）

```cpp
class BinarySearchBounds final {
```

有序数组的边界二分查找。

- 说明：用"半开区间 + 无分支三目"的经典写法，循环内只有一次比较， 比"命中即返回"的版本更适合有大量重复键的数组。
#### `BinarySearchBounds::BinarySearchBounds`（方法）

```cpp
BinarySearchBounds()
```

静态类，禁止实例化。

#### `BinarySearchBounds::LowerBound`（方法）

```cpp
static SizeType LowerBound(const Int32* data, SizeType count, Int32 value) noexcept
```

第一个不小于 value 的下标（下界）。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 返回：下标（可能等于 count）。
#### `BinarySearchBounds::UpperBound`（方法）

```cpp
static SizeType UpperBound(const Int32* data, SizeType count, Int32 value) noexcept
```

第一个大于 value 的下标（上界）。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 返回：下标（可能等于 count）。
#### `BinarySearchBounds::CountEqual`（方法）

```cpp
static SizeType CountEqual(const Int32* data, SizeType count, Int32 value) noexcept
```

统计 value 的出现次数。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 返回：出现次数。
#### `BinarySearchBounds::Contains`（方法）

```cpp
static bool Contains(const Int32* data, SizeType count, Int32 value) noexcept
```

判断 value 是否存在。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：目标值。
- 返回：存在返回 true。
#### `BinarySearchBounds::LoHexDigit`（方法）

```cpp
static char LoHexDigit(UInt8 value) noexcept
```

查表取 4 位值的十六进制小写字符。

- 参数 `value`：低 4 位有效的值。
- 返回：对应十六进制字符。
#### `BinarySearchBounds::FromHexDigit`（方法）

```cpp
static UInt8 FromHexDigit(char value) noexcept
```

十六进制字符转 4 位值；非法字符返回 255。

- 参数 `value`：十六进制字符。
- 返回：0 到 15 的值或 255。
#### `BinarySearchBounds::DecimalDigits`（方法）

```cpp
static SizeType DecimalDigits(UInt64 value) noexcept
```

分支友好的十进制位数计算（按 10 的幂二分）。

- 参数 `value`：无符号整数。
- 返回：十进制位数，0 返回 1。
#### `BinarySearchBounds::WriteDecimal`（方法）

```cpp
static SizeType WriteDecimal(UInt64 value, char* output, SizeType capacity) noexcept
```

把无符号整数写成十进制字节序列（不写结尾空字符）。

- 参数 `value`：无符号整数。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：缓冲区容量。
- 返回：实际写入字符数；容量不足返回 0。
#### `BinarySearchBounds::ParseDecimalPrefix`（方法）

```cpp
static SizeType ParseDecimalPrefix(const char* text, SizeType length, UInt64& value) noexcept
```

解析十进制数字前缀，遇到非数字停止。

- 参数 `text`：输入文本。
- 参数 `length`：输入长度。
- 参数 `value`：输出数值。
- 返回：消费的字符数。
## ASL/Collections/BitArray.h

#### `BitArray`（类型）

```cpp
class BitArray {
```

类型 `BitArray`：职责与用法见下列公开成员。

#### `BitArray::BitArray`（方法）

```cpp
BitArray() noexcept : words(nullptr) , bitCount(0) , wordCapacity(0)
```

提供 `BitArray` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::BitArray`（方法）

```cpp
explicit BitArray(SizeType count, bool initialValue = false) : BitArray()
```

提供 `BitArray` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 参数 `initialValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::BitArray`（方法）

```cpp
BitArray(const BitArray& other) : BitArray()
```

提供 `BitArray` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::BitArray`（方法）

```cpp
BitArray(BitArray&& other) noexcept : words(other.words) , bitCount(other.bitCount) , wordCapacity(other.wordCapacity)
```

提供 `BitArray` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::operator`（方法）

```cpp
BitArray& operator=(const BitArray& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BitArray::operator`（方法）

```cpp
BitArray& operator=(BitArray&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BitArray::~BitArray`（方法）

```cpp
~BitArray()
```

提供 `~BitArray` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `BitArray::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BitArray::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `BitArray::Get`（方法）

```cpp
bool Get(SizeType index) const noexcept
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `BitArray::Set`（方法）

```cpp
void Set(SizeType index, bool value = true) noexcept
```

设置 `Set` 对应的值；校验与副作用见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::Toggle`（方法）

```cpp
void Toggle(SizeType index) noexcept
```

提供 `Toggle` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `BitArray::operator`（方法）

```cpp
bool operator[](SizeType index) const noexcept
```

便捷下标访问（只读）

#### `BitArray::SetAll`（方法）

```cpp
void SetAll(bool value) noexcept
```

设置 `SetAll` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::Resize`（方法）

```cpp
void Resize(SizeType count, bool value = false)
```

调整位数；新增位按 value 初始化

- 参数 `count`：元素个数。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::CountSetBits`（方法）

```cpp
SizeType CountSetBits() const noexcept
```

1 的个数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::FindFirst`（方法）

```cpp
SizeType FindFirst(bool value = true) const noexcept
```

第一个为 value 的下标；不存在返回 InvalidIndex

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::And`（方法）

```cpp
BitArray& And(const BitArray& other) noexcept
```

提供 `And` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::Or`（方法）

```cpp
BitArray& Or(const BitArray& other) noexcept
```

提供 `Or` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::Xor`（方法）

```cpp
BitArray& Xor(const BitArray& other) noexcept
```

提供 `Xor` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::Not`（方法）

```cpp
BitArray& Not() noexcept
```

提供 `Not` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::operator`（方法）

```cpp
bool operator==(const BitArray& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BitArray::operator`（方法）

```cpp
bool operator!=(const BitArray& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BitArray::Words`（方法）

```cpp
const UInt64* Words() const noexcept
```

原始字指针（长度 Count 位，尾部多余位为 0）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::WordCount`（方法）

```cpp
SizeType WordCount() const noexcept
```

提供 `WordCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitArray::Swap`（方法）

```cpp
void Swap(BitArray& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/BitMatrix.h

#### `BitMatrix`（类型）

```cpp
class BitMatrix final {
```

动态二维位矩阵。每行按 64 位字对齐，行主序连续存储，末尾字的无效位恒为 0。

- 说明：适用场景：图邻接矩阵、集合交并、图像处理掩膜、高斯消元等需要二维布尔存储的算法。 与 BitArray 的区别：BitArray 是一维位流，本类把行作为独立定长切片管理， 因而可以高效地做行交换、列交换与逐行统计。
#### `BitMatrix::BitMatrix`（方法）

```cpp
BitMatrix() noexcept
```

构造空矩阵（0 行 0 列）。

#### `BitMatrix::BitMatrix`（方法）

```cpp
BitMatrix(SizeType rowCount, SizeType columnCount, bool initial = false) : rows(rowCount) , columns(columnCount) , wordsPerRow(WordsFor(columnCount)) , words(rowCount * wordsPerRow, UInt64(0))
```

构造 rows × cols 矩阵，所有位按 initial 初始化。

- 参数 `rowCount`：行数。
- 参数 `columnCount`：列数。
- 参数 `initial`：初始位值，默认 false。
#### `BitMatrix::RowCount`（方法）

```cpp
SizeType RowCount() const noexcept
```

获取行数。

- 返回：行数。
#### `BitMatrix::ColumnCount`（方法）

```cpp
SizeType ColumnCount() const noexcept
```

获取列数。

- 返回：列数。
#### `BitMatrix::Resize`（方法）

```cpp
void Resize(SizeType newRows, SizeType newColumns, bool initial = false)
```

调整尺寸。已有位在行列都未超出新范围时保留；新增行/列按 initial 填充。 列数变化会改变每行的字跨度，因此重建整块存储并逐行搬运，而不能直接 resize vector。

- 参数 `newRows`：新行数。
- 参数 `newColumns`：新列数。
- 参数 `initial`：新增区域的值，默认 false。
#### `BitMatrix::Test`（方法）

```cpp
bool Test(SizeType row, SizeType column) const
```

读取指定位；行列越界抛 ArgumentOutOfRangeException。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 返回：位值。
#### `BitMatrix::Set`（方法）

```cpp
void Set(SizeType row, SizeType column, bool value)
```

写入指定位；行列越界抛 ArgumentOutOfRangeException。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
- 参数 `value`：新位值。
#### `BitMatrix::Flip`（方法）

```cpp
void Flip(SizeType row, SizeType column)
```

翻转指定位；行列越界抛 ArgumentOutOfRangeException。

- 参数 `row`：行下标。
- 参数 `column`：列下标。
#### `BitMatrix::Clear`（方法）

```cpp
void Clear() noexcept
```

把所有位清零，保持矩阵尺寸不变。

#### `BitMatrix::Fill`（方法）

```cpp
void Fill(bool value) noexcept
```

把所有位设为 value；置 1 后必须清尾位，否则末尾填充位会计入统计。

- 参数 `value`：新位值。
#### `BitMatrix::CountOnes`（方法）

```cpp
SizeType CountOnes() const noexcept
```

全矩阵置位数。末尾位恒为 0，所以直接对所有字做 popcount 即可。

- 返回：1 的个数。
#### `BitMatrix::RowCountOnes`（方法）

```cpp
SizeType RowCountOnes(SizeType row) const noexcept
```

某一行的置位数；越界返回 0（noexcept 契约下不抛异常）。

- 参数 `row`：行下标。
- 返回：该行 1 的个数。
#### `BitMatrix::ColumnCountOnes`（方法）

```cpp
SizeType ColumnCountOnes(SizeType column) const noexcept
```

某一列的置位数；越界返回 0（noexcept 契约下不抛异常）。

- 参数 `column`：列下标。
- 返回：该列 1 的个数。
#### `BitMatrix::And`（方法）

```cpp
bool And(const BitMatrix& other)
```

按位与赋值；尺寸不一致时返回 false 且内容不变。

- 参数 `other`：右操作数。
- 返回：尺寸一致返回 true。
#### `BitMatrix::Or`（方法）

```cpp
bool Or(const BitMatrix& other)
```

按位或赋值；尺寸不一致时返回 false 且内容不变。

- 参数 `other`：右操作数。
- 返回：尺寸一致返回 true。
#### `BitMatrix::Xor`（方法）

```cpp
bool Xor(const BitMatrix& other)
```

按位异或赋值；尺寸不一致时返回 false 且内容不变。

- 参数 `other`：右操作数。
- 返回：尺寸一致返回 true。
#### `BitMatrix::Not`（方法）

```cpp
bool Not()
```

整矩阵按位取反；逐字取反后必须清尾位，避免无效位变成 1。

- 返回：恒返回 true。
#### `BitMatrix::SwapRows`（方法）

```cpp
void SwapRows(SizeType a, SizeType b)
```

交换两行（高斯消元常用）；整行字序列交换，O(wordsPerRow)。

- 参数 `a`：第一行。
- 参数 `b`：第二行。
#### `BitMatrix::SwapColumns`（方法）

```cpp
void SwapColumns(SizeType a, SizeType b)
```

交换两列；逐行按位交换，只在两位的当前值不同时才异或翻转。

- 参数 `a`：第一列。
- 参数 `b`：第二列。
#### `BitMatrix::ApproxLog2`（方法）

```cpp
static double ApproxLog2(double x) noexcept
```

以 2 为底的对数近似（位提取 + 3 项 atanh 级数，相对误差约 1e-6）。

- 参数 `x`：正实数。
- 返回：log2(x)；x 非正返回 -1e300。
#### `BitMatrix::ApproxExp2`（方法）

```cpp
static double ApproxExp2(double x) noexcept
```

2 的 x 次幂近似（就近指数归约 + 3 阶多项式，相对误差约 1e-5）。

- 参数 `x`：指数。
- 返回：2^x；溢出返回极大值，下溢返回 0。
#### `BitMatrix::ApproxInvSqrt`（方法）

```cpp
static double ApproxInvSqrt(double x) noexcept
```

魔数初值 + 一次牛顿迭代的倒数平方根近似（相对误差约 1e-3）。

- 参数 `x`：正实数。
- 返回：1/sqrt(x)；x 非正返回 0。
#### `BitMatrix::ApproxSqrt`（方法）

```cpp
static double ApproxSqrt(double x) noexcept
```

基于倒数平方根的平方根近似（相对误差约 2e-3）。

- 参数 `x`：非负数。
- 返回：sqrt(x)；x 非正返回 0。
#### `BitMatrix::ApproxHypot`（方法）

```cpp
static double ApproxHypot(double a, double b) noexcept
```

无开方的二维欧氏范数近似（较大分量乘二次多项式，误差约 2%）。

- 参数 `a`：第一分量。
- 参数 `b`：第二分量。
- 返回：近似 sqrt(a*a + b*b)。
## ASL/Collections/BitsetCount.h

#### `PopCountBytesAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline SizeType PopCountBytesAvx2(const UInt8* data, SizeType byteCount) noexcept
```

AVX2 半字节查表统计字节缓冲区置位总数（32 字节块）。

#### `CountByteAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline SizeType CountByteAvx2(const UInt8* data, SizeType length, UInt8 target) noexcept
```

AVX2 统计目标字节出现次数（32 字节比较 + 掩码位计数）。

#### `IndexOfByteAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline SizeType IndexOfByteAvx2(const UInt8* data, SizeType length, UInt8 target) noexcept
```

AVX2 查找目标字节首次出现位置。

#### `CountEqAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline SizeType CountEqAvx2(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

AVX2 统计两个字节缓冲区相同位置相等的个数。

#### `EqualAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline bool EqualAvx2(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

AVX2 判断两个字节缓冲区是否逐字节相等。

#### `XorFoldAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline UInt64 XorFoldAvx2(const UInt8* data, SizeType length) noexcept
```

AVX2 32 字节块异或折叠摘要。

#### `BitsetCount`（类型）

```cpp
class BitsetCount final {
```

位图置位计数工具。

#### `BitsetCount::BitsetCount`（方法）

```cpp
BitsetCount()
```

静态类，禁止实例化。

#### `BitsetCount::Count`（方法）

```cpp
static SizeType Count(const UInt8* bits, SizeType bitCount)
```

统计位图中置位为 1 的位数。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数，超出部分忽略。
- 返回：置位数量。
#### `BitsetCount::SimdCountByte`（方法）

```cpp
static SizeType SimdCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计字节流中目标字节的个数（SSE2 psadbw 并行累加，标量收尾）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `target`：目标字节。
- 返回：命中字节数。
#### `BitsetCount::SimdIndexOfByte`（方法）

```cpp
static SizeType SimdIndexOfByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

查找目标字节首次出现位置（SSE2 movemask + 尾零计数）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `target`：目标字节。
- 返回：首次下标；未找到返回 InvalidIndex。
#### `BitsetCount::SimdCountEq`（方法）

```cpp
static SizeType SimdCountEq(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

统计两个字节数组相同位置相等的个数（SSE2 并行比较）。

- 参数 `first`：左侧数组。
- 参数 `second`：右侧数组。
- 参数 `length`：字节数。
- 返回：相等位置的个数。
#### `BitsetCount::SimdEqual`（方法）

```cpp
static bool SimdEqual(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

字节数组逐位相等判定（SSE2 块比较 + 标量收尾）。

- 参数 `first`：左侧数组。
- 参数 `second`：右侧数组。
- 参数 `length`：字节数。
- 返回：全部相等返回 true。
#### `BitsetCount::SimdXorFold`（方法）

```cpp
static UInt64 SimdXorFold(const UInt8* data, SizeType length) noexcept
```

按 8 字节字折叠异或（硬件友好的块状摘要，不用于密码学）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：折叠得到的 64 位摘要。
## ASL/Collections/BitsetKernels.h

#### `BitsetKernels`（类型）

```cpp
class BitsetKernels final {
```

64 位字位集批处理内核工具。

#### `BitsetKernels::BitsetKernels`（方法）

```cpp
BitsetKernels()
```

静态类，禁止实例化。

#### `BitsetKernels::PopCount`（方法）

```cpp
static SizeType PopCount(const UInt64* words, SizeType wordCount) noexcept
```

统计位集的置位总数。

- 参数 `words`：64 位字数组。
- 参数 `wordCount`：字数。
- 返回：置位总数。
#### `BitsetKernels::AndInto`（方法）

```cpp
static SizeType AndInto(UInt64* destination, const UInt64* source, SizeType wordCount) noexcept
```

按位与写入目标。

- 参数 `destination`：目标位集。
- 参数 `source`：源位集。
- 参数 `wordCount`：字数。
- 返回：处理字数。
#### `BitsetKernels::OrInto`（方法）

```cpp
static SizeType OrInto(UInt64* destination, const UInt64* source, SizeType wordCount) noexcept
```

按位或写入目标。

- 参数 `destination`：目标位集。
- 参数 `source`：源位集。
- 参数 `wordCount`：字数。
- 返回：处理字数。
#### `BitsetKernels::XorInto`（方法）

```cpp
static SizeType XorInto(UInt64* destination, const UInt64* source, SizeType wordCount) noexcept
```

按位异或写入目标。

- 参数 `destination`：目标位集。
- 参数 `source`：源位集。
- 参数 `wordCount`：字数。
- 返回：处理字数。
#### `BitsetKernels::AnySet`（方法）

```cpp
static bool AnySet(const UInt64* words, SizeType wordCount) noexcept
```

判断位集是否包含任意置位。

- 参数 `words`：64 位字数组。
- 参数 `wordCount`：字数。
- 返回：存在置位返回 true。
#### `BitsetKernels::FindFirstSet`（方法）

```cpp
static SizeType FindFirstSet(const UInt64* words, SizeType wordCount) noexcept
```

查找首个置位的全局位下标。

- 参数 `words`：64 位字数组。
- 参数 `wordCount`：字数。
- 返回：位下标；不存在返回 InvalidIndex。
## ASL/Collections/BitsetPerfKernels.h

#### `BitsetPerfKernels`（类型）

```cpp
class BitsetPerfKernels final {
```

位集计数与索引内核。

#### `BitsetPerfKernels::BitsetPerfKernels`（方法）

```cpp
BitsetPerfKernels()
```

静态类，禁止实例化。

#### `BitsetPerfKernels::BitsetPerfKernelsPopCountWords`（方法）

```cpp
static SizeType BitsetPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `BitsetPerfKernels::BitsetPerfKernelsTrailingZeros64`（方法）

```cpp
static int BitsetPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `BitsetPerfKernels::BitsetPerfKernelsHash64`（方法）

```cpp
static UInt64 BitsetPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Collections/BitsetRangeOps.h

#### `BitsetRangeOps`（类型）

```cpp
class BitsetRangeOps final {
```

位图区间置位/清零/计数工具。

#### `BitsetRangeOps::BitsetRangeOps`（方法）

```cpp
BitsetRangeOps()
```

静态类，禁止实例化。

#### `BitsetRangeOps::SetRange`（方法）

```cpp
static SizeType SetRange(UInt8* bits, SizeType bitCount, SizeType from, SizeType to)
```

把位图中 [from, to) 区间内置位，返回新置位数量。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数。
- 参数 `from`：区间起点（含）。
- 参数 `to`：区间终点（不含），超出 bitCount 时截断。
- 返回：本次从 0 变为 1 的位数。
#### `BitsetRangeOps::ClearRange`（方法）

```cpp
static SizeType ClearRange(UInt8* bits, SizeType bitCount, SizeType from, SizeType to)
```

把位图中 [from, to) 区间内清位，返回新清零数量。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数。
- 参数 `from`：区间起点（含）。
- 参数 `to`：区间终点（不含），超出 bitCount 时截断。
- 返回：本次从 1 变为 0 的位数。
#### `BitsetRangeOps::CountRange`（方法）

```cpp
static SizeType CountRange(const UInt8* bits, SizeType bitCount, SizeType from, SizeType to)
```

统计位图 [from, to) 区间内置位数量。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数。
- 参数 `from`：区间起点（含）。
- 参数 `to`：区间终点（不含），超出 bitCount 时截断。
- 返回：置位数量。
## ASL/Collections/BlockBitsetKernels.h

#### `BlockBitsetKernels`（类型）

```cpp
class BlockBitsetKernels final {
```

64 位分块位集批量运算内核内核。

#### `BlockBitsetKernels::BlockBitsetKernels`（方法）

```cpp
BlockBitsetKernels()
```

静态类，禁止实例化。

#### `BlockBitsetKernels::Set`（方法）

```cpp
static void Set(UInt64* words, SizeType bits, SizeType index, bool value) noexcept
```

设置单个位。

- 参数 `words`：位集字数组。
- 参数 `bits`：总位数。
- 参数 `index`：位下标。
- 参数 `value`：目标值。
- 返回：无返回值。
#### `BlockBitsetKernels::Test`（方法）

```cpp
static bool Test(const UInt64* words, SizeType bits, SizeType index) noexcept
```

读取单个位。

- 参数 `words`：位集字数组。
- 参数 `bits`：总位数。
- 参数 `index`：位下标。
- 返回：置位返回 true，越界返回 false。
#### `BlockBitsetKernels::Count`（方法）

```cpp
static SizeType Count(const UInt64* words, SizeType wordCount) noexcept
```

统计置位数量。

- 参数 `words`：位集字数组。
- 参数 `wordCount`：字数量。
- 返回：置位数。
#### `BlockBitsetKernels::AndInto`（方法）

```cpp
static void AndInto(UInt64* target, const UInt64* source, SizeType wordCount) noexcept
```

按字执行与运算。

- 参数 `target`：目标位集。
- 参数 `source`：源位集。
- 参数 `wordCount`：字数量。
- 返回：无返回值。
#### `BlockBitsetKernels::OrInto`（方法）

```cpp
static void OrInto(UInt64* target, const UInt64* source, SizeType wordCount) noexcept
```

按字执行或运算。

- 参数 `target`：目标位集。
- 参数 `source`：源位集。
- 参数 `wordCount`：字数量。
- 返回：无返回值。
#### `BlockBitsetKernels::FirstSet`（方法）

```cpp
static SizeType FirstSet(const UInt64* words, SizeType bits) noexcept
```

查找首个置位下标。

- 参数 `words`：位集字数组。
- 参数 `bits`：总位数。
- 返回：首个置位下标，全零返回 bits。
#### `BlockBitsetKernels::Mix64`（方法）

```cpp
static UInt64 Mix64(UInt64 value) noexcept
```

Murmur3 64 位雪崩混合（无分支、无随机访问）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `BlockBitsetKernels::Mix32`（方法）

```cpp
static UInt64 Mix32(UInt32 value) noexcept
```

32 位整数扩位混合（低位分辨率友好）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `BlockBitsetKernels::CombineHash`（方法）

```cpp
static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
```

顺序敏感哈希组合（黄金比例混合）。

- 参数 `seed`：已有哈希。
- 参数 `value`：待混入的值。
- 返回：组合后的哈希。
#### `BlockBitsetKernels::HashBytesLite`（方法）

```cpp
static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
```

短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：可选种子。
- 返回：64 位指纹；空输入返回种子混合值。
#### `BlockBitsetKernels::HashStringLite`（方法）

```cpp
static UInt64 HashStringLite(const char* text) noexcept
```

以空字符结尾字符串的快速指纹。

- 参数 `text`：输入 C 字符串，可为 nullptr。
- 返回：64 位指纹。
## ASL/Collections/BlockRangeSum.h

#### `BlockRangeSum`（类型）

```cpp
class BlockRangeSum final {
```

平方根分块动态区间求和。

#### `BlockRangeSum::Initialize`（方法）

```cpp
void Initialize(const Int64* values, SizeType count)
```

用初始数组初始化。

- 参数 `values`：初始值数组。
- 参数 `count`：元素个数。
#### `BlockRangeSum::PointAdd`（方法）

```cpp
bool PointAdd(SizeType index, Int64 delta) noexcept
```

单点增加。

- 参数 `index`：下标。
- 参数 `delta`：增量。
- 返回：下标合法返回 true。
#### `BlockRangeSum::RangeSum`（方法）

```cpp
Int64 RangeSum(SizeType left, SizeType right) const noexcept
```

区间 [left, right) 求和。

- 参数 `left`：起始下标（含）。
- 参数 `right`：结束下标（不含）。
- 返回：区间和；越界裁剪。
#### `BlockRangeSum::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数。

- 返回：数量。
## ASL/Collections/BloomFilter.h

#### `FnvOffsetBasis`（字段）

```cpp
inline constexpr UInt64 FnvOffsetBasis = 0xCBF29CE484222325ull
```

FNV-1a 64 位的标准偏移基数。

#### `FnvPrime`（字段）

```cpp
inline constexpr UInt64 FnvPrime = 0x00000100000001B3ull
```

FNV-1a 64 位的标准质数（2^40 + 2^8 + 0xB3）。

#### `SecondarySeed`（字段）

```cpp
inline constexpr UInt64 SecondarySeed = 0x9E3779B97F4A7C15ull
```

由 h1 派生 h2 时用于域分离的常量（splitmix64 黄金比例增量）。

#### `Fnv1a64`（方法）

```cpp
inline UInt64 Fnv1a64(const char* data, SizeType length) noexcept
```

把字节缓冲折叠成 64 位 FNV-1a 哈希。

- 参数 `data`：字节起始位置，length 为 0 时允许为空指针。
- 参数 `length`：字节数。
- 返回：折叠后的 64 位哈希。
- 说明：逐字节处理（不做 8 字节分块），保证任意平台、任意字节序下结果一致， 便于快照比对与跨进程复现。空缓冲返回偏移基数本身，仍是确定值。
#### `SplitMix64`（方法）

```cpp
inline UInt64 SplitMix64(UInt64 value) noexcept
```

splitmix64 的无状态混合函数（Steele et al. 的 finalizer）。

- 参数 `value`：待混合的 64 位输入。
- 返回：混合后的 64 位输出。
- 说明：选它而非 std::mt19937_64：无状态、无分配、可内联，且雪崩性质良好。 三个常量均为 splitmix64 的标准取值，改动会破坏“确定性”这一前提。
#### `BloomFilter`（类型）

```cpp
class BloomFilter final {
```

布隆过滤器：只增不删的近似成员集合。

- 说明：位数组用扁平的 std::vector<UInt64> 表示，第 pos 位对应 words_[pos / 64] 的第 (pos % 64) 位。位总数不必是 64 的倍数： 尾部多出的位永远不会被置位，因此无需在取模时特判。 为什么用 % m 而不是位掩码：m 由公式算出、一般不是 2 的幂。取模只发生在 每次探测上，k <= 16，开销相对内存访问可以忽略，换来的是不浪费位空间。
#### `BloomFilter::BloomFilter`（方法）

```cpp
explicit BloomFilter(SizeType expectedItems, double falsePositiveRate = 0.01)
```

按期望插入量与目标误判率构造过滤器。

- 参数 `expectedItems`：预期插入的元素个数。
- 参数 `falsePositiveRate`：目标误判率，取值应满足 0 < rate < 1。
- 说明：参数越界不做抛异常处理，而是静默钳制：expectedItems 为 0 时按 1 处理， falsePositiveRate 不在 (0,1) 内（含 NaN）时回退到最近的有效端值。 这样构造在数学上永远有解，只有 std::vector 分配失败才会抛出。
#### `BloomFilter::Add`（方法）

```cpp
void Add(StringView value)
```

插入一个字符串（按 UTF-8/字节序列做 FNV-1a）。

- 参数 `value`：待插入的文本视图，不拷贝其内容。
#### `BloomFilter::Add`（方法）

```cpp
void Add(UInt64 value)
```

插入一个 64 位整数，直接把该值当作主哈希 h1。

- 参数 `value`：待插入的数值。
- 说明：与 Add(StringView) 的区别只在于 h1 的来源：若调用方先自行做 FNV-1a 再调用本重载，两者完全等价，便于交叉验证。
#### `BloomFilter::Contains`（方法）

```cpp
bool Contains(StringView value) const
```

查询字符串是否可能存在。

- 参数 `value`：待查询的文本视图。
- 返回：false 表示一定不存在；true 表示可能存在。
#### `BloomFilter::Contains`（方法）

```cpp
bool Contains(UInt64 value) const
```

查询 64 位整数是否可能存在。

- 参数 `value`：待查询的数值。
- 返回：false 表示一定不存在；true 表示可能存在。
#### `BloomFilter::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

位总数 m。

- 返回：位数组长度。
#### `BloomFilter::HashCount`（方法）

```cpp
UInt32 HashCount() const noexcept
```

哈希函数个数 k。

- 返回：[1, 16] 区间内的哈希次数。
#### `BloomFilter::EstimatedFalsePositiveRate`（方法）

```cpp
double EstimatedFalsePositiveRate() const noexcept
```

按当前实际置位比例估计误判率，公式为 (setBitCount / m)^k。

- 返回：[0,1] 区间内的估计值；尚未插入时返回 0。
- 说明：任一 bit 被置 1 的比例为 setBitCount/m，k 次探测全部命中的概率即为其 k 次方。这里必须用实际置位数而非逻辑插入次数：重复插入只重设同一组 bit，不会增加置位数，自然也不应抬高误判率。AddedCount() 仍保留 “累计 Add 次数”的语义，与本估计相互独立。
#### `BloomFilter::AddedCount`（方法）

```cpp
SizeType AddedCount() const noexcept
```

逻辑插入次数（含重复插入）。

- 返回：累计调用 Add 的次数。
#### `BloomFilter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部位与计数，使过滤器回到刚构造的状态。

## ASL/Collections/BoundedStack.h

#### `BoundedStack`（类型）

```cpp
class BoundedStack final {
```

定容 Int32 栈。

#### `BoundedStack::BoundedStack`（方法）

```cpp
BoundedStack()
```

构造空栈。

#### `BoundedStack::Initialize`（方法）

```cpp
void Initialize(SizeType capacity)
```

初始化容量。

- 参数 `capacity`：最大元素数。
#### `BoundedStack::Push`（方法）

```cpp
bool Push(Int32 value)
```

压栈。

- 参数 `value`：元素。
- 返回：未满返回 true。
#### `BoundedStack::Pop`（方法）

```cpp
bool Pop(Int32& value)
```

弹栈。

- 参数 `value`：输出栈顶元素。
- 返回：非空返回 true。
#### `BoundedStack::Top`（方法）

```cpp
bool Top(Int32& value) const noexcept
```

读取栈顶。

- 参数 `value`：输出栈顶元素。
- 返回：非空返回 true。
#### `BoundedStack::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数量。

- 返回：当前数量。
#### `BoundedStack::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量。

- 返回：最大容量。
#### `BoundedStack::Clear`（方法）

```cpp
void Clear() noexcept
```

清空元素。

## ASL/Collections/BucketCounter.h

#### `BucketCounter`（类型）

```cpp
class BucketCounter final {
```

整数范围桶计数工具。

#### `BucketCounter::BucketCounter`（方法）

```cpp
BucketCounter()
```

静态类，禁止实例化。

#### `BucketCounter::Count`（方法）

```cpp
static SizeType Count(const Int32* values, SizeType count, Int32 minValue, SizeType bucketCount, Collections::List<SizeType>& counts)
```

统计落在 [minValue, minValue+bucketCount) 的值。

- 参数 `values`：整数数组。
- 参数 `count`：元素个数。
- 参数 `minValue`：最小桶值。
- 参数 `bucketCount`：桶数量。
- 参数 `counts`：输出计数列表（先清空并归零）。
- 返回：落入范围的元素数量。
## ASL/Collections/ByteHistogram.h

#### `ByteHistogram`（类型）

```cpp
class ByteHistogram final {
```

字节频次直方图工具。

#### `ByteHistogram::ByteHistogram`（方法）

```cpp
ByteHistogram()
```

静态类，禁止实例化。

#### `ByteHistogram::Build`（方法）

```cpp
static SizeType Build(const UInt8* data, SizeType length, SizeType* counts)
```

统计字节流中每个字节值的出现次数。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `counts`：长度 256 的计数数组（先清零）。
- 返回：统计的字节总数。
## ASL/Collections/ByteHistogramKernels.h

#### `ByteHistogramKernels`（类型）

```cpp
class ByteHistogramKernels final {
```

字节频次统计内核工具。

#### `ByteHistogramKernels::ByteHistogramKernels`（方法）

```cpp
ByteHistogramKernels()
```

静态类，禁止实例化。

#### `ByteHistogramKernels::Build`（方法）

```cpp
static SizeType Build(const UInt8* data, SizeType length, UInt32* counts) noexcept
```

统计 256 个字节值的出现次数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `counts`：长度 256 的计数数组（先清零）。
- 返回：统计的字节总数。
#### `ByteHistogramKernels::MostFrequent`（方法）

```cpp
static bool MostFrequent(const UInt32* counts, UInt8& byte) noexcept
```

找出出现次数最多的字节（并列取最小值）。

- 参数 `counts`：256 项计数数组。
- 参数 `byte`：输出字节值。
- 返回：存在计数大于 0 的字节返回 true。
#### `ByteHistogramKernels::Missing`（方法）

```cpp
static bool Missing(const UInt32* counts, UInt8& byte) noexcept
```

找出首个未出现的字节值。

- 参数 `counts`：256 项计数数组。
- 参数 `byte`：输出字节值。
- 返回：存在未出现字节返回 true。
#### `ByteHistogramKernels::PrefixCounts`（方法）

```cpp
static SizeType PrefixCounts(const UInt32* counts, UInt32* output) noexcept
```

计算包含式前缀计数。

- 参数 `counts`：256 项计数数组。
- 参数 `output`：输出长度 256 的前缀和数组。
- 返回：输出元素个数。
#### `ByteHistogramKernels::CountByte`（方法）

```cpp
static SizeType CountByte(const UInt8* data, SizeType length, UInt8 value) noexcept
```

统计指定字节出现次数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：目标字节。
- 返回：出现次数。
## ASL/Collections/ChunkedArray.h

#### `ChunkedArray`（类型）

```cpp
class ChunkedArray {
```

固定块大小的分块数组；追加不使已有元素地址失效。

- 类型参数 `T`：元素类型。
- 类型参数 `Allocator`：元素分配器。
- 类型参数 `ChunkSize`：每块元素个数，默认 256。
#### `ChunkedArray::ChunkedArray`（方法）

```cpp
ChunkedArray()
```

构造空数组。

#### `ChunkedArray::~ChunkedArray`（方法）

```cpp
~ChunkedArray()
```

析构，释放全部元素与块。

#### `ChunkedArray::ChunkedArray`（方法）

```cpp
ChunkedArray(const ChunkedArray& other)
```

拷贝构造（逐元素深拷贝）。

- 参数 `other`：源数组。
#### `ChunkedArray::operator`（方法）

```cpp
ChunkedArray& operator=(const ChunkedArray& other)
```

拷贝赋值。

- 参数 `other`：源数组。
- 返回：自身引用。
#### `ChunkedArray::ChunkedArray`（方法）

```cpp
ChunkedArray(ChunkedArray&& other) noexcept : chunks_(std::move(other.chunks_)) , elementCount_(other.elementCount_)
```

移动构造。

- 参数 `other`：源数组。
#### `ChunkedArray::operator`（方法）

```cpp
ChunkedArray& operator=(ChunkedArray&& other) noexcept
```

移动赋值。

- 参数 `other`：源数组。
- 返回：自身引用。
#### `ChunkedArray::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：元素个数。
#### `ChunkedArray::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时返回 true。
#### `ChunkedArray::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前已分配的总容量（块数 × 块大小）。

- 返回：可容纳的元素个数。
#### `ChunkedArray::ChunkCount`（方法）

```cpp
SizeType ChunkCount() const noexcept
```

已分配的块数。

- 返回：块数。
#### `ChunkedArray::ElementsPerChunk`（方法）

```cpp
static constexpr SizeType ElementsPerChunk() noexcept
```

每块的元素个数。

- 返回：编译期常量 ChunkSize。
#### `ChunkedArray::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

按下标访问元素。

- 参数 `index`：逻辑下标。
- 返回：元素引用。
#### `ChunkedArray::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

按下标访问元素（常量）。

- 参数 `index`：逻辑下标。
- 返回：元素常量引用。
#### `ChunkedArray::Front`（方法）

```cpp
T& Front() noexcept
```

首元素。

- 返回：首元素引用。
#### `ChunkedArray::Front`（方法）

```cpp
const T& Front() const noexcept
```

首元素（常量）。

- 返回：首元素常量引用。
#### `ChunkedArray::Back`（方法）

```cpp
T& Back() noexcept
```

末元素。

- 返回：末元素引用。
#### `ChunkedArray::Back`（方法）

```cpp
const T& Back() const noexcept
```

末元素（常量）。

- 返回：末元素常量引用。
#### `ChunkedArray::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

尾部追加（O(1)，不搬迁已有元素）。

- 参数 `value`：待追加值。
#### `ChunkedArray::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

尾部追加（右值）。

- 参数 `value`：待追加值。
#### `ChunkedArray::PushFront`（方法）

```cpp
void PushFront(const T& value)
```

头部插入（O(n)：需要整体右移）。

- 参数 `value`：待插入值。
#### `ChunkedArray::PushFront`（方法）

```cpp
void PushFront(T&& value)
```

头部插入（右值，O(n)）。

- 参数 `value`：待插入值。
#### `ChunkedArray::PopBack`（方法）

```cpp
void PopBack() noexcept
```

删除末元素。

#### `ChunkedArray::PopFront`（方法）

```cpp
void PopFront() noexcept
```

删除首元素（O(n)：需要整体左移）。

#### `ChunkedArray::Insert`（方法）

```cpp
void Insert(SizeType index, const T& value)
```

在下标处插入（拷贝版本）。

- 参数 `index`：插入位置。
- 参数 `value`：待插入值。
#### `ChunkedArray::Insert`（方法）

```cpp
void Insert(SizeType index, T&& value)
```

在下标处插入（右值版本）。

- 参数 `index`：插入位置。
- 参数 `value`：待插入值。
#### `ChunkedArray::Erase`（方法）

```cpp
void Erase(SizeType index)
```

删除下标处的元素。

- 参数 `index`：元素下标。
#### `ChunkedArray::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

删除下标处的元素（.NET 风格别名）。

- 参数 `index`：元素下标。
#### `ChunkedArray::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有元素并释放块。

#### `ChunkedArray::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

预留至少 count 个元素的块。

- 参数 `count`：期望容量。
#### `ChunkedArray::Swap`（方法）

```cpp
void Swap(ChunkedArray& other) noexcept
```

与另一个数组交换内容。

- 参数 `other`：另一个数组。
## ASL/Collections/CircularArray.h

#### `CircularArray`（类型）

```cpp
class CircularArray {
```

可增长的双端环形数组。

- 类型参数 `T`：元素类型。
- 类型参数 `Allocator`：元素分配器。
#### `CircularArray::CircularArray`（方法）

```cpp
CircularArray()
```

构造空数组。

#### `CircularArray::~CircularArray`（方法）

```cpp
~CircularArray()
```

析构，释放全部元素与缓冲。

#### `CircularArray::CircularArray`（方法）

```cpp
CircularArray(const CircularArray& other)
```

拷贝构造。

- 参数 `other`：源数组。
#### `CircularArray::operator`（方法）

```cpp
CircularArray& operator=(const CircularArray& other)
```

拷贝赋值。

- 参数 `other`：源数组。
- 返回：自身引用。
#### `CircularArray::CircularArray`（方法）

```cpp
CircularArray(CircularArray&& other) noexcept : slots_(other.slots_) , head_(other.head_) , elementCount_(other.elementCount_) , capacity_(other.capacity_)
```

移动构造。

- 参数 `other`：源数组。
#### `CircularArray::operator`（方法）

```cpp
CircularArray& operator=(CircularArray&& other) noexcept
```

移动赋值。

- 参数 `other`：源数组。
- 返回：自身引用。
#### `CircularArray::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：元素个数。
#### `CircularArray::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时返回 true。
#### `CircularArray::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前容量（恒为 2 的幂）。

- 返回：容量。
#### `CircularArray::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

按下标访问元素。

- 参数 `index`：逻辑下标。
- 返回：元素引用。
#### `CircularArray::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

按下标访问元素（常量）。

- 参数 `index`：逻辑下标。
- 返回：元素常量引用。
#### `CircularArray::Front`（方法）

```cpp
T& Front() noexcept
```

首元素。

- 返回：首元素引用。
#### `CircularArray::Front`（方法）

```cpp
const T& Front() const noexcept
```

首元素（常量）。

- 返回：首元素常量引用。
#### `CircularArray::Back`（方法）

```cpp
T& Back() noexcept
```

末元素。

- 返回：末元素引用。
#### `CircularArray::Back`（方法）

```cpp
const T& Back() const noexcept
```

末元素（常量）。

- 返回：末元素常量引用。
#### `CircularArray::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

尾部追加（均摊 O(1)）。

- 参数 `value`：待追加值。
#### `CircularArray::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

尾部追加（右值）。

- 参数 `value`：待追加值。
#### `CircularArray::PushFront`（方法）

```cpp
void PushFront(const T& value)
```

头部追加（O(1)）。

- 参数 `value`：待插入值。
#### `CircularArray::PushFront`（方法）

```cpp
void PushFront(T&& value)
```

头部追加（右值，O(1)）。

- 参数 `value`：待插入值。
#### `CircularArray::PopFront`（方法）

```cpp
void PopFront() noexcept
```

删除首元素（O(1)）。

#### `CircularArray::PopBack`（方法）

```cpp
void PopBack() noexcept
```

删除末元素（O(1)）。

#### `CircularArray::Insert`（方法）

```cpp
void Insert(SizeType index, const T& value)
```

在下标处插入（拷贝版本）。

- 参数 `index`：插入位置。
- 参数 `value`：待插入值。
#### `CircularArray::Insert`（方法）

```cpp
void Insert(SizeType index, T&& value)
```

在下标处插入（右值版本）。

- 参数 `index`：插入位置。
- 参数 `value`：待插入值。
#### `CircularArray::Erase`（方法）

```cpp
void Erase(SizeType index)
```

删除下标处的元素。

- 参数 `index`：元素下标。
#### `CircularArray::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

删除下标处的元素（.NET 风格别名）。

- 参数 `index`：元素下标。
#### `CircularArray::Clear`（方法）

```cpp
void Clear() noexcept
```

清空元素但保留缓冲。

#### `CircularArray::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

预留至少 count 个元素的容量。

- 参数 `count`：期望容量。
#### `CircularArray::TrimExcess`（方法）

```cpp
void TrimExcess()
```

把容量收缩到刚好容纳现有元素。

#### `CircularArray::Swap`（方法）

```cpp
void Swap(CircularArray& other) noexcept
```

与另一个数组交换内容。

- 参数 `other`：另一个数组。
## ASL/Collections/CircularBuffer.h

#### `CircularBuffer`（类型）

```cpp
class CircularBuffer {
```

类型 `CircularBuffer`：职责与用法见下列公开成员。

#### `CircularBuffer::CircularBuffer`（方法）

```cpp
explicit CircularBuffer(SizeType capacity) : capacityValue(capacity)
```

构造指定容量的环形缓冲。

- 参数 `capacity`：容量（元素个数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::CircularBuffer`（方法）

```cpp
CircularBuffer(const CircularBuffer& other) : capacityValue(other.capacityValue)
```

深拷贝构造。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::CircularBuffer`（方法）

```cpp
CircularBuffer(CircularBuffer&& other) noexcept : buffer(other.buffer) , capacityValue(other.capacityValue) , head(other.head) , elementCount(other.elementCount)
```

移动构造：窃取对方的缓冲区。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::~CircularBuffer`（方法）

```cpp
~CircularBuffer() noexcept
```

提供 `~CircularBuffer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::operator`（方法）

```cpp
CircularBuffer& operator=(const CircularBuffer& other)
```

拷贝赋值（复制-交换，异常安全）。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::operator`（方法）

```cpp
CircularBuffer& operator=(CircularBuffer&& other) noexcept
```

移动赋值。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Swap`（方法）

```cpp
void Swap(CircularBuffer& other) noexcept
```

交换两个缓冲区的内容。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前元素个数。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

是否已满。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Front`（方法）

```cpp
T& Front() noexcept
```

首元素（调用方保证非空）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Front`（方法）

```cpp
const T& Front() const noexcept
```

首元素（只读）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Back`（方法）

```cpp
T& Back() noexcept
```

末元素（调用方保证非空）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Back`（方法）

```cpp
const T& Back() const noexcept
```

末元素（只读）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

按逻辑下标取元素（无边界检查）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

按逻辑下标取元素（只读，无边界检查）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::At`（方法）

```cpp
T& At(SizeType index)
```

按逻辑下标取元素（越界抛 std::out_of_range）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

尾部追加；满时覆盖最旧的元素。

- 参数 `value`：待追加的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

尾部追加（移动语义）。

- 参数 `value`：待追加的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::PushFront`（方法）

```cpp
void PushFront(const T& value)
```

头部追加；满时覆盖最新的元素。

- 参数 `value`：待追加的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::EmplaceBack`（方法）

```cpp
void EmplaceBack(Args&&... args)
```

原地构造并追加到尾部。

- 参数 `args`：构造参数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::EmplaceFront`（方法）

```cpp
void EmplaceFront(Args&&... args)
```

原地构造并追加到头部。

- 参数 `args`：构造参数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::PopFront`（方法）

```cpp
void PopFront() noexcept
```

移除首元素。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::PopBack`（方法）

```cpp
void PopBack() noexcept
```

移除末元素。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有元素（容量不变）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Rotate`（方法）

```cpp
void Rotate(SizeType delta)
```

整体轮转：新的 front 是原来的第 delta 个元素。

- 参数 `delta`：轮转量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
- 说明：不能直接移动 head：只有缓冲区满时，物理占用窗口才覆盖整个环； 未满时移动 head 会让逻辑下标指到尚未构造的槽位。这里用 "三段反转"做原地 std::rotate，head 不变、无需分配内存。
#### `CircularBuffer::SetCapacity`（方法）

```cpp
void SetCapacity(SizeType newCapacity)
```

改变容量；超出新容量时丢弃最旧的元素（Boost 口径）。

- 参数 `newCapacity`：新容量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Data`（方法）

```cpp
T* Data() noexcept
```

物理缓冲区起点（只有线性化之后才表示首元素）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Data`（方法）

```cpp
const T* Data() const noexcept
```

物理缓冲区起点（只读）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::IsLinearized`（方法）

```cpp
bool IsLinearized() const noexcept
```

元素是否已经占据一段连续内存。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Linearize`（方法）

```cpp
T* Linearize()
```

把元素搬到从物理下标 0 开始的连续区间，之后可直接当 Span 用。

- 返回：线性化后的起始指针。
#### `CircularBuffer::IndexOf`（方法）

```cpp
SizeType IndexOf(const T& value) const
```

线性查找，返回逻辑下标；未找到返回 SizeType(-1)。

- 参数 `value`：待查找的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

是否包含某个值。

- 参数 `value`：待查找的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::ForEach`（方法）

```cpp
void ForEach(TAction action) const
```

按逻辑顺序遍历所有元素。

- 参数 `action`：对每个元素调用的可调用对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CircularBuffer::ToArray`（方法）

```cpp
List<T> ToArray() const
```

按逻辑顺序导出一份独立副本。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/CircularShiftLite.h

#### `CircularShiftLite`（类型）

```cpp
class CircularShiftLite final {
```

环形缓冲的连续可读写跨度计算。

- 说明：环形缓冲的一次读写常常跨过末尾，需要分两段处理； 这里把"从 index 起连续多少个元素"算成一个返回值，调用方无需分支。
#### `CircularShiftLite::CircularShiftLite`（方法）

```cpp
CircularShiftLite()
```

静态类，禁止实例化。

#### `CircularShiftLite::Contiguous`（方法）

```cpp
static SizeType Contiguous(SizeType index, SizeType wanted, SizeType capacity) noexcept
```

从 index 起可连续访问的元素个数。

- 参数 `index`：起始下标。
- 参数 `wanted`：希望访问的元素个数。
- 参数 `capacity`：环形容量。
- 返回：不跨越末尾的最大连续元素数。
#### `CircularShiftLite::Advance`（方法）

```cpp
static SizeType Advance(SizeType index, SizeType step, SizeType capacity) noexcept
```

下标前进（取模）。

- 参数 `index`：当前下标。
- 参数 `step`：步长。
- 参数 `capacity`：容量。
- 返回：前进后的下标。
#### `CircularShiftLite::Used`（方法）

```cpp
static SizeType Used(SizeType readIndex, SizeType writeIndex, SizeType capacity) noexcept
```

已填充元素个数（读写下标分别在环形上）。

- 参数 `readIndex`：读下标。
- 参数 `writeIndex`：写下标。
- 参数 `capacity`：容量。
- 返回：已用元素数；写追上读时视为满。
#### `CircularShiftLite::Free`（方法）

```cpp
static SizeType Free(SizeType readIndex, SizeType writeIndex, SizeType capacity) noexcept
```

剩余可写元素个数。

- 参数 `readIndex`：读下标。
- 参数 `writeIndex`：写下标。
- 参数 `capacity`：容量。
- 返回：空闲元素数（保留一个空位以区分满/空）。
#### `CircularShiftLite::Split`（方法）

```cpp
static SizeType Split(SizeType index, SizeType wanted, SizeType capacity, SizeType& firstLength, SizeType& secondLength) noexcept
```

把逻辑区间拆成两段连续跨度。

- 参数 `index`：起始下标。
- 参数 `wanted`：希望访问元素数。
- 参数 `capacity`：容量。
- 参数 `firstLength`：输出第一段长度。
- 参数 `secondLength`：输出第二段长度。
- 返回：实际可访问元素总数。
## ASL/Collections/Collections.h

#### `BinaryHeap`（类型）

```cpp
class BinaryHeap final {
```

基于连续数组的二叉堆算法集合。

#### `BinaryHeap::BinaryHeap`（方法）

```cpp
BinaryHeap()
```

静态类，禁止实例化。

#### `BinaryHeap::Heapify`（方法）

```cpp
static void Heapify(T* data, SizeType count, TComparison comparison)
```

自底向上原地堆化，复杂度 O(n)。

- 参数 `data`：连续数组首指针。
- 参数 `count`：元素个数。
- 参数 `comparison`：comp(a,b) 为 true 表示 a 优先级低于 b。
- 类型参数 `T`：元素类型，须可移动赋值。
- 类型参数 `TComparison`：严格弱序比较器。
#### `BinaryHeap::Push`（方法）

```cpp
static bool Push(T* data, SizeType& count, SizeType capacity, T&& value, TComparison comparison)
```

向已堆化数组追加一个元素并保持堆性质。

- 参数 `data`：堆数组（调用后 count 增加 1）。
- 参数 `count`：当前元素个数，成功时自增。
- 参数 `capacity`：数组容量上限。
- 参数 `value`：待插入元素（按移动写入）。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型，须可移动赋值。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：容量允许并插入成功返回 true；已满或 data 为空返回 false。
#### `BinaryHeap::Pop`（方法）

```cpp
static bool Pop(T* data, SizeType& count, T& out, TComparison comparison)
```

弹出堆顶元素并保持堆性质。

- 参数 `data`：堆数组。
- 参数 `count`：当前元素个数，成功时自减。
- 参数 `out`：成功时写入堆顶元素；空堆保持不变。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型，须可移动赋值。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：非空并弹出成功返回 true；空堆返回 false。
#### `BinaryHeap::Top`（方法）

```cpp
static const T& Top(const T* data) noexcept
```

读取堆顶元素引用。

- 参数 `data`：堆数组（非空）。
- 类型参数 `T`：元素类型。
- 返回：堆顶元素的常量引用。
#### `BinaryHeap::IsHeap`（方法）

```cpp
static bool IsHeap(const T* data, SizeType count, TComparison comparison)
```

检查数组是否满足堆性质。

- 参数 `data`：数组首指针。
- 参数 `count`：元素个数。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：严格弱序比较器。
- 返回：满足堆性质返回 true（0/1 个元素恒为 true）。
#### `BinaryHeap::Sort`（方法）

```cpp
static void Sort(T* data, SizeType count, TComparison comparison)
```

原地堆排序：按比较器升序（comp 语义）排列整个数组。

- 参数 `data`：数组首指针。
- 参数 `count`：元素个数。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型，须可移动赋值。
- 类型参数 `TComparison`：严格弱序比较器。
#### `BitBlit`（类型）

```cpp
class BitBlit final {
```

字对齐批量位运算快速路径。

#### `BitBlit::BitBlit`（方法）

```cpp
BitBlit()
```

静态类，禁止实例化。

#### `BitBlit::BitsPerWord`（字段）

```cpp
static constexpr SizeType BitsPerWord = 64
```

每个 UInt64 字的位数。

#### `BitBlit::WordsFor`（方法）

```cpp
static SizeType WordsFor(SizeType bitCount) noexcept
```

计算覆盖 bitCount 位所需的 UInt64 字数。

- 参数 `bitCount`：位数。
- 返回：字数；0 位返回 0。
#### `BitBlit::TailMask`（方法）

```cpp
static UInt64 TailMask(SizeType bitCount) noexcept
```

计算最后一个字中有效位的掩码。

- 参数 `bitCount`：位数。
- 返回：尾字有效位掩码（位数为 64 的倍数时返回 ~0ull）。
#### `BitBlit::AndInto`（方法）

```cpp
static void AndInto(UInt64* dst, const UInt64* src, SizeType bitCount) noexcept
```

原地按位与（dst &= src）。

- 参数 `dst`：目标字数组。
- 参数 `src`：源字数组。
- 参数 `bitCount`：有效位数。
#### `BitBlit::OrInto`（方法）

```cpp
static void OrInto(UInt64* dst, const UInt64* src, SizeType bitCount) noexcept
```

原地按位或（dst |= src）。

- 参数 `dst`：目标字数组。
- 参数 `src`：源字数组。
- 参数 `bitCount`：有效位数。
#### `BitBlit::XorInto`（方法）

```cpp
static void XorInto(UInt64* dst, const UInt64* src, SizeType bitCount) noexcept
```

原地按位异或（dst ^= src）。

- 参数 `dst`：目标字数组。
- 参数 `src`：源字数组。
- 参数 `bitCount`：有效位数。
#### `BitBlit::AndNotInto`（方法）

```cpp
static void AndNotInto(UInt64* dst, const UInt64* src, SizeType bitCount) noexcept
```

原地按位清除（dst &= ~src）。

- 参数 `dst`：目标字数组。
- 参数 `src`：源字数组。
- 参数 `bitCount`：有效位数。
#### `BitBlit::SetRange`（方法）

```cpp
static void SetRange(UInt64* words, SizeType bitCount, SizeType start, SizeType length, bool value) noexcept
```

把指定位区间统一置 1 或清 0（支持任意非对齐起点与长度）。

- 参数 `words`：字数组。
- 参数 `bitCount`：总有效位数。
- 参数 `start`：区间起点（含）。
- 参数 `length`：区间长度。
- 参数 `value`：true 置位，false 清除。
#### `BitBlit::CountSetBits`（方法）

```cpp
static SizeType CountSetBits(const UInt64* words, SizeType bitCount) noexcept
```

统计有效位中置位（1）的个数。

- 参数 `words`：字数组。
- 参数 `bitCount`：有效位数。
- 返回：置位总数；空位图返回 0。
#### `BitBlit::FindFirstSet`（方法）

```cpp
static SizeType FindFirstSet(const UInt64* words, SizeType bitCount) noexcept
```

查找第一个置位位的下标。

- 参数 `words`：字数组。
- 参数 `bitCount`：有效位数。
- 返回：首个置位下标；没有置位返回 InvalidIndex。
#### `BitFieldOps`（类型）

```cpp
class BitFieldOps final {
```

UInt64 字数组上的跨字位域读写工具。

#### `BitFieldOps::BitFieldOps`（方法）

```cpp
BitFieldOps()
```

静态类，禁止实例化。

#### `BitFieldOps::TryExtract`（方法）

```cpp
static bool TryExtract(const UInt64* words, SizeType wordCount, SizeType bitOffset, UInt32 width, UInt64& output) noexcept
```

从位数组提取指定偏移与宽度的无符号字段。

- 参数 `words`：位数组（每字 64 位，小端位编号）。
- 参数 `wordCount`：字个数。
- 参数 `bitOffset`：字段起始位偏移。
- 参数 `width`：字段宽度，范围 1..64。
- 参数 `output`：成功时写入低位对齐的字段值，失败保持不变。
- 返回：字数组范围足够返回 true；宽度非法或越界返回 false。
#### `BitFieldOps::TryDeposit`（方法）

```cpp
static bool TryDeposit(UInt64* words, SizeType wordCount, SizeType bitOffset, UInt32 width, UInt64 value) noexcept
```

向位数组写入指定偏移与宽度的无符号字段（保留位域外位）。

- 参数 `words`：可写位数组。
- 参数 `wordCount`：字个数。
- 参数 `bitOffset`：字段起始位偏移。
- 参数 `width`：字段宽度，范围 1..64。
- 参数 `value`：待写入值（仅低 width 位有效）。
- 返回：成功写入返回 true；宽度非法或越界返回 false 且不改存储。
#### `BitFieldOps::GetBit`（方法）

```cpp
static bool GetBit(const UInt64* words, SizeType wordCount, SizeType bitIndex, bool& output) noexcept
```

读取单个位（0 或 1）。

- 参数 `words`：位数组。
- 参数 `wordCount`：字个数。
- 参数 `bitIndex`：位下标。
- 返回：位值；越界返回 false。
#### `BitFieldOps::SetBit`（方法）

```cpp
static bool SetBit(UInt64* words, SizeType wordCount, SizeType bitIndex, bool value) noexcept
```

设置单个位（不修改其他位）。

- 参数 `words`：可写位数组。
- 参数 `wordCount`：字个数。
- 参数 `bitIndex`：位下标。
- 参数 `value`：目标位值。
- 返回：位下标越界返回 false 且不修改存储。
#### `BitSetIter`（类型）

```cpp
class BitSetIter final {
```

UInt64 位图的置位/清零位检索工具。

#### `BitSetIter::BitSetIter`（方法）

```cpp
BitSetIter()
```

静态类，禁止实例化。

#### `BitSetIter::NextSet`（方法）

```cpp
static SizeType NextSet(const UInt64* words, SizeType bitCount, SizeType start = 0) noexcept
```

查找从 start 起第一个置位位。

- 参数 `words`：位图字数组。
- 参数 `bitCount`：有效位数。
- 参数 `start`：起始位下标。
- 返回：首个置位下标；无命中返回 InvalidIndex。
#### `BitSetIter::NextClear`（方法）

```cpp
static SizeType NextClear(const UInt64* words, SizeType bitCount, SizeType start = 0) noexcept
```

查找从 start 起第一个清零位。

- 参数 `words`：位图字数组。
- 参数 `bitCount`：有效位数。
- 参数 `start`：起始位下标。
- 返回：首个清零位下标；无命中返回 InvalidIndex。
#### `BitSetIter::PrevSet`（方法）

```cpp
static SizeType PrevSet(const UInt64* words, SizeType bitCount, SizeType start) noexcept
```

查找不晚于 start 的最后一个置位位。

- 参数 `words`：位图字数组。
- 参数 `bitCount`：有效位数。
- 参数 `start`：搜索起点上界（含）；超出有效位时按末位处理。
- 返回：最后一个置位下标；无命中返回 InvalidIndex。
#### `BitSetIter::CountRange`（方法）

```cpp
static SizeType CountRange(const UInt64* words, SizeType bitCount, SizeType bitBegin, SizeType bitEnd) noexcept
```

统计半开位区间 [bitBegin, bitEnd) 内的置位个数。

- 参数 `words`：位图字数组。
- 参数 `bitCount`：有效位数。
- 参数 `bitBegin`：区间起点（含）。
- 参数 `bitEnd`：区间终点（不含），超出 bitCount 时截断。
- 返回：区间内置位个数。
#### `BitSetIter::CollectSet`（方法）

```cpp
static SizeType CollectSet(const UInt64* words, SizeType bitCount, List<SizeType>& output, SizeType limit = 0)
```

收集置位下标到列表中。

- 参数 `words`：位图字数组。
- 参数 `bitCount`：有效位数。
- 参数 `output`：输出列表（调用前清空）。
- 参数 `limit`：最多收集个数；0 表示不限制。
- 返回：实际收集个数。
#### `BitSetScan`（类型）

```cpp
class BitSetScan final {
```

位向量区间操作与置位位扫描工具。

#### `BitSetScan::BitSetScan`（方法）

```cpp
BitSetScan()
```

静态类，禁止实例化。

#### `BitSetScan::WordCount`（方法）

```cpp
static SizeType WordCount(SizeType bitCount) noexcept
```

计算容纳指定位数需要的 UInt64 字个数。

- 参数 `bitCount`：逻辑位数。
- 返回：字个数；0 位返回 0。
#### `BitSetScan::SetRange`（方法）

```cpp
static SizeType SetRange(UInt64* words, SizeType bitCount, SizeType begin, SizeType count) noexcept
```

把区间内所有位置为 1（超出逻辑位数的尾部保持为 0）。

- 参数 `words`：位数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `begin`：起始位下标。
- 参数 `count`：区间位数。
- 返回：实际置位的位数；空指针或空区间返回 0。
#### `BitSetScan::ClearRange`（方法）

```cpp
static SizeType ClearRange(UInt64* words, SizeType bitCount, SizeType begin, SizeType count) noexcept
```

把区间内所有位清零。

- 参数 `words`：位数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `begin`：起始位下标。
- 参数 `count`：区间位数。
- 返回：实际清除的位数；空指针或空区间返回 0。
#### `BitSetScan::CountRange`（方法）

```cpp
static SizeType CountRange(const UInt64* words, SizeType bitCount, SizeType begin, SizeType count) noexcept
```

统计区间内置位的个数。

- 参数 `words`：位数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `begin`：起始位下标。
- 参数 `count`：区间位数。
- 返回：区间内 1 的个数；空指针或空区间返回 0。
#### `BitSetScan::AnyInRange`（方法）

```cpp
static bool AnyInRange(const UInt64* words, SizeType bitCount, SizeType begin, SizeType count) noexcept
```

判断区间内是否存在至少一个置位。

- 参数 `words`：位数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `begin`：起始位下标。
- 参数 `count`：区间位数。
- 返回：存在置位返回 true；否则返回 false。
#### `BitSetScan::NextSetBit`（方法）

```cpp
static SizeType NextSetBit(const UInt64* words, SizeType bitCount, SizeType from) noexcept
```

查找从 from 起第一个置位的位置。

- 参数 `words`：位数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `from`：起始位下标。
- 返回：首个为 1 的下标；不存在返回 bitCount。
#### `BitSetScan::NextClearBit`（方法）

```cpp
static SizeType NextClearBit(const UInt64* words, SizeType bitCount, SizeType from) noexcept
```

查找从 from 起第一个清零的位置。

- 参数 `words`：位数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `from`：起始位下标。
- 返回：首个为 0 的下标；不存在返回 bitCount。
#### `DeadlineQueue`（类型）

```cpp
class DeadlineQueue final {
```

绑定外部数组的截止时刻小顶堆。

#### `DeadlineQueue::DeadlineQueue`（方法）

```cpp
DeadlineQueue() noexcept
```

构造未绑定的空队列。

#### `DeadlineQueue::Bind`（方法）

```cpp
bool Bind(UInt64* deadlines, UInt32* ids, SizeType capacity) noexcept
```

绑定截止时刻与 ID 数组并清空。

- 参数 `deadlines`：UInt64 截止时刻数组。
- 参数 `ids`：UInt32 任务 ID 数组。
- 参数 `capacity`：容量，两数组均须至少该长度。
- 返回：参数合法返回 true。
#### `DeadlineQueue::Clear`（方法）

```cpp
void Clear() noexcept
```

清空队列计数。

#### `DeadlineQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前元素数。

- 返回：队列长度。
#### `DeadlineQueue::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

队列容量。

- 返回：绑定容量；未绑定为 0。
#### `DeadlineQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：计数为 0 返回 true。
#### `DeadlineQueue::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

是否已满。

- 返回：未绑定或计数等于容量返回 true。
#### `DeadlineQueue::Push`（方法）

```cpp
bool Push(UInt64 deadline, UInt32 id) noexcept
```

入队一个定时任务。

- 参数 `deadline`：截止时刻。
- 参数 `id`：任务 ID。
- 返回：未满返回 true。
#### `DeadlineQueue::Peek`（方法）

```cpp
bool Peek(UInt64& deadline, UInt32& id) const noexcept
```

读取堆顶（最早截止）任务而不出队。

- 参数 `deadline`：成功时写入截止时刻。
- 参数 `id`：成功时写入任务 ID。
- 返回：非空返回 true。
#### `DeadlineQueue::Pop`（方法）

```cpp
bool Pop(UInt64& deadline, UInt32& id) noexcept
```

弹出最早截止任务。

- 参数 `deadline`：成功时写入截止时刻。
- 参数 `id`：成功时写入任务 ID。
- 返回：非空返回 true；空队列输出不变。
#### `DeadlineQueue::CountExpired`（方法）

```cpp
SizeType CountExpired(UInt64 now) const noexcept
```

统计截止时刻不晚于 now 的任务数。

- 参数 `now`：当前时刻。
- 返回：已到期数量。
#### `HashIndex`（类型）

```cpp
class HashIndex final {
```

64 位键到 32 位值的开放寻址哈希索引。

#### `HashIndex::Slot`（类型）

```cpp
struct Slot {
```

哈希槽：键、值与使用状态。

#### `HashIndex::Slot::Key`（字段）

```cpp
UInt64 Key
```

键值（State 为 0 时无意义）。

#### `HashIndex::Slot::Value`（字段）

```cpp
UInt32 Value
```

映射到的 32 位值。

#### `HashIndex::Slot::State`（字段）

```cpp
UInt8 State
```

槽状态：0 空，1 占用，2 墓碑。

#### `HashIndex::HashIndex`（方法）

```cpp
HashIndex()
```

构造空索引。

#### `HashIndex::Mix`（方法）

```cpp
static UInt64 Mix(UInt64 key) noexcept
```

splitmix64 混合函数。

- 参数 `key`：原始 64 位键。
- 返回：雪崩混合后的 64 位哈希值。
#### `HashIndex::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前映射条目数。

- 返回：有效键值对个数。
#### `HashIndex::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前槽数组容量（2 的幂）。

- 返回：槽个数；未分配时为 0。
#### `HashIndex::Clear`（方法）

```cpp
void Clear()
```

清空所有映射但保留容量。

#### `HashIndex::Reserve`（方法）

```cpp
bool Reserve(SizeType expectedCount)
```

预留容量以容纳期望条目数，必要时原地重哈希。

- 参数 `expectedCount`：期望下界。
- 返回：成功（含已足够）返回 true。
#### `HashIndex::Insert`（方法）

```cpp
bool Insert(UInt64 key, UInt32 value)
```

插入新键；键已存在时失败且不覆盖。

- 参数 `key`：键。
- 参数 `value`：关联值。
- 返回：插入成功返回 true；键已存在返回 false。
#### `HashIndex::Set`（方法）

```cpp
bool Set(UInt64 key, UInt32 value)
```

写入键值：键存在时覆盖值，不存在时插入。

- 参数 `key`：键。
- 参数 `value`：新值。
- 返回：创建了新条目返回 true，覆盖已有条目返回 false。
#### `HashIndex::Find`（方法）

```cpp
bool Find(UInt64 key, UInt32& value) const noexcept
```

按键查找关联值。

- 参数 `key`：键。
- 参数 `value`：命中时写入关联值，未命中保持不变。
- 返回：命中返回 true。
#### `HashIndex::Erase`（方法）

```cpp
bool Erase(UInt64 key) noexcept
```

按键删除条目（写入墓碑）。

- 参数 `key`：键。
- 返回：键存在并删除返回 true；不存在返回 false。
#### `HashIndex::Slots`（方法）

```cpp
const List<Slot>& Slots() const noexcept
```

只读访问槽数组（用于遍历或诊断）。

- 返回：槽列表常量引用。
#### `SortOps`（类型）

```cpp
class SortOps final {
```

连续数组的原地内省排序。

#### `SortOps::SortOps`（方法）

```cpp
SortOps()
```

静态类，禁止实例化。

#### `SortOps::Sort`（方法）

```cpp
static void Sort(T* data, SizeType count, TComparison comparison)
```

以严格弱序比较器排序原始数组区间。

- 参数 `data`：数组首指针（可为空，此时 count 必须为 0）。
- 参数 `count`：元素个数。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型，须可移动赋值。
- 类型参数 `TComparison`：返回 a < b 的比较器类型。
#### `SortOps::Sort`（方法）

```cpp
static void Sort(T* data, SizeType count)
```

以默认升序排序原始数组区间。

- 参数 `data`：数组首指针。
- 参数 `count`：元素个数。
- 类型参数 `T`：元素类型，须支持 operator< 与移动赋值。
#### `SortOps::SortList`（方法）

```cpp
static void SortList(List<T>& list, TComparison comparison)
```

以严格弱序比较器原地排序 List。

- 参数 `list`：待排序列表。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：比较器类型。
#### `SortOps::SortList`（方法）

```cpp
static void SortList(List<T>& list)
```

按默认升序原地排序 List。

- 参数 `list`：待排序列表。
- 类型参数 `T`：元素类型，须支持 operator<。
#### `SortOps::IsSorted`（方法）

```cpp
static bool IsSorted(const T* data, SizeType count, TComparison comparison)
```

检查区间是否已按比较器非递减排列。

- 参数 `data`：数组首指针。
- 参数 `count`：元素个数。
- 参数 `comparison`：严格弱序比较器。
- 类型参数 `T`：元素类型。
- 类型参数 `TComparison`：比较器类型。
- 返回：已排序返回 true；空区间返回 true。
#### `IntervalMerge`（类型）

```cpp
class IntervalMerge final {
```

半开区间归并工具。

#### `IntervalMerge::Interval`（类型）

```cpp
struct Interval {
```

半开区间 [Begin, End)，Begin >= End 视为空区间并忽略。

#### `IntervalMerge::Interval::Begin`（字段）

```cpp
Int64 Begin
```

区间起点（含）。

#### `IntervalMerge::Interval::End`（字段）

```cpp
Int64 End
```

区间终点（不含）。

#### `IntervalMerge::IntervalMerge`（方法）

```cpp
IntervalMerge()
```

静态类，禁止实例化。

#### `IntervalMerge::TryMergeSorted`（方法）

```cpp
static bool TryMergeSorted(const Interval* input, SizeType count, Interval* output, SizeType capacity, SizeType& outputCount, bool mergeTouching = true)
```

合并已按 Begin 升序排列的区间列表。

- 参数 `input`：已排序区间数组。
- 参数 `count`：区间个数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：输出缓冲容量（至少为有效区间数）。
- 参数 `outputCount`：成功时写入合并后的区间数；失败保持不变。
- 参数 `mergeTouching`：true 时 next.Begin == current.End 也合并。
- 返回：容量足够并成功返回 true；容量不足或参数非法返回 false。
#### `IntervalMerge::SortAndMerge`（方法）

```cpp
static bool SortAndMerge(const Interval* intervals, SizeType count, Interval* output, SizeType capacity, SizeType& outputCount, bool mergeTouching = true)
```

把任意顺序的区间排序后合并到输出缓冲。

- 参数 `intervals`：输入区间数组（不会被修改）。
- 参数 `count`：区间个数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：输出缓冲容量（至少为有效区间数）。
- 参数 `outputCount`：成功时写入合并后的区间数；失败保持不变。
- 参数 `mergeTouching`：true 时首尾相接也合并。
- 返回：成功返回 true；容量不足或参数非法返回 false。
#### `IntervalMerge::CoveredLength`（方法）

```cpp
static UInt64 CoveredLength(const Interval* intervals, SizeType count, bool mergeTouching = true)
```

计算合并后的总覆盖长度（半开区间并集大小）。

- 参数 `intervals`：已排序区间数组。
- 参数 `count`：区间个数。
- 参数 `mergeTouching`：首尾相接是否合并（不影响总长度）。
- 返回：所有非空区间并集的总长度（UInt64 累加）。
#### `LruIndex`（类型）

```cpp
class LruIndex final {
```

绑定外部数组的定长 UInt32 键 LRU 索引。

#### `LruIndex::NoKey`（方法）

```cpp
static constexpr UInt32 NoKey() noexcept
```

无效键/无淘汰哨兵值。

- 返回：0xFFFFFFFF。
#### `LruIndex::LruIndex`（方法）

```cpp
LruIndex() noexcept
```

构造未绑定的空索引。

#### `LruIndex::Bind`（方法）

```cpp
bool Bind(UInt32* keys, Int32* prev, Int32* next, SizeType capacity) noexcept
```

绑定键与链表数组并清空。

- 参数 `keys`：UInt32 键数组。
- 参数 `prev`：前驱下标数组。
- 参数 `next`：后继下标数组。
- 参数 `capacity`：最大缓存槽数。
- 返回：参数合法返回 true。
#### `LruIndex::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引并标记所有槽位空闲。

#### `LruIndex::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前缓存条目数。

- 返回：活动条目数。
#### `LruIndex::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

缓存容量。

- 返回：绑定容量；未绑定为 0。
#### `LruIndex::Contains`（方法）

```cpp
bool Contains(UInt32 key) const noexcept
```

查询键是否存在且不改变顺序。

- 参数 `key`：目标键。
- 返回：存在返回 true。
#### `LruIndex::Touch`（方法）

```cpp
bool Touch(UInt32 key) noexcept
```

命中键时将其提升到 MRU。

- 参数 `key`：目标键。
- 返回：存在并提升返回 true；未命中返回 false。
#### `LruIndex::InsertOrTouch`（方法）

```cpp
Int32 InsertOrTouch(UInt32 key, UInt32& evicted) noexcept
```

插入或提升键，必要时淘汰 LRU 条目。

- 参数 `key`：目标键。
- 参数 `evicted`：成功时写入被淘汰键；无淘汰为 NoKey()。
- 返回：写入或提升的槽位下标；未绑定返回 -1。
#### `LruIndex::LeastRecentKey`（方法）

```cpp
bool LeastRecentKey(UInt32& key) const noexcept
```

读取最久未使用键。

- 参数 `key`：成功时写入键。
- 返回：非空返回 true。
#### `LruIndex::MostRecentKey`（方法）

```cpp
bool MostRecentKey(UInt32& key) const noexcept
```

读取最近使用键。

- 参数 `key`：成功时写入键。
- 返回：非空返回 true。
#### `LruIndex::Remove`（方法）

```cpp
bool Remove(UInt32 key) noexcept
```

按键删除条目。

- 参数 `key`：目标键。
- 返回：找到并删除返回 true。
#### `MedianTracker`（类型）

```cpp
class MedianTracker final {
```

固定容量升序样本集合与统计查询。

#### `MedianTracker::MedianTracker`（方法）

```cpp
MedianTracker() noexcept
```

构造未绑定存储的空跟踪器。

#### `MedianTracker::Bind`（方法）

```cpp
bool Bind(Int32* storage, SizeType capacity) noexcept
```

绑定调用方存储并清空样本计数。

- 参数 `storage`：可写 Int32 数组。
- 参数 `capacity`：数组容量。
- 返回：绑定成功返回 true；空指针或零容量返回 false。
#### `MedianTracker::Clear`（方法）

```cpp
void Clear() noexcept
```

清空样本计数（不修改底层数组内容）。

#### `MedianTracker::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前样本个数。

- 返回：已插入样本数。
#### `MedianTracker::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

样本容量。

- 返回：绑定容量；未绑定为 0。
#### `MedianTracker::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

是否已满。

- 返回：样本数等于容量返回 true。
#### `MedianTracker::Add`（方法）

```cpp
bool Add(Int32 value) noexcept
```

保持升序插入一个样本。

- 参数 `value`：待插入值。
- 返回：未绑定或已满返回 false；插入成功返回 true。
#### `MedianTracker::ValueAt`（方法）

```cpp
bool ValueAt(SizeType index, Int32& result) const noexcept
```

读取升序样本中指定下标的元素。

- 参数 `index`：0 基下标。
- 参数 `result`：成功时写入元素值。
- 返回：下标有效返回 true；否则返回 false。
#### `MedianTracker::Median`（方法）

```cpp
bool Median(double& result) const noexcept
```

计算中位数（偶数个样本时取中间两值平均）。

- 参数 `result`：非空时写入中位数。
- 返回：存在样本返回 true；为空返回 false。
#### `MedianTracker::Percentile`（方法）

```cpp
bool Percentile(UInt32 percent, Int32& result) const noexcept
```

按最近排名取百分位（下标 floor(percent × (n-1) / 100)）。

- 参数 `percent`：百分位，范围 0..100，越界时钳制。
- 参数 `result`：非空时写入对应样本。
- 返回：存在样本返回 true；为空返回 false。
#### `MedianTracker::Min`（方法）

```cpp
bool Min(Int32& result) const noexcept
```

读取最小值。

- 参数 `result`：非空时写入最小值。
- 返回：存在样本返回 true；为空返回 false。
#### `MedianTracker::Max`（方法）

```cpp
bool Max(Int32& result) const noexcept
```

读取最大值。

- 参数 `result`：非空时写入最大值。
- 返回：存在样本返回 true；为空返回 false。
#### `MedianTracker::Contains`（方法）

```cpp
bool Contains(Int32 value) const noexcept
```

判断样本集合是否包含指定值（二分查找）。

- 参数 `value`：查找值。
- 返回：存在返回 true。
#### `OrderStatistic`（类型）

```cpp
class OrderStatistic final {
```

绑定外部数组的 Fenwick 树与顺序统计查询。

#### `OrderStatistic::OrderStatistic`（方法）

```cpp
OrderStatistic() noexcept
```

构造未绑定数组的空树。

#### `OrderStatistic::Bind`（方法）

```cpp
bool Bind(UInt32* tree, SizeType size) noexcept
```

绑定调用方提供的 Fenwick 树数组并清零。

- 参数 `tree`：长度至少为 size+1 的可写数组。
- 参数 `size`：逻辑元素个数。
- 返回：绑定成功返回 true；空指针或 size 为 0 返回 false。
#### `OrderStatistic::Reset`（方法）

```cpp
void Reset() noexcept
```

把整棵树清零并重置为无权重状态。

#### `OrderStatistic::Size`（方法）

```cpp
SizeType Size() const noexcept
```

返回逻辑元素个数。

- 返回：元素个数；未绑定为 0。
#### `OrderStatistic::Add`（方法）

```cpp
bool Add(SizeType index, UInt32 delta) noexcept
```

给指定下标的权重累加非负增量。

- 参数 `index`：0 基下标。
- 参数 `delta`：增量。
- 返回：下标合法返回 true；未绑定或越界返回 false。
#### `OrderStatistic::PrefixSum`（方法）

```cpp
UInt32 PrefixSum(SizeType count) const noexcept
```

查询前 count 个元素的权重和。

- 参数 `count`：元素个数，大于 size 时按 size 处理。
- 返回：[0, min(count, Size())) 的权重和。
#### `OrderStatistic::RangeSum`（方法）

```cpp
UInt32 RangeSum(SizeType begin, SizeType end) const noexcept
```

查询半开区间 [begin, end) 的权重和。

- 参数 `begin`：起始下标，超过 size 时钳制。
- 参数 `end`：结束下标，超过 size 时钳制。
- 返回：区间权重和；end 不大于 begin 时返回 0。
#### `OrderStatistic::Total`（方法）

```cpp
UInt32 Total() const noexcept
```

返回全部元素的权重和。

- 返回：总权重。
#### `OrderStatistic::FindByOrder`（方法）

```cpp
SizeType FindByOrder(UInt32 order) const noexcept
```

按权重序号查找所在下标。

- 参数 `order`：0 基权重序号，范围为 [0, Total())。
- 返回：最小满足前缀和大于 order 的下标；越界或无权重返回 Size()。
#### `RingBuffer`（类型）

```cpp
class RingBuffer final {
```

基于调用方提供的 2 的幂容量字节缓冲的环形队列。

#### `RingBuffer::RingBuffer`（方法）

```cpp
RingBuffer() noexcept
```

构造空环形缓冲（未绑定存储）。

#### `RingBuffer::Bind`（方法）

```cpp
bool Bind(UInt8* storage, SizeType capacity) noexcept
```

绑定外部存储并复位读写指针。

- 参数 `storage`：外部字节数组，长度必须为 2 的幂且非 0。
- 参数 `capacity`：字节容量。
- 返回：容量合法并绑定成功返回 true；否则保持原有状态返回 false。
#### `RingBuffer::Clear`（方法）

```cpp
void Clear() noexcept
```

清空队列但保留外部存储绑定。

#### `RingBuffer::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前已存字节数。

- 返回：队列长度。
#### `RingBuffer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

绑定容量。

- 返回：容量字节数；未绑定时为 0。
#### `RingBuffer::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

队列是否为空。

- 返回：无字节返回 true。
#### `RingBuffer::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

队列是否已满。

- 返回：已存字节等于容量返回 true。
#### `RingBuffer::PushBack`（方法）

```cpp
bool PushBack(UInt8 value) noexcept
```

从队尾写入单个字节。

- 参数 `value`：待写入字节。
- 返回：成功返回 true；未绑定或已满返回 false。
#### `RingBuffer::PushBack`（方法）

```cpp
SizeType PushBack(StringView bytes) noexcept
```

从队尾批量写入字节，写满即止。

- 参数 `bytes`：待写入字节视图。
- 返回：实际写入的字节数（0 到 min(bytes.Length(), 剩余容量)）。
#### `RingBuffer::PopFront`（方法）

```cpp
bool PopFront(UInt8& value) noexcept
```

弹出队首单个字节。

- 参数 `value`：成功时写入字节；失败保持不变。
- 返回：成功返回 true；空队列或未绑定返回 false。
#### `RingBuffer::FrontContiguous`（方法）

```cpp
StringView FrontContiguous() const noexcept
```

获取队首连续可读片段（不跨回绕点）。

- 返回：连续可读字节视图；空队列或未绑定返回空视图。
#### `RingBuffer::Consume`（方法）

```cpp
SizeType Consume(SizeType count) noexcept
```

从队首消费指定字节数。

- 参数 `count`：消费字节数；超过当前长度时全部消费。
- 返回：实际消费的字节数。
#### `SortedArrayOps`（类型）

```cpp
class SortedArrayOps final {
```

升序数组的二分查找与原地维护工具。

#### `SortedArrayOps::SortedArrayOps`（方法）

```cpp
SortedArrayOps()
```

静态类，禁止实例化。

#### `SortedArrayOps::LowerBound`（方法）

```cpp
static SizeType LowerBound(const T* data, SizeType count, const T& value) noexcept
```

返回第一个不小于 value 的下标。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：查找值。
- 类型参数 `T`：可比较元素类型。
- 返回：插入位置；全部小于 value 时返回 count。
#### `SortedArrayOps::UpperBound`（方法）

```cpp
static SizeType UpperBound(const T* data, SizeType count, const T& value) noexcept
```

返回第一个大于 value 的下标。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：查找值。
- 类型参数 `T`：可比较元素类型。
- 返回：上界位置；全部不大于 value 时返回 count。
#### `SortedArrayOps::Contains`（方法）

```cpp
static bool Contains(const T* data, SizeType count, const T& value) noexcept
```

判断升序数组是否包含 value。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 参数 `value`：查找值。
- 类型参数 `T`：可比较元素类型。
- 返回：存在相等元素返回 true。
#### `SortedArrayOps::Insert`（方法）

```cpp
static bool Insert(T* data, SizeType& count, SizeType capacity, const T& value)
```

把 value 插入升序数组并保持有序（允许重复值）。

- 参数 `data`：固定容量数组。
- 参数 `count`：当前元素个数，成功时加 1。
- 参数 `capacity`：数组容量。
- 参数 `value`：待插入值。
- 类型参数 `T`：可拷贝赋值元素类型。
- 返回：空间足够并插入成功返回 true；满或空指针返回 false。
#### `SortedArrayOps::Erase`（方法）

```cpp
static bool Erase(T* data, SizeType& count, const T& value)
```

删除升序数组中第一个等于 value 的元素。

- 参数 `data`：升序数组。
- 参数 `count`：当前元素个数，成功时减 1。
- 参数 `value`：待删除值。
- 类型参数 `T`：可比较且可赋值元素类型。
- 返回：找到并删除返回 true；未找到或空指针返回 false。
#### `SortedArrayOps::Unique`（方法）

```cpp
static SizeType Unique(T* data, SizeType count)
```

原地去除升序数组中的相邻重复元素。

- 参数 `data`：升序数组。
- 参数 `count`：元素个数。
- 类型参数 `T`：可比较且可赋值元素类型。
- 返回：去重后的元素个数；空指针返回 0。
#### `StaticBitVector`（类型）

```cpp
class StaticBitVector final {
```

基于外部 UInt64 字数组的位向量统计与定位工具。

#### `StaticBitVector::StaticBitVector`（方法）

```cpp
StaticBitVector()
```

静态类，禁止实例化。

#### `StaticBitVector::ClearAll`（方法）

```cpp
static void ClearAll(UInt64* words, SizeType wordCount) noexcept
```

清零整个字数组。

- 参数 `words`：字数组。
- 参数 `wordCount`：字个数。
#### `StaticBitVector::SetBit`（方法）

```cpp
static bool SetBit(UInt64* words, SizeType bitCount, SizeType bitIndex) noexcept
```

置位指定下标（越界忽略）。

- 参数 `words`：字数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `bitIndex`：位下标。
- 返回：下标在范围内并成功置位返回 true。
#### `StaticBitVector::ClearBit`（方法）

```cpp
static bool ClearBit(UInt64* words, SizeType bitCount, SizeType bitIndex) noexcept
```

清除指定下标（越界忽略）。

- 参数 `words`：字数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `bitIndex`：位下标。
- 返回：下标在范围内返回 true。
#### `StaticBitVector::GetBit`（方法）

```cpp
static bool GetBit(const UInt64* words, SizeType bitCount, SizeType bitIndex) noexcept
```

读取指定下标的位值。

- 参数 `words`：字数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `bitIndex`：位下标。
- 返回：位为 1 返回 true；为 0 或越界返回 false。
#### `StaticBitVector::Count`（方法）

```cpp
static SizeType Count(const UInt64* words, SizeType bitCount) noexcept
```

统计逻辑位范围内置位的总数。

- 参数 `words`：字数组。
- 参数 `bitCount`：逻辑位数。
- 返回：置位个数。
#### `StaticBitVector::Rank`（方法）

```cpp
static SizeType Rank(const UInt64* words, SizeType bitCount, SizeType bitIndex) noexcept
```

统计下标小于 bitIndex 的置位数（Rank 查询）。

- 参数 `words`：字数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `bitIndex`：上界下标，超过 bitCount 时按 bitCount 处理。
- 返回：[0, min(bitIndex, bitCount)) 内置位个数。
#### `StaticBitVector::Select`（方法）

```cpp
static SizeType Select(const UInt64* words, SizeType bitCount, SizeType order) noexcept
```

选择第 order 个置位（从 0 开始）的下标。

- 参数 `words`：字数组。
- 参数 `bitCount`：逻辑位数。
- 参数 `order`：置位序号，从 0 开始。
- 返回：对应位下标；不存在返回 bitCount。
#### `BitCountWords`（类型）

```cpp
class BitCountWords final {
```

字级批量位计数与前缀叠加。

- 说明：逐字 popcount 后累加；另提供"按累计和写出"的变体， 让基数树/位图索引一次遍历就能得到每个字的累计置位数。
#### `BitCountWords::BitCountWords`（方法）

```cpp
BitCountWords()
```

静态类，禁止实例化。

#### `BitCountWords::Count`（方法）

```cpp
static UInt64 Count(const UInt64* words, SizeType count) noexcept
```

统计 64 位字数组中 1 的个数。

- 参数 `words`：字数组。
- 参数 `count`：字数。
- 返回：置位总数。
#### `BitCountWords::CountPrefix`（方法）

```cpp
static UInt64 CountPrefix(const UInt64* words, SizeType count, SizeType prefixWords) noexcept
```

统计前 prefixWords 个字的置位数。

- 参数 `words`：字数组。
- 参数 `count`：字数。
- 参数 `prefixWords`：前缀字数。
- 返回：前缀内的置位数。
#### `BitCountWords::PrefixSums`（方法）

```cpp
static UInt64 PrefixSums(const UInt64* words, SizeType count, UInt64* prefixSums) noexcept
```

写出每个字之后的累计置位数。

- 参数 `words`：字数组。
- 参数 `count`：字数。
- 参数 `prefixSums`：输出数组，长度不小于 count。
- 返回：总置位数。
#### `BitCountWords::LocateWord`（方法）

```cpp
static SizeType LocateWord(const UInt64* prefixSums, SizeType count, UInt64 index) noexcept
```

按累计置位数定位第 index 个 1 所在的字。

- 参数 `prefixSums`：累计置位数数组。
- 参数 `count`：字数。
- 参数 `index`：0 基序号。
- 返回：字下标；越界返回 count。
#### `BitSetUnion`（类型）

```cpp
class BitSetUnion final {
```

字级位图集合运算。

- 说明：并/交/差/异或都按 64 位字处理，最后一字之外不做掩码裁剪， 因此调用方应保证末尾多余位已清零；对大规模位图可省去逐位判断。
#### `BitSetUnion::BitSetUnion`（方法）

```cpp
BitSetUnion()
```

静态类，禁止实例化。

#### `BitSetUnion::Or`（方法）

```cpp
static SizeType Or(const UInt64* left, const UInt64* right, SizeType words, UInt64* output) noexcept
```

并集。

- 参数 `left`：左位图。
- 参数 `right`：右位图。
- 参数 `words`：字数。
- 参数 `output`：输出位图。
- 返回：写入的字数。
#### `BitSetUnion::And`（方法）

```cpp
static SizeType And(const UInt64* left, const UInt64* right, SizeType words, UInt64* output) noexcept
```

交集。

- 参数 `left`：左位图。
- 参数 `right`：右位图。
- 参数 `words`：字数。
- 参数 `output`：输出位图。
- 返回：写入的字数。
#### `BitSetUnion::AndNot`（方法）

```cpp
static SizeType AndNot(const UInt64* left, const UInt64* right, SizeType words, UInt64* output) noexcept
```

差集（left & ~right）。

- 参数 `left`：左位图。
- 参数 `right`：右位图。
- 参数 `words`：字数。
- 参数 `output`：输出位图。
- 返回：写入的字数。
#### `BitSetUnion::Xor`（方法）

```cpp
static SizeType Xor(const UInt64* left, const UInt64* right, SizeType words, UInt64* output) noexcept
```

异或。

- 参数 `left`：左位图。
- 参数 `right`：右位图。
- 参数 `words`：字数。
- 参数 `output`：输出位图。
- 返回：写入的字数。
#### `BitSetUnion::OrInPlace`（方法）

```cpp
static SizeType OrInPlace(UInt64* target, const UInt64* source, SizeType words) noexcept
```

把右位图并入左位图。

- 参数 `target`：目标位图（就地修改）。
- 参数 `source`：来源位图。
- 参数 `words`：字数。
- 返回：写入的字数。
#### `BitSetUnion::Intersects`（方法）

```cpp
static bool Intersects(const UInt64* left, const UInt64* right, SizeType words) noexcept
```

判断交集是否为空。

- 参数 `left`：左位图。
- 参数 `right`：右位图。
- 参数 `words`：字数。
- 返回：无交集返回 true。
#### `DedupAdjacent`（类型）

```cpp
class DedupAdjacent final {
```

已排序/连续重复序列的相邻去重（就地）。

- 说明：读写下标分离，单遍完成；与"先去重再排序"相比省一次排序， 适用于已经有序或只关心连续重复的数据（如时间序列快照）。
#### `DedupAdjacent::DedupAdjacent`（方法）

```cpp
DedupAdjacent()
```

静态类，禁止实例化。

#### `DedupAdjacent::Compact`（方法）

```cpp
static SizeType Compact(Int32* data, SizeType count) noexcept
```

就地去除相邻重复，返回新长度。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：去重后的元素个数。
#### `DedupAdjacent::CountUnique`（方法）

```cpp
static SizeType CountUnique(const Int32* data, SizeType count) noexcept
```

统计去重后的长度（不修改数组）。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：去重后的长度。
#### `DedupAdjacent::IsDeduplicated`（方法）

```cpp
static bool IsDeduplicated(const Int32* data, SizeType count) noexcept
```

判断是否已无相邻重复。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：无相邻重复返回 true。
#### `DedupAdjacent::LongestRepeat`（方法）

```cpp
static SizeType LongestRepeat(const Int32* data, SizeType count) noexcept
```

统计最长重复段长度。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：最长重复段长度（全不重复返回 1）。
#### `HeapPushPop`（类型）

```cpp
class HeapPushPop final {
```

大顶堆的"替换根"与"压入即弹出"。

- 说明：先弹出再压入会做两次调整；这里把新值放在根上直接下沉一次， 对 Top-K 场景（固定容量堆）可省掉一半的调整开销。
#### `HeapPushPop::HeapPushPop`（方法）

```cpp
HeapPushPop()
```

静态类，禁止实例化。

#### `HeapPushPop::ReplaceRoot`（方法）

```cpp
static Int32 ReplaceRoot(Int32* heap, SizeType count, Int32 value) noexcept
```

替换堆顶（要求已是合法大顶堆）。

- 参数 `heap`：堆数组。
- 参数 `count`：元素个数。
- 参数 `value`：新值。
- 返回：被替换掉的旧堆顶；空堆返回传入值。
#### `HeapPushPop::PushPop`（方法）

```cpp
static bool PushPop(Int32* heap, SizeType count, Int32 value, Int32& popped) noexcept
```

压入新值并弹出最大者（容量固定）。

- 参数 `heap`：堆数组。
- 参数 `count`：元素个数（容量）。
- 参数 `value`：要压入的值。
- 参数 `popped`：输出被弹出的最大值。
- 返回：成功返回 true；堆未满时不会弹出。
#### `HeapPushPop::IsHeap`（方法）

```cpp
static bool IsHeap(const Int32* heap, SizeType count) noexcept
```

校验大顶堆性质。

- 参数 `heap`：堆数组。
- 参数 `count`：元素个数。
- 返回：合法返回 true。
#### `NextSetBit`（类型）

```cpp
class NextSetBit final {
```

位图中下一个置位/清零下标的定位。

- 说明：先整字判断再定位字内位，稀疏位图的遍历代价与置位数成正比， 而不是与位宽成正比。
#### `NextSetBit::NextSetBit`（方法）

```cpp
NextSetBit()
```

静态类，禁止实例化。

#### `NextSetBit::NextSet`（方法）

```cpp
static SizeType NextSet(const UInt64* words, SizeType wordCount, SizeType start) noexcept
```

查找从 start 起（含）的下一个置位下标。

- 参数 `words`：64 位字数组（小端位序）。
- 参数 `wordCount`：字数。
- 参数 `start`：起始位下标。
- 返回：置位下标；没有则返回 wordCount*64。
#### `NextSetBit::CountRange`（方法）

```cpp
static SizeType CountRange(const UInt64* words, SizeType wordCount, SizeType begin, SizeType end) noexcept
```

统计区间 [begin, end) 内的置位数。

- 参数 `words`：字数组。
- 参数 `wordCount`：字数。
- 参数 `begin`：起始位下标。
- 参数 `end`：结束位下标（不含）。
- 返回：区间内置位数。
#### `RangeAccumulate`（类型）

```cpp
class RangeAccumulate final {
```

差分数组：多区间累加后一次性还原。

- 说明：每个区间只改两个位置（起点加、终点减），最后做一次前缀和； k 个区间 + n 个元素的代价是 O(n+k)，远优于逐区间遍历的 O(nk)。
#### `RangeAccumulate::RangeAccumulate`（方法）

```cpp
RangeAccumulate()
```

静态类，禁止实例化。

#### `RangeAccumulate::Clear`（方法）

```cpp
static void Clear(Int64* diff, SizeType count) noexcept
```

清空差分数组。

- 参数 `diff`：差分数组。
- 参数 `count`：元素个数。
#### `RangeAccumulate::AddRange`（方法）

```cpp
static SizeType AddRange(Int64* diff, SizeType count, SizeType begin, SizeType end, Int64 delta) noexcept
```

在 [begin, end) 上加 delta。

- 参数 `diff`：差分数组。
- 参数 `count`：元素个数。
- 参数 `begin`：起点（含）。
- 参数 `end`：终点（不含）。
- 参数 `delta`：增量。
- 返回：修改的位置数。
#### `RangeAccumulate::PrefixSum`（方法）

```cpp
static SizeType PrefixSum(const Int64* diff, SizeType count, Int64* values) noexcept
```

由差分数组还原值数组。

- 参数 `diff`：差分数组。
- 参数 `count`：元素个数。
- 参数 `values`：输出值数组。
- 返回：写入的元素个数。
#### `RangeAccumulate::MaxValue`（方法）

```cpp
static Int64 MaxValue(const Int64* diff, SizeType count) noexcept
```

取还原后数组的最大值。

- 参数 `diff`：差分数组。
- 参数 `count`：元素个数。
- 返回：最大值；空数组返回 0。
#### `RangeAccumulate::MinValue`（方法）

```cpp
static Int64 MinValue(const Int64* diff, SizeType count) noexcept
```

取还原后数组的最小值。

- 参数 `diff`：差分数组。
- 参数 `count`：元素个数。
- 返回：最小值；空数组返回 0。
#### `RankIndex`（类型）

```cpp
class RankIndex final {
```

位图的秩（rank）与选择（select）索引。

- 说明：每 64 字（4096 位）记一个累计数，rank 先取块累计再数块内字， 因此单次查询最多 64 次字级操作；select 用块累计做二分再线性定位。
#### `RankIndex::BlockWords`（字段）

```cpp
static constexpr SizeType BlockWords = 64
```

每块的字节数（64 字 = 512 字节 = 4096 位）。

#### `RankIndex::RankIndex`（方法）

```cpp
RankIndex()
```

静态类，禁止实例化。

#### `RankIndex::Build`（方法）

```cpp
static SizeType Build(const UInt64* words, SizeType wordCount, SizeType* blocks, SizeType blockCapacity) noexcept
```

构建块累计数组。

- 参数 `words`：位图字数组。
- 参数 `wordCount`：字数。
- 参数 `blocks`：输出块累计（每块之前的置位总数）。
- 参数 `blockCapacity`：块数组容量。
- 返回：块数。
#### `RankIndex::Rank`（方法）

```cpp
static SizeType Rank(const UInt64* words, SizeType wordCount, const SizeType* blocks, SizeType blockCount, SizeType index) noexcept
```

查询 [0, index) 内 1 的个数。

- 参数 `words`：位图。
- 参数 `wordCount`：字数。
- 参数 `blocks`：块累计。
- 参数 `blockCount`：块数。
- 参数 `index`：位下标。
- 返回：秩；越界按边界截断。
#### `RankIndex::Select`（方法）

```cpp
static SizeType Select(const UInt64* words, SizeType wordCount, const SizeType* blocks, SizeType blockCount, SizeType k) noexcept
```

定位第 k 个 1 的下标。

- 参数 `words`：位图。
- 参数 `wordCount`：字数。
- 参数 `blocks`：块累计。
- 参数 `blockCount`：块数。
- 参数 `k`：0 基序号。
- 返回：位下标；不存在返回 wordCount*64。
#### `SiftHole`（类型）

```cpp
class SiftHole final {
```

二叉堆的挖洞式调整（减少数据交换）。

- 说明：常规实现每层做一次 swap（三次移动）；挖洞法把待调整元素暂存， 每层只把子节点上移一次，最后一次性落位，移动次数降为约 1/3。
#### `SiftHole::SiftHole`（方法）

```cpp
SiftHole()
```

静态类，禁止实例化。

#### `SiftHole::SiftDown`（方法）

```cpp
static SizeType SiftDown(Int32* data, SizeType count, SizeType index) noexcept
```

大顶堆下沉。

- 参数 `data`：堆数组。
- 参数 `count`：元素个数。
- 参数 `index`：待下沉下标。
- 返回：最终落位下标。
#### `SiftHole::SiftUp`（方法）

```cpp
static SizeType SiftUp(Int32* data, SizeType count, SizeType index) noexcept
```

大顶堆上浮。

- 参数 `data`：堆数组。
- 参数 `count`：元素个数。
- 参数 `index`：待上浮下标。
- 返回：最终落位下标。
#### `SiftHole::MakeHeap`（方法）

```cpp
static SizeType MakeHeap(Int32* data, SizeType count) noexcept
```

自底向上建堆。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：下沉次数。
#### `SiftHole::IsHeap`（方法）

```cpp
static bool IsHeap(const Int32* data, SizeType count) noexcept
```

校验数组是否满足大顶堆性质。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：满足返回 true。
## ASL/Collections/CompactBitStructures.h

#### `RankSelectBitvector`（类型）

```cpp
class RankSelectBitvector final {
```

支持 rank/select 的位向量。

#### `RankSelectBitvector::RankSelectBitvector`（方法）

```cpp
RankSelectBitvector(const UInt32* words, SizeType wordCount)
```

从字数组构造。

- 参数 `words`：32 位字。
- 参数 `wordCount`：字数。
#### `RankSelectBitvector::Rank1`（方法）

```cpp
SizeType Rank1(SizeType position) const
```

前置 1 的个数。

- 参数 `position`：位置（0..bitCount）。
- 返回：rank1(position)；越界返回 0。
#### `RankSelectBitvector::Select1`（方法）

```cpp
SizeType Select1(SizeType k) const
```

第 k 个 1 的下标（0 起）。

- 参数 `k`：次序。
- 返回：下标；不存在返回 npos。
#### `RankSelectBitvector::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

有效位数。

#### `RankSelectBitvector::Ones`（方法）

```cpp
SizeType Ones() const noexcept
```

置位数。

#### `BitSet2D`（类型）

```cpp
class BitSet2D final {
```

二维位图（行主序，行列计数缓存）。

#### `BitSet2D::BitSet2D`（方法）

```cpp
BitSet2D(SizeType rows, SizeType cols) : rows_(rows < 1 ? 1 : rows) , cols_(cols < 1 ? 1 : cols) , wordsPerRow_((cols_ + 63) / 64) , words_(rows_ * wordsPerRow_, 0) , rowCounts_(rows_, 0) , colCounts_(cols_, 0)
```

构造二维位图。

- 参数 `rows`：行数。
- 参数 `cols`：列数。
#### `BitSet2D::Set`（方法）

```cpp
bool Set(SizeType row, SizeType col)
```

设置一位（幂等）。

- 参数 `row`：行。
- 参数 `col`：列。
- 返回：合法返回 true。
#### `BitSet2D::Get`（方法）

```cpp
bool Get(SizeType row, SizeType col) const
```

读取一位。

- 参数 `row`：行。
- 参数 `col`：列。
- 返回：置位返回 true；越界返回 false。
#### `BitSet2D::Reset`（方法）

```cpp
bool Reset(SizeType row, SizeType col)
```

清除一位。

- 参数 `row`：行。
- 参数 `col`：列。
- 返回：合法返回 true。
#### `BitSet2D::Count`（方法）

```cpp
SizeType Count() const noexcept
```

总置位数。

#### `BitSet2D::RowCount`（方法）

```cpp
UInt32 RowCount(SizeType row) const
```

某行置位数。

#### `BitSet2D::ColumnCount`（方法）

```cpp
UInt32 ColumnCount(SizeType col) const
```

某列置位数。

#### `BitSet2D::Rows`（方法）

```cpp
SizeType Rows() const noexcept
```

行数。

#### `BitSet2D::Columns`（方法）

```cpp
SizeType Columns() const noexcept
```

列数。

#### `BitSet2D::Clear`（方法）

```cpp
void Clear()
```

清空所有位与计数。

#### `RoaringBitmap`（类型）

```cpp
class RoaringBitmap {
```

类型 `RoaringBitmap`：职责与用法见下列公开成员。

#### `RoaringBitmap::Add`（方法）

```cpp
bool Add(UInt32 value)
```

函数 `Add`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `RoaringBitmap::Remove`（方法）

```cpp
bool Remove(UInt32 value)
```

函数 `Remove`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `RoaringBitmap::Contains`（方法）

```cpp
bool Contains(UInt32 value) const
```

函数 `Contains`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `RoaringBitmap::Cardinality`（方法）

```cpp
SizeType Cardinality() const noexcept
```

函数 `Cardinality`：按参数完成对应操作。

- 返回：操作结果。
#### `RoaringBitmap::Rank`（方法）

```cpp
SizeType Rank(UInt32 value) const noexcept
```

函数 `Rank`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `RoaringBitmap::Select`（方法）

```cpp
bool Select(SizeType index, UInt32& value) const noexcept
```

函数 `Select`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `RoaringBitmap::And`（方法）

```cpp
RoaringBitmap And(const RoaringBitmap& other) const
```

函数 `And`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `RoaringBitmap::Or`（方法）

```cpp
RoaringBitmap Or(const RoaringBitmap& other) const
```

函数 `Or`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `RoaringBitmap::Xor`（方法）

```cpp
RoaringBitmap Xor(const RoaringBitmap& other) const
```

函数 `Xor`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `RoaringBitmap::Serialize`（方法）

```cpp
std::vector<UInt8> Serialize() const
```

函数 `Serialize`：按参数完成对应操作。

- 返回：操作结果。
#### `RoaringBitmap::TryDeserialize`（方法）

```cpp
static bool TryDeserialize(const UInt8* data, SizeType length, RoaringBitmap& result)
```

函数 `TryDeserialize`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `RoaringBitmap::TryDeserialize`（方法）

```cpp
static bool TryDeserialize(const std::vector<UInt8>& data, RoaringBitmap& result)
```

函数 `TryDeserialize`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `BitpackedVector`（类型）

```cpp
class BitpackedVector final {
```

定宽位压缩向量：把 UInt32 元素按 1..32 位紧凑打包到 UInt64 字中。

#### `BitpackedVector::BitpackedVector`（方法）

```cpp
explicit BitpackedVector(UInt32 bitsPerValue, SizeType count = 0) : bitsPerValue(ClampBits(bitsPerValue)) , elementCount(count) , words(WordsFor(count, ClampBits(bitsPerValue)))
```

构造位压缩向量，全部元素初始化为 0。

- 参数 `bitsPerValue`：每个元素占用的位数；小于 1 钳制为 1，大于 32 钳制为 32。
- 参数 `count`：初始元素个数，默认 0。
#### `BitpackedVector::BitsPerValue`（方法）

```cpp
UInt32 BitsPerValue() const noexcept
```

返回钳制后的每元素位宽。

- 返回：位宽，取值 1..32。
#### `BitpackedVector::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回当前元素个数。

- 返回：元素个数。
#### `BitpackedVector::Get`（方法）

```cpp
UInt32 Get(SizeType index) const
```

读取指定下标的元素，越界返回 0。

- 参数 `index`：元素下标。
- 返回：元素值（高位已按位宽截断）。
#### `BitpackedVector::Set`（方法）

```cpp
void Set(SizeType index, UInt32 value)
```

写入指定下标的元素，越界时静默忽略。

- 参数 `index`：元素下标。
- 参数 `value`：新值，只有低 BitsPerValue() 位被保存。
#### `BitpackedVector::Resize`（方法）

```cpp
void Resize(SizeType count)
```

改变元素个数：保留旧值，新增元素置 0，缩容后再次扩容也不会读到旧值。

- 参数 `count`：新的元素个数。
## ASL/Collections/ConsecutiveGroups.h

#### `ConsecutiveGroups`（类型）

```cpp
class ConsecutiveGroups final {
```

连续递增分组计数工具。

#### `ConsecutiveGroups::ConsecutiveGroups`（方法）

```cpp
ConsecutiveGroups()
```

静态类，禁止实例化。

#### `ConsecutiveGroups::Count`（方法）

```cpp
static SizeType Count(const Int32* data, SizeType count)
```

统计数组中差值为 1 的极大连续段数量。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 返回：连续段数量；空数组返回 0。
## ASL/Collections/ContainerBackends.h

#### `BackendQueue`（类型）

```cpp
class BackendQueue {
```

把任意顺序容器包装成 FIFO 队列。

- 类型参数 `T`：元素类型。
- 类型参数 `TContainer`：后端容器类型。
#### `BackendQueue::BackendQueue`（方法）

```cpp
BackendQueue()
```

构造空队列。

#### `BackendQueue::BackendQueue`（方法）

```cpp
explicit BackendQueue(TContainer storage) : storage_(std::move(storage))
```

用已有后端容器构造。

- 参数 `storage`：后端容器。
#### `BackendQueue::Enqueue`（方法）

```cpp
void Enqueue(const T& value)
```

尾部入队。

- 参数 `value`：待入队值。
#### `BackendQueue::Enqueue`（方法）

```cpp
void Enqueue(T&& value)
```

尾部入队（右值）。

- 参数 `value`：待入队值。
#### `BackendQueue::TryDequeue`（方法）

```cpp
bool TryDequeue(T& value)
```

尝试出队。

- 参数 `value`：输出参数。
- 返回：队列非空并成功取出时返回 true。
#### `BackendQueue::Dequeue`（方法）

```cpp
T Dequeue()
```

出队；队列为空时抛异常。

- 返回：队首元素。
#### `BackendQueue::Peek`（方法）

```cpp
T& Peek()
```

查看队首元素。

- 返回：队首元素引用。
#### `BackendQueue::Peek`（方法）

```cpp
const T& Peek() const
```

查看队首元素（常量）。

- 返回：队首元素常量引用。
#### `BackendQueue::TryPeek`（方法）

```cpp
bool TryPeek(T& value) const
```

尝试查看队首元素。

- 参数 `value`：输出参数。
- 返回：队列非空时返回 true。
#### `BackendQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：元素个数。
#### `BackendQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时返回 true。
#### `BackendQueue::Clear`（方法）

```cpp
void Clear()
```

清空队列。

#### `BackendQueue::operator`（方法）

```cpp
T& operator[](SizeType index)
```

按下标访问（用于遍历，等同后端容器下标）。

- 参数 `index`：逻辑下标。
- 返回：元素引用。
#### `BackendQueue::operator`（方法）

```cpp
const T& operator[](SizeType index) const
```

按下标访问（常量）。

- 参数 `index`：逻辑下标。
- 返回：元素常量引用。
#### `BackendQueue::Storage`（方法）

```cpp
TContainer& Storage() noexcept
```

访问底层容器。

- 返回：后端容器引用。
#### `BackendQueue::Storage`（方法）

```cpp
const TContainer& Storage() const noexcept
```

访问底层容器（常量）。

- 返回：后端容器常量引用。
#### `BackendQueue::Swap`（方法）

```cpp
void Swap(BackendQueue& other) noexcept
```

与另一个队列交换内容。

- 参数 `other`：另一个队列。
#### `BackendDeque`（类型）

```cpp
class BackendDeque {
```

把任意顺序容器包装成双端队列语义。

- 类型参数 `T`：元素类型。
- 类型参数 `TContainer`：后端容器类型。
#### `BackendDeque::BackendDeque`（方法）

```cpp
BackendDeque()
```

构造空双端队列。

#### `BackendDeque::BackendDeque`（方法）

```cpp
explicit BackendDeque(TContainer storage) : storage_(std::move(storage))
```

用已有后端容器构造。

- 参数 `storage`：后端容器。
#### `BackendDeque::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：元素个数。
#### `BackendDeque::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时返回 true。
#### `BackendDeque::operator`（方法）

```cpp
T& operator[](SizeType index)
```

按下标访问。

- 参数 `index`：逻辑下标。
- 返回：元素引用。
#### `BackendDeque::operator`（方法）

```cpp
const T& operator[](SizeType index) const
```

按下标访问（常量）。

- 参数 `index`：逻辑下标。
- 返回：元素常量引用。
#### `BackendDeque::Front`（方法）

```cpp
T& Front()
```

首元素。

- 返回：首元素引用。
#### `BackendDeque::Front`（方法）

```cpp
const T& Front() const
```

首元素（常量）。

- 返回：首元素常量引用。
#### `BackendDeque::Back`（方法）

```cpp
T& Back()
```

末元素。

- 返回：末元素引用。
#### `BackendDeque::Back`（方法）

```cpp
const T& Back() const
```

末元素（常量）。

- 返回：末元素常量引用。
#### `BackendDeque::PushFront`（方法）

```cpp
void PushFront(const T& value)
```

头部追加。

- 参数 `value`：待插入值。
#### `BackendDeque::PushFront`（方法）

```cpp
void PushFront(T&& value)
```

头部追加（右值）。

- 参数 `value`：待插入值。
#### `BackendDeque::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

尾部追加。

- 参数 `value`：待追加值。
#### `BackendDeque::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

尾部追加（右值）。

- 参数 `value`：待追加值。
#### `BackendDeque::PopFront`（方法）

```cpp
void PopFront()
```

删除首元素。

#### `BackendDeque::PopBack`（方法）

```cpp
void PopBack()
```

删除末元素。

#### `BackendDeque::Insert`（方法）

```cpp
void Insert(SizeType index, const T& value)
```

在下标处插入。

- 参数 `index`：插入位置。
- 参数 `value`：待插入值。
#### `BackendDeque::Insert`（方法）

```cpp
void Insert(SizeType index, T&& value)
```

在下标处插入（右值）。

- 参数 `index`：插入位置。
- 参数 `value`：待插入值。
#### `BackendDeque::Erase`（方法）

```cpp
void Erase(SizeType index)
```

删除下标处元素。

- 参数 `index`：元素下标。
#### `BackendDeque::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

删除下标处元素（.NET 风格别名）。

- 参数 `index`：元素下标。
#### `BackendDeque::Clear`（方法）

```cpp
void Clear()
```

清空。

#### `BackendDeque::Storage`（方法）

```cpp
TContainer& Storage() noexcept
```

访问底层容器。

- 返回：后端容器引用。
#### `BackendDeque::Storage`（方法）

```cpp
const TContainer& Storage() const noexcept
```

访问底层容器（常量）。

- 返回：后端容器常量引用。
#### `BackendDeque::Swap`（方法）

```cpp
void Swap(BackendDeque& other) noexcept
```

与另一个双端队列交换内容。

- 参数 `other`：另一个双端队列。
#### `QueueWith`（别名）

```cpp
using QueueWith = BackendQueue<T, TContainer>
```

把 TContainer 作为 Queue 的后端。

#### `DequeWith`（别名）

```cpp
using DequeWith = BackendDeque<T, TContainer>
```

把 TContainer 作为 Deque 的后端。

#### `ChunkedQueue`（别名）

```cpp
using ChunkedQueue = BackendQueue<T, ChunkedArray<T, Allocator>>
```

以 ChunkedArray 为后端的 FIFO 队列（元素地址稳定）。

#### `CircularQueue`（别名）

```cpp
using CircularQueue = BackendQueue<T, CircularArray<T, Allocator>>
```

以 CircularArray 为后端的 FIFO 队列（双端均摊 O(1)）。

#### `ChunkedDeque`（别名）

```cpp
using ChunkedDeque = BackendDeque<T, ChunkedArray<T, Allocator>>
```

以 ChunkedArray 为后端的双端队列。

#### `CircularDeque`（别名）

```cpp
using CircularDeque = BackendDeque<T, CircularArray<T, Allocator>>
```

以 CircularArray 为后端的双端队列。

## ASL/Collections/CountingBloomFilter.h

#### `FnvOffsetBasis`（字段）

```cpp
inline constexpr UInt64 FnvOffsetBasis = 0xCBF29CE484222325ull
```

FNV-1a 64 位的偏移基数。

#### `FnvPrime`（字段）

```cpp
inline constexpr UInt64 FnvPrime = 0x00000100000001B3ull
```

FNV-1a 64 位的质数（2^40 + 2^8 + 0xB3）。

#### `StepSeed`（字段）

```cpp
inline constexpr UInt64 StepSeed = 0x9E3779B97F4A7C15ull
```

从主哈希派生步长时使用的域分离常量。

#### `Fnv1a64`（方法）

```cpp
inline UInt64 Fnv1a64(const char* data, SizeType length) noexcept
```

把字节序列折叠成 64 位 FNV-1a 哈希。

- 参数 `data`：字节起始位置，length 为 0 时允许为空指针。
- 参数 `length`：参与哈希的字节数。
- 返回：64 位主哈希 h1。
- 说明：逐字节处理而非按字长分块，保证跨平台、跨字节序结果一致。
#### `Mix64`（方法）

```cpp
inline UInt64 Mix64(UInt64 value) noexcept
```

murmur3 的 64 位 finalizer，用作无状态雪崩混合函数。

- 参数 `value`：待混合的 64 位输入。
- 返回：混合后的 64 位输出。
- 说明：无分配、无状态、可内联；三个魔数均为该算法的公开常量。
#### `CountingBloomFilter`（类型）

```cpp
class CountingBloomFilter final {
```

计数布隆过滤器：可增删的近似成员集合。

- 说明：计数器宽度与饱和策略 --------------------------------------------------------------------------- 每槽使用 CounterType 存储，存储空间为 m * sizeof(CounterType) 字节；默认 Byte 版本占 m 字节，UInt16 与 UInt32 版本分别占 2m 与 4m 字节。 相比普通布隆过滤器的 m/8 字节，默认版本约占 8 倍空间；换来的是可以直接 做“加一 / 减一”，而不需要像位数组那样担心清位抹掉其他元素的贡献。 溢出行为 --------------------------------------------------------------------------- * Add：计数器到达 CounterType 的最大值时保持饱和，不回绕为零。 * Remove：计数器在零处饱和，不下溢；删除判为不存在的键不触碰计数器。 * 饱和后额外的 Add 不被记录，因此足够多次 Remove 后仍可能提前归零； 使用更宽的 CounterType 可提高上限，但会按类型宽度增加存储代价。 * Remove 先用 Contains 检查，判定不存在时也不修改 AddedCount；假阳性时 仍可能误减共享槽位，这是计数布隆过滤器的固有代价。 其它：m、k 越界（含 NaN 误判率）时静默钳制到合法区间，不抛异常； 只有 std::vector 分配失败才会抛出。
#### `CountingBloomFilter::max`（方法）

```cpp
static constexpr CounterType MaxCounterValue = std::numeric_limits<CounterType>::max()
```

计数器可表示的最大值；Add 在此值处饱和。

#### `CountingBloomFilter::CountingBloomFilter`（方法）

```cpp
explicit CountingBloomFilter(SizeType expectedItems, double falsePositiveRate = 0.01)
```

按期望插入量与目标误判率构造过滤器。

- 参数 `expectedItems`：预期插入的元素个数。
- 参数 `falsePositiveRate`：目标误判率，理想取值范围为 0 < rate < 1。
- 说明：先由公式算出理论 m，再由理论 m 推导 k；最后分别钳制到 [64, MaxCounterCount] 与 [1, 16]。expectedItems 为 0 时按 1 处理； 误判率不在 (0,1) 内（含 NaN）时钳制到最近的有效端值。
#### `CountingBloomFilter::Add`（方法）

```cpp
void Add(StringView value)
```

插入一个键：对应计数器各加一，并递增估计元素数。

- 参数 `value`：待插入的文本视图，内容不被拷贝。
- 说明：重复插入同一个键会被如实累计，因此插入两次后删除一次，该键仍应命中。 计数器到达 CounterType 最大值后不再增长，饱和的影响见类级备注。
#### `CountingBloomFilter::Remove`（方法）

```cpp
void Remove(StringView value)
```

删除一个键：对应计数器各减一，并递减估计元素数。

- 参数 `value`：待删除的文本视图，内容不被拷贝。
- 说明：先用 Contains 过滤：确认不存在的键直接返回，不修改任何计数器， 因此重复删除、删除从未插入的键都不会让计数器下溢（0 处饱和）。 若因假阳性而误判为存在，仍可能误减共享槽位，这是计数布隆的固有代价。
#### `CountingBloomFilter::Contains`（方法）

```cpp
bool Contains(StringView value) const
```

查询键是否可能存在。

- 参数 `value`：待查询的文本视图。
- 返回：false 表示一定不存在；true 表示可能存在。
#### `CountingBloomFilter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有计数器与估计元素数，回到刚构造的状态。

- 说明：计数器逐槽归零，不重新计算 m 与 k。
#### `CountingBloomFilter::AddedCount`（方法）

```cpp
SizeType AddedCount() const noexcept
```

返回估计的当前元素数：Add 增、Remove 减，下限为 0。

- 返回：[0, +∞) 区间内的估计值；Clear 后为 0。
- 说明：这是逻辑计数而非去重计数；删除判定为不存在的键不会改变它。 饱和或哈希碰撞导致的误判可能使它偏离真实值。
#### `CountingBloomFilter::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

计数器个数 m。

- 返回：[64, MaxStorageBytes / sizeof(CounterType)] 区间内的计数器个数。
- 说明：命名沿用 BloomFilter 的 BitCount；每个计数器占 sizeof(CounterType) 字节。
#### `CountingBloomFilter::MemoryUsageBytes`（方法）

```cpp
SizeType MemoryUsageBytes() const noexcept
```

返回计数器数组的存储字节数。

- 返回：BitCount() * sizeof(CounterType) 字节。
#### `CountingBloomFilter::HashCount`（方法）

```cpp
UInt32 HashCount() const noexcept
```

每个元素的探测次数 k。

- 返回：[1, 16] 区间内的哈希次数。
## ASL/Collections/CuckooFilter.h

#### `Mix64`（方法）

```cpp
inline UInt64 Mix64(UInt64 value) noexcept
```

splitmix64 风格的无状态 64 位混合函数（源自 Steele et al. 的 finalizer）。

- 参数 `value`：待混合的 64 位输入。
- 返回：混合后的 64 位输出。
- 说明：为什么用它而非随机数：过滤器必须是确定性的——同一 seed、同一插入序列 在任何进程 / 平台都得到同样的桶分布，便于快照比对与复现实验。 乘常量 0xBF58476D1CE4E5B9 / 0x94D049BB133111EB 与黄金比例增量 0x9E3779B97F4A7C15 是 splitmix64 的标准常数，雪崩性质良好。
#### `HashItem`（方法）

```cpp
inline UInt64 HashItem(UInt64 item, UInt32 seed) noexcept
```

把 UInt64 元素与 seed 混合成主哈希 h1。

- 参数 `item`：元素。
- 参数 `seed`：过滤器种子。
- 返回：h1。
#### `HashFingerprint`（方法）

```cpp
inline UInt64 HashFingerprint(UInt16 fingerprint, UInt32 seed) noexcept
```

对指纹再哈希，得到求备用桶所需的偏移量 hash(fingerprint)。

- 参数 `fingerprint`：指纹。
- 参数 `seed`：过滤器种子。
- 返回：备用桶偏移量（64 位）。
- 说明：为什么与 HashItem 使用不同的域分离常数：让 i2 与 i1 尽量独立， 降低两个候选桶落在同一处的概率（Fan et al. 2014 第 3.1 节）。
#### `ExtractFingerprint`（方法）

```cpp
inline UInt16 ExtractFingerprint(UInt64 h1, UInt32 fingerprintBits) noexcept
```

从 h1 低 fingerprintBits 位截取指纹；0 改为 1。

- 参数 `h1`：主哈希。
- 参数 `fingerprintBits`：指纹位宽（调用方保证 1..16）。
- 返回：1..(2^fingerprintBits - 1) 的指纹。
- 说明：为什么 0 必须改写成 1：空槽用 0 表示，若允许指纹为 0， 一个真实元素的指纹就会与“空”无法区分，Contains/Remove 会错判。 把 0 折叠到 1 只会让指纹 1 的碰撞率翻倍，不影响正确性（论文实现同样处理）。
#### `HashBytes`（方法）

```cpp
inline UInt64 HashBytes(const void* data, SizeType length, UInt32 seed) noexcept
```

把任意字节缓冲折叠成 UInt64，供 Add(data,length) / Contains(data,length) 使用。

- 参数 `data`：字节缓冲指针；length > 0 时不得为空。
- 参数 `length`：字节数。
- 参数 `seed`：过滤器种子。
- 返回：折叠后的 64 位值。
- 说明：采用 FNV-1a 64 位（offset basis 与 prime 均为标准常量），逐字节确定性折叠； 于是字符串接口与“先由调用方算出同一个 UInt64 再走 UInt64 接口”完全等价， 便于交叉验证。length 为 0 时返回仅由 seed 决定的常量，行为仍确定。
#### `CuckooFilter`（类型）

```cpp
class CuckooFilter final {
```

布谷鸟过滤器：支持删除的近似成员集合（Fan et al. 2014）。

- 说明：桶数组用扁平的 std::vector<UInt16> 表示（bucketCount * bucketSize 个槽）， 0 表示空槽。桶数取 2 的幂，以便用位掩码代替取模；这也让 XOR 备用桶公式 i2 = (h1 ^ hash(fp)) % bucketCount 与论文的 i1 ^ hash(fp) 完全等价。
#### `CuckooFilter::CuckooFilter`（方法）

```cpp
explicit CuckooFilter(SizeType expectedItems, UInt32 fingerprintBits = 12, UInt32 bucketSize = 4, UInt32 maxKicks = 500, UInt32 seed = 0x9E3779B9u, bool exactCounting = false) : bucketSize_(bucketSize == 0 ? 1 : static_cast<SizeType>(bucketSize)) , fingerprintBits_(fingerprintBits == 0 ? 1 : (fin...
```

按期望容量构造。

- 参数 `expectedItems`：期望插入元素数。
- 参数 `fingerprintBits`：指纹位宽，通常 8..16。
- 参数 `bucketSize`：每桶槽位数，通常 4。
- 参数 `maxKicks`：单次插入最多搬迁次数。
- 参数 `seed`：确定性哈希 / 随机源种子。
- 参数 `exactCounting`：精确计数模式（默认关闭）：关闭时 Add 用近似 Contains 去重， 指纹相同的不同元素可能被跳过（Count 偏小）；开启时跳过去重， 每次成功 Add 都占用新槽位，Count 精确等于存活元素数。
- 说明：桶数取不小于 “期望元素数 / (bucketSize * 目标装载率 0.75)” 的最小 2 的幂， 留足冗余以降低 kicks 失败率；expectedItems = 0 时仍保留 1 只桶， 使 Contains 在空表上安全返回 false（不会除零 / 越界）。 fingerprintBits 与 bucketSize 越界时收敛到合法区间（1..16 / 至少 1）， 其中 16 是 UInt16 槽位的硬上限。
#### `CuckooFilter::Add`（方法）

```cpp
bool Add(UInt64 item)
```

插入元素；false 表示表已满（kicks 用尽）。

- 参数 `item`：元素（UInt64 表示）。
- 返回：插入成功或已存在返回 true；表满返回 false。
- 说明：去重策略（默认模式）：插入前先做一次 Contains（增加一次查找）。 若已存在则直接返回 true，不再插入第二份指纹，因此同一元素 Add 两次 不会让 Count() 翻倍。当两个不同元素指纹相同且候选桶重叠时，这次查找 也会把它们视为“已存在”而跳过——这与布谷鸟过滤器“只认指纹”的语义 一致，不会引入假阴性。**精确计数模式**（构造时开启）跳过该检查， 每次成功 Add 都占用新槽位，代价是同指纹元素不再共享槽位。 搬迁失败时按记录的路径逆向回滚（把最后一次被踢出的指纹放回原槽位）， 保证失败不会丢失既有元素；count_ 只在确认落位后才递增。
#### `CuckooFilter::Add`（方法）

```cpp
bool Add(const void* data, SizeType length)
```

字节缓冲版插入：先按 FNV-1a 折叠成 UInt64，再走同一路径。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 返回：插入成功或已存在返回 true；表满返回 false。
#### `CuckooFilter::Contains`（方法）

```cpp
bool Contains(UInt64 item) const
```

近似成员查询：false 表示一定不存在；true 表示可能存在（有误判）。

- 参数 `item`：元素。
- 返回：可能存在时返回 true。
#### `CuckooFilter::Contains`（方法）

```cpp
bool Contains(const void* data, SizeType length) const
```

字节缓冲版查询，语义与 Contains(UInt64) 相同。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 返回：可能存在时返回 true。
#### `CuckooFilter::Remove`（方法）

```cpp
bool Remove(UInt64 item)
```

删除元素；未找到返回 false。

- 参数 `item`：元素。
- 返回：命中一个指纹返回 true；未找到返回 false。
- 说明：误删语义（Fan et al. 2014 第 5 节的已知权衡）：删除只按“指纹 + 两只候选桶” 匹配，无法区分指纹相同的不同元素。基础算法删掉一个槽位，可能把另一个元素的 那份一起清掉；本实现用 coverage_ 按指纹记账——只有最后一个被该指纹覆盖的 元素被删除时才真正清除槽位，从而避免误删“仍在集合中”的同指纹元素。 仍需注意：删除一个从未插入、但指纹恰好命中的元素，会消耗一次覆盖计数， 这属于假阳性驱动的删除，是近似集合无法完全消除的边界情况。
#### `CuckooFilter::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已成功插入的元素数估计（去重后，扣除删除）。

- 返回：元素数估计。
#### `CuckooFilter::BucketCount`（方法）

```cpp
SizeType BucketCount() const noexcept
```

桶数量（桶数组长度 / bucketSize）。

- 返回：桶数。
#### `CuckooFilter::FalsePositiveRateEstimate`（方法）

```cpp
Float64 FalsePositiveRateEstimate() const noexcept
```

假阳性率的理论估计。

- 返回：[0,1] 区间内的估计误判率。
- 说明：公式来源（Fan et al. 2014 第 3.1 节）：一次查询检查 2 只候选桶， 每桶最多 bucketSize 个指纹，随机指纹与其中任意一个相同的概率约为 ε ≈ 2 * bucketSize / 2^fingerprintBits。默认 (12 位, 每桶 4 个) 下 ε ≈ 0.195%，与实测吻合；再乘 2 的保守上界 2 * bucketSize * 2 / 2^fingerprintBits ≈ 0.39% 可作容量规划时的宽松界。本函数返回论文主项， 因为它才是实际误判率的良好估计（保守上界偏大一倍）。
#### `CuckooFilter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部指纹与计数，并把随机源复位到 seed（保持确定性）。

## ASL/Collections/DaryHeap.h

#### `DaryHeap`（类型）

```cpp
class DaryHeap final {
```

d 叉数组堆，带 id 索引。

- 类型参数 `T`：元素类型。
- 类型参数 `TId`：外部 id 类型。
- 类型参数 `D`：分支因子，至少 2。
- 类型参数 `TCompare`：严格弱序比较器。
#### `DaryHeap::DaryHeap`（方法）

```cpp
DaryHeap()
```

构造空堆。

#### `DaryHeap::Push`（方法）

```cpp
void Push(const TId& id, const T& value)
```

压入或覆盖一个 id 的值。

- 参数 `id`：外部 id。
- 参数 `value`：值。
#### `DaryHeap::Top`（方法）

```cpp
bool Top(T& output) const
```

读取最小值。

- 参数 `output`：最小值。
- 返回：非空返回 true。
#### `DaryHeap::Pop`（方法）

```cpp
bool Pop(T& output, TId& id)
```

弹出最小值。

- 参数 `output`：最小值。
- 参数 `id`：输出 id。
- 返回：非空返回 true。
#### `DaryHeap::Update`（方法）

```cpp
bool Update(const TId& id, const T& value)
```

更新某 id 的值。

- 参数 `id`：外部 id。
- 参数 `value`：新值。
- 返回：id 存在返回 true。
#### `DaryHeap::Remove`（方法）

```cpp
bool Remove(const TId& id)
```

删除某 id。

- 参数 `id`：外部 id。
- 返回：存在返回 true。
#### `DaryHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：堆大小。
#### `DaryHeap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空堆返回 true。
## ASL/Collections/DenseQueueKernels.h

#### `DenseQueueKernels`（类型）

```cpp
class DenseQueueKernels final {
```

定容环形队列批量操作内核内核。

#### `DenseQueueKernels::DenseQueueKernels`（方法）

```cpp
DenseQueueKernels()
```

静态类，禁止实例化。

#### `DenseQueueKernels::Push`（方法）

```cpp
static bool Push(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32 value) noexcept
```

向环形队列尾端入队。

- 参数 `buffer`：存储数组。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：当前元素数。
- 参数 `value`：入队值。
- 返回：未满返回 true。
#### `DenseQueueKernels::Pop`（方法）

```cpp
static bool Pop(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32& value) noexcept
```

从队头出队。

- 参数 `buffer`：存储数组。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：当前元素数。
- 参数 `value`：输出值。
- 返回：非空返回 true。
#### `DenseQueueKernels::Peek`（方法）

```cpp
static bool Peek(const UInt32* buffer, SizeType capacity, SizeType head, SizeType count, UInt32& value) noexcept
```

查看队头元素。

- 参数 `buffer`：存储数组。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：当前元素数。
- 参数 `value`：输出值。
- 返回：非空返回 true。
#### `DenseQueueKernels::Drain`（方法）

```cpp
static SizeType Drain(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32* output, SizeType limit) noexcept
```

按 FIFO 顺序批量出队。

- 参数 `buffer`：存储数组。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：当前元素数。
- 参数 `output`：输出数组。
- 参数 `limit`：最大取出数。
- 返回：实际取出元素数。
## ASL/Collections/Deque.h

#### `DequeGeometry`（类型）

```cpp
class DequeGeometry {
```

分块几何：根据元素大小计算每块应容纳的元素数（内部使用）

#### `DequeGeometry::ComputeBlockSize`（方法）

```cpp
static SizeType ComputeBlockSize(SizeType elementSize) noexcept
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `elementSize`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque`（类型）

```cpp
class Deque {
```

类型 `Deque`：职责与用法见下列公开成员。

#### `Deque::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `Deque::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `Deque::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `Deque::DifferenceType`（别名）

```cpp
using DifferenceType = Pointer
```

别名 `DifferenceType`：等价于声明中的目标类型。

#### `Deque::Reference`（别名）

```cpp
using Reference = T&
```

别名 `Reference`：等价于声明中的目标类型。

#### `Deque::ConstReference`（别名）

```cpp
using ConstReference = const T&
```

别名 `ConstReference`：等价于声明中的目标类型。

#### `Deque::PointerType`（别名）

```cpp
using PointerType = T*
```

别名 `PointerType`：等价于声明中的目标类型。

#### `Deque::ConstPointer`（别名）

```cpp
using ConstPointer = const T*
```

别名 `ConstPointer`：等价于声明中的目标类型。

#### `Deque::DequeIterator`（类型）

```cpp
class DequeIterator {
```

类型 `DequeIterator`：职责与用法见下列公开成员。

#### `Deque::DequeIterator::iterator_category`（别名）

```cpp
using iterator_category = std::random_access_iterator_tag
```

别名 `iterator_category`：等价于声明中的目标类型。

#### `Deque::DequeIterator::value_type`（别名）

```cpp
using value_type = T
```

别名 `value_type`：等价于声明中的目标类型。

#### `Deque::DequeIterator::difference_type`（别名）

```cpp
using difference_type = Pointer
```

别名 `difference_type`：等价于声明中的目标类型。

#### `Deque::DequeIterator::pointer`（别名）

```cpp
using pointer = typename std::conditional_t<IsConst, const T*, T*>
```

别名 `pointer`：等价于声明中的目标类型。

#### `Deque::DequeIterator::reference`（别名）

```cpp
using reference = typename std::conditional_t<IsConst, const T&, T&>
```

别名 `reference`：等价于声明中的目标类型。

#### `Deque::DequeIterator::DequeIterator`（方法）

```cpp
DequeIterator() noexcept : current(nullptr) , blockFirst(nullptr) , blockLast(nullptr) , mapNode(nullptr) , elementsPerBlock(1)
```

提供 `DequeIterator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::DequeIterator::DequeIterator`（方法）

```cpp
DequeIterator(const DequeIterator<OtherConst>& other) noexcept : current(other.current) , blockFirst(other.blockFirst) , blockLast(other.blockLast) , mapNode(other.mapNode) , elementsPerBlock(other.elementsPerBlock)
```

提供 `requires` 相关的功能；具体语义见实现。

- 参数 `OtherConst`：其类型与用途由方法签名决定。
- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::DequeIterator::operator`（方法）

```cpp
reference operator*() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
pointer operator->() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DequeIterator& operator++() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DequeIterator operator++(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DequeIterator& operator--() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DequeIterator operator--(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DequeIterator& operator+=(DifferenceType offset) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DequeIterator& operator-=(DifferenceType offset) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DequeIterator operator+(DifferenceType offset) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DequeIterator operator-(DifferenceType offset) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
DifferenceType operator-(const DequeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
reference operator[](DifferenceType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
bool operator==(const DequeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
bool operator!=(const DequeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
bool operator<(const DequeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
bool operator<=(const DequeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
bool operator>(const DequeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::DequeIterator::operator`（方法）

```cpp
bool operator>=(const DequeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::Iterator`（别名）

```cpp
using Iterator = DequeIterator<false>
```

别名 `Iterator`：等价于声明中的目标类型。

#### `Deque::ConstIterator`（别名）

```cpp
using ConstIterator = DequeIterator<true>
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `Deque::ReverseIterator`（别名）

```cpp
using ReverseIterator = std::reverse_iterator<Iterator>
```

别名 `ReverseIterator`：等价于声明中的目标类型。

#### `Deque::ConstReverseIterator`（别名）

```cpp
using ConstReverseIterator = std::reverse_iterator<ConstIterator>
```

别名 `ConstReverseIterator`：等价于声明中的目标类型。

#### `Deque::Deque`（方法）

```cpp
Deque() : blockMap(nullptr) , mapCapacity(0) , blockElements(DequeGeometry::ComputeBlockSize(sizeof(T))) , firstIndex(0) , elementCount(0)
```

提供 `Deque` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Deque`（方法）

```cpp
explicit Deque(SizeType count) : blockMap(nullptr) , mapCapacity(0) , blockElements(DequeGeometry::ComputeBlockSize(sizeof(T))) , firstIndex(0) , elementCount(0)
```

提供 `Deque` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Deque`（方法）

```cpp
Deque(SizeType count, const T& value) : blockMap(nullptr) , mapCapacity(0) , blockElements(DequeGeometry::ComputeBlockSize(sizeof(T))) , firstIndex(0) , elementCount(0)
```

提供 `Deque` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Deque`（方法）

```cpp
Deque(std::initializer_list<T> init) : blockMap(nullptr) , mapCapacity(0) , blockElements(DequeGeometry::ComputeBlockSize(sizeof(T))) , firstIndex(0) , elementCount(0)
```

提供 `Deque` 相关的功能；具体语义见实现。

- 参数 `init`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Deque`（方法）

```cpp
Deque(const Deque& other) : blockMap(nullptr) , mapCapacity(0) , blockElements(other.blockElements) , firstIndex(0) , elementCount(0)
```

提供 `Deque` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Deque`（方法）

```cpp
Deque(Deque&& other) noexcept : blockMap(other.blockMap) , mapCapacity(other.mapCapacity) , blockElements(other.blockElements) , firstIndex(other.firstIndex) , elementCount(other.elementCount)
```

提供 `Deque` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::~Deque`（方法）

```cpp
~Deque()
```

提供 `~Deque` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::operator`（方法）

```cpp
Deque& operator=(const Deque& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::operator`（方法）

```cpp
Deque& operator=(Deque&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::operator`（方法）

```cpp
Reference operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Deque::operator`（方法）

```cpp
ConstReference operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Deque::At`（方法）

```cpp
Reference At(SizeType index)
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::At`（方法）

```cpp
ConstReference At(SizeType index) const
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Front`（方法）

```cpp
Reference Front()
```

提供 `Front` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Deque::Front`（方法）

```cpp
ConstReference Front() const
```

提供 `Front` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Deque::Back`（方法）

```cpp
Reference Back()
```

提供 `Back` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Deque::Back`（方法）

```cpp
ConstReference Back() const
```

提供 `Back` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Deque::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::EmplaceBack`（方法）

```cpp
Reference EmplaceBack(Args&&... args)
```

提供 `EmplaceBack` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::PushFront`（方法）

```cpp
void PushFront(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::PushFront`（方法）

```cpp
void PushFront(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::EmplaceFront`（方法）

```cpp
Reference EmplaceFront(Args&&... args)
```

提供 `EmplaceFront` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::PopBack`（方法）

```cpp
void PopBack() noexcept
```

移除 `PopBack` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::PopFront`（方法）

```cpp
void PopFront() noexcept
```

移除 `PopFront` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Assign`（方法）

```cpp
void Assign(SizeType count, const T& value)
```

用 count 个 value 覆盖当前内容

- 参数 `count`：元素个数。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Resize`（方法）

```cpp
void Resize(SizeType count)
```

改变元素个数

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Insert`（方法）

```cpp
Iterator Insert(ConstIterator pos, T&& value)
```

在迭代器 pos 处插入（右值版本：元素被移动进来）。

- 参数 `pos`：插入位置。
- 参数 `value`：待插入的值。
- 返回：指向新元素的迭代器。
#### `Deque::Insert`（方法）

```cpp
Iterator Insert(ConstIterator pos, const T& value)
```

在迭代器 pos 处插入（拷贝版本）。

- 参数 `pos`：插入位置。
- 参数 `value`：待插入的值。
- 返回：指向新元素的迭代器。
#### `Deque::Insert`（方法）

```cpp
Iterator Insert(SizeType index, T&& value)
```

在下标 index 处插入（右值版本）。

- 参数 `index`：插入位置（0..Count()）。
- 参数 `value`：待插入的值。
- 返回：指向新元素的迭代器。
#### `Deque::Insert`（方法）

```cpp
Iterator Insert(SizeType index, const T& value)
```

在下标 index 处插入（拷贝版本）。

- 参数 `index`：插入位置（0..Count()）。
- 参数 `value`：待插入的值。
- 返回：指向新元素的迭代器。
#### `Deque::InsertRange`（方法）

```cpp
void InsertRange(SizeType index, const T* values, SizeType count)
```

从下标 index 起连续插入 count 个元素。

- 参数 `index`：起始插入位置。
- 参数 `values`：元素数组。
- 参数 `count`：元素个数。
#### `Deque::Erase`（方法）

```cpp
Iterator Erase(ConstIterator pos)
```

删除迭代器 pos 处的元素。

- 参数 `pos`：元素位置。
- 返回：指向后继元素的迭代器。
#### `Deque::Erase`（方法）

```cpp
Iterator Erase(SizeType index)
```

删除下标 index 处的元素。

- 参数 `index`：元素下标。
- 返回：指向后继元素的迭代器。
#### `Deque::EraseRange`（方法）

```cpp
Iterator EraseRange(SizeType index, SizeType count)
```

删除 [index, index + count) 范围内的元素。

- 参数 `index`：起始下标。
- 参数 `count`：最多删除的元素个数；超出末尾时自动截断。
- 返回：指向范围后继元素的迭代器。
#### `Deque::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

删除下标 index 处的元素（.NET 风格，无返回值）。

- 参数 `index`：元素下标。
#### `Deque::Swap`（方法）

```cpp
void Swap(Deque& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::RBegin`（方法）

```cpp
ReverseIterator RBegin() noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::RBegin`（方法）

```cpp
ConstReverseIterator RBegin() const noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::REnd`（方法）

```cpp
ReverseIterator REnd() noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::REnd`（方法）

```cpp
ConstReverseIterator REnd() const noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Deque::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Deque::BlockCount`（方法）

```cpp
SizeType BlockCount() const noexcept
```

提供 `BlockCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::ElementsPerBlock`（方法）

```cpp
SizeType ElementsPerBlock() const noexcept
```

提供 `ElementsPerBlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Deque::operator`（方法）

```cpp
bool operator==(const Deque& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Deque::operator`（方法）

```cpp
bool operator!=(const Deque& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Swap`（方法）

```cpp
inline void Swap(Deque<T, Allocator>& lhs, Deque<T, Allocator>& rhs) noexcept
```

执行 `Swap` 定义的操作；具体语义见实现。

- 参数 `lhs`：其类型与用途由方法签名决定。
- 参数 `rhs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/Dictionary.h

#### `Dictionary`（类型）

```cpp
class Dictionary {
```

类型 `Dictionary`：职责与用法见下列公开成员。

#### `Dictionary::KeyType`（别名）

```cpp
using KeyType = Key
```

别名 `KeyType`：等价于声明中的目标类型。

#### `Dictionary::MappedType`（别名）

```cpp
using MappedType = T
```

别名 `MappedType`：等价于声明中的目标类型。

#### `Dictionary::ValueType`（别名）

```cpp
using ValueType = StoredValue
```

别名 `ValueType`：等价于声明中的目标类型。

#### `Dictionary::HasherType`（别名）

```cpp
using HasherType = Hasher
```

别名 `HasherType`：等价于声明中的目标类型。

#### `Dictionary::EqualType`（别名）

```cpp
using EqualType = Equal
```

别名 `EqualType`：等价于声明中的目标类型。

#### `Dictionary::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `Dictionary::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `Dictionary::Iterator`（别名）

```cpp
using Iterator = typename TableType::Iterator
```

别名 `Iterator`：等价于声明中的目标类型。

#### `Dictionary::ConstIterator`（别名）

```cpp
using ConstIterator = typename TableType::ConstIterator
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `Dictionary::Dictionary`（方法）

```cpp
Dictionary()
```

提供 `Dictionary` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Dictionary`（方法）

```cpp
explicit Dictionary(SizeType initialCapacity) : table(initialCapacity)
```

提供 `Dictionary` 相关的功能；具体语义见实现。

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Dictionary`（方法）

```cpp
Dictionary(std::initializer_list<StoredValue> init)
```

提供 `Dictionary` 相关的功能；具体语义见实现。

- 参数 `init`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Dictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Dictionary::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Dictionary::LoadFactor`（方法）

```cpp
double LoadFactor() const noexcept
```

执行 `LoadFactor` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

提供 `Reserve` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Rehash`（方法）

```cpp
void Rehash(SizeType newCapacity)
```

提供 `Rehash` 相关的功能；具体语义见实现。

- 参数 `newCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Insert`（方法）

```cpp
Pair<Iterator, bool> Insert(const Key& key, const T& value)
```

插入；键已存在时不覆盖

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Insert`（方法）

```cpp
Pair<Iterator, bool> Insert(const Key& key, T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::InsertOrAssign`（方法）

```cpp
Pair<Iterator, bool> InsertOrAssign(const Key& key, const T& value)
```

插入或覆盖

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::InsertOrAssign`（方法）

```cpp
Pair<Iterator, bool> InsertOrAssign(const Key& key, T&& value)
```

插入或覆盖（右值版本：值被移动进字典）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::TryEmplace`（方法）

```cpp
Pair<Iterator, bool> TryEmplace(const Key& key, Args&&... args)
```

就地构造值（键存在时什么都不做）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Erase`（方法）

```cpp
SizeType Erase(const Key& key)
```

删除键，返回删除个数（0 或 1）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Erase`（方法）

```cpp
Iterator Erase(Iterator position)
```

删除迭代器所指元素，返回后继

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Swap`（方法）

```cpp
void Swap(Dictionary& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Find`（方法）

```cpp
Iterator Find(const Key& key)
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Dictionary::Find`（方法）

```cpp
ConstIterator Find(const Key& key) const
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Dictionary::Contains`（方法）

```cpp
bool Contains(const Key& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Dictionary::Contains`（方法）

```cpp
bool Contains(const KeyArg& key) const
```

异构包含判断（视图键，零分配）。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `Dictionary::operator`（方法）

```cpp
T& operator[](const Key& key)
```

访问（键不存在时插入默认值）

#### `Dictionary::TryGetValue`（方法）

```cpp
T* TryGetValue(const KeyArg& key)
```

异构查找（接受可哈希/可比较的键视图，零分配）。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
- 说明：主接口只接受 `const Key&`，用 `U8StringView` 查 `Dictionary<U8String, T>` 时必须先构造一个 U8String—— 每次查找一次分配。此重载把键原样交给哈希表，由哈希器/比较器的 视图重载处理；不满足约束时不会参与重载。
#### `Dictionary::TryGetValue`（方法）

```cpp
const T* TryGetValue(const KeyArg& key) const
```

异构查找（const 版本）。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `Dictionary::TryGetValue`（方法）

```cpp
T* TryGetValue(const Key& key)
```

访问（键不存在时返回 nullptr）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Dictionary::TryGetValue`（方法）

```cpp
const T* TryGetValue(const Key& key) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::operator`（方法）

```cpp
bool operator==(const Dictionary& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Dictionary::operator`（方法）

```cpp
bool operator!=(const Dictionary& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Dictionary::Add`（方法）

```cpp
void Add(const Key& key, const T& value)
```

对应 Dictionary.Add：键已存在时抛 ArgumentException

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::Add`（方法）

```cpp
void Add(const Key& key, T&& value)
```

Add 的右值重载：值被移动进字典

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::TryAdd`（方法）

```cpp
bool TryAdd(const Key& key, const T& value)
```

对应 Dictionary.TryAdd

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::TryAdd`（方法）

```cpp
bool TryAdd(const Key& key, T&& value)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::Remove`（方法）

```cpp
bool Remove(const Key& key)
```

对应 Dictionary.Remove：键存在返回 true

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const Key& key) const
```

对应 Dictionary.ContainsKey

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::ContainsValue`（方法）

```cpp
bool ContainsValue(const T& value) const
```

对应 Dictionary.ContainsValue

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::TryGetValue`（方法）

```cpp
bool TryGetValue(const Key& key, T& value) const
```

对应 Dictionary.TryGetValue(key, out value)

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::GetValueOrDefault`（方法）

```cpp
T GetValueOrDefault(const Key& key) const
```

对应 Dictionary.GetValueOrDefault(key)

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::GetValueOrDefault`（方法）

```cpp
T GetValueOrDefault(const Key& key, const T& defaultValue) const
```

对应 Dictionary.GetValueOrDefault(key, defaultValue)

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `defaultValue`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::SetItem`（方法）

```cpp
void SetItem(const Key& key, const T& value)
```

对应 Dictionary 的索引器写入（等价于 InsertOrAssign）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Dictionary::SetItem`（方法）

```cpp
void SetItem(const Key& key, T&& value)
```

设置 `SetItem` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Keys`（方法）

```cpp
Collections::List<Key> Keys() const
```

对应 Dictionary.Keys

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::Values`（方法）

```cpp
Collections::List<T> Values() const
```

对应 Dictionary.Values

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Dictionary::TrimExcess`（方法）

```cpp
void TrimExcess()
```

对应 Dictionary.TrimExcess：收缩到"刚好装下现有元素"的容量

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Swap`（方法）

```cpp
inline void Swap(Dictionary<Key, T, Hasher, Equal, Allocator>& lhs, Dictionary<Key, T, Hasher, Equal, Allocator>& rhs) noexcept
```

函数 `Swap`：按参数完成对应操作。

- 参数 `lhs`：输入参数 `lhs`。
- 参数 `rhs`：输入参数 `rhs`。
- 返回：操作结果。
## ASL/Collections/DisjointSet.h

#### `DisjointSet`（类型）

```cpp
class DisjointSet final {
```

路径压缩并查集（均摊近 O(1)，不可回滚）。

#### `DisjointSet::DisjointSet`（方法）

```cpp
DisjointSet()
```

构造 `DisjointSet`：按参数初始化实例。

#### `DisjointSet::DisjointSet`（方法）

```cpp
explicit DisjointSet(SizeType count)
```

构造 count 个单元素集合。

#### `DisjointSet::Reset`（方法）

```cpp
void Reset(SizeType count)
```

重建为 count 个单元素集合。

#### `DisjointSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `DisjointSet::ComponentCount`（方法）

```cpp
SizeType ComponentCount() const noexcept
```

函数 `ComponentCount`：按参数完成对应操作。

- 返回：操作结果。
#### `DisjointSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `DisjointSet::Find`（方法）

```cpp
SizeType Find(SizeType item) noexcept
```

查找代表元（路径折半压缩）。调用方保证 item 在 [0, Count())。

#### `DisjointSet::Union`（方法）

```cpp
bool Union(SizeType left, SizeType right) noexcept
```

合并两个集合；原本已连通返回 false。

#### `DisjointSet::Connected`（方法）

```cpp
bool Connected(SizeType left, SizeType right) noexcept
```

函数 `Connected`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `DisjointSet::ComponentSize`（方法）

```cpp
SizeType ComponentSize(SizeType item) noexcept
```

item 所在集合的元素个数。

#### `DisjointSet::Groups`（方法）

```cpp
List<List<SizeType>> Groups() const
```

枚举所有连通分量（每个分量内下标升序）。O(n)。

#### `DisjointSet::Clear`（方法）

```cpp
void Clear() noexcept
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `RollbackDisjointSet`（类型）

```cpp
class RollbackDisjointSet final {
```

可回滚并查集（不压缩路径，按大小合并，Snapshot / Rollback）。

- 说明：Find 为 O(log n)；Rollback 只能回到 **当前或更晚** 的快照， 不能「重放」已撤销的合并（与常规事务栈语义一致）。
#### `RollbackDisjointSet::RollbackDisjointSet`（方法）

```cpp
RollbackDisjointSet()
```

构造 `RollbackDisjointSet`：按参数初始化实例。

#### `RollbackDisjointSet::RollbackDisjointSet`（方法）

```cpp
explicit RollbackDisjointSet(SizeType count)
```

构造 `RollbackDisjointSet`：按参数初始化实例。

- 参数 `count`：输入参数 `count`。
#### `RollbackDisjointSet::Reset`（方法）

```cpp
void Reset(SizeType count)
```

函数 `Reset`：按参数完成对应操作。

- 参数 `count`：输入参数 `count`。
- 返回：操作结果。
#### `RollbackDisjointSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `RollbackDisjointSet::ComponentCount`（方法）

```cpp
SizeType ComponentCount() const noexcept
```

函数 `ComponentCount`：按参数完成对应操作。

- 返回：操作结果。
#### `RollbackDisjointSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `RollbackDisjointSet::Find`（方法）

```cpp
SizeType Find(SizeType item) const noexcept
```

查找代表元（不修改结构，保证可回滚）。

#### `RollbackDisjointSet::Union`（方法）

```cpp
bool Union(SizeType left, SizeType right)
```

合并两个集合；原本已连通时返回 false 且不写日志。

#### `RollbackDisjointSet::Connected`（方法）

```cpp
bool Connected(SizeType left, SizeType right) const noexcept
```

函数 `Connected`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `RollbackDisjointSet::ComponentSize`（方法）

```cpp
SizeType ComponentSize(SizeType item) const noexcept
```

函数 `ComponentSize`：按参数完成对应操作。

- 参数 `item`：输入参数 `item`。
- 返回：操作结果。
#### `RollbackDisjointSet::Snapshot`（方法）

```cpp
SizeType Snapshot() const noexcept
```

当前状态标记；传给 Rollback 可撤销之后的全部合并。

#### `RollbackDisjointSet::Rollback`（方法）

```cpp
void Rollback(SizeType token) noexcept
```

回滚到快照。token 无效（大于当前日志长度）时不改动状态。

#### `RollbackDisjointSet::Clear`（方法）

```cpp
void Clear() noexcept
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Collections/DoubleEndedPriorityQueue.h

#### `IsMinFirstCompare`（类型）

```cpp
struct IsMinFirstCompare {
```

识别比较器朝向：Value 为 true 表示较小者优先。

#### `IsMinFirstCompare::Value`（字段）

```cpp
static constexpr bool Value = false
```

字段 `Value`：保存所属类型的状态。

#### `IsMinFirstCompare`（类型）

```cpp
struct IsMinFirstCompare<std::less<T>> {
```

std::less 特化：较小者优先，堆顶为最小值。

#### `IsMinFirstCompare::Value`（字段）

```cpp
static constexpr bool Value = true
```

字段 `Value`：保存所属类型的状态。

#### `IsMinFirstCompare`（类型）

```cpp
struct IsMinFirstCompare<std::greater<T>> {
```

std::greater 特化：较大者优先，堆顶为最大值。

#### `IsMinFirstCompare::Value`（字段）

```cpp
static constexpr bool Value = false
```

字段 `Value`：保存所属类型的状态。

#### `DoubleEndedPriorityQueue`（类型）

```cpp
class DoubleEndedPriorityQueue final {
```

双端优先队列：支持 O(log n) 插入、弹出两端及 O(1) 查看两端。

- 类型参数 `T`：队列元素类型。
- 类型参数 `TCompare`：定义队列优先级顺序的严格弱序比较器。
#### `DoubleEndedPriorityQueue::ValueType`（别名）

```cpp
using ValueType = T
```

元素类型别名。

#### `DoubleEndedPriorityQueue::CompareType`（别名）

```cpp
using CompareType = TCompare
```

比较器类型别名。

#### `DoubleEndedPriorityQueue::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

容量与下标类型别名。

#### `DoubleEndedPriorityQueue::DoubleEndedPriorityQueue`（方法）

```cpp
DoubleEndedPriorityQueue()
```

默认构造空队列。

#### `DoubleEndedPriorityQueue::DoubleEndedPriorityQueue`（方法）

```cpp
explicit DoubleEndedPriorityQueue(const TCompare& compare) : comparator(compare)
```

用指定比较器构造空队列。

- 参数 `compare`：比较器实例。
#### `DoubleEndedPriorityQueue::Push`（方法）

```cpp
void Push(const T& value)
```

把 value 入队，时间复杂度为 O(log n)。

- 参数 `value`：待入队的值。
#### `DoubleEndedPriorityQueue::Push`（方法）

```cpp
void Push(T&& value)
```

移动 value 入队，时间复杂度为 O(log n)。

- 参数 `value`：待入队的值。
#### `DoubleEndedPriorityQueue::TryMin`（方法）

```cpp
bool TryMin(T& out) const noexcept
```

尝试读取最小值：非空写入 out 并返回 true；空容器置 out 为 T{} 并返回 false。

- 参数 `out`：接收最小值的引用。
- 返回：队列非空返回 true，否则返回 false。
#### `DoubleEndedPriorityQueue::TryMax`（方法）

```cpp
bool TryMax(T& out) const noexcept
```

尝试读取最大值：非空写入 out 并返回 true；空容器置 out 为 T{} 并返回 false。

- 参数 `out`：接收最大值的引用。
- 返回：队列非空返回 true，否则返回 false。
#### `DoubleEndedPriorityQueue::PopMin`（方法）

```cpp
T PopMin()
```

弹出并返回最小值；调用前应以 IsEmpty() 做前置检查，空容器返回 T{}。

- 返回：被弹出的最小值，空容器返回 T{}。
#### `DoubleEndedPriorityQueue::PopMax`（方法）

```cpp
T PopMax()
```

弹出并返回最大值；调用前应以 IsEmpty() 做前置检查，空容器返回 T{}。

- 返回：被弹出的最大值，空容器返回 T{}。
#### `DoubleEndedPriorityQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回当前元素个数。

- 返回：元素个数。
#### `DoubleEndedPriorityQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

队列是否为空。

- 返回：为空返回 true，否则返回 false。
#### `DoubleEndedPriorityQueue::Clear`（方法）

```cpp
void Clear() noexcept
```

清空队列。

## ASL/Collections/DynamicBitset.h

#### `DynamicBitset`（类型）

```cpp
class DynamicBitset {
```

类型 `DynamicBitset`：职责与用法见下列公开成员。

#### `DynamicBitset::Reference`（类型）

```cpp
class Reference {
```

可写位代理（对应 boost::dynamic_bitset::reference）。

#### `DynamicBitset::Reference::Reference`（方法）

```cpp
Reference(DynamicBitset& target, SizeType position) noexcept : owner(&target) , index(position)
```

构造位代理。

- 参数 `target`：所属位集合。
- 参数 `position`：位下标。
#### `DynamicBitset::Reference::operator`（方法）

```cpp
Reference& operator=(bool value) noexcept
```

写入该位。

- 参数 `value`：新值。
- 返回：自身引用。
#### `DynamicBitset::Reference::operator`（方法）

```cpp
Reference& operator=(const Reference& other) noexcept
```

从另一个位代理写入该位。

- 参数 `other`：源位代理。
- 返回：自身引用。
#### `DynamicBitset::Reference::bool`（方法）

```cpp
operator bool() const noexcept
```

读取该位。

- 返回：位值。
#### `DynamicBitset::Reference::Flip`（方法）

```cpp
bool Flip() noexcept
```

翻转该位。

- 返回：翻转前的值。
#### `DynamicBitset::DynamicBitset`（方法）

```cpp
DynamicBitset()
```

构造空位集合。

#### `DynamicBitset::DynamicBitset`（方法）

```cpp
explicit DynamicBitset(SizeType count, bool initialValue = false) : bits(count, initialValue)
```

构造指定长度的位集合。

- 参数 `count`：位数。
- 参数 `initialValue`：所有位的初值。
#### `DynamicBitset::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

位数（与 Count 等价，避免遮蔽 ASL::SizeType 类型名）。

- 返回：位数。
#### `DynamicBitset::Count`（方法）

```cpp
SizeType Count() const noexcept
```

位数。

- 返回：位数。
#### `DynamicBitset::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有任何位。

- 返回：为空时返回 true。
#### `DynamicBitset::Resize`（方法）

```cpp
void Resize(SizeType count, bool value = false)
```

调整位数；新增位按 value 初始化。

- 参数 `count`：新的位数。
- 参数 `value`：新增位的值。
#### `DynamicBitset::Clear`（方法）

```cpp
void Clear() noexcept
```

清空为 0 位。

#### `DynamicBitset::Test`（方法）

```cpp
bool Test(SizeType index) const noexcept
```

读取指定位；越界返回 false。

- 参数 `index`：位下标。
- 返回：位值。
#### `DynamicBitset::operator`（方法）

```cpp
bool operator[](SizeType index) const noexcept
```

只读位访问。

- 参数 `index`：位下标。
- 返回：位值。
#### `DynamicBitset::operator`（方法）

```cpp
Reference operator[](SizeType index) noexcept
```

可写位访问。

- 参数 `index`：位下标。
- 返回：位代理。
#### `DynamicBitset::Set`（方法）

```cpp
DynamicBitset& Set(SizeType index, bool value = true) noexcept
```

设置某一位（对应 boost::dynamic_bitset::set(pos, value)）。

- 参数 `index`：位下标。
- 参数 `value`：新值，默认 true。
- 返回：自身引用。
#### `DynamicBitset::SetAll`（方法）

```cpp
DynamicBitset& SetAll(bool value = true) noexcept
```

把所有位设为 value（对应 set() 无参形式）。

- 参数 `value`：新值。
- 返回：自身引用。
#### `DynamicBitset::Reset`（方法）

```cpp
DynamicBitset& Reset(SizeType index) noexcept
```

把某一位清成 0（对应 reset(pos)）。

- 参数 `index`：位下标。
- 返回：自身引用。
#### `DynamicBitset::Reset`（方法）

```cpp
DynamicBitset& Reset() noexcept
```

把所有位清成 0（对应 reset()）。

- 返回：自身引用。
#### `DynamicBitset::Flip`（方法）

```cpp
DynamicBitset& Flip(SizeType index) noexcept
```

翻转某一位（对应 flip(pos)）。

- 参数 `index`：位下标。
- 返回：自身引用。
#### `DynamicBitset::Flip`（方法）

```cpp
DynamicBitset& Flip() noexcept
```

翻转所有位（对应 flip()）。

- 返回：自身引用。
#### `DynamicBitset::CountOnes`（方法）

```cpp
SizeType CountOnes() const noexcept
```

置位位数（popcount）。

- 返回：1 的个数。
#### `DynamicBitset::Any`（方法）

```cpp
bool Any() const noexcept
```

是否至少有一个 1。

- 返回：存在时为 true。
#### `DynamicBitset::None`（方法）

```cpp
bool None() const noexcept
```

是否全为 0。

- 返回：全零时为 true。
#### `DynamicBitset::All`（方法）

```cpp
bool All() const noexcept
```

是否所有位都是 1。

- 返回：全一时为 true。
#### `DynamicBitset::FindFirst`（方法）

```cpp
SizeType FindFirst() const noexcept
```

第一个置位下标（对应 find_first）。

- 返回：下标；不存在返回 `InvalidIndex`。
#### `DynamicBitset::FindNext`（方法）

```cpp
SizeType FindNext(SizeType position) const noexcept
```

严格大于 position 的第一个置位下标（对应 find_next）。

- 参数 `position`：起点下标（不含）。
- 返回：下标；不存在返回 `InvalidIndex`。
#### `DynamicBitset::operator`（方法）

```cpp
DynamicBitset& operator&=(const DynamicBitset& other) noexcept
```

按位与赋值。

- 参数 `other`：右操作数。
- 返回：自身引用。
#### `DynamicBitset::operator`（方法）

```cpp
DynamicBitset& operator|=(const DynamicBitset& other) noexcept
```

按位或赋值。

- 参数 `other`：右操作数。
- 返回：自身引用。
#### `DynamicBitset::operator`（方法）

```cpp
DynamicBitset& operator^=(const DynamicBitset& other) noexcept
```

按位异或赋值。

- 参数 `other`：右操作数。
- 返回：自身引用。
#### `DynamicBitset::operator`（方法）

```cpp
DynamicBitset& operator<<=(SizeType shift) noexcept
```

左移赋值：低位补 0，高位溢出丢弃，位数不变。

- 参数 `shift`：左移位数。
- 返回：自身引用。
#### `DynamicBitset::operator`（方法）

```cpp
DynamicBitset& operator>>=(SizeType shift) noexcept
```

右移赋值：高位补 0，低位溢出丢弃，位数不变。

- 参数 `shift`：右移位数。
- 返回：自身引用。
#### `DynamicBitset::IsSubsetOf`（方法）

```cpp
bool IsSubsetOf(const DynamicBitset& other) const noexcept
```

是否为 other 的子集（所有置位都出现在 other 里）。

- 参数 `other`：被比较集合。
- 返回：是子集时为 true。
#### `DynamicBitset::IsProperSubsetOf`（方法）

```cpp
bool IsProperSubsetOf(const DynamicBitset& other) const noexcept
```

是否为 other 的真子集。

- 参数 `other`：被比较集合。
- 返回：是真子集时为 true。
#### `DynamicBitset::IsDisjoint`（方法）

```cpp
bool IsDisjoint(const DynamicBitset& other) const noexcept
```

是否与 other 没有公共置位。

- 参数 `other`：被比较集合。
- 返回：无交集时为 true。
#### `DynamicBitset::ToUInt64`（方法）

```cpp
UInt64 ToUInt64() const noexcept
```

低 64 位打包成整数（对应 to_ulong）。

- 返回：低 64 位组成的无符号整数。
#### `DynamicBitset::ToString`（方法）

```cpp
String ToString() const
```

输出 0/1 文本，位 0 在最右侧（对应 boost::to_string）。

- 返回：由 '0' / '1' 组成的字符串。
#### `DynamicBitset::operator`（方法）

```cpp
bool operator==(const DynamicBitset& other) const noexcept
```

逐位相等比较（长度按较长的补齐 0）。

- 参数 `other`：被比较集合。
- 返回：相等时为 true。
#### `DynamicBitset::operator`（方法）

```cpp
bool operator!=(const DynamicBitset& other) const noexcept
```

逐位不等比较。

- 参数 `other`：被比较集合。
- 返回：不等时为 true。
#### `~`（方法）

```cpp
inline DynamicBitset operator~(DynamicBitset value) noexcept
```

按位取反（返回新集合）。

- 参数 `value`：源集合。
- 返回：取反后的集合。
#### `operator`（方法）

```cpp
inline DynamicBitset operator&(DynamicBitset left, const DynamicBitset& right) noexcept
```

按位与（返回新集合）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果集合。
#### `operator`（方法）

```cpp
inline DynamicBitset operator|(DynamicBitset left, const DynamicBitset& right) noexcept
```

按位或（返回新集合）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果集合。
#### `operator`（方法）

```cpp
inline DynamicBitset operator^(DynamicBitset left, const DynamicBitset& right) noexcept
```

按位异或（返回新集合）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：结果集合。
#### `operator`（方法）

```cpp
inline DynamicBitset operator<<(DynamicBitset value, SizeType shift) noexcept
```

左移（返回新集合）。

- 参数 `value`：源集合。
- 参数 `shift`：左移位数。
- 返回：结果集合。
#### `operator`（方法）

```cpp
inline DynamicBitset operator>>(DynamicBitset value, SizeType shift) noexcept
```

右移（返回新集合）。

- 参数 `value`：源集合。
- 参数 `shift`：右移位数。
- 返回：结果集合。
## ASL/Collections/EwahBitmap.h

#### `EwahBitmap`（类型）

```cpp
class EwahBitmap final {
```

EWAH 压缩位图。

#### `EwahBitmap::EwahBitmap`（方法）

```cpp
explicit EwahBitmap(SizeType capacity = 0) : capacity_(capacity)
```

构造指定容量的空位图。

- 参数 `capacity`：位数。
#### `EwahBitmap::Set`（方法）

```cpp
bool Set(SizeType bit)
```

设置某位。

- 参数 `bit`：位下标。
- 返回：合法返回 true。
#### `EwahBitmap::Get`（方法）

```cpp
bool Get(SizeType bit) const
```

读取某位。

- 参数 `bit`：位下标。
- 返回：置位返回 true；越界返回 false。
#### `EwahBitmap::Count`（方法）

```cpp
SizeType Count() const
```

置位总数。

- 返回：置位数。
#### `EwahBitmap::And`（方法）

```cpp
EwahBitmap And(const EwahBitmap& other) const
```

按位与（要求容量相同）。

- 参数 `other`：另一位图。
- 返回：结果与。
#### `EwahBitmap::Or`（方法）

```cpp
EwahBitmap Or(const EwahBitmap& other) const
```

按位或（容量取较大者）。

- 参数 `other`：另一位图。
- 返回：结果或。
#### `EwahBitmap::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量。

- 返回：位数。
#### `EwahBitmap::RunCount`（方法）

```cpp
SizeType RunCount() const noexcept
```

运行块数（用于观察压缩率）。

- 返回：运行块数。
#### `EwahBitmap::Clear`（方法）

```cpp
void Clear()
```

清空所有位。

## ASL/Collections/FenwickTree.h

#### `FenwickTree`（类型）

```cpp
class FenwickTree final {
```

树状数组（前缀和 / 单点更新）。

#### `FenwickTree::FenwickTree`（方法）

```cpp
explicit FenwickTree(SizeType size) : tree(size + 1u, 0u) , elementCount(size)
```

构造全零数组。

- 参数 `size`：元素个数。
#### `FenwickTree::FenwickTree`（方法）

```cpp
explicit FenwickTree(const List<Int64>& initialValues) : tree(initialValues.Count() + 1u, 0u) , elementCount(initialValues.Count())
```

由初值构造（n 次 O(log n) 插入）。

- 参数 `initialValues`：初值列表。
#### `FenwickTree::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数。

- 返回：个数。
#### `FenwickTree::Add`（方法）

```cpp
void Add(Int32 index, Int64 delta)
```

单点加 delta。

- 参数 `index`：下标（0 起）。
- 参数 `delta`：增量。
#### `FenwickTree::SetValue`（方法）

```cpp
void SetValue(Int32 index, Int64 value)
```

单点赋值（内部按差量更新）。

- 参数 `index`：下标。
- 参数 `value`：新值。
#### `FenwickTree::GetValue`（方法）

```cpp
Int64 GetValue(Int32 index) const
```

读单点值。

- 参数 `index`：下标。
- 返回：当前值。
#### `FenwickTree::PrefixSum`（方法）

```cpp
Int64 PrefixSum(Int32 end) const
```

前缀和 [0, end)（end == Size 返回总和；越界按总和截断）。

- 参数 `end`：排他上界。
- 返回：前缀和。
#### `FenwickTree::RangeSum`（方法）

```cpp
Int64 RangeSum(Int32 start, Int32 end) const
```

区间和 [start, end)。

- 参数 `start`：起点（含）。
- 参数 `end`：终点（排他）。
- 返回：区间和。
#### `FenwickTree::TotalSum`（方法）

```cpp
Int64 TotalSum() const
```

总和。

- 返回：全部元素之和。
#### `FenwickTree::LowerBound`（方法）

```cpp
Int32 LowerBound(Int64 target) const
```

最小下标（0 基）使闭前缀和 [0..index] >= target；target 超过总和返回 Size。

- 参数 `target`：目标累计值。
- 返回：下标。
#### `FenwickRangeAdd`（类型）

```cpp
class FenwickRangeAdd final {
```

区间加 + 区间和（双树状数组维护差分）。

- 说明：下标 0 起、区间闭；`AddRange(left, right, delta)` 与 `PrefixSum(index)`、 `RangeSum(left, right)` 都按闭区间解释。越界与逆序区间视为 no-op / 0。
#### `FenwickRangeAdd::FenwickRangeAdd`（方法）

```cpp
explicit FenwickRangeAdd(SizeType size) : first_(size + 2, 0) , second_(size + 2, 0) , size_(size)
```

构造长度为 size 的全零结构。

- 参数 `size`：元素个数。
#### `FenwickRangeAdd::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数。

- 返回：构造时的长度。
#### `FenwickRangeAdd::AddRange`（方法）

```cpp
void AddRange(SizeType left, SizeType right, Int64 delta) noexcept
```

闭区间 [left, right] 加 delta。

- 参数 `left`：左端点（含）。
- 参数 `right`：右端点（含）。
- 参数 `delta`：增量。
#### `FenwickRangeAdd::PrefixSum`（方法）

```cpp
Int64 PrefixSum(SizeType index) const noexcept
```

前缀和 [0, index]（闭区间，越界钳到末尾）。

- 参数 `index`：右端点（含）。
- 返回：前缀和。
#### `FenwickRangeAdd::RangeSum`（方法）

```cpp
Int64 RangeSum(SizeType left, SizeType right) const noexcept
```

闭区间 [left, right] 的和。

- 参数 `left`：左端点（含）。
- 参数 `right`：右端点（含）。
- 返回：区间和；逆序或越界返回 0。
## ASL/Collections/FibonacciHeap.h

#### `FibonacciHeap`（类型）

```cpp
class FibonacciHeap final {
```

斐波那契最小堆。

#### `FibonacciHeap::FibonacciHeap`（方法）

```cpp
FibonacciHeap()
```

构造空堆。

#### `FibonacciHeap::Insert`（方法）

```cpp
void Insert(Int64 key)
```

插入一个键。

- 参数 `key`：键值。
#### `FibonacciHeap::Minimum`（方法）

```cpp
bool Minimum(Int64& output) const
```

取最小键。

- 参数 `output`：输出。
- 返回：非空返回 true。
#### `FibonacciHeap::PopMin`（方法）

```cpp
bool PopMin(Int64& output)
```

弹出最小键。

- 参数 `output`：输出。
- 返回：非空返回 true。
#### `FibonacciHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

## ASL/Collections/FixedCapacityMap.h

#### `FixedCapacityMap`（类型）

```cpp
class FixedCapacityMap final {
```

定容零分配哈希表（开放寻址 + 线性探测）。

- 类型参数 `K`：键类型，需可默认构造。
- 类型参数 `V`：值类型，需可默认构造。
- 类型参数 `Capacity`：编译期容量。
- 类型参数 `Hash`：哈希函数。
- 类型参数 `Equal`：相等比较。
#### `FixedCapacityMap::KeyType`（别名）

```cpp
using KeyType = K
```

别名 `KeyType`：等价于声明中的目标类型。

#### `FixedCapacityMap::MappedType`（别名）

```cpp
using MappedType = V
```

别名 `MappedType`：等价于声明中的目标类型。

#### `FixedCapacityMap::HashType`（别名）

```cpp
using HashType = Hash
```

别名 `HashType`：等价于声明中的目标类型。

#### `FixedCapacityMap::EqualType`（别名）

```cpp
using EqualType = Equal
```

别名 `EqualType`：等价于声明中的目标类型。

#### `FixedCapacityMap::CapacityValue`（字段）

```cpp
static constexpr SizeType CapacityValue = Capacity
```

字段 `CapacityValue`：保存所属类型的状态。

#### `FixedCapacityMap::FixedCapacityMap`（方法）

```cpp
FixedCapacityMap()
```

构造 `FixedCapacityMap`：按参数初始化实例。

#### `FixedCapacityMap::FixedCapacityMap`（方法）

```cpp
explicit FixedCapacityMap(const Hash& hash, const Equal& equal = Equal()) : hasher(hash), equaller(equal)
```

构造 `FixedCapacityMap`：按参数初始化实例。

- 参数 `hash`：输入参数 `hash`。
- 参数 `equal`：输入参数 `equal`。
#### `FixedCapacityMap::CapacitySize`（方法）

```cpp
static constexpr SizeType CapacitySize() noexcept
```

函数 `CapacitySize`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedCapacityMap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedCapacityMap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedCapacityMap::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

函数 `IsFull`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedCapacityMap::LoadFactor`（方法）

```cpp
Float64 LoadFactor() const noexcept
```

有效负载率（0..1）。

#### `FixedCapacityMap::TombstoneCount`（方法）

```cpp
SizeType TombstoneCount() const noexcept
```

函数 `TombstoneCount`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedCapacityMap::Insert`（方法）

```cpp
bool Insert(const K& key, const V& value)
```

插入或覆盖；返回 true 表示新插入，false 表示覆盖或失败。

#### `FixedCapacityMap::Insert`（方法）

```cpp
bool Insert(K&& key, V&& value)
```

函数 `Insert`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `FixedCapacityMap::TryInsert`（方法）

```cpp
bool TryInsert(const K& key, const V& value)
```

仅在新键时插入；键已存在返回 false 且不覆盖。

#### `FixedCapacityMap::Contains`（方法）

```cpp
bool Contains(const K& key) const noexcept
```

函数 `Contains`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `FixedCapacityMap::TryGetValue`（方法）

```cpp
bool TryGetValue(const K& key, V& output) const
```

函数 `TryGetValue`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `FixedCapacityMap::TryGetValue`（方法）

```cpp
V* TryGetValue(const K& key)
```

函数 `TryGetValue`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `FixedCapacityMap::TryGetValue`（方法）

```cpp
const V* TryGetValue(const K& key) const
```

函数 `TryGetValue`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `FixedCapacityMap::At`（方法）

```cpp
V& At(const K& key)
```

带边界通道的读取：找不到抛 ArgumentOutOfRange。

#### `FixedCapacityMap::At`（方法）

```cpp
const V& At(const K& key) const
```

函数 `At`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `FixedCapacityMap::Remove`（方法）

```cpp
bool Remove(const K& key)
```

删除键；不存在返回 false。

#### `FixedCapacityMap::Clear`（方法）

```cpp
void Clear() noexcept
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `FixedCapacityMap::ForEach`（方法）

```cpp
void ForEach(Visitor&& visitor) const
```

按槽位顺序遍历有效条目（顺序未定义）。

## ASL/Collections/FlatMap.h

#### `FlatMapEntry`（类型）

```cpp
struct FlatMapEntry {
```

FlatMap 的键值对存储单元。

- 类型参数 `Key`：键类型。
- 类型参数 `Value`：值类型。
#### `FlatMapEntry::key`（字段）

```cpp
Key key
```

保存 `Key` 的状态；类型与取值范围见声明。

#### `FlatMapEntry::value`（字段）

```cpp
Value value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `FlatMapEntry::FlatMapEntry`（方法）

```cpp
FlatMapEntry()
```

构造默认键值对。

#### `FlatMapEntry::FlatMapEntry`（方法）

```cpp
FlatMapEntry(const Key& entryKey, const Value& entryValue) : key(entryKey) , value(entryValue)
```

用键与值构造。

- 参数 `entryKey`：键。
- 参数 `entryValue`：值。
#### `FlatMapEntry::FlatMapEntry`（方法）

```cpp
explicit FlatMapEntry(const Key& entryKey) : key(entryKey) , value()
```

用键构造（值默认初始化）。

- 参数 `entryKey`：键。
#### `FlatMap`（类型）

```cpp
class FlatMap {
```

类型 `FlatMap`：职责与用法见下列公开成员。

#### `FlatMap::Entry`（别名）

```cpp
using Entry = FlatMapEntry<Key, Value>
```

键值对类型。

#### `FlatMap::FlatMap`（方法）

```cpp
FlatMap()
```

构造空字典。

#### `FlatMap::FlatMap`（方法）

```cpp
explicit FlatMap(Compare comparer) : compare(comparer)
```

用比较器构造空字典。

- 参数 `comparer`：键比较器。
#### `FlatMap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键值对个数。

- 返回：个数。
#### `FlatMap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时返回 true。
#### `FlatMap::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前容量。

- 返回：容量。
#### `FlatMap::Reserve`（方法）

```cpp
void Reserve(SizeType capacity)
```

预留容量。

- 参数 `capacity`：期望容量。
#### `FlatMap::Clear`（方法）

```cpp
void Clear() noexcept
```

清空字典。

#### `FlatMap::ContainsKey`（方法）

```cpp
bool ContainsKey(const Key& key) const
```

是否含有指定键。

- 参数 `key`：待查键。
- 返回：存在时返回 true。
#### `FlatMap::LowerBound`（方法）

```cpp
SizeType LowerBound(const Key& key) const
```

第一个键不小于 key 的下标。

- 参数 `key`：待定位的键。
- 返回：下界下标。
#### `FlatMap::At`（方法）

```cpp
Value& At(const Key& key)
```

按键取值；找不到抛 KeyNotFoundException。

- 参数 `key`：待查键。
- 返回：值引用。
#### `FlatMap::At`（方法）

```cpp
const Value& At(const Key& key) const
```

按键取值（只读）；找不到抛 KeyNotFoundException。

- 参数 `key`：待查键。
- 返回：值常引用。
#### `FlatMap::TryGetValue`（方法）

```cpp
bool TryGetValue(const Key& key, Value& result) const
```

安全地按键取值。

- 参数 `key`：待查键。
- 参数 `result`：输出：取到的值。
- 返回：找到时返回 true。
#### `FlatMap::Find`（方法）

```cpp
const Entry* Find(const Key& key) const
```

按键查找键值对。

- 参数 `key`：待查键。
- 返回：键值对指针；不存在返回 nullptr。
#### `FlatMap::Find`（方法）

```cpp
Entry* Find(const Key& key)
```

按键查找键值对（可写版）。

- 参数 `key`：待查键。
- 返回：键值对指针；不存在返回 nullptr。
#### `FlatMap::InsertOrAssign`（方法）

```cpp
bool InsertOrAssign(const Key& key, const Value& value)
```

插入或覆盖（对应 boost::flat_map::insert_or_assign）。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新建条目时返回 true，覆盖已有条目时返回 false。
#### `FlatMap::TryAdd`（方法）

```cpp
bool TryAdd(const Key& key, const Value& value)
```

仅在键不存在时插入（对应 emplace/insert 语义）。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：插入成功返回 true。
#### `FlatMap::Remove`（方法）

```cpp
bool Remove(const Key& key)
```

删除指定键。

- 参数 `key`：待删除键。
- 返回：删除成功返回 true。
#### `FlatMap::operator`（方法）

```cpp
const Entry& operator[](SizeType index) const
```

按有序下标访问键值对。

- 参数 `index`：下标。
- 返回：键值对引用。
#### `FlatMap::operator`（方法）

```cpp
Entry& operator[](SizeType index)
```

按有序下标访问键值对（可写版）。

- 参数 `index`：下标。
- 返回：键值对引用。
#### `FlatMap::AsSpan`（方法）

```cpp
Span<const Entry> AsSpan() const noexcept
```

全部键值对的连续视图。

- 返回：键值对视图。
#### `FlatMap::Keys`（方法）

```cpp
List<Key> Keys() const
```

收集有序键列表。

- 返回：键列表。
#### `FlatMap::Values`（方法）

```cpp
List<Value> Values() const
```

按 key 顺序收集值列表。

- 返回：值列表。
## ASL/Collections/FlatSet.h

#### `FlatSet`（类型）

```cpp
class FlatSet {
```

类型 `FlatSet`：职责与用法见下列公开成员。

#### `FlatSet::FlatSet`（方法）

```cpp
FlatSet()
```

构造空集合。

#### `FlatSet::FlatSet`（方法）

```cpp
explicit FlatSet(Compare comparer) : compare(comparer)
```

用比较器构造空集合。

- 参数 `comparer`：排序比较器。
#### `FlatSet::FlatSet`（方法）

```cpp
FlatSet(std::initializer_list<T> values)
```

从初始化列表构造（自动排序去重）。

- 参数 `values`：初始元素。
#### `FlatSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：元素个数。
#### `FlatSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时返回 true。
#### `FlatSet::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前容量。

- 返回：容量。
#### `FlatSet::Reserve`（方法）

```cpp
void Reserve(SizeType capacity)
```

预留容量。

- 参数 `capacity`：期望容量。
#### `FlatSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空集合。

#### `FlatSet::LowerBound`（方法）

```cpp
SizeType LowerBound(const T& value) const
```

第一个不小于 value 的下标。

- 参数 `value`：待定位的值。
- 返回：下界下标。
#### `FlatSet::UpperBound`（方法）

```cpp
SizeType UpperBound(const T& value) const
```

第一个大于 value 的下标。

- 参数 `value`：待定位的值。
- 返回：上界下标。
#### `FlatSet::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

是否包含 value。

- 参数 `value`：待查值。
- 返回：存在时为 true。
#### `FlatSet::Find`（方法）

```cpp
const T* Find(const T& value) const
```

查找 value。

- 参数 `value`：待查值。
- 返回：元素指针；不存在返回 nullptr。
#### `FlatSet::Find`（方法）

```cpp
T* Find(const T& value)
```

查找 value（可写版）。

- 参数 `value`：待查值。
- 返回：元素指针；不存在返回 nullptr。
#### `FlatSet::Add`（方法）

```cpp
bool Add(const T& value)
```

插入元素；已存在时不插入。

- 参数 `value`：待插入值。
- 返回：确实插入时返回 true。
#### `FlatSet::Insert`（方法）

```cpp
bool Insert(const T& value)
```

Insert 是 Add 的 Boost 命名别名。

- 参数 `value`：待插入值。
- 返回：确实插入时返回 true。
#### `FlatSet::Remove`（方法）

```cpp
bool Remove(const T& value)
```

删除元素。

- 参数 `value`：待删除值。
- 返回：确实删除时返回 true。
#### `FlatSet::AsSpan`（方法）

```cpp
Span<const T> AsSpan() const noexcept
```

只读连续视图。

- 返回：元素视图。
#### `FlatSet::AsSpan`（方法）

```cpp
Span<T> AsSpan() noexcept
```

可写连续视图（注意不要破坏排序）。

- 返回：元素视图。
#### `FlatSet::Begin`（方法）

```cpp
const T* Begin() const noexcept
```

起始迭代器。

- 返回：起始指针。
#### `FlatSet::End`（方法）

```cpp
const T* End() const noexcept
```

结束迭代器。

- 返回：尾后指针。
#### `FlatSet::operator`（方法）

```cpp
const T& operator[](SizeType index) const
```

按有序下标访问。

- 参数 `index`：下标。
- 返回：元素引用。
#### `FlatSet::UnionWith`（方法）

```cpp
void UnionWith(const FlatSet& other)
```

并集赋值（线性归并）。

- 参数 `other`：另一个集合。
#### `FlatSet::IntersectWith`（方法）

```cpp
void IntersectWith(const FlatSet& other)
```

交集赋值（线性归并）。

- 参数 `other`：另一个集合。
#### `FlatSet::ExceptWith`（方法）

```cpp
void ExceptWith(const FlatSet& other)
```

差集赋值（线性归并）。

- 参数 `other`：另一个集合。
#### `FlatSet::SymmetricExceptWith`（方法）

```cpp
void SymmetricExceptWith(const FlatSet& other)
```

对称差集赋值（线性归并）。

- 参数 `other`：另一个集合。
#### `FlatSet::IsSubsetOf`（方法）

```cpp
bool IsSubsetOf(const FlatSet& other) const
```

是否为 other 的子集。

- 参数 `other`：被比较集合。
- 返回：是子集时返回 true。
#### `FlatSet::IsSupersetOf`（方法）

```cpp
bool IsSupersetOf(const FlatSet& other) const
```

是否为 other 的超集。

- 参数 `other`：被比较集合。
- 返回：是超集时返回 true。
#### `FlatSet::Overlaps`（方法）

```cpp
bool Overlaps(const FlatSet& other) const
```

是否与 other 至少有一个公共元素。

- 参数 `other`：被比较集合。
- 返回：有交集时返回 true。
#### `FlatSet::operator`（方法）

```cpp
bool operator==(const FlatSet& other) const
```

元素序列相等比较。

- 参数 `other`：被比较集合。
- 返回：相等时返回 true。
#### `FlatSet::operator`（方法）

```cpp
bool operator!=(const FlatSet& other) const
```

元素序列不等比较。

- 参数 `other`：被比较集合。
- 返回：不等时返回 true。
## ASL/Collections/FlatSetKernels.h

#### `FlatSetKernels`（类型）

```cpp
class FlatSetKernels final {
```

有序扁平集合二分操作内核内核。

#### `FlatSetKernels::FlatSetKernels`（方法）

```cpp
FlatSetKernels()
```

静态类，禁止实例化。

#### `FlatSetKernels::Contains`（方法）

```cpp
static bool Contains(const Int32* data, SizeType length, Int32 value) noexcept
```

二分查找有序数组。

- 参数 `data`：升序数组。
- 参数 `length`：元素个数。
- 参数 `value`：目标值。
- 返回：存在返回 true。
#### `FlatSetKernels::Insert`（方法）

```cpp
static bool Insert(Int32* data, SizeType& length, SizeType capacity, Int32 value) noexcept
```

向有序唯一数组插入元素。

- 参数 `data`：升序数组。
- 参数 `length`：输入输出元素数。
- 参数 `capacity`：数组容量。
- 参数 `value`：待插入值。
- 返回：插入成功返回 true，重复或满返回 false。
#### `FlatSetKernels::Erase`（方法）

```cpp
static bool Erase(Int32* data, SizeType& length, Int32 value) noexcept
```

从有序数组删除元素。

- 参数 `data`：升序数组。
- 参数 `length`：输入输出元素数。
- 参数 `value`：待删除值。
- 返回：删除成功返回 true。
#### `FlatSetKernels::IntersectCount`（方法）

```cpp
static SizeType IntersectCount(const Int32* a, SizeType na, const Int32* b, SizeType nb) noexcept
```

双指针统计两个有序集合交集大小。

- 参数 `a`：第一组升序数组。
- 参数 `na`：第一组长度。
- 参数 `b`：第二组升序数组。
- 参数 `nb`：第二组长度。
- 返回：交集元素个数。
## ASL/Collections/FlattenIndex.h

#### `FlattenIndex`（类型）

```cpp
class FlattenIndex final {
```

二维下标扁平化工具。

#### `FlattenIndex::FlattenIndex`（方法）

```cpp
FlattenIndex()
```

静态类，禁止实例化。

#### `FlattenIndex::ToLinear`（方法）

```cpp
static SizeType ToLinear(SizeType row, SizeType col, SizeType cols)
```

将二维行列下标转换为行主序一维下标。

- 参数 `row`：行下标（从 0 开始）。
- 参数 `col`：列下标（从 0 开始）。
- 参数 `cols`：每行列数。
- 返回：一维下标；cols 为 0 时返回 InvalidIndex。
#### `FlattenIndex::ToRowCol`（方法）

```cpp
static bool ToRowCol(SizeType linear, SizeType cols, SizeType& row, SizeType& col)
```

将行主序一维下标还原为行列下标。

- 参数 `linear`：一维下标。
- 参数 `cols`：每行列数。
- 参数 `row`：输出行下标。
- 参数 `col`：输出列下标。
- 返回：cols 为 0 时返回 false。
## ASL/Collections/ForwardLinkedList.h

#### `ForwardLinkedList`（类型）

```cpp
class ForwardLinkedList {
```

类型 `ForwardLinkedList`：职责与用法见下列公开成员。

#### `ForwardLinkedList::ForwardIterator`（类型）

```cpp
class ForwardIterator {
```

类型 `ForwardIterator`：职责与用法见下列公开成员。

#### `ForwardLinkedList::ForwardIterator::NodeType`（别名）

```cpp
using NodeType = std::conditional_t<IsConst, const Node, Node>
```

别名 `NodeType`：等价于声明中的目标类型。

#### `ForwardLinkedList::ForwardIterator::value_type`（别名）

```cpp
using value_type = std::conditional_t<IsConst, const T, T>
```

别名 `value_type`：等价于声明中的目标类型。

#### `ForwardLinkedList::ForwardIterator::reference`（别名）

```cpp
using reference = value_type&
```

别名 `reference`：等价于声明中的目标类型。

#### `ForwardLinkedList::ForwardIterator::pointer`（别名）

```cpp
using pointer = value_type*
```

别名 `pointer`：等价于声明中的目标类型。

#### `ForwardLinkedList::ForwardIterator::iterator_category`（别名）

```cpp
using iterator_category = std::forward_iterator_tag
```

别名 `iterator_category`：等价于声明中的目标类型。

#### `ForwardLinkedList::ForwardIterator::difference_type`（别名）

```cpp
using difference_type = std::ptrdiff_t
```

别名 `difference_type`：等价于声明中的目标类型。

#### `ForwardLinkedList::ForwardIterator::ForwardIterator`（方法）

```cpp
ForwardIterator() noexcept : current(nullptr)
```

构造空迭代器。

#### `ForwardLinkedList::ForwardIterator::ForwardIterator`（方法）

```cpp
ForwardIterator(const ForwardIterator<OtherConst>& other) noexcept : current(other.current)
```

约束：仅允许从非常量迭代器构造常量迭代器。

- 参数 `other`：源迭代器。
#### `ForwardLinkedList::ForwardIterator::operator`（方法）

```cpp
reference operator*() const noexcept
```

解引用。

- 返回：元素引用。
#### `ForwardLinkedList::ForwardIterator::operator`（方法）

```cpp
pointer operator->() const noexcept
```

成员访问。

- 返回：元素指针。
#### `ForwardLinkedList::ForwardIterator::operator`（方法）

```cpp
ForwardIterator& operator++() noexcept
```

前移一格。

- 返回：自身引用。
#### `ForwardLinkedList::ForwardIterator::operator`（方法）

```cpp
ForwardIterator operator++(int) noexcept
```

前移一格（后置）。

- 返回：移动前的迭代器。
#### `ForwardLinkedList::ForwardIterator::operator`（方法）

```cpp
bool operator==(const ForwardIterator& other) const noexcept
```

相等比较。

- 参数 `other`：另一个迭代器。
- 返回：指向同一节点时为 true。
#### `ForwardLinkedList::ForwardIterator::operator`（方法）

```cpp
bool operator!=(const ForwardIterator& other) const noexcept
```

不等比较。

- 参数 `other`：另一个迭代器。
- 返回：指向不同节点时为 true。
#### `ForwardLinkedList::Iterator`（别名）

```cpp
using Iterator = ForwardIterator<false>
```

别名 `Iterator`：等价于声明中的目标类型。

#### `ForwardLinkedList::ConstIterator`（别名）

```cpp
using ConstIterator = ForwardIterator<true>
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `ForwardLinkedList::ForwardLinkedList`（方法）

```cpp
ForwardLinkedList() noexcept : head(nullptr) , tail(nullptr) , elementCount(0)
```

构造空链表。

#### `ForwardLinkedList::ForwardLinkedList`（方法）

```cpp
ForwardLinkedList(std::initializer_list<T> init) : head(nullptr) , tail(nullptr) , elementCount(0)
```

从初始化列表构造。

- 参数 `init`：初始元素。
#### `ForwardLinkedList::ForwardLinkedList`（方法）

```cpp
explicit ForwardLinkedList(SizeType count, const T& value = T()) : head(nullptr) , tail(nullptr) , elementCount(0)
```

构造包含 count 个 value 副本的链表。

- 参数 `count`：元素个数。
- 参数 `value`：填充值。
#### `ForwardLinkedList::ForwardLinkedList`（方法）

```cpp
ForwardLinkedList(const ForwardLinkedList& other) : head(nullptr) , tail(nullptr) , elementCount(0)
```

拷贝构造。

- 参数 `other`：源链表。
#### `ForwardLinkedList::ForwardLinkedList`（方法）

```cpp
ForwardLinkedList(ForwardLinkedList&& other) noexcept : head(other.head) , tail(other.tail) , elementCount(other.elementCount)
```

移动构造（O(1)，源链表置空）。

- 参数 `other`：源链表。
#### `ForwardLinkedList::~ForwardLinkedList`（方法）

```cpp
~ForwardLinkedList() noexcept
```

析构并释放所有节点。

#### `ForwardLinkedList::operator`（方法）

```cpp
ForwardLinkedList& operator=(const ForwardLinkedList& other)
```

拷贝赋值。

- 参数 `other`：源链表。
- 返回：自身引用。
#### `ForwardLinkedList::operator`（方法）

```cpp
ForwardLinkedList& operator=(ForwardLinkedList&& other) noexcept
```

移动赋值（O(1)）。

- 参数 `other`：源链表。
- 返回：自身引用。
#### `ForwardLinkedList::operator`（方法）

```cpp
ForwardLinkedList& operator=(std::initializer_list<T> init)
```

从初始化列表赋值。

- 参数 `init`：初始元素。
- 返回：自身引用。
#### `ForwardLinkedList::Front`（方法）

```cpp
T& Front() noexcept
```

首元素。

- 返回：元素引用。
#### `ForwardLinkedList::Front`（方法）

```cpp
const T& Front() const noexcept
```

首元素（只读）。

- 返回：元素引用。
#### `ForwardLinkedList::Back`（方法）

```cpp
T& Back() noexcept
```

尾元素。

- 返回：元素引用。
#### `ForwardLinkedList::Back`（方法）

```cpp
const T& Back() const noexcept
```

尾元素（只读）。

- 返回：元素引用。
#### `ForwardLinkedList::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：元素个数。
#### `ForwardLinkedList::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时 true。
#### `ForwardLinkedList::PushFront`（方法）

```cpp
void PushFront(const T& value)
```

头插（拷贝，O(1)）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::PushFront`（方法）

```cpp
void PushFront(T&& value)
```

头插（移动，O(1)）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

尾插（拷贝，O(1)）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

尾插（移动，O(1)）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::PopFront`（方法）

```cpp
void PopFront() noexcept
```

删除首元素（O(1)）；空链表为空操作。

#### `ForwardLinkedList::PopBack`（方法）

```cpp
void PopBack() noexcept
```

删除尾元素。单链表需要 O(n) 找尾前驱；空链表为空操作。

#### `ForwardLinkedList::AddFirst`（方法）

```cpp
void AddFirst(const T& value)
```

头插（.NET AddFirst 别名）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::AddFirst`（方法）

```cpp
void AddFirst(T&& value)
```

头插（.NET AddFirst 别名，移动版）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::AddLast`（方法）

```cpp
void AddLast(const T& value)
```

尾插（.NET AddLast 别名）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::AddLast`（方法）

```cpp
void AddLast(T&& value)
```

尾插（.NET AddLast 别名，移动版）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::Add`（方法）

```cpp
void Add(const T& value)
```

尾插（.NET List 风格别名）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::Add`（方法）

```cpp
void Add(T&& value)
```

尾插（.NET List 风格别名，移动版）。

- 参数 `value`：元素值。
#### `ForwardLinkedList::RemoveFirst`（方法）

```cpp
void RemoveFirst()
```

删除首元素（.NET RemoveFirst 别名）。

#### `ForwardLinkedList::RemoveLast`（方法）

```cpp
void RemoveLast()
```

删除尾元素（.NET RemoveLast 别名，O(n)）。

#### `ForwardLinkedList::InsertAfter`（方法）

```cpp
Iterator InsertAfter(ConstIterator pos, T&& value)
```

把元素插到 pos 之后（O(1)，移动版）。

- 参数 `pos`：前驱位置，不能是 End()。
- 参数 `value`：元素值。
- 返回：指向新元素的迭代器。
#### `ForwardLinkedList::InsertAfter`（方法）

```cpp
Iterator InsertAfter(ConstIterator pos, const T& value)
```

把元素插到 pos 之后（O(1)，拷贝版）。

- 参数 `pos`：前驱位置，不能是 End()。
- 参数 `value`：元素值。
- 返回：指向新元素的迭代器。
#### `ForwardLinkedList::EraseAfter`（方法）

```cpp
Iterator EraseAfter(ConstIterator pos)
```

删除 pos 之后的元素（O(1)）。

- 参数 `pos`：前驱位置，其之后必须存在元素。
- 返回：指向被删元素原后继的迭代器。
#### `ForwardLinkedList::Insert`（方法）

```cpp
void Insert(SizeType index, const T& value)
```

在下标 index 处插入（拷贝版）。index == Count() 等价尾插。

- 参数 `index`：插入位置（0..Count()）。
- 参数 `value`：元素值。
#### `ForwardLinkedList::Insert`（方法）

```cpp
void Insert(SizeType index, T&& value)
```

在下标 index 处插入（移动版）。index == Count() 等价尾插。

- 参数 `index`：插入位置（0..Count()）。
- 参数 `value`：元素值。
#### `ForwardLinkedList::InsertRange`（方法）

```cpp
void InsertRange(SizeType index, const T* values, SizeType count)
```

从下标 index 起连续插入 count 个元素。

- 参数 `index`：起始插入位置（0..Count()）。
- 参数 `values`：元素数组。
- 参数 `count`：元素个数。
#### `ForwardLinkedList::Erase`（方法）

```cpp
void Erase(SizeType index)
```

删除下标 index 处的元素。

- 参数 `index`：元素下标。
#### `ForwardLinkedList::EraseRange`（方法）

```cpp
void EraseRange(SizeType index, SizeType count)
```

删除 [index, index + count) 范围内的元素。

- 参数 `index`：起始下标。
- 参数 `count`：最多删除的元素个数；超出末尾时自动截断。
#### `ForwardLinkedList::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

删除下标 index 处的元素（.NET 风格别名）。

- 参数 `index`：元素下标。
#### `ForwardLinkedList::Remove`（方法）

```cpp
SizeType Remove(const T& value)
```

删除所有等于 value 的元素，返回删除个数。

- 参数 `value`：目标值。
- 返回：删除的元素个数。
#### `ForwardLinkedList::RemoveIf`（方法）

```cpp
SizeType RemoveIf(Predicate predicate)
```

删除满足谓词的元素，返回删除个数。

- 参数 `predicate`：一元谓词。
- 返回：删除的元素个数。
#### `ForwardLinkedList::Unique`（方法）

```cpp
SizeType Unique()
```

删除相邻重复元素（保留每组第一个），返回删除个数。

- 返回：删除的元素个数。
#### `ForwardLinkedList::Reverse`（方法）

```cpp
void Reverse() noexcept
```

原地反转（O(n)，指针反向）。

#### `ForwardLinkedList::Sort`（方法）

```cpp
void Sort(Compare compare)
```

稳定排序（自底向上归并，O(n log n)，不递归）。

- 参数 `compare`：严格弱序比较器。
#### `ForwardLinkedList::Sort`（方法）

```cpp
void Sort()
```

稳定排序（默认小于比较）。

#### `ForwardLinkedList::Merge`（方法）

```cpp
void Merge(ForwardLinkedList& other, Compare compare)
```

把 other 按序并入本链表（节点直接搬移，other 变空）。

- 参数 `other`：源链表；两链表都必须已按 compare 有序。
- 参数 `compare`：严格弱序比较器。
#### `ForwardLinkedList::Merge`（方法）

```cpp
void Merge(ForwardLinkedList& other)
```

把 other 按序并入本链表（默认小于比较）。

- 参数 `other`：源链表。
#### `ForwardLinkedList::SpliceAfter`（方法）

```cpp
void SpliceAfter(ConstIterator pos, ForwardLinkedList& other)
```

把 other 的全部节点搬到 pos 之后（O(1)，other 变空）。

- 参数 `pos`：前驱位置，不能是 End()。
- 参数 `other`：源链表；不能是自身。
#### `ForwardLinkedList::Clear`（方法）

```cpp
void Clear() noexcept
```

清空并释放所有节点。

#### `ForwardLinkedList::Swap`（方法）

```cpp
void Swap(ForwardLinkedList& other) noexcept
```

与 another 交换内部状态（O(1)）。

- 参数 `other`：目标链表。
#### `ForwardLinkedList::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

首迭代器。

- 返回：指向首元素的迭代器。
#### `ForwardLinkedList::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

首迭代器（只读）。

- 返回：指向首元素的常量迭代器。
#### `ForwardLinkedList::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

首迭代器（只读，显式版本）。

- 返回：指向首元素的常量迭代器。
#### `ForwardLinkedList::End`（方法）

```cpp
Iterator End() noexcept
```

尾后迭代器。

- 返回：End 哨兵。
#### `ForwardLinkedList::End`（方法）

```cpp
ConstIterator End() const noexcept
```

尾后迭代器（只读）。

- 返回：End 哨兵。
#### `ForwardLinkedList::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

尾后迭代器（只读，显式版本）。

- 返回：End 哨兵。
## ASL/Collections/FreeIndexPool.h

#### `FreeIndexPool`（类型）

```cpp
class FreeIndexPool final {
```

定容整数索引分配池。

#### `FreeIndexPool::FreeIndexPool`（方法）

```cpp
FreeIndexPool()
```

构造空池。

#### `FreeIndexPool::Initialize`（方法）

```cpp
void Initialize(SizeType capacity)
```

初始化并重置全部索引为空闲。

- 参数 `capacity`：索引总数。
#### `FreeIndexPool::Allocate`（方法）

```cpp
Int32 Allocate()
```

分配一个空闲索引。

- 返回：索引；池满返回 -1。
#### `FreeIndexPool::Release`（方法）

```cpp
bool Release(Int32 index)
```

释放已分配索引。

- 参数 `index`：索引。
- 返回：成功释放返回 true；未分配或越界返回 false。
#### `FreeIndexPool::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

总容量。

- 返回：索引总数。
#### `FreeIndexPool::Used`（方法）

```cpp
SizeType Used() const noexcept
```

已分配数量。

- 返回：使用中索引数。
#### `FreeIndexPool::Free`（方法）

```cpp
SizeType Free() const noexcept
```

空闲数量。

- 返回：可分配索引数。
## ASL/Collections/FreeSlotBitset.h

#### `FreeSlotBitset`（类型）

```cpp
class FreeSlotBitset final {
```

位图空闲槽分配工具。

#### `FreeSlotBitset::FreeSlotBitset`（方法）

```cpp
FreeSlotBitset()
```

静态类，禁止实例化。

#### `FreeSlotBitset::Acquire`（方法）

```cpp
static bool Acquire(UInt8* bits, SizeType bitCount, SizeType& index)
```

在位图中查找首个空闲位并置位，返回槽位下标。

- 参数 `bits`：位图字节数组，长度至少为 (bitCount + 7) / 8。
- 参数 `bitCount`：总位数。
- 参数 `index`：输出分配到的位下标。
- 返回：存在空闲位返回 true。
#### `FreeSlotBitset::Release`（方法）

```cpp
static bool Release(UInt8* bits, SizeType bitCount, SizeType index)
```

释放位图中指定槽位。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：总位数。
- 参数 `index`：待释放的位下标。
- 返回：下标合法且原为占用状态返回 true。
## ASL/Collections/GapBuffer.h

#### `GapBuffer`（类型）

```cpp
class GapBuffer final {
```

间隙缓冲：在光标附近编辑的 O(1) 摊还序列。

- 类型参数 `T`：元素类型。
#### `GapBuffer::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `GapBuffer::DefaultGap`（字段）

```cpp
static constexpr SizeType DefaultGap = 32
```

字段 `DefaultGap`：保存所属类型的状态。

#### `GapBuffer::GapBuffer`（方法）

```cpp
GapBuffer()
```

构造 `GapBuffer`：按参数初始化实例。

#### `GapBuffer::GapBuffer`（方法）

```cpp
GapBuffer(const T* source, SizeType count)
```

构造并用已有序列初始化，光标置于末尾。

#### `GapBuffer::Assign`（方法）

```cpp
void Assign(const T* source, SizeType count)
```

重建内容，光标置于末尾。

#### `GapBuffer::Reserve`（方法）

```cpp
void Reserve(SizeType logicalCapacity)
```

预留下标容量（含间隙），避免反复扩容。

#### `GapBuffer::Count`（方法）

```cpp
SizeType Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `GapBuffer::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `GapBuffer::Cursor`（方法）

```cpp
SizeType Cursor() const noexcept
```

函数 `Cursor`：按参数完成对应操作。

- 返回：操作结果。
#### `GapBuffer::GapLength`（方法）

```cpp
SizeType GapLength() const noexcept
```

函数 `GapLength`：按参数完成对应操作。

- 返回：操作结果。
#### `GapBuffer::SetCursor`（方法）

```cpp
void SetCursor(SizeType position)
```

移动光标；只有跨越间隙时才搬数据。

#### `GapBuffer::Insert`（方法）

```cpp
void Insert(const T* source, SizeType count)
```

在光标处插入一段数据，光标前移到插入内容之后。

#### `GapBuffer::Insert`（方法）

```cpp
void Insert(const T& value)
```

在光标处插入单个元素。

#### `GapBuffer::Delete`（方法）

```cpp
SizeType Delete(SizeType count) noexcept
```

删除光标右侧至多 count 个元素（光标不动）。

- 返回：实际删除的个数。
#### `GapBuffer::Backspace`（方法）

```cpp
SizeType Backspace(SizeType count) noexcept
```

删除光标左侧至多 count 个元素（光标回退）。

- 返回：实际删除的个数。
#### `GapBuffer::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

无边界检查的逻辑下标访问。

#### `GapBuffer::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `GapBuffer::At`（方法）

```cpp
T& At(SizeType index)
```

带边界检查的逻辑下标访问。

#### `GapBuffer::CopyTo`（方法）

```cpp
SizeType CopyTo(T* destination, SizeType capacity) const
```

按逻辑顺序拷贝到目标；返回写入个数，容量不足时返回 0。

#### `GapBuffer::ToList`（方法）

```cpp
List<T> ToList() const
```

按逻辑顺序导出为 ASL 序列容器（主接口）。

#### `GapBuffer::ForEach`（方法）

```cpp
void ForEach(Visitor&& visitor) const
```

按逻辑顺序遍历。

#### `GapBuffer::ToString`（方法）

```cpp
String ToString() const requires (std::is_same_v<U, T> && std::is_same_v<T, char>) { String result; const SizeType count = Count(); result.Reserve(count); const T* data = buffer.Data(); if (gapStart > 0) { result.Append(data, gapStart); } if (count > gapStart) { result.Append(data + gapEnd, count...
```

字符缓冲的文本导出（仅 T = char 可用）。

#### `GapBuffer::Swap`（方法）

```cpp
void Swap(GapBuffer& other) noexcept
```

函数 `Swap`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Swap`（方法）

```cpp
void Swap(GapBuffer<T>& left, GapBuffer<T>& right) noexcept
```

函数 `Swap`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
## ASL/Collections/GapBufferBatch.h

#### `GapBufferBatch`（类型）

```cpp
class GapBufferBatch final {
```

GapBuffer 批量编辑工具。

- 类型参数 `T`：元素类型。
#### `GapBufferBatch::GapBufferBatch`（方法）

```cpp
GapBufferBatch()
```

静态类，禁止实例化。

#### `GapBufferBatch::Insert`（方法）

```cpp
static void Insert(GapBuffer<T>& buffer, SizeType position, const T* data, SizeType count)
```

在指定位置插入一段元素。

- 参数 `buffer`：目标缓冲。
- 参数 `position`：逻辑下标。
- 参数 `data`：源数据（count 非零时不可为空）。
- 参数 `count`：元素个数。
#### `GapBufferBatch::Delete`（方法）

```cpp
static SizeType Delete(GapBuffer<T>& buffer, SizeType position, SizeType count)
```

删除指定位置起的一段元素。

- 参数 `buffer`：目标缓冲。
- 参数 `position`：逻辑下标。
- 参数 `count`：希望删除的元素个数。
- 返回：实际删除的元素个数。
#### `GapBufferBatch::Replace`（方法）

```cpp
static SizeType Replace(GapBuffer<T>& buffer, SizeType position, SizeType removeCount, const T* data, SizeType count)
```

用一段元素替换指定区间。

- 参数 `buffer`：目标缓冲。
- 参数 `position`：起始逻辑下标。
- 参数 `removeCount`：要删除的元素个数。
- 参数 `data`：新数据（count 非零时不可为空）。
- 参数 `count`：新数据元素个数。
- 返回：实际删除的元素个数。
#### `GapBufferBatch::FindChar`（方法）

```cpp
static SizeType FindChar(const GapBuffer<T>& buffer, T value, SizeType start = 0)
```

查找单个元素的首次出现。

- 参数 `buffer`：缓冲。
- 参数 `value`：目标元素。
- 参数 `start`：起始逻辑下标。
- 返回：下标；未找到返回 InvalidIndex。
#### `GapBufferBatch::Find`（方法）

```cpp
static SizeType Find(const GapBuffer<T>& buffer, const T* pattern, SizeType count, SizeType start = 0)
```

查找一段序列的首次出现。

- 参数 `buffer`：缓冲。
- 参数 `pattern`：模式数据。
- 参数 `count`：模式长度。
- 参数 `start`：起始逻辑下标。
- 返回：起始下标；未找到返回 InvalidIndex。
#### `GapBufferBatch::Count`（方法）

```cpp
static SizeType Count(const GapBuffer<T>& buffer, T value)
```

统计某元素出现次数。

- 参数 `buffer`：缓冲。
- 参数 `value`：目标元素。
- 返回：次数。
## ASL/Collections/HashSet.h

#### `HashSet`（类型）

```cpp
class HashSet {
```

类型 `HashSet`：职责与用法见下列公开成员。

#### `HashSet::KeyType`（别名）

```cpp
using KeyType = T
```

别名 `KeyType`：等价于声明中的目标类型。

#### `HashSet::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `HashSet::HasherType`（别名）

```cpp
using HasherType = Hasher
```

别名 `HasherType`：等价于声明中的目标类型。

#### `HashSet::EqualType`（别名）

```cpp
using EqualType = Equal
```

别名 `EqualType`：等价于声明中的目标类型。

#### `HashSet::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `HashSet::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `HashSet::Iterator`（别名）

```cpp
using Iterator = typename TableType::Iterator
```

别名 `Iterator`：等价于声明中的目标类型。

#### `HashSet::ConstIterator`（别名）

```cpp
using ConstIterator = typename TableType::ConstIterator
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `HashSet::SelfType`（别名）

```cpp
using SelfType = HashSet<T, Hasher, Equal, Allocator>
```

别名 `SelfType`：等价于声明中的目标类型。

#### `HashSet::HashSet`（方法）

```cpp
HashSet()
```

提供 `HashSet` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::HashSet`（方法）

```cpp
explicit HashSet(SizeType initialCapacity) : table(initialCapacity)
```

提供 `HashSet` 相关的功能；具体语义见实现。

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::HashSet`（方法）

```cpp
HashSet(std::initializer_list<T> init)
```

提供 `HashSet` 相关的功能；具体语义见实现。

- 参数 `init`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `HashSet::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `HashSet::LoadFactor`（方法）

```cpp
double LoadFactor() const noexcept
```

执行 `LoadFactor` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

提供 `Reserve` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Insert`（方法）

```cpp
Pair<Iterator, bool> Insert(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Insert`（方法）

```cpp
Pair<Iterator, bool> Insert(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Add`（方法）

```cpp
bool Add(const T& value)
```

对应 HashSet.Add：返回是否真的插入了

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Add`（方法）

```cpp
bool Add(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Remove`（方法）

```cpp
bool Remove(const T& value)
```

对应 HashSet.Remove

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Emplace`（方法）

```cpp
Pair<Iterator, bool> Emplace(Args&&... args)
```

提供 `Emplace` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Erase`（方法）

```cpp
SizeType Erase(const T& value)
```

移除 `Erase` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Erase`（方法）

```cpp
Iterator Erase(Iterator position)
```

移除 `Erase` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Swap`（方法）

```cpp
void Swap(HashSet& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashSet::Find`（方法）

```cpp
Iterator Find(const T& value)
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HashSet::Find`（方法）

```cpp
ConstIterator Find(const T& value) const
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HashSet::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::Contains`（方法）

```cpp
bool Contains(const Arg& value) const
```

异构包含判断（字符串视图/字面量，零分配）。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `HashSet::operator`（方法）

```cpp
bool operator==(const HashSet& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `HashSet::operator`（方法）

```cpp
bool operator!=(const HashSet& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `HashSet::UnionWith`（方法）

```cpp
void UnionWith(const SelfType& other)
```

对应 UnionWith：并入 other 的全部元素。

- 参数 `other`：另一个集合。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::IntersectWith`（方法）

```cpp
void IntersectWith(const SelfType& other)
```

对应 IntersectWith：只保留同时出现在 other 里的元素。

- 参数 `other`：另一个集合。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::ExceptWith`（方法）

```cpp
void ExceptWith(const SelfType& other)
```

对应 ExceptWith：移除出现在 other 里的元素。

- 参数 `other`：另一个集合。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::SymmetricExceptWith`（方法）

```cpp
void SymmetricExceptWith(const SelfType& other)
```

对应 SymmetricExceptWith：只保留恰好出现在一边的元素。

- 参数 `other`：另一个集合。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HashSet::IsSubsetOf`（方法）

```cpp
bool IsSubsetOf(const SelfType& other) const
```

对应 IsSubsetOf：本集合的每个元素都在 other 里。

- 参数 `other`：另一个集合。
- 返回：是子集时为 true。
#### `HashSet::IsProperSubsetOf`（方法）

```cpp
bool IsProperSubsetOf(const SelfType& other) const
```

对应 IsProperSubsetOf：真子集（是子集且元素更少）。

- 参数 `other`：另一个集合。
- 返回：是真子集时为 true。
#### `HashSet::IsSupersetOf`（方法）

```cpp
bool IsSupersetOf(const SelfType& other) const
```

对应 IsSupersetOf：other 的每个元素都在本集合里。

- 参数 `other`：另一个集合。
- 返回：是超集时为 true。
#### `HashSet::IsProperSupersetOf`（方法）

```cpp
bool IsProperSupersetOf(const SelfType& other) const
```

对应 IsProperSupersetOf：真超集（是超集且元素更多）。

- 参数 `other`：另一个集合。
- 返回：是真超集时为 true。
#### `HashSet::Overlaps`（方法）

```cpp
bool Overlaps(const SelfType& other) const
```

对应 Overlaps：两个集合有公共元素。

- 参数 `other`：另一个集合。
- 返回：有交集时为 true。
#### `HashSet::SetEquals`（方法）

```cpp
bool SetEquals(const SelfType& other) const
```

对应 SetEquals：两个集合元素完全相同。

- 参数 `other`：另一个集合。
- 返回：相等时为 true。
#### `Swap`（方法）

```cpp
inline void Swap(HashSet<T, Hasher, Equal, Allocator>& lhs, HashSet<T, Hasher, Equal, Allocator>& rhs) noexcept
```

函数 `Swap`：按参数完成对应操作。

- 参数 `lhs`：输入参数 `lhs`。
- 参数 `rhs`：输入参数 `rhs`。
- 返回：操作结果。
## ASL/Collections/HeapsAndQueues.h

#### `MinMaxHeap`（类型）

```cpp
class MinMaxHeap final {
```

最小最大堆（有序向量实现）。

#### `MinMaxHeap::MinMaxHeap`（方法）

```cpp
MinMaxHeap()
```

构造空堆。

#### `MinMaxHeap::Insert`（方法）

```cpp
void Insert(Int64 key)
```

插入一个键。

- 参数 `key`：键值。
#### `MinMaxHeap::Minimum`（方法）

```cpp
bool Minimum(Int64& output) const
```

取最小。

- 参数 `output`：输出。
- 返回：非空返回 true。
#### `MinMaxHeap::Maximum`（方法）

```cpp
bool Maximum(Int64& output) const
```

取最大。

- 参数 `output`：输出。
- 返回：非空返回 true。
#### `MinMaxHeap::PopMin`（方法）

```cpp
bool PopMin(Int64& output)
```

弹出最小。

- 参数 `output`：输出。
- 返回：非空返回 true。
#### `MinMaxHeap::PopMax`（方法）

```cpp
bool PopMax(Int64& output)
```

弹出最大。

- 参数 `output`：输出。
- 返回：非空返回 true。
#### `MinMaxHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

#### `BoundedQueue`（类型）

```cpp
class BoundedQueue final {
```

有界 FIFO 队列。

#### `BoundedQueue::BoundedQueue`（方法）

```cpp
explicit BoundedQueue(SizeType capacity) : buffer_(capacity < 1 ? 1 : capacity, 0) , capacity_(capacity < 1 ? 1 : capacity)
```

构造队列。

- 参数 `capacity`：容量。
#### `BoundedQueue::Push`（方法）

```cpp
bool Push(Int64 value)
```

入队。

- 参数 `value`：值。
- 返回：成功返回 true；满返回 false。
#### `BoundedQueue::Pop`（方法）

```cpp
bool Pop(Int64& output)
```

出队。

- 参数 `output`：输出值。
- 返回：成功返回 true；空返回 false。
#### `BoundedQueue::Front`（方法）

```cpp
bool Front(Int64& output) const
```

队首元素（不出队）。

- 参数 `output`：输出值。
- 返回：成功返回 true。
#### `BoundedQueue::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素数。

#### `BoundedQueue::Empty`（方法）

```cpp
bool Empty() const noexcept
```

是否为空。

#### `BoundedQueue::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量。

#### `BoundedQueue::Full`（方法）

```cpp
bool Full() const noexcept
```

是否已满。

#### `BucketQueue`（类型）

```cpp
class BucketQueue final {
```

桶队列：小范围整数键的优先队列（同键 FIFO）。

- 类型参数 `T`：载荷类型。
#### `BucketQueue::BucketQueue`（方法）

```cpp
explicit BucketQueue(SizeType maxKey) : buckets_(maxKey + 1)
```

构造空队列。

- 参数 `maxKey`：最大键（含）。
#### `BucketQueue::Push`（方法）

```cpp
bool Push(SizeType key, const T& value)
```

入队。

- 参数 `key`：整数键。
- 参数 `value`：载荷。
- 返回：键合法返回 true。
#### `BucketQueue::Top`（方法）

```cpp
bool Top(T& output) const
```

读取最小键的队首载荷。

- 参数 `output`：载荷。
- 返回：非空返回 true。
#### `BucketQueue::Pop`（方法）

```cpp
bool Pop(T& output)
```

弹出最小键的队首载荷。

- 参数 `output`：载荷。
- 返回：非空返回 true。
#### `BucketQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：队列中条目数。
#### `BucketQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空队列返回 true。
#### `BucketQueue::Clear`（方法）

```cpp
void Clear()
```

清空队列。

#### `MinMaxStack`（类型）

```cpp
class MinMaxStack final {
```

O(1) 最值栈。

- 类型参数 `T`：元素类型。
- 类型参数 `TCompare`：严格弱序比较器，默认 std::less（最小值取较小者）。
#### `MinMaxStack::Push`（方法）

```cpp
void Push(const T& value)
```

压栈。

- 参数 `value`：元素值。
#### `MinMaxStack::Pop`（方法）

```cpp
bool Pop()
```

弹栈。

- 返回：成功弹出返回 true；空栈返回 false。
#### `MinMaxStack::Top`（方法）

```cpp
bool Top(T& output) const
```

读取栈顶元素。

- 参数 `output`：栈顶值。
- 返回：栈非空返回 true。
#### `MinMaxStack::GetMin`（方法）

```cpp
bool GetMin(T& output) const
```

读取当前最小值。

- 参数 `output`：最小值。
- 返回：栈非空返回 true。
#### `MinMaxStack::GetMax`（方法）

```cpp
bool GetMax(T& output) const
```

读取当前最大值。

- 参数 `output`：最大值。
- 返回：栈非空返回 true。
#### `MinMaxStack::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：栈深。
#### `MinMaxStack::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空栈返回 true。
#### `MinMaxStack::Clear`（方法）

```cpp
void Clear()
```

清空栈。

#### `MinMaxQueue`（类型）

```cpp
class MinMaxQueue final {
```

O(1) 最值队列。

- 类型参数 `T`：元素类型。
- 类型参数 `TCompare`：严格弱序比较器，默认 std::less。
#### `MinMaxQueue::Enqueue`（方法）

```cpp
void Enqueue(const T& value)
```

入队。

- 参数 `value`：元素值。
#### `MinMaxQueue::Dequeue`（方法）

```cpp
bool Dequeue()
```

出队。

- 返回：成功出队返回 true；空队列返回 false。
#### `MinMaxQueue::Front`（方法）

```cpp
bool Front(T& output) const
```

读取队首元素。

- 参数 `output`：队首值。
- 返回：队列非空返回 true。
#### `MinMaxQueue::GetMin`（方法）

```cpp
bool GetMin(T& output) const
```

读取当前最小值。

- 参数 `output`：最小值。
- 返回：队列非空返回 true。
#### `MinMaxQueue::GetMax`（方法）

```cpp
bool GetMax(T& output) const
```

读取当前最大值。

- 参数 `output`：最大值。
- 返回：队列非空返回 true。
#### `MinMaxQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：队列长度。
#### `MinMaxQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空队列返回 true。
#### `MinMaxQueue::Clear`（方法）

```cpp
void Clear()
```

清空队列。

#### `BinomialHeap`（类型）

```cpp
class BinomialHeap final {
```

二项堆。

#### `BinomialHeap::BinomialHeap`（方法）

```cpp
BinomialHeap()
```

构造空堆。

#### `BinomialHeap::Insert`（方法）

```cpp
void Insert(Int64 key)
```

插入键。

- 参数 `key`：键值。
#### `BinomialHeap::Minimum`（方法）

```cpp
bool Minimum(Int64& output) const
```

取最小键。

- 参数 `output`：输出。
- 返回：非空返回 true。
#### `BinomialHeap::PopMin`（方法）

```cpp
bool PopMin(Int64& output)
```

弹出最小键。

- 参数 `output`：输出。
- 返回：非空返回 true。
#### `BinomialHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

## ASL/Collections/IndexBinaryHeap.h

#### `IndexBinaryHeap`（类型）

```cpp
class IndexBinaryHeap {
```

索引二叉堆：以整数 id 为句柄，支持 O(log n) 插入、改优先级与删除。

- 类型参数 `T`：优先级类型。
- 类型参数 `TId`：外部句柄类型，须可比较且适合作为数组下标。
- 类型参数 `TCompare`：优先级比较器，true 表示左侧优先级更高。
#### `IndexBinaryHeap::ValueType`（别名）

```cpp
using ValueType = T
```

优先级类型别名。

#### `IndexBinaryHeap::IdType`（别名）

```cpp
using IdType = TId
```

外部句柄类型别名。

#### `IndexBinaryHeap::CompareType`（别名）

```cpp
using CompareType = TCompare
```

比较器类型别名。

#### `IndexBinaryHeap::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

容量与下标类型别名。

#### `IndexBinaryHeap::IndexBinaryHeap`（方法）

```cpp
IndexBinaryHeap()
```

构造空堆，使用默认比较器。

#### `IndexBinaryHeap::IndexBinaryHeap`（方法）

```cpp
explicit IndexBinaryHeap(const TCompare& compare) : comparator(compare)
```

构造空堆，使用指定比较器。

- 参数 `compare`：比较器实例。
#### `IndexBinaryHeap::Insert`（方法）

```cpp
bool Insert(const TId& id, const T& priority)
```

插入 (id, priority)；id 已存在时返回 false 且不改动堆。 id 大于当前映射容量时会自动扩展 positions，新增槽位初始化为 InvalidPosition。

- 参数 `id`：外部句柄。
- 参数 `priority`：优先级值。
- 返回：插入成功返回 true，重复 id 返回 false。
#### `IndexBinaryHeap::Update`（方法）

```cpp
bool Update(const TId& id, const T& newPriority)
```

修改已有 id 的优先级并重新调整堆序；id 不存在时返回 false 且不改动堆。 先写入新值，再按“是否高于父节点”决定上浮或下沉，整体 O(log n)。

- 参数 `id`：外部句柄。
- 参数 `newPriority`：新的优先级值。
- 返回：更新成功返回 true，id 不存在返回 false。
#### `IndexBinaryHeap::Remove`（方法）

```cpp
bool Remove(const TId& id)
```

按 id 删除节点；id 不存在时返回 false 且不改动堆。

- 参数 `id`：外部句柄。
- 返回：删除成功返回 true，id 不存在返回 false。
#### `IndexBinaryHeap::Top`（方法）

```cpp
std::pair<TId, T> Top() const
```

读取堆顶的 (id, priority)；空堆调用会抛 ASL::Runtime::InvalidOperationException。

- 返回：最高优先级节点的句柄与优先级。
#### `IndexBinaryHeap::Pop`（方法）

```cpp
bool Pop()
```

弹出堆顶元素；空堆返回 false 且不改动堆。

- 返回：成功移除返回 true，空堆返回 false。
#### `IndexBinaryHeap::Contains`（方法）

```cpp
bool Contains(const TId& id) const
```

判断 id 当前是否在堆中。

- 参数 `id`：外部句柄。
- 返回：存在返回 true，否则返回 false。
#### `IndexBinaryHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回当前堆中元素个数。

- 返回：节点数量。
#### `IndexBinaryHeap::Clear`（方法）

```cpp
void Clear() noexcept
```

清空堆与 id 映射；比较器保持不变，对象可继续使用。

- 说明：positions 一并清空，下一次 Insert 会按需重新扩展到所需 id 槽位。
## ASL/Collections/IndexPoolKernels.h

#### `IndexPoolKernels`（类型）

```cpp
class IndexPoolKernels final {
```

空闲索引池复用内核内核。

#### `IndexPoolKernels::IndexPoolKernels`（方法）

```cpp
IndexPoolKernels()
```

静态类，禁止实例化。

#### `IndexPoolKernels::Acquire`（方法）

```cpp
static bool Acquire(UInt32* freeList, SizeType& freeCount, UInt32& nextFresh, UInt32& index) noexcept
```

优先复用回收槽位，否则分配新索引。

- 参数 `freeList`：空闲栈数组。
- 参数 `freeCount`：空闲数量。
- 参数 `nextFresh`：下一个新索引。
- 参数 `index`：输出索引。
- 返回：有可用索引返回 true。
#### `IndexPoolKernels::Release`（方法）

```cpp
static bool Release(UInt32* freeList, SizeType& freeCount, SizeType capacity, UInt32 index) noexcept
```

回收索引到空闲栈。

- 参数 `freeList`：空闲栈数组。
- 参数 `freeCount`：空闲数量。
- 参数 `capacity`：空闲栈容量。
- 参数 `index`：待回收索引。
- 返回：空闲栈未满返回 true。
#### `IndexPoolKernels::LiveCount`（方法）

```cpp
static SizeType LiveCount(UInt32 nextFresh, SizeType freeCount) noexcept
```

计算当前存活索引数。

- 参数 `nextFresh`：下一个新索引。
- 参数 `freeCount`：空闲数量。
- 返回：存活数量。
## ASL/Collections/InsertionSortLite.h

#### `InsertionSortLite`（类型）

```cpp
class InsertionSortLite final {
```

小数组插入排序（二分定位 + 整体后移）。

- 说明：元素较少（约 32 以内）时插入排序比通用排序更快； 定位插入点用二分而不是线性回扫，移动阶段内层只是一个赋值循环。
#### `InsertionSortLite::InsertionSortLite`（方法）

```cpp
InsertionSortLite()
```

静态类，禁止实例化。

#### `InsertionSortLite::Sort`（方法）

```cpp
static SizeType Sort(Int32* data, SizeType count) noexcept
```

升序排序。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：执行的移动次数。
#### `InsertionSortLite::IsSorted`（方法）

```cpp
static bool IsSorted(const Int32* data, SizeType count) noexcept
```

判断数组是否已升序。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 返回：已排序返回 true。
#### `InsertionSortLite::Insert`（方法）

```cpp
static SizeType Insert(Int32* data, SizeType count, SizeType capacity, Int32 value) noexcept
```

把单个元素插入已排序数组（保持有序）。

- 参数 `data`：数组，前 count 个元素已升序。
- 参数 `count`：当前元素个数。
- 参数 `capacity`：数组容量。
- 参数 `value`：待插入值。
- 返回：插入后的元素个数；容量不足返回原个数。
## ASL/Collections/IntMapKernels.h

#### `IntMapKernels`（类型）

```cpp
class IntMapKernels final {
```

开放寻址整型映射内核工具。

#### `IntMapKernels::IntMapKernels`（方法）

```cpp
IntMapKernels()
```

静态类，禁止实例化。

#### `IntMapKernels::Hash`（方法）

```cpp
static SizeType Hash(Int32 key) noexcept
```

对 32 位整数键做混洗哈希。

- 参数 `key`：输入键。
- 返回：哈希值。
#### `IntMapKernels::Insert`（方法）

```cpp
static bool Insert(Int32* keys, Int32* values, UInt8* states, SizeType capacity, Int32 key, Int32 value, bool& inserted) noexcept
```

插入或更新键值对（状态：0 空、1 占用、2 墓碑）。

- 参数 `keys`：键数组。
- 参数 `values`：值数组。
- 参数 `states`：槽状态数组。
- 参数 `capacity`：槽容量（2 的幂）。
- 参数 `key`：键。
- 参数 `value`：值。
- 参数 `inserted`：输出是否为新插入。
- 返回：操作合法返回 true；表满返回 false。
#### `IntMapKernels::Lookup`（方法）

```cpp
static bool Lookup(const Int32* keys, const Int32* values, const UInt8* states, SizeType capacity, Int32 key, Int32& value) noexcept
```

按键查询值。

- 参数 `keys`：键数组。
- 参数 `values`：值数组。
- 参数 `states`：槽状态数组。
- 参数 `capacity`：槽容量（2 的幂）。
- 参数 `key`：键。
- 参数 `value`：输出值。
- 返回：找到返回 true。
#### `IntMapKernels::Erase`（方法）

```cpp
static bool Erase(const Int32* keys, UInt8* states, SizeType capacity, Int32 key) noexcept
```

按键删除（写入墓碑状态）。

- 参数 `keys`：键数组。
- 参数 `states`：槽状态数组。
- 参数 `capacity`：槽容量（2 的幂）。
- 参数 `key`：键。
- 返回：存在并删除返回 true。
#### `IntMapKernels::CountUsed`（方法）

```cpp
static SizeType CountUsed(const UInt8* states, SizeType capacity) noexcept
```

统计占用槽数量。

- 参数 `states`：槽状态数组。
- 参数 `capacity`：槽容量。
- 返回：占用数量。
## ASL/Collections/IntValueIndex.h

#### `IntValueIndex`（类型）

```cpp
class IntValueIndex final {
```

整数键值索引（期望 O(1) 查询，保持插入顺序）。

#### `IntValueIndex::Set`（方法）

```cpp
bool Set(Int32 key, Int32 value)
```

设置键值（存在则覆盖）。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新建返回 true，覆盖返回 false。
#### `IntValueIndex::Get`（方法）

```cpp
bool Get(Int32 key, Int32& value) const noexcept
```

按键查询值。

- 参数 `key`：键。
- 参数 `value`：输出值。
- 返回：存在返回 true。
#### `IntValueIndex::Remove`（方法）

```cpp
bool Remove(Int32 key)
```

按键删除。

- 参数 `key`：键。
- 返回：存在并删除返回 true。
#### `IntValueIndex::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键值对数量。

- 返回：数量。
#### `IntValueIndex::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引。

## ASL/Collections/IntervalTree.h

#### `IntervalEntry`（类型）

```cpp
struct IntervalEntry final {
```

带附加值的半开区间。

#### `IntervalEntry::Start`（字段）

```cpp
T Start
```

字段 `Start`：保存所属类型的状态。

#### `IntervalEntry::End`（字段）

```cpp
T End
```

字段 `End`：保存所属类型的状态。

#### `IntervalEntry::Value`（字段）

```cpp
TValue Value
```

字段 `Value`：保存所属类型的状态。

#### `IntervalTree`（类型）

```cpp
class IntervalTree final {
```

静态中心区间树。

#### `IntervalTree::Entry`（别名）

```cpp
using Entry = IntervalEntry<T, TValue>
```

别名 `Entry`：等价于声明中的目标类型。

#### `IntervalTree::Endpoint`（别名）

```cpp
using Endpoint = T
```

别名 `Endpoint`：等价于声明中的目标类型。

#### `IntervalTree::ValueType`（别名）

```cpp
using ValueType = TValue
```

别名 `ValueType`：等价于声明中的目标类型。

#### `IntervalTree::IntervalTree`（方法）

```cpp
IntervalTree()
```

构造 `IntervalTree`：按参数初始化实例。

#### `IntervalTree::IntervalTree`（方法）

```cpp
explicit IntervalTree(Iterator first, SizeType count)
```

从区间数组建立索引。

- 参数 `first`：区间起点。
- 参数 `count`：区间个数。
#### `IntervalTree::Build`（方法）

```cpp
void Build(Iterator first, SizeType count)
```

函数 `Build`：按参数完成对应操作。

- 参数 `first`：输入参数 `first`。
- 参数 `count`：输入参数 `count`。
- 返回：操作结果。
#### `IntervalTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `IntervalTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `IntervalTree::Query`（方法）

```cpp
List<TValue> Query(const T& point) const
```

查询覆盖 point 的全部区间值。

#### `IntervalTree::Query`（方法）

```cpp
SizeType Query(const T& point, Visitor visitor) const
```

查询并把值交给 visitor，返回命中数量（无额外结果数组）。

#### `IntervalTree::Contains`（方法）

```cpp
bool Contains(const T& point) const
```

是否至少有一个区间覆盖 point。

#### `IntervalTree::Clear`（方法）

```cpp
void Clear() noexcept
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Collections/LeftistHeap.h

#### `LeftistHeap`（类型）

```cpp
class LeftistHeap final {
```

左偏堆（最小堆，可并堆）。

- 类型参数 `T`：元素类型。
- 类型参数 `TCompare`：严格弱序比较器，默认 std::less。
#### `LeftistHeap::LeftistHeap`（方法）

```cpp
LeftistHeap()
```

构造空堆。

#### `LeftistHeap::LeftistHeap`（方法）

```cpp
LeftistHeap(const LeftistHeap&)
```

禁止拷贝（避免双重释放）。

#### `LeftistHeap::operator`（方法）

```cpp
LeftistHeap& operator=(const LeftistHeap&)
```

禁止拷贝赋值。

#### `LeftistHeap::LeftistHeap`（方法）

```cpp
LeftistHeap(LeftistHeap&& other) noexcept : root_(other.root_) , owned_(std::move(other.owned_)) , freeList_(std::move(other.freeList_)) , count_(other.count_) , compare_(other.compare_)
```

移动构造。

- 参数 `other`：源堆。
#### `LeftistHeap::operator`（方法）

```cpp
LeftistHeap& operator=(LeftistHeap&& other) noexcept
```

移动赋值。

- 参数 `other`：源堆。
- 返回：自身引用。
#### `LeftistHeap::~LeftistHeap`（方法）

```cpp
~LeftistHeap()
```

析构：迭代释放全部节点。

#### `LeftistHeap::Push`（方法）

```cpp
void Push(const T& value)
```

压入一个元素。

- 参数 `value`：元素值。
#### `LeftistHeap::Pop`（方法）

```cpp
bool Pop(T& output)
```

弹出最小元素。

- 参数 `output`：被弹出元素值。
- 返回：堆非空返回 true。
#### `LeftistHeap::Top`（方法）

```cpp
bool Top(T& output) const
```

读取最小元素。

- 参数 `output`：最小值。
- 返回：堆非空返回 true。
#### `LeftistHeap::Merge`（方法）

```cpp
void Merge(LeftistHeap& other)
```

与另一个堆合并（另一个堆的所有权转入本堆）。

- 参数 `other`：另一个堆；合并后它被清空。
#### `LeftistHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：堆大小。
#### `LeftistHeap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空堆返回 true。
#### `LeftistHeap::Clear`（方法）

```cpp
void Clear()
```

清空堆。

## ASL/Collections/LinkedList.h

#### `LinkedList`（类型）

```cpp
class LinkedList {
```

类型 `LinkedList`：职责与用法见下列公开成员。

#### `LinkedList::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `LinkedList::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `LinkedList::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `LinkedList::Reference`（别名）

```cpp
using Reference = T&
```

别名 `Reference`：等价于声明中的目标类型。

#### `LinkedList::ConstReference`（别名）

```cpp
using ConstReference = const T&
```

别名 `ConstReference`：等价于声明中的目标类型。

#### `LinkedList::ListIterator`（类型）

```cpp
class ListIterator {
```

类型 `ListIterator`：职责与用法见下列公开成员。

#### `LinkedList::ListIterator::iterator_category`（别名）

```cpp
using iterator_category = std::bidirectional_iterator_tag
```

别名 `iterator_category`：等价于声明中的目标类型。

#### `LinkedList::ListIterator::value_type`（别名）

```cpp
using value_type = T
```

别名 `value_type`：等价于声明中的目标类型。

#### `LinkedList::ListIterator::difference_type`（别名）

```cpp
using difference_type = Pointer
```

别名 `difference_type`：等价于声明中的目标类型。

#### `LinkedList::ListIterator::pointer`（别名）

```cpp
using pointer = typename std::conditional_t<IsConst, const T*, T*>
```

别名 `pointer`：等价于声明中的目标类型。

#### `LinkedList::ListIterator::reference`（别名）

```cpp
using reference = typename std::conditional_t<IsConst, const T&, T&>
```

别名 `reference`：等价于声明中的目标类型。

#### `LinkedList::ListIterator::ListIterator`（方法）

```cpp
ListIterator() noexcept : current(nullptr) , tailNode(nullptr)
```

构造一个"单态"迭代器，不关联任何容器，只能与其他单态迭代器比较或在赋值后被覆盖。

- 说明：解引用或自增单态迭代器是未定义行为；容器接口返回的迭代器都带有效容器信息。
#### `LinkedList::ListIterator::ListIterator`（方法）

```cpp
ListIterator(const ListIterator<OtherConst>& other) noexcept : current(other.current) , tailNode(other.tailNode)
```

由 `Iterator` 到 `ConstIterator` 的单向转换构造（仅当 `IsConst` 为 true 时可用）。

- 参数 `OtherConst`：源迭代器的常量性；反向转换（const → 非 const）不被允许。
- 参数 `other`：源迭代器；必须指向同一容器（此处不做校验，混用不同容器的迭代器是未定义行为）。
- 说明：两个迭代器共享同一个"尾节点"提示，因此对 `End()` 的 const 转换仍然支持 `--` 回退。
#### `LinkedList::ListIterator::operator`（方法）

```cpp
reference operator*() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `LinkedList::ListIterator::operator`（方法）

```cpp
pointer operator->() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `LinkedList::ListIterator::operator`（方法）

```cpp
ListIterator& operator++() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `LinkedList::ListIterator::operator`（方法）

```cpp
ListIterator operator++(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `LinkedList::ListIterator::operator`（方法）

```cpp
ListIterator& operator--() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `LinkedList::ListIterator::operator`（方法）

```cpp
ListIterator operator--(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `LinkedList::ListIterator::operator`（方法）

```cpp
bool operator==(const ListIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `LinkedList::ListIterator::operator`（方法）

```cpp
bool operator!=(const ListIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `LinkedList::Iterator`（别名）

```cpp
using Iterator = ListIterator<false>
```

别名 `Iterator`：等价于声明中的目标类型。

#### `LinkedList::ConstIterator`（别名）

```cpp
using ConstIterator = ListIterator<true>
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `LinkedList::ReverseIterator`（别名）

```cpp
using ReverseIterator = std::reverse_iterator<Iterator>
```

别名 `ReverseIterator`：等价于声明中的目标类型。

#### `LinkedList::ConstReverseIterator`（别名）

```cpp
using ConstReverseIterator = std::reverse_iterator<ConstIterator>
```

别名 `ConstReverseIterator`：等价于声明中的目标类型。

#### `LinkedList::LinkedList`（方法）

```cpp
LinkedList() noexcept : head(nullptr) , tail(nullptr) , elementCount(0)
```

构造空链表：头尾指针均为 nullptr，计数为 0，不分配任何节点。

#### `LinkedList::LinkedList`（方法）

```cpp
LinkedList(std::initializer_list<T> init) : head(nullptr) , tail(nullptr) , elementCount(0)
```

用初始化列表构造，元素按列表顺序依次追加，因此首元素即 `Front()`。

- 参数 `init`：元素列表；每个元素被拷贝一次，空列表得到空链表。
- 说明：元素按顺序 `PushBack`，若中途分配失败不会回滚已插入的部分。
#### `LinkedList::LinkedList`（方法）

```cpp
explicit LinkedList(SizeType count, const T& value = T()) : head(nullptr) , tail(nullptr) , elementCount(0)
```

构造含 个相同元素的链表，等价于循环 `PushBack(value)`。

- 参数 `count`：元素个数，为 0 时得到空链表。
- 参数 `value`：被拷贝到每个节点的元素；默认取 `T()`，因此 `T` 需可默认构造。
- 说明：显式构造：`LinkedList<int> list = 5;` 这种写法会被拒绝，需写成 `LinkedList<int> list(5);`。
#### `LinkedList::LinkedList`（方法）

```cpp
LinkedList(const LinkedList& other) : head(nullptr) , tail(nullptr) , elementCount(0)
```

深拷贝构造：按顺序复制 的每个元素，节点全部重新分配。

- 参数 `other`：源链表；元素按值拷贝，因此 `T` 必须可拷贝构造。
- 说明：新链表与原链表不共享任何节点，元素地址也不同；迭代器不能跨容器使用。
#### `LinkedList::LinkedList`（方法）

```cpp
LinkedList(LinkedList&& other) noexcept : head(other.head) , tail(other.tail) , elementCount(other.elementCount)
```

移动构造：直接接管 的头尾指针与元素个数，O(1) 且不搬动任何节点。

- 参数 `other`：被移动的链表，构造后变为空链表（可继续使用）。
- 说明：元素地址保持不变，因此移动前取得的元素指针/引用仍然有效。
#### `LinkedList::~LinkedList`（方法）

```cpp
~LinkedList()
```

析构：逐个销毁全部节点，复杂度 O(n)；元素析构函数抛出的异常会终止析构过程。

#### `LinkedList::operator`（方法）

```cpp
LinkedList& operator=(const LinkedList& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `LinkedList::operator`（方法）

```cpp
LinkedList& operator=(LinkedList&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `LinkedList::Front`（方法）

```cpp
Reference Front()
```

取得首元素的可写引用，用于就地修改第一个元素而不必先构造迭代器。

- 返回：头节点元素的引用。
- 说明：空链表上调用是未定义行为（直接解引用空指针）；请先确认 `Count() > 0` 或改用 `Begin()`。
#### `LinkedList::Front`（方法）

```cpp
ConstReference Front() const
```

取得首元素的只读引用，适用于只读遍历的常量场景。

- 返回：头节点元素的常量引用。
- 说明：空链表上调用是未定义行为。
#### `LinkedList::Back`（方法）

```cpp
Reference Back()
```

取得尾元素的可写引用；链表只维护头尾指针，因此访问尾部同样是 O(1)。

- 返回：尾节点元素的引用。
- 说明：空链表上调用是未定义行为。
#### `LinkedList::Back`（方法）

```cpp
ConstReference Back() const
```

取得尾元素的只读引用。

- 返回：尾节点元素的常量引用。
- 说明：空链表上调用是未定义行为。
#### `LinkedList::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

在尾部追加一个元素的拷贝，是构造链表最常用的入口。

- 参数 `value`：被拷贝的元素。
- 说明：复杂度 O(1)（有尾指针）；每次追加都分配一个新节点，不检查分配失败。
#### `LinkedList::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

在尾部追加一个元素，内容通过移动构造转移，避免拷贝开销。

- 参数 `value`：被移动的元素，调用后处于有效但未指定的状态。
- 说明：复杂度 O(1)。
#### `LinkedList::PushFront`（方法）

```cpp
void PushFront(const T& value)
```

在头部插入一个元素的拷贝，常用于构造逆序结果或实现栈式插入。

- 参数 `value`：被拷贝的元素。
- 说明：复杂度 O(1)；已有元素的地址不受影响（链表不会整体搬移）。
#### `LinkedList::PushFront`（方法）

```cpp
void PushFront(T&& value)
```

在头部插入一个元素，内容通过移动构造转移。

- 参数 `value`：被移动的元素。
- 说明：复杂度 O(1)。
#### `LinkedList::EmplaceBack`（方法）

```cpp
Reference EmplaceBack(Args&&... args)
```

在尾部就地构造元素，省去"先构造临时对象再拷贝/移动"的一步， 适合元素类型构造成本高或不可拷贝的场景。

- 参数 `args`：转发给 `T` 构造函数的参数包。
- 返回：新元素的引用，可直接链式赋值；在链表被修改或销毁前有效。
- 说明：与 `PushBack` 不同，这里不检查分配结果：分配失败会直接解引用空指针。
#### `LinkedList::EmplaceFront`（方法）

```cpp
Reference EmplaceFront(Args&&... args)
```

在头部就地构造元素，语义与 `EmplaceBack` 相同，只是插入位置在首端。

- 参数 `args`：转发给 `T` 构造函数的参数包。
- 返回：新元素的引用。
#### `LinkedList::PopBack`（方法）

```cpp
void PopBack() noexcept
```

删除尾部元素。与 `std::list::pop_back` 不同，空链表时是空操作而不是未定义行为。

- 说明：`noexcept`：若元素析构函数抛异常会直接 `std::terminate`； 指向被删元素的迭代器与引用立即失效。
#### `LinkedList::PopFront`（方法）

```cpp
void PopFront() noexcept
```

删除头部元素；空链表时是空操作，便于写成"边弹边判空"的循环。

- 说明：`noexcept` 语义与 `PopBack` 相同；指向被删元素的迭代器立即失效。
#### `LinkedList::Insert`（方法）

```cpp
Iterator Insert(ConstIterator pos, const T& value)
```

在 pos 之前插入，返回指向新元素的迭代器

- 参数 `pos`：插入位置；传 `End()` 表示追加到尾部，因此在空链表上也能正常插入。
- 参数 `value`：被拷贝的元素。
- 返回：指向新元素的迭代器，可继续用于 `Erase` 或前后移动。
- 说明：复杂度 O(1)：链表不需要像 `std::vector` 那样搬移后续元素， 且已有元素的地址与迭代器都不受影响。
#### `LinkedList::Insert`（方法）

```cpp
Iterator Insert(ConstIterator pos, T&& value)
```

右值重载：元素被移动进节点

- 参数 `pos`：插入位置；传 `End()` 表示追加到尾部。
- 参数 `value`：被移动的元素，调用后处于有效但未指定的状态。
- 返回：指向新元素的迭代器。
#### `LinkedList::AddFirst`（方法）

```cpp
void AddFirst(const T& value)
```

对应 `LinkedList<T>.AddFirst`：在头部插入元素的拷贝。

- 参数 `value`：被拷贝的元素。
- 说明：与 `PushFront` 完全等价，提供 .NET 命名只是为了便于移植。
#### `LinkedList::AddFirst`（方法）

```cpp
void AddFirst(T&& value)
```

对应 `LinkedList<T>.AddFirst` 的移动版本。

- 参数 `value`：被移动的元素。
#### `LinkedList::AddLast`（方法）

```cpp
void AddLast(const T& value)
```

对应 `LinkedList<T>.AddLast`：在尾部追加元素的拷贝，等价于 `PushBack`。

- 参数 `value`：被拷贝的元素。
#### `LinkedList::AddLast`（方法）

```cpp
void AddLast(T&& value)
```

对应 `LinkedList<T>.AddLast` 的移动版本。

- 参数 `value`：被移动的元素。
#### `LinkedList::RemoveFirst`（方法）

```cpp
void RemoveFirst()
```

对应 LinkedList.RemoveFirst：空链表时抛异常

- 说明：与 `PopFront` 的区别就在这里：.NET 语义下空链表是错误，而不是静默忽略。
- 异常 `std::out_of_range`：链表为空。
#### `LinkedList::RemoveLast`（方法）

```cpp
void RemoveLast()
```

对应 LinkedList.RemoveLast：空链表时抛异常

- 说明：只摘尾节点并销毁，不经过迭代器，因此比 `Erase(--End())` 少一次间接寻址。
- 异常 `std::out_of_range`：链表为空。
#### `LinkedList::AddBefore`（方法）

```cpp
Iterator AddBefore(ConstIterator pos, const T& value)
```

对应 `LinkedList<T>.AddBefore`：在 之前插入，定位点为迭代器而非元素值

- 参数 `pos`：插入位置的后继；传 `End()` 等同于追加到尾部。
- 参数 `value`：被拷贝的元素。
- 返回：指向新元素的迭代器。
- 说明：内部即 `Insert`； 必须属于本链表。
#### `LinkedList::AddBefore`（方法）

```cpp
Iterator AddBefore(ConstIterator pos, T&& value)
```

对应 `LinkedList<T>.AddBefore` 的移动版本。

- 参数 `pos`：插入位置的后继；传 `End()` 等同于追加到尾部。
- 参数 `value`：被移动的元素。
- 返回：指向新元素的迭代器。
#### `LinkedList::AddAfter`（方法）

```cpp
Iterator AddAfter(ConstIterator pos, const T& value)
```

对应 `LinkedList<T>.AddAfter`：在 之后插入。

- 参数 `pos`：插入位置的前驱；**不能是 `End()`**（否则会先自增空指针）。
- 参数 `value`：被拷贝的元素。
- 返回：指向新元素的迭代器。
- 说明：实现为"先自增到后继再插入"，因此 是尾元素时等价于 `PushBack`。
#### `LinkedList::AddAfter`（方法）

```cpp
Iterator AddAfter(ConstIterator pos, T&& value)
```

对应 `LinkedList<T>.AddAfter` 的移动版本。

- 参数 `pos`：插入位置的前驱；不能是 `End()`。
- 参数 `value`：被移动的元素。
- 返回：指向新元素的迭代器。
#### `LinkedList::Erase`（方法）

```cpp
Iterator Erase(ConstIterator pos)
```

删除 pos 处元素，返回后继

- 参数 `pos`：要删除的位置；必须可解引用，即不能是 `End()`，且必须属于本链表。
- 返回：指向被删元素之后那个元素的迭代器；删除尾元素时返回 `End()`，可安全用于循环遍历。
- 说明：只使被删元素的迭代器/引用失效，其他元素不受影响；复杂度 O(1)。
#### `LinkedList::Remove`（方法）

```cpp
SizeType Remove(const T& value)
```

删除所有等于 value 的元素，返回删除个数

- 参数 `value`：比较目标；用 `operator==` 逐元素比较，因此 `T` 必须支持相等比较。
- 返回：实际删除的元素个数；没有匹配时返回 0，链表保持不变。
- 说明：一次遍历完成，复杂度 O(n)（`std::list::remove` 同样是线性，但这里不做迭代器版本）； 所有匹配项都会被删除，而不是只删第一个。
#### `LinkedList::RemoveIf`（方法）

```cpp
SizeType RemoveIf(Predicate predicate)
```

删除满足谓词的元素，返回删除个数

- 参数 `predicate`：判定函数，签名为 `bool(const T&)`；返回 true 的元素被删除。
- 返回：实际删除的元素个数。
- 说明：实现为"先记住后继再删当前"，因此谓词内部不能依赖已被删除的节点； 谓词抛异常时已删除的部分不会回滚。复杂度 O(n)。
#### `LinkedList::Unique`（方法）

```cpp
SizeType Unique()
```

删除相邻重复元素，返回删除个数

- 返回：删除的元素个数；元素数量少于 2 时直接返回 0。
- 说明：只比较相邻元素（等价于 `std::list::unique` 的无谓词版本）， 因此不相邻的重复项不会被删除——需要全局去重时先 `Sort()` 再调用。 复杂度 O(n)，比较用 `operator==`。
#### `LinkedList::Reverse`（方法）

```cpp
void Reverse() noexcept
```

原地反转

- 说明：逐个交换节点的 `next` / `previous` 后互换头尾指针：O(n) 时间、O(1) 额外空间， 不分配也不搬移元素，因此元素地址与已有迭代器仍然有效（只是遍历顺序反了）。
#### `LinkedList::Splice`（方法）

```cpp
void Splice(ConstIterator pos, LinkedList& other)
```

把 other 的所有元素拼接到 pos 之前（O(1)，不涉及元素拷贝）

- 参数 `pos`：拼接位置的后继；传 `End()` 表示把 other 接在尾部。
- 参数 `other`：被搬空的链表；成功后变为空链表，其节点整体转入本链表。不得是本对象自身。
- 说明：只改指针，与元素个数无关，因此是常数时间； other 中元素的地址与迭代器保持有效，但它们此后属于本链表，不能再用 other 的接口操作。
#### `LinkedList::Merge`（方法）

```cpp
void Merge(LinkedList& other, Compare compare)
```

归并另一个已排序链表（both must be sorted by the same comparator）

- 参数 `other`：已按同一比较器升序排列的链表；合并后变为空链表。与 `this` 相同则直接返回。
- 参数 `compare`：严格弱序比较器，签名为 `bool(const T&, const T&)`；返回 true 表示第一个参数应排在前面。
- 说明：1. 复杂度 O(n + m)，只重连指针、不分配节点、不拷贝元素； 2. 只有 `compare(a, b)` 为真时才取 other 的元素，相等元素优先保留本链表的，因此合并是稳定的； 3. 前提是两条链都已按同一规则排好序，否则结果无序。
#### `LinkedList::Merge`（方法）

```cpp
void Merge(LinkedList& other)
```

按 `ASL::Less<T>` 归并另一个已升序排序的链表，等价于 `Merge(other, Less<T>())`。

- 参数 `other`：已按 `operator<` 升序排列的链表；合并后为空。要求 `T` 支持小于比较。
- 说明：合并前请确认两条链的排序规则一致，否则结果无序。
#### `LinkedList::Sort`（方法）

```cpp
void Sort(Compare compare)
```

稳定排序：自底向上归并，O(n log n)，无递归 实现说明：先把节点指针收集到临时数组里排序，再按序重新链接。 这样只搬动“链接关系”而不重新分配节点，因此与有状态分配器 （对象池 / 区域分配器）完全兼容。

- 参数 `compare`：严格弱序比较器，签名为 `bool(const T&, const T&)`；返回 true 表示第一个参数应排在前面。
- 说明：稳定：相等元素保持原有相对顺序；只重连指针，元素地址不变，已有迭代器仍指向同一元素。
#### `LinkedList::Sort`（方法）

```cpp
void Sort()
```

按 `ASL::Less<T>` 升序排序，等价于 `Sort(Less<T>())`；要求 `T` 支持小于比较。

- 说明：同样稳定、不递归，额外使用 O(n) 的指针暂存空间。
#### `LinkedList::Clear`（方法）

```cpp
void Clear() noexcept
```

销毁全部节点并把头尾指针与计数复位，链表回到刚构造的状态，但保留分配器实例。

- 说明：复杂度 O(n)；不释放已分配的其他资源（元素析构函数负责）。 `noexcept`：元素析构若抛异常会直接 `std::terminate`。 常用于复用对象、或析构函数与移动赋值前的清理。
#### `LinkedList::Swap`（方法）

```cpp
void Swap(LinkedList& other) noexcept
```

与另一个链表交换内容：只交换头尾指针与计数，O(1)，不搬动节点。

- 参数 `other`：交换对象；允许是 `this`（自交换无副作用）。
- 说明：交换后两边的元素地址都不变，但迭代器与元素指针的"归属"随内容一起转移， 原有迭代器应视为属于交换后的另一个对象。
#### `LinkedList::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

取得指向首元素的可写迭代器；空链表时等于 `End()`。

- 返回：首元素迭代器；调用方需自行判空（`Begin() != End()`）后才能解引用。
#### `LinkedList::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

取得指向首元素的只读迭代器，用于常量容器或只读遍历。

- 返回：首元素常量迭代器；空链表时等于 `End()`。
#### `LinkedList::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

显式取得只读版首迭代器，避免在非 const 容器上依赖重载选择。

- 返回：首元素常量迭代器。
#### `LinkedList::End`（方法）

```cpp
Iterator End() noexcept
```

取得越尾哨兵迭代器：其内部节点指针为 nullptr，但额外记住尾节点， 因此 `--End()` 能正确回到最后一个元素。

- 返回：越尾迭代器；空链表时 `--End()` 仍是未定义行为。
#### `LinkedList::End`（方法）

```cpp
ConstIterator End() const noexcept
```

取得只读的越尾哨兵迭代器。

- 返回：越尾常量迭代器。
#### `LinkedList::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

显式取得只读的越尾哨兵迭代器。

- 返回：越尾常量迭代器。
#### `LinkedList::RBegin`（方法）

```cpp
ReverseIterator RBegin() noexcept
```

取得反向遍历的起始位置，即"最后一个元素"对应的反向迭代器。

- 返回：基于 `End()` 构造的反向迭代器；空链表时等于 `REnd()`。
#### `LinkedList::RBegin`（方法）

```cpp
ConstReverseIterator RBegin() const noexcept
```

取得只读的反向起始位置。

- 返回：基于 `End()` 构造的只读反向迭代器。
#### `LinkedList::REnd`（方法）

```cpp
ReverseIterator REnd() noexcept
```

取得反向遍历的终点（首元素之前的位置）。

- 返回：基于 `Begin()` 构造的反向迭代器。
#### `LinkedList::REnd`（方法）

```cpp
ConstReverseIterator REnd() const noexcept
```

取得只读的反向终点。

- 返回：基于 `Begin()` 构造的只读反向迭代器。
#### `LinkedList::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断链表是否没有元素。

- 返回：元素个数为 0 时返回 true；只读计数，不做遍历，O(1)。
#### `LinkedList::Count`（方法）

```cpp
SizeType Count() const noexcept
```

取得元素个数，是 O(1) 的计数器读取而非遍历统计。

- 返回：当前元素数量，类型为 `ASL::SizeType`。
#### `LinkedList::operator`（方法）

```cpp
bool operator==(const LinkedList& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `LinkedList::operator`（方法）

```cpp
bool operator!=(const LinkedList& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Swap`（方法）

```cpp
inline void Swap(LinkedList<T, Allocator>& lhs, LinkedList<T, Allocator>& rhs) noexcept
```

交换两个链表的全部内容，是 `lhs.Swap(rhs)` 的命名空间级写法， 便于与 `std::swap` 的调用形式保持一致（ADL 可见）。

- 参数 `lhs`：左操作数。
- 参数 `rhs`：右操作数；允许与 是同一个对象。
- 说明：O(1)，只交换头尾指针与计数，不搬动任何节点，因此元素地址保持不变。
## ASL/Collections/List.h

#### `List`（类型）

```cpp
class List {
```

类型 `List`：职责与用法见下列公开成员。

#### `List::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `List::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `List::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `List::DifferenceType`（别名）

```cpp
using DifferenceType = Pointer
```

别名 `DifferenceType`：等价于声明中的目标类型。

#### `List::Reference`（别名）

```cpp
using Reference = T&
```

别名 `Reference`：等价于声明中的目标类型。

#### `List::ConstReference`（别名）

```cpp
using ConstReference = const T&
```

别名 `ConstReference`：等价于声明中的目标类型。

#### `List::Pointer`（别名）

```cpp
using Pointer = T*
```

别名 `Pointer`：等价于声明中的目标类型。

#### `List::ConstPointer`（别名）

```cpp
using ConstPointer = const T*
```

别名 `ConstPointer`：等价于声明中的目标类型。

#### `List::Iterator`（别名）

```cpp
using Iterator = T*
```

别名 `Iterator`：等价于声明中的目标类型。

#### `List::ConstIterator`（别名）

```cpp
using ConstIterator = const T*
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `List::ReverseIterator`（别名）

```cpp
using ReverseIterator = std::reverse_iterator<Iterator>
```

别名 `ReverseIterator`：等价于声明中的目标类型。

#### `List::ConstReverseIterator`（别名）

```cpp
using ConstReverseIterator = std::reverse_iterator<ConstIterator>
```

别名 `ConstReverseIterator`：等价于声明中的目标类型。

#### `List::List`（方法）

```cpp
List() noexcept : dataPointer(nullptr) , elementCount(0) , capacityValue(0)
```

构造空列表：不分配缓冲区，Count 与 Capacity 均为 0。

- 说明：noexcept；首次插入时按默认容量 8 分配，因此空构造无堆分配开销。
#### `List::List`（方法）

```cpp
explicit List(SizeType count) : dataPointer(nullptr) , elementCount(0) , capacityValue(0)
```

构造含 count 个值初始化元素的列表。

- 参数 `count`：初始元素个数；传 0 得到空列表，容量按几何增长策略分配。
- 说明：算术类型等平凡类型的值初始化会将元素清零。
#### `List::List`（方法）

```cpp
List(SizeType count, const T& value) : dataPointer(nullptr) , elementCount(0) , capacityValue(0)
```

构造含 count 个 value 副本的列表。

- 参数 `count`：初始元素个数。
- 参数 `value`：填充每个元素的值，按拷贝语义复用。
#### `List::List`（方法）

```cpp
List(std::initializer_list<T> init) : dataPointer(nullptr) , elementCount(0) , capacityValue(0)
```

用花括号初始化列表构造列表，元素按出现顺序拷贝。

- 参数 `init`：初始化列表；空列表构造出空容器。
#### `List::List`（方法）

```cpp
List(InputIterator first, InputIterator last) : dataPointer(nullptr) , elementCount(0) , capacityValue(0)
```

用 [first, last) 迭代器区间构造列表，要求 InputIterator 为前向迭代器。

- 参数 `first`：区间起始迭代器（含）。
- 参数 `last`：区间结束迭代器（不含）。
- 说明：空区间构造出空列表；区间元素按拷贝方式逐个追加。
#### `List::List`（方法）

```cpp
List(const List& other) : dataPointer(nullptr) , elementCount(0) , capacityValue(0)
```

拷贝构造：分配独立缓冲区并逐个拷贝 other 的元素。

- 参数 `other`：源列表，构造完成后与本列表互不影响。
#### `List::List`（方法）

```cpp
List(List&& other) noexcept : dataPointer(other.dataPointer) , elementCount(other.elementCount) , capacityValue(other.capacityValue)
```

移动构造：直接接管 other 的缓冲区，不拷贝任何元素。

- 参数 `other`：源列表，构造后被置空（Count 与 Capacity 均为 0）。
- 说明：noexcept，常数时间；other 的迭代器随之失效。
#### `List::~List`（方法）

```cpp
~List()
```

析构函数：销毁全部元素并释放缓冲区。

- 说明：内部调用 Dispose；对空列表没有额外开销。
#### `List::operator`（方法）

```cpp
List& operator=(const List& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `List::operator`（方法）

```cpp
List& operator=(List&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `List::operator`（方法）

```cpp
List& operator=(std::initializer_list<T> init)
```

函数 `operator`：按参数完成对应操作。

- 参数 `init`：输入参数 `init`。
- 返回：操作结果。
#### `List::Assign`（方法）

```cpp
void Assign(SizeType count, const T& value)
```

用 count 个 value 覆盖当前内容

- 参数 `count`：要写入的元素个数；原有内容会被先清空。
- 参数 `value`：填充值，按拷贝语义写入每个新元素。
- 说明：无返回值；若 value 引用本容器内的元素，先清空会导致悬垂，请勿这样调用。
#### `List::Assign`（方法）

```cpp
void Assign(const T* first, SizeType count)
```

用 [first, first + count) 覆盖当前内容

- 参数 `first`：源数组首地址，须指向至少 count 个有效元素。
- 参数 `count`：要复制的元素个数；为 0 时结果为空列表。
- 说明：先清空当前内容再拷贝，source 不得指向本容器缓冲区。
#### `List::Assign`（方法）

```cpp
void Assign(InputIterator first, InputIterator last)
```

用迭代器区间覆盖当前内容

- 参数 `first`：区间起始迭代器（前向迭代器，含）。
- 参数 `last`：区间结束迭代器（不含）。
- 说明：前向迭代器先计算距离并一次扩容，再逐元素构造；避免逐个 PushBack 的重复容量检查与几何扩容。
#### `List::Reserve`（方法）

```cpp
void Reserve(SizeType newCapacity)
```

预留容量（不改变元素个数）

- 参数 `newCapacity`：期望的最小容量；不大于当前容量时不动作。
- 说明：无返回值；可能重新分配缓冲区，使已有迭代器与指针失效。
#### `List::ShrinkToFit`（方法）

```cpp
void ShrinkToFit()
```

释放多余容量（使 Capacity == Count）

- 说明：无返回值；仅当容量大于元素个数时才重新分配，会使已有迭代器失效。
#### `List::Clear`（方法）

```cpp
void Clear() noexcept
```

清空元素（保留容量）

- 说明：noexcept；只销毁元素对象，不释放缓冲区，Capacity 保持不变。
#### `List::Resize`（方法）

```cpp
void Resize(SizeType count)
```

改变元素个数：新增元素值初始化

- 参数 `count`：新的元素个数；小于现有个数时截断尾部，大于时新增元素经值初始化（算术类型置 0）。
- 说明：必要时按几何策略扩容；缩小时只销毁多余元素，不释放容量。
#### `List::Resize`（方法）

```cpp
void Resize(SizeType count, const T& value)
```

改变元素个数：新增元素用 value 填充

- 参数 `count`：新的元素个数；小于现有个数时截断尾部。
- 参数 `value`：新增元素的填充值，仅在需要扩展时使用。
- 说明：扩容时按需分配新缓冲，缩小时不释放容量。
#### `List::At`（方法）

```cpp
Reference At(SizeType index)
```

按索引返回可修改的元素引用；内部直接访问缓冲区，不做边界检查。

- 参数 `index`：元素下标，须小于 Count()；越界行为未定义。
- 返回：指向 index 处元素的引用。
- 说明：与 .NET 索引器不同，越界不抛异常，调用方需自行保证下标有效。
#### `List::At`（方法）

```cpp
ConstReference At(SizeType index) const
```

按索引返回只读元素引用；内部直接访问缓冲区，不做边界检查。

- 参数 `index`：元素下标，须小于 Count()；越界行为未定义。
- 返回：指向 index 处元素的常量引用。
#### `List::operator`（方法）

```cpp
Reference operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `List::operator`（方法）

```cpp
ConstReference operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `List::Front`（方法）

```cpp
Reference Front()
```

返回首元素的可修改引用。

- 返回：index 0 处元素的引用。
- 说明：不检查空列表，调用前须确保 Count() 大于 0，否则行为未定义。
#### `List::Front`（方法）

```cpp
ConstReference Front() const
```

返回首元素的只读引用。

- 返回：index 0 处元素的常量引用。
- 说明：不检查空列表，调用前须确保 Count() 大于 0。
#### `List::Back`（方法）

```cpp
Reference Back()
```

返回尾元素的可修改引用。

- 返回：index Count()-1 处元素的引用。
- 说明：不检查空列表，调用前须确保 Count() 大于 0。
#### `List::Back`（方法）

```cpp
ConstReference Back() const
```

返回尾元素的只读引用。

- 返回：index Count()-1 处元素的常量引用。
- 说明：不检查空列表，调用前须确保 Count() 大于 0。
#### `List::Data`（方法）

```cpp
Pointer Data() noexcept
```

返回指向连续元素存储区首地址的指针。

- 返回：首元素指针；空列表时可能为 nullptr。有效视野仅覆盖前 Count() 个元素。
- 说明：扩容后指针失效，请勿长期持有。
#### `List::Data`（方法）

```cpp
ConstPointer Data() const noexcept
```

返回指向连续元素存储区首地址的只读指针。

- 返回：首元素常量指针；空列表时可能为 nullptr，有效视野为前 Count() 个元素。
#### `List::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

尾部插入（拷贝）

- 参数 `value`：要追加的元素，按拷贝语义构造；恰逢扩容时会先做临时拷贝以避免自引用悬垂。
- 说明：均摊 O(1)；可能触发 2 倍扩容并使已有迭代器失效。
#### `List::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

尾部插入（移动）

- 参数 `value`：要追加的右值元素，按移动语义构造；扩容时先移到临时对象以避免自引用问题。
- 说明：调用后 value 处于有效但未指定状态。
#### `List::EmplaceBack`（方法）

```cpp
Reference EmplaceBack(Args&&... args)
```

尾部原地构造（最优：无临时对象）

- 参数 `args`：转发给 T 构造函数的一组参数。
- 返回：指向新建元素的引用。
- 说明：均摊 O(1)；可能扩容并使已有迭代器失效。
#### `List::PopBack`（方法）

```cpp
void PopBack() noexcept
```

删除尾元素

- 说明：noexcept；列表为空时不做任何事，不释放容量。
#### `List::Insert`（方法）

```cpp
Iterator Insert(Iterator pos, const T& value)
```

在 pos 处插入一个元素，返回指向新元素的迭代器

- 参数 `pos`：插入位置迭代器，范围 [Begin(), End()]；pos == End() 时等效于尾部追加。
- 参数 `value`：要插入的值，按拷贝语义构造；检测到自引用时先做临时拷贝。
- 返回：指向新插入元素的迭代器。
- 说明：需要右移后续元素，时间复杂度 O(n)。
#### `List::Insert`（方法）

```cpp
Iterator Insert(Iterator pos, T&& value)
```

在 pos 处插入一个元素（移动语义），返回指向新元素的迭代器。

- 参数 `pos`：插入位置迭代器，范围 [Begin(), End()]。
- 参数 `value`：右值元素，按移动语义构造；若引用本容器元素会先移到独立临时对象。
- 返回：指向新插入元素的迭代器。
- 说明：调用后 value 处于有效但未指定状态；右移后续元素为 O(n)。
#### `List::Insert`（方法）

```cpp
Iterator Insert(Iterator pos, SizeType count, const T& value)
```

在 pos 处插入 count 个 value

- 参数 `pos`：插入位置迭代器，范围 [Begin(), End()]。
- 参数 `count`：要插入的个数；为 0 时不动作并返回 pos。
- 参数 `value`：填充值的常量引用，按拷贝语义写入每个新元素。
- 返回：指向第一个新元素的迭代器；count 为 0 时返回 pos。
#### `List::Emplace`（方法）

```cpp
Iterator Emplace(Iterator pos, Args&&... args)
```

在 pos 处原地构造

- 参数 `pos`：插入位置迭代器，范围 [Begin(), End()]。
- 参数 `args`：转发给 T 构造函数的一组参数。
- 返回：指向新构造元素的迭代器。
- 说明：无临时对象；右移后续元素为 O(n)。
#### `List::Erase`（方法）

```cpp
Iterator Erase(Iterator pos)
```

删除 pos 处元素，返回指向后继的迭代器

- 参数 `pos`：要删除元素的位置迭代器，须在 [Begin(), End()) 内。
- 返回：指向被删元素后继的迭代器；删除末元素时返回 End()。
- 说明：pos 之后的所有迭代器失效，时间复杂度 O(n)。
#### `List::Erase`（方法）

```cpp
Iterator Erase(Iterator first, Iterator last)
```

删除 [first, last)，返回指向后继的迭代器

- 参数 `first`：待删除区间起点迭代器（含）。
- 参数 `last`：待删除区间终点迭代器（不含）；与 first 相等时不动作。
- 返回：指向删除后后继元素的迭代器；删到末尾时返回 End()。
#### `List::RemoveIf`（方法）

```cpp
SizeType RemoveIf(Predicate predicate)
```

删除满足谓词的元素，返回删除个数

- 参数 `predicate`：一元判定函数，返回 true 表示该元素应被删除。
- 返回：实际删除的元素个数。
- 说明：稳定保留未命中元素的相对顺序；线性扫描 O(n)。
#### `List::Swap`（方法）

```cpp
void Swap(List& other) noexcept
```

与 other 交换缓冲区、元素个数与容量，不搬移任何元素。

- 参数 `other`：要交换的另一个列表。
- 说明：noexcept，常数时间；交换后双方的迭代器分别指向对方原先的元素。
#### `List::size`（方法）

```cpp
SizeType size() const noexcept
```

元素个数（等价 `Count()`）。

- 返回：元素个数。
#### `List::empty`（方法）

```cpp
bool empty() const noexcept
```

是否为空（等价 `IsEmpty()`）。

- 返回：为空时 true。
#### `List::begin`（方法）

```cpp
Iterator begin() noexcept
```

起始迭代器（等价 `Begin()`）。

- 返回：迭代器。
#### `List::begin`（方法）

```cpp
ConstIterator begin() const noexcept
```

起始迭代器（等价 `Begin() const`）。

- 返回：迭代器。
#### `List::end`（方法）

```cpp
Iterator end() noexcept
```

末尾迭代器（等价 `End()`）。

- 返回：迭代器。
#### `List::end`（方法）

```cpp
ConstIterator end() const noexcept
```

末尾迭代器（等价 `End() const`）。

- 返回：迭代器。
#### `List::data`（方法）

```cpp
Pointer data() noexcept
```

底层指针（等价 `Data()`）。

- 返回：指针。
#### `List::data`（方法）

```cpp
ConstPointer data() const noexcept
```

底层指针（等价 `Data() const`）。

- 返回：指针。
#### `List::push_back`（方法）

```cpp
void push_back(const T& value)
```

追加元素（等价 `PushBack`）。

- 参数 `value`：值。
#### `List::push_back`（方法）

```cpp
void push_back(T&& value)
```

追加元素（移动，等价 `PushBack`）。

- 参数 `value`：值。
#### `List::emplace_back`（方法）

```cpp
Reference emplace_back(Args&&... args)
```

原地构造尾元素（等价 `EmplaceBack`）。

- 参数 `args`：构造参数。
- 返回：新元素引用。
#### `List::pop_back`（方法）

```cpp
void pop_back() noexcept
```

删除尾元素（等价 `PopBack`）。

#### `List::clear`（方法）

```cpp
void clear() noexcept
```

清空但保留容量（等价 `Clear`）。

#### `List::reserve`（方法）

```cpp
void reserve(SizeType newCapacity)
```

预留容量（等价 `Reserve`）。

- 参数 `newCapacity`：容量。
#### `List::resize`（方法）

```cpp
void resize(SizeType count)
```

调整长度（等价 `Resize`）。

- 参数 `count`：新长度。
#### `List::resize`（方法）

```cpp
void resize(SizeType count, const T& value)
```

调整长度并填充（等价 `Resize`）。

- 参数 `count`：新长度。
- 参数 `value`：填充值。
#### `List::capacity`（方法）

```cpp
SizeType capacity() const noexcept
```

容量（等价 `Capacity()`）。

- 返回：容量。
#### `List::front`（方法）

```cpp
Reference front() noexcept
```

首元素引用（等价 `Front()`）。

- 返回：引用。
#### `List::front`（方法）

```cpp
ConstReference front() const noexcept
```

首元素引用（等价 `Front() const`）。

- 返回：引用。
#### `List::back`（方法）

```cpp
Reference back() noexcept
```

尾元素引用（等价 `Back()`）。

- 返回：引用。
#### `List::back`（方法）

```cpp
ConstReference back() const noexcept
```

尾元素引用（等价 `Back() const`）。

- 返回：引用。
#### `List::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

返回指向首元素的迭代器，支持范围 for 与 STL 算法。

- 返回：指向 dataPointer 的 Iterator；空列表时等于 End()。
#### `List::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

返回指向首元素的常量迭代器。

- 返回：指向 dataPointer 的 ConstIterator；空列表时等于 End()。
#### `List::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

返回指向首元素的常量迭代器（const 语义显式化）。

- 返回：与 const 版 Begin() 相同的 ConstIterator。
#### `List::End`（方法）

```cpp
Iterator End() noexcept
```

返回指向尾后位置的迭代器（最后一个元素的下一位）。

- 返回：dataPointer + Count()；不可解引用。
#### `List::End`（方法）

```cpp
ConstIterator End() const noexcept
```

返回指向尾后位置的常量迭代器。

- 返回：dataPointer + Count() 对应的 ConstIterator；不可解引用。
#### `List::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

返回指向尾后位置的常量迭代器（const 语义显式化）。

- 返回：与 const 版 End() 相同的 ConstIterator。
#### `List::RBegin`（方法）

```cpp
ReverseIterator RBegin() noexcept
```

返回指向最后一个元素的反向迭代器。

- 返回：由 End() 构造的 ReverseIterator；空列表时等于 REnd()。
#### `List::RBegin`（方法）

```cpp
ConstReverseIterator RBegin() const noexcept
```

返回指向最后一个元素的常量反向迭代器。

- 返回：由 const 版 End() 构造的 ConstReverseIterator。
#### `List::REnd`（方法）

```cpp
ReverseIterator REnd() noexcept
```

返回反向遍历的结束迭代器（首元素之前）。

- 返回：由 Begin() 构造的 ReverseIterator；不可解引用。
#### `List::REnd`（方法）

```cpp
ConstReverseIterator REnd() const noexcept
```

返回常量反向遍历的结束迭代器（首元素之前）。

- 返回：由 Begin() 构造的 ConstReverseIterator；不可解引用。
#### `List::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断列表是否不含任何元素。

- 返回：Count() 为 0 时返回 true，否则 false。
#### `List::Count`（方法）

```cpp
SizeType Count() const noexcept
```

获取当前元素个数。

- 返回：elementCount，恒不小于 0 且不大于 Capacity()。
#### `List::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

获取已分配缓冲区可容纳的元素数量。

- 返回：capacityValue，通常大于或等于 Count()。
#### `List::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

获取分配器理论上能容纳的最大元素数。

- 返回：AllocatorTraits::MaxSize()；请求超过该值时扩容会被限制。
#### `List::AsSpan`（方法）

```cpp
Span<T> AsSpan() noexcept
```

转为覆盖全部元素的 Span 视图，与原列表共享存储。

- 返回：长度为 Count() 的 Span<T>；空列表得到空 Span。
- 说明：视图不延长底层缓冲区寿命，扩容后不可继续使用。
#### `List::AsSpan`（方法）

```cpp
Span<const T> AsSpan() const noexcept
```

转为覆盖全部元素的只读 Span 视图，与原列表共享存储。

- 返回：长度为 Count() 的 Span<const T>。
#### `List::Add`（方法）

```cpp
void Add(const T& value)
```

对应 List<T>.Add

- 参数 `value`：要追加的元素，按拷贝语义构造。
- 说明：等价于 PushBack(value)，均摊 O(1)。
#### `List::Add`（方法）

```cpp
void Add(T&& value)
```

对应 List<T>.Add（移动重载）

- 参数 `value`：要追加的右值元素，按移动语义构造，调用后处于有效但未指定状态。
#### `List::AddRange`（方法）

```cpp
void AddRange(const List& items)
```

对应 List<T>.AddRange

- 参数 `items`：源列表，其元素按拷贝语义追加到本列表末尾；源列表保持不变。
- 说明：等价于 PushRange(items.Data(), items.Count())。
#### `List::AddRange`（方法）

```cpp
void AddRange(List&& items)
```

右值重载：逐元素移动，源列表随后被清空（避免一次深拷贝）

- 参数 `items`：右值源列表，元素被逐个移动进来，调用后 Count() 为 0。
- 说明：不支持自追加（items 即 *this）。
#### `List::AddRange`（方法）

```cpp
void AddRange(const T* items, SizeType count)
```

批量追加数组中的 count 个元素。

- 参数 `items`：源数组指针，须指向至少 count 个有效元素。
- 参数 `count`：要追加的元素个数；为 0 时不动作。
- 说明：一次扩容、一次搬移，比循环 PushBack 高效。
#### `List::AddRange`（方法）

```cpp
void AddRange(std::initializer_list<T> items)
```

对应 List<T>.AddRange(IEnumerable<T>)，花括号写法即可

- 参数 `items`：初始化列表，元素按出现顺序追加。
#### `List::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

对应 List<T>.Contains

- 参数 `value`：要查找的目标值，按 operator== 逐个比较。
- 返回：存在与 value 相等的元素时返回 true，否则 false。
- 说明：线性扫描，时间复杂度 O(n)。
#### `List::IndexOf`（方法）

```cpp
Int32 IndexOf(const T& value) const
```

对应 List<T>.IndexOf：未找到返回 -1（而不是 InvalidIndex）

- 参数 `value`：要查找的目标值，从头到尾用 operator== 比较。
- 返回：首个匹配元素的下标（0 基）；未找到返回 -1。
- 说明：线性扫描，时间复杂度 O(n)。
#### `List::IndexOf`（方法）

```cpp
Int32 IndexOf(const T& value, Int32 startIndex) const
```

从 startIndex 起向后查找 value，返回首个匹配下标。

- 参数 `value`：要查找的目标值。
- 参数 `startIndex`：起始下标（含）；小于 0 或不小于 Count() 时直接返回 -1。
- 返回：首个匹配下标；未找到或起点非法返回 -1。
#### `List::LastIndexOf`（方法）

```cpp
Int32 LastIndexOf(const T& value) const
```

对应 List<T>.LastIndexOf

- 参数 `value`：要查找的目标值。
- 返回：最后一个匹配元素的下标；未找到返回 -1。
- 说明：从尾部向前扫描。
#### `List::Insert`（方法）

```cpp
void Insert(Int32 index, const T& value)
```

对应 List<T>.Insert(int, T)

- 参数 `index`：插入位置下标，范围 [0, Count()]；index == Count() 时尾部追加，越界抛 std::out_of_range。
- 参数 `value`：要插入的元素，按拷贝语义构造。
- 说明：无返回值；需右移后续元素，O(n)。
#### `List::Insert`（方法）

```cpp
void Insert(Int32 index, T&& value)
```

在指定下标处插入元素（移动语义）。

- 参数 `index`：插入位置下标，范围 [0, Count()]；越界抛 std::out_of_range。
- 参数 `value`：右值元素，按移动语义构造，调用后处于有效但未指定状态。
- 说明：无返回值；需右移后续元素，O(n)。
#### `List::InsertRange`（方法）

```cpp
void InsertRange(Int32 index, const List& items)
```

对应 List<T>.InsertRange(int, IEnumerable<T>)

- 参数 `index`：插入位置下标，范围 [0, Count()]；越界抛 std::out_of_range。
- 参数 `items`：源列表，其元素按拷贝语义插入；源列表为空时不动作。
- 说明：index == Count() 时等效于追加。
#### `List::InsertRange`（方法）

```cpp
void InsertRange(Int32 index, List&& items)
```

右值重载：把 items 的元素移动进来（源列表被清空）

- 参数 `index`：插入位置下标，范围 [0, Count()]；越界抛 std::out_of_range。
- 参数 `items`：右值源列表，元素被逐个移动进来后 Count() 归零。
- 说明：源列表为空时不动作。
#### `List::RemoveAt`（方法）

```cpp
void RemoveAt(Int32 index)
```

对应 List<T>.RemoveAt

- 参数 `index`：要删除元素的下标，范围 [0, Count())；越界抛 std::out_of_range。
- 说明：无返回值；需左移后续元素，O(n)。
#### `List::RemoveRange`（方法）

```cpp
void RemoveRange(Int32 index, Int32 count)
```

对应 List<T>.RemoveRange(int, int)

- 参数 `index`：待删除区间起点，范围 [0, Count()]。
- 参数 `count`：要删除的个数，须满足 index + count <= Count() 且非负；为 0 时不动作。
- 说明：无返回值；参数非法时抛 std::out_of_range。
#### `List::Remove`（方法）

```cpp
bool Remove(const T& value)
```

对应 List<T>.Remove：删除第一个匹配项，返回是否删掉了

- 参数 `value`：要删除的目标值，按 operator== 匹配。
- 返回：找到并删除了首个匹配元素返回 true，未找到返回 false。
- 说明：至多删除一个元素。
#### `List::RemoveAll`（方法）

```cpp
Int32 RemoveAll(TPredicate predicate)
```

对应 List<T>.RemoveAll

- 参数 `predicate`：一元判定函数，返回 true 的元素会被删除。
- 返回：实际删除的元素个数。
- 说明：保留未命中元素的相对顺序，等价于 RemoveIf。
#### `List::Reverse`（方法）

```cpp
void Reverse()
```

对应 List<T>.Reverse：反转整个列表

- 说明：无返回值；原地以移动语义交换首尾对称位置，时间复杂度 O(n)。
#### `List::Reverse`（方法）

```cpp
void Reverse(Int32 index, Int32 count)
```

对应 List<T>.Reverse(index, count)：只反转指定区间

- 参数 `index`：区间起点下标，范围 [0, Count()]。
- 参数 `count`：区间长度，须非负且满足 index + count <= Count()。
- 说明：无返回值；参数非法时抛 std::out_of_range。
#### `List::Sort`（方法）

```cpp
void Sort(Int32 index, Int32 count, TComparison comparison)
```

对应 List<T>.Sort(index, count, IComparer<T>)：只排序指定区间

- 参数 `index`：区间起点下标，范围 [0, Count()]。
- 参数 `count`：区间长度，须非负且满足 index + count <= Count()。
- 参数 `comparison`：严格弱序比较器（返回 a < b）。
- 说明：无返回值；comparison 不满足严格弱序时排序结果未定义。
#### `List::Sort`（方法）

```cpp
void Sort()
```

对应 List<T>.Sort()

- 说明：无返回值；按 ASL::Less<T> 升序原地排序。
#### `List::Sort`（方法）

```cpp
void Sort(TComparison comparison)
```

对应 List<T>.Sort(IComparer<T>)（传 lambda 或比较器对象）

- 参数 `comparison`：严格弱序比较器，返回 a < b。
- 说明：无返回值；排序整个列表。
#### `List::ForEach`（方法）

```cpp
void ForEach(TAction action) const
```

对应 List<T>.ForEach

- 参数 `action`：对每个元素调用的一元函数，按从头到尾顺序执行。
- 说明：无返回值；action 接收 const T&。
#### `List::Exists`（方法）

```cpp
bool Exists(TPredicate predicate) const
```

对应 List<T>.Exists

- 参数 `predicate`：一元判定函数，返回 true 表示元素满足条件。
- 返回：至少一个元素满足 predicate 时返回 true；空列表返回 false。
#### `List::TrueForAll`（方法）

```cpp
bool TrueForAll(TPredicate predicate) const
```

对应 List<T>.TrueForAll

- 参数 `predicate`：一元判定函数，返回 true 表示元素满足条件。
- 返回：所有元素都满足 predicate 时返回 true；空列表按约定返回 true。
#### `List::Find`（方法）

```cpp
T Find(TPredicate predicate) const
```

对应 List<T>.Find：找不到时返回 T 的默认值

- 参数 `predicate`：一元判定函数，返回 true 表示元素满足条件。
- 返回：首个匹配元素的副本；未找到返回 T()（默认值）。
- 说明：要求 T 可默认构造；无法区分「未找到」与「找到的默认值」元素。
#### `List::FindIndex`（方法）

```cpp
Int32 FindIndex(Int32 startIndex, TPredicate predicate) const
```

对应 List<T>.FindIndex(startIndex, predicate)

- 参数 `startIndex`：起始下标。
- 参数 `predicate`：判定函数。
- 返回：首个匹配下标；未找到返回 -1。
#### `List::FindIndex`（方法）

```cpp
Int32 FindIndex(Int32 startIndex, Int32 count, TPredicate predicate) const
```

对应 List<T>.FindIndex(startIndex, count, predicate)

- 参数 `startIndex`：起始下标。
- 参数 `count`：检查的元素个数。
- 参数 `predicate`：判定函数。
- 返回：首个匹配下标；未找到返回 -1。
#### `List::FindIndex`（方法）

```cpp
Int32 FindIndex(TPredicate predicate) const
```

对应 List<T>.FindIndex(predicate)

- 参数 `predicate`：一元判定函数，返回 true 表示元素满足条件。
- 返回：首个匹配元素的下标；未找到返回 -1。
#### `List::FindLast`（方法）

```cpp
T FindLast(TPredicate predicate) const
```

对应 List<T>.FindLast：从末尾反向查找，找不到返回默认值

- 参数 `predicate`：判定函数。
- 返回：最后一个匹配元素。
#### `List::FindLastIndex`（方法）

```cpp
Int32 FindLastIndex(TPredicate predicate) const
```

对应 List<T>.FindLastIndex(predicate)

- 参数 `predicate`：判定函数。
- 返回：最后一个匹配下标；未找到返回 -1。
#### `List::FindLastIndex`（方法）

```cpp
Int32 FindLastIndex(Int32 startIndex, TPredicate predicate) const
```

对应 List<T>.FindLastIndex(startIndex, predicate)

- 参数 `startIndex`：反向搜索的起点（含）。
- 参数 `predicate`：判定函数。
- 返回：最后一个匹配下标；未找到返回 -1。
#### `List::FindLastIndex`（方法）

```cpp
Int32 FindLastIndex(Int32 startIndex, Int32 count, TPredicate predicate) const
```

对应 List<T>.FindLastIndex(startIndex, count, predicate)

- 参数 `startIndex`：反向搜索的起点（含）。
- 参数 `count`：检查的元素个数。
- 参数 `predicate`：判定函数。
- 返回：最后一个匹配下标；未找到返回 -1。
#### `List::FindAll`（方法）

```cpp
List FindAll(TPredicate predicate) const
```

对应 List<T>.FindAll

- 参数 `predicate`：一元判定函数，返回 true 表示元素应被收集。
- 返回：由所有匹配元素副本组成的新列表，保持原有顺序。
#### `List::ConvertAll`（方法）

```cpp
auto ConvertAll(TConverter converter) const
```

对应 List<T>.ConvertAll

- 参数 `converter`：把 const T& 转换为目标类型的函数或 lambda。
- 返回：List<Target>，元素按原顺序排列；目标类型由 converter 的返回类型推导。
#### `List::GetRange`（方法）

```cpp
List GetRange(Int32 index, Int32 count) const
```

对应 List<T>.GetRange

- 参数 `index`：区间起点下标，范围 [0, Count()]。
- 参数 `count`：要复制的元素个数，须非负且满足 index + count <= Count()。
- 返回：含指定区间元素副本的新列表。
- 说明：参数非法时抛 std::out_of_range。
#### `List::BinarySearch`（方法）

```cpp
Int32 BinarySearch(const T& value) const
```

对应 List<T>.BinarySearch（要求已按默认比较器升序）

- 参数 `value`：待查找的值。
- 返回：找到时返回下标；未找到返回插入点下标按位取反（.NET 口径）。
- 说明：列表无序时结果未定义；时间复杂度 O(log n)。
#### `List::BinarySearch`（方法）

```cpp
Int32 BinarySearch(const T& value, TLess less) const
```

对应 List<T>.BinarySearch(T, IComparer<T>)

- 参数 `value`：待查找的值。
- 参数 `less`：严格弱序比较器（返回 a < b）。
- 返回：找到时返回下标；未找到返回插入点下标按位取反。
#### `List::BinarySearch`（方法）

```cpp
Int32 BinarySearch(Int32 index, Int32 count, const T& value, TLess less) const
```

对应 List<T>.BinarySearch(index, count, T, IComparer<T>)

- 参数 `index`：区间起点。
- 参数 `count`：区间长度。
- 参数 `value`：待查找的值。
- 参数 `less`：严格弱序比较器（返回 a < b）。
- 返回：找到时返回下标；未找到返回插入点下标按位取反。
#### `List::SetCapacity`（方法）

```cpp
void SetCapacity(SizeType newCapacity)
```

对应 List<T>.Capacity 的写入口（.NET 里是可写属性）

- 参数 `newCapacity`：期望容量，不得小于 Count()；小于 Count() 时抛 std::out_of_range。
- 说明：无返回值；实际容量可能因分配策略大于请求值。
#### `List::TrimExcess`（方法）

```cpp
void TrimExcess()
```

对应 List<T>.TrimExcess

- 说明：无返回值；等价于 ShrinkToFit，容量大于元素个数时重新分配。
#### `List::EnsureCapacity`（方法）

```cpp
SizeType EnsureCapacity(SizeType capacity)
```

对应 List<T>.EnsureCapacity：保证容量不小于 capacity，并返回实际容量。

- 参数 `capacity`：期望的最小容量。
- 返回：调用结束时的容量。
#### `List::CopyTo`（方法）

```cpp
void CopyTo(T* destination) const
```

对应 List<T>.CopyTo(T[])：从目标数组 0 号位开始整表复制。

- 参数 `destination`：目标数组指针，可用空间至少为 Count() 个元素。
- 说明：无返回值；调用方需保证目标容量足够，本重载不校验。
#### `List::CopyTo`（方法）

```cpp
void CopyTo(Int32 index, T* destination, Int32 arrayIndex, Int32 count) const
```

对应 List<T>.CopyTo(int, T[], int, int)：复制指定区间。

- 参数 `index`：源列表起始下标。
- 参数 `destination`：目标数组。
- 参数 `arrayIndex`：目标数组起始下标。
- 参数 `count`：复制元素个数。
- 说明：无返回值；destination 为 nullptr 时抛 std::invalid_argument，区间越界抛 std::out_of_range。
#### `List::CopyTo`（方法）

```cpp
void CopyTo(T* destination, Int32 arrayIndex) const
```

对应 List<T>.CopyTo(T[], int)：把整表复制到目标数组的指定下标处。

- 参数 `destination`：目标数组指针，不得为 nullptr，可用空间至少为 arrayIndex + Count()。
- 参数 `arrayIndex`：目标数组的起始写入下标，不得为负。
- 说明：无返回值；空指针抛 std::invalid_argument，空间不足抛 std::out_of_range。
#### `List::ToArray`（方法）

```cpp
List ToArray() const
```

对应 List<T>.ToArray：返回一份独立副本

- 返回：当前列表的独立副本，修改它不影响原列表。
- 说明：与 .NET 返回 T[] 不同，此处返回的是 List<T>。
#### `List::operator`（方法）

```cpp
bool operator==(const List& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `List::operator`（方法）

```cpp
bool operator!=(const List& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `List::PushRange`（方法）

```cpp
void PushRange(const T* source, SizeType count)
```

尾部批量追加 count 个元素（一次扩容、一次搬移，比逐个 PushBack 快）

- 参数 `source`：源数组指针，须指向至少 count 个有效元素；指向本容器内部时会先复制到临时列表。
- 参数 `count`：要追加的元素个数；为 0 时不动作。
- 说明：无返回值；检测到自引用时会有额外拷贝开销。
#### `Swap`（方法）

```cpp
inline void Swap(List<T, Allocator>& lhs, List<T, Allocator>& rhs) noexcept
```

交换两个 List 的缓冲区、元素个数与容量。

- 参数 `lhs`：第一个列表，交换后持有 rhs 原先的内容。
- 参数 `rhs`：第二个列表，交换后持有 lhs 原先的内容。
- 说明：noexcept，常数时间；等价于 lhs.Swap(rhs)。
## ASL/Collections/MergeAdjacentRanges.h

#### `MergeAdjacentRanges`（类型）

```cpp
class MergeAdjacentRanges final {
```

相邻区间归并工具。

#### `MergeAdjacentRanges::MergeAdjacentRanges`（方法）

```cpp
MergeAdjacentRanges()
```

静态类，禁止实例化。

#### `MergeAdjacentRanges::Merge`（方法）

```cpp
static SizeType Merge(const Int32* starts, const Int32* ends, SizeType count, Int32* outStarts, Int32* outEnds)
```

归并按起点升序排列且闭口的重叠或相邻整数区间。

- 参数 `starts`：区间起点数组。
- 参数 `ends`：区间终点数组（含端点）。
- 参数 `count`：区间个数。
- 参数 `outStarts`：输出起点数组。
- 参数 `outEnds`：输出终点数组。
- 返回：归并后区间个数。
## ASL/Collections/OrderedDictionary.h

#### `OrderedDictionary`（类型）

```cpp
class OrderedDictionary {
```

类型 `OrderedDictionary`：职责与用法见下列公开成员。

#### `OrderedDictionary::KeyValuePair`（类型）

```cpp
struct KeyValuePair {
```

类型 `KeyValuePair`：职责与用法见下列公开成员。

#### `OrderedDictionary::KeyValuePair::KeyValuePair`（方法）

```cpp
KeyValuePair()
```

提供 `KeyValuePair` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::KeyValuePair::KeyValuePair`（方法）

```cpp
KeyValuePair(const TKey& key, const TValue& value) : Key(key) , Value(value)
```

提供 `KeyValuePair` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::KeyType`（别名）

```cpp
using KeyType = TKey
```

别名 `KeyType`：等价于声明中的目标类型。

#### `OrderedDictionary::ValueType`（别名）

```cpp
using ValueType = TValue
```

别名 `ValueType`：等价于声明中的目标类型。

#### `OrderedDictionary::EntryType`（别名）

```cpp
using EntryType = KeyValuePair
```

别名 `EntryType`：等价于声明中的目标类型。

#### `OrderedDictionary::Iterator`（别名）

```cpp
using Iterator = KeyValuePair*
```

别名 `Iterator`：等价于声明中的目标类型。

#### `OrderedDictionary::ConstIterator`（别名）

```cpp
using ConstIterator = const KeyValuePair*
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `OrderedDictionary::OrderedDictionary`（方法）

```cpp
OrderedDictionary()
```

提供 `OrderedDictionary` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::OrderedDictionary`（方法）

```cpp
explicit OrderedDictionary(SizeType initialCapacity)
```

提供 `OrderedDictionary` 相关的功能；具体语义见实现。

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `OrderedDictionary::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OrderedDictionary::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::EnsureCapacity`（方法）

```cpp
void EnsureCapacity(SizeType capacity)
```

提供 `EnsureCapacity` 相关的功能；具体语义见实现。

- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::Add`（方法）

```cpp
void Add(const TKey& key, const TValue& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::TryAdd`（方法）

```cpp
bool TryAdd(const TKey& key, const TValue& value)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `OrderedDictionary::Insert`（方法）

```cpp
void Insert(SizeType position, const TKey& key, const TValue& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `position`：其类型与用途由方法签名决定。
- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType position)
```

移除 `RemoveAt` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const TKey& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OrderedDictionary::TryGetValue`（方法）

```cpp
bool TryGetValue(const TKey& key, TValue& value) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `OrderedDictionary::IndexOf`（方法）

```cpp
SizeType IndexOf(const TKey& key) const
```

返回插入顺序中的下标；不存在返回 InvalidIndex

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `OrderedDictionary::GetAt`（方法）

```cpp
const KeyValuePair& GetAt(SizeType position) const
```

获取 `GetAt` 对应的值；只读，不改变对象状态。

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `OrderedDictionary::KeyAt`（方法）

```cpp
const TKey& KeyAt(SizeType position) const
```

提供 `KeyAt` 相关的功能；具体语义见实现。

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::ValueAt`（方法）

```cpp
const TValue& ValueAt(SizeType position) const
```

提供 `ValueAt` 相关的功能；具体语义见实现。

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::SetAt`（方法）

```cpp
void SetAt(SizeType position, const TValue& value)
```

设置 `SetAt` 对应的值；校验与副作用见实现。

- 参数 `position`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::At`（方法）

```cpp
const TValue& At(const TKey& key) const
```

只读访问；键不存在抛 KeyNotFoundException（不会插入）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::operator`（方法）

```cpp
TValue& operator[](const TKey& key)
```

C++ 习惯：读不存在的键时插入默认值，可直接当 setter 用

#### `OrderedDictionary::Keys`（方法）

```cpp
List<TKey> Keys() const
```

提供 `Keys` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::Values`（方法）

```cpp
List<TValue> Values() const
```

提供 `Values` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::begin`（方法）

```cpp
Iterator begin() noexcept
```

提供 `begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::end`（方法）

```cpp
Iterator end() noexcept
```

提供 `end` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::begin`（方法）

```cpp
ConstIterator begin() const noexcept
```

提供 `begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OrderedDictionary::end`（方法）

```cpp
ConstIterator end() const noexcept
```

提供 `end` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Collections::OrderedDictionary`（别名）

```cpp
using Collections::OrderedDictionary
```

别名 `Collections::OrderedDictionary`：等价于声明中的目标类型。

## ASL/Collections/PackedBitset.h

#### `PackedBitset`（类型）

```cpp
class PackedBitset {
```

固定长度打包位集：逻辑位数在构造时确定，可 Resize；尾部无效位恒为 0。

#### `PackedBitset::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

位与下标类型别名，与 ASL 其它容器保持一致。

#### `PackedBitset::UInt64`（别名）

```cpp
using UInt64 = ASL::UInt64
```

位字类型别名，固定为 64 位无符号整数。

#### `PackedBitset::PackedBitset`（方法）

```cpp
explicit PackedBitset(SizeType bitCount) : bitCount(bitCount) , words((bitCount + 63u) / 64u, static_cast<UInt64>(0))
```

构造含 bitCount 个逻辑位的位集，所有位初始化为 0；bitCount 为 0 时无存储开销。

- 参数 `bitCount`：逻辑位数。
#### `PackedBitset::Set`（方法）

```cpp
void Set(SizeType index)
```

把指定位置为 1；尾位不在逻辑范围内，故不会破坏不变式。

- 参数 `index`：位下标，必须小于 BitCount()。
#### `PackedBitset::Clear`（方法）

```cpp
void Clear(SizeType index)
```

把指定位置为 0。

- 参数 `index`：位下标，必须小于 BitCount()。
#### `PackedBitset::Flip`（方法）

```cpp
void Flip(SizeType index)
```

翻转指定位；因访问前已校验下标，翻转不会触及尾部无效位。

- 参数 `index`：位下标，必须小于 BitCount()。
#### `PackedBitset::Test`（方法）

```cpp
bool Test(SizeType index) const
```

读取指定位是否为 1。

- 参数 `index`：位下标，必须小于 BitCount()。
- 返回：该位为 1 返回 true，否则返回 false。
#### `PackedBitset::operator`（方法）

```cpp
bool operator[](SizeType index) const
```

Test 的 operator[] 形式，语义与 Test 完全一致。

- 参数 `index`：位下标，必须小于 BitCount()。
- 返回：该位为 1 返回 true，否则返回 false。
#### `PackedBitset::SetAll`（方法）

```cpp
void SetAll()
```

把所有逻辑位置为 1；先填满全 1 字，再掩掉尾位以维持不变式。

#### `PackedBitset::ClearAll`（方法）

```cpp
void ClearAll() noexcept
```

把所有逻辑位置为 0。

#### `PackedBitset::And`（方法）

```cpp
bool And(const PackedBitset& other)
```

按位与；尺寸不等时直接返回 false，自身保持不变。

- 参数 `other`：另一个位集，必须与自身 BitCount() 相同。
- 返回：尺寸一致并完成运算返回 true，否则返回 false。
#### `PackedBitset::Or`（方法）

```cpp
bool Or(const PackedBitset& other)
```

按位或；尺寸不等时直接返回 false，自身保持不变。

- 参数 `other`：另一个位集，必须与自身 BitCount() 相同。
- 返回：尺寸一致并完成运算返回 true，否则返回 false。
#### `PackedBitset::Xor`（方法）

```cpp
bool Xor(const PackedBitset& other)
```

按位异或；尺寸不等时直接返回 false，自身保持不变。

- 参数 `other`：另一个位集，必须与自身 BitCount() 相同。
- 返回：尺寸一致并完成运算返回 true，否则返回 false。
#### `PackedBitset::Count`（方法）

```cpp
SizeType Count() const noexcept
```

统计置位数量（popcount）；尾位恒为 0，故无需再做掩码。

- 返回：值为 1 的逻辑位个数。
#### `PackedBitset::Any`（方法）

```cpp
bool Any() const noexcept
```

是否存在至少一个置位（找到即返回，不扫完整数组）。

- 返回：有任一位置为 1 返回 true。
#### `PackedBitset::None`（方法）

```cpp
bool None() const noexcept
```

是否全部为 0（零位位集也算空）。

- 返回：没有任何置位返回 true。
#### `PackedBitset::FindFirstSet`（方法）

```cpp
SizeType FindFirstSet() const noexcept
```

第一个置位的下标。

- 返回：最小置位下标；没有置位返回 `InvalidIndex`。
#### `PackedBitset::FindNextSet`（方法）

```cpp
SizeType FindNextSet(SizeType from) const noexcept
```

从 from（含）开始查找第一个置位。

- 参数 `from`：起始下标。
- 返回：置位下标；from 越界或其后没有置位返回 `InvalidIndex`。
#### `PackedBitset::IsSubsetOf`（方法）

```cpp
bool IsSubsetOf(const PackedBitset& other) const noexcept
```

是否所有置位都包含在 other 中（尺寸必须相同）。

- 参数 `other`：另一个位集。
- 返回：尺寸一致且无多余置位返回 true。
#### `PackedBitset::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

返回逻辑位数。

- 返回：构造或最近一次 Resize 指定的位数。
#### `PackedBitset::Resize`（方法）

```cpp
void Resize(SizeType newBitCount)
```

改变逻辑位数，保留原有下标仍有效的位，新增位一律为 0；缩小时被裁掉的位丢失。 先调整字数组再重算尾掩码：缩小后原本有效的尾位会变成无效位，必须清零。

- 参数 `newBitCount`：新的逻辑位数。
## ASL/Collections/PairingHeap.h

#### `PairingHeap`（类型）

```cpp
class PairingHeap final {
```

配对堆（最小堆，可并堆）。

- 类型参数 `T`：元素类型。
- 类型参数 `TCompare`：严格弱序比较器，默认 std::less。
#### `PairingHeap::PairingHeap`（方法）

```cpp
PairingHeap()
```

构造空堆。

#### `PairingHeap::PairingHeap`（方法）

```cpp
PairingHeap(const PairingHeap&)
```

禁止拷贝。

#### `PairingHeap::operator`（方法）

```cpp
PairingHeap& operator=(const PairingHeap&)
```

禁止拷贝赋值。

#### `PairingHeap::PairingHeap`（方法）

```cpp
PairingHeap(PairingHeap&& other) noexcept : root_(other.root_) , owned_(std::move(other.owned_)) , freeList_(std::move(other.freeList_)) , count_(other.count_) , compare_(other.compare_)
```

移动构造。

- 参数 `other`：源堆。
#### `PairingHeap::operator`（方法）

```cpp
PairingHeap& operator=(PairingHeap&& other) noexcept
```

移动赋值。

- 参数 `other`：源堆。
- 返回：自身引用。
#### `PairingHeap::~PairingHeap`（方法）

```cpp
~PairingHeap()
```

析构：迭代释放全部节点。

#### `PairingHeap::Push`（方法）

```cpp
void Push(const T& value)
```

压入元素。

- 参数 `value`：元素值。
#### `PairingHeap::Pop`（方法）

```cpp
bool Pop(T& output)
```

弹出最小元素。

- 参数 `output`：被弹出的值。
- 返回：堆非空返回 true。
#### `PairingHeap::Top`（方法）

```cpp
bool Top(T& output) const
```

读取最小元素。

- 参数 `output`：最小值。
- 返回：堆非空返回 true。
#### `PairingHeap::Merge`（方法）

```cpp
void Merge(PairingHeap& other)
```

与另一个堆合并。

- 参数 `other`：源堆；合并后清空。
#### `PairingHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：堆大小。
#### `PairingHeap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空堆返回 true。
#### `PairingHeap::Clear`（方法）

```cpp
void Clear()
```

清空堆。

## ASL/Collections/PartitionIndex.h

#### `PartitionIndex`（类型）

```cpp
class PartitionIndex final {
```

偶奇稳定分区工具。

#### `PartitionIndex::PartitionIndex`（方法）

```cpp
PartitionIndex()
```

静态类，禁止实例化。

#### `PartitionIndex::Apply`（方法）

```cpp
static SizeType Apply(Int32* data, SizeType count)
```

把数组中的偶数稳定移到前面、奇数移到后面，原地完成。

- 参数 `data`：待分区数组。
- 参数 `count`：元素个数。
- 返回：偶数元素个数。
## ASL/Collections/PersistentSegmentTree.h

#### `PersistentSegmentTree`（类型）

```cpp
class PersistentSegmentTree final {
```

持久化线段树：点更新生成新版本，可查询任意历史版本区间和。

- 类型参数 `T`：区间和类型，需可默认构造、可加。
#### `PersistentSegmentTree::Build`（方法）

```cpp
void Build(Iterator first, Iterator last)
```

从一段元素建树，生成版本 0。

- 参数 `first`：首元素。
- 参数 `last`：尾后元素。
- 类型参数 `Iterator`：随机访问迭代器类型。
#### `PersistentSegmentTree::Update`（方法）

```cpp
SizeType Update(SizeType baseVersion, SizeType index, const T& value)
```

基于指定版本做点更新，产生一个新版本。

- 参数 `baseVersion`：源版本号。
- 参数 `index`：待更新元素下标。
- 参数 `value`：新值。
- 返回：新版本号；参数非法时返回当前版本数（表示未产生新版本）。
#### `PersistentSegmentTree::Query`（方法）

```cpp
bool Query(SizeType version, SizeType left, SizeType right, T& output) const
```

查询指定版本在闭区间 [left,right] 上的和。

- 参数 `version`：版本号。
- 参数 `left`：左端（含）。
- 参数 `right`：右端（含）。
- 参数 `output`：区间和。
- 返回：版本合法且区间有效返回 true。
#### `PersistentSegmentTree::QueryAll`（方法）

```cpp
T QueryAll(SizeType version) const
```

查询某版本整段和。

- 参数 `version`：版本号。
- 返回：整段和；版本非法返回零值。
#### `PersistentSegmentTree::VersionCount`（方法）

```cpp
SizeType VersionCount() const noexcept
```

版本数量（含版本 0）。

- 返回：当前版本数。
#### `PersistentSegmentTree::Length`（方法）

```cpp
SizeType Length() const noexcept
```

元素个数。

- 返回：建树时元素数量。
## ASL/Collections/PersistentStructures.h

#### `PersistentStack`（类型）

```cpp
class PersistentStack final {
```

持久化栈：版本化、路径复制共享。

- 类型参数 `T`：元素类型。
#### `PersistentStack::PersistentStack`（方法）

```cpp
PersistentStack()
```

构造：含一个空版本 0。

#### `PersistentStack::Push`（方法）

```cpp
SizeType Push(SizeType fromVersion, const T& value)
```

从某版本压栈，返回新版本下标。

- 参数 `fromVersion`：源版本。
- 参数 `value`：元素值。
- 返回：新版本下标；源版本非法返回 npos。
#### `PersistentStack::Top`（方法）

```cpp
bool Top(SizeType version, T& output) const
```

读取某版本的栈顶。

- 参数 `version`：版本下标。
- 参数 `output`：栈顶值。
- 返回：版本合法且非空返回 true。
#### `PersistentStack::Count`（方法）

```cpp
SizeType Count(SizeType version) const
```

某版本的栈深。

- 参数 `version`：版本下标。
- 返回：栈深；非法版本返回 0。
#### `PersistentStack::VersionCount`（方法）

```cpp
SizeType VersionCount() const noexcept
```

版本数量（含空版本 0）。

#### `PersistentStack::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

节点池大小（用于共享率观察）。

#### `PersistentTrie`（类型）

```cpp
class PersistentTrie final {
```

持久化二进制 Trie（UInt32 -> Int64）。

#### `PersistentTrie::PersistentTrie`（方法）

```cpp
PersistentTrie()
```

构造：含一个空版本。

#### `PersistentTrie::Set`（方法）

```cpp
SizeType Set(SizeType fromVersion, UInt32 key, Int64 value)
```

设置键值，产生新版本。

- 参数 `fromVersion`：源版本。
- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新版本下标；源版本非法返回 npos。
#### `PersistentTrie::Get`（方法）

```cpp
bool Get(SizeType version, UInt32 key, Int64& output) const
```

读取键值。

- 参数 `version`：版本下标。
- 参数 `key`：键。
- 参数 `output`：输出值。
- 返回：键存在返回 true。
#### `PersistentTrie::VersionCount`（方法）

```cpp
SizeType VersionCount() const noexcept
```

版本数量（含空版本 0）。

#### `PersistentTrie::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

节点池大小（用于观察共享率）。

#### `PersistentUnionFind`（类型）

```cpp
class PersistentUnionFind final {
```

可持久化并查集：每次合并产生新版本，历史版本可查连通性。

#### `PersistentUnionFind::PersistentUnionFind`（方法）

```cpp
explicit PersistentUnionFind(SizeType count) : count_(count)
```

构造含 n 个独立元素的并查集（版本 0）。

- 参数 `count`：元素数量。
#### `PersistentUnionFind::Merge`（方法）

```cpp
SizeType Merge(SizeType baseVersion, SizeType a, SizeType b)
```

基于指定版本合并两个元素，产生新版本。

- 参数 `baseVersion`：源版本号。
- 参数 `a`：元素 a。
- 参数 `b`：元素 b。
- 返回：新版本号；参数非法时返回当前版本数（未产生新版本）。
#### `PersistentUnionFind::Connected`（方法）

```cpp
bool Connected(SizeType version, SizeType a, SizeType b) const
```

查询某版本中两个元素是否连通。

- 参数 `version`：版本号。
- 参数 `a`：元素 a。
- 参数 `b`：元素 b。
- 返回：连通返回 true；参数非法返回 false。
#### `PersistentUnionFind::ComponentSize`（方法）

```cpp
SizeType ComponentSize(SizeType version, SizeType x) const
```

查询某版本中某元素所在集合大小。

- 参数 `version`：版本号。
- 参数 `x`：元素下标。
- 返回：集合大小；参数非法返回 0。
#### `PersistentUnionFind::VersionCount`（方法）

```cpp
SizeType VersionCount() const noexcept
```

版本数量（含版本 0）。

- 返回：当前版本数。
#### `PersistentUnionFind::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数量。

- 返回：构造时的元素个数。
#### `RollbackUnionFind`（类型）

```cpp
class RollbackUnionFind final {
```

可回滚并查集。

#### `RollbackUnionFind::RollbackUnionFind`（方法）

```cpp
explicit RollbackUnionFind(SizeType count)
```

构造并查集。

- 参数 `count`：元素数。
#### `RollbackUnionFind::Snapshot`（方法）

```cpp
SizeType Snapshot() const noexcept
```

取当前快照 token。

- 返回：可传给 Rollback 的 token。
#### `RollbackUnionFind::Unite`（方法）

```cpp
bool Unite(SizeType a, SizeType b)
```

合并两个元素所在集合。

- 参数 `a`：元素 a。
- 参数 `b`：元素 b。
- 返回：发生合并返回 true；已在同一集合或越界返回 false。
#### `RollbackUnionFind::Connected`（方法）

```cpp
bool Connected(SizeType a, SizeType b) const noexcept
```

判断连通性。

- 参数 `a`：元素 a。
- 参数 `b`：元素 b。
- 返回：连通返回 true；越界返回 false。
#### `RollbackUnionFind::Rollback`（方法）

```cpp
bool Rollback(SizeType token)
```

回滚到某快照。

- 参数 `token`：Snapshot 返回的 token。
- 返回：合法返回 true。
#### `RollbackUnionFind::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

## ASL/Collections/PersistentVector.h

#### `PersistentVector`（类型）

```cpp
class PersistentVector final {
```

持久化向量（32 叉前缀树）。

#### `PersistentVector::PersistentVector`（方法）

```cpp
PersistentVector()
```

空向量。

#### `PersistentVector::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素个数。

#### `PersistentVector::Empty`（方法）

```cpp
bool Empty() const noexcept
```

是否为空。

#### `PersistentVector::Get`（方法）

```cpp
bool Get(SizeType index, T& value) const noexcept
```

按索引读取；越界返回 false。

#### `PersistentVector::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

按索引读取（不做边界检查）。

#### `PersistentVector::Push`（方法）

```cpp
PersistentVector Push(const T& value) const
```

追加元素，返回新版本。

#### `PersistentVector::Set`（方法）

```cpp
PersistentVector Set(SizeType index, const T& value) const
```

覆盖指定位置，返回新版本；越界原样返回。

#### `PersistentVector::Pop`（方法）

```cpp
PersistentVector Pop() const
```

去掉末尾元素，返回新版本；空向量原样返回。

#### `PersistentVector::ToVector`（方法）

```cpp
std::vector<T> ToVector() const
```

导出为普通数组。

## ASL/Collections/PriorityBucketQueue.h

#### `PriorityBucketQueue`（类型）

```cpp
class PriorityBucketQueue final {
```

优先级桶计数队列工具。

#### `PriorityBucketQueue::PriorityBucketQueue`（方法）

```cpp
PriorityBucketQueue()
```

静态类，禁止实例化。

#### `PriorityBucketQueue::Push`（方法）

```cpp
static bool Push(UInt32* counts, SizeType bucketCount, UInt32 priority)
```

在桶计数数组中入队一个整数优先级。

- 参数 `counts`：各优先级桶的计数数组。
- 参数 `bucketCount`：桶数量。
- 参数 `priority`：优先级下标。
- 返回：下标合法返回 true。
#### `PriorityBucketQueue::Pop`（方法）

```cpp
static bool Pop(UInt32* counts, SizeType bucketCount, UInt32& priority)
```

从最高优先级非空桶中出队一个元素。

- 参数 `counts`：各优先级桶的计数数组。
- 参数 `bucketCount`：桶数量。
- 参数 `priority`：输出出队优先级。
- 返回：队列非空返回 true。
## ASL/Collections/PriorityQueue.h

#### `PriorityQueue`（类型）

```cpp
class PriorityQueue {
```

类型 `PriorityQueue`：职责与用法见下列公开成员。

#### `PriorityQueue::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `PriorityQueue::ContainerType`（别名）

```cpp
using ContainerType = Container
```

别名 `ContainerType`：等价于声明中的目标类型。

#### `PriorityQueue::CompareType`（别名）

```cpp
using CompareType = Compare
```

别名 `CompareType`：等价于声明中的目标类型。

#### `PriorityQueue::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `PriorityQueue::PriorityQueue`（方法）

```cpp
PriorityQueue()
```

提供 `PriorityQueue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::PriorityQueue`（方法）

```cpp
explicit PriorityQueue(const Compare& compare) : comparator(compare)
```

提供 `PriorityQueue` 相关的功能；具体语义见实现。

- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::PriorityQueue`（方法）

```cpp
explicit PriorityQueue(SizeType reserveCount)
```

提供 `PriorityQueue` 相关的功能；具体语义见实现。

- 参数 `reserveCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::PriorityQueue`（方法）

```cpp
PriorityQueue(InputIterator first, InputIterator last)
```

用区间 [first, last) 建堆（O(n)）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::Heapify`（方法）

```cpp
void Heapify()
```

把当前容器内容重新调整为合法堆（O(n)，自底向上 Floyd 建堆）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::Push`（方法）

```cpp
void Push(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::Push`（方法）

```cpp
void Push(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::Emplace`（方法）

```cpp
void Emplace(Args&&... args)
```

提供 `Emplace` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::Pop`（方法）

```cpp
void Pop()
```

移除 `Pop` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::Top`（方法）

```cpp
const T& Top() const
```

提供 `Top` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `PriorityQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PriorityQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `PriorityQueue::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

提供 `Reserve` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::GetContainer`（方法）

```cpp
const Container& GetContainer() const noexcept
```

底层容器（只读）：用于按堆顺序遍历（非有序）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PriorityQueue::Swap`（方法）

```cpp
void Swap(PriorityQueue& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/PriorityRingKernels.h

#### `PriorityRingKernels`（类型）

```cpp
class PriorityRingKernels final {
```

定容双端优先堆内核内核。

#### `PriorityRingKernels::PriorityRingKernels`（方法）

```cpp
PriorityRingKernels()
```

静态类，禁止实例化。

#### `PriorityRingKernels::PushMax`（方法）

```cpp
static bool PushMax(Int32* heap, SizeType capacity, SizeType& count, Int32 value) noexcept
```

向最大堆插入元素。

- 参数 `heap`：堆数组。
- 参数 `capacity`：容量。
- 参数 `count`：当前元素数。
- 参数 `value`：插入值。
- 返回：未满返回 true。
#### `PriorityRingKernels::PopMax`（方法）

```cpp
static bool PopMax(Int32* heap, SizeType& count, Int32& value) noexcept
```

弹出最大元素。

- 参数 `heap`：堆数组。
- 参数 `count`：当前元素数。
- 参数 `value`：输出最大值。
- 返回：非空返回 true。
#### `PriorityRingKernels::PushMin`（方法）

```cpp
static bool PushMin(Int32* heap, SizeType capacity, SizeType& count, Int32 value) noexcept
```

向最小堆插入元素（值取反存储）。

- 参数 `heap`：堆数组。
- 参数 `capacity`：容量。
- 参数 `count`：当前元素数。
- 参数 `value`：插入值。
- 返回：未满返回 true。
#### `PriorityRingKernels::PopMin`（方法）

```cpp
static bool PopMin(Int32* heap, SizeType& count, Int32& value) noexcept
```

弹出最小元素。

- 参数 `heap`：堆数组。
- 参数 `count`：当前元素数。
- 参数 `value`：输出最小值。
- 返回：非空返回 true。
## ASL/Collections/Queue.h

#### `Queue`（类型）

```cpp
class Queue {
```

类型 `Queue`：职责与用法见下列公开成员。

#### `Queue::Queue`（方法）

```cpp
Queue() noexcept : slots(nullptr) , headIndex(0) , elementCount(0) , capacityValue(0)
```

提供 `Queue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Queue`（方法）

```cpp
explicit Queue(SizeType initialCapacity) : Queue()
```

提供 `Queue` 相关的功能；具体语义见实现。

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Queue`（方法）

```cpp
Queue(std::initializer_list<T> init) : Queue(init.size())
```

提供 `Queue` 相关的功能；具体语义见实现。

- 参数 `init`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Queue`（方法）

```cpp
Queue(const Queue& other) : Queue(other.elementCount)
```

提供 `Queue` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Queue`（方法）

```cpp
Queue(Queue&& other) noexcept : slots(other.slots) , headIndex(other.headIndex) , elementCount(other.elementCount) , capacityValue(other.capacityValue)
```

提供 `Queue` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::operator`（方法）

```cpp
Queue& operator=(const Queue& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Queue::operator`（方法）

```cpp
Queue& operator=(Queue&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Queue::~Queue`（方法）

```cpp
~Queue()
```

提供 `~Queue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Queue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Queue::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Queue::Enqueue`（方法）

```cpp
void Enqueue(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Enqueue`（方法）

```cpp
void Enqueue(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Emplace`（方法）

```cpp
T& Emplace(Args&&... args)
```

原地构造（避免临时对象）

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Dequeue`（方法）

```cpp
T Dequeue()
```

出队；队列为空时行为未定义（请先用 IsEmpty 判断）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::TryDequeue`（方法）

```cpp
bool TryDequeue(T& value)
```

出队到 value；队列为空返回 false

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Peek`（方法）

```cpp
T& Peek() noexcept
```

提供 `Peek` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Queue::Peek`（方法）

```cpp
const T& Peek() const noexcept
```

提供 `Peek` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Queue::TryPeek`（方法）

```cpp
bool TryPeek(T& value) const
```

尝试完成 `TryPeek` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Queue::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

按到达顺序访问（0 为队首）

#### `Queue::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Queue::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

预分配到至少 count 个元素所需的容量

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::TrimExcess`（方法）

```cpp
void TrimExcess()
```

把容量收缩到刚好容纳当前元素

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Queue::Swap`（方法）

```cpp
void Swap(Queue& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Swap`（方法）

```cpp
inline void Swap(Queue<T, Allocator>& lhs, Queue<T, Allocator>& rhs) noexcept
```

交换两个队列

- 参数 `lhs`：其类型与用途由方法签名决定。
- 参数 `rhs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/RadixHeap.h

#### `RadixHeap`（类型）

```cpp
class RadixHeap final {
```

基数堆：单调非减键的最小堆。

- 类型参数 `T`：载荷类型。
#### `RadixHeap::RadixHeap`（方法）

```cpp
explicit RadixHeap(UInt64 initialLast = 0) : last_(initialLast)
```

构造空堆，last 初始化为 0。

- 参数 `initialLast`：初始键下界。
#### `RadixHeap::Push`（方法）

```cpp
bool Push(UInt64 key, const T& value)
```

插入键与载荷。

- 参数 `key`：键，必须不小于上次弹出的键。
- 参数 `value`：载荷。
- 返回：键合法返回 true。
#### `RadixHeap::Pop`（方法）

```cpp
bool Pop(UInt64& key, T& value)
```

弹出最小键的载荷。

- 参数 `key`：输出键。
- 参数 `value`：输出载荷。
- 返回：堆非空返回 true。
#### `RadixHeap::Top`（方法）

```cpp
bool Top(UInt64& key, T& value) const
```

读取最小键与载荷（不弹出）。

- 参数 `key`：输出键。
- 参数 `value`：输出载荷。
- 返回：堆非空返回 true。
#### `RadixHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：堆中条目数。
#### `RadixHeap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空堆返回 true。
## ASL/Collections/RadixTree.h

#### `RadixTree`（类型）

```cpp
class RadixTree final {
```

压缩前缀树：以字符串为键、T 为值，支持插入、查询、删除与字典序前缀枚举。

- 类型参数 `T`：值类型，需可拷贝或移动。
- 说明：插入与查询的复杂度为 O(|key|)（哈希表/有序映射的常数因子），前缀枚举为 O(|prefix| + 命中子树的键数 + 结果排序)。空键合法，对应根节点的终值。 节点使用 std::unique_ptr 独占所有权，析构时自动递归释放，不使用 GC 或 引用计数指针。
#### `RadixTree::RadixTree`（方法）

```cpp
RadixTree()
```

构造空树。

- 说明：根节点同时是空键的候选终点，初始不是终点。
#### `RadixTree::~RadixTree`（方法）

```cpp
~RadixTree()
```

析构时由 unique_ptr 逐层释放所有节点，不依赖 GC。

#### `RadixTree::Insert`（方法）

```cpp
bool Insert(StringView key, const T& value)
```

插入或更新一个键值。

- 参数 `key`：键视图；可以是空视图，表示空键。
- 参数 `value`：要存入的值，按拷贝写入。
- 返回：新键返回 true；键已存在（值被更新）返回 false。
- 说明：插入过程中若新键与已有边只有部分公共前缀，会把该边拆成两个节点。
#### `RadixTree::TryGet`（方法）

```cpp
bool TryGet(StringView key, T& out) const
```

查询键值。

- 参数 `key`：键视图，可为空视图。
- 参数 `out`：命中时写入对应的值；未命中时不改动。
- 返回：键存在返回 true，否则返回 false。
#### `RadixTree::Remove`（方法）

```cpp
bool Remove(StringView key)
```

删除一个键，并在删除后合并多余的单孩子节点。

- 参数 `key`：键视图，可为空视图（删除空键）。
- 返回：键原本存在返回 true；不存在返回 false，树不变。
#### `RadixTree::Contains`（方法）

```cpp
bool Contains(StringView key) const
```

判断键是否存在。

- 参数 `key`：键视图，可为空视图。
- 返回：存在终值返回 true。
#### `RadixTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回当前键数。

- 返回：树中终点节点个数。
#### `RadixTree::KeysWithPrefix`（方法）

```cpp
Collections::List<String> KeysWithPrefix(StringView prefix) const
```

枚举所有以 prefix 开头的键。

- 参数 `prefix`：前缀视图；空视图表示枚举全部键。
- 返回：完整键的列表，按字典序排列。
- 说明：前缀可落在某条边的中间；此时仍会列出该边子树下的全部键。
#### `RadixTree::Clear`（方法）

```cpp
void Clear()
```

清空整棵树（含空键），键数归零。

## ASL/Collections/RangeCompressor.h

#### `IntRangeRun`（类型）

```cpp
struct IntRangeRun {
```

连续整数段。

#### `IntRangeRun::Start`（字段）

```cpp
Int64 Start
```

起始值。

#### `IntRangeRun::Count`（字段）

```cpp
SizeType Count
```

连续元素个数（至少 1）。

#### `RangeCompressor`（类型）

```cpp
class RangeCompressor final {
```

整数范围压缩工具。

#### `RangeCompressor::RangeCompressor`（方法）

```cpp
RangeCompressor()
```

静态类，禁止实例化。

#### `RangeCompressor::Compress`（方法）

```cpp
static SizeType Compress(const Int64* sorted, SizeType count, Collections::List<IntRangeRun>& runs)
```

把升序（允许重复）序列压成连续段。

- 参数 `sorted`：升序数组。
- 参数 `count`：元素个数。
- 参数 `runs`：输出段列表（先清空）。
- 返回：段数量。
## ASL/Collections/RangeQueries.h

#### `Fenwick2D`（类型）

```cpp
class Fenwick2D final {
```

二维树状数组：点加 + 子矩阵和。

- 类型参数 `T`：累加与求和类型。
#### `Fenwick2D::Build`（方法）

```cpp
void Build(SizeType rows, SizeType cols)
```

构造并清零指定尺寸的矩阵。

- 参数 `rows`：行数。
- 参数 `cols`：列数。
#### `Fenwick2D::Add`（方法）

```cpp
void Add(SizeType r, SizeType c, const T& delta)
```

在 (r,c) 处加一个值。

- 参数 `r`：行下标（0 基）。
- 参数 `c`：列下标（0 基）。
- 参数 `delta`：增量。
#### `Fenwick2D::SubmatrixSum`（方法）

```cpp
T SubmatrixSum(SizeType r1, SizeType c1, SizeType r2, SizeType c2) const
```

查询闭子矩阵 [r1,r2]×[c1,c2] 的和。

- 参数 `r1`：上边界。
- 参数 `c1`：左边界。
- 参数 `r2`：下边界。
- 参数 `c2`：右边界。
- 返回：子矩阵和；参数非法返回 0。
#### `Fenwick2D::Point`（方法）

```cpp
T Point(SizeType r, SizeType c) const
```

读取单点值。

- 参数 `r`：行下标。
- 参数 `c`：列下标。
- 返回：该点值；越界返回零。
#### `Fenwick2D::Rows`（方法）

```cpp
SizeType Rows() const noexcept
```

行数。

- 返回：矩阵行数。
#### `Fenwick2D::Cols`（方法）

```cpp
SizeType Cols() const noexcept
```

列数。

- 返回：矩阵列数。
#### `SegmentTree`（类型）

```cpp
class SegmentTree final {
```

迭代式线段树：点更新 + 区间聚合。

- 类型参数 `T`：元素类型。
- 类型参数 `Combine`：满足结合律的二元合并函数对象。
#### `SegmentTree::SegmentTree`（方法）

```cpp
SegmentTree()
```

构造空树。

#### `SegmentTree::SegmentTree`（方法）

```cpp
explicit SegmentTree(SizeType count, const T& identity)
```

构造 count 个 identity 的树。

- 参数 `count`：元素个数。
- 参数 `identity`：合并单位元。
#### `SegmentTree::Reset`（方法）

```cpp
void Reset(SizeType count, const T& identity)
```

重置为 count 个 identity。

- 参数 `count`：元素个数。
- 参数 `identity`：合并单位元。
#### `SegmentTree::Build`（方法）

```cpp
void Build(InputIterator first, InputIterator last, const T& identity)
```

由区间一次构建（O(n)，比逐点 Set 快）。

- 参数 `first`：起始迭代器。
- 参数 `last`：结束迭代器。
- 参数 `identity`：合并单位元。
#### `SegmentTree::Set`（方法）

```cpp
void Set(SizeType index, const T& value)
```

单点赋值。

- 参数 `index`：下标（0 起，越界忽略）。
- 参数 `value`：新值。
#### `SegmentTree::Get`（方法）

```cpp
T Get(SizeType index) const
```

读单点值。

- 参数 `index`：下标（越界返回 identity）。
- 返回：元素值。
#### `SegmentTree::Query`（方法）

```cpp
T Query(SizeType left, SizeType right) const
```

区间聚合（半开区间 [left, right)）。

- 参数 `left`：起始下标。
- 参数 `right`：结束下标（不含）。
- 返回：聚合结果；空区间返回 identity。
#### `SegmentTree::QueryAll`（方法）

```cpp
T QueryAll() const
```

整棵树聚合结果。

- 返回：聚合值。
#### `SegmentTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：个数。
#### `SegmentTree::Empty`（方法）

```cpp
bool Empty() const noexcept
```

是否为空。

- 返回：没有元素时 true。
#### `SegmentTree::Identity`（方法）

```cpp
const T& Identity() const noexcept
```

合并单位元。

- 返回：单位元副本。
#### `SparseTable2D`（类型）

```cpp
class SparseTable2D final {
```

二维稀疏表：静态矩阵子矩形最值。

- 类型参数 `T`：元素类型。
- 类型参数 `TCompare`：极值比较器，默认 std::less（取最小）。
#### `SparseTable2D::Build`（方法）

```cpp
void Build(const std::vector<std::vector<T>>& matrix, SizeType rows, SizeType cols)
```

从二维数组建表。

- 参数 `matrix`：按行优先的矩阵数据。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
#### `SparseTable2D::Query`（方法）

```cpp
bool Query(SizeType r1, SizeType c1, SizeType r2, SizeType c2, T& output) const
```

查询闭子矩形 [r1,r2]×[c1,c2] 的最值。

- 参数 `r1`：上边界。
- 参数 `c1`：左边界。
- 参数 `r2`：下边界。
- 参数 `c2`：右边界。
- 参数 `output`：最值。
- 返回：参数合法返回 true。
#### `SparseTable2D::Rows`（方法）

```cpp
SizeType Rows() const noexcept
```

行数。

- 返回：矩阵行数。
#### `SparseTable2D::Cols`（方法）

```cpp
SizeType Cols() const noexcept
```

列数。

- 返回：矩阵列数。
#### `RandomAccessList`（类型）

```cpp
class RandomAccessList final {
```

持久化随机访问列表。

#### `RandomAccessList::RandomAccessList`（方法）

```cpp
RandomAccessList()
```

构造：含空版本 0。

#### `RandomAccessList::Cons`（方法）

```cpp
SizeType Cons(SizeType fromVersion, Int64 value)
```

头插一个值，产生新版本。

- 参数 `fromVersion`：源版本。
- 参数 `value`：值。
- 返回：新版本下标；源版本非法返回 npos。
#### `RandomAccessList::Lookup`（方法）

```cpp
bool Lookup(SizeType version, SizeType index, Int64& output) const
```

按索引读取。

- 参数 `version`：版本下标。
- 参数 `index`：元素下标（0 起）。
- 参数 `output`：输出值。
- 返回：合法返回 true。
#### `RandomAccessList::Length`（方法）

```cpp
SizeType Length(SizeType version) const
```

版本长度。

- 参数 `version`：版本下标。
- 返回：元素数；非法版本返回 0。
#### `RandomAccessList::VersionCount`（方法）

```cpp
SizeType VersionCount() const noexcept
```

版本数量。

## ASL/Collections/RangeSetKernels.h

#### `RangeSetKernels`（类型）

```cpp
class RangeSetKernels final {
```

位图区间置位/清零/计数内核工具。

#### `RangeSetKernels::RangeSetKernels`（方法）

```cpp
RangeSetKernels()
```

静态类，禁止实例化。

#### `RangeSetKernels::SetRange`（方法）

```cpp
static SizeType SetRange(UInt8* bits, SizeType bitCount, SizeType from, SizeType to) noexcept
```

置位位图区间 [from, to)，返回新置位个数。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数。
- 参数 `from`：起点。
- 参数 `to`：终点（不含）。
- 返回：新置位个数。
#### `RangeSetKernels::ClearRange`（方法）

```cpp
static SizeType ClearRange(UInt8* bits, SizeType bitCount, SizeType from, SizeType to) noexcept
```

清零位图区间 [from, to)，返回新清零个数。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数。
- 参数 `from`：起点。
- 参数 `to`：终点（不含）。
- 返回：新清零个数。
#### `RangeSetKernels::CountRange`（方法）

```cpp
static SizeType CountRange(const UInt8* bits, SizeType bitCount, SizeType from, SizeType to) noexcept
```

统计位图区间 [from, to) 的置位个数。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数。
- 参数 `from`：起点。
- 参数 `to`：终点（不含）。
- 返回：置位个数。
#### `RangeSetKernels::AllSet`（方法）

```cpp
static bool AllSet(const UInt8* bits, SizeType bitCount, SizeType from, SizeType to) noexcept
```

判断区间是否全部置位。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数。
- 参数 `from`：起点。
- 参数 `to`：终点（不含）。
- 返回：全部置位或空区间返回 true。
#### `RangeSetKernels::AnySet`（方法）

```cpp
static bool AnySet(const UInt8* bits, SizeType bitCount, SizeType from, SizeType to) noexcept
```

判断区间是否存在置位。

- 参数 `bits`：位图字节数组。
- 参数 `bitCount`：有效位数。
- 参数 `from`：起点。
- 参数 `to`：终点（不含）。
- 返回：存在置位返回 true。
## ASL/Collections/RingAverage.h

#### `RingAverage`（类型）

```cpp
class RingAverage final {
```

固定窗口大小的滑动平均值计算器。

#### `RingAverage::RingAverage`（方法）

```cpp
RingAverage()
```

构造空窗口。

#### `RingAverage::Initialize`（方法）

```cpp
void Initialize(SizeType capacity)
```

初始化窗口容量。

- 参数 `capacity`：窗口大小；0 表示保持为空。
#### `RingAverage::Push`（方法）

```cpp
Float64 Push(Float64 value)
```

写入一个样本并返回窗口均值。

- 参数 `value`：新样本。
- 返回：加入后的均值；未初始化返回 0。
#### `RingAverage::Average`（方法）

```cpp
Float64 Average() const noexcept
```

当前窗口均值。

- 返回：均值；窗口为空返回 0。
#### `RingAverage::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前样本数。

- 返回：样本数（不超过容量）。
#### `RingAverage::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

窗口容量。

- 返回：容量。
#### `RingAverage::Reset`（方法）

```cpp
void Reset() noexcept
```

清空样本但保留容量。

## ASL/Collections/RingBufferKernels.h

#### `RingBufferKernels`（类型）

```cpp
class RingBufferKernels final {
```

环形字节缓冲操作内核工具。

#### `RingBufferKernels::RingBufferKernels`（方法）

```cpp
RingBufferKernels()
```

静态类，禁止实例化。

#### `RingBufferKernels::Push`（方法）

```cpp
static bool Push(UInt8* buffer, SizeType capacity, SizeType& head, SizeType& tail, SizeType& count, UInt8 value) noexcept
```

向环形缓冲尾部写入一个字节。

- 参数 `buffer`：缓冲区。
- 参数 `capacity`：容量。
- 参数 `head`：读位置引用。
- 参数 `tail`：写位置引用。
- 参数 `count`：元素个数引用。
- 参数 `value`：写入值。
- 返回：容量足够返回 true。
#### `RingBufferKernels::Pop`（方法）

```cpp
static bool Pop(const UInt8* buffer, SizeType capacity, SizeType& head, SizeType& tail, SizeType& count, UInt8& value) noexcept
```

从环形缓冲头部弹出一个字节。

- 参数 `buffer`：缓冲区。
- 参数 `capacity`：容量。
- 参数 `head`：读位置引用。
- 参数 `tail`：写位置引用。
- 参数 `count`：元素个数引用。
- 参数 `value`：输出值。
- 返回：非空返回 true。
#### `RingBufferKernels::Peek`（方法）

```cpp
static bool Peek(const UInt8* buffer, SizeType capacity, SizeType head, SizeType count, UInt8& value) noexcept
```

读取环形缓冲头部但不弹出。

- 参数 `buffer`：缓冲区。
- 参数 `capacity`：容量。
- 参数 `head`：读位置。
- 参数 `count`：元素个数。
- 参数 `value`：输出值。
- 返回：非空返回 true。
#### `RingBufferKernels::Clear`（方法）

```cpp
static void Clear(SizeType& head, SizeType& tail, SizeType& count) noexcept
```

清空环形缓冲状态。

- 参数 `head`：读位置引用。
- 参数 `tail`：写位置引用。
- 参数 `count`：元素个数引用。
- 返回：无返回值。
#### `RingBufferKernels::ToLinear`（方法）

```cpp
static SizeType ToLinear(const UInt8* buffer, SizeType capacity, SizeType head, SizeType count, UInt8* output, SizeType outputCapacity) noexcept
```

按逻辑顺序把缓冲内容复制到连续数组。

- 参数 `buffer`：缓冲区。
- 参数 `capacity`：容量。
- 参数 `head`：读位置。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组。
- 参数 `outputCapacity`：输出容量。
- 返回：复制字节数；容量不足返回 0。
## ASL/Collections/RingIndex.h

#### `RingIndex`（类型）

```cpp
class RingIndex final {
```

环形下标推进工具。

#### `RingIndex::RingIndex`（方法）

```cpp
RingIndex()
```

静态类，禁止实例化。

#### `RingIndex::Advance`（方法）

```cpp
static SizeType Advance(SizeType index, SizeType delta, SizeType size)
```

在指定大小的环上推进下标，避免加法溢出。

- 参数 `index`：当前下标，可大于 size。
- 参数 `delta`：前进步数。
- 参数 `size`：环大小，需大于 0。
- 返回：推进后的新下标；size 为 0 返回 InvalidIndex。
## ASL/Collections/RingQueueOps.h

#### `RingQueueOps`（类型）

```cpp
class RingQueueOps final {
```

定容环形队列无分支索引工具。

#### `RingQueueOps::RingQueueOps`（方法）

```cpp
RingQueueOps()
```

静态类，禁止实例化。

#### `RingQueueOps::Push`（方法）

```cpp
static bool Push(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32 value) noexcept
```

入队。

- 参数 `buffer`：缓冲区。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：元素数。
- 参数 `value`：值。
- 返回：成功返回 true。
#### `RingQueueOps::Pop`（方法）

```cpp
static bool Pop(UInt32* buffer, SizeType capacity, SizeType& head, SizeType& count, UInt32& value) noexcept
```

出队。

- 参数 `buffer`：缓冲区。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：元素数。
- 参数 `value`：输出值。
- 返回：非空返回 true。
#### `RingQueueOps::TryGet`（方法）

```cpp
static bool TryGet(const UInt32* buffer, SizeType capacity, SizeType head, SizeType count, SizeType index, UInt32& value) noexcept
```

按下标读取队列元素。

- 参数 `buffer`：缓冲区。
- 参数 `capacity`：容量。
- 参数 `head`：队头。
- 参数 `count`：元素数。
- 参数 `index`：队列内偏移。
- 参数 `value`：输出值。
- 返回：下标有效返回 true。
## ASL/Collections/RingShiftBytes.h

#### `RingShiftBytes`（类型）

```cpp
class RingShiftBytes final {
```

字节数组循环移位工具。

#### `RingShiftBytes::RingShiftBytes`（方法）

```cpp
RingShiftBytes()
```

静态类，禁止实例化。

#### `RingShiftBytes::Apply`（方法）

```cpp
static SizeType Apply(UInt8* data, SizeType length, SizeType shift, bool left = true)
```

将字节数组按指定方向循环移位，原地完成。

- 参数 `data`：字节数组。
- 参数 `length`：字节数。
- 参数 `shift`：移位数量，按 length 取模。
- 参数 `left`：为 true 时左移，否则右移。
- 返回：规范化后的实际移位量。
## ASL/Collections/RobinHoodHash.h

#### `RobinHoodKeyHash`（类型）

```cpp
struct RobinHoodKeyHash {
```

罗宾汉哈希的默认哈希器：优先 GetHashCode，否则退回 ASL::Hash。

- 类型参数 `TKey`：键类型。
#### `RobinHoodKeyHash::operator`（方法）

```cpp
SizeType operator()(const TKey& key) const noexcept
```

计算键的哈希值。

- 参数 `key`：键。
- 返回：哈希值。
#### `RobinHoodHash`（类型）

```cpp
class RobinHoodHash final {
```

罗宾汉开放地址哈希表。

- 类型参数 `TKey`：键类型。
- 类型参数 `TValue`：值类型。
- 类型参数 `THash`：哈希器，默认自动适配 GetHashCode / ASL::Hash。
#### `RobinHoodHash::RobinHoodHash`（方法）

```cpp
RobinHoodHash()
```

构造空表。

#### `RobinHoodHash::Put`（方法）

```cpp
bool Put(const TKey& key, const TValue& value)
```

插入或覆盖键值。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新增返回 true；覆盖已有键返回 false。
#### `RobinHoodHash::Get`（方法）

```cpp
bool Get(const TKey& key, TValue& value) const
```

查找键。

- 参数 `key`：键。
- 参数 `value`：输出值；未找到时保持原值。
- 返回：找到返回 true。
#### `RobinHoodHash::Contains`（方法）

```cpp
bool Contains(const TKey& key) const
```

查询键是否存在。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `RobinHoodHash::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

删除键。

- 参数 `key`：键。
- 返回：删除成功返回 true；不存在返回 false。
#### `RobinHoodHash::Count`（方法）

```cpp
SizeType Count() const noexcept
```

条目数量。

- 返回：键值对个数。
#### `RobinHoodHash::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：无条目返回 true。
#### `RobinHoodHash::Clear`（方法）

```cpp
void Clear()
```

清空表。

## ASL/Collections/Rope.h

#### `RopeNode`（类型）

```cpp
struct RopeNode {
```

Rope 树结点：叶子存文本，内部结点存两个孩子与子树统计量。

- 说明：不变量： 叶子满足 `left == nullptr && right == nullptr`， 且 `text.Length() ∈ [1, MaxLeafLength]`； 内部结点 `left != nullptr && right != nullptr`， 且 `text` 为空（文本只存在于叶子）； `weight` 恒等于左子树的字符总数，`total` 恒等于 整棵子树的字符总数，`height` 为空树 0、叶子 1； 任意结点左右子树高度差不超过 1（AVL）。 内部结点也保存一个空的 String：它只占内联缓冲，不会堆分配，换来 结点布局统一、析构路径统一，不需要为叶子/内部写两套释放逻辑。
#### `RopeNode::text`（字段）

```cpp
String text
```

叶子持有的文本；内部结点恒为空串。

#### `RopeNode::left`（字段）

```cpp
std::unique_ptr<RopeNode> left
```

左子树；叶子为空。

#### `RopeNode::right`（字段）

```cpp
std::unique_ptr<RopeNode> right
```

右子树；叶子为空。

#### `RopeNode::weight`（字段）

```cpp
SizeType weight
```

左子树的字符总数（按逻辑下标下降时使用）。

#### `RopeNode::total`（字段）

```cpp
SizeType total
```

整棵子树的字符总数（Length / Split 的快速判据）。

#### `RopeNode::height`（字段）

```cpp
SizeType height = 1
```

子树高度：空树 0、叶子 1、内部结点 1 + max(左右)。

#### `RopeNode::IsLeaf`（方法）

```cpp
bool IsLeaf() const noexcept
```

是否为叶子结点。

- 返回：没有孩子时为 true。
#### `RopeNodePtr`（别名）

```cpp
using RopeNodePtr = std::unique_ptr<RopeNode>
```

结点所有权指针：用 unique_ptr 表达"父结点独占孩子"。

#### `MaxLeafLength`（字段）

```cpp
inline constexpr SizeType MaxLeafLength = 1024
```

单个叶子的最大字符数（也是 Append/Prepend 合并的上限）。

- 说明：1024 的选择见文件头：保证叶内操作落在 L1，同时让 10 万字符的文本 只有约 100 个叶子、树高约 7，不会让结点开销喧宾夺主。
#### `UpdateNode`（方法）

```cpp
inline void UpdateNode(RopeNode* node) noexcept
```

重新计算结点的 weight / total / height。

- 参数 `node`：待更新结点，必须非空。
- 说明：三个统计量必须一起更新：只改 total 而忘了 weight，按位置下降就会 走错子树；只改 height 而忘了 total，Length() 会与真实字符数脱节。 所有会改变孩子的地方（旋转、join、split、叶内追加）都只通过这里 刷新，避免出现"某个分支漏更新"的隐蔽错误。
#### `MakeLeaf`（方法）

```cpp
inline RopeNodePtr MakeLeaf(StringView text)
```

创建一个叶子结点，内容从视图深拷贝。

- 参数 `text`：源文本，长度必须大于 0。
- 返回：新叶子。
#### `MakeBranch`（方法）

```cpp
inline RopeNodePtr MakeBranch(RopeNodePtr left, RopeNodePtr right)
```

用两个非空子树创建一个内部结点（不做平衡）。

- 参数 `left`：左子树，可为空。
- 参数 `right`：右子树，可为空。
- 返回：新根；任一参数为空时直接返回另一侧。
- 说明：这是 join 的"基础情形"。平衡由 JoinTrees 上的旋转负责，因此本函数 只保证统计量正确；直接把两个高度差 2 以上的树接起来会暂时破坏 AVL 不变量，调用方必须在返回后立即 BalanceNode。
#### `RotateLeft`（方法）

```cpp
inline RopeNodePtr RotateLeft(RopeNodePtr node)
```

左旋：右孩子上升为根，当前结点成为其左孩子。

- 参数 `node`：当前根，右孩子必须存在。
- 返回：新的子树根。
- 说明：只在 BalanceNode 判定右子树比左子树高 2 以上时调用，因此 node 的 右孩子一定是内部结点（叶子高度为 1，不可能比另一侧高 2）。 旋转后两个受影响的结点都由 UpdateNode 重算统计量。
#### `RotateRight`（方法）

```cpp
inline RopeNodePtr RotateRight(RopeNodePtr node)
```

右旋：左孩子上升为根，当前结点成为其右孩子。

- 参数 `node`：当前根，左孩子必须存在。
- 返回：新的子树根。
#### `BalanceNode`（方法）

```cpp
inline RopeNodePtr BalanceNode(RopeNodePtr node)
```

把刚被修改过的子树重新恢复为 AVL 平衡。

- 参数 `node`：子树根。
- 返回：平衡后的子树根（可能换根）。
- 说明：只处理"高度差为 2"的情形：调用点（join/split）每次只让一侧高度 增加或减少 1，因此一次单旋或双旋足够；不必循环，也不会出现差 3。 双旋判据看孩子哪一侧更高，与教科书 AVL 完全一致。
#### `JoinTrees`（方法）

```cpp
inline RopeNodePtr JoinTrees(RopeNodePtr left, RopeNodePtr right)
```

拼接两棵树并保持 AVL 平衡。

- 参数 `left`：左树，可为空。
- 参数 `right`：右树，可为空。
- 返回：拼接后的子树根。
- 说明：标准 AVL join：沿较高的那棵树的外侧脊下降，把另一棵树接到第一个 高度足够接近的位置，回溯时逐层 BalanceNode。下降深度不超过两棵树 的高度差，因此 O(|h(left) - h(right)|) = O(log n)，而不是把较矮树 的每个结点重新插入。空树直接返回另一侧，保证 Append 到空 Rope 不需要额外的特殊路径。
#### `SplitTree`（方法）

```cpp
inline std::pair<RopeNodePtr, RopeNodePtr> SplitTree(RopeNodePtr node, SizeType index)
```

按逻辑下标把树切成 [0, index) 与 [index, total) 两棵。

- 参数 `node`：源子树，会被移入并拆解。
- 参数 `index`：切点，允许 0 与 total。
- 返回：左右两棵平衡子树；边界情形返回空指针。
- 说明：切点落在内部结点时，比较 weight（左子树长度）决定向哪边下降； 正好等于 weight 时直接把左右孩子拆开，一次比较就完成。 切点落在叶子内部时把 String 一分为二——这是唯一需要复制字符的 地方，复制量不超过 1024。 注意：切掉一整段后，剩余孩子的高度可能一次下降很多（例如切点紧贴 左子树开头，左子树几乎全部进入左结果），此时"改孩子 + 一次旋转" 无法恢复 AVL（一次旋转最多消掉 2 层高度差）。因此这里不在原结点 上就地修补，而是用 JoinTrees 把"切剩的部分"与另一侧兄弟重新拼接： join 自身沿高度脊下降并逐层平衡，能处理任意高度差。代价是 split 最坏 O(log^2 n)（路径每层一次 join），但树高仍为 O(log n)，且正确性 由 join 的 AVL 不变量直接保证。
#### `BuildTreeRange`（方法）

```cpp
inline RopeNodePtr BuildTreeRange(const char* data, SizeType length)
```

递归二分地为一个字符串视图建树。

- 参数 `data`：字符起始地址。
- 参数 `length`：字符数，必须大于 0。
- 返回：平衡的子树根。
- 说明：每次在 length/2 处二分，深度为 ceil(log2(length / MaxLeafLength))， 生成的叶子大小在 [MaxLeafLength/2, MaxLeafLength] 之间。这比"逐叶 join"少一层 O(log n) 的重复平衡，并且天然得到高度最小的树。 二分点可以落在任意字符之间：Rope 按字节索引，不假设 UTF-8 边界 （与 String::Length 的字节语义一致）。
#### `BuildTree`（方法）

```cpp
inline RopeNodePtr BuildTree(StringView text)
```

把视图建成平衡 Rope 树；空视图返回空树。

- 参数 `text`：源文本。
- 返回：树根，空文本时为 nullptr。
#### `CloneTree`（方法）

```cpp
inline RopeNodePtr CloneTree(const RopeNode* node)
```

深拷贝一棵子树。

- 参数 `node`：源子树，可为空。
- 返回：独立的新树。
- 说明：递归深度等于树高 O(log n)，不会因文本很大而爆栈。这里不按字符 重新构建，而是逐结点复制：整棵树的形状、叶子边界、统计量都保持不变， 拷贝结果与原树在结构上完全同构，后续操作的复杂度不会因拷贝而变差。
#### `TryAppendToRightmostLeaf`（方法）

```cpp
inline bool TryAppendToRightmostLeaf(RopeNode* node, StringView text)
```

尝试把文本并进最右侧叶子。

- 参数 `node`：当前子树根，必须非空。
- 参数 `text`：待追加文本。
- 返回：合并成功返回 true；右边界叶子剩余空间不足返回 false。
- 说明：只沿 right 指针下降，因此是 O(log n)，且只在真正改动叶子时回溯 更新祖先的 total/weight/height。失败时不做任何修改，调用方可以 安全地退回"新建叶子 + join"的路径。这个优化直接对应文件头所说的 "避免逐字符追加把树撑成一叶一字符"。
#### `TryPrependToLeftmostLeaf`（方法）

```cpp
inline bool TryPrependToLeftmostLeaf(RopeNode* node, StringView text)
```

尝试把文本并进最左侧叶子（与 Append 对称）。

- 参数 `node`：当前子树根，必须非空。
- 参数 `text`：待前插文本。
- 返回：合并成功返回 true；左边界叶子空间不足返回 false。
- 说明：前插要在叶内头部插入。String 的可变接口只有 Append（返回新串的 Insert 是纯函数，不修改自身），所以这里先在一次预留好的缓冲里拼出 "text + 旧叶内容"，再整体移动回叶子。搬移量不超过 1024 个字符； 相比"新建单字符叶子再 join"，这点搬移便宜得多，而且避免了反复 Prepend 造成叶子碎片化。
#### `CollectRange`（方法）

```cpp
inline void CollectRange(const RopeNode* node, SizeType start, SizeType count, String& output)
```

把子树中 [start, start + count) 的字符追加到输出串。

- 参数 `node`：当前子树，可为空。
- 参数 `start`：相对当前子树的起始偏移。
- 参数 `count`：要提取的字符数。
- 参数 `output`：输出串。
- 说明：与 SplitTree 不同，这里**不复制树**，只沿路径读取：跨过内部结点时 用 weight 把区间映射到左右孩子。递归深度 O(log n)，总工作量与结果 长度成正比，额外开销只有路径上的结点。
#### `CountLeaves`（方法）

```cpp
inline SizeType CountLeaves(const RopeNode* node) noexcept
```

统计叶子数量（递归，深度 O(log n)）。

- 参数 `node`：子树，可为空。
- 返回：叶子个数。
- 说明：不使用 vector 做显式栈，因为本函数标记为 noexcept：在 noexcept 函数里做可能抛 bad_alloc 的分配会直接 terminate。AVL 高度是对数级， 递归深度完全安全。
#### `Rope`（类型）

```cpp
class Rope final {
```

以 AVL 平衡的 rope 表示大文本，支持任意位置的高效插入与删除。

- 说明：本类是可变的（每次修改就地改变树），不是持久化数据结构；拷贝是深拷贝。 所有下标与长度都以 `Char`（即 `char`，UTF-8 字节）为单位， 与 ASL::String 的字节语义一致，不负责拆分码点。
#### `Rope::Char`（别名）

```cpp
using Char = char
```

字符类型；Rope 固定为 UTF-8 字节。

#### `Rope::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

长度 / 下标的无符号类型。

#### `Rope::ViewType`（别名）

```cpp
using ViewType = ASL::StringView
```

只读视图类型，便于与 String 互操作。

#### `Rope::Rope`（方法）

```cpp
Rope() noexcept
```

构造空 Rope（没有根结点，Length()==0，Height()==0）。

#### `Rope::Rope`（方法）

```cpp
explicit Rope(StringView text)
```

用一段文本构造；文本会被切分成不超过 1024 字符的叶子。

- 参数 `text`：初始文本，按值拷贝，不保留对调用方缓冲的引用。
#### `Rope::Rope`（方法）

```cpp
Rope(const Rope& other) : root(Implementation::CloneTree(other.root.get()))
```

拷贝构造：深拷贝整棵树，副本与原件完全独立。

- 参数 `other`：源 Rope。
- 说明：不共享结点，因此修改副本不会影响原件。代价是 O(n) 时间与 O(n) 额外内存；这是为了换取与 List/String 一致的普通值语义。
#### `Rope::Rope`（方法）

```cpp
Rope(Rope&& other) noexcept
```

移动构造：偷走根指针，源对象变为合法的空 Rope。

- 参数 `other`：源 Rope。
#### `Rope::operator`（方法）

```cpp
Rope& operator=(const Rope& other)
```

拷贝赋值：先构造完整副本再替换，保证异常安全。

- 参数 `other`：源 Rope。
- 返回：自身引用。
- 说明：采用 copy-and-swap 的思路：如果克隆过程中抛异常，当前对象保持 原样；只有副本完整构造成功后才释放旧树。
#### `Rope::operator`（方法）

```cpp
Rope& operator=(Rope&& other) noexcept
```

移动赋值：释放当前树并接管源树，源对象变空。

- 参数 `other`：源 Rope。
- 返回：自身引用。
#### `Rope::~Rope`（方法）

```cpp
~Rope()
```

析构：unique_ptr 链递归释放结点，深度为 O(log n)。

#### `Rope::Length`（方法）

```cpp
SizeType Length() const noexcept
```

字符总数（所有叶子 text.Length() 之和）。

- 返回：长度；空 Rope 为 0。
#### `Rope::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：没有字符时为 true。
#### `Rope::At`（方法）

```cpp
Char At(SizeType index) const
```

读取指定位置的字符。

- 参数 `index`：逻辑下标，从 0 开始。
- 返回：该位置的字符。
- 说明：从根开始按 weight 下降：index < weight 走左子树，否则减去 weight 走右子树。每一步排除一整棵子树，因此是 O(log n)，而不是 O(n)。
- 异常 `ArgumentOutOfRangeException`：index 不小于 Length()。
#### `Rope::Append`（方法）

```cpp
void Append(StringView text)
```

在末尾追加文本。

- 参数 `text`：待追加文本，按值拷贝。
- 说明：快路径：右边界叶子合并后仍不超过 1024 字符时，直接追加到该叶子， 只回溯更新 O(log n) 个祖先的统计量；这避免了逐字符追加产生大量 单字符叶子。 慢路径：新建叶子（长文本则递归二分建树）后与当前树 join，仍为 O(log n + 文本长度 / 叶容量)。整体对"多次追加"是摊还 O(log n)。
#### `Rope::Prepend`（方法）

```cpp
void Prepend(StringView text)
```

在开头前插文本。

- 参数 `text`：待前插文本，按值拷贝。
- 说明：与 Append 对称：优先并进最左侧叶子（叶内搬移不超过 1024 字符）， 否则新建树后 join。这样反复 Prepend 不会退化成"一字符一叶"。
#### `Rope::Insert`（方法）

```cpp
void Insert(SizeType position, StringView text)
```

在指定位置插入文本。

- 参数 `position`：插入点，取值 [0, Length()]。
- 参数 `text`：待插入文本，按值拷贝。
- 说明：插入 = 在 position 处 split，再依次 join：左 + 新文本 + 右。 split 最坏 O(log^2 n)（每层用 join 重新平衡），两次 join 为 O(log n)，因此总复杂度与文档总长度无关——这正是 rope 相对连续 缓冲的核心收益。 先构造中段再 split，是为了让分配失败时尽可能保留原树。
- 异常 `ArgumentOutOfRangeException`：position 大于 Length()。
#### `Rope::Erase`（方法）

```cpp
void Erase(SizeType position, SizeType count)
```

删除从 position 开始的 count 个字符。

- 参数 `position`：起始下标，取值 [0, Length()]。
- 参数 `count`：删除个数；超过剩余长度时裁剪到末尾。
- 说明：约定与 GapBuffer::Delete 一致：`Erase(Length(), n)` 是无操作， count 过大时删除到末尾即可，不抛异常，便于实现"删到行尾"。实际的 删除由两次 split 完成：被切掉的中间树在函数返回时由 unique_ptr 递归释放，不需要逐字符搬移。
- 异常 `ArgumentOutOfRangeException`：position 大于 Length()。
#### `Rope::Replace`（方法）

```cpp
void Replace(SizeType position, SizeType count, StringView text)
```

把 [position, position + count) 替换为 text。

- 参数 `position`：起始下标，取值 [0, Length()]。
- 参数 `count`：被替换的字符数；超过剩余长度时裁剪。
- 参数 `text`：替换文本，按值拷贝；可为空（等价于删除）。
- 说明：一次 split 切出前缀，再一次 split 切掉旧内容，最后两次 join 接上 新文本与后缀。与 Erase 后再 Insert 等价，但少一次 O(log n) 的 切分/拼接。
- 异常 `ArgumentOutOfRangeException`：position 大于 Length()。
#### `Rope::ToString`（方法）

```cpp
String ToString() const
```

按中序把所有叶子拼成一个连续 String。

- 返回：完整文本；空 Rope 返回空串。
- 说明：使用显式栈而不是递归：虽然 AVL 高度只有 O(log n)，显式栈能让 ToString 的栈用量与树高解耦，也便于以后替换平衡策略时不必担心 递归深度。一次 Reserve 后逐叶 Append，总成本 O(n)。
#### `Rope::SubString`（方法）

```cpp
String SubString(SizeType position, SizeType count) const
```

提取子串（返回拥有内存的 String，不是视图）。

- 参数 `position`：起始下标，取值 [0, Length()]。
- 参数 `count`：字符数；超过剩余长度时裁剪。
- 返回：子串；count 为 0 或 position==Length() 时返回空串。
- 说明：沿树下降定位区间，只复制结果字符，不复制整棵树。若需要零拷贝， 请看文件头"为什么没有零拷贝 SubView"一节：本实现的叶子会被就地 修改，返回内部视图无法保证生命周期。
- 异常 `ArgumentOutOfRangeException`：position 大于 Length()。
#### `Rope::IndexOf`（方法）

```cpp
Int64 IndexOf(StringView pattern, SizeType from = 0) const
```

查找子串首次出现的位置。

- 参数 `pattern`：要查找的模式，可为空串。
- 参数 `from`：起始搜索下标。
- 返回：首次出现的下标；未找到返回 -1。
- 说明：语义对齐 std::string::find：from 超过 Length() 返回 -1；空模式在 from <= Length() 时返回 from。实现先把树扁平化为连续 String， 再做朴素的逐字符比较，最坏 O(n*m)。这是"正确性优先"的选择： 在 Rope 上逐结点跳转做匹配需要处理模式跨叶边界、回退等细节， 容易引入隐蔽错误；若未来有大文档上的高频查找需求，可以在叶子 序列上改用 KMP/BM，而不改变本接口。
#### `Rope::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有内容，释放整棵树。

- 说明：不保留容量：rope 的"容量"就是叶子，清空后保留空叶子没有意义。 unique_ptr::reset 递归释放，深度 O(log n)。
#### `Rope::Swap`（方法）

```cpp
void Swap(Rope& other) noexcept
```

与另一个 Rope 交换内容（O(1)，不复制字符）。

- 参数 `other`：另一个 Rope。
#### `Rope::Height`（方法）

```cpp
SizeType Height() const noexcept
```

树高：空树 0，单叶 1。

- 返回：根结点缓存的 AVL 高度。
- 说明：Height() 是测试平衡性的窗口：AVL 保证高度不超过 1.44 * log2(n + 2)，顺序追加 1 万个字符时应在十几层，而不会像 未平衡的链表那样达到上万层。
#### `Rope::LeafCount`（方法）

```cpp
SizeType LeafCount() const noexcept
```

叶子数量。

- 返回：叶子个数；空树为 0。
- 说明：叶子数反映文本被切分的粒度。由于 Append/Prepend 会向边界叶子合并， 顺序追加 1 万字符不会得到 1 万个叶子，而是约 10 个（每个接近 1024 字符），可据此验证"小字符串合并"确实生效。
#### `Swap`（方法）

```cpp
inline void Swap(Rope& left, Rope& right) noexcept
```

交换两个 Rope（ADL 版本）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
## ASL/Collections/RoundRobinSelector.h

#### `RoundRobinSelector`（类型）

```cpp
class RoundRobinSelector final {
```

轮询游标工具。

#### `RoundRobinSelector::RoundRobinSelector`（方法）

```cpp
RoundRobinSelector()
```

静态类，禁止实例化。

#### `RoundRobinSelector::Next`（方法）

```cpp
static SizeType Next(SizeType& cursor, SizeType count)
```

返回当前游标并将其循环推进到下一位置。

- 参数 `cursor`：游标引用，函数内取模更新。
- 参数 `count`：可选总数。
- 返回：count 为 0 时返回 InvalidIndex，否则返回推进前的下标。
## ASL/Collections/SkewHeap.h

#### `SkewHeap`（类型）

```cpp
class SkewHeap final {
```

斜堆（最小堆，可并堆）。

- 类型参数 `T`：元素类型。
- 类型参数 `TCompare`：严格弱序比较器，默认 std::less。
#### `SkewHeap::SkewHeap`（方法）

```cpp
SkewHeap()
```

构造空堆。

#### `SkewHeap::SkewHeap`（方法）

```cpp
SkewHeap(const SkewHeap&)
```

禁止拷贝。

#### `SkewHeap::operator`（方法）

```cpp
SkewHeap& operator=(const SkewHeap&)
```

禁止拷贝赋值。

#### `SkewHeap::SkewHeap`（方法）

```cpp
SkewHeap(SkewHeap&& other) noexcept : root_(other.root_) , owned_(std::move(other.owned_)) , freeList_(std::move(other.freeList_)) , count_(other.count_) , compare_(other.compare_)
```

移动构造。

- 参数 `other`：源堆。
#### `SkewHeap::operator`（方法）

```cpp
SkewHeap& operator=(SkewHeap&& other) noexcept
```

移动赋值。

- 参数 `other`：源堆。
- 返回：自身引用。
#### `SkewHeap::~SkewHeap`（方法）

```cpp
~SkewHeap()
```

析构：迭代释放全部节点。

#### `SkewHeap::Push`（方法）

```cpp
void Push(const T& value)
```

压入元素。

- 参数 `value`：元素值。
#### `SkewHeap::Pop`（方法）

```cpp
bool Pop(T& output)
```

弹出最小元素。

- 参数 `output`：被弹出的值。
- 返回：堆非空返回 true。
#### `SkewHeap::Top`（方法）

```cpp
bool Top(T& output) const
```

读取最小元素。

- 参数 `output`：最小值。
- 返回：堆非空返回 true。
#### `SkewHeap::Merge`（方法）

```cpp
void Merge(SkewHeap& other)
```

与另一个堆合并。

- 参数 `other`：源堆；合并后清空。
#### `SkewHeap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：堆大小。
#### `SkewHeap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：空堆返回 true。
#### `SkewHeap::Clear`（方法）

```cpp
void Clear()
```

清空堆。

## ASL/Collections/SkipList.h

#### `SkipList`（类型）

```cpp
class SkipList final {
```

跳表（有序唯一键集合）。

- 类型参数 `Key`：键类型。
- 类型参数 `Compare`：严格弱序比较器。
#### `SkipList::MaxSupportedLevel`（字段）

```cpp
static constexpr UInt32 MaxSupportedLevel = 32
```

支持的最大层级（栈上前驱数组的容量）。

#### `SkipList::SkipList`（方法）

```cpp
explicit SkipList(UInt32 maxLevel = 16, Float64 promotionProbability = 0.25, UInt32 seed = 0x9E3779B9u) : maxLevel(ClampLevel(maxLevel)) , probability(promotionProbability > 0.0 && promotionProbability < 1.0 ? promotionProbability : 0.25) , random(seed)
```

构造空跳表。

- 参数 `maxLevel`：最大层级（夹到 [1, 32]）。
- 参数 `promotionProbability`：层级提升概率（0, 1)。
- 参数 `seed`：随机数种子，便于复现测试。
#### `SkipList::SkipList`（方法）

```cpp
SkipList(const SkipList& other) : maxLevel(other.maxLevel) , probability(other.probability) , compare(other.compare) , random(other.random)
```

拷贝构造（逐项插入，保持同样的层级参数）。

- 参数 `other`：源跳表。
#### `SkipList::SkipList`（方法）

```cpp
SkipList(SkipList&& other) noexcept : head(other.head) , level(other.level) , maxLevel(other.maxLevel) , elementCount(other.elementCount) , probability(other.probability) , compare(std::move(other.compare)) , random(other.random)
```

移动构造。

- 参数 `other`：源跳表。
#### `SkipList::operator`（方法）

```cpp
SkipList& operator=(SkipList&& other) noexcept
```

移动赋值。

- 参数 `other`：源跳表。
- 返回：自身引用。
#### `SkipList::operator`（方法）

```cpp
SkipList& operator=(const SkipList&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const SkipList&`。
- 返回：操作结果。
#### `SkipList::~SkipList`（方法）

```cpp
~SkipList()
```

析构：释放所有节点。

#### `SkipList::Insert`（方法）

```cpp
bool Insert(const Key& key)
```

插入键。

- 参数 `key`：键。
- 返回：新增时 true；键已存在时 false。
#### `SkipList::Remove`（方法）

```cpp
bool Remove(const Key& key)
```

删除键。

- 参数 `key`：键。
- 返回：删除成功时 true。
#### `SkipList::Contains`（方法）

```cpp
bool Contains(const Key& key) const
```

查找键。

- 参数 `key`：键。
- 返回：存在时 true。
#### `SkipList::TryGetFloor`（方法）

```cpp
bool TryGetFloor(const Key& key, Key& out) const
```

不大于 key 的最大键。

- 参数 `key`：上界（含）。
- 参数 `out`：输出键。
- 返回：存在时 true。
#### `SkipList::TryGetCeiling`（方法）

```cpp
bool TryGetCeiling(const Key& key, Key& out) const
```

不小于 key 的最小键。

- 参数 `key`：下界（含）。
- 参数 `out`：输出键。
- 返回：存在时 true。
#### `SkipList::Range`（方法）

```cpp
void Range(const Key& from, const Key& to, Visitor&& visitor) const
```

按顺序访问 [from, to) 区间的键。

- 参数 `from`：起始键（含）。
- 参数 `to`：结束键（不含）。
- 参数 `visitor`：访问器；签名 void(const Key&)。
- 类型参数 `Visitor`：访问器类型。
- 说明：从 from 所在位置直接进入底层链，不从头遍历——这是跳表相对 平衡树更容易做好的地方（定位和扫描都只依赖前驱链）。
#### `SkipList::ForEach`（方法）

```cpp
void ForEach(Visitor&& visitor) const
```

按顺序访问所有键。

- 参数 `visitor`：访问器；签名 void(const Key&)。
- 类型参数 `Visitor`：访问器类型。
#### `SkipList::ForEachFrom`（方法）

```cpp
void ForEachFrom(const Key& start, Visitor&& visitor) const
```

从第一个 ≥ start 的键起按序访问其余键。

- 参数 `start`：起点（含；没有键 ≥ start 时回调零次）。
- 参数 `visitor`：访问器；签名 void(const Key&)。
- 类型参数 `Visitor`：访问器类型。
- 说明：定位走跳表层级（O(log n) 期望），遍历沿底层链表推进。
#### `SkipList::Cursor`（类型）

```cpp
class Cursor final {
```

有序游标：定位到首个 ≥ start 的键并按序推进（**活视图**）。

- 说明：定位走跳表层级（O(log n) 期望），推进沿底层链表 O(1)。 失效规则：游标存活期间 **Remove 当前键** 会使游标悬垂（未定义 行为）；Remove 其它键不影响；Insert 落在当前位置之后的新键会 出现在后续 Advance 里（底层链表插入语义）。不需要跨修改存活的 快照语义时，本游标比"先取全量再遍历"省一次 O(n) 拷贝。
#### `SkipList::Cursor::Cursor`（方法）

```cpp
explicit Cursor(const SkipList& list) : current_(list.head->Next[0])
```

从最小键开始的游标；空表时立即无效。

#### `SkipList::Cursor::Cursor`（方法）

```cpp
explicit Cursor(const SkipList& list, const Key& start)
```

定位到第一个 ≥ start 的键；没有这样的键时立即无效。

- 参数 `list`：宿主跳表（引用必须比游标活得久）。
- 参数 `start`：定位起点（含）。
#### `SkipList::Cursor::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否还有键可读。

- 返回：有效返回 true；越过末尾（或构造时空表）返回 false。
#### `SkipList::Cursor::Current`（方法）

```cpp
const Key& Current() const noexcept
```

当前键。

- 返回：当前键引用；仅在 IsValid() 为 true 时可读。
#### `SkipList::Cursor::Advance`（方法）

```cpp
void Advance()
```

推进到下一个键；越过末尾后 IsValid 变 false（可重复调用）。

#### `SkipList::Clear`（方法）

```cpp
void Clear()
```

清空。

#### `SkipList::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：个数。
#### `SkipList::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：没有元素时 true。
#### `SkipList::Level`（方法）

```cpp
UInt32 Level() const noexcept
```

当前最高层级（诊断用）。

- 返回：层级数。
## ASL/Collections/SlidingWindowMin.h

#### `SlidingWindowMin`（类型）

```cpp
class SlidingWindowMin final {
```

滑动窗口最小值工具。

#### `SlidingWindowMin::SlidingWindowMin`（方法）

```cpp
SlidingWindowMin()
```

静态类，禁止实例化。

#### `SlidingWindowMin::Compute`（方法）

```cpp
static SizeType Compute(const Int32* data, SizeType count, SizeType window, Int32* output)
```

用单调队列计算每个定长窗口的最小值。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `window`：窗口宽度，需大于 0。
- 参数 `output`：输出缓冲区，长度为 count - window + 1。
- 返回：输出窗口最小值个数；参数非法返回 0。
## ASL/Collections/SmallMapKernels.h

#### `SmallMapKernels`（类型）

```cpp
class SmallMapKernels final {
```

定容开放寻址整型映射内核内核。

#### `SmallMapKernels::SmallMapKernels`（方法）

```cpp
SmallMapKernels()
```

静态类，禁止实例化。

#### `SmallMapKernels::Mix`（方法）

```cpp
static UInt64 Mix(UInt64 key) noexcept
```

整型键雪崩混合。

- 参数 `key`：原始键。
- 返回：混合值。
#### `SmallMapKernels::Put`（方法）

```cpp
static bool Put(UInt64* keys, Int32* values, SizeType capacity, UInt64 key, Int32 value, bool* used = nullptr)
```

插入或更新键值对（空键用 used 标志判定）。

- 参数 `keys`：键数组。
- 参数 `values`：值数组。
- 参数 `capacity`：容量（2 的幂）。
- 参数 `key`：键。
- 参数 `value`：值。
- 参数 `used`：可选占用标记数组。
- 返回：写入成功返回 true，表满返回 false。
#### `SmallMapKernels::Get`（方法）

```cpp
static bool Get(const UInt64* keys, const Int32* values, SizeType capacity, UInt64 key, Int32& value, const bool* used = nullptr) noexcept
```

查找键对应值。

- 参数 `keys`：键数组。
- 参数 `values`：值数组。
- 参数 `capacity`：容量。
- 参数 `key`：键。
- 参数 `value`：输出值。
- 参数 `used`：可选占用标记数组。
- 返回：找到返回 true。
#### `SmallMapKernels::Erase`（方法）

```cpp
static bool Erase(UInt64* keys, SizeType capacity, UInt64 key, bool* used = nullptr) noexcept
```

删除键（开放寻址回填占位）。

- 参数 `keys`：键数组。
- 参数 `capacity`：容量。
- 参数 `key`：键。
- 参数 `used`：可选占用标记数组。
- 返回：存在并删除返回 true。
## ASL/Collections/SmallMapLinear.h

#### `SmallMapLinear`（类型）

```cpp
class SmallMapLinear final {
```

无分配的线性探测映射（键 UInt32，值 Int32）。

- 说明：容量取 2 的幂，使用 0xFFFFFFFF 作为空槽标记；表由调用方提供， 适合"一次请求内最多几十个键"的场景，避免建立完整 Dictionary。
#### `SmallMapLinear::EmptyKey`（字段）

```cpp
static constexpr UInt32 EmptyKey = 0xFFFFFFFFu
```

空槽标记。

#### `SmallMapLinear::SmallMapLinear`（方法）

```cpp
SmallMapLinear()
```

静态类，禁止实例化。

#### `SmallMapLinear::Clear`（方法）

```cpp
static void Clear(UInt32* keys, SizeType capacity) noexcept
```

清空表。

- 参数 `keys`：键数组。
- 参数 `capacity`：容量（2 的幂）。
#### `SmallMapLinear::Set`（方法）

```cpp
static bool Set(UInt32* keys, Int32* values, SizeType capacity, UInt32 key, Int32 value) noexcept
```

插入或覆盖。

- 参数 `keys`：键数组。
- 参数 `values`：值数组。
- 参数 `capacity`：容量（2 的幂）。
- 参数 `key`：键（不能为 0xFFFFFFFF）。
- 参数 `value`：值。
- 返回：插入成功或覆盖已有键返回 true；表满返回 false。
#### `SmallMapLinear::Get`（方法）

```cpp
static bool Get(const UInt32* keys, const Int32* values, SizeType capacity, UInt32 key, Int32& value) noexcept
```

查找键。

- 参数 `keys`：键数组。
- 参数 `values`：值数组。
- 参数 `capacity`：容量。
- 参数 `key`：键。
- 参数 `value`：输出值。
- 返回：命中返回 true。
#### `SmallMapLinear::Count`（方法）

```cpp
static SizeType Count(const UInt32* keys, SizeType capacity) noexcept
```

统计已用槽数。

- 参数 `keys`：键数组。
- 参数 `capacity`：容量。
- 返回：元素个数。
#### `SmallMapLinear::Erase`（方法）

```cpp
static bool Erase(UInt32* keys, Int32* values, SizeType capacity, UInt32 key) noexcept
```

删除键（后移填补，保持探测链完整）。

- 参数 `keys`：键数组。
- 参数 `values`：值数组。
- 参数 `capacity`：容量。
- 参数 `key`：键。
- 返回：删除成功返回 true。
## ASL/Collections/SmallOrderedSet.h

#### `SmallOrderedSet`（类型）

```cpp
class SmallOrderedSet final {
```

小型升序唯一整数集合。

#### `SmallOrderedSet::Insert`（方法）

```cpp
bool Insert(Int32 value)
```

插入元素。

- 参数 `value`：待插入整数。
- 返回：新插入返回 true；已存在返回 false。
#### `SmallOrderedSet::Erase`（方法）

```cpp
bool Erase(Int32 value)
```

删除元素。

- 参数 `value`：待删除整数。
- 返回：存在并删除返回 true。
#### `SmallOrderedSet::Contains`（方法）

```cpp
bool Contains(Int32 value) const noexcept
```

判断元素是否存在。

- 参数 `value`：待查整数。
- 返回：存在返回 true。
#### `SmallOrderedSet::Size`（方法）

```cpp
SizeType Size() const noexcept
```

元素数量。

- 返回：数量。
#### `SmallOrderedSet::At`（方法）

```cpp
Int32 At(SizeType index) const noexcept
```

按升序获取第 index 个元素。

- 参数 `index`：下标。
- 返回：元素值。
#### `SmallOrderedSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空集合。

## ASL/Collections/SortedDictionary.h

#### `SortedDictionary`（类型）

```cpp
class SortedDictionary {
```

类型 `SortedDictionary`：职责与用法见下列公开成员。

#### `SortedDictionary::KeyType`（别名）

```cpp
using KeyType = Key
```

别名 `KeyType`：等价于声明中的目标类型。

#### `SortedDictionary::MappedType`（别名）

```cpp
using MappedType = T
```

别名 `MappedType`：等价于声明中的目标类型。

#### `SortedDictionary::ValueType`（别名）

```cpp
using ValueType = StoredValue
```

别名 `ValueType`：等价于声明中的目标类型。

#### `SortedDictionary::KeyCompare`（别名）

```cpp
using KeyCompare = Compare
```

别名 `KeyCompare`：等价于声明中的目标类型。

#### `SortedDictionary::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `SortedDictionary::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `SortedDictionary::Reference`（别名）

```cpp
using Reference = StoredValue&
```

别名 `Reference`：等价于声明中的目标类型。

#### `SortedDictionary::ConstReference`（别名）

```cpp
using ConstReference = const StoredValue&
```

别名 `ConstReference`：等价于声明中的目标类型。

#### `SortedDictionary::Iterator`（别名）

```cpp
using Iterator = typename TreeType::Iterator
```

别名 `Iterator`：等价于声明中的目标类型。

#### `SortedDictionary::ConstIterator`（别名）

```cpp
using ConstIterator = typename TreeType::ConstIterator
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `SortedDictionary::ReverseIterator`（别名）

```cpp
using ReverseIterator = std::reverse_iterator<Iterator>
```

别名 `ReverseIterator`：等价于声明中的目标类型。

#### `SortedDictionary::ConstReverseIterator`（别名）

```cpp
using ConstReverseIterator = std::reverse_iterator<ConstIterator>
```

别名 `ConstReverseIterator`：等价于声明中的目标类型。

#### `SortedDictionary::SortedDictionary`（方法）

```cpp
SortedDictionary()
```

提供 `SortedDictionary` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::SortedDictionary`（方法）

```cpp
explicit SortedDictionary(const Compare& compare) : tree(compare)
```

提供 `SortedDictionary` 相关的功能；具体语义见实现。

- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::SortedDictionary`（方法）

```cpp
SortedDictionary(std::initializer_list<StoredValue> init)
```

提供 `SortedDictionary` 相关的功能；具体语义见实现。

- 参数 `init`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::SortedDictionary`（方法）

```cpp
SortedDictionary(const SortedDictionary& other)
```

提供 `SortedDictionary` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::SortedDictionary`（方法）

```cpp
SortedDictionary(SortedDictionary&& other) noexcept
```

提供 `SortedDictionary` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::operator`（方法）

```cpp
SortedDictionary& operator=(const SortedDictionary& other)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SortedDictionary::operator`（方法）

```cpp
SortedDictionary& operator=(SortedDictionary&& other) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SortedDictionary::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::RBegin`（方法）

```cpp
ReverseIterator RBegin() noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::RBegin`（方法）

```cpp
ConstReverseIterator RBegin() const noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::REnd`（方法）

```cpp
ReverseIterator REnd() noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::REnd`（方法）

```cpp
ConstReverseIterator REnd() const noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SortedDictionary::Insert`（方法）

```cpp
Pair<Iterator, bool> Insert(const StoredValue& value)
```

插入；键已存在时不覆盖，返回 {已存在位置, false}

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `SortedDictionary::Insert`（方法）

```cpp
Pair<Iterator, bool> Insert(StoredValue&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::Emplace`（方法）

```cpp
Pair<Iterator, bool> Emplace(Args&&... args)
```

就地构造键值

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::InsertOrAssign`（方法）

```cpp
Pair<Iterator, bool> InsertOrAssign(const Key& key, const T& value)
```

插入或覆盖：无论键是否存在都写入 value

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::InsertOrAssign`（方法）

```cpp
Pair<Iterator, bool> InsertOrAssign(const Key& key, T&& value)
```

插入或覆盖（右值版本：值被移动进树节点）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::TryEmplace`（方法）

```cpp
Pair<Iterator, bool> TryEmplace(const Key& key, Args&&... args)
```

就地构造值（键存在时什么都不做）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::Erase`（方法）

```cpp
SizeType Erase(const Key& key)
```

删除键，返回删除个数（0 或 1）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::Erase`（方法）

```cpp
Iterator Erase(Iterator position)
```

删除迭代器所指元素，返回后继

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::Swap`（方法）

```cpp
void Swap(SortedDictionary& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::Find`（方法）

```cpp
Iterator Find(const Key& key)
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SortedDictionary::Find`（方法）

```cpp
ConstIterator Find(const Key& key) const
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SortedDictionary::Contains`（方法）

```cpp
bool Contains(const Key& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedDictionary::Count`（方法）

```cpp
SizeType Count(const Key& key) const
```

键等于 key 的元素个数（0 或 1）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedDictionary::Add`（方法）

```cpp
void Add(const Key& key, const T& value)
```

对应 SortedDictionary.Add：键已存在时抛异常

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedDictionary::Add`（方法）

```cpp
void Add(const Key& key, T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::TryAdd`（方法）

```cpp
bool TryAdd(const Key& key, const T& value)
```

对应 SortedDictionary.TryAdd

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::TryAdd`（方法）

```cpp
bool TryAdd(const Key& key, T&& value)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedDictionary::SetItem`（方法）

```cpp
void SetItem(const Key& key, const T& value)
```

对应 SortedDictionary 的索引器写入

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedDictionary::SetItem`（方法）

```cpp
void SetItem(const Key& key, T&& value)
```

设置 `SetItem` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const Key& key) const
```

对应 SortedDictionary.ContainsKey

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::ContainsValue`（方法）

```cpp
bool ContainsValue(const T& value) const
```

对应 SortedDictionary.ContainsValue

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::Remove`（方法）

```cpp
bool Remove(const Key& key)
```

对应 SortedDictionary.Remove

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::TryGetValue`（方法）

```cpp
bool TryGetValue(const Key& key, T& value) const
```

对应 SortedDictionary.TryGetValue(key, out value)

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::GetValueOrDefault`（方法）

```cpp
T GetValueOrDefault(const Key& key) const
```

对应 SortedDictionary.GetValueOrDefault

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::GetValueOrDefault`（方法）

```cpp
T GetValueOrDefault(const Key& key, const T& defaultValue) const
```

获取 `GetValueOrDefault` 对应的值；只读，不改变对象状态。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `defaultValue`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SortedDictionary::Keys`（方法）

```cpp
Collections::List<Key> Keys() const
```

对应 SortedDictionary.Keys：按比较器顺序返回键的快照。

- 返回：新的键列表（不与字典共享存储）。
- 说明：与 .NET 的 `KeyCollection` 不同，这里返回的是**副本**而非活视图： 本库不做引用计数，返回视图无法保证字典改动后仍然有效，也不符合 「返回值语义、无共享状态」的既定取向。需要视图语义时直接用 `Begin()` / `End()` 迭代即可。
#### `SortedDictionary::Values`（方法）

```cpp
Collections::List<T> Values() const
```

对应 SortedDictionary.Values：按键顺序返回值快照。

- 返回：新的值列表（不与字典共享存储）。
#### `SortedDictionary::LowerBound`（方法）

```cpp
Iterator LowerBound(const Key& key)
```

提供 `LowerBound` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::LowerBound`（方法）

```cpp
ConstIterator LowerBound(const Key& key) const
```

提供 `LowerBound` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::UpperBound`（方法）

```cpp
Iterator UpperBound(const Key& key)
```

提供 `UpperBound` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::UpperBound`（方法）

```cpp
ConstIterator UpperBound(const Key& key) const
```

提供 `UpperBound` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::operator`（方法）

```cpp
T& operator[](const Key& key)
```

访问（键不存在时插入默认值）

#### `SortedDictionary::TryGetValue`（方法）

```cpp
T* TryGetValue(const Key& key)
```

访问（键不存在时返回 nullptr）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedDictionary::TryGetValue`（方法）

```cpp
const T* TryGetValue(const Key& key) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedDictionary::VerifyIntegrity`（方法）

```cpp
bool VerifyIntegrity() const
```

校验红黑树性质（测试用）

- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedDictionary::operator`（方法）

```cpp
bool operator==(const SortedDictionary& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SortedDictionary::operator`（方法）

```cpp
bool operator!=(const SortedDictionary& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Swap`（方法）

```cpp
inline void Swap(SortedDictionary<Key, T, Compare, Allocator>& lhs, SortedDictionary<Key, T, Compare, Allocator>& rhs) noexcept
```

执行 `Swap` 定义的操作；具体语义见实现。

- 参数 `lhs`：其类型与用途由方法签名决定。
- 参数 `rhs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/SortedList.h

#### `SortedList`（类型）

```cpp
class SortedList {
```

类型 `SortedList`：职责与用法见下列公开成员。

#### `SortedList::SortedList`（方法）

```cpp
SortedList()
```

提供 `SortedList` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::SortedList`（方法）

```cpp
explicit SortedList(Comparer keyComparer) : comparer(std::move(keyComparer))
```

提供 `SortedList` 相关的功能；具体语义见实现。

- 参数 `keyComparer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SortedList::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedList::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SortedList::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

提供 `Reserve` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::ContainsKey`（方法）

```cpp
bool ContainsKey(const TKey& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedList::ContainsValue`（方法）

```cpp
bool ContainsValue(const TValue& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedList::TryGetValue`（方法）

```cpp
bool TryGetValue(const TKey& key, TValue& value) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::GetValueOrDefault`（方法）

```cpp
TValue GetValueOrDefault(const TKey& key, const TValue& fallback = TValue()) const
```

取不到时返回 fallback

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::Add`（方法）

```cpp
void Add(const TKey& key, const TValue& value)
```

插入；键已存在时抛异常（与 .NET 的 Add 一致）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::Add`（方法）

```cpp
void Add(const TKey& key, TValue&& value)
```

Add 的右值重载

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::TryAdd`（方法）

```cpp
bool TryAdd(const TKey& key, const TValue& value)
```

键已存在时返回 false

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::TryAdd`（方法）

```cpp
bool TryAdd(const TKey& key, TValue&& value)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::SetItem`（方法）

```cpp
void SetItem(const TKey& key, const TValue& value)
```

插入或覆盖（等价于索引器赋值）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::SetItem`（方法）

```cpp
void SetItem(const TKey& key, TValue&& value)
```

SetItem 的右值重载

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::operator`（方法）

```cpp
TValue& operator[](const TKey& key)
```

按键取值；不存在时抛异常（.NET 索引器语义）

#### `SortedList::operator`（方法）

```cpp
const TValue& operator[](const TKey& key) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `SortedList::GetOrAdd`（方法）

```cpp
TValue& GetOrAdd(const TKey& key)
```

按键取值；不存在时插入默认值并返回引用（Dictionary 的 [] 语义）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SortedList::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::RemoveAt`（方法）

```cpp
bool RemoveAt(SizeType index)
```

按位置删除（.NET 的 RemoveAt）

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::IndexOfKey`（方法）

```cpp
SizeType IndexOfKey(const TKey& key) const
```

提供 `IndexOfKey` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::IndexOfValue`（方法）

```cpp
SizeType IndexOfValue(const TValue& value) const
```

提供 `IndexOfValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::GetKeyAtIndex`（方法）

```cpp
const TKey& GetKeyAtIndex(SizeType index) const
```

获取 `GetKeyAtIndex` 对应的值；只读，不改变对象状态。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SortedList::GetValueAtIndex`（方法）

```cpp
TValue& GetValueAtIndex(SizeType index)
```

获取 `GetValueAtIndex` 对应的值；只读，不改变对象状态。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SortedList::GetValueAtIndex`（方法）

```cpp
const TValue& GetValueAtIndex(SizeType index) const
```

获取 `GetValueAtIndex` 对应的值；只读，不改变对象状态。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SortedList::SetValueAtIndex`（方法）

```cpp
void SetValueAtIndex(SizeType index, const TValue& value)
```

设置 `SetValueAtIndex` 对应的值；校验与副作用见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::Keys`（方法）

```cpp
Collections::List<TKey> Keys() const
```

提供 `Keys` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::Values`（方法）

```cpp
Collections::List<TValue> Values() const
```

提供 `Values` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::Entries`（方法）

```cpp
const Collections::List<Entry>& Entries() const noexcept
```

提供 `Entries` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedList::IsSorted`（方法）

```cpp
bool IsSorted() const
```

键是否按升序排列（调试 / 自检用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/SortedSet.h

#### `SortedSet`（类型）

```cpp
class SortedSet {
```

类型 `SortedSet`：职责与用法见下列公开成员。

#### `SortedSet::KeyType`（别名）

```cpp
using KeyType = T
```

别名 `KeyType`：等价于声明中的目标类型。

#### `SortedSet::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `SortedSet::KeyCompare`（别名）

```cpp
using KeyCompare = Compare
```

别名 `KeyCompare`：等价于声明中的目标类型。

#### `SortedSet::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `SortedSet::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `SortedSet::Reference`（别名）

```cpp
using Reference = const T&
```

别名 `Reference`：等价于声明中的目标类型。

#### `SortedSet::SelfType`（别名）

```cpp
using SelfType = SortedSet<T, Compare, Allocator>
```

别名 `SelfType`：等价于声明中的目标类型。

#### `SortedSet::ConstReference`（别名）

```cpp
using ConstReference = const T&
```

别名 `ConstReference`：等价于声明中的目标类型。

#### `SortedSet::Iterator`（别名）

```cpp
using Iterator = typename TreeType::Iterator
```

别名 `Iterator`：等价于声明中的目标类型。

#### `SortedSet::ConstIterator`（别名）

```cpp
using ConstIterator = typename TreeType::ConstIterator
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `SortedSet::ReverseIterator`（别名）

```cpp
using ReverseIterator = std::reverse_iterator<Iterator>
```

别名 `ReverseIterator`：等价于声明中的目标类型。

#### `SortedSet::ConstReverseIterator`（别名）

```cpp
using ConstReverseIterator = std::reverse_iterator<ConstIterator>
```

别名 `ConstReverseIterator`：等价于声明中的目标类型。

#### `SortedSet::SortedSet`（方法）

```cpp
SortedSet()
```

提供 `SortedSet` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::SortedSet`（方法）

```cpp
explicit SortedSet(const Compare& compare) : tree(compare)
```

提供 `SortedSet` 相关的功能；具体语义见实现。

- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::SortedSet`（方法）

```cpp
SortedSet(std::initializer_list<T> init)
```

提供 `SortedSet` 相关的功能；具体语义见实现。

- 参数 `init`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::SortedSet`（方法）

```cpp
SortedSet(const SortedSet& other)
```

提供 `SortedSet` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::SortedSet`（方法）

```cpp
SortedSet(SortedSet&& other) noexcept
```

提供 `SortedSet` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::operator`（方法）

```cpp
SortedSet& operator=(const SortedSet& other)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SortedSet::operator`（方法）

```cpp
SortedSet& operator=(SortedSet&& other) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `SortedSet::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::RBegin`（方法）

```cpp
ReverseIterator RBegin() noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::RBegin`（方法）

```cpp
ConstReverseIterator RBegin() const noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::REnd`（方法）

```cpp
ReverseIterator REnd() noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::REnd`（方法）

```cpp
ConstReverseIterator REnd() const noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SortedSet::Insert`（方法）

```cpp
Pair<Iterator, bool> Insert(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::Insert`（方法）

```cpp
Pair<Iterator, bool> Insert(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::Emplace`（方法）

```cpp
Pair<Iterator, bool> Emplace(Args&&... args)
```

提供 `Emplace` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::Erase`（方法）

```cpp
SizeType Erase(const T& value)
```

移除 `Erase` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::Erase`（方法）

```cpp
Iterator Erase(Iterator position)
```

移除 `Erase` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::Swap`（方法）

```cpp
void Swap(SortedSet& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::Find`（方法）

```cpp
Iterator Find(const T& value)
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SortedSet::Find`（方法）

```cpp
ConstIterator Find(const T& value) const
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SortedSet::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SortedSet::LowerBound`（方法）

```cpp
Iterator LowerBound(const T& value)
```

提供 `LowerBound` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::LowerBound`（方法）

```cpp
ConstIterator LowerBound(const T& value) const
```

提供 `LowerBound` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::UpperBound`（方法）

```cpp
Iterator UpperBound(const T& value)
```

提供 `UpperBound` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::UpperBound`（方法）

```cpp
ConstIterator UpperBound(const T& value) const
```

提供 `UpperBound` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::VerifyIntegrity`（方法）

```cpp
bool VerifyIntegrity() const
```

校验红黑树性质（测试用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::operator`（方法）

```cpp
bool operator==(const SortedSet& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SortedSet::operator`（方法）

```cpp
bool operator!=(const SortedSet& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SortedSet::Add`（方法）

```cpp
bool Add(const T& value)
```

对应 SortedSet.Add：返回是否真的插入了。

- 参数 `value`：待插入元素。
- 返回：插入成功时为 true。
#### `SortedSet::Remove`（方法）

```cpp
bool Remove(const T& value)
```

对应 SortedSet.Remove。

- 参数 `value`：待移除元素。
- 返回：移除成功时为 true。
#### `SortedSet::UnionWith`（方法）

```cpp
void UnionWith(const SelfType& other)
```

对应 UnionWith：并入 other 的全部元素。

- 参数 `other`：另一个集合。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::IntersectWith`（方法）

```cpp
void IntersectWith(const SelfType& other)
```

对应 IntersectWith：只保留同时出现在 other 里的元素。

- 参数 `other`：另一个集合。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::ExceptWith`（方法）

```cpp
void ExceptWith(const SelfType& other)
```

对应 ExceptWith：移除出现在 other 里的元素。

- 参数 `other`：另一个集合。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::SymmetricExceptWith`（方法）

```cpp
void SymmetricExceptWith(const SelfType& other)
```

对应 SymmetricExceptWith：只保留恰好出现在一边的元素。

- 参数 `other`：另一个集合。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SortedSet::IsSubsetOf`（方法）

```cpp
bool IsSubsetOf(const SelfType& other) const
```

对应 IsSubsetOf：本集合的每个元素都在 other 里。

- 参数 `other`：另一个集合。
- 返回：是子集时为 true。
#### `SortedSet::IsProperSubsetOf`（方法）

```cpp
bool IsProperSubsetOf(const SelfType& other) const
```

对应 IsProperSubsetOf：真子集（是子集且元素更少）。

- 参数 `other`：另一个集合。
- 返回：是真子集时为 true。
#### `SortedSet::IsSupersetOf`（方法）

```cpp
bool IsSupersetOf(const SelfType& other) const
```

对应 IsSupersetOf：other 的每个元素都在本集合里。

- 参数 `other`：另一个集合。
- 返回：是超集时为 true。
#### `SortedSet::IsProperSupersetOf`（方法）

```cpp
bool IsProperSupersetOf(const SelfType& other) const
```

对应 IsProperSupersetOf：真超集（是超集且元素更多）。

- 参数 `other`：另一个集合。
- 返回：是真超集时为 true。
#### `SortedSet::Overlaps`（方法）

```cpp
bool Overlaps(const SelfType& other) const
```

对应 Overlaps：两个集合有公共元素。

- 参数 `other`：另一个集合。
- 返回：有交集时为 true。
#### `SortedSet::SetEquals`（方法）

```cpp
bool SetEquals(const SelfType& other) const
```

对应 SetEquals：两个集合元素完全相同。

- 参数 `other`：另一个集合。
- 返回：相等时为 true。
#### `Swap`（方法）

```cpp
inline void Swap(SortedSet<T, Compare, Allocator>& lhs, SortedSet<T, Compare, Allocator>& rhs) noexcept
```

执行 `Swap` 定义的操作；具体语义见实现。

- 参数 `lhs`：其类型与用途由方法签名决定。
- 参数 `rhs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/Span.h

#### `Span`（类型）

```cpp
class Span {
```

类型 `Span`：职责与用法见下列公开成员。

#### `Span::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `Span::ValueType`（别名）

```cpp
using ValueType = typename std::remove_cv<T>::type
```

别名 `ValueType`：等价于声明中的目标类型。

#### `Span::SizeType`（别名）

```cpp
using SizeType = ASL::SizeType
```

别名 `SizeType`：等价于声明中的目标类型。

#### `Span::Pointer`（别名）

```cpp
using Pointer = T*
```

别名 `Pointer`：等价于声明中的目标类型。

#### `Span::ConstPointer`（别名）

```cpp
using ConstPointer = const T*
```

别名 `ConstPointer`：等价于声明中的目标类型。

#### `Span::Reference`（别名）

```cpp
using Reference = T&
```

别名 `Reference`：等价于声明中的目标类型。

#### `Span::ConstReference`（别名）

```cpp
using ConstReference = const T&
```

别名 `ConstReference`：等价于声明中的目标类型。

#### `Span::Iterator`（别名）

```cpp
using Iterator = T*
```

别名 `Iterator`：等价于声明中的目标类型。

#### `Span::ConstIterator`（别名）

```cpp
using ConstIterator = const T*
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `Span::ReverseIterator`（别名）

```cpp
using ReverseIterator = std::reverse_iterator<Iterator>
```

别名 `ReverseIterator`：等价于声明中的目标类型。

#### `Span::ExtentValue`（字段）

```cpp
static constexpr SizeType ExtentValue = Extent
```

保存 `ExtentValue` 的状态；类型与取值范围见声明。

#### `Span::Span`（方法）

```cpp
Span() noexcept : dataPointer(nullptr) , elementCount(0)
```

提供 `Span` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::Span`（方法）

```cpp
Span(T* pointer, SizeType count) noexcept : dataPointer(pointer) , elementCount(count)
```

提供 `Span` 相关的功能；具体语义见实现。

- 参数 `pointer`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::Span`（方法）

```cpp
Span(T* first, T* last) noexcept : dataPointer(first) , elementCount(static_cast<SizeType>(last - first))
```

提供 `Span` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::Span`（方法）

```cpp
Span(T (&array)[N]) noexcept : dataPointer(array) , elementCount(N)
```

构造 `Span`：按参数初始化实例。

- 参数 `arg1`：输入参数 `T (&array)[N]`。
#### `Span::Span`（方法）

```cpp
explicit Span(Container& container) noexcept : dataPointer(container.Data()) , elementCount(container.Count())
```

从任何提供 Data() / Count() 的连续容器构造

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::Span`（方法）

```cpp
Span(const Span<U, OtherExtent>& other) noexcept : dataPointer(other.Data()) , elementCount(other.Count())
```

提供 `Span` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::Data`（方法）

```cpp
T* Data() const noexcept
```

提供 `Data` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Span::SizeInBytes`（方法）

```cpp
SizeType SizeInBytes() const noexcept
```

返回 `SizeInBytes` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Span::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Span::operator`（方法）

```cpp
Reference operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Span::At`（方法）

```cpp
Reference At(SizeType index) const
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::Front`（方法）

```cpp
Reference Front() const
```

提供 `Front` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Span::Back`（方法）

```cpp
Reference Back() const
```

提供 `Back` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Span::SubSpan`（方法）

```cpp
Span<T, DynamicExtent> SubSpan(SizeType offset, SizeType count = DynamicExtent) const noexcept
```

取子视图：从 offset 开始最多 count 个元素

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `count`：元素个数。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Span::First`（方法）

```cpp
Span<T, DynamicExtent> First(SizeType count) const noexcept
```

前 count 个元素

- 参数 `count`：元素个数。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Span::Last`（方法）

```cpp
Span<T, DynamicExtent> Last(SizeType count) const noexcept
```

后 count 个元素

- 参数 `count`：元素个数。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Span::Begin`（方法）

```cpp
Iterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::End`（方法）

```cpp
Iterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::RBegin`（方法）

```cpp
ReverseIterator RBegin() const noexcept
```

提供 `RBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::REnd`（方法）

```cpp
ReverseIterator REnd() const noexcept
```

提供 `REnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::AsBytes`（方法）

```cpp
Span<const Byte, DynamicExtent> AsBytes() const noexcept
```

按只读字节重新解释

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::AsWritableBytes`（方法）

```cpp
Span<Byte, DynamicExtent> AsWritableBytes() const noexcept
```

按可写字节重新解释（仅非 const 元素可用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::CopyFrom`（方法）

```cpp
SizeType CopyFrom(Span<const ValueType> source) noexcept
```

逐元素复制（长度不足时按较短者复制），返回实际复制的元素数

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::Fill`（方法）

```cpp
void Fill(const ValueType& value) noexcept
```

用 value 填满整个视图

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::From`（方法）

```cpp
static Span From(T* pointer, SizeType count) noexcept
```

从输入构造或解析出 `From` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `pointer`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Span::From`（方法）

```cpp
static Span From(T* first, T* last) noexcept
```

从输入构造或解析出 `From` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/SparseSet.h

#### `SparseSet`（类型）

```cpp
class SparseSet final {
```

紧凑整数域上的 O(1) 集合。

- 类型参数 `T`：元素类型（整数或枚举）。
#### `SparseSet::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `SparseSet::SparseSet`（方法）

```cpp
SparseSet()
```

构造 `SparseSet`：按参数初始化实例。

#### `SparseSet::SparseSet`（方法）

```cpp
explicit SparseSet(SizeType capacity)
```

预分配值域与元素容量。

- 参数 `capacity`：预期最大键值 + 1。
#### `SparseSet::Reserve`（方法）

```cpp
void Reserve(SizeType capacity)
```

预分配值域（不影响已有元素）。

#### `SparseSet::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

值域宽度（sparse 数组长度）。

#### `SparseSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

#### `SparseSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `SparseSet::Contains`（方法）

```cpp
bool Contains(T value) const noexcept
```

是否存在。

#### `SparseSet::Insert`（方法）

```cpp
bool Insert(T value)
```

插入；已存在或键为负时返回 false。

#### `SparseSet::Remove`（方法）

```cpp
bool Remove(T value)
```

删除；不存在或键为负时返回 false。

#### `SparseSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空（保持值域分配，便于复用）。

#### `SparseSet::ShrinkToFit`（方法）

```cpp
void ShrinkToFit()
```

释放值域与元素存储。

#### `SparseSet::Values`（方法）

```cpp
const List<T>& Values() const noexcept
```

紧密元素数组（只读，遍历顺序不保证稳定）。

#### `SparseSet::ForEach`（方法）

```cpp
void ForEach(Visitor visitor) const
```

按 dense 顺序访问每个元素。

#### `SparseSet::UnionWith`（方法）

```cpp
void UnionWith(const SparseSet& other)
```

两个集合的并（就地）。

#### `SparseSet::IntersectWith`（方法）

```cpp
void IntersectWith(const SparseSet& other)
```

两个集合的交（就地，只保留 other 中也存在的元素）。

## ASL/Collections/Specialized.h

#### `BitVector32`（类型）

```cpp
class BitVector32 {
```

类型 `BitVector32`：职责与用法见下列公开成员。

#### `BitVector32::Section`（类型）

```cpp
class Section {
```

位段：按掩码与位移定义一小段连续比特

#### `BitVector32::Section::Section`（方法）

```cpp
Section() noexcept : mask(0) , offset(0)
```

构造“整值段”：掩码为 0、位移为 0。

- 说明：掩码为 0 时 `BitVector32::operator[]` 走特例分支，直接返回完整 32 位， 而不是按位与（否则结果恒为 0）。要访问整个向量时用这个默认构造。
#### `BitVector32::Section::Section`（方法）

```cpp
Section(UInt16 sectionMask, Int16 sectionOffset) noexcept : mask(sectionMask) , offset(sectionOffset)
```

用给定掩码与位移直接构造位段。

- 参数 `sectionMask`：已左移到目标位置的掩码；应为连续的低位 1，本构造不做校验。
- 参数 `sectionOffset`：该段最低位在向量中的下标，0 到 31；与掩码不匹配会导致读写错位。
- 说明：除非确有需要，优先用 `CreateSection` 生成，避免掩码与位移不自洽。
#### `BitVector32::Section::Mask`（方法）

```cpp
UInt16 Mask() const noexcept
```

读取位段的掩码。

- 返回：掩码值；0 表示该段是“整值段”（由默认构造产生）。
#### `BitVector32::Section::Offset`（方法）

```cpp
Int16 Offset() const noexcept
```

读取位段的右移位数。

- 返回：该段最低位在 32 位向量中的下标，0 到 31。
#### `BitVector32::Section::CreateSection`（方法）

```cpp
static Section CreateSection(Int16 maxValue)
```

由"最大值"推导掩码：maxValue = 7 → 3 位

- 参数 `maxValue`：该段需要容纳的最大值，取值范围 1 到 32767；0 或负数抛 `ArgumentOutOfRangeException`。
- 返回：从第 0 位起、位宽恰好能表示 0 到 的连续低位数。
- 说明：位宽 = 能表示 0 到 `maxValue` 的最少位数，例如 1 需要 1 位、7 需要 3 位、8 需要 4 位； 参数类型是 `Int16`，所以最多只能得到 15 位的段。掩码是连续的低位 1，位移恒为 0。
#### `BitVector32::Section::CreateSection`（方法）

```cpp
static Section CreateSection(Int16 maxValue, const Section& previous)
```

在已有位段之后再切一段（自动跳过已占用位）

- 参数 `maxValue`：新段要容纳的最大值，语义同单参数版本；1 到 32767，越界抛 `ArgumentOutOfRangeException`。
- 参数 `previous`：前一个位段，新段紧接它之后；应来自 `CreateSection`（掩码为连续低位 1）， 否则“已占用位数”会被算错。传默认构造的整值段（掩码 0）等价于从第 0 位开始。
- 返回：掩码已左移、位移为前一占用位数的新位段。
- 说明：新段总占用位数超过 16 位时抛 `ArgumentOutOfRangeException`（底层掩码是 `UInt16`）； 也就是说单个向量最多容纳 16 位的“有效载荷”，不是 32 位。
#### `BitVector32::BitVector32`（方法）

```cpp
BitVector32() noexcept : bits(0)
```

构造全 0 的位向量（32 个开关全部关闭）。

#### `BitVector32::BitVector32`（方法）

```cpp
explicit BitVector32(UInt32 initial) noexcept : bits(initial)
```

用给定初值构造位向量，便于从序列化的整数恢复状态。

- 参数 `initial`：按位解释的初值；不会做任何掩码或校验，原样保存。
#### `BitVector32::Data`（方法）

```cpp
UInt32 Data() const noexcept
```

读取完整的 32 位原始值。

- 返回：当前向量的位模式，适合整体持久化或与 `BitVector32(initial)` 配对使用。
#### `BitVector32::CreateMask`（方法）

```cpp
static Section CreateMask() noexcept
```

整个 32 位向量当作一个"位段"

- 返回：掩码为 `0xFFFF`、位移为 0 的位段。
- 说明：与 .NET 有差异：.NET 的 `CreateMask()` 返回掩码 0，从而覆盖全部 32 位； 本实现返回 `0xFFFF`，只覆盖低 16 位。要读写完整 32 位，请用默认构造的 `Section` （掩码 0 时按整值处理），或直接调用 `Data()`。
#### `BitVector32::operator`（方法）

```cpp
bool operator[](Int32 bit) const
```

按位下标读取单个开关。

- 参数 `bit`：位下标，0 是最低位；必须在 0 到 31 之间，否则抛 `ArgumentOutOfRangeException`。
- 返回：该位为 1 时 true。
#### `BitVector32::GetBit`（方法）

```cpp
bool GetBit(Int32 bit) const
```

以位下标访问：`vector[3] = true`

- 参数 `bit`：位下标，0 是最低位；越界（小于 0 或不小于 32）抛 `ArgumentOutOfRangeException`。
- 返回：该位为 1 时 true；行为与 `operator[](Int32)` 完全一致，只是名字更直白。
#### `BitVector32::SetBit`（方法）

```cpp
void SetBit(Int32 bit, bool value)
```

按位下标写入单个开关，其余位保持不变。

- 参数 `bit`：位下标，0 是最低位；必须在 0 到 31 之间，否则抛 `ArgumentOutOfRangeException`。
- 参数 `value`：true 置 1，false 清 0。
#### `BitVector32::operator`（方法）

```cpp
Int32 operator[](const Section& section) const noexcept
```

按位段读写

- 参数 `section`：位段，一般由 `Section::CreateSection` 链式生成；传默认构造的段（掩码 0）表示整值访问。
- 返回：该段的值 = 按位与掩码后右移位移。掩码为 0 时直接返回完整 32 位并按 `Int32` 解释， 因此最高位为 1 时会得到负数。
- 说明：不做越界检查，位移与掩码不自洽时读到的是错位数据；本函数为 O(1) 且不可抛异常。
#### `BitVector32::SetSection`（方法）

```cpp
void SetSection(const Section& section, Int32 value)
```

把一个值写进位段：段内按掩码写入，段外的位保持不变。

- 参数 `section`：目标位段，通常由 `Section::CreateSection` 生成；掩码为 0 时退化为整体覆盖。
- 参数 `value`：要写入的值，必须落在 0 到该段可表示的最大值（掩码右移位移后的结果）之间； 掩码为 0 时按完整 32 位解释，负数会以补码形式整体写入。
- 说明：段内越界（负数或超出段宽）抛 `ArgumentOutOfRangeException`，不会静默截断——与手工位运算不同， 可用来尽早暴露配置错误。整体覆盖分支不做任何范围检查。
#### `BitVector32::ToString`（方法）

```cpp
String ToString() const
```

把向量渲染成 32 个字符的 0/1 串，最高位在左、最低位在右。

- 返回：定长 32 字符的字符串，例如全 0 时为 32 个 `'0'`；仅用于显示与调试。
- 说明：每次调用都会新建 `StringBuilder`，不要放在热路径；输出格式与 .NET 的 `BitVector32.ToString()` 一致。
#### `FoldKey`（方法）

```cpp
inline String FoldKey(const String& key)
```

大小写不敏感的键：统一转成小写，避免每次比较都转换

- 参数 `key`：原始键，可含任意字节；不会被修改。
- 返回：仅把 ASCII 大写字母 `A`~`Z` 换成小写后的新字符串。
- 说明：只处理 ASCII：非 ASCII 字符（中文、带重音的拉丁字母等）原样保留，因此“大小写不敏感”对这些字符不成立。 与 .NET 用 `StringComparer.OrdinalIgnoreCase`/InvariantCulture 的行为并不等价，跨语言场景需自行归一化。 复杂度 O(n)，每次查找都会重新折叠（未缓存），键很多时是主要开销。
#### `NameValueCollection`（类型）

```cpp
class NameValueCollection {
```

类型 `NameValueCollection`：职责与用法见下列公开成员。

#### `NameValueCollection::NameValueCollection`（方法）

```cpp
explicit NameValueCollection(bool isCaseSensitive = false) : caseSensitive(isCaseSensitive)
```

构造空集合，并指定键比较是否区分大小写。

- 参数 `isCaseSensitive`：true 表示 `"Host"` 与 `"host"` 是两个不同的键；默认 false（与 .NET 一致，适合 HTTP 头、查询串）。 大小写不敏感时只折叠 ASCII 字母，非 ASCII 字符仍按原样比较。
#### `NameValueCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键的数量（不是值的总数）。

- 返回：不同键的个数；同一个键追加多个值时该计数不变。
#### `NameValueCollection::HasKeys`（方法）

```cpp
bool HasKeys() const noexcept
```

集合里是否至少有一个键。

- 返回：非空为 true，等价于 `Count() != 0`。
- 说明：名字沿用 .NET（表示“有键”），与“是否有值”同义，因为条目总是至少带一个值。
#### `NameValueCollection::Add`（方法）

```cpp
void Add(const String& name, const String& value)
```

追加一个值（同键多值不会被覆盖）

- 参数 `name`：键；不存在则新建条目，已存在则追加到该键的值列表末尾。
- 参数 `value`：要追加的值，原样保存，可为空串。
- 说明：与 `Set` 的区别在于保留已有值：`Add("a","1")` 后再 `Add("a","2")`， 读取 `Get("a")` 得到 `"1,2"`。
#### `NameValueCollection::Set`（方法）

```cpp
void Set(const String& name, const String& value)
```

覆盖：先清空该键的所有值

- 参数 `name`：键；不存在时等价于 `Add`，会新建条目。
- 参数 `value`：覆盖后该键唯一的值，可为空串。
- 说明：只影响这一个键，其它键的条目与顺序不变；条目位置保持首次插入时的次序。
#### `NameValueCollection::SetAt`（方法）

```cpp
void SetAt(const String& name, SizeType position, const String& value)
```

原地替换第 index 个值

- 参数 `name`：键；必须已存在，否则抛 `ArgumentOutOfRangeException`。
- 参数 `position`：该键内值的下标，从 0 开始；必须小于该键的值个数，否则抛 `ArgumentOutOfRangeException`。
- 参数 `value`：替换后的值，可为空串。
- 说明：不会改变值的个数，也不改变键的顺序；与 .NET 的同名方法一样不提供插入语义。
#### `NameValueCollection::Get`（方法）

```cpp
String Get(const String& name) const
```

读取：多值用逗号连接（与 .NET 一致）

- 参数 `name`：键；比较方式由构造参数决定。
- 返回：该键所有值按加入顺序用 `','` 连接（不加空格）的结果；键不存在时返回空串。
- 说明：“键不存在”和“值为空串”都得到空串，无法区分——需要区分时用 `HasKey` 或 `GetValues`。 合并过程会新建字符串，O(值总长度)；值本身含逗号时无法再可靠拆分。
#### `NameValueCollection::Get`（方法）

```cpp
String Get(SizeType index) const
```

按键取下标

- 参数 `index`：条目下标（按首次插入顺序），从 0 开始；越界不会抛异常，直接返回空串。
- 返回：与直接按该位置的键调用 `Get` 相同（多值逗号合并）。
- 说明：按位置读取的容错策略与 `GetKey` 一致；需要严格校验时先比较 `Count()`。
#### `NameValueCollection::GetValues`（方法）

```cpp
List<String> GetValues(const String& name) const
```

取出该键的全部值

- 参数 `name`：键；键不存在时按空列表处理，不抛异常。
- 返回：值列表的副本，保持加入顺序；调用方可自由修改，不影响集合本身。
- 说明：与 `Get` 不同，这里能区分“没有值”和“有一个空串值”（后者得到含一个空串的列表）。 每次调用都会复制整个列表，热路径上建议改用 `Get` 或自行缓存。
#### `NameValueCollection::GetKey`（方法）

```cpp
String GetKey(SizeType index) const
```

按位置取键名。

- 参数 `index`：条目下标（按首次插入顺序），从 0 开始；越界返回空串而不抛异常。
- 返回：首次插入时记录的原始大小写键名；用于回显 HTTP 头等场景。
#### `NameValueCollection::AllKeys`（方法）

```cpp
List<String> AllKeys() const
```

按插入顺序取出所有键。

- 返回：键名列表副本，保留首次插入时的大小写。
- 说明：与 `AllValues` 不保证一一对应：一个键可能对应多个值，串行遍历两者会错位。
#### `NameValueCollection::AllValues`（方法）

```cpp
List<String> AllValues() const
```

按条目顺序取出所有值（同一键的多个值连续排列）。

- 返回：值的扁平副本，个数等于值的总数，可能大于 `Count()`。
- 说明：无法从结果反推每个值属于哪个键；需要保留结构时用 `AllKeys` + `GetValues`。
#### `NameValueCollection::HasKey`（方法）

```cpp
bool HasKey(const String& name) const
```

是否存在指定键（即使它的值是空串也算存在）。

- 参数 `name`：键；比较方式由构造参数决定。
- 返回：键存在为 true。
- 说明：判断“有没有值”请用本方法，而不是看 `Get` 是否返回空串。
#### `NameValueCollection::Remove`（方法）

```cpp
void Remove(const String& name)
```

删除整个键及其全部值。

- 参数 `name`：要删除的键；不存在时静默返回，不抛异常。
- 说明：O(n) 查找 + 列表搬移 O(n)；删除后其余键的相对顺序不变。
#### `NameValueCollection::Clear`（方法）

```cpp
void Clear()
```

清空所有键值对，但保留“是否区分大小写”的配置。

#### `NameValueCollection::CopyTo`（方法）

```cpp
void CopyTo(NameValueCollection& destination) const
```

把内容拷到目标集合（覆盖同名键）

- 参数 `destination`：目标集合；它自身的大小写敏感性决定“同名”如何判定，其已有其它键保持不变。
- 说明：对每个源键先 `Remove` 再逐个 `Add`，因此目标中同名键的原有值会被整体替换， 且该键在目标里的位置取决于目标原有顺序（不存在则追加到末尾）。
#### `StringCollection`（类型）

```cpp
class StringCollection {
```

类型 `StringCollection`：职责与用法见下列公开成员。

#### `StringCollection::StringCollection`（方法）

```cpp
StringCollection()
```

构造空集合。

- 说明：这里用真实类型而不是 .NET 里的 `StringCollection` 接口式封装：直接对应 `List<String>` 的语义， 但没有 `IList` 那套按值/按引用的双套 API。
#### `StringCollection::Add`（方法）

```cpp
void Add(const String& value)
```

在末尾追加一个字符串。

- 参数 `value`：要追加的值，可为空串；不做去重，重复值会各占一个位置。
#### `StringCollection::AddRange`（方法）

```cpp
void AddRange(const List<String>& values)
```

批量追加另一组字符串（按给定顺序）。

- 参数 `values`：来源列表，可为本对象自身（此时相当于把当前内容复制一份接到末尾）。
#### `StringCollection::IndexOf`（方法）

```cpp
SizeType IndexOf(const String& value) const
```

查找值的首次出现位置。

- 参数 `value`：要查找的字符串，按逐字比较（区分大小写）。
- 返回：首个匹配元素的下标；不存在时返回 `InvalidIndex`（`SizeType` 最大值，不是 0）。
- 说明：O(n) 线性扫描；不能直接当布尔用，判断存在性请用 `Contains`。
#### `StringCollection::Contains`（方法）

```cpp
bool Contains(const String& value) const
```

判断是否包含指定字符串。

- 参数 `value`：要查找的字符串，逐字比较（区分大小写）。
- 返回：存在为 true；空串同样是合法查询目标。
- 说明：等价于 `IndexOf(value) != InvalidIndex`，O(n)。
#### `StringCollection::Insert`（方法）

```cpp
void Insert(SizeType index, const String& value)
```

在指定位置插入一个字符串，后续元素整体后移。

- 参数 `index`：插入位置，0 到 `Count()`（等于 Count 表示追加到末尾）；越界抛 `ArgumentOutOfRangeException`。
- 参数 `value`：要插入的值，可为空串。
- 说明：中间插入需要搬移 O(n) 个元素；允许重复值。
#### `StringCollection::Remove`（方法）

```cpp
void Remove(const String& value)
```

删除首个与给定字符串相等的元素。

- 参数 `value`：要删除的值；不存在时静默返回，不抛异常。
- 说明：只删第一个匹配项，后续重复值保留；删除后其余元素前移，O(n)。
#### `StringCollection::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

删除指定位置的元素。

- 参数 `index`：元素下标，必须小于 `Count()`，否则抛 `ArgumentOutOfRangeException`。
- 说明：与 `operator[]` 不同，这里会做边界检查；删除后其余元素前移。
#### `StringCollection::operator`（方法）

```cpp
const String& operator[](SizeType index) const
```

按位置读取元素（只读）。

- 参数 `index`：元素下标，从 0 开始；不做边界检查，越界属未定义行为。
- 返回：该位置字符串的常量引用；集合被修改或扩容后引用可能失效。
#### `StringCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数（含重复项）。

- 返回：当前元素数量，空集合为 0。
#### `StringCollection::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

集合是否为空。

- 返回：没有元素为 true，等价于 `Count() == 0`。
#### `StringCollection::Clear`（方法）

```cpp
void Clear()
```

清空全部元素，容量保留（便于复用）。

#### `StringCollection::Items`（方法）

```cpp
const List<String>& Items() const noexcept
```

取得底层列表的只读视图，用于与接收 `List<String>` 的接口对接。

- 返回：内部列表的常量引用，不拷贝；生命周期同本对象。
- 说明：返回的是真实存储，后续 `Add`/`Clear` 会改变它；不要长期缓存该引用。
#### `StringDictionary`（类型）

```cpp
class StringDictionary {
```

类型 `StringDictionary`：职责与用法见下列公开成员。

#### `StringDictionary::StringDictionary`（方法）

```cpp
StringDictionary()
```

构造空字典，键始终按大小写不敏感比较。

- 说明：与 .NET 的 `StringDictionary` 一致：内部把键折叠成小写，键必须唯一。 折叠只处理 ASCII 大写字母，非 ASCII 字符仍按原样区分。
#### `StringDictionary::Add`（方法）

```cpp
void Add(const String& key, const String& value)
```

添加一个键值对，键已存在时报错。

- 参数 `key`：键，大小写不敏感（`"A"` 与 `"a"` 视为同一个）；可为空串。
- 参数 `value`：对应的值，可为空串。
- 说明：重复键抛 `ArgumentException`（参数名为 `"key"`），不会静默覆盖——需要覆盖语义请用 `Set`。
#### `StringDictionary::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

插入或覆盖：键存在时只替换值，不存在时新增。

- 参数 `key`：键，大小写不敏感。
- 参数 `value`：要写入的值，可为空串。
- 说明：覆盖已有键时保留首次插入时的原始拼写（`Keys()` 仍返回最初那个）， 因此后续用不同大小写 `Set` 不会改变键的显示形式。
#### `StringDictionary::Get`（方法）

```cpp
String Get(const String& key) const
```

按键取值。

- 参数 `key`：键，大小写不敏感。
- 返回：对应的值；键不存在时返回空串（与“值本身是空串”无法区分）。
- 说明：先折叠再哈希查找，平均 O(1)；需要区分缺失时先调 `ContainsKey`。
#### `StringDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const String& key) const
```

是否存在指定键。

- 参数 `key`：键，大小写不敏感。
- 返回：存在为 true；本方法能区分“键缺失”和“值为空串”。
#### `StringDictionary::Remove`（方法）

```cpp
void Remove(const String& key)
```

删除键值对。

- 参数 `key`：键，大小写不敏感；不存在时静默返回，不抛异常。
- 说明：同时从哈希表与原始键列表移除，平均 O(1) 加一次 O(n) 的键列表扫描。
#### `StringDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键值对数量。

- 返回：当前键的个数；同一个键反复 `Set` 不会增加计数。
#### `StringDictionary::Keys`（方法）

```cpp
List<String> Keys() const
```

按插入顺序返回原始大小写的键

- 返回：键名列表副本，保留首次插入时的拼写；新增键排在末尾。
- 说明：与 `Values()` 一一对应（同下标即同一键值对），但两者都只是快照。
#### `StringDictionary::Values`（方法）

```cpp
List<String> Values() const
```

按插入顺序返回值。

- 返回：值列表副本，下标与 `Keys()` 一一对应；内部缺失的键会被跳过（正常流程不会发生）。
- 说明：每个键都要做一次折叠 + 哈希查找，O(n)；比 `Keys()` 略贵。
#### `StringDictionary::Clear`（方法）

```cpp
void Clear()
```

清空全部键值对。

#### `ListDictionary`（类型）

```cpp
class ListDictionary {
```

类型 `ListDictionary`：职责与用法见下列公开成员。

#### `ListDictionary::ListDictionary`（方法）

```cpp
ListDictionary()
```

构造空字典（无预分配，首个元素插入时才分配）。

- 说明：适合元素少、访问频繁的场景；元素增长到十几个以上时应换 `Dictionary` 或 `HybridDictionary`。
#### `ListDictionary::Add`（方法）

```cpp
void Add(const String& key, const String& value)
```

添加键值对，键已存在时报错。

- 参数 `key`：键，区分大小写；可为空串。
- 参数 `value`：对应的值，可为空串。
- 说明：重复键抛 `ArgumentException`（参数名 `"key"`）；重复检测本身就是一次 O(n) 扫描。
#### `ListDictionary::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

插入或覆盖：键存在时只改值，不存在时追加到末尾。

- 参数 `key`：键，区分大小写。
- 参数 `value`：要写入的值，可为空串。
- 说明：覆盖不改动键在数组中的位置，因此 `Keys()` 的顺序保持稳定。
#### `ListDictionary::Get`（方法）

```cpp
String Get(const String& key) const
```

按键取值。

- 参数 `key`：键，区分大小写。
- 返回：对应的值；键不存在时返回空串，与“值本身为空串”无法区分。
#### `ListDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const String& key) const
```

是否存在指定键。

- 参数 `key`：键，区分大小写。
- 返回：存在为 true；用于区分“缺失”与“空串值”。
#### `ListDictionary::Remove`（方法）

```cpp
void Remove(const String& key)
```

删除键值对。

- 参数 `key`：键，区分大小写；不存在时静默返回。
- 说明：删除会让后续元素前移，O(n)；键在数组中的相对顺序不变。
#### `ListDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键值对数量。

- 返回：当前元素个数，空字典为 0。
#### `ListDictionary::Clear`（方法）

```cpp
void Clear()
```

清空全部键值对，容量保留。

#### `ListDictionary::Keys`（方法）

```cpp
List<String> Keys() const
```

按键的插入顺序列出键。

- 返回：键名列表副本；覆盖已有键不会改变顺序。
- 说明：本类没有 `Values()`；需要值时用 `Keys()` 逐个 `Get`。
#### `HybridDictionary`（类型）

```cpp
class HybridDictionary {
```

类型 `HybridDictionary`：职责与用法见下列公开成员。

#### `HybridDictionary::HybridDictionary`（方法）

```cpp
explicit HybridDictionary(SizeType switchThreshold = 16) : usingHash(false) , threshold(switchThreshold)
```

构造字典，可指定“何时切换到哈希表”的键数阈值。

- 参数 `switchThreshold`：键数超过该值就整体搬到哈希表，默认 16；传 0 表示第一次插入后立即提升。 阈值只在 `Add` 路径上检查，事后无法调整。
- 说明：典型用法是“条目数不确定但大多数时候很少”的配置表：小于阈值时保留插入顺序与低内存， 超过后自动换取 O(1) 查找。
#### `HybridDictionary::Add`（方法）

```cpp
void Add(const String& key, const String& value)
```

添加键值对，必要时自动从线性表切换到哈希表。

- 参数 `key`：键，区分大小写（沿用 `ListDictionary`/`Dictionary` 的默认比较）。
- 参数 `value`：对应的值，可为空串。
- 说明：重复键抛 `ArgumentException`。插入后若 `small.Count()` 超过阈值，会立刻把全部条目搬进哈希表， 本次调用的代价因此是 O(n)；搬完后不再回退。
#### `HybridDictionary::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

插入或覆盖：键存在时只改值，不存在时新增。

- 参数 `key`：键，区分大小写。
- 参数 `value`：要写入的值，可为空串。
- 说明：与 `Add` 不同，本方法不检查阈值：在线性阶段反复用 `Set` 新增键，键数会超过阈值却不提升， 之后查找仍是 O(n)。需要自动扩容的场景请统一用 `Add`。
#### `HybridDictionary::Get`（方法）

```cpp
String Get(const String& key) const
```

按键取值。

- 参数 `key`：键，区分大小写。
- 返回：对应的值；键不存在时返回空串。当前阶段决定是 O(n) 线性扫描还是 O(1) 哈希查找。
#### `HybridDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const String& key) const
```

是否存在指定键。

- 参数 `key`：键，区分大小写。
- 返回：存在为 true；复杂度随当前阶段为 O(n) 或 O(1)。
#### `HybridDictionary::Remove`（方法）

```cpp
void Remove(const String& key)
```

删除键值对。

- 参数 `key`：键，区分大小写；不存在时静默返回。
- 说明：删除不会触发“降级回线性表”：一旦提升就保持在哈希阶段。
#### `HybridDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键值对数量。

- 返回：当前阶段的元素个数（两个容器不会同时持有数据）。
#### `HybridDictionary::IsUsingHash`（方法）

```cpp
bool IsUsingHash() const noexcept
```

当前是否已经切换到哈希表（便于测试与诊断）

- 返回：已提升为 true；`Clear` 之后回到 false。可在压测里确认扩容是否按预期发生。
#### `HybridDictionary::Clear`（方法）

```cpp
void Clear()
```

清空全部键值对并复位到线性阶段。

- 说明：两个容器都会被清空，`usingHash` 回到 false；阈值配置保留，可继续复用本对象。
#### `OrderedDictionary`（类型）

```cpp
class OrderedDictionary {
```

类型 `OrderedDictionary`：职责与用法见下列公开成员。

#### `OrderedDictionary::OrderedDictionary`（方法）

```cpp
OrderedDictionary()
```

构造空的有序字典。

- 说明：同时支持“按键查找”和“按下标访问”，代价是插入/删除为 O(n) 的数组搬移。
#### `OrderedDictionary::Add`（方法）

```cpp
void Add(const String& key, const String& value)
```

追加键值对到末尾，键已存在时报错。

- 参数 `key`：键，区分大小写；可为空串。
- 参数 `value`：对应的值，可为空串。
- 说明：重复键抛 `ArgumentException`（参数名 `"key"`）；新键一定排在最后。
#### `OrderedDictionary::Insert`（方法）

```cpp
void Insert(SizeType index, const String& key, const String& value)
```

在指定位置插入键值对，后续元素后移。

- 参数 `index`：插入位置，0 到 `Count()`（等于 Count 即追加）；越界抛 `ArgumentOutOfRangeException`。
- 参数 `key`：键，区分大小写；已存在时抛 `ArgumentException`。
- 参数 `value`：对应的值，可为空串。
- 说明：两个检查的顺序是“先下标、后重复键”，因此越界与重复同时出现时报告的是越界。
#### `OrderedDictionary::Get`（方法）

```cpp
String Get(const String& key) const
```

按键取值。

- 参数 `key`：键，区分大小写。
- 返回：对应的值；键不存在时返回空串（不抛异常），因此无法与“值本身为空串”区分。
- 说明：O(n) 线性查找；按下标访问请用 `Get(SizeType)`，那是 O(1)。
#### `OrderedDictionary::Get`（方法）

```cpp
String Get(SizeType index) const
```

按位置访问（插入顺序）

- 参数 `index`：条目下标，从 0 开始；必须小于 `Count()`，否则抛 `ArgumentOutOfRangeException`。
- 返回：该位置的键所对应的值。
- 说明：与 `NameValueCollection` 不同，这里越界会抛异常而不是返回空串；O(1) 直接下标访问。
#### `OrderedDictionary::GetKey`（方法）

```cpp
String GetKey(SizeType index) const
```

按位置取键名。

- 参数 `index`：条目下标，从 0 开始；必须小于 `Count()`，否则抛 `ArgumentOutOfRangeException`。
- 返回：该位置保存的键（保持插入时的原始大小写）。
#### `OrderedDictionary::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

按键插入或覆盖：键存在时只改值，不存在时追加到末尾。

- 参数 `key`：键，区分大小写。
- 参数 `value`：要写入的值，可为空串。
- 说明：与 `Add` 的区别是容错：不抛重复键异常。覆盖不改动该键的位置。
#### `OrderedDictionary::SetAt`（方法）

```cpp
void SetAt(SizeType index, const String& value)
```

按位置替换值，键保持不变。

- 参数 `index`：条目下标，从 0 开始；必须小于 `Count()`，否则抛 `ArgumentOutOfRangeException`。
- 参数 `value`：新的值，可为空串。
- 说明：与 `Set(key, value)` 互补：这里不查键、不改顺序，只改一个槽位的值。
#### `OrderedDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const String& key) const
```

是否存在指定键。

- 参数 `key`：键，区分大小写。
- 返回：存在为 true；O(n) 线性扫描。
#### `OrderedDictionary::Remove`（方法）

```cpp
void Remove(const String& key)
```

按键删除键值对。

- 参数 `key`：键，区分大小写；不存在时静默返回。
- 说明：删除后其余条目前移，后续条目的下标都会减一；O(n) 查找加 O(n) 搬移。
#### `OrderedDictionary::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

按位置删除键值对。

- 参数 `index`：条目下标，从 0 开始；必须小于 `Count()`，否则抛 `ArgumentOutOfRangeException`。
- 说明：越界会抛异常而不是静默忽略；删除后其余条目前移。
#### `OrderedDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键值对数量。

- 返回：条目个数，空字典为 0。
#### `OrderedDictionary::Keys`（方法）

```cpp
List<String> Keys() const
```

按插入顺序列出键。

- 返回：键名列表副本，与 `Values()` 同下标一一对应。
#### `OrderedDictionary::Values`（方法）

```cpp
List<String> Values() const
```

按插入顺序列出值。

- 返回：值列表副本，与 `Keys()` 同下标一一对应；覆盖操作不会改变顺序。
#### `OrderedDictionary::Clear`（方法）

```cpp
void Clear()
```

清空全部键值对，容量保留。

## ASL/Collections/SpecializedContainers.h

#### `LsmMemTable`（类型）

```cpp
class LsmMemTable final {
```

LSM 内存表。

#### `LsmMemTable::LsmMemTable`（方法）

```cpp
LsmMemTable()
```

构造空表。

#### `LsmMemTable::Put`（方法）

```cpp
void Put(Int64 key)
```

写入键。

- 参数 `key`：键。
#### `LsmMemTable::Contains`（方法）

```cpp
bool Contains(Int64 key) const noexcept
```

查询键。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `LsmMemTable::RangeCount`（方法）

```cpp
SizeType RangeCount(Int64 key) const noexcept
```

统计 <= key 的键数。

- 参数 `key`：上界（含）。
- 返回：数量。
#### `LsmMemTable::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键数量。

#### `CuckooFilterLite`（类型）

```cpp
class CuckooFilterLite final {
```

布谷鸟过滤器（简化版）。

#### `CuckooFilterLite::CuckooFilterLite`（方法）

```cpp
explicit CuckooFilterLite(SizeType bucketCount) : slots_((bucketCount < 1 ? 1 : bucketCount) * Slots, 0) , bucketCount_(bucketCount < 1 ? 1 : bucketCount)
```

构造过滤器。

- 参数 `bucketCount`：桶数量。
#### `CuckooFilterLite::Insert`（方法）

```cpp
bool Insert(Int64 value)
```

插入。

- 参数 `value`：非零值。
- 返回：成功返回 true；两桶皆满返回 false。
#### `CuckooFilterLite::Contains`（方法）

```cpp
bool Contains(Int64 value) const noexcept
```

查询（可能假阳性）。

- 参数 `value`：值。
- 返回：可能存在返回 true。
#### `CuckooFilterLite::BucketCount`（方法）

```cpp
SizeType BucketCount() const noexcept
```

桶数量。

#### `begin`（方法）

```cpp
auto begin(Container& container) -> decltype(container.Begin())
```

执行 `begin` 定义的操作；具体语义见实现。

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `begin`（方法）

```cpp
auto begin(const Container& container) -> decltype(container.Begin())
```

执行 `begin` 定义的操作；具体语义见实现。

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `end`（方法）

```cpp
auto end(Container& container) -> decltype(container.End())
```

执行 `end` 定义的操作；具体语义见实现。

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `end`（方法）

```cpp
auto end(const Container& container) -> decltype(container.End())
```

执行 `end` 定义的操作；具体语义见实现。

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `cbegin`（方法）

```cpp
auto cbegin(const Container& container) -> decltype(container.CBegin())
```

执行 `cbegin` 定义的操作；具体语义见实现。

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `cend`（方法）

```cpp
auto cend(const Container& container) -> decltype(container.CEnd())
```

执行 `cend` 定义的操作；具体语义见实现。

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `rbegin`（方法）

```cpp
auto rbegin(Container& container) -> decltype(container.RBegin())
```

执行 `rbegin` 定义的操作；具体语义见实现。

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `rend`（方法）

```cpp
auto rend(Container& container) -> decltype(container.REnd())
```

执行 `rend` 定义的操作；具体语义见实现。

- 参数 `container`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/SplayTree.h

#### `SplayTreeNode`（类型）

```cpp
struct SplayTreeNode final {
```

伸展树的物理节点。

- 类型参数 `Key`：键类型。
- 类型参数 `Value`：关联值类型。
- 说明：left/right 为拥有型 unique_ptr；parent 为非拥有的观察者指针。为什么不 只用 unique_ptr 而额外存 parent：自底向上 splay 需要从目标节点回溯到 父亲与祖父以判定 zig / zig-zig / zig-zag，若只有向下指针就必须在每次 查找时另建一条路径栈；存一个 parent 裸指针使回溯 O(1)，且旋转时同步 维护即可保证其始终有效。Value 按值存储，每个节点都是真实数据节点。
#### `SplayTreeNode::key`（字段）

```cpp
Key key
```

键。

#### `SplayTreeNode::value`（字段）

```cpp
Value value
```

关联值。

#### `SplayTreeNode::left`（字段）

```cpp
std::unique_ptr<SplayTreeNode> left
```

左子女。

#### `SplayTreeNode::right`（字段）

```cpp
std::unique_ptr<SplayTreeNode> right
```

右子女。

#### `SplayTreeNode::parent`（字段）

```cpp
SplayTreeNode* parent = nullptr
```

父节点（非拥有，仅用于 splay 回溯）。

#### `SplayTreeNode::SplayTreeNode`（方法）

```cpp
SplayTreeNode(const Key& k, const Value& v) : key(k) , value(v)
```

以给定键与值构造叶节点。

#### `SplayTree`（类型）

```cpp
class SplayTree final {
```

伸展树：摊还 O(log n) 的查找 / 插入 / 删除，中序遍历按 Compare 升序。 单次操作最坏 O(n)，详见文件头的摊还复杂度说明。

- 类型参数 `Key`：键类型，需可由 Compare 比较。
- 类型参数 `Value`：关联值类型，需可拷贝构造与赋值。
- 类型参数 `Compare`：严格弱序比较器，默认 std::less<Key>。
#### `SplayTree::SplayTree`（方法）

```cpp
SplayTree()
```

构造空树。

#### `SplayTree::~SplayTree`（方法）

```cpp
~SplayTree()
```

析构：显式栈释放全部节点，避免深树递归爆栈。

#### `SplayTree::SplayTree`（方法）

```cpp
SplayTree(const SplayTree&)
```

构造 `SplayTree`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SplayTree&`。
#### `SplayTree::operator`（方法）

```cpp
SplayTree& operator=(const SplayTree&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const SplayTree&`。
- 返回：操作结果。
#### `SplayTree::SplayTree`（方法）

```cpp
SplayTree(SplayTree&& other) noexcept : root_(std::move(other.root_)) , elementCount(other.elementCount) , compare(std::move(other.compare))
```

移动构造：接管另一棵树的根与计数。

- 参数 `other`：源树。
#### `SplayTree::operator`（方法）

```cpp
SplayTree& operator=(SplayTree&& other) noexcept
```

移动赋值：先释放自身，再接管另一棵树。

- 参数 `other`：源树。
- 返回：自身引用。
#### `SplayTree::Insert`（方法）

```cpp
bool Insert(const Key& key, const Value& value)
```

插入键值对。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新建节点返回 true；键已存在返回 false 且不覆盖原值。
- 说明：按 BST 规则下行，命中既有键则 splay 该键并直接返回 false；落到空位则 新建节点、挂到父节点并 splay 到根。无论命中与否都把访问节点送到根， 这正是伸展树"每次访问后调整"的核心规则。
#### `SplayTree::InsertOrAssign`（方法）

```cpp
bool InsertOrAssign(const Key& key, const Value& value)
```

插入键值对；键已存在则覆盖其值。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新建节点返回 true；覆盖既有值返回 false（沿用 Treap 语义）。
- 说明：与 Insert 共用下行路径，仅在命中既有键时改写 value 再 splay。覆盖不改 变键，故不影响 BST 不变量；splay 只是把该节点提到根，属正常访问调整。
#### `SplayTree::Remove`（方法）

```cpp
bool Remove(const Key& key)
```

删除指定键。

- 参数 `key`：键。
- 返回：删除成功返回 true；键不存在返回 false。
- 说明：先 FindNode 把目标 splay 到根（未命中则 splay 最后访问的节点并返回 false）。命中后目标已成为根：摘下其左右子树，删除根节点，再把左子树 splay 到其最大节点（此时最大节点的右子女必为空），最后把原右子树接为 该最大节点的右子女——三步 Join 保持 BST 不变量，且摊还代价由两次 splay 的 Access Lemma 共同保证为 O(log n)。
#### `SplayTree::TryGet`（方法）

```cpp
bool TryGet(const Key& key, Value& value) const
```

查找键对应的值。

- 参数 `key`：键。
- 参数 `value`：命中时写入其值。
- 返回：命中返回 true，否则 false（且不修改 value）。
- 说明：内部经 FindNode 完成 BST 下行与 splay。即使未命中，也会把最后访问的 节点 splay 到根——Sleator-Tarjan 的标准做法，有利于后续局部性访问。
#### `SplayTree::Contains`（方法）

```cpp
bool Contains(const Key& key) const
```

判断键是否存在。

- 参数 `key`：键。
- 返回：存在返回 true。
- 说明：走 FindNode，因此与 TryGet 一样会 splay，摊还 O(log n)。
#### `SplayTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：当前节点数。
#### `SplayTree::Clear`（方法）

```cpp
void Clear() noexcept
```

清空容器。

- 说明：为什么不递归删除：伸展树不保证树高，最坏形态可以是链；对数十万节点 的链做递归后序析构会耗尽调用栈。这里用"值栈 + 摘走子女"实现显式后序： 每个节点入栈后先把它的子女 unique_ptr 移入栈，再让自身析构，故析构 始终是 O(1) 层，不会递归。
#### `SplayTree::ForEach`（方法）

```cpp
void ForEach(Visitor&& visitor) const
```

中序升序遍历所有键值对。

- 参数 `visitor`：可接收 (const Key&, const Value&) 或 (const Key&)；返回 bool 时 false 表示停止遍历，其余返回类型表示始终继续。
- 类型参数 `Visitor`：访问器类型。
- 说明：BST 不变量保证"左 → 本 → 右"的中序序列按 Compare 升序。用显式栈模拟 递归，避免树高过大时爆栈。ForEach 期间不得修改容器。
#### `SplayTree::Height`（方法）

```cpp
SizeType Height() const noexcept
```

树高（根节点记为 1，空树为 0），诊断用。

- 返回：根到叶的最大节点层数。
- 说明：同样用显式栈遍历而非递归：伸展树的瞬时形态可能很深，Height() 作为诊断 工具本身不应成为爆栈源。返回值用于观察"顺序插入后树高远小于 n"等性质。
## ASL/Collections/SqrtDecomposition.h

#### `SqrtDecomposition`（类型）

```cpp
class SqrtDecomposition final {
```

平方根分解容器，支持区间加与区间和查询。

- 类型参数 `T`：元素与求和类型，需可加、可乘整数。
#### `SqrtDecomposition::Build`（方法）

```cpp
void Build(Iterator first, Iterator last)
```

从一段元素建块。

- 参数 `first`：首元素。
- 参数 `last`：尾后元素。
- 类型参数 `Iterator`：随机访问迭代器类型。
#### `SqrtDecomposition::RangeAdd`（方法）

```cpp
void RangeAdd(SizeType left, SizeType right, const T& delta)
```

对闭区间 [left,right] 整体加一个值。

- 参数 `left`：左端（含）。
- 参数 `right`：右端（含）。
- 参数 `delta`：增量。
#### `SqrtDecomposition::RangeSum`（方法）

```cpp
T RangeSum(SizeType left, SizeType right) const
```

查询闭区间 [left,right] 的元素和。

- 参数 `left`：左端（含）。
- 参数 `right`：右端（含）。
- 返回：区间和；区间空或越界时按有效部分计算。
#### `SqrtDecomposition::Get`（方法）

```cpp
T Get(SizeType index) const
```

读取单个元素值。

- 参数 `index`：元素下标。
- 返回：元素值；越界返回零值。
#### `SqrtDecomposition::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：当前元素数量。
## ASL/Collections/Stack.h

#### `Stack`（类型）

```cpp
class Stack {
```

类型 `Stack`：职责与用法见下列公开成员。

#### `Stack::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `Stack::Iterator`（别名）

```cpp
using Iterator = T*
```

别名 `Iterator`：等价于声明中的目标类型。

#### `Stack::ConstIterator`（别名）

```cpp
using ConstIterator = const T*
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `Stack::Stack`（方法）

```cpp
Stack() noexcept : dataPointer(nullptr) , elementCount(0) , capacityValue(0)
```

提供 `Stack` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Stack`（方法）

```cpp
explicit Stack(SizeType initialCapacity) : Stack()
```

提供 `Stack` 相关的功能；具体语义见实现。

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Stack`（方法）

```cpp
Stack(std::initializer_list<T> init) : Stack(init.size())
```

提供 `Stack` 相关的功能；具体语义见实现。

- 参数 `init`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Stack`（方法）

```cpp
Stack(const Stack& other) : Stack(other.elementCount)
```

提供 `Stack` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Stack`（方法）

```cpp
Stack(Stack&& other) noexcept : dataPointer(other.dataPointer) , elementCount(other.elementCount) , capacityValue(other.capacityValue)
```

提供 `Stack` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::operator`（方法）

```cpp
Stack& operator=(const Stack& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Stack::operator`（方法）

```cpp
Stack& operator=(Stack&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Stack::~Stack`（方法）

```cpp
~Stack()
```

提供 `~Stack` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Stack::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Stack::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Stack::Push`（方法）

```cpp
void Push(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Push`（方法）

```cpp
void Push(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Emplace`（方法）

```cpp
T& Emplace(Args&&... args)
```

提供 `Emplace` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Pop`（方法）

```cpp
T Pop()
```

弹出栈顶（调用方应保证非空）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::TryPop`（方法）

```cpp
bool TryPop(T& value)
```

尝试完成 `TryPop` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Stack::Peek`（方法）

```cpp
T& Peek() noexcept
```

提供 `Peek` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Stack::Peek`（方法）

```cpp
const T& Peek() const noexcept
```

提供 `Peek` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Stack::TryPeek`（方法）

```cpp
bool TryPeek(T& value) const
```

尝试完成 `TryPeek` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Stack::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Reserve`（方法）

```cpp
void Reserve(SizeType capacity)
```

提供 `Reserve` 相关的功能；具体语义见实现。

- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::ShrinkToFit`（方法）

```cpp
void ShrinkToFit()
```

提供 `ShrinkToFit` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Stack::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Stack::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Stack::Swap`（方法）

```cpp
void Swap(Stack& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Swap`（方法）

```cpp
inline void Swap(Stack<T, Allocator>& lhs, Stack<T, Allocator>& rhs) noexcept
```

执行 `Swap` 定义的操作；具体语义见实现。

- 参数 `lhs`：其类型与用途由方法签名决定。
- 参数 `rhs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/StaticVector.h

#### `StaticVector`（类型）

```cpp
class StaticVector {
```

类型 `StaticVector`：职责与用法见下列公开成员。

#### `StaticVector::StaticVector`（方法）

```cpp
StaticVector() noexcept
```

提供 `StaticVector` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StaticVector::StaticVector`（方法）

```cpp
StaticVector(std::initializer_list<T> values)
```

从初始化列表构造。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StaticVector::StaticVector`（方法）

```cpp
StaticVector(const StaticVector& other)
```

深拷贝构造。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StaticVector::StaticVector`（方法）

```cpp
StaticVector(StaticVector&& other)
```

移动构造（源容器被清空）。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StaticVector::~StaticVector`（方法）

```cpp
~StaticVector() noexcept
```

提供 `~StaticVector` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StaticVector::operator`（方法）

```cpp
StaticVector& operator=(const StaticVector& other)
```

拷贝赋值。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StaticVector::operator`（方法）

```cpp
StaticVector& operator=(StaticVector&& other)
```

移动赋值。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StaticVector::CapacityValue`（字段）

```cpp
static constexpr SizeType CapacityValue = Capacity
```

编译期容量。

#### `StaticVector::MaxCapacity`（方法）

```cpp
static constexpr SizeType MaxCapacity() noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前元素个数。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::CapacityCount`（方法）

```cpp
SizeType CapacityCount() const noexcept
```

固定容量。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

是否已满。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Data`（方法）

```cpp
T* Data() noexcept
```

首元素地址。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Data`（方法）

```cpp
const T* Data() const noexcept
```

首元素地址（只读）。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Begin`（方法）

```cpp
T* Begin() noexcept
```

迭代器起点。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::End`（方法）

```cpp
T* End() noexcept
```

迭代器终点。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Begin`（方法）

```cpp
const T* Begin() const noexcept
```

只读迭代器起点。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::End`（方法）

```cpp
const T* End() const noexcept
```

只读迭代器终点。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

按索引取元素（无边界检查）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

按索引取元素（只读，无边界检查）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::At`（方法）

```cpp
T& At(SizeType index)
```

按索引取元素（越界抛 std::out_of_range）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Front`（方法）

```cpp
T& Front() noexcept
```

首元素。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Back`（方法）

```cpp
T& Back() noexcept
```

末元素。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::EmplaceBack`（方法）

```cpp
T& EmplaceBack(Args&&... args)
```

原地构造并追加；容量已满时抛 std::out_of_range。

- 参数 `args`：构造参数。
- 返回：新元素的引用。
#### `StaticVector::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

追加一个元素。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

追加一个元素（移动语义）。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::push_back`（方法）

```cpp
void push_back(const T& value)
```

追加元素（STL 风格别名，等价 `PushBack`）。

- 参数 `value`：值。
#### `StaticVector::push_back`（方法）

```cpp
void push_back(T&& value)
```

追加元素（移动，STL 风格别名）。

- 参数 `value`：值。
#### `StaticVector::emplace_back`（方法）

```cpp
T& emplace_back(Args&&... args)
```

原地构造尾元素（STL 风格别名）。

- 参数 `args`：构造参数。
- 返回：新元素引用。
#### `StaticVector::size`（方法）

```cpp
SizeType size() const noexcept
```

元素个数（STL 风格别名，等价 `Count()`）。

- 返回：元素个数。
#### `StaticVector::empty`（方法）

```cpp
bool empty() const noexcept
```

是否为空（STL 风格别名，等价 `IsEmpty()`）。

- 返回：为空时 true。
#### `StaticVector::PopBack`（方法）

```cpp
void PopBack() noexcept
```

移除末元素。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Clear`（方法）

```cpp
void Clear() noexcept
```

清空。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::Resize`（方法）

```cpp
void Resize(SizeType newCount)
```

调整元素个数（新增元素要求 T 可默认构造）。

- 参数 `newCount`：新的元素个数。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::AsSpan`（方法）

```cpp
Span<T> AsSpan() noexcept
```

转成 Span 视图（不拷贝）。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StaticVector::AsSpan`（方法）

```cpp
Span<const T> AsSpan() const noexcept
```

转成只读 Span 视图（不拷贝）。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SmallVector`（类型）

```cpp
class SmallVector {
```

类型 `SmallVector`：职责与用法见下列公开成员。

#### `SmallVector::SmallVector`（方法）

```cpp
SmallVector() noexcept
```

提供 `SmallVector` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::SmallVector`（方法）

```cpp
SmallVector(std::initializer_list<T> values)
```

从初始化列表构造。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::SmallVector`（方法）

```cpp
SmallVector(const SmallVector& other)
```

深拷贝构造。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::SmallVector`（方法）

```cpp
SmallVector(SmallVector&& other)
```

移动构造：堆缓冲直接窃取，内联元素逐个移动。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::~SmallVector`（方法）

```cpp
~SmallVector() noexcept
```

提供 `~SmallVector` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::operator`（方法）

```cpp
SmallVector& operator=(const SmallVector& other)
```

拷贝赋值。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::operator`（方法）

```cpp
SmallVector& operator=(SmallVector&& other)
```

移动赋值。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前元素个数。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前容量。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::InlineCapacityValue`（方法）

```cpp
static constexpr SizeType InlineCapacityValue() noexcept
```

编译期内联容量。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::IsInline`（方法）

```cpp
bool IsInline() const noexcept
```

是否仍在使用内联缓冲（未发生堆分配）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Data`（方法）

```cpp
T* Data() noexcept
```

首元素地址。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Data`（方法）

```cpp
const T* Data() const noexcept
```

首元素地址（只读）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Begin`（方法）

```cpp
T* Begin() noexcept
```

迭代器起点。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::End`（方法）

```cpp
T* End() noexcept
```

迭代器终点。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Begin`（方法）

```cpp
const T* Begin() const noexcept
```

只读迭代器起点。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::End`（方法）

```cpp
const T* End() const noexcept
```

只读迭代器终点。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

按索引取元素（无边界检查）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

按索引取元素（只读，无边界检查）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::At`（方法）

```cpp
T& At(SizeType index)
```

按索引取元素（越界抛 std::out_of_range）。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Front`（方法）

```cpp
T& Front() noexcept
```

首元素。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Back`（方法）

```cpp
T& Back() noexcept
```

末元素。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Reserve`（方法）

```cpp
void Reserve(SizeType required)
```

保证至少能容纳 required 个元素。

- 参数 `required`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Resize`（方法）

```cpp
void Resize(SizeType newCount)
```

调整元素个数（新增元素默认构造）。

- 参数 `newCount`：新的元素个数。
- 说明：缩小时逐个析构，扩大时原地默认构造；超出内联容量会自动向堆扩容。 扩容时会一次性预留到目标容量，避免逐个 `EmplaceBack` 触发多次分配与搬移。
#### `SmallVector::Resize`（方法）

```cpp
void Resize(SizeType newCount, const T& value)
```

调整元素个数并用指定值填充新增部分。

- 参数 `newCount`：新的元素个数。
- 参数 `value`：填充值。
- 说明：扩容时会一次性预留到目标容量，避免逐个追加触发多次分配与搬移。
#### `SmallVector::reserve`（方法）

```cpp
void reserve(SizeType required)
```

预留容量（STL 风格别名，等价 `Reserve`）。

- 参数 `required`：需要的容量。
#### `SmallVector::capacity`（方法）

```cpp
SizeType capacity() const noexcept
```

容量（STL 风格别名）。

- 返回：容量。
#### `SmallVector::EmplaceBack`（方法）

```cpp
T& EmplaceBack(Args&&... args)
```

原地构造并追加。

- 参数 `args`：构造参数。
- 返回：新元素的引用。
#### `SmallVector::PushBack`（方法）

```cpp
void PushBack(const T& value)
```

追加一个元素。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::PushBack`（方法）

```cpp
void PushBack(T&& value)
```

追加一个元素（移动语义）。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::PopBack`（方法）

```cpp
void PopBack() noexcept
```

移除末元素。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::Clear`（方法）

```cpp
void Clear() noexcept
```

清空元素（保留当前容量）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::AsSpan`（方法）

```cpp
Span<T> AsSpan() noexcept
```

转成 Span 视图（不拷贝）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SmallVector::AsSpan`（方法）

```cpp
Span<const T> AsSpan() const noexcept
```

转成只读 Span 视图（不拷贝）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/Succinct.h

#### `BitVector`（类型）

```cpp
class BitVector final {
```

带 rank / select 索引的位向量：追加写入，建索引后 rank 为 O(1)、select 为 O(log n)。

- 说明：索引在 PushBack 时增量维护，因此任意时刻查询都正确；Build() 幂等，只做重算。 空间：1 bit/bit 位数据 + 约 4.7% 索引（512 位超块累计 + 每字块内前缀）。
#### `BitVector::BitVector`（方法）

```cpp
BitVector()
```

构造空位向量（0 位、0 个 1）。

#### `BitVector::PushBack`（方法）

```cpp
void PushBack(bool bit)
```

追加一位；索引同步增量更新，追加后 Rank / Select 立即可用。

- 参数 `bit`：新末位的取值。
#### `BitVector::Reserve`（方法）

```cpp
void Reserve(SizeType bitCapacity)
```

预先分配位容量，避免逐位追加时的多次扩容。

- 参数 `bitCapacity`：期望容纳的位长；只影响容量，不改变位长与位值。
#### `BitVector::Clear`（方法）

```cpp
void Clear() noexcept
```

清空为 0 位（保留已分配的容量）。

#### `BitVector::Get`（方法）

```cpp
bool Get(SizeType index) const noexcept
```

读取指定位。

- 参数 `index`：位下标。
- 返回：位值；下标越界返回 false。
#### `BitVector::Count`（方法）

```cpp
SizeType Count() const noexcept
```

逻辑位长。

- 返回：已追加的位数。
#### `BitVector::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

置位位数（1 的个数）。

- 返回：整个向量里 1 的个数，O(1)。
#### `BitVector::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有任何位。

- 返回：位长为 0 时为 true。
#### `BitVector::RankBlockSize`（方法）

```cpp
SizeType RankBlockSize() const noexcept
```

rank 超块的位宽（512 位），用于向调用方说明索引的空间 / 时间粒度。

- 返回：每个 rank 超块覆盖的位数。
#### `BitVector::Build`（方法）

```cpp
void Build()
```

从头重算 rank 索引与置位位数（幂等，O(n / 64)）。

- 说明：PushBack 已增量维护索引，因此本函数不是查询的前置条件； 它用于两种场景：自检（重算后覆盖增量结果），以及用外部手段改过位数据 之后强制重建。重复调用结果完全相同。
#### `BitVector::Rank`（方法）

```cpp
SizeType Rank(SizeType position) const noexcept
```

前缀 1 计数：区间 [0, position) 里 1 的个数，O(1)。

- 参数 `position`：右开端点；超过位长时按位长处理。
- 返回：前缀中 1 的个数。
#### `BitVector::Select`（方法）

```cpp
SizeType Select(SizeType rank) const noexcept
```

选择：第 rank 个 1 的下标（0 基），O(log n)。

- 参数 `rank`：目标 1 的 0 基序号。
- 返回：目标 1 的位下标；rank 不小于 BitCount() 时返回 NPos。
- 说明：先在超块累计表上二分（O(log(n / 512))），再在超块内至多 8 个 popcount， 最后在命中字内折半 6 次定位。没有线性扫描。
#### `BitVector::SelectZero`（方法）

```cpp
SizeType SelectZero(SizeType rank) const noexcept
```

反向选择：第 rank 个 0 的下标（0 基），O(log n)。

- 参数 `rank`：目标 0 的 0 基序号。
- 返回：目标 0 的位下标；rank 不小于 0 的个数时返回 NPos。
- 说明：0 的位置没有单独索引，用「0 的前缀计数 = position - Rank(position)」做一次 折半查找（O(log n) 次 O(1) 的 Rank），不扫描位数据。小波树向上还原 原始下标时依赖本函数。
#### `BitVector::SpaceBytes`（方法）

```cpp
SizeType SpaceBytes() const noexcept
```

本对象占用的字节数（位数据 + rank 索引），用于核算空间开销。

- 返回：words 与两个索引数组的容量折算字节数之和。
#### `WaveletTree`（类型）

```cpp
class WaveletTree final {
```

小波树：在符号序列上支持 O(log σ) 层的区间第 k 小、区间计数与区间定位。

- 说明：每个内部节点持有一条 `BitVector`，记录「该节点的符号是否落在右半值域」， 并在构造时对序列做稳定划分，因此子节点序列是父节点序列的子序列（顺序保持）。 只对非空子值域创建节点，所以节点数是 O(不同符号数) 而不是 O(maxSymbol)， 树高等于值域的二进制位宽（UInt32 最多 32 层）。空间为 O(n log σ) 位， 因为下层位向量总长逐层减半。
#### `WaveletTree::ByteAlphabet`（字段）

```cpp
static constexpr UInt32 ByteAlphabet = 255
```

字节字母表的默认值域上界（256 个符号，值域 [0, 255]）。

#### `WaveletTree::WaveletTree`（方法）

```cpp
WaveletTree()
```

构造空树（0 个符号）。

#### `WaveletTree::WaveletTree`（方法）

```cpp
explicit WaveletTree(const Collections::List<UInt32>& symbols, UInt32 maxSymbol = ByteAlphabet)
```

用符号序列构造小波树。

- 参数 `symbols`：符号序列，按原顺序保存；可含重复，可为空。
- 参数 `maxSymbol`：声明的值域上界；数据里出现更大符号时值域自动扩展到该符号。
#### `WaveletTree::Build`（方法）

```cpp
void Build(const Collections::List<UInt32>& symbols, UInt32 maxSymbol = ByteAlphabet)
```

重建为给定符号序列（覆盖原有内容）。

- 参数 `symbols`：新的符号序列。
- 参数 `maxSymbol`：声明的值域上界，实际值域取它与真实最大符号的较大者。
#### `WaveletTree::Clear`（方法）

```cpp
void Clear() noexcept
```

清空为 0 个符号的空树。

#### `WaveletTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

符号个数（序列长度）。

- 返回：构造时传入的符号个数。
#### `WaveletTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空树。

- 返回：符号个数为 0 时为 true。
#### `WaveletTree::MaxSymbol`（方法）

```cpp
UInt32 MaxSymbol() const noexcept
```

实际值域上界（含）。

- 返回：声明值与真实最大符号中的较大者；空树返回 0。
#### `WaveletTree::NodeCount`（方法）

```cpp
SizeType NodeCount() const noexcept
```

树节点个数，用于核算空间。

- 返回：已创建的节点数（根节点 + 所有非空子节点）。
#### `WaveletTree::SpaceBytes`（方法）

```cpp
SizeType SpaceBytes() const noexcept
```

小波树占用的字节数（所有节点位向量之和）。

- 返回：位数据与 rank 索引的字节数合计。
#### `WaveletTree::RangeQuantile`（方法）

```cpp
UInt32 RangeQuantile(SizeType left, SizeType right, SizeType k) const
```

区间第 k 小：返回 [left, right) 里第 k 小的符号，**k 为 0 基**。

- 参数 `left`：区间左端（含），越界自动夹取。
- 参数 `right`：区间右端（不含），越界自动夹取。
- 参数 `k`：0 基名次：k = 0 取最小值，k = right - left - 1 取最大值。
- 返回：第 k 小的符号；区间为空或 k 越界时返回 `InvalidSymbol`。
- 说明：自根向下，每层用两次 rank 把区间映射到选中子节点，直到叶节点即答案。 代价 O(值域位宽 × log n) = O(log σ × log n)，不扫描区间元素。
#### `WaveletTree::RangeCount`（方法）

```cpp
SizeType RangeCount(SizeType left, SizeType right, UInt32 symbol) const
```

区间计数：符号 symbol 在 [left, right) 里出现的次数。

- 参数 `left`：区间左端（含）。
- 参数 `right`：区间右端（不含）。
- 参数 `symbol`：待统计的符号，可超出实际值域（返回 0）。
- 返回：出现次数；区间为空或符号不在值域内时为 0。
- 说明：自根向下按值域二分下降，每层两次 rank，代价 O(log σ × log n)。
#### `WaveletTree::RangePositions`（方法）

```cpp
Collections::List<SizeType> RangePositions(SizeType left, SizeType right, UInt32 symbol) const
```

区间定位：返回符号 symbol 在 [left, right) 里出现的全部原始下标（升序）。

- 参数 `left`：区间左端（含）。
- 参数 `right`：区间右端（不含）。
- 参数 `symbol`：待定位的符号。
- 返回：下标列表；没有出现（或符号不在值域内、区间为空）时为空列表。
- 说明：先自根降到底层得到该符号在叶序列里的连续区间，再沿路径用父节点位向量的 select（1 走 `BitVector::Select`、0 走 `BitVector::SelectZero`） 把叶内序号逐层还原为原始下标。每个命中位置 O(log σ × log n)，不扫描整个区间。
#### `WaveletTree::Access`（方法）

```cpp
Collections::List<UInt32> Access(SizeType index) const
```

单点访问（列表形态）：第 index 个符号以单元素列表返回，越界返回空列表。

- 参数 `index`：符号下标。
- 返回：只含一个符号的列表；下标越界时为空列表。
- 说明：需要标量请用 `SymbolAt`；本形态用于与区间类 API 对称。
#### `WaveletTree::SymbolAt`（方法）

```cpp
UInt32 SymbolAt(SizeType index) const
```

单点符号查询（标量版本）。

- 参数 `index`：符号下标。
- 返回：该位置的符号；下标越界时返回 `InvalidSymbol`。
- 说明：自根向下逐层取位并用 rank 换算子节点内下标，代价 O(log σ × log n)。
#### `SuccinctSet`（类型）

```cpp
class SuccinctSet final {
```

单调整数集：用 Elias–Fano 编码压缩存储，提供 O(log n) 级的成员判定 / rank 与 select。

- 说明：不保存原始值：元素按 maximumValue 归一化后拆成「低 L 位紧致打包」+「高位一元码位向量」， 空间约 n · (log2(U / n) + 2) 位（U = 最大值 + 1），接近信息论下界。 成员判定与 rank 在位向量的 select 上二分，不扫描元素；select 一次 select 加解包。
#### `SuccinctSet::SuccinctSet`（方法）

```cpp
SuccinctSet()
```

构造空集（0 个元素）。

#### `SuccinctSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空为 0 个元素。

#### `SuccinctSet::Build`（方法）

```cpp
bool Build(const Collections::List<UInt64>& sortedValues)
```

用严格升序且互不相同的整数构建集合。

- 参数 `sortedValues`：输入值序列，必须严格升序（升序且无重复）。
- 返回：构建成功为 true；输入含重复或降序时返回 false 且不修改原有状态。
- 说明：校验是一次前向相邻比较：任一相邻对不满足「前一个严格小于后一个」即整批拒绝， 因此对象不会停留在半构造状态。空输入合法，得到空集并返回 true。
#### `SuccinctSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：集合基数。
#### `SuccinctSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空集。

- 返回：元素个数为 0 时为 true。
#### `SuccinctSet::Maximum`（方法）

```cpp
UInt64 Maximum() const noexcept
```

集合最大值（即最后一个元素）。

- 返回：最大值；空集返回 0。
#### `SuccinctSet::LowBitWidth`（方法）

```cpp
SizeType LowBitWidth() const noexcept
```

低位打包位宽 L，用于核算空间。

- 返回：每个元素占用的低位位数。
#### `SuccinctSet::SpaceBytes`（方法）

```cpp
SizeType SpaceBytes() const noexcept
```

编码占用的字节数（低位数组 + 高位位向量及其索引）。

- 返回：字节数合计。
#### `SuccinctSet::LowerBoundHigh`（方法）

```cpp
SizeType LowerBoundHigh(SizeType high) const noexcept
```

定位第一个「高位不小于 high」的元素下标。

- 参数 `high`：目标高位（即 value 右移 L 位）。
- 返回：第一个高位不小于 high 的元素下标；不存在时返回 elementCount。
- 说明：位向量里第 i 个 1 的位置是 h_i + i，于是 h_i = Select(i) - i 随 i 单调非降， 可以直接对下标 i 二分；每次判定是一次 O(log n) 的 select，整体 O(log² n)。
#### `SuccinctSet::Contains`（方法）

```cpp
bool Contains(UInt64 value) const noexcept
```

成员判定。

- 参数 `value`：待查询的值。
- 返回：值在集合中时为 true。
- 说明：先定位高位桶，再在桶内对低位二分；不扫描元素。
#### `SuccinctSet::Rank`（方法）

```cpp
SizeType Rank(UInt64 value) const noexcept
```

rank：集合中小于 value 的元素个数。

- 参数 `value`：分界值。
- 返回：小于 value 的元素个数，取值 [0, Count()]。
- 说明：高位桶定位 + 桶内低位二分，代价 O(log² n) 次位运算，不扫描元素。
#### `SuccinctSet::Select`（方法）

```cpp
SizeType Select(SizeType index) const noexcept
```

select：返回第 index 小的元素值（index 为 0 基）。

- 参数 `index`：0 基序号。
- 返回：第 index 小的值；index 不小于 Count() 时返回 `NPos64`。
- 说明：一次位向量 select 解出高位，再解包低位；代价 O(log n)。
#### `SparseStatistics`（类型）

```cpp
struct SparseStatistics final {
```

区间统计量：非物化区间即可得到的一阶 / 二阶矩与最值。

- 说明：各字段含义与 `ASL::Numerics::Statistics` 的样本统计保持一致： 使用**总体方差**（除以 n）而非样本方差，因为这里统计的是一段确定的符号序列， 不存在抽样推断。空区间的四个字段全为 0。
#### `SparseStatistics::Mean`（字段）

```cpp
Float64 Mean = 0.0
```

算术平均：区间内符号之和除以符号个数；空区间为 0。

#### `SparseStatistics::Variance`（字段）

```cpp
Float64 Variance = 0.0
```

总体方差（除以 n，不是 n - 1）：区间内符号与均值的平方偏差的平均；空区间为 0。

#### `SparseStatistics::Minimum`（字段）

```cpp
Float64 Minimum = 0.0
```

区间最小值；空区间为 0。

#### `SparseStatistics::Maximum`（字段）

```cpp
Float64 Maximum = 0.0
```

区间最大值；空区间为 0。

#### `RangeStatistics`（类型）

```cpp
class RangeStatistics final {
```

区间统计：借小波树的结构在 O(log σ × log n) 内算出区间矩与最值，不物化区间。

- 说明：实现方式是沿小波树自根向下**只访问非空分支**，在每个叶节点拿到「符号 → 出现次数」 后做加权汇总，代价与「区间内不同符号数 × 树高」成正比，而与区间长度无关。 符号值转 Float64、计数保留为 SizeType，一阶二阶矩用「sum / sumsq」一次累加 （不做两次遍历），因此方差存在常见的抵消误差。实测（值域 2、256、65536、2^20， 区间长度 10^6，对照 long double 两遍法）：均值相对误差 0，方差相对误差不超过 1.2e-11； 值域与区间长度再放大时误差随条件数增长，需要更高精度请自行按符号直方图重算。
#### `RangeStatistics::Compute`（方法）

```cpp
static SparseStatistics Compute(const WaveletTree& tree, SizeType left, SizeType right)
```

计算区间 [left, right) 的均值 / 方差 / 最值。

- 参数 `tree`：已构建的小波树。
- 参数 `left`：区间左端（含），越界自动夹取。
- 参数 `right`：区间右端（不含），越界自动夹取。
- 返回：统计量；区间为空时四个字段全为 0。
- 说明：只对小波树上实际存在的符号分支求和，不构造区间副本； 代价 O(不同符号数 × 树高)，与区间长度无关。
## ASL/Collections/Treap.h

#### `TreapRandom`（类型）

```cpp
struct TreapRandom final {
```

splitmix64 风格的确定性 64 位 PRNG，为 Treap 节点生成 priority。

- 说明：为什么是 splitmix64：它是基于计数器的发生器——每一步先把一个固定的 黄金比例常数加到状态上，再用异或移位与两个 32 位魔数做雪崩混合。状态 空间为 2^64 且加数与其互素，因而覆盖全部 2^64 个状态（全周期），天然 给出近似独立同分布的 64 位输出。相比 std::mt19937（状态大、结果依赖实现） 和 std::random_device（不可复现），它只有 8 字节状态、跨编译器结果一致， 恰好满足"固定种子下树形可复现"的测试诉求。输出被当作 priority 直接比较 大小，不需要归一化到浮点区间。
#### `TreapRandom::Seed`（字段）

```cpp
static constexpr UInt64 Seed = 0x243F6A8885A308D3ull
```

初始种子（固定，保证可复现）。

#### `TreapRandom::Gamma`（字段）

```cpp
static constexpr UInt64 Gamma = 0x9E3779B97F4A7C15ull
```

每一步加到状态上的黄金比例常数（splitmix64 增量）。

#### `TreapRandom::state`（字段）

```cpp
UInt64 state = Seed
```

当前状态。

#### `TreapRandom::NextPriority`（方法）

```cpp
UInt64 NextPriority() noexcept
```

抽取下一个 priority。

- 返回：混合后的 64 位伪随机数。
#### `TreapRandom::Reset`（方法）

```cpp
void Reset() noexcept
```

复位到固定种子，使 Clear() 后重建的树形可复现。

#### `TreapNode`（类型）

```cpp
struct TreapNode final {
```

Treap 的物理节点。

- 类型参数 `Key`：键类型。
- 类型参数 `Value`：关联值类型。
- 说明：priority 在构造时一次性抽取、终生不变。Value 直接按值存储：Treap 的每个 节点都对应一个真实键（不存在"只做分隔、不存卫星数据"的内部节点），因此 与 BTree 不同，这里不需要 optional 占位，也不要求 Value 可默认构造。
#### `TreapNode::key`（字段）

```cpp
Key key
```

键。

#### `TreapNode::value`（字段）

```cpp
Value value
```

关联值。

#### `TreapNode::priority`（字段）

```cpp
UInt64 priority
```

随机优先级；大者在堆中更靠上。

#### `TreapNode::left`（字段）

```cpp
TreapNode* left = nullptr
```

左子女。

#### `TreapNode::right`（字段）

```cpp
TreapNode* right = nullptr
```

右子女。

#### `TreapNode::TreapNode`（方法）

```cpp
TreapNode(const Key& k, const Value& v, UInt64 p) : key(k) , value(v) , priority(p)
```

以给定键、值与优先级构造节点。

#### `Treap`（类型）

```cpp
class Treap final {
```

Treap：随机优先二叉搜索树。期望 O(log n) 的查找 / 插入 / 删除， 中序遍历按 Compare 升序。

- 类型参数 `Key`：键类型，需可由 Compare 比较。
- 类型参数 `Value`：关联值类型，需可拷贝构造与赋值。
- 类型参数 `Compare`：严格弱序比较器，默认 std::less<Key>。
#### `Treap::Treap`（方法）

```cpp
Treap()
```

构造空树；PRNG 置于固定种子。

#### `Treap::~Treap`（方法）

```cpp
~Treap()
```

析构：释放全部节点。

#### `Treap::Treap`（方法）

```cpp
Treap(const Treap&)
```

构造 `Treap`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Treap&`。
#### `Treap::operator`（方法）

```cpp
Treap& operator=(const Treap&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Treap&`。
- 返回：操作结果。
#### `Treap::Treap`（方法）

```cpp
Treap(Treap&& other) noexcept : root(other.root) , elementCount(other.elementCount) , compare(std::move(other.compare)) , random(other.random)
```

移动构造：接管另一棵树的根节点与状态。

- 参数 `other`：源树。
#### `Treap::operator`（方法）

```cpp
Treap& operator=(Treap&& other) noexcept
```

移动赋值：先释放自身，再接管另一棵树。

- 参数 `other`：源树。
- 返回：自身引用。
#### `Treap::Insert`（方法）

```cpp
bool Insert(const Key& key, const Value& value)
```

插入键值对。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新建节点返回 true；键已存在返回 false 且不覆盖原值。
- 说明：沿 BST 路径下行到空位后新建节点并抽取 priority，再在回溯时按堆不变量 向上旋转（bubble-up）。重复键不会到达空位，因而不会消耗随机数。
#### `Treap::InsertOrAssign`（方法）

```cpp
bool InsertOrAssign(const Key& key, const Value& value)
```

插入键值对；键已存在则覆盖其值。

- 参数 `key`：键。
- 参数 `value`：值。
- 返回：新建节点返回 true；覆盖既有值返回 false。
- 说明：与 Insert 共用同一条旋转插入路径，仅在命中既有键时改写 value。覆盖 不改变键也不改变 priority，故不影响树形或随机序列。
#### `Treap::Remove`（方法）

```cpp
bool Remove(const Key& key)
```

删除指定键。

- 参数 `key`：键。
- 返回：删除成功返回 true；键不存在返回 false。
- 说明：命中目标后，让它与 priority 更高的子女旋转，逐步下沉到叶子再摘除 （Seidel-Aragon 的 rotation-down 删除）。旋转只沿一条路径进行， 期望步数 O(1)，整体仍为 O(log n) 期望。
#### `Treap::TryGet`（方法）

```cpp
bool TryGet(const Key& key, Value& value) const
```

查找键对应的值。

- 参数 `key`：键。
- 参数 `value`：命中时写入其值。
- 返回：命中返回 true，否则 false（且不修改 value）。
#### `Treap::Contains`（方法）

```cpp
bool Contains(const Key& key) const
```

判断键是否存在。

- 参数 `key`：键。
- 返回：存在返回 true。
#### `Treap::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素个数。

- 返回：当前节点数。
#### `Treap::Clear`（方法）

```cpp
void Clear() noexcept
```

清空容器，并把 PRNG 复位到固定种子。

- 说明：复位保证 Clear() 之后以相同序列重建可得到完全相同的树形。
#### `Treap::ForEach`（方法）

```cpp
void ForEach(Visitor&& visitor) const
```

中序升序遍历所有键值对。

- 参数 `visitor`：可接收 (const Key&, const Value&) 或 (const Key&)；返回 bool 时 false 表示停止遍历，其余返回类型表示始终继续。
- 类型参数 `Visitor`：访问器类型。
- 说明：BST 不变量（左 < 本 < 右）保证"左 → 本 → 右"的中序序列按 Compare 升序。 递归深度等于树高，期望 O(log n)。
#### `Treap::Height`（方法）

```cpp
UInt32 Height() const noexcept
```

树高（根节点记为 1，空树为 0），诊断用。

- 返回：根到叶的最大节点层数。
## ASL/Collections/WaveletMatrix.h

#### `WaveletMatrix`（类型）

```cpp
class WaveletMatrix final {
```

小波矩阵：静态序列的区间第 k 小与值域计数。

#### `WaveletMatrix::Build`（方法）

```cpp
void Build(Iterator first, Iterator last)
```

从一段非负整数建矩阵。

- 参数 `first`：首元素。
- 参数 `last`：尾后元素。
- 类型参数 `Iterator`：随机访问迭代器类型。
#### `WaveletMatrix::KthSmallest`（方法）

```cpp
bool KthSmallest(SizeType left, SizeType right, SizeType k, T& output) const
```

查询闭区间 [left,right] 内第 k 小（k 从 1 开始）。

- 参数 `left`：左端（含）。
- 参数 `right`：右端（含）。
- 参数 `k`：名次，1 表示最小。
- 参数 `output`：第 k 小的值。
- 返回：参数合法返回 true。
#### `WaveletMatrix::CountLessEqual`（方法）

```cpp
SizeType CountLessEqual(SizeType left, SizeType right, T value) const
```

统计闭区间 [left,right] 中 ≤ value 的元素个数。

- 参数 `left`：左端（含）。
- 参数 `right`：右端（含）。
- 参数 `value`：阈值。
- 返回：满足条件的元素个数；参数非法返回 0。
#### `WaveletMatrix::Count`（方法）

```cpp
SizeType Count() const noexcept
```

序列长度。

- 返回：元素个数。
#### `WaveletMatrix::Maximum`（方法）

```cpp
T Maximum() const noexcept
```

值域上界。

- 返回：构造时最大元素。
## ASL/Collections/WindowRanges.h

#### `WindowRanges`（类型）

```cpp
class WindowRanges final {
```

定长窗口区间划分工具。

#### `WindowRanges::WindowRanges`（方法）

```cpp
WindowRanges()
```

静态类，禁止实例化。

#### `WindowRanges::Apply`（方法）

```cpp
static SizeType Apply(SizeType count, SizeType window, SizeType* starts, SizeType* ends)
```

按窗口宽度生成覆盖 [0, count) 的半开区间序列。

- 参数 `count`：元素总数。
- 参数 `window`：窗口宽度，需大于 0。
- 参数 `starts`：输出起点数组。
- 参数 `ends`：输出终点数组。
- 返回：区间数量；参数非法返回 0。
## ASL/Collections/Concurrent/BlockingCollection.h

#### `BlockingCollection`（类型）

```cpp
class BlockingCollection {
```

类型 `BlockingCollection`：职责与用法见下列公开成员。

#### `BlockingCollection::BlockingCollection`（方法）

```cpp
BlockingCollection() noexcept : boundedCapacity(0) , addingCompleted(false)
```

提供 `BlockingCollection` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BlockingCollection::BlockingCollection`（方法）

```cpp
explicit BlockingCollection(SizeType capacity) : boundedCapacity(capacity) , addingCompleted(false)
```

提供 `BlockingCollection` 相关的功能；具体语义见实现。

- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BlockingCollection::BlockingCollection`（方法）

```cpp
BlockingCollection(const BlockingCollection&)
```

构造 `BlockingCollection`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BlockingCollection&`。
#### `BlockingCollection::operator`（方法）

```cpp
BlockingCollection& operator=(const BlockingCollection&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `BlockingCollection::Count`（方法）

```cpp
SizeType Count() const
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `BlockingCollection::IsAddingCompleted`（方法）

```cpp
bool IsAddingCompleted() const
```

判断 `IsAddingCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BlockingCollection::IsCompleted`（方法）

```cpp
bool IsCompleted() const
```

判断 `IsCompleted` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BlockingCollection::BoundedCapacity`（方法）

```cpp
SizeType BoundedCapacity() const noexcept
```

提供 `BoundedCapacity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BlockingCollection::Add`（方法）

```cpp
void Add(const T& item)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BlockingCollection::TryAdd`（方法）

```cpp
bool TryAdd(const T& item, Time::TimeSpan timeout)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `BlockingCollection::Take`（方法）

```cpp
T Take()
```

提供 `Take` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BlockingCollection::TryTake`（方法）

```cpp
bool TryTake(T& item, Time::TimeSpan timeout)
```

尝试完成 `TryTake` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `BlockingCollection::TryPeek`（方法）

```cpp
bool TryPeek(T& item) const
```

尝试完成 `TryPeek` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `BlockingCollection::CompleteAdding`（方法）

```cpp
void CompleteAdding()
```

提供 `CompleteAdding` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BlockingCollection::ConsumeAll`（方法）

```cpp
void ConsumeAll(THandler handler)
```

消费直到"已完成且取空"

- 参数 `handler`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BlockingCollection::CopyTo`（方法）

```cpp
void CopyTo(List<T>& destination) const
```

提供 `CopyTo` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/Concurrent/Concurrent.h

#### `ConcurrentQueue`（别名）

```cpp
using ConcurrentQueue = Threading::ConcurrentQueue<T>
```

System.Collections.Concurrent.ConcurrentQueue 的等价物

## ASL/Collections/Concurrent/ConcurrentBag.h

#### `ConcurrentBag`（类型）

```cpp
class ConcurrentBag {
```

类型 `ConcurrentBag`：职责与用法见下列公开成员。

#### `ConcurrentBag::ConcurrentBag`（方法）

```cpp
ConcurrentBag() noexcept : count(0)
```

提供 `ConcurrentBag` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentBag::ConcurrentBag`（方法）

```cpp
ConcurrentBag(const ConcurrentBag&)
```

构造 `ConcurrentBag`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ConcurrentBag&`。
#### `ConcurrentBag::operator`（方法）

```cpp
ConcurrentBag& operator=(const ConcurrentBag&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ConcurrentBag::Add`（方法）

```cpp
void Add(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentBag::Add`（方法）

```cpp
void Add(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentBag::TryTake`（方法）

```cpp
bool TryTake(T& value)
```

尝试完成 `TryTake` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentBag::TryPeek`（方法）

```cpp
bool TryPeek(T& value) const
```

尝试完成 `TryPeek` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentBag::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ConcurrentBag::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConcurrentBag::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentBag::ToList`（方法）

```cpp
List<T> ToList() const
```

提供 `ToList` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Collections/Concurrent/ConcurrentDictionary.h

#### `ConcurrentDictionary`（类型）

```cpp
class ConcurrentDictionary {
```

类型 `ConcurrentDictionary`：职责与用法见下列公开成员。

#### `ConcurrentDictionary::ShardCount`（字段）

```cpp
static constexpr SizeType ShardCount = 16
```

保存 `ShardCount` 的状态；类型与取值范围见声明。

#### `ConcurrentDictionary::Entry`（类型）

```cpp
struct Entry {
```

类型 `Entry`：职责与用法见下列公开成员。

#### `ConcurrentDictionary::Entry::KeyValue`（字段）

```cpp
Key KeyValue
```

保存 `KeyValue` 的状态；类型与取值范围见声明。

#### `ConcurrentDictionary::Entry::Value`（字段）

```cpp
T Value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `ConcurrentDictionary::ConcurrentDictionary`（方法）

```cpp
ConcurrentDictionary()
```

提供 `ConcurrentDictionary` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentDictionary::ConcurrentDictionary`（方法）

```cpp
ConcurrentDictionary(const ConcurrentDictionary&)
```

构造 `ConcurrentDictionary`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ConcurrentDictionary&`。
#### `ConcurrentDictionary::operator`（方法）

```cpp
ConcurrentDictionary& operator=(const ConcurrentDictionary&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ConcurrentDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const Key& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConcurrentDictionary::TryGetValue`（方法）

```cpp
bool TryGetValue(const Key& key, T& value) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentDictionary::GetValueOrDefault`（方法）

```cpp
T GetValueOrDefault(const Key& key) const
```

取副本；不存在时返回默认值（用 ContainsKey 判断存在性）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentDictionary::Count`（方法）

```cpp
SizeType Count() const
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ConcurrentDictionary::IsEmpty`（方法）

```cpp
bool IsEmpty() const
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConcurrentDictionary::TryAdd`（方法）

```cpp
bool TryAdd(const Key& key, const T& value)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentDictionary::SetItem`（方法）

```cpp
bool SetItem(const Key& key, const T& value)
```

存在则覆盖，返回是否新增（false 表示覆盖了既有值）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentDictionary::GetOrAdd`（方法）

```cpp
T GetOrAdd(const Key& key, const T& value)
```

获取 `GetOrAdd` 对应的值；只读，不改变对象状态。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ConcurrentDictionary::GetOrAdd`（方法）

```cpp
T GetOrAdd(const Key& key, TFactory factory)
```

获取 `GetOrAdd` 对应的值；只读，不改变对象状态。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `factory`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ConcurrentDictionary::AddOrUpdate`（方法）

```cpp
T AddOrUpdate(const Key& key, const T& addValue, TUpdateFactory updateFactory)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `addValue`：其类型与用途由方法签名决定。
- 参数 `updateFactory`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentDictionary::TryUpdate`（方法）

```cpp
bool TryUpdate(const Key& key, const T& newValue, const T& comparisonValue)
```

尝试完成 `TryUpdate` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `newValue`：其类型与用途由方法签名决定。
- 参数 `comparisonValue`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentDictionary::TryRemove`（方法）

```cpp
bool TryRemove(const Key& key)
```

尝试完成 `TryRemove` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentDictionary::TryRemove`（方法）

```cpp
bool TryRemove(const Key& key, T& value)
```

尝试完成 `TryRemove` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentDictionary::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentDictionary::Keys`（方法）

```cpp
List<Key> Keys() const
```

提供 `Keys` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentDictionary::Snapshot`（方法）

```cpp
List<Entry> Snapshot() const
```

提供 `Snapshot` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/Concurrent/ConcurrentStack.h

#### `ConcurrentStack`（类型）

```cpp
class ConcurrentStack {
```

类型 `ConcurrentStack`：职责与用法见下列公开成员。

#### `ConcurrentStack::ConcurrentStack`（方法）

```cpp
ConcurrentStack() noexcept : count(0)
```

提供 `ConcurrentStack` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentStack::ConcurrentStack`（方法）

```cpp
ConcurrentStack(const ConcurrentStack&)
```

构造 `ConcurrentStack`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ConcurrentStack&`。
#### `ConcurrentStack::operator`（方法）

```cpp
ConcurrentStack& operator=(const ConcurrentStack&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ConcurrentStack::Push`（方法）

```cpp
void Push(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentStack::Push`（方法）

```cpp
void Push(T&& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentStack::PushRange`（方法）

```cpp
void PushRange(const T* values, SizeType length)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `values`：一组待处理的值。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentStack::TryPop`（方法）

```cpp
bool TryPop(T& value)
```

尝试完成 `TryPop` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentStack::Pop`（方法）

```cpp
T Pop()
```

移除 `Pop` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentStack::TryPeek`（方法）

```cpp
bool TryPeek(T& value) const
```

尝试完成 `TryPeek` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentStack::TryPopRange`（方法）

```cpp
SizeType TryPopRange(List<T>& output, SizeType maxCount)
```

批量弹出（最多 maxCount 个），按弹出顺序写入 output

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `maxCount`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ConcurrentStack::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ConcurrentStack::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConcurrentStack::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConcurrentStack::ToList`（方法）

```cpp
List<T> ToList() const
```

快照（与枚举顺序一致：栈顶在前）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/Concurrent/SpscRingBuffer.h

#### `SpscRingBuffer`（类型）

```cpp
class SpscRingBuffer final {
```

单生产者/单消费者无锁环形缓冲：缓存行对齐计数器 + 单调槽位游标。

- 类型参数 `T`：元素类型：默认可构造 + 可拷贝赋值。
- 说明：非阻塞语义：TryPush 在缓冲满时立即返回 false，TryPop 在缓冲空时立即 返回 false——调用方决定重试策略（自旋让位、退避或休眠）。 元素类型：默认可构造 + 可拷贝赋值。
#### `SpscRingBuffer::SpscRingBuffer`（方法）

```cpp
explicit SpscRingBuffer(SizeType capacity) : storage_(capacity < 1 ? 1 : capacity)
```

构造指定容量的缓冲。

- 参数 `capacity`：容量（≥1，不足按 1 处理）。
#### `SpscRingBuffer::TryPush`（方法）

```cpp
bool TryPush(const T& value)
```

生产者线程：压入一个元素；缓冲满时立即返回 false。

- 参数 `value`：元素（拷贝赋值进槽位）。
- 返回：成功入队返回 true。
#### `SpscRingBuffer::TryPop`（方法）

```cpp
bool TryPop(T& value)
```

消费者线程：取出队首元素；缓冲空时立即返回 false。

- 参数 `value`：取出元素的写回位置。
- 返回：成功出队返回 true。
#### `SpscRingBuffer::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前元素数（SPSC 两线程视角精确；第三方线程读到的是近似值）。

#### `SpscRingBuffer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

容量。

#### `SpscRingBuffer::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

## ASL/Collections/Frozen/FrozenDictionary.h

#### `FrozenHashIndex`（类型）

```cpp
class FrozenHashIndex {
```

类型 `FrozenHashIndex`：职责与用法见下列公开成员。

#### `FrozenHashIndex::ComputeBucketCount`（方法）

```cpp
static SizeType ComputeBucketCount(SizeType count) noexcept
```

桶数量：不小于 2 * count 的 2 的幂（至少 8）

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenHashIndex::ComputeBucketMask`（方法）

```cpp
static SizeType ComputeBucketMask(SizeType count) noexcept
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenHashIndex::Build`（方法）

```cpp
void Build(Collections::List<UInt64>&& sortedHashes, SizeType bucketMaskValue)
```

接管已排好序的哈希序列并建立桶索引（掩码由调用方给出时需与排序键一致）

- 参数 `sortedHashes`：其类型与用途由方法签名决定。
- 参数 `bucketMaskValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenHashIndex::Build`（方法）

```cpp
void Build(Collections::List<UInt64>&& sortedHashes)
```

构造并返回 `Build` 描述的新实例或结果。

- 参数 `sortedHashes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenHashIndex::Find`（方法）

```cpp
SizeType Find(UInt64 hashCode) const noexcept
```

查找哈希值所在的槽位；未命中返回 NotFound

- 参数 `hashCode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenHashIndex::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `FrozenHashIndex::Hashes`（方法）

```cpp
const Collections::List<UInt64>& Hashes() const noexcept
```

提供 `Hashes` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenHashIndex::BucketCount`（方法）

```cpp
SizeType BucketCount() const noexcept
```

提供 `BucketCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenHashIndex::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary`（类型）

```cpp
class FrozenDictionary {
```

类型 `FrozenDictionary`：职责与用法见下列公开成员。

#### `FrozenDictionary::Entry`（类型）

```cpp
struct Entry {
```

类型 `Entry`：职责与用法见下列公开成员。

#### `FrozenDictionary::Entry::HashCode`（字段）

```cpp
UInt64 HashCode
```

保存 `HashCode` 的状态；类型与取值范围见声明。

#### `FrozenDictionary::Entry::Key`（字段）

```cpp
TKey Key
```

保存 `Key` 的状态；类型与取值范围见声明。

#### `FrozenDictionary::Entry::Value`（字段）

```cpp
TValue Value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `FrozenDictionary::KeyType`（别名）

```cpp
using KeyType = TKey
```

别名 `KeyType`：等价于声明中的目标类型。

#### `FrozenDictionary::ValueType`（别名）

```cpp
using ValueType = TValue
```

别名 `ValueType`：等价于声明中的目标类型。

#### `FrozenDictionary::EntryList`（别名）

```cpp
using EntryList = Collections::List<Entry>
```

别名 `EntryList`：等价于声明中的目标类型。

#### `FrozenDictionary::FrozenDictionary`（方法）

```cpp
FrozenDictionary()
```

提供 `FrozenDictionary` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary::FrozenDictionary`（方法）

```cpp
FrozenDictionary(const FrozenDictionary&)
```

构造 `FrozenDictionary`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const FrozenDictionary&`。
#### `FrozenDictionary::FrozenDictionary`（方法）

```cpp
FrozenDictionary(FrozenDictionary&&) noexcept
```

构造 `FrozenDictionary`：按参数初始化实例。

- 参数 `arg1`：输入参数 `FrozenDictionary&&`。
#### `FrozenDictionary::operator`（方法）

```cpp
FrozenDictionary& operator=(const FrozenDictionary&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FrozenDictionary::operator`（方法）

```cpp
FrozenDictionary& operator=(FrozenDictionary&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FrozenDictionary::Create`（方法）

```cpp
static FrozenDictionary Create(std::initializer_list<Pair<TKey, TValue>> source)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary::Create`（方法）

```cpp
static FrozenDictionary Create(const Collections::List<Pair<TKey, TValue>>& source)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary::Create`（方法）

```cpp
static FrozenDictionary Create(const Pair<TKey, TValue>* source, SizeType count)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `FrozenDictionary::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const TKey& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenDictionary::ContainsValue`（方法）

```cpp
bool ContainsValue(const TValue& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenDictionary::TryGetValue`（方法）

```cpp
bool TryGetValue(const TKey& key, TValue& value) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `FrozenDictionary::TryGetValue`（方法）

```cpp
bool TryGetValue(const TKey& key, TValue* value) const
```

对应 FrozenDictionary<TKey, TValue>.TryGetValue(..., out TValue)

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `FrozenDictionary::operator`（方法）

```cpp
const TValue& operator[](const TKey& key) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `FrozenDictionary::TryGet`（方法）

```cpp
const TValue* TryGet(const TKey& key) const noexcept
```

对应 FrozenDictionary<TKey, TValue>.TryGetAlternateLookup（此处退化为普通查询）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `FrozenDictionary::Items`（方法）

```cpp
const EntryList& Items() const noexcept
```

提供 `Items` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary::Keys`（方法）

```cpp
Collections::List<TKey> Keys() const
```

提供 `Keys` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary::Values`（方法）

```cpp
Collections::List<TValue> Values() const
```

提供 `Values` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary::Begin`（方法）

```cpp
typename EntryList::ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenDictionary::End`（方法）

```cpp
typename EntryList::ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToFrozenDictionary`（方法）

```cpp
FrozenDictionary<TKey, TValue, HashFunction, KeyEqual> ToFrozenDictionary(const Collections::List<Pair<TKey, TValue>>& source)
```

执行 `ToFrozenDictionary` 定义的操作；具体语义见实现。

#### `ToFrozenDictionary`（方法）

```cpp
FrozenDictionary<TKey, TValue, HashFunction, KeyEqual> ToFrozenDictionary(std::initializer_list<Pair<TKey, TValue>> source)
```

执行 `ToFrozenDictionary` 定义的操作；具体语义见实现。

## ASL/Collections/Frozen/FrozenSet.h

#### `FrozenSet`（类型）

```cpp
class FrozenSet {
```

类型 `FrozenSet`：职责与用法见下列公开成员。

#### `FrozenSet::ElementType`（别名）

```cpp
using ElementType = TElement
```

别名 `ElementType`：等价于声明中的目标类型。

#### `FrozenSet::ElementList`（别名）

```cpp
using ElementList = Collections::List<TElement>
```

别名 `ElementList`：等价于声明中的目标类型。

#### `FrozenSet::FrozenSet`（方法）

```cpp
FrozenSet()
```

提供 `FrozenSet` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::FrozenSet`（方法）

```cpp
FrozenSet(const FrozenSet&)
```

构造 `FrozenSet`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const FrozenSet&`。
#### `FrozenSet::FrozenSet`（方法）

```cpp
FrozenSet(FrozenSet&&) noexcept
```

构造 `FrozenSet`：按参数初始化实例。

- 参数 `arg1`：输入参数 `FrozenSet&&`。
#### `FrozenSet::operator`（方法）

```cpp
FrozenSet& operator=(const FrozenSet&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FrozenSet::operator`（方法）

```cpp
FrozenSet& operator=(FrozenSet&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FrozenSet::Create`（方法）

```cpp
static FrozenSet Create(std::initializer_list<TElement> source)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::Create`（方法）

```cpp
static FrozenSet Create(const Collections::List<TElement>& source)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::Create`（方法）

```cpp
static FrozenSet Create(const TElement* source, SizeType count)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `FrozenSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenSet::Contains`（方法）

```cpp
bool Contains(const TElement& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenSet::TryGetValue`（方法）

```cpp
bool TryGetValue(const TElement& value, TElement& actualValue) const
```

对应 FrozenSet<T>.TryGetValue(T value, out T actualValue)

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `actualValue`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenSet::IsSubsetOf`（方法）

```cpp
bool IsSubsetOf(const FrozenSet& other) const
```

判断 `IsSubsetOf` 描述的条件是否成立。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenSet::IsProperSubsetOf`（方法）

```cpp
bool IsProperSubsetOf(const FrozenSet& other) const
```

判断 `IsProperSubsetOf` 描述的条件是否成立。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenSet::IsSupersetOf`（方法）

```cpp
bool IsSupersetOf(const FrozenSet& other) const
```

判断 `IsSupersetOf` 描述的条件是否成立。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenSet::IsProperSupersetOf`（方法）

```cpp
bool IsProperSupersetOf(const FrozenSet& other) const
```

判断 `IsProperSupersetOf` 描述的条件是否成立。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FrozenSet::Overlaps`（方法）

```cpp
bool Overlaps(const FrozenSet& other) const
```

提供 `Overlaps` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::SetEquals`（方法）

```cpp
bool SetEquals(const FrozenSet& other) const
```

设置 `SetEquals` 对应的值；校验与副作用见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::SetEquals`（方法）

```cpp
bool SetEquals(const Collections::List<TElement>& other) const
```

对应 FrozenSet<T>.SetEquals(IEnumerable<T>)

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::Items`（方法）

```cpp
const ElementList& Items() const noexcept
```

提供 `Items` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::Begin`（方法）

```cpp
typename ElementList::ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FrozenSet::End`（方法）

```cpp
typename ElementList::ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToFrozenSet`（方法）

```cpp
FrozenSet<TElement, HashFunction, ElementEqual> ToFrozenSet(const Collections::List<TElement>& source)
```

执行 `ToFrozenSet` 定义的操作；具体语义见实现。

#### `ToFrozenSet`（方法）

```cpp
FrozenSet<TElement, HashFunction, ElementEqual> ToFrozenSet(std::initializer_list<TElement> source)
```

执行 `ToFrozenSet` 定义的操作；具体语义见实现。

## ASL/Collections/Immutable/Immutable.h

#### `ImmutableArray`（类型）

```cpp
class ImmutableArray {
```

类型 `ImmutableArray`：职责与用法见下列公开成员。

#### `ImmutableArray::ImmutableArray`（方法）

```cpp
ImmutableArray() noexcept
```

提供 `ImmutableArray` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Empty`（方法）

```cpp
static ImmutableArray<T> Empty()
```

空数组（非默认值）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Create`（方法）

```cpp
static ImmutableArray<T> Create(const List<T>& source)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Create`（方法）

```cpp
static ImmutableArray<T> Create(const T* values, SizeType count)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `values`：一组待处理的值。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Create`（方法）

```cpp
static ImmutableArray<T> Create(std::initializer_list<T> values)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::IsDefault`（方法）

```cpp
bool IsDefault() const noexcept
```

true 表示未初始化的默认值（不是 Empty）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Length`（方法）

```cpp
SizeType Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ImmutableArray::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableArray::operator`（方法）

```cpp
const T& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ImmutableArray::At`（方法）

```cpp
const T& At(SizeType index) const
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Data`（方法）

```cpp
const T* Data() const noexcept
```

连续内存首地址；空数组返回 nullptr

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Begin`（方法）

```cpp
const T* Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::End`（方法）

```cpp
const T* End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableArray::IndexOf`（方法）

```cpp
SizeType IndexOf(const T& value) const
```

提供 `IndexOf` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Add`（方法）

```cpp
ImmutableArray<T> Add(const T& value) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Add`（方法）

```cpp
ImmutableArray<T> Add(T&& value) const
```

右值重载：值被移动进新数组

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::AddRange`（方法）

```cpp
ImmutableArray<T> AddRange(List<T>&& values) const
```

右值重载：整批移动（源列表被清空）

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::AddRange`（方法）

```cpp
ImmutableArray<T> AddRange(const List<T>& values) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Insert`（方法）

```cpp
ImmutableArray<T> Insert(SizeType index, const T& value) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::RemoveAt`（方法）

```cpp
ImmutableArray<T> RemoveAt(SizeType index) const
```

移除 `RemoveAt` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Remove`（方法）

```cpp
ImmutableArray<T> Remove(const T& value) const
```

删除第一个匹配项；不存在时原样返回

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::SetItem`（方法）

```cpp
ImmutableArray<T> SetItem(SizeType index, const T& value) const
```

设置 `SetItem` 对应的值；校验与副作用见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Replace`（方法）

```cpp
ImmutableArray<T> Replace(const T& oldValue, const T& newValue) const
```

提供 `Replace` 相关的功能；具体语义见实现。

- 参数 `oldValue`：其类型与用途由方法签名决定。
- 参数 `newValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::Clear`（方法）

```cpp
ImmutableArray<T> Clear() const
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableArray::ToList`（方法）

```cpp
List<T> ToList() const
```

提供 `ToList` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ImmutableList`（类型）

```cpp
class ImmutableList {
```

类型 `ImmutableList`：职责与用法见下列公开成员。

#### `ImmutableList::ImmutableList`（方法）

```cpp
ImmutableList() noexcept
```

提供 `ImmutableList` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Empty`（方法）

```cpp
static ImmutableList<T> Empty()
```

提供 `Empty` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Create`（方法）

```cpp
static ImmutableList<T> Create(const List<T>& source)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Create`（方法）

```cpp
static ImmutableList<T> Create(std::initializer_list<T> values)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::IsDefault`（方法）

```cpp
bool IsDefault() const noexcept
```

判断 `IsDefault` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableList::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ImmutableList::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableList::operator`（方法）

```cpp
const T& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ImmutableList::Front`（方法）

```cpp
const T& Front() const
```

提供 `Front` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableList::Back`（方法）

```cpp
const T& Back() const
```

提供 `Back` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableList::IndexOf`（方法）

```cpp
SizeType IndexOf(const T& value) const
```

提供 `IndexOf` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableList::Add`（方法）

```cpp
ImmutableList<T> Add(const T& value) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Add`（方法）

```cpp
ImmutableList<T> Add(T&& value) const
```

右值重载：值被移动进新列表

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::AddRange`（方法）

```cpp
ImmutableList<T> AddRange(List<T>&& values) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::AddRange`（方法）

```cpp
ImmutableList<T> AddRange(const List<T>& values) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Insert`（方法）

```cpp
ImmutableList<T> Insert(SizeType index, const T& value) const
```

头部插入（O(n)：需要整体后移，但快照语义不变）

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::RemoveAt`（方法）

```cpp
ImmutableList<T> RemoveAt(SizeType index) const
```

移除 `RemoveAt` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Remove`（方法）

```cpp
ImmutableList<T> Remove(const T& value) const
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::SetItem`（方法）

```cpp
ImmutableList<T> SetItem(SizeType index, const T& value) const
```

设置 `SetItem` 对应的值；校验与副作用见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Clear`（方法）

```cpp
ImmutableList<T> Clear() const
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::Reverse`（方法）

```cpp
ImmutableList<T> Reverse() const
```

按实现定义的顺序重排当前对象的内容。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableList::ToList`（方法）

```cpp
List<T> ToList() const
```

提供 `ToList` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ImmutableStack`（类型）

```cpp
class ImmutableStack {
```

类型 `ImmutableStack`：职责与用法见下列公开成员。

#### `ImmutableStack::ImmutableStack`（方法）

```cpp
ImmutableStack() noexcept
```

提供 `ImmutableStack` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableStack::Empty`（方法）

```cpp
static ImmutableStack<T> Empty() noexcept
```

提供 `Empty` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableStack::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableStack::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ImmutableStack::Peek`（方法）

```cpp
const T& Peek() const
```

提供 `Peek` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableStack::Push`（方法）

```cpp
ImmutableStack<T> Push(const T& value) const
```

压栈：只新建一个节点，旧栈完全共享

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableStack::Push`（方法）

```cpp
ImmutableStack<T> Push(T&& value) const
```

右值重载：值被移动进新节点（旧栈不受影响）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableStack::Pop`（方法）

```cpp
ImmutableStack<T> Pop(T& value) const
```

弹栈：value 接收栈顶，返回去掉栈顶的新栈

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableStack::Pop`（方法）

```cpp
ImmutableStack<T> Pop() const
```

移除 `Pop` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableStack::Clear`（方法）

```cpp
ImmutableStack<T> Clear() const noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableStack::ToList`（方法）

```cpp
List<T> ToList() const
```

自栈顶向下的快照

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableQueue`（类型）

```cpp
class ImmutableQueue {
```

类型 `ImmutableQueue`：职责与用法见下列公开成员。

#### `ImmutableQueue::ImmutableQueue`（方法）

```cpp
ImmutableQueue() noexcept
```

提供 `ImmutableQueue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableQueue::Empty`（方法）

```cpp
static ImmutableQueue<T> Empty() noexcept
```

提供 `Empty` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ImmutableQueue::Peek`（方法）

```cpp
T Peek() const
```

提供 `Peek` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
- 说明：按值返回：front 为空时 Normalize() 会构造一个临时队列， 若把临时队列内部节点的引用返回出去，表达式结束就悬垂了 （ASAN 抓到过 heap-use-after-free）。
#### `ImmutableQueue::Enqueue`（方法）

```cpp
ImmutableQueue<T> Enqueue(const T& value) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableQueue::Enqueue`（方法）

```cpp
ImmutableQueue<T> Enqueue(T&& value) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableQueue::Dequeue`（方法）

```cpp
ImmutableQueue<T> Dequeue(T& value) const
```

移除 `Dequeue` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableQueue::Dequeue`（方法）

```cpp
ImmutableQueue<T> Dequeue() const
```

移除 `Dequeue` 对应的元素；元素不存在时的行为见实现说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableQueue::Clear`（方法）

```cpp
ImmutableQueue<T> Clear() const noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableQueue::ToList`（方法）

```cpp
List<T> ToList() const
```

按出队顺序输出

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableDictionary`（类型）

```cpp
class ImmutableDictionary {
```

类型 `ImmutableDictionary`：职责与用法见下列公开成员。

#### `ImmutableDictionary::ImmutableDictionary`（方法）

```cpp
ImmutableDictionary() noexcept
```

提供 `ImmutableDictionary` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableDictionary::Empty`（方法）

```cpp
static ImmutableDictionary<K, V> Empty()
```

提供 `Empty` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableDictionary::IsDefault`（方法）

```cpp
bool IsDefault() const noexcept
```

判断 `IsDefault` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableDictionary::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ImmutableDictionary::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableDictionary::ContainsKey`（方法）

```cpp
bool ContainsKey(const K& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableDictionary::TryGetValue`（方法）

```cpp
bool TryGetValue(const K& key, V& value) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ImmutableDictionary::GetValueOrDefault`（方法）

```cpp
V GetValueOrDefault(const K& key, const V& fallback = V()) const
```

获取 `GetValueOrDefault` 对应的值；只读，不改变对象状态。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableDictionary::Add`（方法）

```cpp
ImmutableDictionary<K, V> Add(const K& key, const V& value) const
```

键已存在则抛 InvalidOperationException（与 .NET 的 Add 一致）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableDictionary::Add`（方法）

```cpp
ImmutableDictionary<K, V> Add(const K& key, V&& value) const
```

右值重载：值被移动进新字典

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableDictionary::SetItem`（方法）

```cpp
ImmutableDictionary<K, V> SetItem(const K& key, const V& value) const
```

插入或覆盖

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ImmutableDictionary::Remove`（方法）

```cpp
ImmutableDictionary<K, V> Remove(const K& key) const
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableDictionary::Clear`（方法）

```cpp
ImmutableDictionary<K, V> Clear() const
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableDictionary::ToDictionary`（方法）

```cpp
Dictionary<K, V> ToDictionary() const
```

提供 `ToDictionary` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ImmutableDictionary::ForEach`（方法）

```cpp
void ForEach(TAction action) const
```

遍历（只读）

- 参数 `action`：对每个元素执行的回调。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ImmutableHashSet`（类型）

```cpp
class ImmutableHashSet {
```

类型 `ImmutableHashSet`：职责与用法见下列公开成员。

#### `ImmutableHashSet::ImmutableHashSet`（方法）

```cpp
ImmutableHashSet() noexcept
```

提供 `ImmutableHashSet` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableHashSet::Empty`（方法）

```cpp
static ImmutableHashSet<T> Empty()
```

提供 `Empty` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableHashSet::Create`（方法）

```cpp
static ImmutableHashSet<T> Create(const List<T>& source)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableHashSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ImmutableHashSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableHashSet::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ImmutableHashSet::Add`（方法）

```cpp
ImmutableHashSet<T> Add(const T& value) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableHashSet::Add`（方法）

```cpp
ImmutableHashSet<T> Add(T&& value) const
```

右值重载：值被移动进新集合

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableHashSet::Remove`（方法）

```cpp
ImmutableHashSet<T> Remove(const T& value) const
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableHashSet::Clear`（方法）

```cpp
ImmutableHashSet<T> Clear() const
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImmutableHashSet::ToList`（方法）

```cpp
List<T> ToList() const
```

提供 `ToList` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Immutable`（类型）

```cpp
class Immutable {
```

类型 `Immutable`：职责与用法见下列公开成员。

#### `Immutable::ToImmutableArray`（方法）

```cpp
static ImmutableArray<T> ToImmutableArray(const List<T>& source)
```

提供 `ToImmutableArray` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Immutable::ToImmutableList`（方法）

```cpp
static ImmutableList<T> ToImmutableList(const List<T>& source)
```

提供 `ToImmutableList` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Immutable::ToImmutableDictionary`（方法）

```cpp
static ImmutableDictionary<K, V> ToImmutableDictionary( const Dictionary<K, V>& source)
```

函数 `ToImmutableDictionary`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 返回：操作结果。
#### `Immutable::ToImmutableHashSet`（方法）

```cpp
static ImmutableHashSet<T> ToImmutableHashSet(const HashSet<T>& source)
```

提供 `ToImmutableHashSet` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Collections/Implementation/KeyExtractor.h

#### `FirstKeyExtractor`（类型）

```cpp
struct FirstKeyExtractor {
```

SortedDictionary / Dictionary 用：从 Pair 中取键

#### `FirstKeyExtractor::operator`（方法）

```cpp
const Key& operator()(const Value& value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdentityKeyExtractor`（类型）

```cpp
struct IdentityKeyExtractor {
```

Set / HashSet 用：值即键

#### `IdentityKeyExtractor::operator`（方法）

```cpp
const Value& operator()(const Value& value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/Implementation/OpenAddressTable.h

#### `SlotEmpty`（字段）

```cpp
inline constexpr Byte SlotEmpty = 0x00; // 空槽
```

元数据常量

#### `SlotOccupiedBit`（字段）

```cpp
inline constexpr Byte SlotOccupiedBit = 0x80; // 占用标记位
```

字段 `SlotOccupiedBit`：保存所属类型的状态。

#### `SlotHashMask`（字段）

```cpp
inline constexpr Byte SlotHashMask = 0x7F; // 哈希指纹掩码
```

字段 `SlotHashMask`：保存所属类型的状态。

#### `OpenAddressTable`（类型）

```cpp
class OpenAddressTable {
```

类型 `OpenAddressTable`：职责与用法见下列公开成员。

#### `OpenAddressTable::TableIterator`（类型）

```cpp
class TableIterator {
```

类型 `TableIterator`：职责与用法见下列公开成员。

#### `OpenAddressTable::TableIterator::iterator_category`（别名）

```cpp
using iterator_category = std::forward_iterator_tag
```

别名 `iterator_category`：等价于声明中的目标类型。

#### `OpenAddressTable::TableIterator::value_type`（别名）

```cpp
using value_type = Element
```

别名 `value_type`：等价于声明中的目标类型。

#### `OpenAddressTable::TableIterator::difference_type`（别名）

```cpp
using difference_type = Pointer
```

别名 `difference_type`：等价于声明中的目标类型。

#### `OpenAddressTable::TableIterator::pointer`（别名）

```cpp
using pointer = typename std::conditional_t<IsConst, const Element*, Element*>
```

别名 `pointer`：等价于声明中的目标类型。

#### `OpenAddressTable::TableIterator::reference`（别名）

```cpp
using reference = typename std::conditional_t<IsConst, const Element&, Element&>
```

别名 `reference`：等价于声明中的目标类型。

#### `OpenAddressTable::TableIterator::TableIterator`（方法）

```cpp
TableIterator() noexcept : slotPointer(nullptr) , metaPointer(nullptr) , metaEnd(nullptr)
```

提供 `TableIterator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::TableIterator::TableIterator`（方法）

```cpp
TableIterator(const TableIterator<OtherConst>& other) noexcept : slotPointer(other.slotPointer) , metaPointer(other.metaPointer) , metaEnd(other.metaEnd)
```

提供 `requires` 相关的功能；具体语义见实现。

- 参数 `OtherConst`：其类型与用途由方法签名决定。
- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::TableIterator::operator`（方法）

```cpp
reference operator*() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `OpenAddressTable::TableIterator::operator`（方法）

```cpp
pointer operator->() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `OpenAddressTable::TableIterator::operator`（方法）

```cpp
TableIterator& operator++() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `OpenAddressTable::TableIterator::operator`（方法）

```cpp
TableIterator operator++(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `OpenAddressTable::TableIterator::operator`（方法）

```cpp
bool operator==(const TableIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `OpenAddressTable::TableIterator::operator`（方法）

```cpp
bool operator!=(const TableIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `OpenAddressTable::Iterator`（别名）

```cpp
using Iterator = TableIterator<false>
```

别名 `Iterator`：等价于声明中的目标类型。

#### `OpenAddressTable::ConstIterator`（别名）

```cpp
using ConstIterator = TableIterator<true>
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `OpenAddressTable::OpenAddressTable`（方法）

```cpp
OpenAddressTable() : slots(nullptr) , metadata(nullptr) , capacityValue(0) , elementCount(0) , hasher() , equal() , keyExtractor() , metadataAllocator()
```

执行 `OpenAddressTable` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::OpenAddressTable`（方法）

```cpp
explicit OpenAddressTable(SizeType initialCapacity) : slots(nullptr) , metadata(nullptr) , capacityValue(0) , elementCount(0) , hasher() , equal() , keyExtractor() , metadataAllocator()
```

执行 `OpenAddressTable` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::~OpenAddressTable`（方法）

```cpp
~OpenAddressTable()
```

提供 `~OpenAddressTable` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::OpenAddressTable`（方法）

```cpp
OpenAddressTable(const OpenAddressTable& other) : slots(nullptr) , metadata(nullptr) , capacityValue(0) , elementCount(0) , hasher(other.hasher) , equal(other.equal) , keyExtractor(other.keyExtractor) , metadataAllocator()
```

执行 `OpenAddressTable` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::OpenAddressTable`（方法）

```cpp
OpenAddressTable(OpenAddressTable&& other) noexcept : slots(other.slots) , metadata(other.metadata) , capacityValue(other.capacityValue) , elementCount(other.elementCount) , hasher(std::move(other.hasher)) , equal(std::move(other.equal)) , keyExtractor(std::move(other.keyExtractor)) , metadataAll...
```

执行 `OpenAddressTable` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::operator`（方法）

```cpp
OpenAddressTable& operator=(const OpenAddressTable& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `OpenAddressTable::operator`（方法）

```cpp
OpenAddressTable& operator=(OpenAddressTable&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `OpenAddressTable::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OpenAddressTable::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `OpenAddressTable::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `OpenAddressTable::LoadFactor`（方法）

```cpp
double LoadFactor() const noexcept
```

执行 `LoadFactor` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::Reserve`（方法）

```cpp
void Reserve(SizeType count)
```

预留空间：保证在不扩容的前提下至少容纳 count 个元素

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::RehashTo`（方法）

```cpp
void RehashTo(SizeType newCapacity)
```

提供 `RehashTo` 相关的功能；具体语义见实现。

- 参数 `newCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::FindBy`（方法）

```cpp
Element* FindBy(const KeyArg& key)
```

提供 `FindBy` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `OpenAddressTable::FindBy`（方法）

```cpp
const Element* FindBy(const KeyArg& key) const
```

提供 `FindBy` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `OpenAddressTable::FindIterator`（方法）

```cpp
Iterator FindIterator(const KeyArg& key)
```

提供 `FindIterator` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `OpenAddressTable::FindIterator`（方法）

```cpp
ConstIterator FindIterator(const KeyArg& key) const
```

提供 `FindIterator` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `OpenAddressTable::IteratorFromPointer`（方法）

```cpp
Iterator IteratorFromPointer(Element* pointer) noexcept
```

从已知槽位元素构造迭代器，不重新哈希键。

- 参数 `pointer`：表内元素指针。
- 返回：指向该元素的迭代器；空指针返回 End。
#### `OpenAddressTable::Insert`（方法）

```cpp
Pair<Element*, bool> Insert(const Element& value)
```

插入（键存在时不覆盖），返回 {元素指针, 是否新插入}

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `OpenAddressTable::EmplaceKey`（方法）

```cpp
Pair<Element*, bool> EmplaceKey(const KeyArg& key, Args&&... args)
```

就地构造：键由第一个参数给出，其余参数用于构造元素

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `OpenAddressTable::Erase`（方法）

```cpp
bool Erase(const KeyArg& key)
```

删除键，返回是否删除成功

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `OpenAddressTable::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OpenAddressTable::Swap`（方法）

```cpp
void Swap(OpenAddressTable& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/Implementation/RedBlackTree.h

#### `TreeNodeBase`（类型）

```cpp
struct TreeNodeBase {
```

类型 `TreeNodeBase`：职责与用法见下列公开成员。

#### `TreeNodeBase::parent`（字段）

```cpp
TreeNodeBase* parent
```

保存 `parent` 的状态；类型与取值范围见声明。

#### `TreeNodeBase::left`（字段）

```cpp
TreeNodeBase* left
```

保存 `left` 的状态；类型与取值范围见声明。

#### `TreeNodeBase::right`（字段）

```cpp
TreeNodeBase* right
```

保存 `right` 的状态；类型与取值范围见声明。

#### `TreeNodeBase::red`（字段）

```cpp
bool red
```

保存 `red` 的状态；类型与取值范围见声明。

#### `TreeNodeBase::TreeNodeBase`（方法）

```cpp
TreeNodeBase() noexcept : parent(nullptr) , left(nullptr) , right(nullptr) , red(true)
```

提供 `TreeNodeBase` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TreeNodeBase::Minimum`（方法）

```cpp
static TreeNodeBase* Minimum(TreeNodeBase* node) noexcept
```

提供 `Minimum` 相关的功能；具体语义见实现。

- 参数 `node`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TreeNodeBase::Maximum`（方法）

```cpp
static TreeNodeBase* Maximum(TreeNodeBase* node) noexcept
```

提供 `Maximum` 相关的功能；具体语义见实现。

- 参数 `node`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TreeNodeBase::Increment`（方法）

```cpp
static TreeNodeBase* Increment(TreeNodeBase* node) noexcept
```

后继：end()（header）的前进无意义，由调用方保证

- 参数 `node`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TreeNodeBase::Decrement`（方法）

```cpp
static TreeNodeBase* Decrement(TreeNodeBase* node) noexcept
```

前驱：对 header（end()）返回最右节点

- 参数 `node`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TreeNode`（类型）

```cpp
struct TreeNode : TreeNodeBase {
```

类型 `TreeNode`：职责与用法见下列公开成员。

#### `TreeNode::value`（字段）

```cpp
Value value
```

保存 `value` 的状态；类型与取值范围见声明。

#### `TreeNode::TreeNode`（方法）

```cpp
explicit TreeNode(Args&&... args) : TreeNodeBase() , value(std::forward<Args>(args)...)
```

提供 `TreeNode` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TreeIterator`（类型）

```cpp
class TreeIterator {
```

类型 `TreeIterator`：职责与用法见下列公开成员。

#### `TreeIterator::iterator_category`（别名）

```cpp
using iterator_category = std::bidirectional_iterator_tag
```

别名 `iterator_category`：等价于声明中的目标类型。

#### `TreeIterator::value_type`（别名）

```cpp
using value_type = Value
```

别名 `value_type`：等价于声明中的目标类型。

#### `TreeIterator::difference_type`（别名）

```cpp
using difference_type = Pointer
```

别名 `difference_type`：等价于声明中的目标类型。

#### `TreeIterator::pointer`（别名）

```cpp
using pointer = typename std::conditional_t<IsConst, const Value*, Value*>
```

别名 `pointer`：等价于声明中的目标类型。

#### `TreeIterator::reference`（别名）

```cpp
using reference = typename std::conditional_t<IsConst, const Value&, Value&>
```

别名 `reference`：等价于声明中的目标类型。

#### `TreeIterator::TreeIterator`（方法）

```cpp
TreeIterator() noexcept : node(nullptr)
```

提供 `TreeIterator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TreeIterator::TreeIterator`（方法）

```cpp
TreeIterator(const TreeIterator<Value, OtherConst>& other) noexcept : node(other.node)
```

提供 `requires` 相关的功能；具体语义见实现。

- 参数 `OtherConst`：其类型与用途由方法签名决定。
- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TreeIterator::operator`（方法）

```cpp
reference operator*() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `TreeIterator::operator`（方法）

```cpp
pointer operator->() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `TreeIterator::operator`（方法）

```cpp
TreeIterator& operator++() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `TreeIterator::operator`（方法）

```cpp
TreeIterator operator++(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `TreeIterator::operator`（方法）

```cpp
TreeIterator& operator--() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `TreeIterator::operator`（方法）

```cpp
TreeIterator operator--(int) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `TreeIterator::operator`（方法）

```cpp
bool operator==(const TreeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TreeIterator::operator`（方法）

```cpp
bool operator!=(const TreeIterator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `RedBlackTree`（类型）

```cpp
class RedBlackTree {
```

类型 `RedBlackTree`：职责与用法见下列公开成员。

#### `RedBlackTree::Iterator`（别名）

```cpp
using Iterator = TreeIterator<Value, false>
```

别名 `Iterator`：等价于声明中的目标类型。

#### `RedBlackTree::ConstIterator`（别名）

```cpp
using ConstIterator = TreeIterator<Value, true>
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `RedBlackTree::RedBlackTree`（方法）

```cpp
RedBlackTree() : header() , nodeCount(0) , comparator() , keyExtractor() , nodeAllocator()
```

提供 `RedBlackTree` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::RedBlackTree`（方法）

```cpp
explicit RedBlackTree(const Compare& compare) : header() , nodeCount(0) , comparator(compare) , keyExtractor() , nodeAllocator()
```

提供 `RedBlackTree` 相关的功能；具体语义见实现。

- 参数 `compare`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::RedBlackTree`（方法）

```cpp
RedBlackTree(const RedBlackTree& other) : header() , nodeCount(0) , comparator(other.comparator) , keyExtractor(other.keyExtractor) , nodeAllocator()
```

提供 `RedBlackTree` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::RedBlackTree`（方法）

```cpp
RedBlackTree(RedBlackTree&& other) noexcept : header() , nodeCount(other.nodeCount) , comparator(std::move(other.comparator)) , keyExtractor(std::move(other.keyExtractor)) , nodeAllocator(std::move(other.nodeAllocator))
```

提供 `RedBlackTree` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::operator`（方法）

```cpp
RedBlackTree& operator=(const RedBlackTree& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `RedBlackTree::operator`（方法）

```cpp
RedBlackTree& operator=(RedBlackTree&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `RedBlackTree::~RedBlackTree`（方法）

```cpp
~RedBlackTree()
```

提供 `~RedBlackTree` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::Begin`（方法）

```cpp
Iterator Begin() noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::CBegin`（方法）

```cpp
ConstIterator CBegin() const noexcept
```

提供 `CBegin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::End`（方法）

```cpp
Iterator End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::End`（方法）

```cpp
ConstIterator End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::CEnd`（方法）

```cpp
ConstIterator CEnd() const noexcept
```

提供 `CEnd` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::Find`（方法）

```cpp
Iterator Find(const Key& key)
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RedBlackTree::Find`（方法）

```cpp
ConstIterator Find(const Key& key) const
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RedBlackTree::LowerBound`（方法）

```cpp
Iterator LowerBound(const Key& key)
```

第一个不小于 key 的位置

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RedBlackTree::LowerBound`（方法）

```cpp
ConstIterator LowerBound(const Key& key) const
```

提供 `LowerBound` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::UpperBound`（方法）

```cpp
Iterator UpperBound(const Key& key)
```

第一个大于 key 的位置

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::UpperBound`（方法）

```cpp
ConstIterator UpperBound(const Key& key) const
```

提供 `UpperBound` 相关的功能；具体语义见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::CountKey`（方法）

```cpp
SizeType CountKey(const Key& key) const
```

返回 `CountKey` 表示的计数或容量；空对象返回 0。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::AttachNode`（方法）

```cpp
Iterator AttachNode(Node* newNode, TreeNodeBase* parent, bool insertLeft)
```

把节点挂到 parent 的指定方向并完成插入修复

- 参数 `newNode`：其类型与用途由方法签名决定。
- 参数 `parent`：其类型与用途由方法签名决定。
- 参数 `insertLeft`：其类型与用途由方法签名决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::InsertEqual`（方法）

```cpp
Iterator InsertEqual(const Value& value)
```

插入（允许重复键）：返回新节点迭代器

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::InsertUnique`（方法）

```cpp
Pair<Iterator, bool> InsertUnique(const Value& value)
```

插入（键唯一）：已存在则返回 {已存在节点, false}

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::EmplaceUnique`（方法）

```cpp
Pair<Iterator, bool> EmplaceUnique(Args&&... args)
```

就地构造（键唯一）

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::Erase`（方法）

```cpp
Iterator Erase(Iterator position)
```

删除迭代器所指节点，返回后继

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::EraseKey`（方法）

```cpp
SizeType EraseKey(const Key& key)
```

删除所有键等于 key 的节点，返回删除个数

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::Clear`（方法）

```cpp
void Clear() noexcept
```

清空

- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::Swap`（方法）

```cpp
void Swap(RedBlackTree& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RedBlackTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RedBlackTree::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `RedBlackTree::VerifyIntegrity`（方法）

```cpp
bool VerifyIntegrity() const
```

校验红黑性质（供测试与断言使用；复杂度 O(n)）

- 返回：返回计数、长度或容量；空对象返回 0。
## ASL/Collections/ObjectModel/KeyedCollection.h

#### `KeyedCollection`（类型）

```cpp
class KeyedCollection {
```

类型 `KeyedCollection`：职责与用法见下列公开成员。

#### `KeyedCollection::KeySelector`（别名）

```cpp
using KeySelector = Delegate<TKey(const TItem&)>
```

别名 `KeySelector`：等价于声明中的目标类型。

#### `KeyedCollection::KeyedCollection`（方法）

```cpp
explicit KeyedCollection(KeySelector keySelector) : selector(std::move(keySelector))
```

提供 `KeyedCollection` 相关的功能；具体语义见实现。

- 参数 `keySelector`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeyedCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `KeyedCollection::Items`（方法）

```cpp
const List<TItem>& Items() const noexcept
```

提供 `Items` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeyedCollection::operator`（方法）

```cpp
const TItem& operator[](SizeType position) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `position`：输入参数 `position`。
- 返回：操作结果。
#### `KeyedCollection::operator`（方法）

```cpp
const TItem& operator[](const TKey& key) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `KeyedCollection::Contains`（方法）

```cpp
bool Contains(const TKey& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `KeyedCollection::TryGet`（方法）

```cpp
const TItem* TryGet(const TKey& key) const
```

按键取值；不存在返回 nullptr

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `KeyedCollection::Add`（方法）

```cpp
void Add(const TItem& item)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeyedCollection::TryAdd`（方法）

```cpp
bool TryAdd(const TItem& item)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `item`：单个元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `KeyedCollection::Remove`（方法）

```cpp
bool Remove(const TKey& key)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeyedCollection::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/ObjectModel/ObservableCollection.h

#### `NotifyCollectionChangedAction`（类型）

```cpp
enum class NotifyCollectionChangedAction : UInt8 {
```

类型 `NotifyCollectionChangedAction`：职责与用法见下列公开成员。

#### `Add`（枚举值）

```cpp
Add = 0
```

枚举值 `Add`。

#### `Remove`（枚举值）

```cpp
Remove = 1
```

枚举值 `Remove`。

#### `Replace`（枚举值）

```cpp
Replace = 2
```

枚举值 `Replace`。

#### `Move`（枚举值）

```cpp
Move = 3
```

枚举值 `Move`。

#### `Reset`（枚举值）

```cpp
Reset = 4
```

枚举值 `Reset`。

#### `NotifyCollectionChangedEventArgs`（类型）

```cpp
struct NotifyCollectionChangedEventArgs {
```

类型 `NotifyCollectionChangedEventArgs`：职责与用法见下列公开成员。

#### `NotifyCollectionChangedEventArgs::Action`（字段）

```cpp
NotifyCollectionChangedAction Action
```

保存 `Action` 的状态；类型与取值范围见声明。

#### `NotifyCollectionChangedEventArgs::NewItem`（字段）

```cpp
Optional<T> NewItem
```

保存 `NewItem` 的状态；类型与取值范围见声明。

#### `NotifyCollectionChangedEventArgs::OldItem`（字段）

```cpp
Optional<T> OldItem
```

保存 `OldItem` 的状态；类型与取值范围见声明。

#### `NotifyCollectionChangedEventArgs::NewIndex`（字段）

```cpp
SizeType NewIndex
```

保存 `NewIndex` 的状态；类型与取值范围见声明。

#### `NotifyCollectionChangedEventArgs::OldIndex`（字段）

```cpp
SizeType OldIndex
```

保存 `OldIndex` 的状态；类型与取值范围见声明。

#### `NotifyCollectionChangedEventArgs::NotifyCollectionChangedEventArgs`（方法）

```cpp
NotifyCollectionChangedEventArgs() noexcept : Action(NotifyCollectionChangedAction::Reset) , NewIndex(InvalidIndex) , OldIndex(InvalidIndex)
```

提供 `NotifyCollectionChangedEventArgs` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection`（类型）

```cpp
class ObservableCollection {
```

类型 `ObservableCollection`：职责与用法见下列公开成员。

#### `ObservableCollection::Handler`（别名）

```cpp
using Handler = Delegate<void(const NotifyCollectionChangedEventArgs<T>&)>
```

别名 `Handler`：等价于声明中的目标类型。

#### `ObservableCollection::ObservableCollection`（方法）

```cpp
ObservableCollection()
```

提供 `ObservableCollection` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::ObservableCollection`（方法）

```cpp
explicit ObservableCollection(const List<T>& source) : items(source)
```

提供 `ObservableCollection` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::Subscribe`（方法）

```cpp
void Subscribe(Handler handler)
```

提供 `Subscribe` 相关的功能；具体语义见实现。

- 参数 `handler`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::UnsubscribeAll`（方法）

```cpp
void UnsubscribeAll()
```

提供 `UnsubscribeAll` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::SubscriberCount`（方法）

```cpp
SizeType SubscriberCount() const noexcept
```

提供 `SubscriberCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ObservableCollection::operator`（方法）

```cpp
const T& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ObservableCollection::Items`（方法）

```cpp
const List<T>& Items() const noexcept
```

提供 `Items` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::IndexOf`（方法）

```cpp
SizeType IndexOf(const T& value) const
```

提供 `IndexOf` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ObservableCollection::Add`（方法）

```cpp
void Add(T&& value)
```

右值重载：元素被移动进来（省一次拷贝 + 一次析构）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ObservableCollection::Add`（方法）

```cpp
void Add(const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::Insert`（方法）

```cpp
void Insert(SizeType index, T&& value)
```

右值重载

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::Insert`（方法）

```cpp
void Insert(SizeType index, const T& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::Remove`（方法）

```cpp
bool Remove(const T& value)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

移除 `RemoveAt` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::SetItem`（方法）

```cpp
void SetItem(SizeType index, const T& value)
```

设置 `SetItem` 对应的值；校验与副作用见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::Move`（方法）

```cpp
void Move(SizeType from, SizeType to)
```

提供 `Move` 相关的功能；具体语义见实现。

- 参数 `from`：其类型与用途由方法签名决定。
- 参数 `to`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObservableCollection::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Collections/ObjectModel/ReadOnlyCollection.h

#### `ReadOnlyCollection`（类型）

```cpp
class ReadOnlyCollection {
```

类型 `ReadOnlyCollection`：职责与用法见下列公开成员。

#### `ReadOnlyCollection::ReadOnlyCollection`（方法）

```cpp
ReadOnlyCollection()
```

执行 `ReadOnlyCollection` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyCollection::ReadOnlyCollection`（方法）

```cpp
explicit ReadOnlyCollection(const List<T>& source) : items(source)
```

执行 `ReadOnlyCollection` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyCollection::ReadOnlyCollection`（方法）

```cpp
explicit ReadOnlyCollection(List<T>&& source) : items(std::move(source))
```

执行 `ReadOnlyCollection` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ReadOnlyCollection::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ReadOnlyCollection::operator`（方法）

```cpp
const T& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ReadOnlyCollection::At`（方法）

```cpp
const T& At(SizeType index) const
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyCollection::Contains`（方法）

```cpp
bool Contains(const T& value) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ReadOnlyCollection::IndexOf`（方法）

```cpp
SizeType IndexOf(const T& value) const
```

提供 `IndexOf` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyCollection::Begin`（方法）

```cpp
const T* Begin() const noexcept
```

提供 `Begin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyCollection::End`（方法）

```cpp
const T* End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyCollection::Items`（方法）

```cpp
const List<T>& Items() const noexcept
```

提供 `Items` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyCollection::ToList`（方法）

```cpp
List<T> ToList() const
```

需要可变副本时显式取一份（与 .NET 的 ToList 对应）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AsReadOnly`（方法）

```cpp
ObjectModel::ReadOnlyCollection<T> AsReadOnly( const List<T, Allocator>& source)
```

对应 List<T>.AsReadOnly：把列表包装成只读集合快照。 由于 .NET 的成员方法在 C++ 里会让 List.h 反向依赖 ObjectModel 头， 这里改成同名的自由函数门面（调用 `Collections::AsReadOnly(list)`）。

- 参数 `source`：源列表。
- 类型参数 `T`：元素类型。
- 类型参数 `Allocator`：列表分配器类型。
- 返回：只读集合副本（拷贝语义，源列表后续修改不影响结果）。