# ASL API 参考 · Memory

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 15 |
| 类型 / 别名 | 94 |
| 方法 / 函数 | 448 |
| 字段 | 106 |
| 枚举值 | 0 |
| 符号总数 | 648 |
| 已文档化 | 648 |

## 头文件

- `ASL/Memory/AddressRange.h`
- `ASL/Memory/AlignedBuffer.h`
- `ASL/Memory/AllocationDiagnostics.h`
- `ASL/Memory/Allocator.h`
- `ASL/Memory/ArenaBitsPerfKernels.h`
- `ASL/Memory/BitCast.h`
- `ASL/Memory/BuddyAllocator.h`
- `ASL/Memory/ConcurrentAllocators.h`
- `ASL/Memory/IntrusivePtr.h`
- `ASL/Memory/Memory.h`
- `ASL/Memory/MemoryView.h`
- `ASL/Memory/Pointer.h`
- `ASL/Memory/RawMemory.h`
- `ASL/Memory/SlabPool.h`
- `ASL/Memory/SmallBuffer.h`

## ASL/Memory/AddressRange.h

#### `AddressRange`（类型）

```cpp
struct AddressRange final {
```

半开地址区间 [Start, End)：包含 Start、不包含 End。 端点用 NativeUnsignedInteger 保存，避免对 void* 做指针算术； 长度由减法得到，空区间自然表示为 Start == End。

#### `AddressRange::Start`（字段）

```cpp
NativeUnsignedInteger Start
```

区间首地址（含）。

#### `AddressRange::End`（字段）

```cpp
NativeUnsignedInteger End
```

区间末地址（不含）。可取地址空间上界，因为永不对它做加法。

#### `AddressRange::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

Start == End 即空区间；倒置区间（Start > End）非法，同样按空处理以保证 Length 不回绕。

- 返回：为 true 时不代表任何地址。
#### `AddressRange::Length`（方法）

```cpp
NativeUnsignedInteger Length() const noexcept
```

区间长度 End - Start；半开区间无需 +1，空区间返回 0。

- 返回：字节数。
#### `AddressRange::Contains`（方法）

```cpp
bool Contains(NativeUnsignedInteger address) const noexcept
```

单地址包含判断：Start <= address < End。直接比较端点，不做 Start + Length。

- 参数 `address`：其类型与用途由方法签名决定。
- 返回：地址是否落在本区间内。
#### `AddressRange::Contains`（方法）

```cpp
bool Contains(const AddressRange& other) const noexcept
```

区间包含判断：other 非空且整体落在本区间内。空区间不代表任何地址，按约定返回 false。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：是否完全覆盖 other。
#### `AddressRange::Overlaps`（方法）

```cpp
bool Overlaps(const AddressRange& other) const noexcept
```

交集非空判断：两个非空半开区间重叠当且仅当 Start < other.End 且 other.Start < End；首尾相接不算重叠。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：是否有非空交集。
#### `AddressRange::operator`（方法）

```cpp
bool operator==(const AddressRange& other) const noexcept
```

两个区间相等当且仅当两个端点都相同。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：是否相等。
#### `AddressRangeSet`（类型）

```cpp
class AddressRangeSet final {
```

规范化地址区间集合：内部 List 恒按 Start 升序、互不重叠且不相邻、不含空区间。 所有查询用二分，所有集合运算在这条已规范化序列上做双指针扫描。

#### `AddressRangeSet::AddressRangeSet`（方法）

```cpp
AddressRangeSet() noexcept
```

构造空集合。

#### `AddressRangeSet::AddressRangeSet`（方法）

```cpp
explicit AddressRangeSet(std::initializer_list<AddressRange> ranges)
```

逐个 Add 初始化，因此无序、重叠、相邻、空区间的输入都会被规范化。

- 参数 `ranges`：其类型与用途由方法签名决定。
#### `AddressRangeSet::Add`（方法）

```cpp
void Add(const AddressRange& range)
```

加入一个区间并保持规范化。先用二分找到首个 End >= range.Start 的下标 （此前区间都严格位于左侧且不相邻），再顺序吞掉所有 Start <= 当前合并 End 的区间——这同时覆盖重叠与首尾相接两种情况。

- 参数 `range`：其类型与用途由方法签名决定。
#### `AddressRangeSet::Contains`（方法）

```cpp
bool Contains(NativeUnsignedInteger address) const noexcept
```

单地址包含判断：二分找到首个 End > address 的区间，再验证其 Start <= address。

- 参数 `address`：其类型与用途由方法签名决定。
- 返回：该地址是否被集合覆盖。
#### `AddressRangeSet::Contains`（方法）

```cpp
bool Contains(const AddressRange& range) const noexcept
```

区间包含判断：找到覆盖 range.Start 的那个区间即可——规范化后区间互不相邻， 一个区间不可能跨两个元素，所以只需检查它的 End >= range.End。

- 参数 `range`：其类型与用途由方法签名决定。
- 返回：集合是否覆盖整个 range。
#### `AddressRangeSet::Overlaps`（方法）

```cpp
bool Overlaps(const AddressRange& range) const noexcept
```

相交判断：跳过 End <= range.Start 的区间，剩余首个区间只要 Start < range.End 就有交集。

- 参数 `range`：其类型与用途由方法签名决定。
- 返回：集合是否与 range 有非空交集。
#### `AddressRangeSet::Intersect`（方法）

```cpp
AddressRangeSet Intersect(const AddressRangeSet& other) const
```

交集：双指针取两表当前区间的较大 Start 与较小 End，非空则加入结果；每次推进 End 较小的一方。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：规范化后的交集集合。
#### `AddressRangeSet::Union`（方法）

```cpp
AddressRangeSet Union(const AddressRangeSet& other) const
```

并集：双指针按 Start 归并两表，逐个 Add；Add 会把重叠/相邻的片段合成一段。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：规范化后的并集集合。
#### `AddressRangeSet::Subtract`（方法）

```cpp
AddressRangeSet Subtract(const AddressRangeSet& other) const
```

差集：对本表每个区间，跳过 End <= 当前余段 Start 的裁剪段，依次裁掉重叠 部分并把余段左端点推进到裁剪段 End；剩余片段加入结果。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：规范化后的差集集合。
#### `AddressRangeSet::TotalLength`（方法）

```cpp
NativeUnsignedInteger TotalLength() const noexcept
```

总覆盖长度：规范化后区间互不重叠，直接求和即集合并集的长度。

- 返回：所有区间长度之和。
#### `AddressRangeSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

规范化后的区间个数。

- 返回：元素数。
#### `AddressRangeSet::Ranges`（方法）

```cpp
const Collections::List<AddressRange>& Ranges() const noexcept
```

暴露内部规范化区间表（只读），便于遍历与断言不变量。

- 返回：常量引用。
#### `AddressRangeSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空集合，保留 List 的缓冲区容量。

## ASL/Memory/AlignedBuffer.h

#### `IsValidAlignment`（方法）

```cpp
inline bool IsValidAlignment(SizeType alignment) noexcept
```

判断 alignment 是否为不小于 alignof(void*) 的 2 的幂；alignof(void*) 是 malloc 所能保证的最小自然对齐。

#### `ValidateAlignment`（方法）

```cpp
inline void ValidateAlignment(SizeType alignment)
```

校验 alignment，非法时抛 ArgumentOutOfRangeException（参数名 alignment），避免在热路径里内联异常构造。

#### `FillBytes`（方法）

```cpp
inline void FillBytes(void* destination, SizeType size, Byte fill) noexcept
```

逐字节填充；用显式循环而非 memcpy，使本 header-only 模块无需引入 <cstring>。

#### `CopyBytes`（方法）

```cpp
inline void CopyBytes(void* destination, const void* source, SizeType size) noexcept
```

逐字节深拷贝，使副本与原件完全独立，互不影响。

#### `AlignedBuffer`（类型）

```cpp
class AlignedBuffer final {
```

一段按指定边界对齐的原始字节缓冲，独占所有权。 alignment 默认 64（一条缓存行）：既满足 AVX-512 的 64 字节访存要求， 又让热数据独占缓存行以规避伪共享；DMA 场景可显式传入 128 / 256 / 4096。 分配与释放委托给 AlignedMemory，本类只负责生命周期（RAII）与值语义。

#### `AlignedBuffer::AlignedBuffer`（方法）

```cpp
AlignedBuffer() noexcept
```

构造统一空状态；不分配内存，是移动后/Reset() 后的标准形态。

#### `AlignedBuffer::AlignedBuffer`（方法）

```cpp
explicit AlignedBuffer(SizeType size, SizeType alignment = 64)
```

分配 size 字节并按 alignment 对齐。 size == 0 表示空缓冲，此时不分配；alignment 必须是 2 的幂且不小于 alignof(void*)， 否则无法满足 malloc / aligned-new 的契约，直接抛 ArgumentOutOfRangeException。

- 参数 `size`：字节数；0 表示空。
- 参数 `alignment`：对齐边界，默认 64（缓存行 / AVX-512 宽度）。
#### `AlignedBuffer::AlignedBuffer`（方法）

```cpp
AlignedBuffer(SizeType size, SizeType alignment, Byte fill)
```

分配并逐字节写入初值，便于把缓冲预置成 0x00 / 0xFF 等哨兵模式。

- 参数 `size`：字节数；0 表示空。
- 参数 `alignment`：对齐边界，约束同上。
- 参数 `fill`：按字节填充的值。
#### `AlignedBuffer::~AlignedBuffer`（方法）

```cpp
~AlignedBuffer()
```

析构时自动释放，这正是 RAII 的意义：异常路径也一定配对释放，不会泄漏。

#### `AlignedBuffer::AlignedBuffer`（方法）

```cpp
AlignedBuffer(const AlignedBuffer& other)
```

深拷贝：重新分配同尺寸、同对齐的缓冲并逐字节复制，保留 alignment，副本与原件地址不同。

#### `AlignedBuffer::operator`（方法）

```cpp
AlignedBuffer& operator=(const AlignedBuffer& other)
```

深拷贝赋值，自赋值时直接返回以保证安全。 先在临时内存里完成分配与复制再释放旧缓冲：若分配失败，*this 保持原样（强异常保证）。

#### `AlignedBuffer::AlignedBuffer`（方法）

```cpp
AlignedBuffer(AlignedBuffer&& other) noexcept
```

移动构造：零成本窃取，源对象回到统一空状态（Data=nullptr, Size=0, Alignment=0）。

#### `AlignedBuffer::operator`（方法）

```cpp
AlignedBuffer& operator=(AlignedBuffer&& other) noexcept
```

移动赋值：先释放本对象旧缓冲（避免泄漏），再窃取源对象；自移动安全。

#### `AlignedBuffer::Data`（方法）

```cpp
void* Data() noexcept
```

返回可写首地址；空缓冲返回 nullptr。

#### `AlignedBuffer::Data`（方法）

```cpp
const void* Data() const noexcept
```

返回只读首地址；空缓冲返回 nullptr。

#### `AlignedBuffer::Size`（方法）

```cpp
SizeType Size() const noexcept
```

返回字节数。

#### `AlignedBuffer::Alignment`（方法）

```cpp
SizeType Alignment() const noexcept
```

返回对齐边界（字节）。

#### `AlignedBuffer::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空（没有分配任何字节）。

#### `AlignedBuffer::IsAligned`（方法）

```cpp
bool IsAligned() const noexcept
```

首地址是否真按 Alignment() 对齐；空缓冲没有地址需要校验，约定为 true。

#### `AlignedBuffer::As`（方法）

```cpp
T* As()
```

以 T 视角访问缓冲，便于把对齐内存直接当作 UInt32 / SIMD 类型数组读写。 要求 alignment_ >= alignof(T) 且 size_ 是 sizeof(T) 的整数倍：前者防止未对齐访存， 后者防止尾部的残余字节被误读成完整 T。检查失败抛 ArgumentException。 注意：本函数会抛异常，因此不能声明为 noexcept（否则失败会直接 terminate）。

#### `AlignedBuffer::As`（方法）

```cpp
const T* As() const
```

以 const T 视角只读访问；约束与可写版本一致。

#### `AlignedBuffer::Reset`（方法）

```cpp
void Reset() noexcept
```

释放缓冲并回到统一空状态；之后可再次被赋值 / 交换而继续使用。

#### `AlignedBuffer::Swap`（方法）

```cpp
void Swap(AlignedBuffer& other) noexcept
```

交换全部字段（含 alignment），失败不发生、因此 noexcept。

## ASL/Memory/AllocationDiagnostics.h

#### `AllocationCounters`（类型）

```cpp
struct AllocationCounters {
```

分配统计快照（所有字段都是无符号计数）。

#### `AllocationCounters::AllocationCalls`（字段）

```cpp
UInt64 AllocationCalls
```

成功分配次数。

#### `AllocationCounters::DeallocationCalls`（字段）

```cpp
UInt64 DeallocationCalls
```

释放次数。

#### `AllocationCounters::FailedAllocations`（字段）

```cpp
UInt64 FailedAllocations
```

分配失败次数（底层返回 nullptr）。

#### `AllocationCounters::TotalAllocatedBytes`（字段）

```cpp
UInt64 TotalAllocatedBytes
```

累计成功分配的字节数。

#### `AllocationCounters::CurrentBytes`（字段）

```cpp
UInt64 CurrentBytes
```

当前仍在外面的字节数。

#### `AllocationCounters::PeakBytes`（字段）

```cpp
UInt64 PeakBytes
```

历史峰值字节数。

#### `AllocationCounters::CurrentBlocks`（字段）

```cpp
UInt64 CurrentBlocks
```

当前仍在外面的分配块数。

#### `AllocationCounters::PeakBlocks`（字段）

```cpp
UInt64 PeakBlocks
```

历史峰值块数。

#### `AllocationCounters::IsBalanced`（方法）

```cpp
bool IsBalanced() const noexcept
```

当前是否刚好收支平衡（可能仍有漏释放的字节）。

- 返回：块数与字节数都为 0 时 true。
#### `CountingAllocator`（类型）

```cpp
class CountingAllocator {
```

把分配统计叠加到任意既有分配器之上。

- 类型参数 `T`：元素类型。
- 类型参数 `BaseAllocator`：底层分配器；ValueType 必须等于 T。
#### `CountingAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `CountingAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

重绑定到其它元素类型（连带重绑定底层分配器）。

#### `CountingAllocator::Rebind::Other`（别名）

```cpp
using Other = CountingAllocator<U, RebindAllocator<BaseAllocator, U>>
```

重绑定后的分配器类型。

#### `CountingAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

分配器传播策略。

#### `CountingAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = false
```

分配器传播策略。

#### `CountingAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = false
```

分配器传播策略。

#### `CountingAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = true
```

所有实例共享同一进程级状态。

#### `CountingAllocator::CountingAllocator`（方法）

```cpp
CountingAllocator() noexcept
```

构造包装器（无成员状态）。

#### `CountingAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

转发分配请求并记账。

- 参数 `count`：元素个数。
- 返回：首元素地址；失败返回 nullptr。
#### `CountingAllocator::Deallocate`（方法）

```cpp
void Deallocate(T* ptr, SizeType count) noexcept
```

转发释放请求并记账。

- 参数 `ptr`：元素地址。
- 参数 `count`：元素个数。
#### `CountingAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

单次分配上限。

- 返回：元素个数上限。
#### `CountingAllocator::Snapshot`（方法）

```cpp
static AllocationCounters Snapshot() noexcept
```

读取当前统计快照。

- 返回：快照值。
#### `CountingAllocator::ResetCounters`（方法）

```cpp
static void ResetCounters() noexcept
```

把所有计数清零（不改变已分配的内存）。

## ASL/Memory/Allocator.h

#### `AlignedMemory`（类型）

```cpp
class AlignedMemory {
```

原始对齐内存工具（静态函数集合）

#### `AlignedMemory::Allocate`（方法）

```cpp
static void* Allocate(SizeType bytes, SizeType alignment) noexcept
```

申请 bytes 字节、按 alignment 对齐的原始内存（失败返回 nullptr）

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `alignment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AlignedMemory::Deallocate`（方法）

```cpp
static void Deallocate(void* ptr, SizeType bytes, SizeType alignment) noexcept
```

释放由 AlignedMemory::Allocate 返回的内存

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `alignment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DetectPropagateCopy`（类型）

```cpp
struct DetectPropagateCopy {
```

类型 `DetectPropagateCopy`：职责与用法见下列公开成员。

#### `DetectPropagateCopy::Value`（字段）

```cpp
static constexpr bool Value = A::PropagateOnCopyAssignment
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `DetectPropagateCopy`（类型）

```cpp
struct DetectPropagateCopy<A, false> {
```

类型 `DetectPropagateCopy`：职责与用法见下列公开成员。

#### `DetectPropagateCopy::Value`（字段）

```cpp
static constexpr bool Value = false
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `DetectPropagateMove`（类型）

```cpp
struct DetectPropagateMove {
```

类型 `DetectPropagateMove`：职责与用法见下列公开成员。

#### `DetectPropagateMove::Value`（字段）

```cpp
static constexpr bool Value = A::PropagateOnMoveAssignment
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `DetectPropagateMove`（类型）

```cpp
struct DetectPropagateMove<A, false> {
```

类型 `DetectPropagateMove`：职责与用法见下列公开成员。

#### `DetectPropagateMove::Value`（字段）

```cpp
static constexpr bool Value = true
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `DetectPropagateSwap`（类型）

```cpp
struct DetectPropagateSwap {
```

类型 `DetectPropagateSwap`：职责与用法见下列公开成员。

#### `DetectPropagateSwap::Value`（字段）

```cpp
static constexpr bool Value = A::PropagateOnSwap
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `DetectPropagateSwap`（类型）

```cpp
struct DetectPropagateSwap<A, false> {
```

类型 `DetectPropagateSwap`：职责与用法见下列公开成员。

#### `DetectPropagateSwap::Value`（字段）

```cpp
static constexpr bool Value = true
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `DetectAlwaysEqual`（类型）

```cpp
struct DetectAlwaysEqual {
```

类型 `DetectAlwaysEqual`：职责与用法见下列公开成员。

#### `DetectAlwaysEqual::Value`（字段）

```cpp
static constexpr bool Value = A::IsAlwaysEqual
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `DetectAlwaysEqual`（类型）

```cpp
struct DetectAlwaysEqual<A, false> {
```

类型 `DetectAlwaysEqual`：职责与用法见下列公开成员。

#### `DetectAlwaysEqual::Value`（字段）

```cpp
static constexpr bool Value = false
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `AllocatorTraits`（类型）

```cpp
struct AllocatorTraits {
```

类型 `AllocatorTraits`：职责与用法见下列公开成员。

#### `AllocatorTraits::ValueType`（别名）

```cpp
using ValueType = typename Allocator::ValueType
```

别名 `ValueType`：等价于声明中的目标类型。

#### `AllocatorTraits::Instance`（方法）

```cpp
static Allocator& Instance()
```

提供 `Instance` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::Allocate`（方法）

```cpp
static ValueType* Allocate(SizeType count)
```

分配 count 个元素

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::Deallocate`（方法）

```cpp
static void Deallocate(ValueType* ptr, SizeType count) noexcept
```

释放 count 个元素

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::Construct`（方法）

```cpp
static void Construct(ValueType* ptr, Args&&... args)
```

原地构造

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::Destroy`（方法）

```cpp
static void Destroy(ValueType* ptr) noexcept
```

原地析构

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::MaxSize`（方法）

```cpp
static SizeType MaxSize() noexcept
```

单次可分配的最大元素数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::Allocate`（方法）

```cpp
static ValueType* Allocate(Allocator& alloc, SizeType count)
```

单次分配 count 个元素

- 参数 `alloc`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::Deallocate`（方法）

```cpp
static void Deallocate(Allocator& alloc, ValueType* ptr, SizeType count) noexcept
```

释放 count 个元素

- 参数 `alloc`：其类型与用途由方法签名决定。
- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::Construct`（方法）

```cpp
static void Construct(Allocator& alloc, ValueType* ptr, Args&&... args)
```

原地构造；分配器未自定义时退化为 placement new

- 参数 `alloc`：其类型与用途由方法签名决定。
- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::Destroy`（方法）

```cpp
static void Destroy(Allocator& alloc, ValueType* ptr) noexcept
```

原地析构；分配器未自定义时退化为显式析构调用

- 参数 `alloc`：其类型与用途由方法签名决定。
- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::MaxSize`（方法）

```cpp
static SizeType MaxSize(const Allocator& alloc) noexcept
```

单次可分配的最大元素数

- 参数 `alloc`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AllocatorTraits::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = Implementation::DetectPropagateCopy<Allocator>::Value
```

保存 `PropagateOnCopyAssignment` 的状态；类型与取值范围见声明。

#### `AllocatorTraits::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = Implementation::DetectPropagateMove<Allocator>::Value
```

保存 `PropagateOnMoveAssignment` 的状态；类型与取值范围见声明。

#### `AllocatorTraits::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = Implementation::DetectPropagateSwap<Allocator>::Value
```

保存 `PropagateOnSwap` 的状态；类型与取值范围见声明。

#### `AllocatorTraits::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = Implementation::DetectAlwaysEqual<Allocator>::Value
```

保存 `IsAlwaysEqual` 的状态；类型与取值范围见声明。

#### `RebindAllocator`（别名）

```cpp
using RebindAllocator = typename Allocator::template Rebind<U>::Other
```

分配器重绑定：把 Allocator<T> 变成 Allocator<U>

#### `FreeAllocator`（类型）

```cpp
class FreeAllocator {
```

类型 `FreeAllocator`：职责与用法见下列公开成员。

#### `FreeAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `FreeAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

类型 `Rebind`：职责与用法见下列公开成员。

#### `FreeAllocator::Rebind::Other`（别名）

```cpp
using Other = FreeAllocator<U>
```

别名 `Other`：等价于声明中的目标类型。

#### `FreeAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

保存 `PropagateOnCopyAssignment` 的状态；类型与取值范围见声明。

#### `FreeAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = true
```

保存 `PropagateOnMoveAssignment` 的状态；类型与取值范围见声明。

#### `FreeAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = false
```

保存 `PropagateOnSwap` 的状态；类型与取值范围见声明。

#### `FreeAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = true
```

保存 `IsAlwaysEqual` 的状态；类型与取值范围见声明。

#### `FreeAllocator::FreeAllocator`（方法）

```cpp
FreeAllocator() noexcept
```

提供 `FreeAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FreeAllocator::FreeAllocator`（方法）

```cpp
FreeAllocator(const FreeAllocator<U>&) noexcept
```

构造 `FreeAllocator`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const FreeAllocator<U>&`。
#### `FreeAllocator::~FreeAllocator`（方法）

```cpp
~FreeAllocator() noexcept
```

提供 `~FreeAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FreeAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

提供 `Allocate` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FreeAllocator::Deallocate`（方法）

```cpp
void Deallocate(T* ptr, SizeType count) noexcept
```

提供 `Deallocate` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FreeAllocator::Construct`（方法）

```cpp
void Construct(T* ptr, Args&&... args)
```

提供 `Construct` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FreeAllocator::Destroy`（方法）

```cpp
void Destroy(T* ptr) noexcept
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FreeAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

提供 `MaxSize` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FreeAllocator::operator`（方法）

```cpp
bool operator==(const FreeAllocator<U>&) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const FreeAllocator<U>&`。
- 返回：操作结果。
#### `FreeAllocator::operator`（方法）

```cpp
bool operator!=(const FreeAllocator<U>&) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const FreeAllocator<U>&`。
- 返回：操作结果。
#### `PoolAllocator`（类型）

```cpp
class PoolAllocator {
```

类型 `PoolAllocator`：职责与用法见下列公开成员。

#### `PoolAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `PoolAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

类型 `Rebind`：职责与用法见下列公开成员。

#### `PoolAllocator::Rebind::Other`（别名）

```cpp
using Other = PoolAllocator<U, BlockCount>
```

别名 `Other`：等价于声明中的目标类型。

#### `PoolAllocator::Capacity`（字段）

```cpp
static constexpr SizeType Capacity = BlockCount
```

保存 `Capacity` 的状态；类型与取值范围见声明。

#### `PoolAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

保存 `PropagateOnCopyAssignment` 的状态；类型与取值范围见声明。

#### `PoolAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = true
```

保存 `PropagateOnMoveAssignment` 的状态；类型与取值范围见声明。

#### `PoolAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = true
```

保存 `PropagateOnSwap` 的状态；类型与取值范围见声明。

#### `PoolAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = false
```

保存 `IsAlwaysEqual` 的状态；类型与取值范围见声明。

#### `PoolAllocator::PoolAllocator`（方法）

```cpp
PoolAllocator() : state(CreateState())
```

提供 `PoolAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::PoolAllocator`（方法）

```cpp
PoolAllocator(const PoolAllocator& other) noexcept : state(other.state)
```

提供 `PoolAllocator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::PoolAllocator`（方法）

```cpp
PoolAllocator(PoolAllocator&& other) noexcept : state(other.state)
```

提供 `PoolAllocator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::operator`（方法）

```cpp
PoolAllocator& operator=(const PoolAllocator& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `PoolAllocator::operator`（方法）

```cpp
PoolAllocator& operator=(PoolAllocator&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `PoolAllocator::~PoolAllocator`（方法）

```cpp
~PoolAllocator() noexcept
```

提供 `~PoolAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

提供 `Allocate` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::Deallocate`（方法）

```cpp
void Deallocate(T* ptr, SizeType count) noexcept
```

提供 `Deallocate` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::Construct`（方法）

```cpp
void Construct(T* ptr, Args&&... args)
```

提供 `Construct` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::Destroy`（方法）

```cpp
void Destroy(T* ptr) noexcept
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

池只限制"单节点"的数量；连续块走系统分配，因此上限与通用分配器一致

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::Used`（方法）

```cpp
SizeType Used() const noexcept
```

已使用槽位数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::Available`（方法）

```cpp
SizeType Available() const noexcept
```

剩余可用槽位数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

池是否已耗尽

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PoolAllocator::operator`（方法）

```cpp
bool operator==(const PoolAllocator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `PoolAllocator::operator`（方法）

```cpp
bool operator!=(const PoolAllocator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `GrowingPoolAllocator`（类型）

```cpp
class GrowingPoolAllocator {
```

类型 `GrowingPoolAllocator`：职责与用法见下列公开成员。

#### `GrowingPoolAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `GrowingPoolAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

类型 `Rebind`：职责与用法见下列公开成员。

#### `GrowingPoolAllocator::Rebind::Other`（别名）

```cpp
using Other = GrowingPoolAllocator<U, ChunkElements>
```

别名 `Other`：等价于声明中的目标类型。

#### `GrowingPoolAllocator::ChunkCapacity`（字段）

```cpp
static constexpr SizeType ChunkCapacity = ChunkElements
```

保存 `ChunkCapacity` 的状态；类型与取值范围见声明。

#### `GrowingPoolAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

保存 `PropagateOnCopyAssignment` 的状态；类型与取值范围见声明。

#### `GrowingPoolAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = true
```

保存 `PropagateOnMoveAssignment` 的状态；类型与取值范围见声明。

#### `GrowingPoolAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = true
```

保存 `PropagateOnSwap` 的状态；类型与取值范围见声明。

#### `GrowingPoolAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = false
```

保存 `IsAlwaysEqual` 的状态；类型与取值范围见声明。

#### `GrowingPoolAllocator::GrowingPoolAllocator`（方法）

```cpp
GrowingPoolAllocator() : state(CreateState())
```

提供 `GrowingPoolAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::GrowingPoolAllocator`（方法）

```cpp
GrowingPoolAllocator(const GrowingPoolAllocator& other) noexcept : state(other.state)
```

提供 `GrowingPoolAllocator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::GrowingPoolAllocator`（方法）

```cpp
GrowingPoolAllocator(GrowingPoolAllocator&& other) noexcept : state(other.state)
```

提供 `GrowingPoolAllocator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::operator`（方法）

```cpp
GrowingPoolAllocator& operator=(const GrowingPoolAllocator& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `GrowingPoolAllocator::operator`（方法）

```cpp
GrowingPoolAllocator& operator=(GrowingPoolAllocator&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `GrowingPoolAllocator::~GrowingPoolAllocator`（方法）

```cpp
~GrowingPoolAllocator() noexcept
```

提供 `~GrowingPoolAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

提供 `Allocate` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::Deallocate`（方法）

```cpp
void Deallocate(T* ptr, SizeType count) noexcept
```

提供 `Deallocate` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::Construct`（方法）

```cpp
void Construct(T* ptr, Args&&... args)
```

提供 `Construct` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::Destroy`（方法）

```cpp
void Destroy(T* ptr) noexcept
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

池只限制"单节点"的数量；连续块走系统分配，因此上限与通用分配器一致

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::Used`（方法）

```cpp
SizeType Used() const noexcept
```

提供 `Used` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::ChunkCount`（方法）

```cpp
SizeType ChunkCount() const noexcept
```

提供 `ChunkCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GrowingPoolAllocator::operator`（方法）

```cpp
bool operator==(const GrowingPoolAllocator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `GrowingPoolAllocator::operator`（方法）

```cpp
bool operator!=(const GrowingPoolAllocator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ArenaAllocator`（类型）

```cpp
class ArenaAllocator {
```

类型 `ArenaAllocator`：职责与用法见下列公开成员。

#### `ArenaAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `ArenaAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

类型 `Rebind`：职责与用法见下列公开成员。

#### `ArenaAllocator::Rebind::Other`（别名）

```cpp
using Other = ArenaAllocator<U>
```

别名 `Other`：等价于声明中的目标类型。

#### `ArenaAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

保存 `PropagateOnCopyAssignment` 的状态；类型与取值范围见声明。

#### `ArenaAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = true
```

保存 `PropagateOnMoveAssignment` 的状态；类型与取值范围见声明。

#### `ArenaAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = true
```

保存 `PropagateOnSwap` 的状态；类型与取值范围见声明。

#### `ArenaAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = false
```

保存 `IsAlwaysEqual` 的状态；类型与取值范围见声明。

#### `ArenaAllocator::ArenaAllocator`（方法）

```cpp
explicit ArenaAllocator(SizeType chunkElements = DefaultChunkElements) : state(CreateState(chunkElements)) , bumpPointer(nullptr) , bumpEnd(nullptr)
```

提供 `ArenaAllocator` 相关的功能；具体语义见实现。

- 参数 `chunkElements`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::ArenaAllocator`（方法）

```cpp
ArenaAllocator(const ArenaAllocator& other) noexcept : state(other.state) , bumpPointer(other.bumpPointer) , bumpEnd(other.bumpEnd)
```

提供 `ArenaAllocator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::ArenaAllocator`（方法）

```cpp
ArenaAllocator(ArenaAllocator&& other) noexcept : state(other.state) , bumpPointer(other.bumpPointer) , bumpEnd(other.bumpEnd)
```

提供 `ArenaAllocator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::operator`（方法）

```cpp
ArenaAllocator& operator=(const ArenaAllocator& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ArenaAllocator::operator`（方法）

```cpp
ArenaAllocator& operator=(ArenaAllocator&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ArenaAllocator::~ArenaAllocator`（方法）

```cpp
~ArenaAllocator() noexcept
```

提供 `~ArenaAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

提供 `Allocate` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::Deallocate`（方法）

```cpp
void Deallocate(T*, SizeType) noexcept
```

函数 `Deallocate`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `T*`。
- 参数 `SizeType`：输入参数 `SizeType`。
- 返回：操作结果。
#### `ArenaAllocator::Construct`（方法）

```cpp
void Construct(T* ptr, Args&&... args)
```

提供 `Construct` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::Destroy`（方法）

```cpp
void Destroy(T* ptr) noexcept
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

提供 `MaxSize` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::Clear`（方法）

```cpp
void Clear() noexcept
```

重置分配器：保留第一块内存，bump 指针回到起点（所有既有对象失效）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::UsedBytes`（方法）

```cpp
SizeType UsedBytes() const noexcept
```

已分配字节数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::ReservedBytes`（方法）

```cpp
SizeType ReservedBytes() const noexcept
```

向系统申请的字节总数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::ChunkCount`（方法）

```cpp
SizeType ChunkCount() const noexcept
```

提供 `ChunkCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArenaAllocator::operator`（方法）

```cpp
bool operator==(const ArenaAllocator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ArenaAllocator::operator`（方法）

```cpp
bool operator!=(const ArenaAllocator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `StackAllocator`（类型）

```cpp
class StackAllocator {
```

类型 `StackAllocator`：职责与用法见下列公开成员。

#### `StackAllocator::SavePoint`（类型）

```cpp
struct SavePoint {
```

分配快照：记录分配器在某一时刻的水位

#### `StackAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `StackAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

类型 `Rebind`：职责与用法见下列公开成员。

#### `StackAllocator::Rebind::Other`（别名）

```cpp
using Other = StackAllocator<U, BufferElements>
```

别名 `Other`：等价于声明中的目标类型。

#### `StackAllocator::Capacity`（字段）

```cpp
static constexpr SizeType Capacity = BufferElements
```

保存 `Capacity` 的状态；类型与取值范围见声明。

#### `StackAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

保存 `PropagateOnCopyAssignment` 的状态；类型与取值范围见声明。

#### `StackAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = true
```

保存 `PropagateOnMoveAssignment` 的状态；类型与取值范围见声明。

#### `StackAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = true
```

保存 `PropagateOnSwap` 的状态；类型与取值范围见声明。

#### `StackAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = false
```

保存 `IsAlwaysEqual` 的状态；类型与取值范围见声明。

#### `StackAllocator::StackAllocator`（方法）

```cpp
StackAllocator() : state(CreateState())
```

提供 `StackAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::StackAllocator`（方法）

```cpp
StackAllocator(const StackAllocator& other) noexcept : state(other.state)
```

提供 `StackAllocator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::StackAllocator`（方法）

```cpp
StackAllocator(StackAllocator&& other) noexcept : state(other.state)
```

提供 `StackAllocator` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::operator`（方法）

```cpp
StackAllocator& operator=(const StackAllocator& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `StackAllocator::operator`（方法）

```cpp
StackAllocator& operator=(StackAllocator&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `StackAllocator::~StackAllocator`（方法）

```cpp
~StackAllocator() noexcept
```

提供 `~StackAllocator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

提供 `Allocate` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::Deallocate`（方法）

```cpp
void Deallocate(T*, SizeType) noexcept
```

函数 `Deallocate`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `T*`。
- 参数 `SizeType`：输入参数 `SizeType`。
- 返回：操作结果。
#### `StackAllocator::Construct`（方法）

```cpp
void Construct(T* ptr, Args&&... args)
```

提供 `Construct` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::Destroy`（方法）

```cpp
void Destroy(T* ptr) noexcept
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

提供 `MaxSize` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::GetSavePoint`（方法）

```cpp
SavePoint GetSavePoint() const noexcept
```

保存当前水位

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::Restore`（方法）

```cpp
void Restore(const SavePoint& point) noexcept
```

回滚到某一水位（此前分配的所有对象一并失效）

- 参数 `point`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::Reset`（方法）

```cpp
void Reset() noexcept
```

清空整个栈

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::UsedBytes`（方法）

```cpp
SizeType UsedBytes() const noexcept
```

提供 `UsedBytes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::UsedElements`（方法）

```cpp
SizeType UsedElements() const noexcept
```

提供 `UsedElements` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::AvailableElements`（方法）

```cpp
SizeType AvailableElements() const noexcept
```

提供 `AvailableElements` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StackAllocator::operator`（方法）

```cpp
bool operator==(const StackAllocator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `StackAllocator::operator`（方法）

```cpp
bool operator!=(const StackAllocator& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DefaultAllocator`（别名）

```cpp
using DefaultAllocator = FreeAllocator<T>
```

容器默认使用的分配器

#### `ArrayOwner`（类型）

```cpp
class ArrayOwner {
```

类型 `ArrayOwner`：职责与用法见下列公开成员。

#### `ArrayOwner::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `ArrayOwner::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `ArrayOwner::ArrayOwner`（方法）

```cpp
ArrayOwner() noexcept
```

提供 `ArrayOwner` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayOwner::ArrayOwner`（方法）

```cpp
explicit ArrayOwner(SizeType count) : data(Traits::Allocate(count)) , length(data == nullptr ? 0 : count)
```

申请 count 个元素；失败时 Data() 为 nullptr（不抛异常）

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayOwner::~ArrayOwner`（方法）

```cpp
~ArrayOwner()
```

提供 `~ArrayOwner` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayOwner::ArrayOwner`（方法）

```cpp
ArrayOwner(const ArrayOwner&)
```

构造 `ArrayOwner`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ArrayOwner&`。
#### `ArrayOwner::operator`（方法）

```cpp
ArrayOwner& operator=(const ArrayOwner&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ArrayOwner::ArrayOwner`（方法）

```cpp
ArrayOwner(ArrayOwner&& other) noexcept : data(other.data) , length(other.length)
```

提供 `ArrayOwner` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayOwner::operator`（方法）

```cpp
ArrayOwner& operator=(ArrayOwner&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ArrayOwner::Data`（方法）

```cpp
T* Data() const noexcept
```

提供 `Data` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayOwner::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ArrayOwner::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ArrayOwner::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayOwner::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ArrayOwner::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ArrayOwner::Release`（方法）

```cpp
T* Release() noexcept
```

放弃所有权（调用方负责按同一分配器释放）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayOwner::Reset`（方法）

```cpp
void Reset(SizeType count = 0)
```

释放当前内存；count > 0 时同时申请一块新内存

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Memory/ArenaBitsPerfKernels.h

#### `ArenaBitsPerfKernels`（类型）

```cpp
class ArenaBitsPerfKernels final {
```

内存块位图与哈希内核。

#### `ArenaBitsPerfKernels::ArenaBitsPerfKernels`（方法）

```cpp
ArenaBitsPerfKernels()
```

静态类，禁止实例化。

#### `ArenaBitsPerfKernels::ArenaBitsPerfKernelsPopCountWords`（方法）

```cpp
static SizeType ArenaBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `ArenaBitsPerfKernels::ArenaBitsPerfKernelsTrailingZeros64`（方法）

```cpp
static int ArenaBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `ArenaBitsPerfKernels::ArenaBitsPerfKernelsHash64`（方法）

```cpp
static UInt64 ArenaBitsPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Memory/BitCast.h

#### `BitCast`（类型）

```cpp
class BitCast final {
```

合法的对象表示重解释工具：用 std::memcpy 代替 reinterpret_cast， 规避严格别名、未对齐访问与对象表示丢失三类 UB / 陷阱。

- 说明：为什么不用 reinterpret_cast： 1. 严格别名：把 U* 强转为 T* 再解引用，是用 T 的左值访问 U 对象， 违反 [basic.lval]；优化器可据此做非法假设。memcpy 是标准允许的对象表示复制。 2. 对齐：强转后的地址可能不满足 alignof(T)，解引用在严格平台上是 UB； memcpy 按字节访问，无对齐要求。 3. 对象表示：memcpy 原样复制全部 sizeof(T) 字节，保留 NaN payload、-0.0、 padding 等位级信息；数值转换（static_cast）改变值语义，无法做位型互转。 字节序：ToBytes / TryFromBytes 产出 / 消费的是宿主字节序的原始字节， 不做字节交换；需要固定网络序时请配合 Endianness 手工转换。
#### `BitCast::From`（方法）

```cpp
static To From(const Source& value) noexcept
```

同大小的两个类型之间重解释：按字节把 value 的对象表示复制为 To。

- 参数 `value`：源对象。
- 类型参数 `To`：目标类型：必须与源类型大小相同且可平凡复制。
- 类型参数 `Source`：源类型（由实参推导）：必须与 To 大小相同且可平凡复制。
- 返回：按位重解释后的 To 值；NaN payload / -0.0 等位级信息原样保留。
- 说明：sizeof 不等或任一类型非 trivially copyable 时，static_assert 在编译期失败。 形参名用 Source 而非 From，是为了避免与成员函数 From 同名而触发 编译器的 -Wmicrosoft-template-shadow 警告；公开 API 名仍为 From。
#### `BitCast::sizeof`（方法）

```cpp
static std::array<Byte, sizeof(T)> ToBytes(const T& value) noexcept
```

把对象的完整对象表示导出为字节数组（宿主字节序）。

- 参数 `value`：源对象。
- 类型参数 `T`：必须是 trivially copyable。
- 返回：长度恰为 sizeof(T) 的字节数组，逐字节对应 value 的对象表示。
- 说明：用 memcpy 而非 reinterpret_cast：虽然通过字符类型（Byte）访问对象是别名规则 允许的特例，但强转指针的对齐与对象表示边界仍需谨慎；memcpy 是标准明确安全的 复制路径，不做字节交换，也不产生未对齐访问。 字节序：导出的是宿主字节序（native endian），小端机上低位字节在前； 若要跨平台 / 网络传输，请自行使用 Endianness 做字节序转换。
#### `BitCast::TryFromBytes`（方法）

```cpp
static bool TryFromBytes(const Byte* bytes, SizeType length, T& result) noexcept
```

从字节数组还原对象；长度不符或指针为空时返回 false，且不改写 result。

- 参数 `bytes`：宿主字节序的字节缓冲区，可为 nullptr（此时返回 false）。
- 参数 `length`：缓冲区字节数，必须恰为 sizeof(T)。
- 参数 `result`：成功时写入还原结果；失败时保持原值。
- 类型参数 `T`：必须是 trivially copyable。
- 返回：bytes 非空且 length 恰为 sizeof(T) 时返回 true，否则 false。
- 说明：用 memcpy 而非 reinterpret_cast：源缓冲区可能未对齐到 T， 强转后解引用会触发未对齐 UB，同时规避严格别名问题。 字节序与 ToBytes 一致：按宿主字节序解释，不做字节交换。
#### `BitCast::FloatToBits`（方法）

```cpp
static UInt32 FloatToBits(Float32 value) noexcept
```

IEEE 754 位型：把 float 的对象表示原样解释为 UInt32。

- 返回：与 value 位型完全一致的 UInt32。
- 说明：等价于 BitCast::From<UInt32>(value)，保留 -0.0 / NaN payload 等全部位信息。 依赖 Float32 为 32 位 IEEE 754、UInt32 为 32 位无符号整数；现代 MSVC / Clang / GCC 目标均成立。
#### `BitCast::BitsToFloat`（方法）

```cpp
static Float32 BitsToFloat(UInt32 bits) noexcept
```

IEEE 754 位型：把 UInt32 的对象表示原样解释为 float。

- 参数 `bits`：32 位 IEEE 754 位型（含 NaN / Inf）。
- 返回：按位重解释得到的 Float32。
- 说明：不做任何数值校验或规范化；NaN payload 与符号位原样保留。
#### `BitCast::DoubleToBits`（方法）

```cpp
static UInt64 DoubleToBits(Float64 value) noexcept
```

IEEE 754 位型：把 double 的对象表示原样解释为 UInt64。

- 返回：与 value 位型完全一致的 UInt64。
- 说明：等价于 BitCast::From<UInt64>(value)，保留 -0.0 / NaN payload 等全部位信息。 依赖 Float64 为 64 位 IEEE 754、UInt64 为 64 位无符号整数。
#### `BitCast::BitsToDouble`（方法）

```cpp
static Float64 BitsToDouble(UInt64 bits) noexcept
```

IEEE 754 位型：把 UInt64 的对象表示原样解释为 double。

- 参数 `bits`：64 位 IEEE 754 位型（含 NaN / Inf）。
- 返回：按位重解释得到的 Float64。
- 说明：不做任何数值校验或规范化；NaN payload 与符号位原样保留。
## ASL/Memory/BuddyAllocator.h

#### `BlockHeader`（类型）

```cpp
struct BlockHeader final {
```

块头：阶数、魔数、申请字节数。

#### `BlockHeader::Order`（字段）

```cpp
UInt32 Order
```

字段 `Order`：保存所属类型的状态。

#### `BlockHeader::Magic`（字段）

```cpp
UInt32 Magic
```

字段 `Magic`：保存所属类型的状态。

#### `BlockHeader::Requested`（字段）

```cpp
UInt64 Requested
```

字段 `Requested`：保存所属类型的状态。

#### `BlockMagic`（字段）

```cpp
inline constexpr UInt32 BlockMagic = 0x58434C42u
```

块头魔数（"ASLB"），用于识别外来/重复释放的指针。

#### `alignas`（类型）

```cpp
struct alignas(16) StorageUnit final
```

16 字节对齐的存储单元，保证池基址满足 max_align_t。

#### `alignas::Words`（字段）

```cpp
UInt64 Words[2] = {0, 0}
```

字段 `Words`：保存所属类型的状态。

#### `IsPowerOfTwo`（方法）

```cpp
inline bool IsPowerOfTwo(SizeType value) noexcept
```

判断 value 是否为 2 的幂。

#### `BuddyAllocator`（类型）

```cpp
class BuddyAllocator final {
```

固定容量伙伴系统分配器。

#### `BuddyAllocator::sizeof`（方法）

```cpp
static constexpr SizeType HeaderSize = sizeof(BuddyDetail::BlockHeader)
```

块头大小（字节）。

#### `BuddyAllocator::BuddyAllocator`（方法）

```cpp
BuddyAllocator()
```

构造 `BuddyAllocator`：按参数初始化实例。

#### `BuddyAllocator::BuddyAllocator`（方法）

```cpp
explicit BuddyAllocator(SizeType capacityBytes, SizeType minimumBlockBytes = 64)
```

构造并按容量初始化；参数非法时对象进入无效状态。

#### `BuddyAllocator::BuddyAllocator`（方法）

```cpp
BuddyAllocator(const BuddyAllocator&)
```

构造 `BuddyAllocator`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BuddyAllocator&`。
#### `BuddyAllocator::operator`（方法）

```cpp
BuddyAllocator& operator=(const BuddyAllocator&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const BuddyAllocator&`。
- 返回：操作结果。
#### `BuddyAllocator::BuddyAllocator`（方法）

```cpp
BuddyAllocator(BuddyAllocator&&)
```

构造 `BuddyAllocator`：按参数初始化实例。

- 参数 `arg1`：输入参数 `BuddyAllocator&&`。
#### `BuddyAllocator::operator`（方法）

```cpp
BuddyAllocator& operator=(BuddyAllocator&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `BuddyAllocator&&`。
- 返回：操作结果。
#### `BuddyAllocator::Initialize`（方法）

```cpp
bool Initialize(SizeType capacityBytes, SizeType minimumBlockBytes = 64)
```

初始化池。capacityBytes 向上取整到 2 的幂个最小块； minimumBlockBytes 必须是 ≥ 32 的 2 的幂。

- 返回：成功返回 true；失败时对象保持无效。
#### `BuddyAllocator::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

对象是否处于可用状态。

#### `BuddyAllocator::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

实际容量（字节），已向上取整到 2 的幂个最小块。

#### `BuddyAllocator::MinimumBlock`（方法）

```cpp
SizeType MinimumBlock() const noexcept
```

最小块大小（字节）。

#### `BuddyAllocator::MaxOrder`（方法）

```cpp
SizeType MaxOrder() const noexcept
```

最大阶数；容量 = MinimumBlock() << MaxOrder()。

#### `BuddyAllocator::AllocatedBytes`（方法）

```cpp
SizeType AllocatedBytes() const noexcept
```

已分配块占用的字节数（含块头与内部碎片）。

#### `BuddyAllocator::RequestedBytes`（方法）

```cpp
SizeType RequestedBytes() const noexcept
```

调用方申请字节数之和。

#### `BuddyAllocator::AllocationCount`（方法）

```cpp
SizeType AllocationCount() const noexcept
```

当前未释放的分配次数。

#### `BuddyAllocator::PeakAllocatedBytes`（方法）

```cpp
SizeType PeakAllocatedBytes() const noexcept
```

历史峰值（按块占用字节计）。

#### `BuddyAllocator::FreeBytes`（方法）

```cpp
SizeType FreeBytes() const noexcept
```

空闲字节数。

#### `BuddyAllocator::Allocate`（方法）

```cpp
void* Allocate(SizeType bytes) noexcept
```

分配至少 bytes 字节，返回 16 字节对齐的用户指针；失败返回 nullptr。 bytes 为 0 视为失败（与 new 的语义不同，避免返回不可释放的指针）。

#### `BuddyAllocator::Deallocate`（方法）

```cpp
bool Deallocate(void* pointer) noexcept
```

归还 Allocate 返回的指针。非法指针、重复释放返回 false， 且不改变池状态。

#### `BuddyAllocator::Reset`（方法）

```cpp
void Reset() noexcept
```

归还全部块（不释放底层存储），统计清零。

#### `BuddyAllocator::Owns`（方法）

```cpp
bool Owns(const void* pointer) const noexcept
```

指针是否落在本池的用户区内（不校验是否已分配）。

#### `BuddyAllocator::LargestFreeBlock`（方法）

```cpp
SizeType LargestFreeBlock() const noexcept
```

最大的空闲块字节数；池满时为 0。

#### `BuddyAllocator::Validate`（方法）

```cpp
bool Validate() const
```

一致性检查：空闲块对齐、不越界、互不重叠，且 已用字节 + 空闲字节 == 容量。O(F log F)，F 为空闲块数。

## ASL/Memory/ConcurrentAllocators.h

#### `FreeNode`（类型）

```cpp
struct FreeNode {
```

空闲槽链表节点；占用槽的前 sizeof(FreeNode) 字节被复用。

#### `FreeNode::next`（字段）

```cpp
FreeNode* next
```

下一个空闲槽。

#### `BlockHeader`（类型）

```cpp
struct BlockHeader {
```

底层大块的头（挂在全局状态上用于统一释放 / 统计）。

#### `BlockHeader::next`（字段）

```cpp
BlockHeader* next
```

下一个大块。

#### `BlockHeader::byteSize`（字段）

```cpp
SizeType byteSize
```

本块向系统申请的字节数。

#### `BlockHeader::alignment`（字段）

```cpp
SizeType alignment
```

本块申请时使用的对齐。

#### `LinkSlots`（方法）

```cpp
inline FreeNode* LinkSlots(unsigned char* base, SizeType count, SizeType stride) noexcept
```

把若干地址串成 LIFO 空闲链表，返回链表头。

- 参数 `base`：首槽地址。
- 参数 `count`：槽数。
- 参数 `stride`：槽跨距（字节）。
- 返回：链表头。
#### `SpliceList`（方法）

```cpp
inline void SpliceList(FreeNode*& globalHead, FreeNode* localHead) noexcept
```

把一条本地链表整体挂到全局链表（避免逐节点加锁）。

- 参数 `globalHead`：全局链表头指针。
- 参数 `localHead`：本地链表头。
- 返回：本地链表的尾节点（挂接后不用再遍历）。
#### `ThreadLocalPoolAllocator`（类型）

```cpp
class ThreadLocalPoolAllocator {
```

线程本地缓存池：热路径零锁、零系统调用，按批补充槽位。

- 类型参数 `T`：元素类型（池按单节点优化）。
- 类型参数 `BatchSlots`：每次向全局/系统补充的槽数。
#### `ThreadLocalPoolAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `ThreadLocalPoolAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

重绑定到其它元素类型。

#### `ThreadLocalPoolAllocator::Rebind::Other`（别名）

```cpp
using Other = ThreadLocalPoolAllocator<U, BatchSlots>
```

重绑定后的分配器类型。

#### `ThreadLocalPoolAllocator::BatchSize`（字段）

```cpp
static constexpr SizeType BatchSize = BatchSlots
```

每批补充的槽数。

#### `ThreadLocalPoolAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

分配器传播策略：全局状态，所有实例等价。

#### `ThreadLocalPoolAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = false
```

分配器传播策略：移动赋值不传播。

#### `ThreadLocalPoolAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = false
```

分配器传播策略：交换不传播。

#### `ThreadLocalPoolAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = true
```

所有实例共享同一进程级状态。

#### `ThreadLocalPoolAllocator::ThreadLocalPoolAllocator`（方法）

```cpp
ThreadLocalPoolAllocator() noexcept
```

构造分配器（无成员状态）。

#### `ThreadLocalPoolAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

申请 count 个元素；单元素走无锁 TLS 池。

- 参数 `count`：元素个数。
- 返回：首元素地址；失败返回 nullptr。
#### `ThreadLocalPoolAllocator::Deallocate`（方法）

```cpp
void Deallocate(T* ptr, SizeType count) noexcept
```

释放 count 个元素；单元素无锁归还本线程缓存。

- 参数 `ptr`：元素地址。
- 参数 `count`：元素个数。
#### `ThreadLocalPoolAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

单次分配上限。

- 返回：元素个数上限。
#### `ThreadLocalPoolAllocator::BlockCount`（方法）

```cpp
static SizeType BlockCount() noexcept
```

已申请的底层块数（诊断用）。

- 返回：块数。
#### `ThreadLocalPoolAllocator::ReleaseAll`（方法）

```cpp
static void ReleaseAll() noexcept
```

清空共享链表并释放全部底层块；必须先结束所有并发访问。

#### `ShardedPoolAllocator`（类型）

```cpp
class ShardedPoolAllocator {
```

分片锁池：每个槽头记录归属分片，任意线程都可安全释放。

- 类型参数 `T`：元素类型。
- 类型参数 `ShardCount`：分片数（2 的幂附近即可）。
- 类型参数 `BatchSlots`：分片每次补充的槽数。
#### `ShardedPoolAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `ShardedPoolAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

重绑定到其它元素类型。

#### `ShardedPoolAllocator::Rebind::Other`（别名）

```cpp
using Other = ShardedPoolAllocator<U, ShardCount, BatchSlots>
```

重绑定后的分配器类型。

#### `ShardedPoolAllocator::ShardTotal`（字段）

```cpp
static constexpr SizeType ShardTotal = ShardCount
```

分片数。

#### `ShardedPoolAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

分配器传播策略。

#### `ShardedPoolAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = false
```

分配器传播策略。

#### `ShardedPoolAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = false
```

分配器传播策略。

#### `ShardedPoolAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = true
```

所有实例共享同一进程级状态。

#### `ShardedPoolAllocator::ShardedPoolAllocator`（方法）

```cpp
ShardedPoolAllocator() noexcept
```

构造分配器（无成员状态）。

#### `ShardedPoolAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

申请 count 个元素；单元素走分片池。

- 参数 `count`：元素个数。
- 返回：首元素地址；失败返回 nullptr。
#### `ShardedPoolAllocator::Deallocate`（方法）

```cpp
void Deallocate(T* ptr, SizeType count) noexcept
```

释放 count 个元素；按槽头反查分片，跨线程也安全。

- 参数 `ptr`：元素地址。
- 参数 `count`：元素个数。
#### `ShardedPoolAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

单次分配上限。

- 返回：元素个数上限。
#### `ShardedPoolAllocator::BlockCount`（方法）

```cpp
static SizeType BlockCount() noexcept
```

已申请的底层块数（诊断用）。

- 返回：块数。
#### `ShardedPoolAllocator::ReleaseAll`（方法）

```cpp
static void ReleaseAll() noexcept
```

释放全部底层块；必须先结束所有并发访问。

#### `ConcurrentBumpAllocator`（类型）

```cpp
class ConcurrentBumpAllocator {
```

并发单调分配竞技场：快路径一次原子加法，不回收单个槽。

- 类型参数 `T`：元素类型。
- 类型参数 `BlockSlots`：每个底层块容纳的槽数。
#### `ConcurrentBumpAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `ConcurrentBumpAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

重绑定到其它元素类型。

#### `ConcurrentBumpAllocator::Rebind::Other`（别名）

```cpp
using Other = ConcurrentBumpAllocator<U, BlockSlots>
```

重绑定后的分配器类型。

#### `ConcurrentBumpAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

分配器传播策略。

#### `ConcurrentBumpAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = false
```

分配器传播策略。

#### `ConcurrentBumpAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = false
```

分配器传播策略。

#### `ConcurrentBumpAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = true
```

所有实例共享同一进程级状态。

#### `ConcurrentBumpAllocator::ConcurrentBumpAllocator`（方法）

```cpp
ConcurrentBumpAllocator() noexcept
```

构造分配器（无成员状态）。

#### `ConcurrentBumpAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

申请 count 个元素；单元素走原子 bump。

- 参数 `count`：元素个数。
- 返回：首元素地址；失败返回 nullptr。
#### `ConcurrentBumpAllocator::Deallocate`（方法）

```cpp
void Deallocate(T* ptr, SizeType count) noexcept
```

单元素释放是空操作（arena 语义）；多元素走系统释放。

- 参数 `ptr`：元素地址。
- 参数 `count`：元素个数。
#### `ConcurrentBumpAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

单次分配上限。

- 返回：元素个数上限。
#### `ConcurrentBumpAllocator::AllocatedSlots`（方法）

```cpp
static SizeType AllocatedSlots() noexcept
```

已分配的槽总数（含未释放的）。

- 返回：槽数。
#### `ConcurrentBumpAllocator::BlockCount`（方法）

```cpp
static SizeType BlockCount() noexcept
```

已申请的底层块数。

- 返回：块数。
#### `ConcurrentBumpAllocator::Reset`（方法）

```cpp
static void Reset() noexcept
```

一次性归还全部块并把游标归零；必须无并发访问。

#### `SynchronizedAllocator`（类型）

```cpp
class SynchronizedAllocator {
```

线程安全包装器：把 Allocator.h 里任意单线程分配器变成可并发使用。

- 类型参数 `T`：元素类型。
- 类型参数 `BaseAllocator`：被包装的分配器类型，ValueType 必须等于 T。
#### `SynchronizedAllocator::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `SynchronizedAllocator::Rebind`（类型）

```cpp
struct Rebind {
```

重绑定到其它元素类型（连带重绑定底层分配器）。

#### `SynchronizedAllocator::Rebind::Other`（别名）

```cpp
using Other = SynchronizedAllocator<U, RebindAllocator<BaseAllocator, U>>
```

重绑定后的分配器类型。

#### `SynchronizedAllocator::PropagateOnCopyAssignment`（字段）

```cpp
static constexpr bool PropagateOnCopyAssignment = false
```

分配器传播策略。

#### `SynchronizedAllocator::PropagateOnMoveAssignment`（字段）

```cpp
static constexpr bool PropagateOnMoveAssignment = false
```

分配器传播策略。

#### `SynchronizedAllocator::PropagateOnSwap`（字段）

```cpp
static constexpr bool PropagateOnSwap = false
```

分配器传播策略。

#### `SynchronizedAllocator::IsAlwaysEqual`（字段）

```cpp
static constexpr bool IsAlwaysEqual = true
```

所有实例共享同一进程级状态。

#### `SynchronizedAllocator::SynchronizedAllocator`（方法）

```cpp
SynchronizedAllocator() noexcept
```

构造包装器（无成员状态）。

#### `SynchronizedAllocator::Allocate`（方法）

```cpp
T* Allocate(SizeType count)
```

加锁后转发分配请求。

- 参数 `count`：元素个数。
- 返回：首元素地址。
#### `SynchronizedAllocator::Deallocate`（方法）

```cpp
void Deallocate(T* ptr, SizeType count) noexcept
```

加锁后转发释放请求。

- 参数 `ptr`：元素地址。
- 参数 `count`：元素个数。
#### `SynchronizedAllocator::MaxSize`（方法）

```cpp
SizeType MaxSize() const noexcept
```

单次分配上限。

- 返回：元素个数上限。
## ASL/Memory/IntrusivePtr.h

#### `IntrusiveRefCounted`（类型）

```cpp
class IntrusiveRefCounted {
```

侵入式引用计数基类；继承它的堆对象可由 `IntrusivePtr` 管理。

- 说明：初始计数为 1，代表构造者持有的那一份。用 `new T` 创建后立即交给 `IntrusivePtr<T>`（它不再重复 AddRef）；若先持有裸指针再构造 多个智能指针，每个构造都会 AddRef。
#### `IntrusiveRefCounted::IntrusiveRefCounted`（方法）

```cpp
IntrusiveRefCounted(const IntrusiveRefCounted&)
```

构造 `IntrusiveRefCounted`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const IntrusiveRefCounted&`。
#### `IntrusiveRefCounted::operator`（方法）

```cpp
IntrusiveRefCounted& operator=(const IntrusiveRefCounted&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const IntrusiveRefCounted&`。
- 返回：操作结果。
#### `IntrusiveRefCounted::AddRef`（方法）

```cpp
UInt32 AddRef() noexcept
```

增加引用计数。

- 返回：增加后的计数。
#### `IntrusiveRefCounted::Release`（方法）

```cpp
UInt32 Release() noexcept
```

减少引用计数，归零时删除自身。

- 返回：减少后的计数。
#### `IntrusiveRefCounted::UseCount`（方法）

```cpp
UInt32 UseCount() const noexcept
```

读取当前引用计数。

- 返回：当前计数；对象已销毁时调用是未定义行为。
#### `IntrusiveRefCounted::TryAddRef`（方法）

```cpp
bool TryAddRef() noexcept
```

尝试从已有引用再取一份（仅当计数非零）。

- 返回：成功返回 true 且计数加一。
- 说明：本类没有独立的弱引用控制块：计数非零意味着对象仍活着，此时 从裸指针提升是安全的；调用方必须保证裸指针本身不是悬垂指针。
#### `IntrusivePtr`（类型）

```cpp
class IntrusivePtr final {
```

持有 `IntrusiveRefCounted` 派生对象的智能指针。

- 类型参数 `T`：对象类型，必须继承自 `IntrusiveRefCounted`。
#### `IntrusivePtr::IntrusivePtr`（方法）

```cpp
IntrusivePtr() noexcept
```

构造空指针。

#### `IntrusivePtr::IntrusivePtr`（方法）

```cpp
explicit IntrusivePtr(T* pointer) noexcept : pointer_(pointer)
```

从裸指针构造并增加一份引用。

- 参数 `pointer`：对象指针，可为 nullptr。
- 说明：这里会 AddRef：因为对象构造时已自带一份计数，裸指针通常还被调用方 持有。若要把构造者那份转移给智能指针，请用 `Adopt`。
#### `IntrusivePtr::Adopt`（方法）

```cpp
static IntrusivePtr Adopt(T* pointer) noexcept
```

接管裸指针已有的那一份引用，不增加计数。

- 参数 `pointer`：对象指针。
- 返回：接管后的智能指针。
#### `IntrusivePtr::IntrusivePtr`（方法）

```cpp
IntrusivePtr(const IntrusivePtr& other) noexcept : pointer_(other.pointer_)
```

拷贝构造，增加引用。

#### `IntrusivePtr::IntrusivePtr`（方法）

```cpp
IntrusivePtr(IntrusivePtr&& other) noexcept : pointer_(other.pointer_)
```

移动构造，不增加引用。

#### `IntrusivePtr::~IntrusivePtr`（方法）

```cpp
~IntrusivePtr()
```

析构，减少引用。

#### `IntrusivePtr::operator`（方法）

```cpp
IntrusivePtr& operator=(const IntrusivePtr& other) noexcept
```

拷贝赋值。

#### `IntrusivePtr::operator`（方法）

```cpp
IntrusivePtr& operator=(IntrusivePtr&& other) noexcept
```

移动赋值。

#### `IntrusivePtr::Get`（方法）

```cpp
T* Get() const noexcept
```

取得裸指针。

#### `IntrusivePtr::operator`（方法）

```cpp
T* operator->() const noexcept
```

成员访问。

#### `IntrusivePtr::operator`（方法）

```cpp
T& operator*() const noexcept
```

解引用。

#### `IntrusivePtr::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否非空。

#### `IntrusivePtr::UseCount`（方法）

```cpp
UInt32 UseCount() const noexcept
```

当前引用计数；空指针返回 0。

#### `IntrusivePtr::Reset`（方法）

```cpp
void Reset() noexcept
```

释放当前持有的一份引用。

#### `IntrusivePtr::operator`（方法）

```cpp
bool operator==(const IntrusivePtr& other) const noexcept
```

与另一个指针是否指向同一对象。

## ASL/Memory/Memory.h

#### `MemoryOperations`（类型）

```cpp
class MemoryOperations {
```

原始内存操作集合：构造 / 析构 / 区间搬移（不会自动扩容）

#### `MemoryOperations::ConstructAt`（方法）

```cpp
static inline T* ConstructAt(T* ptr, Args&&... args)
```

在 ptr 指向的原始内存上构造 T

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::DestroyAt`（方法）

```cpp
static inline void DestroyAt(T* ptr) noexcept
```

析构 ptr 指向的对象

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::DestroyRange`（方法）

```cpp
static inline void DestroyRange(T* first, SizeType count) noexcept
```

析构 [first, first + count) 区间内的所有对象

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::DestroyRange`（方法）

```cpp
static inline void DestroyRange(T* first, T* last) noexcept
```

析构 [first, last)

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::ValueInitializeRange`（方法）

```cpp
static inline void ValueInitializeRange(T* first, SizeType count)
```

值初始化 count 个 T（等价于 T()，对平凡类型走 memset 清零）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::FillRange`（方法）

```cpp
static inline void FillRange(T* first, SizeType count, const T& value)
```

用 value 填充 count 个对象（未初始化内存）

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::ConstructCopyRange`（方法）

```cpp
static inline void ConstructCopyRange(T* destination, const T* source, SizeType count)
```

拷贝构造：把 [source, source + count) 复制到未初始化内存 destination

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::ConstructMoveRange`（方法）

```cpp
static inline void ConstructMoveRange(T* destination, T* source, SizeType count)
```

移动构造：把 [source, source + count) 移动到未初始化内存 destination 源对象在调用后处于“已搬迁”状态（不再被析构两次）

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::CopyAssignRange`（方法）

```cpp
static inline void CopyAssignRange(T* destination, const T* source, SizeType count)
```

区间内已初始化内存的赋值拷贝（目标已构造）

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::MoveAssignRange`（方法）

```cpp
static inline void MoveAssignRange(T* destination, T* source, SizeType count)
```

区间内已初始化内存的移动赋值

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::ShiftRangeLeft`（方法）

```cpp
static inline void ShiftRangeLeft(T* destination, T* source, SizeType count)
```

已初始化区间内的重叠搬迁（用于 List::Erase 的元素前移）

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::ShiftRangeRight`（方法）

```cpp
static inline void ShiftRangeRight(T* destination, T* source, SizeType count)
```

已初始化区间内向右搬迁（用于 List::Insert 的元素后移） 注意：destination 尾部可能有 count 个尚未构造的对象

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryOperations::RangeLength`（方法）

```cpp
static inline SizeType RangeLength(Iterator first, Iterator last)
```

提供 `RangeLength` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `last`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Arena`（类型）

```cpp
class Arena final {
```

绑定外部缓冲的线性（bump）竞技场分配器。

#### `Arena::Arena`（方法）

```cpp
Arena() noexcept
```

构造未绑定存储的分配器。

#### `Arena::Bind`（方法）

```cpp
bool Bind(void* buffer, SizeType size) noexcept
```

绑定外部缓冲并重置偏移。

- 参数 `buffer`：可写连续内存起始地址。
- 参数 `size`：缓冲字节数。
- 返回：参数合法并绑定成功返回 true；空指针或零大小返回 false。
#### `Arena::Reset`（方法）

```cpp
void Reset() noexcept
```

重置分配偏移到缓冲区起点（不释放或清零内存）。

#### `Arena::Mark`（方法）

```cpp
SizeType Mark() const noexcept
```

返回当前分配标记，供 Rewind 回退。

- 返回：已使用的字节数。
#### `Arena::Rewind`（方法）

```cpp
void Rewind(SizeType mark) noexcept
```

回退到先前保存的标记。

- 参数 `mark`：Mark 返回值；大于当前偏移时忽略。
#### `Arena::Used`（方法）

```cpp
SizeType Used() const noexcept
```

已分配字节数（含对齐填充）。

- 返回：当前偏移。
#### `Arena::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

绑定缓冲的总容量。

- 返回：容量字节数；未绑定为 0。
#### `Arena::Remaining`（方法）

```cpp
SizeType Remaining() const noexcept
```

剩余可用字节数。

- 返回：Capacity() - Used()。
#### `Arena::Allocate`（方法）

```cpp
void* Allocate(SizeType bytes, SizeType alignment = alignof(std::max_align_t)) noexcept
```

按指定对齐分配一块内存。

- 参数 `bytes`：请求字节数。
- 参数 `alignment`：对齐字节数，必须为 2 的幂。
- 返回：对齐后的可写指针；未绑定、对齐非法或空间不足返回 nullptr（偏移不变）。
#### `Arena::AllocateArray`（方法）

```cpp
T* AllocateArray(SizeType count) noexcept
```

按类型对齐分配一个对象数组（不调用构造函数）。

- 参数 `count`：元素个数。
- 类型参数 `T`：元素类型。
- 返回：数组首指针；空间不足或溢出返回 nullptr。
#### `BlockPool`（类型）

```cpp
class BlockPool final {
```

固定块大小的零分配对象块池。

#### `BlockPool::BlockPool`（方法）

```cpp
BlockPool() noexcept
```

构造未绑定的空块池。

#### `BlockPool::Bind`（方法）

```cpp
bool Bind(UInt8* storage, SizeType blockSize, SizeType blockCount) noexcept
```

绑定外部存储并初始化空闲链表。

- 参数 `storage`：外部字节数组。
- 参数 `blockSize`：每块字节数，须不小于索引类型宽度（4 字节）。
- 参数 `blockCount`：块个数。
- 返回：参数合法并初始化成功返回 true；否则保持原状态返回 false。
#### `BlockPool::Reset`（方法）

```cpp
void Reset() noexcept
```

重置池：所有块重新进入空闲链表（不要求先归还）。

#### `BlockPool::Acquire`（方法）

```cpp
void* Acquire() noexcept
```

获取一个空闲块。

- 返回：块起始地址；池已耗尽或未绑定返回 nullptr。
#### `BlockPool::Release`（方法）

```cpp
bool Release(void* block) noexcept
```

归还一个先前获取的块。

- 参数 `block`：块起始地址。
- 返回：指针属于本池且按块对齐返回 true；否则返回 false 且池状态不变。
#### `BlockPool::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

块容量（总块数）。

- 返回：Bind 提供的块个数；未绑定为 0。
#### `BlockPool::Available`（方法）

```cpp
SizeType Available() const noexcept
```

当前空闲块个数。

- 返回：可再次获取的块数。
#### `BlockPool::BlockSize`（方法）

```cpp
SizeType BlockSize() const noexcept
```

每块字节数。

- 返回：块大小；未绑定为 0。
#### `BlockPool::IsExhausted`（方法）

```cpp
bool IsExhausted() const noexcept
```

是否已耗尽全部块。

- 返回：无空闲块返回 true。
#### `FreeList`（类型）

```cpp
class FreeList final {
```

定长块空闲链表分配器（状态保存于对象内，不动态分配）。

#### `FreeList::FreeList`（方法）

```cpp
FreeList() noexcept
```

构造未初始化的分配器。

#### `FreeList::Initialize`（方法）

```cpp
bool Initialize(void* buffer, SizeType blockCount, SizeType blockSize) noexcept
```

初始化空闲链表并串联全部块。

- 参数 `buffer`：块缓冲区，容量至少 blockCount * blockSize。
- 参数 `blockCount`：块数量。
- 参数 `blockSize`：每块字节数，至少为 4。
- 返回：参数合法且初始化成功返回 true。
#### `FreeList::Allocate`（方法）

```cpp
void* Allocate() noexcept
```

分配一个块。

- 返回：块首地址；未初始化或已满返回 nullptr。
#### `FreeList::Release`（方法）

```cpp
bool Release(void* block) noexcept
```

释放先前分配的块（LIFO 压回空闲链表）。

- 参数 `block`：Allocate 返回的指针。
- 返回：指针属于本池且按块对齐时返回 true。
#### `FreeList::Clear`（方法）

```cpp
void Clear() noexcept
```

重置为空闲状态（不写块内容，仅重建空闲链表）。

#### `FreeList::IsInitialized`（方法）

```cpp
bool IsInitialized() const noexcept
```

是否已初始化。

- 返回：已初始化返回 true。
#### `FreeList::BlockCount`（方法）

```cpp
SizeType BlockCount() const noexcept
```

总块数。

- 返回：块数量。
#### `FreeList::UsedCount`（方法）

```cpp
SizeType UsedCount() const noexcept
```

已使用块数。

- 返回：已分配块数量。
#### `FreeList::FreeCount`（方法）

```cpp
SizeType FreeCount() const noexcept
```

空闲块数。

- 返回：可分配块数量。
#### `FreeList::BlockSize`（方法）

```cpp
SizeType BlockSize() const noexcept
```

单块字节数。

- 返回：块大小。
## ASL/Memory/MemoryView.h

#### `IsBounded`（方法）

```cpp
inline bool IsBounded(SizeType offset, SizeType size, SizeType length) noexcept
```

有界区间判断：[offset, offset+size) 是否完整落在 [0, length) 内。先判 offset 再用减法，避免 offset+size 回绕后把越界区间"算成"合法。

#### `IsPowerOfTwo`（方法）

```cpp
inline bool IsPowerOfTwo(SizeType alignment) noexcept
```

判断 alignment 是否为非 0 的 2 的幂；0 与非 2 幂都不是合法对齐值。

#### `IsAddressAligned`（方法）

```cpp
inline bool IsAddressAligned(NativeUnsignedInteger address, SizeType alignment) noexcept
```

判断整数地址是否按 2 的幂 alignment 对齐：低位掩码为 0 即对齐。

#### `MemoryView`（类型）

```cpp
class MemoryView final {
```

一段地址导向的、非拥有的字节视图：NativeUnsignedInteger 基址 + 字节长度。 可在该地址区间上做有界、类型化的读写与切片；不分配、不释放、不延长对象生存期。

#### `MemoryView::MemoryView`（方法）

```cpp
MemoryView() noexcept
```

默认构造出地址 0、长度 0 的空视图。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::MemoryView`（方法）

```cpp
MemoryView(NativeUnsignedInteger address, SizeType byteLength) noexcept : address_(address) , byteLength_(byteLength)
```

以整数地址与字节数构造视图；地址运算全程在 NativeUnsignedInteger 上进行，不做指针算术。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `byteLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::MemoryView`（方法）

```cpp
MemoryView(void* address, SizeType byteLength) noexcept : address_(reinterpret_cast<NativeUnsignedInteger>(address)) , byteLength_(byteLength)
```

以指针与字节数构造视图；指针只用于取其整数值，之后一律用 NativeUnsignedInteger 运算。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `byteLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::FromObject`（方法）

```cpp
static MemoryView FromObject(T& object) noexcept
```

从对象取地址与 sizeof(T) 构造视图：对数组得到首元素地址与整个数组字节数，对单对象得到对象地址与大小。

- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
- 说明：调用方负责 object 的生命周期：本视图不延长其生存期，只在 object 存活且地址在本进程可访问期间有效。
#### `MemoryView::Address`（方法）

```cpp
NativeUnsignedInteger Address() const noexcept
```

返回区间首地址（整数形式）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::ByteLength`（方法）

```cpp
SizeType ByteLength() const noexcept
```

返回区间字节数。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

区间长度为 0 即为空；与地址是否为 0 无关，保持与 Span::IsEmpty 一致的语义。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

地址非 0 且长度大于 0 才算有效视图。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::Contains`（方法）

```cpp
bool Contains(NativeUnsignedInteger address) const noexcept
```

判断单个地址是否落在本视图内：左闭右开 [Address, Address+ByteLength)。

- 参数 `address`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::ContainsRange`（方法）

```cpp
bool ContainsRange(NativeUnsignedInteger address, SizeType length) const noexcept
```

判断 [address, address+length) 是否完整落在本视图内。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::Overlaps`（方法）

```cpp
bool Overlaps(const MemoryView& other) const noexcept
```

判断两个视图的地址区间是否有非空交集；相邻（首尾相接）不算重叠。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::SubView`（方法）

```cpp
MemoryView SubView(SizeType offset, SizeType length) const noexcept
```

按字节偏移切子视图；越界返回空视图。地址用整数加法推进，不做指针算术。

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::Slice`（方法）

```cpp
MemoryView Slice(SizeType offset) const noexcept
```

从 offset 一直切到视图末尾；offset 越界返回空视图。

- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::TryRead`（方法）

```cpp
bool TryRead(SizeType offset, T& value) const noexcept
```

尝试读取一个平凡可复制的 T：越界时返回 false 且不改动 value；成功时用 memcpy 避免未对齐访问与严格别名问题。

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::TryWrite`（方法）

```cpp
bool TryWrite(SizeType offset, const T& value) noexcept
```

尝试写入一个平凡可复制的 T：越界时返回 false 且不写入任何字节；成功时用 memcpy 避免未对齐访问与严格别名问题。

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::Read`（方法）

```cpp
T Read(SizeType offset) const
```

读取一个平凡可复制的 T；越界抛 ArgumentOutOfRangeException（参数名 offset）。先 memcpy 到局部对象再返回，规避未对齐访问。

- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::Write`（方法）

```cpp
void Write(SizeType offset, const T& value)
```

写入一个平凡可复制的 T；越界抛 ArgumentOutOfRangeException（参数名 offset）。用 memcpy 规避未对齐访问与严格别名问题。

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::IsAligned`（方法）

```cpp
bool IsAligned(SizeType alignment) const noexcept
```

判断 view 的首地址是否按 alignment 对齐；alignment 为 0 或非 2 的幂时返回 false。

- 参数 `alignment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryView::AsBytes`（方法）

```cpp
Collections::Span<Byte> AsBytes() noexcept
```

转成可写字节 Span；地址非 0 且长度非 0 时构造 Span，否则返回空 Span。

- 返回：返回操作结果或计算值；失败条件见方法说明。
- 说明：reinterpret_cast 回 Byte* 的前提：调用方保证该地址在本进程可访问（且与视图长度匹配）；视图本身不验证地址是否已映射。
#### `MemoryView::AsBytes`（方法）

```cpp
Collections::Span<const Byte> AsBytes() const noexcept
```

转成只读字节 Span；地址非 0 且长度非 0 时构造 Span，否则返回空 Span。

- 返回：返回操作结果或计算值；失败条件见方法说明。
- 说明：reinterpret_cast 回 const Byte* 的前提：调用方保证该地址在本进程可访问（且与视图长度匹配）；视图本身不验证地址是否已映射。
#### `MemoryView::operator`（方法）

```cpp
bool operator==(const MemoryView& other) const noexcept
```

两个视图相等当且仅当基址与字节长度都相同。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Memory/Pointer.h

#### `DefaultDeleter`（类型）

```cpp
struct DefaultDeleter {
```

类型 `DefaultDeleter`：职责与用法见下列公开成员。

#### `DefaultDeleter::DefaultDeleter`（方法）

```cpp
DefaultDeleter() noexcept
```

提供 `DefaultDeleter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DefaultDeleter::DefaultDeleter`（方法）

```cpp
DefaultDeleter(const DefaultDeleter<U>&) noexcept
```

允许从 DefaultDeleter<U> 转换（UniquePointer<Derived> → UniquePointer<Base>）

#### `DefaultDeleter::operator`（方法）

```cpp
void operator()(T* ptr) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DefaultDeleter`（类型）

```cpp
struct DefaultDeleter<T[]> {
```

类型 `DefaultDeleter`：职责与用法见下列公开成员。

#### `DefaultDeleter::DefaultDeleter`（方法）

```cpp
DefaultDeleter() noexcept
```

提供 `DefaultDeleter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DefaultDeleter::DefaultDeleter`（方法）

```cpp
DefaultDeleter(const DefaultDeleter<U[]>&) noexcept
```

构造 `DefaultDeleter`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DefaultDeleter<U[]>&`。
#### `DefaultDeleter::operator`（方法）

```cpp
void operator()(T* ptr) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer`（类型）

```cpp
class UniquePointer {
```

类型 `UniquePointer`：职责与用法见下列公开成员。

#### `UniquePointer::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `UniquePointer::DeleterType`（别名）

```cpp
using DeleterType = Deleter
```

别名 `DeleterType`：等价于声明中的目标类型。

#### `UniquePointer::UniquePointer`（方法）

```cpp
UniquePointer() noexcept : deleter() , pointer(nullptr)
```

提供 `UniquePointer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::UniquePointer`（方法）

```cpp
explicit UniquePointer(T* ptr) noexcept : deleter() , pointer(ptr)
```

提供 `UniquePointer` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::UniquePointer`（方法）

```cpp
UniquePointer(T* ptr, const Deleter& customDeleter) noexcept : deleter(customDeleter) , pointer(ptr)
```

提供 `UniquePointer` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 参数 `customDeleter`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::UniquePointer`（方法）

```cpp
UniquePointer(UniquePointer&& other) noexcept : deleter(std::move(other.deleter)) , pointer(other.pointer)
```

提供 `UniquePointer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::UniquePointer`（方法）

```cpp
UniquePointer(UniquePointer<U, OtherDeleter>&& other) noexcept : deleter(std::move(other.GetDeleter())) , pointer(other.Release())
```

提供 `UniquePointer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::operator`（方法）

```cpp
UniquePointer& operator=(UniquePointer&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `UniquePointer::operator`（方法）

```cpp
UniquePointer& operator=(NullPtr) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `NullPtr`：输入参数 `NullPtr`。
- 返回：操作结果。
#### `UniquePointer::UniquePointer`（方法）

```cpp
UniquePointer(const UniquePointer&)
```

构造 `UniquePointer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const UniquePointer&`。
#### `UniquePointer::operator`（方法）

```cpp
UniquePointer& operator=(const UniquePointer&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `UniquePointer::~UniquePointer`（方法）

```cpp
~UniquePointer() noexcept
```

提供 `~UniquePointer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::Release`（方法）

```cpp
T* Release() noexcept
```

交出所有权（不析构）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::Reset`（方法）

```cpp
void Reset(T* ptr = nullptr) noexcept
```

析构当前对象并接管 ptr

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::Swap`（方法）

```cpp
void Swap(UniquePointer& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::Get`（方法）

```cpp
T* Get() const noexcept
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `UniquePointer::GetDeleter`（方法）

```cpp
Deleter& GetDeleter() noexcept
```

获取 `GetDeleter` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `UniquePointer::GetDeleter`（方法）

```cpp
const Deleter& GetDeleter() const noexcept
```

获取 `GetDeleter` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `UniquePointer::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniquePointer::operator`（方法）

```cpp
bool operator==(NullPtr) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `NullPtr`：输入参数 `NullPtr`。
- 返回：操作结果。
#### `UniquePointer::operator`（方法）

```cpp
bool operator!=(NullPtr) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `NullPtr`：输入参数 `NullPtr`。
- 返回：操作结果。
#### `UniquePointer::operator`（方法）

```cpp
T& operator*() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `UniquePointer::operator`（方法）

```cpp
T* operator->() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `MakeUnique`（方法）

```cpp
inline UniquePointer<T> MakeUnique(Args&&... args)
```

工厂函数：构造并接管一个对象

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedControlBlock`（类型）

```cpp
struct SharedControlBlock {
```

引用计数控制块基类 Dispose() 负责销毁被管理对象；虚析构保证 MakeShared 的 “控制块 + 对象” 连续布局也能被正确回收。

#### `SharedControlBlock::SharedControlBlock`（方法）

```cpp
SharedControlBlock() noexcept : sharedCount(1) , weakCount(1)
```

提供 `SharedControlBlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedControlBlock::~SharedControlBlock`（方法）

```cpp
virtual ~SharedControlBlock()
```

提供 `~SharedControlBlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedControlBlock::Dispose`（方法）

```cpp
virtual void Dispose() noexcept
```

强引用归零时销毁被管理对象

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PointerControlBlock`（类型）

```cpp
struct PointerControlBlock final : SharedControlBlock {
```

托管裸指针的控制块

#### `PointerControlBlock::pointer`（字段）

```cpp
T* pointer
```

保存 `pointer` 的状态；类型与取值范围见声明。

#### `PointerControlBlock::PointerControlBlock`（方法）

```cpp
explicit PointerControlBlock(T* ptr) noexcept : SharedControlBlock() , pointer(ptr)
```

提供 `PointerControlBlock` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PointerControlBlock::Dispose`（方法）

```cpp
void Dispose() noexcept override
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayControlBlock`（类型）

```cpp
struct ArrayControlBlock final : SharedControlBlock {
```

托管数组的控制块（MakeSharedArray 使用，析构用 delete[]）

#### `ArrayControlBlock::pointer`（字段）

```cpp
T* pointer
```

保存 `pointer` 的状态；类型与取值范围见声明。

#### `ArrayControlBlock::ArrayControlBlock`（方法）

```cpp
explicit ArrayControlBlock(T* ptr) noexcept : SharedControlBlock() , pointer(ptr)
```

提供 `ArrayControlBlock` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayControlBlock::Dispose`（方法）

```cpp
void Dispose() noexcept override
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InPlaceControlBlock`（类型）

```cpp
struct InPlaceControlBlock final : SharedControlBlock {
```

原地构造对象的控制块（MakeShared 使用，仅一次内存分配）

#### `InPlaceControlBlock::alignas`（方法）

```cpp
alignas(T) unsigned char storage[sizeof(T)]
```

提供 `alignas` 相关的功能；具体语义见实现。

- 参数 `T`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InPlaceControlBlock::InPlaceControlBlock`（方法）

```cpp
InPlaceControlBlock() noexcept : SharedControlBlock()
```

提供 `InPlaceControlBlock` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InPlaceControlBlock::Construct`（方法）

```cpp
T* Construct(Args&&... args)
```

提供 `Construct` 相关的功能；具体语义见实现。

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InPlaceControlBlock::Dispose`（方法）

```cpp
void Dispose() noexcept override
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MakeShared`（方法）

```cpp
SharedPointer<T> MakeShared(Args&&... args)
```

原地构造的共享指针工厂（前向声明，供 friend 使用）

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MakeSharedArray`（方法）

```cpp
SharedPointer<T> MakeSharedArray(SizeType count)
```

数组型共享指针工厂（前向声明，供 friend 使用）

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer`（类型）

```cpp
class SharedPointer {
```

类型 `SharedPointer`：职责与用法见下列公开成员。

#### `SharedPointer::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `SharedPointer::SharedPointer`（方法）

```cpp
SharedPointer() noexcept : pointer(nullptr) , control(nullptr)
```

提供 `SharedPointer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::SharedPointer`（方法）

```cpp
explicit SharedPointer(T* ptr) : pointer(ptr) , control(ptr != nullptr ? static_cast<SharedControlBlock*>(new PointerControlBlock<T>(ptr)) : nullptr)
```

提供 `SharedPointer` 相关的功能；具体语义见实现。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::SharedPointer`（方法）

```cpp
SharedPointer(const SharedPointer& other, T* aliasPointer) noexcept : pointer(aliasPointer) , control(other.control)
```

别名构造：共享同一控制块，但指向被管理对象的某个子对象

- 参数 `other`：参与比较或合并的另一个对象。
- 参数 `aliasPointer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::SharedPointer`（方法）

```cpp
SharedPointer(const SharedPointer& other) noexcept : pointer(other.pointer) , control(other.control)
```

提供 `SharedPointer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::SharedPointer`（方法）

```cpp
SharedPointer(const SharedPointer<U>& other) noexcept : pointer(other.pointer) , control(other.control)
```

提供 `SharedPointer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::SharedPointer`（方法）

```cpp
SharedPointer(SharedPointer&& other) noexcept : pointer(other.pointer) , control(other.control)
```

提供 `SharedPointer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::SharedPointer`（方法）

```cpp
SharedPointer(SharedPointer<U>&& other) noexcept : pointer(other.pointer) , control(other.control)
```

提供 `SharedPointer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::operator`（方法）

```cpp
SharedPointer& operator=(const SharedPointer& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SharedPointer::operator`（方法）

```cpp
SharedPointer& operator=(SharedPointer&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SharedPointer::~SharedPointer`（方法）

```cpp
~SharedPointer() noexcept
```

提供 `~SharedPointer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::Reset`（方法）

```cpp
void Reset(T* ptr)
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 参数 `ptr`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::Swap`（方法）

```cpp
void Swap(SharedPointer& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::Get`（方法）

```cpp
T* Get() const noexcept
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SharedPointer::operator`（方法）

```cpp
T& operator*() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `SharedPointer::operator`（方法）

```cpp
T* operator->() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `SharedPointer::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::operator`（方法）

```cpp
bool operator==(NullPtr) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `NullPtr`：输入参数 `NullPtr`。
- 返回：操作结果。
#### `SharedPointer::operator`（方法）

```cpp
bool operator!=(NullPtr) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `NullPtr`：输入参数 `NullPtr`。
- 返回：操作结果。
#### `SharedPointer::ReferenceCount`（方法）

```cpp
SizeType ReferenceCount() const noexcept
```

当前强引用计数（0 表示空）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SharedPointer::IsUnique`（方法）

```cpp
bool IsUnique() const noexcept
```

是否唯一持有

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MakeShared`（方法）

```cpp
inline SharedPointer<T> MakeShared(Args&&... args)
```

工厂函数：单次内存分配同时容纳控制块与对象 （相比 SharedPointer(new T) 少一次堆分配，且控制块与对象相邻，cache 局部性更好）

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MakeSharedArray`（方法）

```cpp
inline SharedPointer<T> MakeSharedArray(SizeType count)
```

工厂函数：创建并托管一个数组（析构时用 delete[]）

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer`（类型）

```cpp
class WeakPointer {
```

类型 `WeakPointer`：职责与用法见下列公开成员。

#### `WeakPointer::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `WeakPointer::WeakPointer`（方法）

```cpp
WeakPointer() noexcept : pointer(nullptr) , control(nullptr)
```

提供 `WeakPointer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::WeakPointer`（方法）

```cpp
WeakPointer(const SharedPointer<T>& shared) noexcept : pointer(shared.pointer) , control(shared.control)
```

提供 `WeakPointer` 相关的功能；具体语义见实现。

- 参数 `shared`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::WeakPointer`（方法）

```cpp
WeakPointer(const WeakPointer& other) noexcept : pointer(other.pointer) , control(other.control)
```

提供 `WeakPointer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::WeakPointer`（方法）

```cpp
WeakPointer(WeakPointer&& other) noexcept : pointer(other.pointer) , control(other.control)
```

提供 `WeakPointer` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::operator`（方法）

```cpp
WeakPointer& operator=(const WeakPointer& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `WeakPointer::operator`（方法）

```cpp
WeakPointer& operator=(const SharedPointer<T>& shared) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `shared`：输入参数 `shared`。
- 返回：操作结果。
#### `WeakPointer::~WeakPointer`（方法）

```cpp
~WeakPointer() noexcept
```

提供 `~WeakPointer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::Swap`（方法）

```cpp
void Swap(WeakPointer& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::Lock`（方法）

```cpp
SharedPointer<T> Lock() const noexcept
```

尝试提升为 SharedPointer；对象已销毁时返回空

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::IsExpired`（方法）

```cpp
bool IsExpired() const noexcept
```

被观察对象是否已经过期

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakPointer::ReferenceCount`（方法）

```cpp
SizeType ReferenceCount() const noexcept
```

提供 `ReferenceCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Memory/RawMemory.h

#### `RawMemory`（类型）

```cpp
class RawMemory final {
```

裸字节内存操作集合。无状态、全静态、不可实例化； 把 <cstring> 的 C 语义包装成带空指针校验且返回值一致的 C++ 接口。

#### `RawMemory::Copy`（方法）

```cpp
static bool Copy(void* destination, const void* source, SizeType length) noexcept
```

非重叠拷贝（memcpy 语义）。 为什么用 memcpy：源与目标不重叠时 memcpy 无重叠检测开销，编译器可直接 向量化为 SIMD 批量传输；若区间可能重叠，调用方必须改用 Move。

- 参数 `destination`：目标首字节地址。
- 参数 `source`：源首字节地址。
- 参数 `length`：要拷贝的字节数。
- 返回：成功返回 true；参数非法返回 false。
- 说明：任一指针为空且 length > 0 时返回 false 且不写一个字节； length == 0 时空指针亦属合法，直接返回 true。
#### `RawMemory::Move`（方法）

```cpp
static bool Move(void* destination, const void* source, SizeType length) noexcept
```

允许重叠的搬移（memmove 语义）。 为什么方向由地址比较自动选择：当目标区间与源区间重叠时，若固定从前往后 拷贝，目标在高地址侧会先覆盖掉源中尚未读取的字节；反之从后往前又会破坏 目标在低地址侧的情形。memmove 内部先比较 source 与 destination 的地址： 目标位于源之前（低地址）时从前往后拷，目标位于源之后（高地址）时从后往前 拷，从而保证重叠区间也逐字节正确。手写这个判断极易在"部分重叠 + 相等长度" 的边界出错，因此直接委托标准库，既正确又能享受其向量化实现。

- 参数 `destination`：目标首字节地址。
- 参数 `source`：源首字节地址。
- 参数 `length`：要搬移的字节数。
- 返回：成功返回 true；参数非法返回 false。
- 说明：任一指针为空且 length > 0 时返回 false 且不写一个字节； length == 0 时空指针亦属合法，直接返回 true。
#### `RawMemory::Compare`（方法）

```cpp
static Int32 Compare(const void* left, const void* right, SizeType length) noexcept
```

字典序三路比较：负 / 0 / 正。 为什么必须归一化：C 标准只保证 memcmp 返回值的"符号"，并不保证其绝对值 是 1（不同 CRT / 不同优化路径可能返回 -2、0x80000000 等）。直接向外暴露 会让依赖 -1/0/1 的调用方（如三路比较器、排序回调）行为不定，因此用 (result > 0) - (result < 0) 折叠成严格的 -1 / 0 / 1。

- 参数 `left`：左侧字节序列首地址。
- 参数 `right`：右侧字节序列首地址。
- 参数 `length`：要比较的字节数。
- 返回：left < right 返回 -1，相等返回 0，left > right 返回 1。
- 说明：length == 0 时无论指针是否为空都返回 0（等价）； length > 0 且任一指针为空时无标准语义，出于 no-crash 考虑返回 0。
#### `RawMemory::Fill`（方法）

```cpp
static bool Fill(void* destination, Byte value, SizeType length) noexcept
```

按字节填充（memset 语义）。 为什么用 memset：单字节重复写入是编译器高度优化的模式，会被展开为 存储指令序列 / SIMD，远快于逐字节赋值循环。value 为 Byte，转成 int 符合 memset 的形参约定。

- 参数 `destination`：目标首字节地址。
- 参数 `value`：要写入的字节值。
- 参数 `length`：要填充的字节数。
- 返回：成功返回 true；参数非法返回 false。
- 说明：任一指针为空且 length > 0 时返回 false 且不写一个字节； length == 0 时空指针亦属合法，直接返回 true。
#### `RawMemory::Swap`（方法）

```cpp
static bool Swap(void* left, void* right, SizeType length) noexcept
```

等长交换两段字节序列，支持 left == right（同一块内存，视为无操作）。 为什么使用栈上间接缓冲而不是直接三异或：异或交换要求两段完全不重叠， 且对同一地址会清零；固定 4096 字节的栈缓冲分块搬运则： 1) 不堆分配、不抛异常，满足 noexcept 与 header-only； 2) 分块循环使任意长度都不随数据规模增长栈占用； 3) left == right 提前返回，天然支持"交换同一块内存"。 这里不引入 std::vector 兜底，避免任何动态分配失败路径。

- 参数 `left`：左侧字节序列首地址。
- 参数 `right`：右侧字节序列首地址。
- 参数 `length`：要交换的字节数。
- 返回：成功返回 true；参数非法返回 false。
- 说明：任一指针为空且 length > 0 时返回 false 且不写一个字节； length == 0 时空指针亦属合法，直接返回 true。
#### `RawMemory::Reverse`（方法）

```cpp
static bool Reverse(void* data, SizeType length) noexcept
```

原地反转字节序列。 为什么用双指针相向交换：只需 O(1) 额外空间（一个临时字节），且循环次数为 length/2，偶数与奇数长度都正确（中间元素在奇数长度时无需移动）。

- 参数 `data`：字节序列首地址。
- 参数 `length`：要反转的字节数。
- 返回：成功返回 true；参数非法返回 false。
- 说明：data 为空且 length > 0 时返回 false 且不写一个字节； length == 0 时空指针亦属合法，直接返回 true。
#### `RawMemory::FindByte`（方法）

```cpp
static SizeType FindByte(const void* data, SizeType length, Byte value) noexcept
```

在字节序列中查找单字节，返回首次出现的下标；未找到返回 NPos。 为什么用 memchr：它是 C 标准库针对单字节扫描优化的实现（通常向量化）， 比手写循环快；返回指针再相减得到下标，避免自己管理循环变量。

- 参数 `data`：字节序列首地址。
- 参数 `length`：要扫描的字节数。
- 参数 `value`：要查找的字节值。
- 返回：首次出现的下标；未找到返回 NPos。
- 说明：length == 0 或 data 为空时返回 NPos；找不到亦返回 NPos。
#### `RawMemory::FindSequence`（方法）

```cpp
static SizeType FindSequence(const void* data, SizeType length, const void* pattern, SizeType patternLength) noexcept
```

在字节序列中查找子序列（朴素实现），返回首次匹配起点下标；未找到返回 NPos。 为什么空 pattern 返回 0：与 std::search 的语义一致——空模式在任何序列的 起点处"匹配成功"，故返回 0（即使 data 为空或为空指针也不崩溃）。 为什么先做长度剪枝：patternLength > length 时不可能匹配，直接返回 NPos， 省去整轮扫描，也避免 length - patternLength 下溢。

- 参数 `data`：被搜索的字节序列首地址。
- 参数 `length`：被搜索的字节数。
- 参数 `pattern`：要查找的子序列首地址。
- 参数 `patternLength`：子序列的字节数。
- 返回：首次匹配起点下标；未找到返回 NPos。
- 说明：pattern 为空且 patternLength > 0 属非法，返回 NPos； data 为空且 length > 0 亦返回 NPos；未找到一律返回 NPos。
## ASL/Memory/SlabPool.h

#### `IsPowerOfTwo`（方法）

```cpp
inline bool IsPowerOfTwo(SizeType value) noexcept
```

判断 value 是否为 2 的幂；0 不算（对齐值必须至少为 1）。

- 参数 `value`：待判断的整数。
- 返回：是 2 的幂时返回 true。
#### `AllocateBlock`（方法）

```cpp
inline void* AllocateBlock(SizeType bytes, SizeType alignment) noexcept
```

向系统申请 bytes 字节、按 alignment 对齐的内存。 使用 nothrow 重载：失败返回 nullptr 而不是抛 std::bad_alloc； 当 alignment 大于 alignof(std::max_align_t) 时走对齐版 new，否则走普通 new。

- 参数 `bytes`：字节数，必须大于 0。
- 参数 `alignment`：2 的幂，且与实际块内偏移一致。
- 返回：首地址；失败返回 nullptr。
#### `FreeBlock`（方法）

```cpp
inline void FreeBlock(void* memory, SizeType alignment) noexcept
```

释放 AllocateBlock 申请的内存。alignment 必须与申请时完全一致， 否则对齐版与普通版 delete 不匹配属于未定义行为。

- 参数 `memory`：AllocateBlock 返回的地址；nullptr 时直接返回。
- 参数 `alignment`：申请时使用的对齐值。
#### `SlabPoolStats`（类型）

```cpp
struct SlabPoolStats {
```

SlabPool / TypedSlabPool / SizeClassPool 共用的统计快照。 除 PeakInUse 与 SlabAllocations 是累计值外，其余字段描述"当前"状态。

#### `SlabPoolStats::SlabCount`（字段）

```cpp
UInt64 SlabCount
```

当前持有的 slab 数（Reset 后归零）。

#### `SlabPoolStats::ChunkSize`（字段）

```cpp
UInt64 ChunkSize
```

单个对象块的大小（字节，含对齐填充），等于 roundUp(objectSize, alignment)。

#### `SlabPoolStats::ChunksPerSlab`（字段）

```cpp
UInt64 ChunksPerSlab
```

单个 slab 能容纳的对象块数。

#### `SlabPoolStats::InUse`（字段）

```cpp
UInt64 InUse
```

当前已借出的对象块数。

#### `SlabPoolStats::FreeChunks`（字段）

```cpp
UInt64 FreeChunks
```

当前空闲的对象块数（所有 slab 之和）。

#### `SlabPoolStats::PeakInUse`（字段）

```cpp
UInt64 PeakInUse
```

历史峰值 InUse；累计值，Reset 与析构都不会把它抹掉。

#### `SlabPoolStats::SlabAllocations`（字段）

```cpp
UInt64 SlabAllocations
```

累计向系统申请 slab 的次数；累计值，Reset 不会把它抹掉。

#### `SlabPoolStats::BytesReserved`（方法）

```cpp
UInt64 BytesReserved() const noexcept
```

为对象块区域预留的总字节数 = SlabCount * ChunkSize * ChunksPerSlab。 只统计块区，不含每个 slab 头部的链表指针、位图与对齐填充， 因此是"实际占用"的下界。

- 返回：字节数。
#### `SlabPoolStats::ToText`（方法）

```cpp
String ToText() const
```

把全部字段拼成可读文本，便于日志与探针断言。

- 返回：形如 "SlabPoolStats{SlabCount=.. ChunkSize=.. ChunksPerSlab=.. InUse=.. FreeChunks=.. PeakInUse=.. SlabAllocations=.. BytesReserved=..}" 的文本。
#### `TypedSlabPool`（字段）

```cpp
friend class TypedSlabPool
```

字段 `TypedSlabPool`：保存所属类型的状态。

#### `SlabHeader`（类型）

```cpp
struct SlabHeader {
```

slab 头部：紧跟其后是位图，再之后（按 alignment 对齐）才是对象块区。

#### `SlabHeader::next`（字段）

```cpp
SlabHeader* next
```

下一个 slab；池内单向链表，最新申请的排在头部。

#### `SlabHeader::freeCount`（字段）

```cpp
SizeType freeCount
```

本 slab 内仍空闲的块数。

#### `SlabHeader::searchStart`（字段）

```cpp
SizeType searchStart
```

分配扫描起点（块下标），归还时指回被归还的块以实现优先复用。

#### `objectSize_`（字段）

```cpp
SizeType objectSize_
```

构造时传入的对象尺寸（未对齐的原始请求值）。

#### `alignment_`（字段）

```cpp
SizeType alignment_
```

对象块的对齐边界。

#### `chunkSize_`（字段）

```cpp
SizeType chunkSize_
```

单块实际占用 = roundUp(objectSize_, alignment_)。

#### `objectsPerSlab_`（字段）

```cpp
UInt32 objectsPerSlab_
```

单个 slab 的块数。

#### `bitmapBytes_`（字段）

```cpp
SizeType bitmapBytes_
```

每个 slab 的位图字节数 = ceil(objectsPerSlab_ / 8)。

#### `chunkOffset_`（字段）

```cpp
SizeType chunkOffset_
```

块区相对 slab 首地址的偏移（已按 alignment_ 对齐）。

#### `slabBytes_`（字段）

```cpp
SizeType slabBytes_
```

单个 slab 的总字节数 = chunkOffset_ + objectsPerSlab_ * chunkSize_。

#### `slabs_`（字段）

```cpp
SlabHeader* slabs_ = nullptr
```

slab 链表头。

#### `active_`（字段）

```cpp
SlabHeader* active_ = nullptr
```

分配提示：最近仍有空闲块的 slab；为空表示需要重新扫描。

#### `slabCount_`（字段）

```cpp
UInt64 slabCount_
```

当前 slab 数。

#### `inUse_`（字段）

```cpp
UInt64 inUse_
```

当前已借出块数。

#### `freeChunks_`（字段）

```cpp
UInt64 freeChunks_
```

当前空闲块数（所有 slab 的 freeCount 之和）。

#### `peakInUse_`（字段）

```cpp
UInt64 peakInUse_
```

历史峰值借出块数（累计值）。

#### `slabAllocations_`（字段）

```cpp
UInt64 slabAllocations_
```

累计向系统申请 slab 的次数（累计值）。

#### `valid_`（字段）

```cpp
bool valid_ = false
```

构造参数是否合法；false 时一切分配请求直接失败。

#### `BitmapOf`（方法）

```cpp
static unsigned char* BitmapOf(SlabHeader* slab) noexcept
```

取 slab 位图首字节（紧跟头部，无对齐要求）。

- 参数 `slab`：所属 slab。
- 返回：位图首字节指针。
#### `BitmapOf`（方法）

```cpp
static const unsigned char* BitmapOf(const SlabHeader* slab) noexcept
```

取只读位图首字节。

- 参数 `slab`：所属 slab。
- 返回：位图首字节指针。
#### `ChunkBase`（方法）

```cpp
unsigned char* ChunkBase(SlabHeader* slab) const noexcept
```

取 slab 的块区首地址。

- 参数 `slab`：所属 slab。
- 返回：第 0 块地址；按 alignment_ 对齐。
#### `ChunkBase`（方法）

```cpp
const unsigned char* ChunkBase(const SlabHeader* slab) const noexcept
```

取 slab 的只读块区首地址。

- 参数 `slab`：所属 slab。
- 返回：第 0 块地址。
#### `IsAllocated`（方法）

```cpp
static bool IsAllocated(const SlabHeader* slab, SizeType index) noexcept
```

查询第 index 块是否已借出。

- 参数 `slab`：所属 slab。
- 参数 `index`：块下标，必须小于 objectsPerSlab_。
- 返回：位图为 1 时返回 true。
#### `SetAllocated`（方法）

```cpp
static void SetAllocated(SlabHeader* slab, SizeType index) noexcept
```

把第 index 块标记为已借出。

- 参数 `slab`：所属 slab。
- 参数 `index`：块下标。
#### `ClearAllocated`（方法）

```cpp
static void ClearAllocated(SlabHeader* slab, SizeType index) noexcept
```

把第 index 块标记为空闲。

- 参数 `slab`：所属 slab。
- 参数 `index`：块下标。
#### `TakeFreeIndex`（方法）

```cpp
SizeType TakeFreeIndex(SlabHeader& slab) noexcept
```

从 searchStart 起循环扫描，取出第一个空闲块并标记为已借出。

- 参数 `slab`：目标 slab，调用方保证 freeCount > 0。
- 返回：块下标；理论上不会失败。
#### `FindSlabWithFree`（方法）

```cpp
SlabHeader* FindSlabWithFree() const noexcept
```

线性查找仍有空闲块的 slab（active_ 失效时使用）。

- 返回：找到的 slab；全部已满返回 nullptr。
#### `FindSlab`（方法）

```cpp
SlabHeader* FindSlab(void* pointer) const noexcept
```

按地址定位所属 slab。只做整数比较，不对 void* 做指针算术。 复杂度 O(slab 数)：slab 之间不连续，无法用地址算术直接定位。

- 参数 `pointer`：待定位的块地址。
- 返回：所属 slab；不属于本池时返回 nullptr。
#### `EnsureSlab`（方法）

```cpp
bool EnsureSlab() noexcept
```

申请一块新 slab 并清零位图；失败返回 false（不改变池状态）。

- 返回：成功时返回 true。
#### `VisitAllocatedChunks`（方法）

```cpp
void VisitAllocatedChunks(TVisitor&& visitor) const
```

遍历所有已借出的块并把地址交给 visitor。仅供 TypedSlabPool 在析构时 逐个调用元素析构函数使用，因此放在私有区并由 friend 授权。 回调收到的地址在回调期间保持有效；回调不得调用 Allocate / Deallocate。

- 参数 `visitor`：访问器。
- 类型参数 `TVisitor`：形如 void(void*) 的可调用对象。
#### `SlabPool`（方法）

```cpp
SlabPool(SizeType objectSize, UInt32 objectsPerSlab = 64, SizeType alignment = alignof(std::max_align_t))
```

构造池并计算出块大小与 slab 布局；不向系统申请任何内存（首次 Allocate 或显式 Reserve 时才申请）。

- 参数 `objectSize`：单个对象的字节数，必须大于 0。实际块大小会向上对齐到 alignment。
- 参数 `objectsPerSlab`：每个 slab 的块数，必须大于 0，默认 64。
- 参数 `alignment`：块对齐边界（字节），必须是 2 的幂；默认 alignof(std::max_align_t)， 即系统 malloc 所能保证的自然对齐。
#### `SlabPool`（方法）

```cpp
SlabPool(const SlabPool&)
```

函数 `SlabPool`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const SlabPool&`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
SlabPool& operator=(const SlabPool&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const SlabPool&`。
- 返回：操作结果。
#### `~SlabPool`（方法）

```cpp
~SlabPool() noexcept
```

析构时释放全部 slab；仍有未归还的块也直接丢弃（不再调用任何元素析构）。

#### `Allocate`（方法）

```cpp
void* Allocate()
```

借出一个对象块。空闲块耗尽时自动追加一个 slab。 返回的块内容未初始化，大小至少为 objectSize，地址按 alignment 对齐。

- 返回：块地址；池无效或系统内存不足时返回 nullptr。
#### `Deallocate`（方法）

```cpp
void Deallocate(void* pointer) noexcept
```

归还一个由本池 Allocate 借出的块。块内容不析构、不清零，归还后立即可被 下一次 Allocate 复用（优先复用刚归还的块）。

- 参数 `pointer`：要归还的块地址；nullptr 时无操作。
- 说明：pointer 必须来自本池且尚未归还，否则是未定义行为（双重归还会破坏统计）。 实现上对"不属于本池"与"未对齐到块边界"的地址静默忽略而不是崩溃， 但这不是可依赖的契约，只是把 UB 的后果限制在统计失真。
#### `Reserve`（方法）

```cpp
UInt32 Reserve(UInt32 slabs)
```

批量预分配 slabs 个 slab，用于把"首次分配时的系统调用"提前到初始化阶段。 逐个申请，遇到第一次失败即停止（失败后池仍可用，只是容量没达到预期）。

- 参数 `slabs`：希望追加的 slab 数；0 直接返回 0。
- 返回：实际成功的 slab 数；池无效或内存不足时小于 slabs。
#### `Reset`（方法）

```cpp
void Reset() noexcept
```

归还所有块并释放全部 slab（等价于"清空池"）。可重复调用，对空池无操作。 SlabCount / InUse / FreeChunks 归零，PeakInUse 与 SlabAllocations 是累计值，保留不变；之后可继续 Allocate，会按需重新申请 slab。

#### `Stats`（方法）

```cpp
SlabPoolStats Stats() const noexcept
```

读取当前统计快照（值语义，可安全保存到日志）。

- 返回：统计快照。
#### `ObjectSize`（方法）

```cpp
SizeType ObjectSize() const noexcept
```

构造时请求的对象字节数（未对齐的原始值）。

- 返回：objectSize；池无效时返回 0。
#### `Alignment`（方法）

```cpp
SizeType Alignment() const noexcept
```

块对齐边界；池无效时返回 0。

- 返回：alignment。
#### `TypedSlabPool`（类型）

```cpp
class TypedSlabPool final {
```

把 SlabPool 包装成 T 的对象池：Create 负责 placement new，Destroy 负责 显式析构后归还块。块大小取 sizeof(T)，对齐取 alignof(T)。 单线程语义；接口本身不抛异常（构造 T 抛出的异常被吞掉并返回 nullptr）。

- 类型参数 `T`：对象类型；其析构函数不应抛出。
#### `TypedSlabPool::TypedSlabPool`（方法）

```cpp
explicit TypedSlabPool(UInt32 objectsPerSlab = 64) : pool_(sizeof(T), objectsPerSlab, alignof(T))
```

构造池；不申请内存，首次 Create 时才追加 slab。

- 参数 `objectsPerSlab`：每个 slab 的对象数，必须大于 0，默认 64。
#### `TypedSlabPool::TypedSlabPool`（方法）

```cpp
TypedSlabPool(const TypedSlabPool&)
```

构造 `TypedSlabPool`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TypedSlabPool&`。
#### `TypedSlabPool::operator`（方法）

```cpp
TypedSlabPool& operator=(const TypedSlabPool&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const TypedSlabPool&`。
- 返回：操作结果。
#### `TypedSlabPool::~TypedSlabPool`（方法）

```cpp
~TypedSlabPool() noexcept
```

析构时先对所有仍存活的对象调用其析构函数，再释放全部 slab。 这一行为保证"借出后忘记 Destroy"不会跳过业务析构（但请优先显式 Destroy，因为逐个析构需要遍历每个 slab 的位图）。 注意：析构顺序为 slab 链表顺序（最新 slab 在前）内的块下标升序， 不是创建顺序；若 T 的析构依赖创建顺序，请自行管理生命周期。

#### `TypedSlabPool::Create`（方法）

```cpp
T* Create(TArgs&&... args)
```

借出一个块并在其中构造 T。

- 参数 `args`：转发给 T 的构造函数。
- 类型参数 `TArgs`：构造参数类型。
- 返回：对象地址；池无效、内存不足或 T 的构造抛出异常时返回 nullptr（此时块已归还）。
#### `TypedSlabPool::Destroy`（方法）

```cpp
void Destroy(T* object) noexcept
```

调用 object 的析构函数并归还其块。nullptr 时无操作。

- 参数 `object`：由本池 Create 返回且尚未 Destroy 的对象。
#### `TypedSlabPool::Stats`（方法）

```cpp
SlabPoolStats Stats() const noexcept
```

读取底层池的统计；InUse 即当前存活对象数。

- 返回：统计快照。
#### `TypedSlabPool::LiveCount`（方法）

```cpp
SizeType LiveCount() const noexcept
```

当前存活对象数（已 Create 且未 Destroy）。

- 返回：存活对象个数。
#### `SizeClassPool`（类型）

```cpp
class SizeClassPool final {
```

按 8 / 16 / 32 / 64 / 128 / 256 / 512 / 1024 字节分级的小块分配器： 请求向上归入最小的够用级别，超过 1024 字节的请求直连系统分配。 单线程语义；接口不抛异常，失败返回 nullptr。

- 说明：API 契约：Deallocate 必须传回与 Allocate **完全一致**的 size。 误传的后果： 1. 误传后仍落在同一级别（例如 20 与 24 都归 32 级）—— 行为正确； 2. 落到别的级别（例如 20 传成 40）—— 指针不属于该级别池， SlabPool::Deallocate 会静默忽略，块永远不回池（泄漏），但不崩溃； 3. 大块与小块的 size 互相误传（1024 与 1025）—— 一边是池内指针、 一边是系统指针，属于未定义行为，可能直接破坏堆。 因此 size 必须由调用方保存，不能"猜"。
#### `SizeClassPool::ClassCount`（字段）

```cpp
static constexpr SizeType ClassCount = 8
```

分级数量：8 到 1024 共 8 级。

#### `SizeClassPool::LargestClass`（字段）

```cpp
static constexpr SizeType LargestClass = 1024
```

最大分级字节数；超过它的请求走直分配。

#### `SizeClassPool::SizeClassPool`（方法）

```cpp
explicit SizeClassPool(UInt32 objectsPerSlab = 64) : buckets_
```

构造 8 个分级池；不申请内存，各级在首次使用时各自追加 slab。

- 参数 `objectsPerSlab`：每级每 slab 的块数，必须大于 0，默认 64。
#### `SizeClassPool::SizeClassPool`（方法）

```cpp
SizeClassPool(const SizeClassPool&)
```

构造 `SizeClassPool`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SizeClassPool&`。
#### `SizeClassPool::operator`（方法）

```cpp
SizeClassPool& operator=(const SizeClassPool&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const SizeClassPool&`。
- 返回：操作结果。
#### `SizeClassPool::Allocate`（方法）

```cpp
void* Allocate(SizeType size)
```

借出至少 size 字节的块。size 归入对应级别池；超过 1024 时直接走 系统分配（对齐为 alignof(std::max_align_t)，不支持更大的对齐请求）。

- 参数 `size`：请求字节数；0 返回 nullptr。
- 返回：块地址；内存不足时返回 nullptr。
#### `SizeClassPool::Deallocate`（方法）

```cpp
void Deallocate(void* pointer, SizeType size) noexcept
```

归还由 Allocate(size) 借出的块。size 必须与申请时完全一致， 否则见类注释中的误传后果（泄漏或未定义行为）。

- 参数 `pointer`：块地址；nullptr 时无操作。
- 参数 `size`：申请时的字节数，必须与 Allocate 的实参一致。
#### `SizeClassPool::StatsFor`（方法）

```cpp
SlabPoolStats StatsFor(SizeType size) const
```

读取 size 所属级别的统计。超过最大分级（或 size == 0）时没有对应级别， 返回只填了 ChunkSize（= size）的空统计；直分配次数请查 LargeAllocations()。

- 参数 `size`：请求字节数。
- 返回：该级别的统计快照。
#### `SizeClassPool::SizeClassCount`（方法）

```cpp
SizeType SizeClassCount() const noexcept
```

分级数量，恒为 8（8 / 16 / 32 / 64 / 128 / 256 / 512 / 1024）。

- 返回：分级数。
#### `SizeClassPool::LargeAllocations`（方法）

```cpp
UInt64 LargeAllocations() const noexcept
```

超过最大分级的直分配次数（累计值，Deallocate 不回退）。

- 返回：直分配次数。
## ASL/Memory/SmallBuffer.h

#### `SmallBuffer`（类型）

```cpp
class SmallBuffer final {
```

内联小缓冲：小数据不上堆，超出后升级为堆分配。

- 类型参数 `InlineCapacity`：内联容量（字节）。
#### `SmallBuffer::SmallBuffer`（方法）

```cpp
SmallBuffer() noexcept
```

构造空缓冲（完全内联）。

#### `SmallBuffer::SmallBuffer`（方法）

```cpp
explicit SmallBuffer(SizeType size)
```

构造并调整到指定大小（新增字节清零）。

- 参数 `size`：初始字节数。
#### `SmallBuffer::~SmallBuffer`（方法）

```cpp
~SmallBuffer()
```

析构并释放可能存在的堆缓冲。

#### `SmallBuffer::SmallBuffer`（方法）

```cpp
SmallBuffer(const SmallBuffer& other)
```

禁止拷贝构造（避免隐式大块复制）。

- 参数 `other`：源对象。
#### `SmallBuffer::operator`（方法）

```cpp
SmallBuffer& operator=(const SmallBuffer& other)
```

禁止拷贝赋值。

- 参数 `other`：源对象。
- 返回：自身引用。
#### `SmallBuffer::SmallBuffer`（方法）

```cpp
SmallBuffer(SmallBuffer&& other) noexcept
```

移动构造：把堆块直接转交。

- 参数 `other`：源对象；构造后变为空且内联。
#### `SmallBuffer::operator`（方法）

```cpp
SmallBuffer& operator=(SmallBuffer&& other) noexcept
```

移动赋值。

- 参数 `other`：源对象；赋值后变为空且内联。
- 返回：自身引用。
#### `SmallBuffer::Data`（方法）

```cpp
Byte* Data() noexcept
```

可写数据指针（内联或堆）。

- 返回：指针；Size 为 0 时仍可读，但不应解引用。
#### `SmallBuffer::Data`（方法）

```cpp
const Byte* Data() const noexcept
```

只读数据指针。

- 返回：指针。
#### `SmallBuffer::Size`（方法）

```cpp
SizeType Size() const noexcept
```

当前字节数。

- 返回：字节数。
#### `SmallBuffer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前容量。

- 返回：容量（字节）。
#### `SmallBuffer::IsInline`（方法）

```cpp
bool IsInline() const noexcept
```

是否仍在使用内联存储。

- 返回：内联返回 true。
#### `SmallBuffer::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：Size 为 0 返回 true。
#### `SmallBuffer::AsSpan`（方法）

```cpp
Collections::Span<const Byte> AsSpan() const noexcept
```

只读视图。

- 返回：覆盖 [0, Size) 的 Span。
#### `SmallBuffer::Clear`（方法）

```cpp
void Clear() noexcept
```

清空内容（保留容量与存储状态）。

#### `SmallBuffer::Reserve`（方法）

```cpp
void Reserve(SizeType newCapacity)
```

确保容量至少为指定值。

- 参数 `newCapacity`：目标容量。
#### `SmallBuffer::Resize`（方法）

```cpp
void Resize(SizeType newSize)
```

调整大小（增大时新增字节清零）。

- 参数 `newSize`：目标字节数。
#### `SmallBuffer::Append`（方法）

```cpp
void Append(const Byte* data, SizeType count)
```

追加一段字节。

- 参数 `data`：来源指针（可与自身缓冲重叠时行为未定义）。
- 参数 `count`：字节数。
#### `SmallBuffer::operator`（方法）

```cpp
Byte& operator[](SizeType index) noexcept
```

下标访问（不做越界检查）。

- 参数 `index`：下标。
- 返回：字节引用。
#### `SmallBuffer::operator`（方法）

```cpp
const Byte& operator[](SizeType index) const noexcept
```

下标访问（不做越界检查）。

- 参数 `index`：下标。
- 返回：字节常量引用。