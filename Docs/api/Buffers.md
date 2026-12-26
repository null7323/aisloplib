# ASL API 参考 · Buffers

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 33 |
| 类型 / 别名 | 72 |
| 方法 / 函数 | 595 |
| 字段 | 19 |
| 枚举值 | 6 |
| 符号总数 | 692 |
| 已文档化 | 692 |

## 头文件

- `ASL/Buffers/ArrayBufferWriter.h`
- `ASL/Buffers/ArrayPool.h`
- `ASL/Buffers/ArrayPoolBufferWriter.h`
- `ASL/Buffers/BufferPerfKernels.h`
- `ASL/Buffers/Buffers.h`
- `ASL/Buffers/ByteHistogramLite.h`
- `ASL/Buffers/ByteSwapBlocks.h`
- `ASL/Buffers/MemRotateBlocks.h`
- `ASL/Buffers/MemoryExtensions.h`
- `ASL/Buffers/MemoryPool.h`
- `ASL/Buffers/NibbleSwap.h`
- `ASL/Buffers/OperationStatus.h`
- `ASL/Buffers/RolBytes.h`
- `ASL/Buffers/ScopedBuffer.h`
- `ASL/Buffers/SearchValues.h`
- `ASL/Buffers/Sequence.h`
- `ASL/Buffers/VariableLength.h`
- `ASL/Buffers/XorMaskBytes.h`
- `ASL/Buffers/Binary/Binary.h`
- `ASL/Buffers/Binary/BinaryPrimitives.h`
- `ASL/Buffers/Binary/BitStream.h`
- `ASL/Buffers/Binary/ByteStuffing.h`
- `ASL/Buffers/Binary/Endian.h`
- `ASL/Buffers/Binary/PrimitiveReaderWriter.h`
- `ASL/Buffers/Text/Base16.h`
- `ASL/Buffers/Text/Base32.h`
- `ASL/Buffers/Text/Base58.h`
- `ASL/Buffers/Text/Base64.h`
- `ASL/Buffers/Text/Base64Url.h`
- `ASL/Buffers/Text/QuotedPrintable.h`
- `ASL/Buffers/Text/Text.h`
- `ASL/Buffers/Text/Utf8Formatter.h`
- `ASL/Buffers/Text/Utf8Parser.h`

## ASL/Buffers/ArrayBufferWriter.h

#### `ArrayBufferWriter`（类型）

```cpp
class ArrayBufferWriter {
```

类型 `ArrayBufferWriter`：职责与用法见下列公开成员。

#### `ArrayBufferWriter::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `ArrayBufferWriter::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

别名 `AllocatorType`：等价于声明中的目标类型。

#### `ArrayBufferWriter::DefaultInitialCapacity`（字段）

```cpp
static constexpr SizeType DefaultInitialCapacity = 256
```

未指定初始容量时的默认值（与 .NET 一致）

#### `ArrayBufferWriter::ArrayBufferWriter`（方法）

```cpp
ArrayBufferWriter() : storage(DefaultInitialCapacity)
```

提供 `ArrayBufferWriter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::ArrayBufferWriter`（方法）

```cpp
explicit ArrayBufferWriter(SizeType initialCapacity) : storage(initialCapacity == 0 ? DefaultInitialCapacity : initialCapacity)
```

提供 `ArrayBufferWriter` 相关的功能；具体语义见实现。

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::ArrayBufferWriter`（方法）

```cpp
ArrayBufferWriter(const ArrayBufferWriter&)
```

构造 `ArrayBufferWriter`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ArrayBufferWriter&`。
#### `ArrayBufferWriter::operator`（方法）

```cpp
ArrayBufferWriter& operator=(const ArrayBufferWriter&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ArrayBufferWriter::ArrayBufferWriter`（方法）

```cpp
ArrayBufferWriter(ArrayBufferWriter&&) noexcept
```

构造 `ArrayBufferWriter`：按参数初始化实例。

- 参数 `arg1`：输入参数 `ArrayBufferWriter&&`。
#### `ArrayBufferWriter::operator`（方法）

```cpp
ArrayBufferWriter& operator=(ArrayBufferWriter&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ArrayBufferWriter::GetSpan`（方法）

```cpp
Collections::Span<T> GetSpan(SizeType sizeHint = 1)
```

拿一段至少 sizeHint 个元素的可写区域（超出末尾的部分不算已写入）

- 参数 `sizeHint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::Advance`（方法）

```cpp
void Advance(SizeType count)
```

提交已写入的元素个数

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::Write`（方法）

```cpp
void Write(Collections::Span<const T> data)
```

直接写一段（GetSpan + memcpy + Advance 的合并版）

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::Write`（方法）

```cpp
void Write(T value)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::WrittenCount`（方法）

```cpp
SizeType WrittenCount() const noexcept
```

提供 `WrittenCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ArrayBufferWriter::FreeCapacity`（方法）

```cpp
SizeType FreeCapacity() const noexcept
```

提供 `FreeCapacity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::WrittenSpan`（方法）

```cpp
Collections::Span<const T> WrittenSpan() const noexcept
```

已写入内容（不拷贝）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::Data`（方法）

```cpp
T* Data() noexcept
```

提供 `Data` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::Data`（方法）

```cpp
const T* Data() const noexcept
```

提供 `Data` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::Clear`（方法）

```cpp
void Clear() noexcept
```

只把写入位置归零，容量保留（下一次写入不再分配）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::Reset`（方法）

```cpp
void Reset(SizeType newCapacity = 0)
```

释放底层数组；newCapacity > 0 时同时申请一块新数组

- 参数 `newCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayBufferWriter::TrimExcess`（方法）

```cpp
void TrimExcess()
```

把容量收缩到恰好等于已写入长度（省内存；之后一次写入就可能要扩容）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Buffers/ArrayPool.h

#### `ArrayPool`（类型）

```cpp
class ArrayPool {
```

类型 `ArrayPool`：职责与用法见下列公开成员。

#### `ArrayPool::MinBucketShift`（字段）

```cpp
static constexpr SizeType MinBucketShift = 4
```

最小桶：16 个元素；最大桶：16 << (BucketCount-1)

#### `ArrayPool::BucketCount`（字段）

```cpp
static constexpr SizeType BucketCount = 17
```

保存 `BucketCount` 的状态；类型与取值范围见声明。

#### `ArrayPool::Shared`（方法）

```cpp
static ArrayPool& Shared()
```

进程级共享池（每种 <T, Allocator> 组合一个）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::ArrayPool`（方法）

```cpp
ArrayPool()
```

提供 `ArrayPool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::~ArrayPool`（方法）

```cpp
~ArrayPool()
```

提供 `~ArrayPool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::ArrayPool`（方法）

```cpp
ArrayPool(const ArrayPool&)
```

构造 `ArrayPool`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ArrayPool&`。
#### `ArrayPool::operator`（方法）

```cpp
ArrayPool& operator=(const ArrayPool&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ArrayPool::Rent`（方法）

```cpp
T* Rent(SizeType minimumLength)
```

提供 `Rent` 相关的功能；具体语义见实现。

- 参数 `minimumLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::Rent`（方法）

```cpp
T* Rent(SizeType minimumLength, SizeType& actualLength)
```

提供 `Rent` 相关的功能；具体语义见实现。

- 参数 `minimumLength`：其类型与用途由方法签名决定。
- 参数 `actualLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::RentSpan`（方法）

```cpp
Collections::Span<T> RentSpan(SizeType minimumLength)
```

租一段并同时把长度包成 Span（避免"忘了长度"这类错误）

- 参数 `minimumLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::Return`（方法）

```cpp
void Return(T* array, SizeType length)
```

归还；length 必须是 Rent 时得到的实际长度

- 参数 `array`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::ReturnSpan`（方法）

```cpp
void ReturnSpan(Collections::Span<T> span)
```

提供 `ReturnSpan` 相关的功能；具体语义见实现。

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::CachedCount`（方法）

```cpp
SizeType CachedCount()
```

当前缓存的数组总数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::Trim`（方法）

```cpp
void Trim() noexcept
```

释放所有缓存（池本身仍可用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPool::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

池的分配器类型（便于调用方做 static_assert 或进一步重绑定）

## ASL/Buffers/ArrayPoolBufferWriter.h

#### `ArrayPoolBufferWriter`（类型）

```cpp
class ArrayPoolBufferWriter {
```

类型 `ArrayPoolBufferWriter`：职责与用法见下列公开成员。

#### `ArrayPoolBufferWriter::PoolType`（别名）

```cpp
using PoolType = ArrayPool<T, Allocator>
```

别名 `PoolType`：等价于声明中的目标类型。

#### `ArrayPoolBufferWriter::ArrayPoolBufferWriter`（方法）

```cpp
explicit ArrayPoolBufferWriter(SizeType initialCapacity = 256) : pool(&PoolType::Shared()) , buffer(nullptr) , capacity(0) , written(0)
```

用共享池

- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolBufferWriter::ArrayPoolBufferWriter`（方法）

```cpp
ArrayPoolBufferWriter(PoolType& customPool, SizeType initialCapacity = 256) : pool(&customPool) , buffer(nullptr) , capacity(0) , written(0)
```

用指定的池实例（池的生命周期必须覆盖本对象）

- 参数 `customPool`：其类型与用途由方法签名决定。
- 参数 `initialCapacity`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolBufferWriter::~ArrayPoolBufferWriter`（方法）

```cpp
~ArrayPoolBufferWriter()
```

提供 `~ArrayPoolBufferWriter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolBufferWriter::ArrayPoolBufferWriter`（方法）

```cpp
ArrayPoolBufferWriter(const ArrayPoolBufferWriter&)
```

构造 `ArrayPoolBufferWriter`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ArrayPoolBufferWriter&`。
#### `ArrayPoolBufferWriter::operator`（方法）

```cpp
ArrayPoolBufferWriter& operator=(const ArrayPoolBufferWriter&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ArrayPoolBufferWriter::GetSpan`（方法）

```cpp
Collections::Span<T> GetSpan(SizeType sizeHint = 1)
```

取一段至少 sizeHint 个元素的可写区域；不足时自动扩容

- 参数 `sizeHint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolBufferWriter::Advance`（方法）

```cpp
void Advance(SizeType count)
```

提交已经写入的元素个数

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolBufferWriter::Write`（方法）

```cpp
void Write(const T* data, SizeType count)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolBufferWriter::WrittenSpan`（方法）

```cpp
Collections::Span<const T> WrittenSpan() const noexcept
```

提供 `WrittenSpan` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolBufferWriter::WrittenCount`（方法）

```cpp
SizeType WrittenCount() const noexcept
```

提供 `WrittenCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolBufferWriter::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ArrayPoolBufferWriter::Clear`（方法）

```cpp
void Clear() noexcept
```

清空已写内容（保留底层缓冲，供下一轮复用）

- 返回：返回计数、长度或容量；空对象返回 0。
## ASL/Buffers/BufferPerfKernels.h

#### `BufferPerfKernels`（类型）

```cpp
class BufferPerfKernels final {
```

缓冲视图扫描与编码内核。

#### `BufferPerfKernels::BufferPerfKernels`（方法）

```cpp
BufferPerfKernels()
```

静态类，禁止实例化。

#### `BufferPerfKernels::BufferPerfKernelsCountByte`（方法）

```cpp
static SizeType BufferPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `BufferPerfKernels::BufferPerfKernelsEncodeHex`（方法）

```cpp
static void BufferPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
#### `BufferPerfKernels::BufferPerfKernelsHash64`（方法）

```cpp
static UInt64 BufferPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Buffers/Buffers.h

#### `BufferDiff`（类型）

```cpp
class BufferDiff final {
```

字节缓冲差异与重叠长度计算工具。

#### `BufferDiff::BufferDiff`（方法）

```cpp
BufferDiff()
```

静态类，禁止实例化。

#### `BufferDiff::CommonPrefix`（方法）

```cpp
static SizeType CommonPrefix(const UInt8* left, SizeType leftLength, const UInt8* right, SizeType rightLength) noexcept
```

计算两个缓冲的公共前缀字节数。

- 参数 `left`：左缓冲。
- 参数 `leftLength`：左字节数。
- 参数 `right`：右缓冲。
- 参数 `rightLength`：右字节数。
- 返回：公共前缀长度；空指针按长度 0 处理。
#### `BufferDiff::CommonSuffix`（方法）

```cpp
static SizeType CommonSuffix(const UInt8* left, SizeType leftLength, const UInt8* right, SizeType rightLength) noexcept
```

计算两个缓冲的公共后缀字节数。

- 参数 `left`：左缓冲。
- 参数 `leftLength`：左字节数。
- 参数 `right`：右缓冲。
- 参数 `rightLength`：右字节数。
- 返回：公共后缀长度；空指针按长度 0 处理。
#### `BufferDiff::FirstDifference`（方法）

```cpp
static SizeType FirstDifference(const UInt8* left, SizeType leftLength, const UInt8* right, SizeType rightLength) noexcept
```

返回两个缓冲首个不同字节的位置。

- 参数 `left`：左缓冲。
- 参数 `leftLength`：左字节数。
- 参数 `right`：右缓冲。
- 参数 `rightLength`：右字节数。
- 返回：首个不同下标；一方为另一方前缀时返回较短长度。
#### `BufferDiff::Equal`（方法）

```cpp
static bool Equal(const UInt8* left, SizeType leftLength, const UInt8* right, SizeType rightLength) noexcept
```

判断两个缓冲长度与内容是否完全相等。

- 参数 `left`：左缓冲。
- 参数 `leftLength`：左字节数。
- 参数 `right`：右缓冲。
- 参数 `rightLength`：右字节数。
- 返回：完全相等返回 true；两个空缓冲视为相等。
#### `BufferDiff::SuffixPrefixOverlap`（方法）

```cpp
static SizeType SuffixPrefixOverlap(const UInt8* left, SizeType leftLength, const UInt8* right, SizeType rightLength) noexcept
```

计算左缓冲后缀与右缓冲前缀的最大重叠长度。

- 参数 `left`：左缓冲。
- 参数 `leftLength`：左字节数。
- 参数 `right`：右缓冲。
- 参数 `rightLength`：右字节数。
- 返回：最大重叠字节数；无重叠或空指针返回 0。
#### `BufferDiff::AsciiWhitespaceCount`（方法）

```cpp
static SizeType AsciiWhitespaceCount(const char* data, SizeType length) noexcept
```

统计 ASCII 空白字符个数（空格与 0x09 到 0x0D）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：空白个数。
#### `BufferDiff::AsciiDigitCount`（方法）

```cpp
static SizeType AsciiDigitCount(const char* data, SizeType length) noexcept
```

统计 ASCII 十进制数字个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：数字个数。
#### `BufferDiff::AsciiLowerCount`（方法）

```cpp
static SizeType AsciiLowerCount(const char* data, SizeType length) noexcept
```

统计 ASCII 小写字母个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：小写字母个数。
#### `BufferDiff::IsAllAscii`（方法）

```cpp
static bool IsAllAscii(const char* data, SizeType length) noexcept
```

判定字节序列是否全部为 ASCII（非 0x80 以上字节）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：全部为 ASCII 返回 true。
#### `BufferDiff::AsciiWordCount`（方法）

```cpp
static SizeType AsciiWordCount(const char* data, SizeType length) noexcept
```

按 ASCII 字母数字分段统计词数（连续非字母数字视为分隔）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：词数。
#### `BufferRepeat`（类型）

```cpp
class BufferRepeat final {
```

周期缓冲填充与周期长度计算工具。

#### `BufferRepeat::BufferRepeat`（方法）

```cpp
BufferRepeat()
```

静态类，禁止实例化。

#### `BufferRepeat::Repeat`（方法）

```cpp
static SizeType Repeat(UInt8* destination, SizeType length, const UInt8* pattern, SizeType patternLength) noexcept
```

把模式重复写入目标缓冲，末尾不足一个周期时截断。

- 参数 `destination`：目标缓冲。
- 参数 `length`：要写入的字节数。
- 参数 `pattern`：周期模式。
- 参数 `patternLength`：模式长度，必须大于 0。
- 返回：写入字节数（等于 length）；参数非法返回 0。
#### `BufferRepeat::MinimalPeriod`（方法）

```cpp
static SizeType MinimalPeriod(const UInt8* data, SizeType length)
```

计算缓冲的最小周期长度（允许末尾为不完整周期）。

- 参数 `data`：缓冲。
- 参数 `length`：字节数。
- 返回：最小周期；空缓冲返回 0。
#### `BufferRepeat::IsRepeating`（方法）

```cpp
static bool IsRepeating(const UInt8* data, SizeType length, SizeType unitLength) noexcept
```

判断缓冲是否由长度 unitLength 的重复单元组成。

- 参数 `data`：缓冲。
- 参数 `length`：字节数。
- 参数 `unitLength`：单元长度，必须为 0 到 length 之间。
- 返回：每个字节都等于 data[i % unitLength] 时返回 true。
#### `BufferRepeat::Fill`（方法）

```cpp
static SizeType Fill(UInt8* destination, SizeType length, UInt8 value) noexcept
```

用单字节值填充整个缓冲。

- 参数 `destination`：目标缓冲。
- 参数 `length`：字节数。
- 参数 `value`：填充字节。
- 返回：写入字节数；空指针返回 0。
#### `BytePattern`（类型）

```cpp
class BytePattern final {
```

字节缓冲查找、周期填充与异或工具。

#### `BytePattern::BytePattern`（方法）

```cpp
BytePattern()
```

静态类，禁止实例化。

#### `BytePattern::FindByte`（方法）

```cpp
static SizeType FindByte(const UInt8* data, SizeType length, UInt8 value) noexcept
```

查找指定字节首次出现位置。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 参数 `value`：目标字节。
- 返回：首次出现的下标；未找到或空缓冲返回 length。
#### `BytePattern::FindAny`（方法）

```cpp
static SizeType FindAny(const UInt8* data, SizeType length, const UInt8* needles, SizeType needleCount) noexcept
```

查找任意目标字节首次出现位置（目标集合构建 256 项位图）。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 参数 `needles`：目标字节数组。
- 参数 `needleCount`：目标字节个数。
- 返回：首次命中下标；未命中、空输入或空集合返回 length。
#### `BytePattern::CountByte`（方法）

```cpp
static SizeType CountByte(const UInt8* data, SizeType length, UInt8 value) noexcept
```

统计指定字节在缓冲中的出现次数。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 参数 `value`：目标字节。
- 返回：出现次数；空缓冲返回 0。
#### `BytePattern::FillPattern`（方法）

```cpp
static SizeType FillPattern(UInt8* destination, SizeType length, const UInt8* pattern, SizeType patternLength) noexcept
```

用周期模式重复填充目标缓冲。

- 参数 `destination`：目标缓冲。
- 参数 `length`：目标字节数。
- 参数 `pattern`：周期模式字节。
- 参数 `patternLength`：模式长度，必须大于 0。
- 返回：写入字节数（等于 length）；参数非法返回 0。
#### `BytePattern::CheckPattern`（方法）

```cpp
static bool CheckPattern(const UInt8* data, SizeType length, const UInt8* pattern, SizeType patternLength) noexcept
```

检查缓冲是否完全由周期模式重复组成（末周期可截断）。

- 参数 `data`：待检查缓冲。
- 参数 `length`：字节数。
- 参数 `pattern`：周期模式字节。
- 参数 `patternLength`：模式长度，必须大于 0。
- 返回：完全匹配返回 true；参数非法或空模式返回 false。
#### `BytePattern::Reverse`（方法）

```cpp
static void Reverse(UInt8* data, SizeType length) noexcept
```

原地反转字节顺序。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
#### `BytePattern::XorInPlace`（方法）

```cpp
static SizeType XorInPlace(UInt8* data, SizeType length, UInt8 key) noexcept
```

原地用单字节密钥异或缓冲。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 参数 `key`：异或密钥。
- 返回：处理的字节数；空指针返回 0。
#### `BytePattern::VarintSize`（方法）

```cpp
static SizeType VarintSize(UInt64 value) noexcept
```

LEB128 变长编码所需字节数。

- 参数 `value`：待编码无符号整数。
- 返回：字节数（1 到 10）。
#### `BytePattern::VarintEncode`（方法）

```cpp
static SizeType VarintEncode(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

把无符号整数写入 LEB128 变长字节流。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `BytePattern::VarintDecode`（方法）

```cpp
static SizeType VarintDecode(const UInt8* data, SizeType length, UInt64& value) noexcept
```

解码 LEB128 变长无符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
#### `BytePattern::SignedVarintEncode`（方法）

```cpp
static SizeType SignedVarintEncode(Int64 value, UInt8* output, SizeType capacity) noexcept
```

ZigZag + LEB128 编码有符号整数。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `BytePattern::SignedVarintDecode`（方法）

```cpp
static SizeType SignedVarintDecode(const UInt8* data, SizeType length, Int64& value) noexcept
```

解码 ZigZag + LEB128 有符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
#### `ByteReader`（类型）

```cpp
class ByteReader final {
```

顺序读取定宽整数的边界安全游标。

#### `ByteReader::Cursor`（类型）

```cpp
struct Cursor {
```

读取状态：源字节视图与当前偏移。

#### `ByteReader::Cursor::Source`（字段）

```cpp
StringView Source
```

待读取的完整字节缓冲。

#### `ByteReader::Cursor::Offset`（字段）

```cpp
SizeType Offset
```

下一个待读字节偏移。

#### `ByteReader::ByteReader`（方法）

```cpp
ByteReader()
```

静态类，禁止实例化。

#### `ByteReader::Begin`（方法）

```cpp
static Cursor Begin(StringView source) noexcept
```

创建指向缓冲起点的读取游标。

- 参数 `source`：源字节缓冲。
- 返回：初始游标。
#### `ByteReader::Remaining`（方法）

```cpp
static SizeType Remaining(const Cursor& cursor) noexcept
```

剩余未读字节数。

- 参数 `cursor`：读取游标。
- 返回：Source.Length() - Offset（Offset 超界时为 0）。
#### `ByteReader::ReadU8`（方法）

```cpp
static bool ReadU8(Cursor& cursor, UInt8& value) noexcept
```

读取 1 字节。

- 参数 `cursor`：读写游标。
- 参数 `value`：成功时写入值；失败保持不变。
- 返回：成功返回 true；剩余不足返回 false。
#### `ByteReader::ReadU16LE`（方法）

```cpp
static bool ReadU16LE(Cursor& cursor, UInt16& value) noexcept
```

读取小端 16 位整数。

- 参数 `cursor`：读写游标。
- 参数 `value`：成功时写入值；失败保持不变。
- 返回：成功返回 true；剩余不足返回 false。
#### `ByteReader::ReadU16BE`（方法）

```cpp
static bool ReadU16BE(Cursor& cursor, UInt16& value) noexcept
```

读取大端 16 位整数。

- 参数 `cursor`：读写游标。
- 参数 `value`：成功时写入值；失败保持不变。
- 返回：成功返回 true；剩余不足返回 false。
#### `ByteReader::ReadU32LE`（方法）

```cpp
static bool ReadU32LE(Cursor& cursor, UInt32& value) noexcept
```

读取小端 32 位整数。

- 参数 `cursor`：读写游标。
- 参数 `value`：成功时写入值；失败保持不变。
- 返回：成功返回 true；剩余不足返回 false。
#### `ByteReader::ReadU32BE`（方法）

```cpp
static bool ReadU32BE(Cursor& cursor, UInt32& value) noexcept
```

读取大端 32 位整数。

- 参数 `cursor`：读写游标。
- 参数 `value`：成功时写入值；失败保持不变。
- 返回：成功返回 true；剩余不足返回 false。
#### `ByteReader::ReadU64LE`（方法）

```cpp
static bool ReadU64LE(Cursor& cursor, UInt64& value) noexcept
```

读取小端 64 位整数。

- 参数 `cursor`：读写游标。
- 参数 `value`：成功时写入值；失败保持不变。
- 返回：成功返回 true；剩余不足返回 false。
#### `ByteReader::ReadU64BE`（方法）

```cpp
static bool ReadU64BE(Cursor& cursor, UInt64& value) noexcept
```

读取大端 64 位整数。

- 参数 `cursor`：读写游标。
- 参数 `value`：成功时写入值；失败保持不变。
- 返回：成功返回 true；剩余不足返回 false。
#### `ByteReader::ReadBytes`（方法）

```cpp
static bool ReadBytes(Cursor& cursor, SizeType count, StringView& bytes) noexcept
```

读取原始字节切片视图。

- 参数 `cursor`：读写游标。
- 参数 `count`：要读取的字节数。
- 参数 `bytes`：成功时写入切片视图；失败保持不变。
- 返回：剩余字节足够返回 true。
#### `ByteReader::Skip`（方法）

```cpp
static bool Skip(Cursor& cursor, SizeType count) noexcept
```

跳过指定字节数。

- 参数 `cursor`：读写游标。
- 参数 `count`：要跳过的字节数。
- 返回：剩余字节足够并完成推进返回 true；否则游标不变。
#### `ByteSwap`（类型）

```cpp
class ByteSwap final {
```

16/32/64 位整数字节序翻转工具。

#### `ByteSwap::ByteSwap`（方法）

```cpp
ByteSwap()
```

静态类，禁止实例化。

#### `ByteSwap::Swap16`（方法）

```cpp
static UInt16 Swap16(UInt16 value) noexcept
```

翻转 16 位整数的高低字节。

- 参数 `value`：输入值。
- 返回：字节序翻转后的值。
#### `ByteSwap::Swap32`（方法）

```cpp
static UInt32 Swap32(UInt32 value) noexcept
```

翻转 32 位整数的四个字节。

- 参数 `value`：输入值。
- 返回：字节序翻转后的值。
#### `ByteSwap::Swap64`（方法）

```cpp
static UInt64 Swap64(UInt64 value) noexcept
```

翻转 64 位整数的八个字节。

- 参数 `value`：输入值。
- 返回：字节序翻转后的值。
#### `ByteSwap::Swap16Array`（方法）

```cpp
static SizeType Swap16Array(UInt16* values, SizeType count) noexcept
```

原地翻转 16 位整型数组的每个元素。

- 参数 `values`：数组首地址。
- 参数 `count`：元素个数。
- 返回：处理的元素个数；空指针返回 0。
#### `ByteSwap::Swap32Array`（方法）

```cpp
static SizeType Swap32Array(UInt32* values, SizeType count) noexcept
```

原地翻转 32 位整型数组的每个元素。

- 参数 `values`：数组首地址。
- 参数 `count`：元素个数。
- 返回：处理的元素个数；空指针返回 0。
#### `ByteSwap::Swap64Array`（方法）

```cpp
static SizeType Swap64Array(UInt64* values, SizeType count) noexcept
```

原地翻转 64 位整型数组的每个元素。

- 参数 `values`：数组首地址。
- 参数 `count`：元素个数。
- 返回：处理的元素个数；空指针返回 0。
#### `ByteSwap::WelfordUpdate`（方法）

```cpp
static void WelfordUpdate(double& mean, double& m2, SizeType& count, double sample) noexcept
```

Welford 单遍在线方差状态更新（数值稳定）。

- 参数 `mean`：当前均值（原地更新）。
- 参数 `m2`：平方差累加（原地更新）。
- 参数 `count`：样本数（原地更新）。
- 参数 `sample`：新样本。
- 返回：无返回值。
#### `ByteSwap::WelfordVariance`（方法）

```cpp
static double WelfordVariance(double m2, SizeType count) noexcept
```

由 Welford 状态得到样本方差。

- 参数 `m2`：平方差累加。
- 参数 `count`：样本数。
- 返回：样本方差；样本不足两个返回 0。
#### `ByteSwap::ApproxQuantile`（方法）

```cpp
static double ApproxQuantile(const double* data, SizeType length, double quantile) noexcept
```

最近秩分位数近似（要求输入已排序，不做插值）。

- 参数 `data`：已排序数组。
- 参数 `length`：元素个数。
- 参数 `quantile`：分位比例，0 到 1。
- 返回：近似分位数；空数组返回 0。
#### `ByteSwap::StreamingEma`（方法）

```cpp
static double StreamingEma(double& ema, double sample, double alpha) noexcept
```

单遍指数移动平均更新（alpha 在 0 到 1 之间）。

- 参数 `ema`：当前 EMA（原地更新）。
- 参数 `sample`：新样本。
- 参数 `alpha`：平滑系数。
- 返回：更新后的 EMA。
#### `ByteSwap::MinMaxScan`（方法）

```cpp
static void MinMaxScan(const double* data, SizeType length, double& low, double& high) noexcept
```

单遍扫描同时给出最小值和最大值。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `low`：输出最小值。
- 参数 `high`：输出最大值。
- 返回：无返回值；空数组输出 0。
#### `ByteWriter`（类型）

```cpp
class ByteWriter final {
```

向字符串追加定宽整数的快速写出工具。

#### `ByteWriter::ByteWriter`（方法）

```cpp
ByteWriter()
```

静态类，禁止实例化。

#### `ByteWriter::AppendU8`（方法）

```cpp
static void AppendU8(String& output, UInt8 value)
```

追加 1 个字节。

- 参数 `output`：目标缓冲。
- 参数 `value`：字节值。
#### `ByteWriter::AppendU16LE`（方法）

```cpp
static void AppendU16LE(String& output, UInt16 value)
```

追加小端 16 位整数。

- 参数 `output`：目标缓冲。
- 参数 `value`：待写入值。
#### `ByteWriter::AppendU16BE`（方法）

```cpp
static void AppendU16BE(String& output, UInt16 value)
```

追加大端 16 位整数。

- 参数 `output`：目标缓冲。
- 参数 `value`：待写入值。
#### `ByteWriter::AppendU32LE`（方法）

```cpp
static void AppendU32LE(String& output, UInt32 value)
```

追加小端 32 位整数。

- 参数 `output`：目标缓冲。
- 参数 `value`：待写入值。
#### `ByteWriter::AppendU32BE`（方法）

```cpp
static void AppendU32BE(String& output, UInt32 value)
```

追加大端 32 位整数。

- 参数 `output`：目标缓冲。
- 参数 `value`：待写入值。
#### `ByteWriter::AppendU64LE`（方法）

```cpp
static void AppendU64LE(String& output, UInt64 value)
```

追加小端 64 位整数。

- 参数 `output`：目标缓冲。
- 参数 `value`：待写入值。
#### `ByteWriter::AppendU64BE`（方法）

```cpp
static void AppendU64BE(String& output, UInt64 value)
```

追加大端 64 位整数。

- 参数 `output`：目标缓冲。
- 参数 `value`：待写入值。
#### `ByteWriter::AppendBytes`（方法）

```cpp
static void AppendBytes(String& output, StringView bytes)
```

追加一段原始字节。

- 参数 `output`：目标缓冲。
- 参数 `bytes`：字节视图。
#### `ByteWriter::AppendZeros`（方法）

```cpp
static void AppendZeros(String& output, SizeType count)
```

追加指定个数的零字节。

- 参数 `output`：目标缓冲。
- 参数 `count`：零字节个数。
#### `ByteWriter::PatchU16LE`（方法）

```cpp
static bool PatchU16LE(String& output, SizeType offset, UInt16 value)
```

在指定偏移原位写入小端 16 位整数（用于回填长度/校验）。

- 参数 `output`：已有缓冲。
- 参数 `offset`：起始偏移。
- 参数 `value`：写入值。
- 返回：偏移与长度在范围内返回 true；否则不改缓冲返回 false。
#### `ByteWriter::PatchU32BE`（方法）

```cpp
static bool PatchU32BE(String& output, SizeType offset, UInt32 value)
```

在指定偏移原位写入大端 32 位整数。

- 参数 `output`：已有缓冲。
- 参数 `offset`：起始偏移。
- 参数 `value`：写入值。
- 返回：偏移与长度在范围内返回 true；否则不改缓冲返回 false。
#### `ByteWriter::PatchU32LE`（方法）

```cpp
static bool PatchU32LE(String& output, SizeType offset, UInt32 value)
```

在指定偏移原位写入小端 32 位整数。

- 参数 `output`：已有缓冲。
- 参数 `offset`：起始偏移。
- 参数 `value`：写入值。
- 返回：偏移与长度在范围内返回 true；否则不改缓冲返回 false。
#### `CompareBytes`（类型）

```cpp
class CompareBytes final {
```

字节序列比较（按 8 字节块跳过相同前缀）。

- 说明：相同前缀是常见情形（路径、键名、UTF-8 文本）， 按机器字比较可把"逐字节相等"的判断成本降到 1/8， 命中差异后再用尾随零定位首个不同字节。
#### `CompareBytes::CompareBytes`（方法）

```cpp
CompareBytes()
```

静态类，禁止实例化。

#### `CompareBytes::CommonPrefix`（方法）

```cpp
static SizeType CommonPrefix(const Byte* left, const Byte* right, SizeType count) noexcept
```

计算公共前缀长度。

- 参数 `left`：左缓冲。
- 参数 `right`：右缓冲。
- 参数 `count`：比较的字节数。
- 返回：公共前缀字节数。
#### `CompareBytes::Compare`（方法）

```cpp
static int Compare(const Byte* left, SizeType leftCount, const Byte* right, SizeType rightCount) noexcept
```

三值比较（字典序）。

- 参数 `left`：左缓冲。
- 参数 `right`：右缓冲。
- 参数 `leftCount`：左长度。
- 参数 `rightCount`：右长度。
- 返回：左小返回 -1，相等返回 0，左大返回 1。
#### `CompareBytes::Equal`（方法）

```cpp
static bool Equal(const Byte* left, const Byte* right, SizeType count) noexcept
```

判断两段字节是否完全相同。

- 参数 `left`：左缓冲。
- 参数 `right`：右缓冲。
- 参数 `count`：字节数。
- 返回：相同返回 true。
#### `CompareBytes::Crc32Bitwise`（方法）

```cpp
static UInt32 Crc32Bitwise(const UInt8* data, SizeType length) noexcept
```

逐位 CRC-32（反射多项式 0xEDB88320，无查表内存）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：CRC-32 校验值。
#### `CompareBytes::Crc16Bitwise`（方法）

```cpp
static UInt16 Crc16Bitwise(const UInt8* data, SizeType length) noexcept
```

逐位 CRC-16/IBM（反射多项式 0xA001）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：CRC-16 校验值。
#### `CompareBytes::Adler32Lite`（方法）

```cpp
static UInt32 Adler32Lite(const UInt8* data, SizeType length) noexcept
```

Adler-32 滚动校验（模 65521）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：Adler-32 校验值。
#### `CompareBytes::Fletcher16Lite`（方法）

```cpp
static UInt16 Fletcher16Lite(const UInt8* data, SizeType length) noexcept
```

Fletcher-16 校验（模 255）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：Fletcher-16 校验值。
#### `CompareBytes::Xor8Lite`（方法）

```cpp
static UInt8 Xor8Lite(const UInt8* data, SizeType length) noexcept
```

8 位异或折叠校验（极简完整性检测）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：异或校验字节。
#### `CopySmall`（类型）

```cpp
class CopySmall final {
```

小尺寸（1/2/4/8 字节）复制的分派。

- 说明：长度已知且较小时，按机器字长分派到定长整型读写， 比通用 memcpy 的运行时分支更短；非对齐访问按字节回退。
#### `CopySmall::CopySmall`（方法）

```cpp
CopySmall()
```

静态类，禁止实例化。

#### `CopySmall::Copy`（方法）

```cpp
static SizeType Copy(Byte* destination, const Byte* source, SizeType count) noexcept
```

复制不超过 8 字节的数据。

- 参数 `destination`：目标缓冲。
- 参数 `source`：源缓冲。
- 参数 `count`：字节数（0-8）。
- 返回：实际复制的字节数。
#### `CopySmall::Equals`（方法）

```cpp
static bool Equals(const Byte* left, const Byte* right, SizeType count) noexcept
```

判断两个不超过 8 字节的缓冲是否相等。

- 参数 `left`：左缓冲。
- 参数 `right`：右缓冲。
- 参数 `count`：字节数（0-8）。
- 返回：相等返回 true。
#### `ExpandBits`（类型）

```cpp
class ExpandBits final {
```

把打包位展开为 0/1 字节序列。

- 说明：位图可视化、掩码导出常用"一位一字节"的形式； 展开时先取整字节再按位移出，避免每次测试单个位。
#### `ExpandBits::ExpandBits`（方法）

```cpp
ExpandBits()
```

静态类，禁止实例化。

#### `ExpandBits::Expand8`（方法）

```cpp
static SizeType Expand8(Byte value, Byte* output) noexcept
```

展开单个字节的 8 位。

- 参数 `value`：位字节。
- 参数 `output`：输出 8 个字节。
- 返回：写入的字节数（8）。
#### `ExpandBits::Expand`（方法）

```cpp
static SizeType Expand(const Byte* packed, SizeType bytes, Byte* output) noexcept
```

展开整段打包位（低位在前）。

- 参数 `packed`：打包数据。
- 参数 `bytes`：打包字节数。
- 参数 `output`：输出缓冲，长度不小于 bytes*8。
- 返回：写入的字节数。
#### `ExpandBits::CountSet`（方法）

```cpp
static SizeType CountSet(const Byte* packed, SizeType bytes) noexcept
```

统计展开后 1 的个数。

- 参数 `packed`：打包数据。
- 参数 `bytes`：打包字节数。
- 返回：置位个数。
#### `ExpandBits::At`（方法）

```cpp
static Byte At(const Byte* packed, SizeType bytes, SizeType index) noexcept
```

按位下标取 0/1 字节。

- 参数 `packed`：打包数据。
- 参数 `bytes`：打包字节数。
- 参数 `index`：位下标。
- 返回：0 或 1；越界返回 0。
#### `FillPattern`（类型）

```cpp
class FillPattern final {
```

用短周期模式填充缓冲。

- 说明：先把模式按 2 的幂次倍增扩展到不超过 8 字节，再按机器字写出， 尾部不足一个字的字节逐个补齐；适合位图、掩码与调试图案。
#### `FillPattern::FillPattern`（方法）

```cpp
FillPattern()
```

静态类，禁止实例化。

#### `FillPattern::Fill`（方法）

```cpp
static SizeType Fill(Byte* destination, SizeType count, const Byte* pattern, SizeType patternLength) noexcept
```

用模式重复填充。

- 参数 `destination`：目标缓冲。
- 参数 `count`：字节数。
- 参数 `pattern`：模式字节。
- 参数 `patternLength`：模式长度（1-8）。
- 返回：填充的字节数。
#### `FillPattern::FillByte`（方法）

```cpp
static SizeType FillByte(Byte* destination, SizeType count, Byte value) noexcept
```

用单字节值填充。

- 参数 `destination`：目标缓冲。
- 参数 `count`：字节数。
- 参数 `value`：填充值。
- 返回：填充的字节数。
#### `FillPattern::Matches`（方法）

```cpp
static bool Matches(const Byte* data, SizeType count, const Byte* pattern, SizeType patternLength) noexcept
```

检查缓冲是否为给定模式的周期重复。

- 参数 `data`：缓冲。
- 参数 `count`：字节数。
- 参数 `pattern`：模式。
- 参数 `patternLength`：模式长度。
- 返回：完全匹配返回 true。
#### `FillPattern::Quantize4`（方法）

```cpp
static UInt8 Quantize4(UInt8 value) noexcept
```

将 8 位通道量化到 16 级近似色阶（损失色深）。

- 参数 `value`：输入通道值。
- 返回：量化后的通道值。
#### `FillPattern::Quantize5`（方法）

```cpp
static UInt8 Quantize5(UInt8 value) noexcept
```

将 8 位通道量化到 32 级近似色阶（损失色深）。

- 参数 `value`：输入通道值。
- 返回：量化后的通道值。
#### `FillPattern::ApproxSrgbLuma`（方法）

```cpp
static UInt8 ApproxSrgbLuma(UInt8 red, UInt8 green, UInt8 blue) noexcept
```

定点近似感知亮度（77R + 150G + 29B 右移 8 位）。

- 参数 `red`：红通道。
- 参数 `green`：绿通道。
- 参数 `blue`：蓝通道。
- 返回：近似亮度（0 到 255）。
#### `FillPattern::BlendHalf`（方法）

```cpp
static UInt16 BlendHalf(UInt16 left, UInt16 right) noexcept
```

无溢出取平均（适合 16 位通道或深度值）。

- 参数 `left`：左侧值。
- 参数 `right`：右侧值。
- 返回：平均值。
#### `FillPattern::ApproxDecibel`（方法）

```cpp
static double ApproxDecibel(double ratio) noexcept
```

基于 2 的对数近似分贝值（20*log10(ratio)，约 1e-3 误差）。

- 参数 `ratio`：正幅值比。
- 返回：近似分贝值；非正数返回 -300。
#### `PackBitsOps`（类型）

```cpp
class PackBitsOps final {
```

把 0/1 字节序列打包成位。

- 说明：每个输入字节只取最低位；按 8 个一组累加，尾部不足一组时补零， 因此输出长度恒为 (count+7)/8，调用方可以精确分配。
#### `PackBitsOps::PackBitsOps`（方法）

```cpp
PackBitsOps()
```

静态类，禁止实例化。

#### `PackBitsOps::PackedSize`（方法）

```cpp
static SizeType PackedSize(SizeType count) noexcept
```

所需输出字节数。

- 参数 `count`：输入元素个数。
- 返回：(count+7)/8。
#### `PackBitsOps::Pack`（方法）

```cpp
static SizeType Pack(const Byte* values, SizeType count, Byte* output, SizeType capacity) noexcept
```

打包 0/1 序列（低位在前）。

- 参数 `values`：输入序列。
- 参数 `count`：元素个数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：输出容量（字节）。
- 返回：写入字节数；容量不足返回 0。
#### `PackBitsOps::SetBit`（方法）

```cpp
static bool SetBit(Byte* data, SizeType bytes, SizeType index) noexcept
```

设置指定位。

- 参数 `data`：位缓冲。
- 参数 `bytes`：缓冲字节数。
- 参数 `index`：位下标。
- 返回：写入成功返回 true。
#### `PackBitsOps::ClearBit`（方法）

```cpp
static bool ClearBit(Byte* data, SizeType bytes, SizeType index) noexcept
```

清除指定位。

- 参数 `data`：位缓冲。
- 参数 `bytes`：缓冲字节数。
- 参数 `index`：位下标。
- 返回：操作成功返回 true。
#### `PackBitsOps::TestBit`（方法）

```cpp
static Byte TestBit(const Byte* data, SizeType bytes, SizeType index) noexcept
```

读取指定位。

- 参数 `data`：位缓冲。
- 参数 `bytes`：缓冲字节数。
- 参数 `index`：位下标。
- 返回：0 或 1；越界返回 0。
#### `ZeroRegions`（类型）

```cpp
class ZeroRegions final {
```

把多个不连续区间清零（按 8 字节字写）。

- 说明：回收/复位场景常需要清掉若干互不相邻的区段；合并相邻区间后再按字写， 避免对每个区间各调用一次 memset 的函数调用与对齐处理开销。
#### `ZeroRegions::Region`（类型）

```cpp
struct Region {
```

半开区间 [Offset, Offset+Length)。

#### `ZeroRegions::Region::Offset`（字段）

```cpp
SizeType Offset
```

起始偏移。

#### `ZeroRegions::Region::Length`（字段）

```cpp
SizeType Length
```

字节数。

#### `ZeroRegions::ZeroRegions`（方法）

```cpp
ZeroRegions()
```

静态类，禁止实例化。

#### `ZeroRegions::Zero`（方法）

```cpp
static SizeType Zero(Byte* buffer, SizeType bufferSize, const Region* regions, SizeType count) noexcept
```

清零若干区间（要求按 Offset 升序、互不重叠）。

- 参数 `buffer`：缓冲。
- 参数 `bufferSize`：缓冲总长度。
- 参数 `regions`：区间数组。
- 参数 `count`：区间个数。
- 返回：实际清零的字节数。
#### `ZeroRegions::ZeroMerged`（方法）

```cpp
static SizeType ZeroMerged(Byte* buffer, SizeType bufferSize, Region* regions, SizeType count) noexcept
```

合并相邻/重叠区间后清零。

- 参数 `buffer`：缓冲。
- 参数 `bufferSize`：缓冲总长度。
- 参数 `regions`：区间数组（会被就地排序）。
- 参数 `count`：区间个数。
- 返回：实际清零的字节数。
## ASL/Buffers/ByteHistogramLite.h

#### `ByteHistogramLite`（类型）

```cpp
class ByteHistogramLite final {
```

字节直方图统计。

#### `ByteHistogramLite::ByteHistogramLite`（方法）

```cpp
ByteHistogramLite()
```

静态类，禁止实例化。

#### `ByteHistogramLite::Count`（方法）

```cpp
static void Count(const UInt8* data, SizeType length, SizeType histogram[256]) noexcept
```

统计字节频数到 256 项直方图（调用方负责清零）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `histogram`：输出直方图。
- 返回：无返回值。
#### `ByteHistogramLite::Distinct`（方法）

```cpp
static SizeType Distinct(const UInt8* data, SizeType length) noexcept
```

统计不同字节值的个数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：不同字节个数。
#### `ByteHistogramLite::MostCommon`（方法）

```cpp
static UInt8 MostCommon(const UInt8* data, SizeType length) noexcept
```

返回出现次数最多的字节；相等时取较小值，空输入返回 0。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：众数字节。
#### `ByteHistogramLite::CountZero`（方法）

```cpp
static SizeType CountZero(const UInt8* data, SizeType length) noexcept
```

统计值为 0 的字节个数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：零字节个数。
## ASL/Buffers/ByteSwapBlocks.h

#### `ByteSwapBlocks`（类型）

```cpp
class ByteSwapBlocks final {
```

定宽元素数组的就地字节序交换。

- 说明：逐元素做位拼接翻转，长度按元素而非字节计； 对从大端文件读入的整型数组，可以一次转换整块数据。
#### `ByteSwapBlocks::ByteSwapBlocks`（方法）

```cpp
ByteSwapBlocks()
```

静态类，禁止实例化。

#### `ByteSwapBlocks::Swap16`（方法）

```cpp
static SizeType Swap16(UInt16* data, SizeType count) noexcept
```

就地交换 16 位数组。

- 参数 `data`：数据。
- 参数 `count`：元素个数。
- 返回：处理的元素个数。
#### `ByteSwapBlocks::Swap32`（方法）

```cpp
static SizeType Swap32(UInt32* data, SizeType count) noexcept
```

就地交换 32 位数组。

- 参数 `data`：数据。
- 参数 `count`：元素个数。
- 返回：处理的元素个数。
#### `ByteSwapBlocks::Swap64`（方法）

```cpp
static SizeType Swap64(UInt64* data, SizeType count) noexcept
```

就地交换 64 位数组。

- 参数 `data`：数据。
- 参数 `count`：元素个数。
- 返回：处理的元素个数。
#### `ByteSwapBlocks::IsLittleEndian`（方法）

```cpp
static bool IsLittleEndian() noexcept
```

判断主机是否小端（供调用方决定是否需要交换）。

- 返回：小端返回 true。
## ASL/Buffers/MemRotateBlocks.h

#### `MemRotateBlocks`（类型）

```cpp
class MemRotateBlocks final {
```

字节序列的循环移位（三次反转）。

- 说明：左移 k 字节 = 反转前 k、反转剩余、整体反转；除输入外不需要额外空间， 适合环形缓冲区与抓包数据的对齐操作。
#### `MemRotateBlocks::MemRotateBlocks`（方法）

```cpp
MemRotateBlocks()
```

静态类，禁止实例化。

#### `MemRotateBlocks::RotateLeft`（方法）

```cpp
static SizeType RotateLeft(Byte* data, SizeType length, SizeType shift) noexcept
```

左移（向低地址方向）若干字节。

- 参数 `data`：缓冲。
- 参数 `length`：字节数。
- 参数 `shift`：左移字节数（自动取模）。
- 返回：实际移动的字节数。
#### `MemRotateBlocks::RotateRight`（方法）

```cpp
static SizeType RotateRight(Byte* data, SizeType length, SizeType shift) noexcept
```

右移若干字节。

- 参数 `data`：缓冲。
- 参数 `length`：字节数。
- 参数 `shift`：右移字节数（自动取模）。
- 返回：实际移动的字节数。
#### `MemRotateBlocks::Reverse`（方法）

```cpp
static SizeType Reverse(Byte* data, SizeType begin, SizeType end) noexcept
```

反转区间 [begin, end)。

- 参数 `data`：缓冲。
- 参数 `begin`：起点。
- 参数 `end`：终点（不含）。
- 返回：交换次数。
#### `MemRotateBlocks::Wrap`（方法）

```cpp
static SizeType Wrap(SizeType index, SizeType capacity) noexcept
```

把指针按环形缓冲语义换算（读落后于写时跨过末尾）。

- 参数 `index`：逻辑下标。
- 参数 `capacity`：容量。
- 返回：实际下标。
## ASL/Buffers/MemoryExtensions.h

#### `CountValueAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline SizeType CountValueAvx2(const T* data, SizeType count, T value) noexcept
```

AVX2 统计元素值出现次数（1/2/4 字节整数，32 字节块）。

#### `FirstNotEqualAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline SizeType FirstNotEqualAvx2(const T* data, SizeType count, T value) noexcept
```

AVX2 查找首个不等于给定值的元素下标。

#### `FirstDifferenceAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline SizeType FirstDifferenceAvx2(const T* left, const T* right, SizeType count) noexcept
```

AVX2 查找两段序列首个不同元素的下标（1/2/4 字节整数）。

#### `CommonSuffixAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline SizeType CommonSuffixAvx2(const T* left, const T* right, SizeType count) noexcept
```

AVX2 统计两个序列从尾端对齐的相同元素个数（1/2/4 字节整数）。

#### `ReplaceValueAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline void ReplaceValueAvx2(T* data, SizeType count, T oldValue, T newValue) noexcept
```

AVX2 原地把等于旧值的元素替换为新值（1/2/4 字节整数）。

#### `MemoryExtensions`（类型）

```cpp
class MemoryExtensions {
```

类型 `MemoryExtensions`：职责与用法见下列公开成员。

#### `MemoryExtensions::AsSpan`（方法）

```cpp
static Collections::Span<T> AsSpan(T* pointer, SizeType length) noexcept
```

提供 `AsSpan` 相关的功能；具体语义见实现。

- 参数 `pointer`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::AsSpan`（方法）

```cpp
static Collections::Span<const char> AsSpan(const String& text) noexcept
```

从 String 取只读视图（字符级，不复制）

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::AsSpan`（方法）

```cpp
static Collections::Span<const char> AsSpan(const char* text) noexcept
```

从 C 字符串取视图

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::IndexOf`（方法）

```cpp
static SizeType IndexOf(Collections::Span<T> span, RemoveCv<T> value) noexcept
```

查找单个元素 单字节类型（Byte / char）走 memchr：那是 16/32 字节并行的手写扫描， 比"逐字节比较 + 提前返回"的循环快好几倍——8 MB 缓冲、命中在末尾时 0.96 ms → 0.17 ms。编译器没法把带 break 的循环向量化成这个样子。 其它宽度（wchar_t / char32_t / 自定义类型）仍走循环。

- 参数 `span`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::LastIndexOf`（方法）

```cpp
static SizeType LastIndexOf(Collections::Span<T> span, RemoveCv<T> value) noexcept
```

提供 `LastIndexOf` 相关的功能；具体语义见实现。

- 参数 `span`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::IndexOfAny`（方法）

```cpp
static SizeType IndexOfAny(Collections::Span<T> span, Collections::Span<T> values) noexcept
```

任一匹配即可（对应 IndexOfAny） 试过两种"优化"，实测都不划算，所以这里保留最朴素的双重循环： * 256 字节查找表（present[s[i]]）：8 MB / 4 候选下 1.50 ms， 比双重循环的 0.87 ms 还慢一倍多——建表要写 4 个缓存行， 之后每字节一次依赖内存读取，既不能向量化也多了一次访存； * 候选集为 2 时手工展开成 `a || b`：与不展开持平（1.59 vs 1.58 ms）， 编译器并没有因此生成 SIMD 比较。 唯一保留的快路径是 m == 1——那时转给走 memchr 的 IndexOf， 这一条是实打实的数量级差别。

#### `MemoryExtensions::Contains`（方法）

```cpp
static bool Contains(Collections::Span<T> span, RemoveCv<T> value) noexcept
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `span`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MemoryExtensions::Count`（方法）

```cpp
static SizeType Count(Collections::Span<T> span, RemoveCv<T> value) noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 参数 `span`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `MemoryExtensions::IndexOfAnyExcept`（方法）

```cpp
static SizeType IndexOfAnyExcept(Collections::Span<T> span, RemoveCv<T> value) noexcept
```

首个不等于 value 的元素下标（对应 IndexOfAnyExcept）

- 参数 `span`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `MemoryExtensions::ContainsAnyExcept`（方法）

```cpp
static bool ContainsAnyExcept(Collections::Span<T> span, RemoveCv<T> value) noexcept
```

是否含有不等于 value 的元素（对应 ContainsAnyExcept）

- 参数 `span`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `MemoryExtensions::IndexOfAnyInRange`（方法）

```cpp
static SizeType IndexOfAnyInRange(Collections::Span<T> span, RemoveCv<T> lowInclusive, RemoveCv<T> highInclusive) noexcept
```

.NET 8 `IndexOfAnyInRange`：首个落在闭区间 [lowInclusive, highInclusive] 内的元素下标。

- 参数 `span`：只读视图。
- 参数 `lowInclusive`：区间下界（含）。
- 参数 `highInclusive`：区间上界（含）。
- 类型参数 `T`：元素类型。
- 返回：首个命中下标；未命中返回 `InvalidIndex`。
#### `MemoryExtensions::IndexOfAnyExceptInRange`（方法）

```cpp
static SizeType IndexOfAnyExceptInRange(Collections::Span<T> span, RemoveCv<T> lowInclusive, RemoveCv<T> highInclusive) noexcept
```

.NET 8 `IndexOfAnyExceptInRange`：首个落在闭区间之外的元素下标。

- 参数 `span`：只读视图。
- 参数 `lowInclusive`：区间下界（含）。
- 参数 `highInclusive`：区间上界（含）。
- 类型参数 `T`：元素类型。
- 返回：首个越界元素下标；全部在区间内返回 `InvalidIndex`。
#### `MemoryExtensions::LastIndexOfAnyInRange`（方法）

```cpp
static SizeType LastIndexOfAnyInRange(Collections::Span<T> span, RemoveCv<T> lowInclusive, RemoveCv<T> highInclusive) noexcept
```

.NET 8 `LastIndexOfAnyInRange`：最后一个落在闭区间内的元素下标。

- 参数 `span`：只读视图。
- 参数 `lowInclusive`：区间下界（含）。
- 参数 `highInclusive`：区间上界（含）。
- 类型参数 `T`：元素类型。
- 返回：最后一个命中下标；未命中返回 `InvalidIndex`。
#### `MemoryExtensions::ContainsAnyInRange`（方法）

```cpp
static bool ContainsAnyInRange(Collections::Span<T> span, RemoveCv<T> lowInclusive, RemoveCv<T> highInclusive) noexcept
```

.NET 8 `ContainsAnyInRange`：是否含有闭区间内的元素。

- 参数 `span`：只读视图。
- 参数 `lowInclusive`：区间下界（含）。
- 参数 `highInclusive`：区间上界（含）。
- 类型参数 `T`：元素类型。
- 返回：存在时为 true。
#### `MemoryExtensions::ContainsAnyExceptInRange`（方法）

```cpp
static bool ContainsAnyExceptInRange(Collections::Span<T> span, RemoveCv<T> lowInclusive, RemoveCv<T> highInclusive) noexcept
```

.NET 8 `ContainsAnyExceptInRange`：是否含有闭区间之外的元素。

- 参数 `span`：只读视图。
- 参数 `lowInclusive`：区间下界（含）。
- 参数 `highInclusive`：区间上界（含）。
- 类型参数 `T`：元素类型。
- 返回：存在时为 true。
#### `MemoryExtensions::Replace`（方法）

```cpp
static void Replace(Collections::Span<T> span, RemoveCv<T> oldValue, RemoveCv<T> newValue) noexcept
```

原地替换：把所有等于 oldValue 的元素改成 newValue（对应 MemoryExtensions.Replace）。

- 参数 `span`：可写视图。
- 参数 `oldValue`：被替换的值。
- 参数 `newValue`：替换后的值。
- 类型参数 `T`：元素类型。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `MemoryExtensions::Replace`（方法）

```cpp
static SizeType Replace(Collections::Span<TSource> source, Collections::Span<TDestination> destination, RemoveCv<TSource> oldValue, RemoveCv<TSource> newValue) noexcept
```

把 source 中的 oldValue 替换成 newValue 后写入 destination，返回实际写入元素数。

- 参数 `source`：只读源视图。
- 参数 `destination`：目标可写视图。
- 参数 `oldValue`：被替换的值。
- 参数 `newValue`：替换后的值。
- 类型参数 `TSource`：源元素类型（可带 const）。
- 类型参数 `TDestination`：目标元素类型。
- 返回：写入 destination 的元素个数。
#### `MemoryExtensions::LastIndexOfAny`（方法）

```cpp
static SizeType LastIndexOfAny(Collections::Span<T> span, Collections::Span<T> values) noexcept
```

提供 `LastIndexOfAny` 相关的功能；具体语义见实现。

- 参数 `span`：其类型与用途由方法签名决定。
- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::ContainsAny`（方法）

```cpp
static bool ContainsAny(Collections::Span<T> span, Collections::Span<T> values) noexcept
```

是否含有 values 中任一元素（对应 ContainsAny）

#### `MemoryExtensions::SequenceEqual`（方法）

```cpp
static bool SequenceEqual(Collections::Span<T> left, Collections::Span<T> right) noexcept
```

函数 `SequenceEqual`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `MemoryExtensions::CommonPrefixLength`（方法）

```cpp
static SizeType CommonPrefixLength(Collections::Span<T> left, Collections::Span<T> right) noexcept
```

公共前缀长度（对应 CommonPrefixLength） 1 字节类型按 16 字节（SSE2）或 8 字节（无 SSE2 时）一块比较， 差异掩码里用 ctz 定位到第一个不同字节；比逐字节比较少 15/16 的分支。 长公共前缀（配置文件、URL 路径、文件枚举排序）是这类比较最常见的形态。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::CommonSuffixLength`（方法）

```cpp
static SizeType CommonSuffixLength(Collections::Span<T> left, Collections::Span<T> right) noexcept
```

公共后缀长度（对应 CommonSuffixLength），从尾部向前对齐比较

#### `MemoryExtensions::Overlaps`（方法）

```cpp
static bool Overlaps(Collections::Span<T> left, Collections::Span<T> right) noexcept
```

两段内存是否重叠（对应 Span.Overlaps）

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::SequenceCompareTo`（方法）

```cpp
static Int32 SequenceCompareTo(Collections::Span<T> left, Collections::Span<T> right) noexcept
```

负 / 零 / 正，语义同 SequenceCompareTo

#### `MemoryExtensions::StartsWith`（方法）

```cpp
static bool StartsWith(Collections::Span<T> span, Collections::Span<T> prefix) noexcept
```

函数 `StartsWith`：按参数完成对应操作。

- 参数 `span`：输入参数 `span`。
- 参数 `prefix`：输入参数 `prefix`。
- 返回：操作结果。
#### `MemoryExtensions::EndsWith`（方法）

```cpp
static bool EndsWith(Collections::Span<T> span, Collections::Span<T> suffix) noexcept
```

函数 `EndsWith`：按参数完成对应操作。

- 参数 `span`：输入参数 `span`。
- 参数 `suffix`：输入参数 `suffix`。
- 返回：操作结果。
#### `MemoryExtensions::Fill`（方法）

```cpp
static void Fill(Collections::Span<T> span, const T& value) noexcept
```

提供 `Fill` 相关的功能；具体语义见实现。

- 参数 `span`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::Clear`（方法）

```cpp
static void Clear(Collections::Span<T> span) noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::Reverse`（方法）

```cpp
static void Reverse(Collections::Span<T> span) noexcept
```

按实现定义的顺序重排当前对象的内容。

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::CopyTo`（方法）

```cpp
static bool CopyTo(Collections::Span<T> source, Collections::Span<U> destination) noexcept
```

拷贝到 destination（对应 Span.CopyTo） 两个模板参数分开推导，才能接受 `ReadOnlySpan` → `Span` （即 const char → char）这种最常见的调用；元素类型必须只有 cv 限定差异。 可平凡复制且无借用类型析构的元素走 memmove：既快又能正确处理重叠。

- 参数 `source`：源对象或源数据。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::ToUpperInvariant`（方法）

```cpp
static bool ToUpperInvariant(Collections::Span<const char> source, Collections::Span<char> destination) noexcept
```

大小写折叠写入调用方给的 destination；长度不足时返回 false

#### `MemoryExtensions::ToLowerInvariant`（方法）

```cpp
static bool ToLowerInvariant(Collections::Span<const char> source, Collections::Span<char> destination) noexcept
```

函数 `ToLowerInvariant`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `destination`：输入参数 `destination`。
- 返回：操作结果。
#### `MemoryExtensions::Trim`（方法）

```cpp
static Collections::Span<const char> Trim(Collections::Span<const char> span, char trimValue) noexcept
```

去掉首尾指定的字符（对应 MemoryExtensions.Trim(span, char)）

#### `MemoryExtensions::Trim`（方法）

```cpp
static Collections::Span<const char> Trim(Collections::Span<const char> span) noexcept
```

去掉首尾空白

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::TrimStart`（方法）

```cpp
static Collections::Span<const char> TrimStart(Collections::Span<const char> span) noexcept
```

提供 `TrimStart` 相关的功能；具体语义见实现。

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::TrimEnd`（方法）

```cpp
static Collections::Span<const char> TrimEnd(Collections::Span<const char> span) noexcept
```

提供 `TrimEnd` 相关的功能；具体语义见实现。

- 参数 `span`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::Sort`（方法）

```cpp
static void Sort(Collections::Span<T> span)
```

原地排序 Span（PDQsort，默认用 <）

- 参数 `span`：待排序的可写视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::Sort`（方法）

```cpp
static void Sort(Collections::Span<T> span, TLess less)
```

原地排序 Span（自定义严格弱序比较器）

- 参数 `span`：待排序的可写视图。
- 参数 `less`：比较器（返回 a < b）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::IsSorted`（方法）

```cpp
static bool IsSorted(Collections::Span<const T> span, TLess less = TLess{})
```

是否已按非降序排列

- 参数 `span`：只读视图。
- 参数 `less`：比较器（返回 a < b）。
- 返回：有序时为 true。
#### `MemoryExtensions::BinarySearch`（方法）

```cpp
static Int32 BinarySearch(Collections::Span<const T> span, const T& value)
```

Span 上的二分查找（.NET 口径：未找到返回插入点按位取反）

- 参数 `span`：已升序排列的只读视图。
- 参数 `value`：待查找的值。
- 返回：下标或插入点取反。
#### `MemoryExtensions::BinarySearch`（方法）

```cpp
static Int32 BinarySearch(Collections::Span<const T> span, const T& value, TLess less)
```

Span 上的二分查找（自定义比较器）

- 参数 `span`：已按 less 升序排列的只读视图。
- 参数 `value`：待查找的值。
- 参数 `less`：比较器（返回 a < b）。
- 返回：下标或插入点取反。
#### `MemoryExtensions::IndexOfMin`（方法）

```cpp
static SizeType IndexOfMin(Collections::Span<const T> span)
```

最小元素的下标（空视图返回 SizeType(-1)）

- 参数 `span`：只读视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryExtensions::IndexOfMax`（方法）

```cpp
static SizeType IndexOfMax(Collections::Span<const T> span)
```

最大元素的下标（空视图返回 SizeType(-1)）

- 参数 `span`：只读视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Buffers/MemoryPool.h

#### `IMemoryOwner`（类型）

```cpp
class IMemoryOwner {
```

拥有一段内存的对象；Memory() 给出可读写视图，析构时归还给池

#### `IMemoryOwner::~IMemoryOwner`（方法）

```cpp
virtual ~IMemoryOwner()
```

提供 `~IMemoryOwner` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IMemoryOwner::Memory`（方法）

```cpp
virtual Collections::Span<T> Memory()
```

提供 `Memory` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolMemoryOwner`（类型）

```cpp
class ArrayPoolMemoryOwner final : public IMemoryOwner<T> {
```

类型 `ArrayPoolMemoryOwner`：职责与用法见下列公开成员。

#### `ArrayPoolMemoryOwner::ArrayPoolMemoryOwner`（方法）

```cpp
ArrayPoolMemoryOwner(PoolType& sourcePool, SizeType minimumLength) : pool(&sourcePool) , buffer(nullptr) , length(0)
```

提供 `ArrayPoolMemoryOwner` 相关的功能；具体语义见实现。

- 参数 `sourcePool`：其类型与用途由方法签名决定。
- 参数 `minimumLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolMemoryOwner::~ArrayPoolMemoryOwner`（方法）

```cpp
~ArrayPoolMemoryOwner() override
```

提供 `~ArrayPoolMemoryOwner` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArrayPoolMemoryOwner::ArrayPoolMemoryOwner`（方法）

```cpp
ArrayPoolMemoryOwner(const ArrayPoolMemoryOwner&)
```

构造 `ArrayPoolMemoryOwner`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ArrayPoolMemoryOwner&`。
#### `ArrayPoolMemoryOwner::operator`（方法）

```cpp
ArrayPoolMemoryOwner& operator=(const ArrayPoolMemoryOwner&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ArrayPoolMemoryOwner::Memory`（方法）

```cpp
Collections::Span<T> Memory() override
```

提供 `Memory` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryPool`（类型）

```cpp
class MemoryPool {
```

类型 `MemoryPool`：职责与用法见下列公开成员。

#### `MemoryPool::~MemoryPool`（方法）

```cpp
virtual ~MemoryPool()
```

提供 `~MemoryPool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryPool::Rent`（方法）

```cpp
virtual std::unique_ptr<IMemoryOwner<T>> Rent(SizeType minBufferSize)
```

提供 `Rent` 相关的功能；具体语义见实现。

- 参数 `minBufferSize`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryPool::MaxBufferSize`（方法）

```cpp
virtual SizeType MaxBufferSize() const noexcept
```

提供 `MaxBufferSize` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryPool::Shared`（方法）

```cpp
static MemoryPool& Shared()
```

共享实例：底层是 ArrayPool<T, Allocator>::Shared()

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryPool::AllocatorType`（别名）

```cpp
using AllocatorType = Allocator
```

池的分配器类型

## ASL/Buffers/NibbleSwap.h

#### `NibbleSwap`（类型）

```cpp
class NibbleSwap final {
```

半字节交换。

#### `NibbleSwap::NibbleSwap`（方法）

```cpp
NibbleSwap()
```

静态类，禁止实例化。

#### `NibbleSwap::Apply`（方法）

```cpp
static void Apply(UInt8* data, SizeType length) noexcept
```

半字节交换（原地修改）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：无返回值。
#### `NibbleSwap::TransformByte`（方法）

```cpp
static UInt8 TransformByte(UInt8 byte) noexcept
```

对单字节施加同一变换。

- 参数 `byte`：输入字节。
- 返回：变换结果。
#### `NibbleSwap::IsInvariant`（方法）

```cpp
static bool IsInvariant(UInt8 byte) noexcept
```

判定单字节变换后是否不变。

- 参数 `byte`：输入字节。
- 返回：保持不变返回 true。
#### `NibbleSwap::TransformWord`（方法）

```cpp
static UInt64 TransformWord(UInt64 word) noexcept
```

按字节批量施加变换到 64 位字。

- 参数 `word`：输入字。
- 返回：变换后的字。
## ASL/Buffers/OperationStatus.h

#### `OperationStatus`（类型）

```cpp
enum class OperationStatus : Int32 {
```

类型 `OperationStatus`：职责与用法见下列公开成员。

#### `Done`（枚举值）

```cpp
Done = 0
```

成功

#### `DestinationTooSmall`（枚举值）

```cpp
DestinationTooSmall = 1
```

目标缓冲区太小（数据本身没问题）

#### `NeedMoreData`（枚举值）

```cpp
NeedMoreData = 2
```

源数据不完整，需要更多字节

#### `InvalidData`（枚举值）

```cpp
InvalidData = 3
```

源数据格式非法

#### `OperationStatusExtensions`（类型）

```cpp
class OperationStatusExtensions {
```

类型 `OperationStatusExtensions`：职责与用法见下列公开成员。

#### `OperationStatusExtensions::Name`（方法）

```cpp
static inline const char* Name(OperationStatus status) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `status`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Buffers/RolBytes.h

#### `RolBytes`（类型）

```cpp
class RolBytes final {
```

字节循环左移。

#### `RolBytes::RolBytes`（方法）

```cpp
RolBytes()
```

静态类，禁止实例化。

#### `RolBytes::Apply`（方法）

```cpp
static void Apply(UInt8* data, SizeType length, UInt32 shift) noexcept
```

字节循环左移（原地修改）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `shift`：左移位宽。
- 返回：无返回值。
#### `RolBytes::TransformByte`（方法）

```cpp
static UInt8 TransformByte(UInt8 byte, UInt32 shift) noexcept
```

对单字节施加同一变换。

- 参数 `byte`：输入字节。
- 参数 `shift`：左移位宽。
- 返回：变换结果。
#### `RolBytes::IsInvariant`（方法）

```cpp
static bool IsInvariant(UInt8 byte, UInt32 shift) noexcept
```

判定单字节变换后是否不变。

- 参数 `byte`：输入字节。
- 参数 `mask`：变换参数。
- 返回：保持不变返回 true。
#### `RolBytes::TransformWord`（方法）

```cpp
static UInt64 TransformWord(UInt64 word, UInt32 shift) noexcept
```

按字节批量施加变换到 64 位字。

- 参数 `word`：输入字。
- 参数 `mask`：变换参数。
- 返回：变换后的字。
## ASL/Buffers/ScopedBuffer.h

#### `ScopedBufferEmptyByte`（字段）

```cpp
inline Byte ScopedBufferEmptyByte
```

堆状态但尚未分配（size == 0 且 vector 为空）时 Data() 返回的地址。 必须非 null：标准库的 memcpy 即使 n == 0 也要求传入有效指针， 返回该哨兵可让"可写 0 字节"的约定在 ASan 下也不越界。

#### `ScopedBufferCopyBytes`（方法）

```cpp
inline void ScopedBufferCopyBytes(Byte* destination, const Byte* source, SizeType length, bool overlapping) noexcept
```

把 length 个字节从 source 搬到 destination；源指针落在本缓冲内部时 区间可能重叠，用 memmove 而非 memcpy，避免未定义行为。

#### `ScopedBuffer`（类型）

```cpp
class ScopedBuffer final {
```

带小缓冲优化的字节缓冲；InlineCapacity 为内联字节数，默认 256。

#### `ScopedBuffer::InlineSize`（字段）

```cpp
static constexpr SizeType InlineSize = InlineCapacity
```

内联容量（对外暴露，便于编译期判断 SBO 阈值）。

#### `ScopedBuffer::ScopedBuffer`（方法）

```cpp
ScopedBuffer() noexcept : usingHeap_(InlineCapacity == 0)
```

构造空缓冲；InlineCapacity==0 时立刻处于堆状态。

#### `ScopedBuffer::ScopedBuffer`（方法）

```cpp
explicit ScopedBuffer(SizeType size, Byte fill = 0) : usingHeap_(InlineCapacity == 0)
```

构造 size 个字节并用 fill 填充；size 为 0 时不分配。

#### `ScopedBuffer::ScopedBuffer`（方法）

```cpp
ScopedBuffer(const Byte* data, SizeType length) : usingHeap_(InlineCapacity == 0)
```

从 data 拷贝 length 个字节；null 指针会被安全忽略。

#### `ScopedBuffer::ScopedBuffer`（方法）

```cpp
ScopedBuffer(const ScopedBuffer& other) : size_(other.size_) , usingHeap_(other.usingHeap_)
```

拷贝构造：小数据仍留在内联数组，大数据/已转堆的数据拷贝 vector。 保留源对象的存储状态，使 ForceHeap 后拷贝也能维持指针稳定语义。

#### `ScopedBuffer::ScopedBuffer`（方法）

```cpp
ScopedBuffer(ScopedBuffer&& other) noexcept : size_(other.size_) , usingHeap_(other.usingHeap_)
```

移动构造：堆数据 O(1) 接管 vector；内联数据逐字节搬到目标的内联数组。 源对象被重置为合法空缓冲（InlineCapacity>0 时退回内联，立即可继续 Append）。

#### `ScopedBuffer::operator`（方法）

```cpp
ScopedBuffer& operator=(const ScopedBuffer& other)
```

拷贝赋值：先复用当前容量，不够才切堆（见 Assign）。

#### `ScopedBuffer::operator`（方法）

```cpp
ScopedBuffer& operator=(ScopedBuffer&& other) noexcept
```

移动赋值：堆状态接管源 vector 并释放自身旧堆；内联状态逐字节复制。

#### `ScopedBuffer::~ScopedBuffer`（方法）

```cpp
~ScopedBuffer()
```

析构；vector 负责释放堆存储，内联存储随对象消失。

#### `ScopedBuffer::Data`（方法）

```cpp
Byte* Data() noexcept
```

返回可写数据指针；空缓冲保证非 null（内联数组首地址或哨兵）。

#### `ScopedBuffer::Data`（方法）

```cpp
const Byte* Data() const noexcept
```

返回只读数据指针；空缓冲保证非 null。

#### `ScopedBuffer::Size`（方法）

```cpp
SizeType Size() const noexcept
```

当前逻辑字节数。

#### `ScopedBuffer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前容量：内联时为 InlineCapacity，堆时为 vector::capacity()。

#### `ScopedBuffer::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有有效字节。

#### `ScopedBuffer::IsInline`（方法）

```cpp
bool IsInline() const noexcept
```

是否使用内联存储：判定依据是 Data() 指针是否落在内联数组地址区间内。 InlineCapacity==0 时该区间为空，恒为 false。 地址先转 NativeUnsignedInteger 整数域再比较/相减，避免对 void* 做指针算术。

#### `ScopedBuffer::IsHeap`（方法）

```cpp
bool IsHeap() const noexcept
```

是否使用堆存储（IsInline 的取反）。

#### `ScopedBuffer::Resize`（方法）

```cpp
void Resize(SizeType newSize, Byte fill = 0)
```

调整为 newSize 字节。缩小时只改 size、保留容量；扩容时新增字节用 fill 填充。

#### `ScopedBuffer::Reserve`（方法）

```cpp
void Reserve(SizeType capacity)
```

只扩不缩；不超过当前容量时不做任何动作。

#### `ScopedBuffer::Clear`（方法）

```cpp
void Clear() noexcept
```

清空逻辑内容但保留容量。

#### `ScopedBuffer::Append`（方法）

```cpp
void Append(const Byte* data, SizeType length)
```

追加 length 个字节。data 为 null 但 length>0 时安全忽略（不抛异常、不改变内容）； 源区间与本缓冲重叠时用 memmove，保证自追加也正确。

#### `ScopedBuffer::AppendByte`（方法）

```cpp
void AppendByte(Byte value)
```

追加单个字节。

#### `ScopedBuffer::Assign`（方法）

```cpp
void Assign(const Byte* data, SizeType length)
```

用 data/length 替换内容。先复用当前容量，不够才切堆； null 指针会被安全忽略（注释同 Append）。

#### `ScopedBuffer::ForceHeap`（方法）

```cpp
void ForceHeap()
```

放弃内联、强制转堆，用于测试或需要指针在后续扩容中保持稳定的场景。 内容逐字节搬到 vector，转堆后 IsHeap() 必为 true（空缓冲由哨兵字节保证）。

## ASL/Buffers/SearchValues.h

#### `SearchValues`（类型）

```cpp
class SearchValues {
```

类型 `SearchValues`：职责与用法见下列公开成员。

#### `SearchValues::SearchValues`（方法）

```cpp
SearchValues() noexcept
```

提供 `SearchValues` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SearchValues::SearchValues`（方法）

```cpp
explicit SearchValues(Collections::Span<const T> values) noexcept
```

提供 `SearchValues` 相关的功能；具体语义见实现。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SearchValues::Create`（方法）

```cpp
static SearchValues Create(Collections::Span<const T> values) noexcept
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SearchValues::Create`（方法）

```cpp
static SearchValues Create(const T* values, SizeType count) noexcept
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `values`：一组待处理的值。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SearchValues::Create`（方法）

```cpp
static SearchValues Create(const StringType& text) noexcept
```

从字符串直接建（只在 T == char 时可用）

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SearchValues::Assign`（方法）

```cpp
void Assign(Collections::Span<const T> values) noexcept
```

提供 `Assign` 相关的功能；具体语义见实现。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SearchValues::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SearchValues::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SearchValues::Contains`（方法）

```cpp
bool Contains(T value) const noexcept
```

单个值是否在候选集里

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SearchValues::IndexOfAny`（方法）

```cpp
SizeType IndexOfAny(Collections::Span<const T> haystack) const noexcept
```

返回第一个命中元素的下标；没有命中返回 InvalidIndex

- 参数 `haystack`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SearchValues::ContainsAny`（方法）

```cpp
bool ContainsAny(Collections::Span<const T> haystack) const noexcept
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `haystack`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Buffers/Sequence.h

#### `HostIsLittleEndian`（方法）

```cpp
constexpr bool HostIsLittleEndian() noexcept
```

编译期判断主机是否小端，用于决定多字节整数读取时要不要翻转字节序。

- 返回：小端返回 true。GCC/Clang 上按 `__BYTE_ORDER__` 判定，其它编译器（含 MSVC）一律返回 true。
- 说明：`constexpr`，无运行时开销；在非小端且未定义字节序宏的平台上会给出错误结论，属已知取舍。
#### `SequencePosition`（类型）

```cpp
class SequencePosition {
```

类型 `SequencePosition`：职责与用法见下列公开成员。

#### `SequencePosition::SequencePosition`（方法）

```cpp
constexpr SequencePosition() noexcept
```

构造空位置：`object` 为 nullptr、偏移为 0。

- 说明：空序列的起点与终点都是这个值，因此默认构造的两个位置互相相等。
#### `SequencePosition::SequencePosition`（方法）

```cpp
constexpr SequencePosition(const void* segmentOrMemory, SizeType offset) noexcept : object(segmentOrMemory) , index(offset)
```

用“段指针 + 段内偏移”构造位置。

- 参数 `segmentOrMemory`：段对象地址（多段/段对象模式）或内存首地址（裸内存单段模式）；不参与类型检查，由使用方保证一致。
- 参数 `offset`：段内偏移，单位是元素个数；必须不大于该段可见长度，否则取不到有效数据。
#### `SequencePosition::GetObject`（方法）

```cpp
constexpr const void* GetObject() const noexcept
```

段对象（或裸内存的首地址）；空序列为 nullptr

- 返回：不透明指针，需由使用方按构造时的语义转回具体类型。
#### `SequencePosition::GetInteger`（方法）

```cpp
constexpr SizeType GetInteger() const noexcept
```

段内偏移（元素个数，不是字节）

- 返回：偏移值；与 `GetObject()` 一起才能唯一确定位置。
#### `SequencePosition::operator`（方法）

```cpp
friend constexpr bool operator==(const SequencePosition& left, const SequencePosition& right) noexcept
```

判断两个位置是否完全相同（段指针与偏移都相等）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：两个字段同时相等时为 true；不同序列里偏移相同的两个位置并不相等。
- 说明：只支持相等比较，没有大小关系——与 .NET 的 `SequencePosition` 一致，不能用来排序。
#### `SequencePosition::operator`（方法）

```cpp
friend constexpr bool operator!=(const SequencePosition& left, const SequencePosition& right) noexcept
```

判断两个位置是否不同。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：任一字段不同则为 true，等价于 `!(left == right)`。
#### `ReadOnlySequenceSegment`（类型）

```cpp
class ReadOnlySequenceSegment {
```

类型 `ReadOnlySequenceSegment`：职责与用法见下列公开成员。

#### `ReadOnlySequenceSegment::ReadOnlySequenceSegment`（方法）

```cpp
ReadOnlySequenceSegment(const ReadOnlySequenceSegment&)
```

构造 `ReadOnlySequenceSegment`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ReadOnlySequenceSegment&`。
#### `ReadOnlySequenceSegment::operator`（方法）

```cpp
ReadOnlySequenceSegment& operator=(const ReadOnlySequenceSegment&)
```

禁用拷贝赋值：段是链上的节点，复制会破坏“一段一份地址”的定位假设。

#### `ReadOnlySequenceSegment::Memory`（方法）

```cpp
Collections::Span<const T> Memory() const noexcept
```

读取本段的内存视图。

- 返回：构造时通过 `SetMemory` 设定的只读区间（`Span` 是轻量视图，不拷贝）。
#### `ReadOnlySequenceSegment::Next`（方法）

```cpp
ReadOnlySequenceSegment* Next() const noexcept
```

读取链上的下一段。

- 返回：下一段的裸指针；链尾返回 nullptr。
#### `ReadOnlySequence`（类型）

```cpp
class ReadOnlySequence {
```

类型 `ReadOnlySequence`：职责与用法见下列公开成员。

#### `ReadOnlySequence::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `ReadOnlySequence::SegmentType`（别名）

```cpp
using SegmentType = ReadOnlySequenceSegment<T>
```

别名 `SegmentType`：等价于声明中的目标类型。

#### `ReadOnlySequence::ReadOnlySequence`（方法）

```cpp
ReadOnlySequence() noexcept
```

构造空序列（首尾位置相同，长度为 0，段对象模式）。

- 说明：对空序列调用 `FirstSpan`/`Length` 都得到空/0，不会解引用空指针。
#### `ReadOnlySequence::ReadOnlySequence`（方法）

```cpp
explicit ReadOnlySequence(Collections::Span<const T> memory) noexcept : firstPosition(memory.Data(), 0) , lastPosition(memory.Data(), memory.Count()) , spanBacked(true)
```

单段构造：不造段对象，直接记一段裸内存（不拷贝、不拥有）

- 参数 `memory`：外部提供的只读视图；序列只记录其地址与长度，调用方必须保证内存在本序列使用期间有效。 允许为空视图（得到空序列）。
- 说明：最省一次分配的构造方式，适合“手里已经是一整块内存”的场景（如 `Span` 切片）。 注意此模式下不能调用 `FirstSegment`，遍历与拷贝会走裸内存分支。
#### `ReadOnlySequence::ReadOnlySequence`（方法）

```cpp
explicit ReadOnlySequence(SegmentType& segment) noexcept : firstPosition(&segment, 0) , lastPosition(&segment, segment.Memory().Count())
```

单段构造：给定一个段对象，覆盖它的全部可见区域

- 参数 `segment`：已配置好 `Memory` 的段对象；序列不持有它，必须比序列活得久。
- 说明：区间是 `[0, segment.Memory().Count())`；只覆盖一段，`Next` 链会被忽略。
#### `ReadOnlySequence::ReadOnlySequence`（方法）

```cpp
ReadOnlySequence(SequencePosition start, SequencePosition end) noexcept : firstPosition(start) , lastPosition(end)
```

分段构造：首位置 / 尾位置（尾位置不含）

- 参数 `start`：起点位置（含），必须是链上某段的有效偏移。
- 参数 `end`：终点位置（不含），必须在同一条链上且不早于起点；等于起点即空序列。
- 说明：构造不做任何校验：位置来自别的链、或起点在终点之后，都会得到未定义行为（长度下溢或读到越界段）。 位置通常由 `GetPosition`/`Start`/`End` 取得。
#### `ReadOnlySequence::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

序列是否为空。

- 返回：首尾位置完全相同（含指针与偏移）时为 true。
- 说明：O(1)；切片得到的零长度序列也返回 true，无需先看 `Length`。
#### `ReadOnlySequence::IsSingleSegment`（方法）

```cpp
bool IsSingleSegment() const noexcept
```

是否只有一段（含"裸内存"单段）

- 返回：首尾位置指向同一个对象（同一段或同一块内存）时为 true。
- 说明：空序列也返回 true（两者都是 nullptr）；判断“需要跨段遍历”应结合 `IsEmpty`。
#### `ReadOnlySequence::IsSpanBacked`（方法）

```cpp
bool IsSpanBacked() const noexcept
```

是否是"裸内存"单段（没有段对象）

- 返回：由 `Span` 直接构造时为 true；由段对象或分段构造时为 false（含空序列）。
- 说明：决定 `FirstSpan`/`TryGet` 走哪条分支，也决定位置里的指针含义，诊断时值得先看它。
#### `ReadOnlySequence::Start`（方法）

```cpp
SequencePosition Start() const noexcept
```

读取起点位置（含）。

- 返回：位置副本，可直接传给 `Slice`/`GetOffset`/`TryGet`。
#### `ReadOnlySequence::End`（方法）

```cpp
SequencePosition End() const noexcept
```

尾位置（不含），对应 .NET 的 End

- 返回：终点位置副本；它指向最后一个有效元素之后，因此不能直接用来取值。
#### `ReadOnlySequence::First`（方法）

```cpp
SequencePosition First() const noexcept
```

起点位置的别名。

- 返回：与 `Start()` 完全相同，命名对齐 .NET 的 `ReadOnlySequence.First`。
#### `ReadOnlySequence::Last`（方法）

```cpp
SequencePosition Last() const noexcept
```

尾位置的别名。

- 返回：与 `End()` 完全相同，命名对齐 .NET 的 `ReadOnlySequence.Last`。
#### `ReadOnlySequence::Length`（方法）

```cpp
SizeType Length() const noexcept
```

序列的总元素个数。

- 返回：元素总数；空序列为 0，单段为 `last.index - first.index`。
- 说明：与 .NET 不同：没有维护“段起始的全局偏移”，因此这里要沿链遍历求和，复杂度 O(段数) 而不是 O(1)， 结果也不缓存。循环里反复取长度时请自己保存一份。
#### `ReadOnlySequence::FirstSpan`（方法）

```cpp
Collections::Span<const T> FirstSpan() const noexcept
```

第一段可见区间（不含后续段）。

- 返回：起点到首段末尾的只读视图：单段时就是整段可见区间，多段时到该段末尾为止。 空序列返回空 `Span`。
- 说明：常用于“先把能连续处理的部分处理掉”。裸内存模式下一次返回整条序列。 视图指向原始内存，序列失效后不可再用。
#### `ReadOnlySequence::LastSpan`（方法）

```cpp
Collections::Span<const T> LastSpan() const noexcept
```

最后一段可见区间。

- 返回：多段时返回末段从 0 到 `last.index` 的部分；单段时返回起点到终点的可见区间； 裸内存模式下与 `FirstSpan` 相同；空序列返回空 `Span`。
- 说明：适合从尾部取数据（如解析尾部魔数）；同样指向原始内存，不拷贝。
#### `ReadOnlySequence::GetPosition`（方法）

```cpp
SequencePosition GetPosition(SizeType offset) const noexcept
```

全局偏移 → 位置；offset 超出长度时返回尾位置

- 参数 `offset`：从序列起点算起的元素偏移（不是字节）；0 表示起点，传大于等于 `Length()` 的值会被夹到末尾。
- 返回：对应位置。裸内存或单段时 O(1)；多段时沿链走一遍，O(段数)。
- 说明：不抛异常：越界只会夹到 `End()`，因此“取第 n 个元素”前要自行确认 n 小于长度。
#### `ReadOnlySequence::GetOffset`（方法）

```cpp
SizeType GetOffset(SequencePosition position) const noexcept
```

位置 → 全局偏移；位置不属于本序列时返回 InvalidIndex

- 参数 `position`：要换算的位置，通常来自 `Start`/`End`/`GetPosition` 或遍历中的 `TryGet`。
- 返回：从起点算起的元素偏移；位置不在本序列的链上时返回 `InvalidIndex`。
- 说明：段对象模式下沿链累加，O(段数)；裸内存模式直接相减，**不校验归属**， 传入别处的位置会得到负数回绕而成的巨大值（与 .NET 抛 `ArgumentOutOfRangeException` 不同）。 偏移 0 对应的位置就是 `Start()`。
#### `ReadOnlySequence::Slice`（方法）

```cpp
ReadOnlySequence Slice(SizeType start, SizeType length) const noexcept
```

按全局偏移切出子序列。

- 参数 `start`：起始元素偏移，从 0 开始；大于总长度时返回空序列（不抛异常）。
- 参数 `length`：期望长度，单位元素；超过剩余长度时自动截断到末尾。
- 返回：新的 `ReadOnlySequence` 视图，共享原内存、不拷贝，并沿用原来的模式（裸内存/段对象）。
- 说明：内部两次 `GetPosition`，O(段数)；切出的视图寿命不超过原序列。
#### `ReadOnlySequence::Slice`（方法）

```cpp
ReadOnlySequence Slice(SizeType start) const noexcept
```

从指定偏移切到序列末尾。

- 参数 `start`：起始元素偏移，从 0 开始；大于等于总长度时得到空序列。
- 返回：等价于 `Slice(start, Length())`，共享原内存、不拷贝。
#### `ReadOnlySequence::Slice`（方法）

```cpp
ReadOnlySequence Slice(SequencePosition startPosition) const noexcept
```

从给定位置切到序列末尾。

- 参数 `startPosition`：起点位置，应来自本序列（`Start`/`GetPosition`/`TryGet` 产出）。
- 返回：以该位置为起点、到原尾位置结束的视图。
- 说明：不校验位置归属与顺序：传外部位置会得到非法视图。典型用途是“已读部分之后剩下的部分”。
#### `ReadOnlySequence::Slice`（方法）

```cpp
ReadOnlySequence Slice(SequencePosition startPosition, SizeType length) const noexcept
```

从给定位置起切出指定长度。

- 参数 `startPosition`：起点位置；不属于本序列时返回空序列（由 `GetOffset` 判定）。
- 参数 `length`：期望长度，单位元素；超出到末尾的部分会被截断。
- 返回：子序列视图，共享内存不拷贝。
- 说明：比偏移版本多一次归属检查，代价是额外的 O(段数) 定位。
#### `ReadOnlySequence::Slice`（方法）

```cpp
ReadOnlySequence Slice(SequencePosition startPosition, SequencePosition endPosition) const noexcept
```

按两端位置切出子区间（半开区间，尾位置不含）。

- 参数 `startPosition`：起点位置（含）。
- 参数 `endPosition`：终点位置（不含），必须在同一条链上且不早于起点。
- 返回：直接以两端位置构造的视图，不复制数据。
- 说明：最省的切片形式（不做任何检查、不定长）：可以一次跨多段； 位置顺序颠倒或来自别的序列时行为未定义。需要容错时用带长度的重载。
#### `ReadOnlySequence::TryGet`（方法）

```cpp
bool TryGet(SequencePosition& position, Collections::Span<const T>& span) const noexcept
```

段走完（或位置越界）返回 false

- 参数 `position`：输入输出参数：传入当前位置，成功后推进到下一段的开头（最后一段则推进到尾位置）。 初始值应为 `Start()`；传 nullptr 位置表示已结束。
- 参数 `span`：输出参数：本次可取到的连续区间，即 `[position, 段尾)`；失败时不修改。
- 返回：还有数据可取返回 true，已到末尾（或位置越界）返回 false。
- 说明：这是“逐段处理”的迭代协议，配合 `while (seq.TryGet(pos, span))` 使用。 返回的 `Span` 直接指向原始内存，不能在序列失效后使用；位置必须是本序列产出的，否则行为未定义。
#### `ReadOnlySequence::IndexOf`（方法）

```cpp
SizeType IndexOf(T value) const noexcept
```

在整条序列里查找元素首次出现的位置。

- 参数 `value`：要查找的元素值，按 `operator==` 比较（要求 T 可比较）。
- 返回：首次出现的全局元素偏移；不存在时返回 `InvalidIndex`。
- 说明：逐段调用 `MemoryExtensions::IndexOf`，O(总长度)；跨段匹配无需拼接，但长序列上仍是线性扫描。
#### `ReadOnlySequence::CopyTo`（方法）

```cpp
SizeType CopyTo(Collections::Span<T> destination) const noexcept
```

拷到目标视图；返回实际拷贝的元素数

- 参数 `destination`：目标连续缓冲区；只写入，不读取其原有内容。
- 返回：实际写入的元素个数：目标装得下就返回总长度，装不下就返回目标容量（只拷前一段）。
- 说明：跨段自动接续，用 `memcpy` 按元素批量搬运，O(拷贝量)。 不检查 T 是否平凡可拷贝（模板未加约束），放非平凡类型属误用。
#### `BuffersExtensions`（类型）

```cpp
struct BuffersExtensions {
```

类型 `BuffersExtensions`：职责与用法见下列公开成员。

#### `BuffersExtensions::PositionOf`（方法）

```cpp
static SizeType PositionOf(const ReadOnlySequence<T>& sequence, SequencePosition position) noexcept
```

位置相对于序列起点的偏移

- 参数 `sequence`：作为参照的序列，决定偏移 0 的位置。
- 参数 `position`：待换算的位置，应来自同一个序列；不属于该序列时返回 `InvalidIndex`。
- 返回：元素偏移量，等价于 `sequence.GetOffset(position)`。
- 说明：对应 .NET 的 `BuffersExtensions.PositionOf`；复杂度随序列为 O(1) 或 O(段数)。
#### `BuffersExtensions::ToArray`（方法）

```cpp
static Collections::List<T> ToArray(const ReadOnlySequence<T>& sequence)
```

铺平成连续数组（这里用 List，等价于 .NET 的 T[]）

- 参数 `sequence`：源序列；空序列得到空列表，不报错。
- 返回：含全部元素的新 `List`，按原顺序排列；一次性预留总长度，因此不会反复扩容。
- 说明：O(n) 拷贝，是唯一真正分配内存的入口；能就地处理时优先用 `TryGet` 避免铺平。
#### `BuffersExtensions::CopyTo`（方法）

```cpp
static SizeType CopyTo(const ReadOnlySequence<T>& sequence, Collections::Span<T> destination) noexcept
```

拷到目标视图；返回实际拷贝的元素数

- 参数 `sequence`：源序列，可跨多段。
- 参数 `destination`：目标连续缓冲区；容量不足时只拷能放下的部分。
- 返回：实际写入的元素个数，语义与 `ReadOnlySequence::CopyTo` 完全一致。
#### `BuffersExtensions::SequenceEqual`（方法）

```cpp
static bool SequenceEqual(const ReadOnlySequence<T>& sequence, Collections::Span<const T> other) noexcept
```

序列里的全部元素是否等于一段连续内存

- 参数 `sequence`：参与比较的序列，可跨多段。
- 参数 `other`：右侧的连续内存；长度不同时立即判不等，无需逐元素比较。
- 返回：长度相同且每个元素都相等时为 true；空序列与空 `Span` 比较也返回 true。
- 说明：先比较长度再逐元素 !=，O(n)；要求 T 支持 `operator!=`。不提供忽略大小写或自定义比较器。
#### `SequenceReader`（类型）

```cpp
class SequenceReader {
```

类型 `SequenceReader`：职责与用法见下列公开成员。

#### `SequenceReader::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `SequenceReader::SegmentType`（别名）

```cpp
using SegmentType = ReadOnlySequenceSegment<T>
```

别名 `SegmentType`：等价于声明中的目标类型。

#### `SequenceReader::SequenceType`（别名）

```cpp
using SequenceType = ReadOnlySequence<T>
```

别名 `SequenceType`：等价于声明中的目标类型。

#### `SequenceReader::SequenceReader`（方法）

```cpp
SequenceReader() noexcept
```

构造空游标：序列为空、已消费 0、剩余 0。

- 说明：之后可用拷贝赋值换成别的序列；默认状态本身没有可读数据（`End()` 为 true）。
#### `SequenceReader::SequenceReader`（方法）

```cpp
explicit SequenceReader(SequenceType sequence) : source(std::move(sequence))
```

在序列起点构造游标（持有序列视图的副本，不拷贝数据）。

- 参数 `sequence`：要读取的序列，按值传入后内部保存；其底层内存必须在本对象存活期间有效。
- 说明：构造时执行一次 `Seek(0)`，多段序列的代价是 O(段数)；之后前进是增量式的 O(1) 均摊。
#### `SequenceReader::Sequence`（方法）

```cpp
const SequenceType& Sequence() const noexcept
```

取内部保存的完整序列视图。

- 返回：构造时传入的序列（未消费过的原始范围）的常量引用，可用于重新切片。
#### `SequenceReader::Length`（方法）

```cpp
SizeType Length() const noexcept
```

序列总长度（已读 + 未读）。

- 返回：`Consumed() + Remaining()`，不会因前进/回退而变化。
#### `SequenceReader::Consumed`（方法）

```cpp
SizeType Consumed() const noexcept
```

已消费（读过）的元素个数。

- 返回：当前全局偏移，即下一个待读元素的位置；初始为 0。
#### `SequenceReader::Remaining`（方法）

```cpp
SizeType Remaining() const noexcept
```

尚未消费的元素个数。

- 返回：剩余元素数；读完后为 0。`Remaining() == 0` 与 `End()` 等价。
#### `SequenceReader::End`（方法）

```cpp
bool End() const noexcept
```

是否已读到末尾。

- 返回：剩余元素为 0 时 true；注意此时仍可能位于末段的零长度视图上。
#### `SequenceReader::CurrentSpan`（方法）

```cpp
Collections::Span<const T> CurrentSpan() const noexcept
```

当前段里还没读的部分。

- 返回：当前段的剩余视图；读完后为空的 `Span`。正常序列在 `Remaining()` 不为 0 时不会为空。
- 说明：这是最热的访问路径之一，O(1)；需要跨段处理时改用 `TryReadTo` 系列，或循环取下一段。
#### `SequenceReader::UnreadSpan`（方法）

```cpp
Collections::Span<const T> UnreadSpan() const noexcept
```

当前段里还没读的部分（同 CurrentSpan，语义化别名）

- 返回：与 `CurrentSpan()` 完全相同，命名上与 .NET 的 `UnreadSpan` 对齐。
#### `SequenceReader::Position`（方法）

```cpp
SequencePosition Position() const noexcept
```

当前位置在**原始序列**里的坐标

- 返回：可直接喂给 `ReadOnlySequence::Slice`/`GetOffset` 的位置；已读完时等于序列终点。
- 说明：内部等价于 `source.GetPosition(consumed)`，多段时为 O(段数)，不要在循环里频繁取。
#### `SequenceReader::ConsumedSequence`（方法）

```cpp
SequenceType ConsumedSequence() const noexcept
```

已经读过的部分

- 返回：从序列起点到当前位置的视图，不拷贝；尚未读任何元素时为空序列。
#### `SequenceReader::RemainingSequence`（方法）

```cpp
SequenceType RemainingSequence() const noexcept
```

还没读的部分

- 返回：从当前位置到序列末尾的视图，不拷贝；读完后为空序列。
- 说明：两者互补：`ConsumedSequence().Length() + RemainingSequence().Length()` 等于总长度。
#### `SequenceReader::Advance`（方法）

```cpp
bool Advance(SizeType count) noexcept
```

向前消费 count 个元素。

- 参数 `count`：要前进的元素个数；0 表示原地不动（返回 true）。
- 返回：成功返回 true； 大于剩余量时返回 false 且游标完全不变。
- 说明：增量前进：只沿段链走，跨段时自动切到下一段，均摊 O(段数)，不重新从头数。 吃掉最后一段后 `current` 会变成空视图，`End()` 随之为 true。
#### `SequenceReader::AdvanceToEnd`（方法）

```cpp
bool AdvanceToEnd() noexcept
```

一次消费掉全部剩余数据（跳到末尾）。

- 返回：恒为 true，保持与其它 `Try*` 接口一致的调用形态。
- 说明：O(1)：直接把 `remaining` 加进 `consumed` 并清空当前段，不遍历段链。
#### `SequenceReader::Rewind`（方法）

```cpp
bool Rewind(SizeType count) noexcept
```

回退；只有回退到已读范围内才成功（代价 O(段数)）

- 参数 `count`：要回退的元素个数；必须不大于 `Consumed()`。
- 返回：回退成功返回 true；超过已读范围返回 false 且游标不动。
- 说明：与前进不同，回退无法沿链倒走（段是单向的），因此调用 `Seek` 从序列头部重新定位， 代价 O(段数)。需要反复前后跳的场景应自己记录位置，而不是依赖 `Rewind`。
#### `SequenceReader::TryAdvanceTo`（方法）

```cpp
bool TryAdvanceTo(T value, bool advancePastDelimiter = true) noexcept
```

一直前进到（但不越过）某个元素；找到时返回 true

- 参数 `value`：要找的目标元素值。
- 参数 `advancePastDelimiter`：true 表示把目标元素本身也消费掉；false 表示停在它前面。
- 返回：找到并完成前进返回 true；整条剩余数据里都没有该元素时返回 false 且游标不动。
- 说明：会跨段搜索，O(剩余长度)；典型用法是跳到下一个分隔符。 未找到时不会消费任何数据，便于上层处理“分隔符缺失”的分支。
#### `SequenceReader::TryPeek`（方法）

```cpp
bool TryPeek(T& value) const noexcept
```

查看下一个元素但不消费。

- 参数 `value`：输出参数：读到的元素；失败时不修改。
- 返回：当前段里有可读元素时 true；当前段为空（包括已读完）时 false。
- 说明：只看当前段，不会为了取一个元素而跨段；O(1)。适合在分支里“先看一眼再决定怎么读”。
#### `SequenceReader::TryRead`（方法）

```cpp
bool TryRead(T& value) noexcept
```

读取并消费下一个元素。

- 参数 `value`：输出参数：读到的元素；失败时不修改。
- 返回：读到并前进 1 个元素时为 true；当前段为空时 false。
- 说明：与 `TryPeek` 的区别是成功后游标前进；逐字节解析时最常用的入口，均摊 O(1)。
#### `SequenceReader::TryReadExact`（方法）

```cpp
bool TryReadExact(SizeType count, SequenceType& value) noexcept
```

读出 count 个元素（作为序列，不拷贝）

- 参数 `count`：要读取的元素个数；0 会得到空序列且游标不动。
- 参数 `value`：输出参数：该区间的只读视图，可能与原序列同段也可能跨段，不复制数据。
- 返回：剩余量足够时返回 true 并前进 ；不足时返回 false 且不消费。
- 说明：适合“先框出一个头部再慢慢解析”的协议场景；视图寿命依赖底层内存。
#### `SequenceReader::TryReadTo`（方法）

```cpp
bool TryReadTo(Collections::Span<const T>& value, T delimiter, bool advancePastDelimiter = true) noexcept
```

读到分隔符为止（分隔符本身可选是否吃掉）；要求分隔符在当前段内

- 参数 `value`：输出参数：分隔符之前的内容，是指向当前段的视图（不拷贝，可能为空）。
- 参数 `delimiter`：目标分隔符，单元素。
- 参数 `advancePastDelimiter`：true 表示连分隔符一起消费；false 表示停在分隔符前面，下次还会读到它。
- 返回：当前段里找到分隔符返回 true；否则返回 false 且游标不动（即使后续段里存在也不会跨段继续找）。
- 说明：只搜当前段，比跨段版本便宜；适合“一行通常不会跨段”的协议解析。
#### `SequenceReader::TryReadTo`（方法）

```cpp
bool TryReadTo(SequenceType& value, T delimiter, bool advancePastDelimiter = true) noexcept
```

同上，但允许跨段（结果是序列而不是 Span）

- 参数 `value`：输出参数：从当前位置到分隔符之间的序列视图，可跨多段，不拷贝。
- 参数 `delimiter`：目标分隔符，单元素。
- 参数 `advancePastDelimiter`：true 连分隔符一起消费；false 停在分隔符之前。
- 返回：整条剩余数据里找到分隔符返回 true；否则返回 false 且游标不动。
- 说明：跨段搜索，O(剩余长度)；结果类型是序列，因此需要自己遍历或铺平后才能当作连续内存用。
#### `SequenceReader::TryReadTo`（方法）

```cpp
bool TryReadTo(Collections::Span<const T>& value, Collections::Span<const T> delimiter, bool advancePastDelimiter = true) noexcept
```

读到"元素串"分隔符为止（例如 "\r\n"）；要求分隔符在当前段内

- 参数 `value`：输出参数：分隔符之前的内容，指向当前段的视图（不拷贝）。
- 参数 `delimiter`：多元素分隔符（如回车换行两个字节）；为空时特殊处理：直接把当前段剩余部分交出并返回 true，不消费任何数据。
- 参数 `advancePastDelimiter`：true 连整个分隔符一起消费；false 停在分隔符起点之前。
- 返回：当前段内找到完整分隔符返回 true；当前段短于分隔符或未匹配返回 false，游标不动。
- 说明：朴素匹配，最坏 O(段长 × 分隔符长)；不跨段，分隔符被段边界切开时匹配不到。 典型用途是按 CRLF 切分文本行。
#### `SequenceReader::TryReadBigEndian`（方法）

```cpp
bool TryReadBigEndian(Int16& value) noexcept
```

按大端（网络序）读取 16 位有符号整数，成功则前进 2 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 2 字节时保持不变。
- 返回：成功返回 true；剩余数据不足 2 个字节返回 false 且游标不动。
#### `SequenceReader::TryReadBigEndian`（方法）

```cpp
bool TryReadBigEndian(UInt16& value) noexcept
```

按大端读取 16 位无符号整数，成功则前进 2 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 2 字节时保持不变。
- 返回：成功返回 true；不足 2 字节返回 false 且游标不动。
#### `SequenceReader::TryReadBigEndian`（方法）

```cpp
bool TryReadBigEndian(Int32& value) noexcept
```

按大端读取 32 位有符号整数，成功则前进 4 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 4 字节时保持不变。
- 返回：成功返回 true；不足 4 字节返回 false 且游标不动。
#### `SequenceReader::TryReadBigEndian`（方法）

```cpp
bool TryReadBigEndian(UInt32& value) noexcept
```

按大端读取 32 位无符号整数，成功则前进 4 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 4 字节时保持不变。
- 返回：成功返回 true；不足 4 字节返回 false 且游标不动。
#### `SequenceReader::TryReadBigEndian`（方法）

```cpp
bool TryReadBigEndian(Int64& value) noexcept
```

按大端读取 64 位有符号整数，成功则前进 8 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 8 字节时保持不变。
- 返回：成功返回 true；不足 8 字节返回 false 且游标不动。
#### `SequenceReader::TryReadBigEndian`（方法）

```cpp
bool TryReadBigEndian(UInt64& value) noexcept
```

按大端读取 64 位无符号整数，成功则前进 8 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 8 字节时保持不变。
- 返回：成功返回 true；不足 8 字节返回 false 且游标不动。
#### `SequenceReader::TryReadLittleEndian`（方法）

```cpp
bool TryReadLittleEndian(Int16& value) noexcept
```

按小端读取 16 位有符号整数，成功则前进 2 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 2 字节时保持不变。
- 返回：成功返回 true；不足 2 字节返回 false 且游标不动。
#### `SequenceReader::TryReadLittleEndian`（方法）

```cpp
bool TryReadLittleEndian(UInt16& value) noexcept
```

按小端读取 16 位无符号整数，成功则前进 2 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 2 字节时保持不变。
- 返回：成功返回 true；不足 2 字节返回 false 且游标不动。
#### `SequenceReader::TryReadLittleEndian`（方法）

```cpp
bool TryReadLittleEndian(Int32& value) noexcept
```

按小端读取 32 位有符号整数，成功则前进 4 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 4 字节时保持不变。
- 返回：成功返回 true；不足 4 字节返回 false 且游标不动。
#### `SequenceReader::TryReadLittleEndian`（方法）

```cpp
bool TryReadLittleEndian(UInt32& value) noexcept
```

按小端读取 32 位无符号整数，成功则前进 4 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 4 字节时保持不变。
- 返回：成功返回 true；不足 4 字节返回 false 且游标不动。
#### `SequenceReader::TryReadLittleEndian`（方法）

```cpp
bool TryReadLittleEndian(Int64& value) noexcept
```

按小端读取 64 位有符号整数，成功则前进 8 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 8 字节时保持不变。
- 返回：成功返回 true；不足 8 字节返回 false 且游标不动。
#### `SequenceReader::TryReadLittleEndian`（方法）

```cpp
bool TryReadLittleEndian(UInt64& value) noexcept
```

按小端读取 64 位无符号整数，成功则前进 8 字节。

- 参数 `value`：输出参数：读出的值；剩余不足 8 字节时保持不变。
- 返回：成功返回 true；不足 8 字节返回 false 且游标不动。
#### `SequenceSegment`（类型）

```cpp
class SequenceSegment final : public ReadOnlySequenceSegment<T> {
```

类型 `SequenceSegment`：职责与用法见下列公开成员。

#### `SequenceSegment::SequenceSegment`（方法）

```cpp
explicit SequenceSegment(SizeType capacity) : storage(capacity) , used(0)
```

分配一个可容纳 capacity 个元素的段。

- 参数 `capacity`：缓冲区容量（元素个数）；0 表示不预分配，后续 `Append` 一律失败。
- 说明：段一创建就占满 `capacity * sizeof(T)` 内存，即使只写了一点；分段太细会浪费、太粗会拉长单段拷贝。
#### `SequenceSegment::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

缓冲区总容量（元素个数）。

- 返回：构造时给定的 capacity，不会随 `Append` 改变。
#### `SequenceSegment::Used`（方法）

```cpp
SizeType Used() const noexcept
```

已写入的元素个数。

- 返回：当前有效长度；`Memory()` 也只暴露这么多元素。
#### `SequenceSegment::Append`（方法）

```cpp
bool Append(Collections::Span<const T> data)
```

追加一段数据；放不下返回 false

- 参数 `data`：要追加的元素，允许为空（空追加直接返回 true）。
- 返回：容量足够并写入成功返回 true；剩余空间不足时返回 false，且既有内容不变（不做部分写入）。
- 说明：只追加不覆盖，用 `memcpy` 搬 `data.Count()` 个元素；追加后同步更新 `Memory()` 视图。 需要继续追加更多数据时应换新段并用 `ChainTo` 串起来。
#### `SequenceSegment::ChainTo`（方法）

```cpp
void ChainTo(Memory::SharedPointer<SequenceSegment> next)
```

把下一段接上并持有它

- 参数 `next`：下一段的共享指针；传入后所有权移交给本段，传空表示把链在此截断。
- 说明：用 `SharedPointer` 保持强引用，因此释放头段即可递归释放整条链，无需手工 delete。 重复调用会替换原来的下一段（原链若无他人引用则被释放）。
#### `SequenceBuilder`（类型）

```cpp
class SequenceBuilder {
```

类型 `SequenceBuilder`：职责与用法见下列公开成员。

#### `SequenceBuilder::Segment`（别名）

```cpp
using Segment = SequenceSegment<T, Allocator>
```

别名 `Segment`：等价于声明中的目标类型。

#### `SequenceBuilder::SequenceBuilder`（方法）

```cpp
explicit SequenceBuilder(SizeType capacity = 256) : segmentCapacity(capacity == 0 ? 1 : capacity)
```

构造分段的写入器。

- 参数 `capacity`：每段的元素容量，默认 256；传 0 会被提升为 1，保证每次至少能写一个元素。
- 说明：容量决定“段数 = 总长度 / capacity”，也就决定后续遍历的开销；默认值适合几十到几百字节的报文。 构造本身不分配内存（首段在第一次 `Append` 时才创建）。
#### `SequenceBuilder::Append`（方法）

```cpp
void Append(Collections::Span<const T> data)
```

追加一段数据，必要时自动开新段。

- 参数 `data`：要写入的元素，可为空（空追加不分配任何段）；不要求连续内存与已有段相邻。
- 说明：循环填满当前段：写满就新建一段并用 `ChainTo` 接上，再继续写剩余部分。 总代价 O(数据量 + 新建段数)，数据会被拷进段内存储（本类拥有内存）。
#### `SequenceBuilder::Append`（方法）

```cpp
void Append(T value)
```

追加单个元素。

- 参数 `value`：要写入的值，按值传入后立即拷贝进段存储。
- 说明：单元素便捷入口，内部包成 1 个元素的 `Span`；逐字节拼接时比批量追加多一层循环开销。
#### `SequenceBuilder::Append`（方法）

```cpp
void Append(const T* data, SizeType count)
```

追加一段裸数组。

- 参数 `data`：源数组首地址；为 nullptr 且 为 0 时是空追加。
- 参数 `count`：元素个数（不是字节数）。
#### `SequenceBuilder::Length`（方法）

```cpp
SizeType Length() const noexcept
```

已写入的元素总数。

- 返回：累计值（含所有段），O(1)；与 `Build().Length()` 一致。
#### `SequenceBuilder::SegmentCount`（方法）

```cpp
SizeType SegmentCount() const noexcept
```

当前段数。

- 返回：沿链遍历计数，O(段数)；空 builder 为 0。用于评估分片粒度与后续遍历成本。
#### `SequenceBuilder::Build`（方法）

```cpp
ReadOnlySequence<T> Build() const noexcept
```

当前内容对应的序列视图（不拷贝）

- 返回：从首段第 0 个到末段已写末尾的只读序列；空 builder 返回空序列。
- 说明：视图不拥有内存：本 builder 一旦析构或被继续追加导致新开段，之前取到的视图语义就可能变化， 因此应在“写完再取”，且保证 builder 活得比视图久。
## ASL/Buffers/VariableLength.h

#### `VariableLength`（类型）

```cpp
class VariableLength final {
```

变长整数与定宽整数的字节级编解码（LEB128 / protobuf varint）。

- 说明：全部为静态函数、无状态、无分配：可直接用于解析热路径与栈上小缓冲。 编码结果与 protobuf 的 varint / sint32 / sint64 逐字节兼容。
#### `VariableLength::MaximumEncodedBytes`（字段）

```cpp
static constexpr SizeType MaximumEncodedBytes = 10
```

UInt64 用 LEB128 编码后的最大字节数：ceil(64 / 7) = 10。

#### `VariableLength::MinimumFixedWidth`（字段）

```cpp
static constexpr SizeType MinimumFixedWidth = 1
```

定宽编解码允许的最小宽度（字节）。

#### `VariableLength::MaximumFixedWidth`（字段）

```cpp
static constexpr SizeType MaximumFixedWidth = 8
```

定宽编解码允许的最大宽度（字节），等于 UInt64 的宽度。

#### `VariableLength::EncodeUnsigned`（方法）

```cpp
static SizeType EncodeUnsigned(UInt64 value, Byte* output, SizeType capacity) noexcept
```

把无符号整数编码为 LEB128（protobuf varint）字节序列。

- 参数 `value`：待编码的值。
- 参数 `output`：输出缓冲起点，至少要有 字节。
- 参数 `capacity`：输出缓冲可写字节数。
- 返回：写入的字节数； 为空或容量不足时返回 0，且不写入任何字节。
- 说明：先算出总长度再动手写，是为了保证"要么全写、要么不写"：varint 没有 自描述长度，半截编码会被解码方当成另一条更长的值，错误会一路传播。
#### `VariableLength::GetUnsignedSize`（方法）

```cpp
static SizeType GetUnsignedSize(UInt64 value) noexcept
```

计算无符号整数编码后占用的字节数。

- 参数 `value`：待测量的值。
- 返回：字节数，范围 1..10；0 也占 1 字节（编码为 `00`）。
#### `VariableLength::TryDecodeUnsigned`（方法）

```cpp
static bool TryDecodeUnsigned(const Byte* data, SizeType length, UInt64& value, SizeType& consumed) noexcept
```

解码 LEB128（protobuf varint）字节序列。

- 参数 `data`：输入起点，可为空（仅当 为 0 时合法）。
- 参数 `length`：输入可用字节数。
- 参数 `value`：成功时写入解码结果；失败时保持原值不变。
- 参数 `consumed`：成功时写入消耗的字节数；失败时保持原值不变。
- 返回：成功返回 true；数据截断、超出 64 位范围或参数非法时返回 false。
- 说明：失败条件（均为 false，不做任何回写）： * 为空； * 为 0（空输入连终止字节都没有）； * 读完 个字节仍无终止字节 —— 数据被截断； * 已经读到第 10 个字节却仍未终止 —— 64 位 LEB128 不可能超过 10 字节； * 第 10 个字节的低 7 位中出现 bit1..bit6 —— 原值 >= 2^64，溢出。
#### `VariableLength::EncodeSigned`（方法）

```cpp
static SizeType EncodeSigned(Int64 value, Byte* output, SizeType capacity) noexcept
```

把有符号整数按"ZigZag 再 LEB128"编码（protobuf sint32 / sint64）。

- 参数 `value`：待编码的值。
- 参数 `output`：输出缓冲起点。
- 参数 `capacity`：输出缓冲可写字节数。
- 返回：写入的字节数；容量不足时返回 0，且不写入任何字节。
#### `VariableLength::TryDecodeSigned`（方法）

```cpp
static bool TryDecodeSigned(const Byte* data, SizeType length, Int64& value, SizeType& consumed) noexcept
```

解码"ZigZag + LEB128"序列。

- 参数 `data`：输入起点。
- 参数 `length`：输入可用字节数。
- 参数 `value`：成功时写入解码结果；失败时保持原值不变。
- 参数 `consumed`：成功时写入消耗的字节数；失败时保持原值不变。
- 返回：成功返回 true；判定条件与 `TryDecodeUnsigned` 完全一致。
#### `VariableLength::ZigZagEncode`（方法）

```cpp
static UInt64 ZigZagEncode(Int64 value) noexcept
```

把有符号整数映射为无符号整数（ZigZag）：0→0、-1→1、1→2、-2→3。

- 参数 `value`：待映射的值。
- 返回：映射后的无符号值。
- 说明：数学定义是 `(n << 1) ^ (n >> 63)`，其中右移为算术右移（负数得全 1）。 直接这样写有两处坑：对负的有符号数左移在 C++ 里是未定义行为；有符号 右移是实现定义行为（虽然 MSVC / GCC / Clang 都是算术右移）。因此这里 先转成 UInt64 做左移（无符号移位有明确模 2^64 语义），再用 `value < 0` 生成全 1 掩码代替算术右移的结果，二者逐位等价。
#### `VariableLength::ZigZagDecode`（方法）

```cpp
static Int64 ZigZagDecode(UInt64 value) noexcept
```

ZigZag 逆映射：0→0、1→-1、2→1、3→-2。

- 参数 `value`：ZigZag 编码后的无符号值。
- 返回：还原出的有符号值。
- 说明：最低位是符号位：0 表示原值非负，1 表示原值为负。右移一位得到绝对值， 负值时再按位取反（等价于 `-1 - (v >> 1)`）。C++20 起无符号到 有符号的转换被定义为模 2^64 映射（P0907），所以直接 static_cast 即可， 不依赖实现。
#### `VariableLength::EncodeFixedBigEndian`（方法）

```cpp
static SizeType EncodeFixedBigEndian(UInt64 value, Byte* output, SizeType width) noexcept
```

把整数按大端（网络字节序）写入固定宽度字段。

- 参数 `value`：待写入的值。
- 参数 `output`：输出缓冲起点。
- 参数 `width`：字段宽度，必须为 1..8。
- 返回：写入的字节数（等于 ）；宽度非法或指针为空时返回 0。
- 说明：只写低 个字节，高于该宽度的高位被静默截断—— 定宽字段的语义就是"值必须已经落在字段范围内"，由调用方负责范围检查； 这里再返回一次宽度，便于调用方推进写指针。
#### `VariableLength::EncodeFixedLittleEndian`（方法）

```cpp
static SizeType EncodeFixedLittleEndian(UInt64 value, Byte* output, SizeType width) noexcept
```

把整数按小端写入固定宽度字段（x86 / ARM 原生顺序）。

- 参数 `value`：待写入的值。
- 参数 `output`：输出缓冲起点。
- 参数 `width`：字段宽度，必须为 1..8。
- 返回：写入的字节数（等于 ）；宽度非法或指针为空时返回 0。
- 说明：逐字节移位而非 memcpy：结果与主机字节序无关，且不需要对齐， 可直接写进任意偏移的协议缓冲。
#### `VariableLength::TryDecodeFixedBigEndian`（方法）

```cpp
static bool TryDecodeFixedBigEndian(const Byte* data, SizeType length, SizeType width, UInt64& value) noexcept
```

从固定宽度大端字段读取整数。

- 参数 `data`：输入起点。
- 参数 `length`：输入可用字节数，必须不小于 。
- 参数 `width`：字段宽度，必须为 1..8。
- 参数 `value`：成功时写入结果；失败时保持原值不变。
- 返回：成功返回 true；宽度非法、指针为空或数据不足时返回 false。
- 说明：定宽字段自带长度，不存在"截断也能解一半"的歧义：字节数不够就是 数据不完整，必须整体失败，因此不做部分填充。
#### `VariableLength::TryDecodeFixedLittleEndian`（方法）

```cpp
static bool TryDecodeFixedLittleEndian(const Byte* data, SizeType length, SizeType width, UInt64& value) noexcept
```

从固定宽度小端字段读取整数。

- 参数 `data`：输入起点。
- 参数 `length`：输入可用字节数，必须不小于 。
- 参数 `width`：字段宽度，必须为 1..8。
- 参数 `value`：成功时写入结果；失败时保持原值不变。
- 返回：成功返回 true；宽度非法、指针为空或数据不足时返回 false。
## ASL/Buffers/XorMaskBytes.h

#### `XorMaskBytes`（类型）

```cpp
class XorMaskBytes final {
```

字节异或掩码。

#### `XorMaskBytes::XorMaskBytes`（方法）

```cpp
XorMaskBytes()
```

静态类，禁止实例化。

#### `XorMaskBytes::Apply`（方法）

```cpp
static void Apply(UInt8* data, SizeType length, UInt8 mask) noexcept
```

字节异或掩码（原地修改）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `mask`：异或掩码。
- 返回：无返回值。
#### `XorMaskBytes::TransformByte`（方法）

```cpp
static UInt8 TransformByte(UInt8 byte , UInt8 mask) noexcept
```

对单字节施加同一变换。

- 参数 `byte`：输入字节。
- 参数 `mask`：异或掩码。
- 返回：变换结果。
#### `XorMaskBytes::IsInvariant`（方法）

```cpp
static bool IsInvariant(UInt8 byte , UInt8 mask) noexcept
```

判定单字节变换后是否不变。

- 参数 `byte`：输入字节。
- 参数 `mask`：变换参数。
- 返回：保持不变返回 true。
#### `XorMaskBytes::TransformWord`（方法）

```cpp
static UInt64 TransformWord(UInt64 word , UInt8 mask) noexcept
```

按字节批量施加变换到 64 位字。

- 参数 `word`：输入字。
- 参数 `mask`：变换参数。
- 返回：变换后的字。
## ASL/Buffers/Binary/BinaryPrimitives.h

#### `ReverseBytes`（方法）

```cpp
inline T ReverseBytes(T value) noexcept
```

按字节反转一个平凡可拷贝的标量

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LoadLittleEndian`（方法）

```cpp
inline T LoadLittleEndian(const Byte* source) noexcept
```

执行 `LoadLittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LoadBigEndian`（方法）

```cpp
inline T LoadBigEndian(const Byte* source) noexcept
```

执行 `LoadBigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StoreLittleEndian`（方法）

```cpp
inline void StoreLittleEndian(Byte* destination, T value) noexcept
```

执行 `StoreLittleEndian` 定义的操作；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StoreBigEndian`（方法）

```cpp
inline void StoreBigEndian(Byte* destination, T value) noexcept
```

执行 `StoreBigEndian` 定义的操作；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives`（类型）

```cpp
class BinaryPrimitives {
```

类型 `BinaryPrimitives`：职责与用法见下列公开成员。

#### `BinaryPrimitives::ReverseEndianness`（方法）

```cpp
static UInt16 ReverseEndianness(UInt16 value) noexcept
```

按实现定义的顺序重排当前对象的内容。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReverseEndianness`（方法）

```cpp
static UInt32 ReverseEndianness(UInt32 value) noexcept
```

按实现定义的顺序重排当前对象的内容。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReverseEndianness`（方法）

```cpp
static UInt64 ReverseEndianness(UInt64 value) noexcept
```

按实现定义的顺序重排当前对象的内容。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadInt16LittleEndian`（方法）

```cpp
static Int16 ReadInt16LittleEndian(const Byte* source) noexcept
```

执行 `ReadInt16LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadUInt16LittleEndian`（方法）

```cpp
static UInt16 ReadUInt16LittleEndian(const Byte* source) noexcept
```

执行 `ReadUInt16LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadInt32LittleEndian`（方法）

```cpp
static Int32 ReadInt32LittleEndian(const Byte* source) noexcept
```

执行 `ReadInt32LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadUInt32LittleEndian`（方法）

```cpp
static UInt32 ReadUInt32LittleEndian(const Byte* source) noexcept
```

执行 `ReadUInt32LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadInt64LittleEndian`（方法）

```cpp
static Int64 ReadInt64LittleEndian(const Byte* source) noexcept
```

执行 `ReadInt64LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadUInt64LittleEndian`（方法）

```cpp
static UInt64 ReadUInt64LittleEndian(const Byte* source) noexcept
```

执行 `ReadUInt64LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadDoubleLittleEndian`（方法）

```cpp
static double ReadDoubleLittleEndian(const Byte* source) noexcept
```

执行 `ReadDoubleLittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadSingleLittleEndian`（方法）

```cpp
static float ReadSingleLittleEndian(const Byte* source) noexcept
```

执行 `ReadSingleLittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadInt16BigEndian`（方法）

```cpp
static Int16 ReadInt16BigEndian(const Byte* source) noexcept
```

执行 `ReadInt16BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadUInt16BigEndian`（方法）

```cpp
static UInt16 ReadUInt16BigEndian(const Byte* source) noexcept
```

执行 `ReadUInt16BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadInt32BigEndian`（方法）

```cpp
static Int32 ReadInt32BigEndian(const Byte* source) noexcept
```

执行 `ReadInt32BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadUInt32BigEndian`（方法）

```cpp
static UInt32 ReadUInt32BigEndian(const Byte* source) noexcept
```

执行 `ReadUInt32BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadInt64BigEndian`（方法）

```cpp
static Int64 ReadInt64BigEndian(const Byte* source) noexcept
```

执行 `ReadInt64BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadUInt64BigEndian`（方法）

```cpp
static UInt64 ReadUInt64BigEndian(const Byte* source) noexcept
```

执行 `ReadUInt64BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadDoubleBigEndian`（方法）

```cpp
static double ReadDoubleBigEndian(const Byte* source) noexcept
```

执行 `ReadDoubleBigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::ReadSingleBigEndian`（方法）

```cpp
static float ReadSingleBigEndian(const Byte* source) noexcept
```

执行 `ReadSingleBigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteInt16LittleEndian`（方法）

```cpp
static void WriteInt16LittleEndian(Byte* destination, Int16 value) noexcept
```

执行 `WriteInt16LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteUInt16LittleEndian`（方法）

```cpp
static void WriteUInt16LittleEndian(Byte* destination, UInt16 value) noexcept
```

执行 `WriteUInt16LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteInt32LittleEndian`（方法）

```cpp
static void WriteInt32LittleEndian(Byte* destination, Int32 value) noexcept
```

执行 `WriteInt32LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteUInt32LittleEndian`（方法）

```cpp
static void WriteUInt32LittleEndian(Byte* destination, UInt32 value) noexcept
```

执行 `WriteUInt32LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteInt64LittleEndian`（方法）

```cpp
static void WriteInt64LittleEndian(Byte* destination, Int64 value) noexcept
```

执行 `WriteInt64LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteUInt64LittleEndian`（方法）

```cpp
static void WriteUInt64LittleEndian(Byte* destination, UInt64 value) noexcept
```

执行 `WriteUInt64LittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteDoubleLittleEndian`（方法）

```cpp
static void WriteDoubleLittleEndian(Byte* destination, double value) noexcept
```

执行 `WriteDoubleLittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteSingleLittleEndian`（方法）

```cpp
static void WriteSingleLittleEndian(Byte* destination, float value) noexcept
```

执行 `WriteSingleLittleEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteInt16BigEndian`（方法）

```cpp
static void WriteInt16BigEndian(Byte* destination, Int16 value) noexcept
```

执行 `WriteInt16BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteUInt16BigEndian`（方法）

```cpp
static void WriteUInt16BigEndian(Byte* destination, UInt16 value) noexcept
```

执行 `WriteUInt16BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteInt32BigEndian`（方法）

```cpp
static void WriteInt32BigEndian(Byte* destination, Int32 value) noexcept
```

执行 `WriteInt32BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteUInt32BigEndian`（方法）

```cpp
static void WriteUInt32BigEndian(Byte* destination, UInt32 value) noexcept
```

执行 `WriteUInt32BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteInt64BigEndian`（方法）

```cpp
static void WriteInt64BigEndian(Byte* destination, Int64 value) noexcept
```

执行 `WriteInt64BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteUInt64BigEndian`（方法）

```cpp
static void WriteUInt64BigEndian(Byte* destination, UInt64 value) noexcept
```

执行 `WriteUInt64BigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteDoubleBigEndian`（方法）

```cpp
static void WriteDoubleBigEndian(Byte* destination, double value) noexcept
```

执行 `WriteDoubleBigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::WriteSingleBigEndian`（方法）

```cpp
static void WriteSingleBigEndian(Byte* destination, float value) noexcept
```

执行 `WriteSingleBigEndian` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BinaryPrimitives::TryReadInt16LittleEndian`（方法）

```cpp
static bool TryReadInt16LittleEndian(Collections::Span<const Byte> source, Int16& value) noexcept
```

函数 `TryReadInt16LittleEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadUInt16LittleEndian`（方法）

```cpp
static bool TryReadUInt16LittleEndian(Collections::Span<const Byte> source, UInt16& value) noexcept
```

函数 `TryReadUInt16LittleEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadInt32LittleEndian`（方法）

```cpp
static bool TryReadInt32LittleEndian(Collections::Span<const Byte> source, Int32& value) noexcept
```

函数 `TryReadInt32LittleEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadUInt32LittleEndian`（方法）

```cpp
static bool TryReadUInt32LittleEndian(Collections::Span<const Byte> source, UInt32& value) noexcept
```

函数 `TryReadUInt32LittleEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadInt64LittleEndian`（方法）

```cpp
static bool TryReadInt64LittleEndian(Collections::Span<const Byte> source, Int64& value) noexcept
```

函数 `TryReadInt64LittleEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadUInt64LittleEndian`（方法）

```cpp
static bool TryReadUInt64LittleEndian(Collections::Span<const Byte> source, UInt64& value) noexcept
```

函数 `TryReadUInt64LittleEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadDoubleLittleEndian`（方法）

```cpp
static bool TryReadDoubleLittleEndian(Collections::Span<const Byte> source, double& value) noexcept
```

函数 `TryReadDoubleLittleEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadInt32BigEndian`（方法）

```cpp
static bool TryReadInt32BigEndian(Collections::Span<const Byte> source, Int32& value) noexcept
```

函数 `TryReadInt32BigEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadInt64BigEndian`（方法）

```cpp
static bool TryReadInt64BigEndian(Collections::Span<const Byte> source, Int64& value) noexcept
```

函数 `TryReadInt64BigEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryReadDoubleBigEndian`（方法）

```cpp
static bool TryReadDoubleBigEndian(Collections::Span<const Byte> source, double& value) noexcept
```

函数 `TryReadDoubleBigEndian`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteInt16LittleEndian`（方法）

```cpp
static bool TryWriteInt16LittleEndian(Collections::Span<Byte> destination, Int16 value) noexcept
```

函数 `TryWriteInt16LittleEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteUInt16LittleEndian`（方法）

```cpp
static bool TryWriteUInt16LittleEndian(Collections::Span<Byte> destination, UInt16 value) noexcept
```

函数 `TryWriteUInt16LittleEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteInt32LittleEndian`（方法）

```cpp
static bool TryWriteInt32LittleEndian(Collections::Span<Byte> destination, Int32 value) noexcept
```

函数 `TryWriteInt32LittleEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteUInt32LittleEndian`（方法）

```cpp
static bool TryWriteUInt32LittleEndian(Collections::Span<Byte> destination, UInt32 value) noexcept
```

函数 `TryWriteUInt32LittleEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteInt64LittleEndian`（方法）

```cpp
static bool TryWriteInt64LittleEndian(Collections::Span<Byte> destination, Int64 value) noexcept
```

函数 `TryWriteInt64LittleEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteUInt64LittleEndian`（方法）

```cpp
static bool TryWriteUInt64LittleEndian(Collections::Span<Byte> destination, UInt64 value) noexcept
```

函数 `TryWriteUInt64LittleEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteInt32BigEndian`（方法）

```cpp
static bool TryWriteInt32BigEndian(Collections::Span<Byte> destination, Int32 value) noexcept
```

函数 `TryWriteInt32BigEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteInt64BigEndian`（方法）

```cpp
static bool TryWriteInt64BigEndian(Collections::Span<Byte> destination, Int64 value) noexcept
```

函数 `TryWriteInt64BigEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BinaryPrimitives::TryWriteDoubleBigEndian`（方法）

```cpp
static bool TryWriteDoubleBigEndian(Collections::Span<Byte> destination, double value) noexcept
```

函数 `TryWriteDoubleBigEndian`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
## ASL/Buffers/Binary/BitStream.h

#### `BitOrder`（类型）

```cpp
enum class BitOrder : UInt8 {
```

位序：决定一个字节内部各位被写入 / 读取的先后顺序。

#### `MostSignificantFirst`（枚举值）

```cpp
MostSignificantFirst = 0
```

最高有效位优先（RFC 1951、GIF、DNS、多数网络协议）。

#### `LeastSignificantFirst`（枚举值）

```cpp
LeastSignificantFirst = 1
```

最低有效位优先（部分图像与压缩格式的 LSB-first 变体）。

#### `VarInt`（类型）

```cpp
struct VarInt final {
```

LEB128 变长整数与 zigzag 映射的纯函数集合。

#### `VarInt::SizeOf`（方法）

```cpp
static SizeType SizeOf(UInt64 value) noexcept
```

无符号变长整数占用的字节数（1 到 10）。

- 参数 `value`：待编码的值。
- 返回：编码后的字节数。
#### `VarInt::ZigZagEncode`（方法）

```cpp
static UInt64 ZigZagEncode(Int64 value) noexcept
```

把有符号整数映射为无符号整数（小数值映射到小码位）。

- 参数 `value`：有符号输入。
- 返回：zigzag 编码结果。
#### `VarInt::ZigZagDecode`（方法）

```cpp
static Int64 ZigZagDecode(UInt64 value) noexcept
```

zigzag 解码，与 `ZigZagEncode` 互逆。

- 参数 `value`：zigzag 编码值。
- 返回：原始有符号整数。
#### `BitWriter`（类型）

```cpp
class BitWriter final {
```

按位写入字节序列。未满一个字节的位暂存到对齐或取结果时补零。

#### `BitWriter::BitWriter`（方法）

```cpp
explicit BitWriter(BitOrder bitOrder = BitOrder::MostSignificantFirst) noexcept : destination(nullptr) , order(bitOrder) , pending(0) , pendingCount(0) , baseCount(0) , totalBits(0)
```

构造一个使用内部缓冲的写入器。

- 参数 `bitOrder`：位序，默认 MSB 优先。
#### `BitWriter::BitWriter`（方法）

```cpp
explicit BitWriter(Collections::List<Byte>& target, BitOrder bitOrder = BitOrder::MostSignificantFirst) noexcept : destination(&target) , order(bitOrder) , pending(0) , pendingCount(0) , baseCount(target.Count()) , totalBits(0)
```

构造一个追加写入外部列表的写入器（列表原有内容不受影响）。

- 参数 `target`：目标字节列表，必须比写入器存活更久。
- 参数 `bitOrder`：位序，默认 MSB 优先。
#### `BitWriter::BitWriter`（方法）

```cpp
BitWriter(const BitWriter&)
```

构造 `BitWriter`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BitWriter&`。
#### `BitWriter::operator`（方法）

```cpp
BitWriter& operator=(const BitWriter&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const BitWriter&`。
- 返回：操作结果。
#### `BitWriter::BitWriter`（方法）

```cpp
BitWriter(BitWriter&&) noexcept
```

构造 `BitWriter`：按参数初始化实例。

- 参数 `arg1`：输入参数 `BitWriter&&`。
#### `BitWriter::operator`（方法）

```cpp
BitWriter& operator=(BitWriter&&) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `BitWriter&&`。
- 返回：操作结果。
#### `BitWriter::~BitWriter`（方法）

```cpp
~BitWriter()
```

函数 `~BitWriter`：按参数完成对应操作。

- 返回：操作结果。
#### `BitWriter::Order`（方法）

```cpp
BitOrder Order() const noexcept
```

位序。

- 返回：构造时指定的位序。
#### `BitWriter::BytesWritten`（方法）

```cpp
SizeType BytesWritten() const noexcept
```

已落盘的完整字节数（不含暂存位）。

- 返回：本写入器追加的字节数。
#### `BitWriter::BitsWritten`（方法）

```cpp
SizeType BitsWritten() const noexcept
```

累计写入的位数，包含尚未落盘的部分。

- 返回：位数。
#### `BitWriter::IsUnaligned`（方法）

```cpp
bool IsUnaligned() const noexcept
```

当前是否不在字节边界上。

- 返回：存在暂存位时返回 true。
#### `BitWriter::WriteBits`（方法）

```cpp
void WriteBits(UInt64 value, Int32 count)
```

写入低 位。

- 参数 `value`：取值来源，只使用最低 count 位。
- 参数 `count`：位宽，取值 1 到 64。
#### `BitWriter::WriteByte`（方法）

```cpp
void WriteByte(UInt8 value)
```

写入一个字节（8 位）。

- 参数 `value`：字节值。
#### `BitWriter::WriteBytes`（方法）

```cpp
void WriteBytes(const void* data, SizeType length)
```

逐字节写入一段内存。

- 参数 `data`：源数据。
- 参数 `length`：字节数。
#### `BitWriter::WriteVarUInt`（方法）

```cpp
void WriteVarUInt(UInt64 value)
```

写入 LEB128 无符号变长整数。

- 参数 `value`：待编码值。
#### `BitWriter::WriteVarInt`（方法）

```cpp
void WriteVarInt(Int64 value)
```

写入 zigzag + LEB128 有符号变长整数。

- 参数 `value`：有符号整数。
#### `BitWriter::Align`（方法）

```cpp
void Align() noexcept
```

把暂存的位补零并落盘，使位置回到字节边界。

#### `BitWriter::Reset`（方法）

```cpp
void Reset() noexcept
```

清空缓冲并复位计数（外部目标中已追加的字节不会被移除）。

#### `BitWriter::Bytes`（方法）

```cpp
const Collections::List<Byte>& Bytes() const noexcept
```

只读访问已写入的字节（含未对齐时的部分字节补零结果之前的内容）。

- 返回：字节列表引用。
#### `BitWriter::TakeBytes`（方法）

```cpp
Collections::List<Byte> TakeBytes()
```

取出内部缓冲（仅适用于自有缓冲的写入器，会先自动对齐）。

- 返回：字节列表。
#### `BitReader`（类型）

```cpp
class BitReader final {
```

按位读取字节序列，所有读取都有失败返回而不越界。

#### `BitReader::BitReader`（方法）

```cpp
BitReader(const void* data, SizeType length, BitOrder bitOrder = BitOrder::MostSignificantFirst) noexcept : source(static_cast<const Byte*>(data)) , size(data == nullptr ? 0 : length) , nextByte(0) , current(0) , available(0) , order(bitOrder) , consumedBits(0)
```

用指针与长度构造读取器。

- 参数 `data`：数据起点，可为空（此时任何读取都会失败）。
- 参数 `length`：字节数。
- 参数 `bitOrder`：位序，默认 MSB 优先。
#### `BitReader::BitReader`（方法）

```cpp
explicit BitReader(Collections::Span<const Byte> data, BitOrder bitOrder = BitOrder::MostSignificantFirst) noexcept : source(data.Data()) , size(data.Count()) , nextByte(0) , current(0) , available(0) , order(bitOrder) , consumedBits(0)
```

用 Span 构造读取器。

- 参数 `data`：数据视图。
- 参数 `bitOrder`：位序，默认 MSB 优先。
#### `BitReader::BitReader`（方法）

```cpp
BitReader(const BitReader&)
```

构造 `BitReader`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BitReader&`。
#### `BitReader::operator`（方法）

```cpp
BitReader& operator=(const BitReader&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const BitReader&`。
- 返回：操作结果。
#### `BitReader::BitReader`（方法）

```cpp
BitReader(BitReader&&) noexcept
```

构造 `BitReader`：按参数初始化实例。

- 参数 `arg1`：输入参数 `BitReader&&`。
#### `BitReader::operator`（方法）

```cpp
BitReader& operator=(BitReader&&) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `BitReader&&`。
- 返回：操作结果。
#### `BitReader::~BitReader`（方法）

```cpp
~BitReader()
```

函数 `~BitReader`：按参数完成对应操作。

- 返回：操作结果。
#### `BitReader::Order`（方法）

```cpp
BitOrder Order() const noexcept
```

位序。

- 返回：构造时指定的位序。
#### `BitReader::BitsRemaining`（方法）

```cpp
SizeType BitsRemaining() const noexcept
```

剩余可读位数（含当前字节中的未消耗位）。

- 返回：位数。
#### `BitReader::BitPosition`（方法）

```cpp
SizeType BitPosition() const noexcept
```

累计已消耗的位数。

- 返回：位数。
#### `BitReader::IsAtEnd`（方法）

```cpp
bool IsAtEnd() const noexcept
```

是否已到达末尾（没有可读位）。

- 返回：无剩余位数时返回 true。
#### `BitReader::IsUnaligned`（方法）

```cpp
bool IsUnaligned() const noexcept
```

当前是否不在字节边界上。

- 返回：已消费位数不是 8 的倍数时返回 true。
#### `BitReader::TryReadBits`（方法）

```cpp
bool TryReadBits(Int32 count, UInt64& value) noexcept
```

尝试读取 位。

- 参数 `count`：位宽，取值 1 到 64。
- 参数 `value`：输出值，只包含读到的位。
- 返回：位不足或参数越界时 false，且不消耗任何数据。
#### `BitReader::ReadBits`（方法）

```cpp
UInt64 ReadBits(Int32 count)
```

读取指定位宽，位不足时抛出 FormatException。

- 参数 `count`：位宽，取值 1 到 64。
- 返回：读到的值。
#### `BitReader::TryReadByte`（方法）

```cpp
bool TryReadByte(UInt8& value) noexcept
```

尝试读取一个字节。

- 参数 `value`：输出字节。
- 返回：位不足时 false。
#### `BitReader::ReadByte`（方法）

```cpp
UInt8 ReadByte()
```

读取一个字节，位不足时抛出 FormatException。

- 返回：字节值。
#### `BitReader::TryReadBytes`（方法）

```cpp
bool TryReadBytes(void* destination, SizeType length) noexcept
```

尝试读取一段字节到外部缓冲。

- 参数 `destination`：目标缓冲。
- 参数 `length`：字节数。
- 返回：位不足时 false，此时不会写入任何字节。
#### `BitReader::TryReadVarUInt`（方法）

```cpp
bool TryReadVarUInt(UInt64& value) noexcept
```

尝试读取 LEB128 无符号变长整数。

- 参数 `value`：输出值。
- 返回：位不足、编码超过 10 字节或高位移出 64 位时 false。
#### `BitReader::TryReadVarInt`（方法）

```cpp
bool TryReadVarInt(Int64& value) noexcept
```

尝试读取 zigzag + LEB128 有符号变长整数。

- 参数 `value`：输出值。
- 返回：失败条件同 `TryReadVarUInt`。
#### `BitReader::Align`（方法）

```cpp
void Align() noexcept
```

丢弃当前字节中剩余的位，回到字节边界。

## ASL/Buffers/Binary/ByteStuffing.h

#### `Cobs`（类型）

```cpp
class Cobs final {
```

COBS 帧编码。

#### `Cobs::MaximumBlock`（字段）

```cpp
static constexpr SizeType MaximumBlock = 254
```

单个长度前缀能表达的最大块长。

#### `Cobs::MaxEncodedLength`（方法）

```cpp
static SizeType MaxEncodedLength(SizeType length) noexcept
```

编码后长度的上界（真实长度可能更小）。

- 参数 `length`：原始字节数。
- 返回：最坏情况下的编码长度。
#### `Cobs::Encode`（方法）

```cpp
static SizeType Encode(const void* data, SizeType length, Collections::List<Byte>& output)
```

把数据编码为不含 0x00 的字节序列，追加到 。

- 参数 `data`：原始数据起点，可为空（此时按空输入处理）。
- 参数 `length`：原始字节数。
- 参数 `output`：输出列表，追加写入。
- 返回：本次追加的字节数。
#### `Cobs::Encode`（方法）

```cpp
static Collections::List<Byte> Encode(const void* data, SizeType length)
```

把数据编码为不含 0x00 的字节序列。

- 参数 `data`：原始数据起点。
- 参数 `length`：原始字节数。
- 返回：编码结果。
#### `Cobs::Decode`（方法）

```cpp
static bool Decode(const void* data, SizeType length, Collections::List<Byte>& output)
```

解码 COBS 数据，追加到 ；失败时不追加任何字节。

- 参数 `data`：编码数据起点。
- 参数 `length`：编码字节数。
- 参数 `output`：输出列表，成功时追加写入。
- 返回：格式非法时 false。
#### `Cobs::TryDecode`（方法）

```cpp
static bool TryDecode(const void* data, SizeType length, Collections::List<Byte>& decoded)
```

解码 COBS 数据到新列表。

- 参数 `data`：编码数据起点。
- 参数 `length`：编码字节数。
- 参数 `decoded`：输出列表；失败时不修改。
- 返回：格式非法时 false。
## ASL/Buffers/Binary/Endian.h

#### `Endian`（类型）

```cpp
class Endian {
```

字节序读写与转换工具（Boost.Endian 风格）

#### `Endian::Endian`（方法）

```cpp
Endian()
```

提供 `Endian` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::IsLittleEndian`（方法）

```cpp
static constexpr bool IsLittleEndian() noexcept
```

主机是否为小端。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::IsBigEndian`（方法）

```cpp
static constexpr bool IsBigEndian() noexcept
```

主机是否为大端。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::ByteSwap`（方法）

```cpp
static T ByteSwap(T value) noexcept
```

反转任意平凡可拷贝标量的字节序（boost::endian_reverse）。

- 参数 `value`：待反转的值。
- 返回：反转后的值。
#### `Endian::LoadLittle`（方法）

```cpp
static T LoadLittle(const Byte* source) noexcept
```

按小端读取一个标量（调用方保证至少有 sizeof(T) 字节）。

- 参数 `source`：源缓冲区。
- 返回：读取到的值。
#### `Endian::LoadBig`（方法）

```cpp
static T LoadBig(const Byte* source) noexcept
```

按大端读取一个标量（调用方保证至少有 sizeof(T) 字节）。

- 参数 `source`：源缓冲区。
- 返回：读取到的值。
#### `Endian::StoreLittle`（方法）

```cpp
static void StoreLittle(Byte* destination, T value) noexcept
```

按小端写入一个标量（调用方保证至少有 sizeof(T) 字节）。

- 参数 `destination`：目标缓冲区。
- 参数 `value`：待写入的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::StoreBig`（方法）

```cpp
static void StoreBig(Byte* destination, T value) noexcept
```

按大端写入一个标量（调用方保证至少有 sizeof(T) 字节）。

- 参数 `destination`：目标缓冲区。
- 参数 `value`：待写入的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::TryLoadLittle`（方法）

```cpp
static bool TryLoadLittle(Collections::Span<const Byte> source, T& value) noexcept
```

从 Span 的小端字节读取；长度不足时返回 false 且不修改 value。

- 参数 `source`：源字节视图。
- 参数 `value`：读取结果。
- 返回：成功时为 true。
#### `Endian::TryLoadBig`（方法）

```cpp
static bool TryLoadBig(Collections::Span<const Byte> source, T& value) noexcept
```

从 Span 的大端字节读取；长度不足时返回 false 且不修改 value。

- 参数 `source`：源字节视图。
- 参数 `value`：读取结果。
- 返回：成功时为 true。
#### `Endian::TryStoreLittle`（方法）

```cpp
static bool TryStoreLittle(Collections::Span<Byte> destination, T value) noexcept
```

把标量按小端写入 Span；空间不足时返回 false。

- 参数 `destination`：目标字节视图。
- 参数 `value`：待写入的值。
- 返回：成功时为 true。
#### `Endian::TryStoreBig`（方法）

```cpp
static bool TryStoreBig(Collections::Span<Byte> destination, T value) noexcept
```

把标量按大端写入 Span；空间不足时返回 false。

- 参数 `destination`：目标字节视图。
- 参数 `value`：待写入的值。
- 返回：成功时为 true。
#### `Endian::NativeToLittle`（方法）

```cpp
static T NativeToLittle(T value) noexcept
```

主机序 → 小端表示（boost::endian native_to_little）。

- 参数 `value`：主机序的值。
- 返回：小端表示下的位模式。
#### `Endian::LittleToNative`（方法）

```cpp
static T LittleToNative(T value) noexcept
```

小端表示 → 主机序。

- 参数 `value`：小端位模式。
- 返回：主机序的值。
#### `Endian::NativeToBig`（方法）

```cpp
static T NativeToBig(T value) noexcept
```

主机序 → 大端表示（boost::endian native_to_big）。

- 参数 `value`：主机序的值。
- 返回：大端表示下的位模式。
#### `Endian::BigToNative`（方法）

```cpp
static T BigToNative(T value) noexcept
```

大端表示 → 主机序。

- 参数 `value`：大端位模式。
- 返回：主机序的值。
#### `Endian::LoadLittle16`（方法）

```cpp
static UInt16 LoadLittle16(const Byte* source) noexcept
```

16 位无符号小端读取。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::LoadLittle32`（方法）

```cpp
static UInt32 LoadLittle32(const Byte* source) noexcept
```

32 位无符号小端读取。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::LoadLittle64`（方法）

```cpp
static UInt64 LoadLittle64(const Byte* source) noexcept
```

64 位无符号小端读取。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::LoadBig16`（方法）

```cpp
static UInt16 LoadBig16(const Byte* source) noexcept
```

16 位无符号大端读取。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::LoadBig32`（方法）

```cpp
static UInt32 LoadBig32(const Byte* source) noexcept
```

32 位无符号大端读取。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::LoadBig64`（方法）

```cpp
static UInt64 LoadBig64(const Byte* source) noexcept
```

64 位无符号大端读取。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::StoreLittle16`（方法）

```cpp
static void StoreLittle16(Byte* destination, UInt16 value) noexcept
```

16 位无符号小端写入。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::StoreLittle32`（方法）

```cpp
static void StoreLittle32(Byte* destination, UInt32 value) noexcept
```

32 位无符号小端写入。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::StoreLittle64`（方法）

```cpp
static void StoreLittle64(Byte* destination, UInt64 value) noexcept
```

64 位无符号小端写入。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::StoreBig16`（方法）

```cpp
static void StoreBig16(Byte* destination, UInt16 value) noexcept
```

16 位无符号大端写入。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::StoreBig32`（方法）

```cpp
static void StoreBig32(Byte* destination, UInt32 value) noexcept
```

32 位无符号大端写入。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian::StoreBig64`（方法）

```cpp
static void StoreBig64(Byte* destination, UInt64 value) noexcept
```

64 位无符号大端写入。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Buffers/Binary/PrimitiveReaderWriter.h

#### `NormalizeEndian`（方法）

```cpp
inline ASL::Endian NormalizeEndian(ASL::Endian endian) noexcept
```

把外部传入的字节序归一化为 Little 或 Big。

- 参数 `endian`：外部传入的字节序。
- 返回：归一化后的字节序。
- 说明：ASL::Endian 还有 Unknown 成员。Unknown 表示"尚未确定 / 跟随主机"， 而 ASL 支持的目标机原生都是小端（HostIsLittleEndian），因此把它 归一到 Little 与"跟随主机"等价；同时让热路径里只剩两种取值， Reader / Writer 用同一归一化规则必然给出同一结果。
#### `LoadScalar`（方法）

```cpp
inline T LoadScalar(const Byte* source, ASL::Endian endian) noexcept
```

按构造时固定的字节序读取一个平凡可拷贝标量。

- 参数 `source`：源字节指针，调用方保证至少有 sizeof(T) 字节。
- 参数 `endian`：已归一化的字节序。
- 返回：按字节序还原的标量。
- 说明：这里不查长度：调用方每个 Try* 已先检查过 Remaining()，故可安全 memcpy。 端序分支委托 Endian 门面，它复用 BinaryPrimitives 的 LoadLittleEndian / LoadBigEndian（memcpy + 编译期字节序判断，编译器折叠成 mov / bswap）， 保证本模块与库里其它二进制代码给出逐位一致的结果。
#### `StoreScalar`（方法）

```cpp
inline void StoreScalar(Byte* destination, T value, ASL::Endian endian) noexcept
```

按构造时固定的字节序写入一个平凡可拷贝标量。

- 参数 `destination`：目标字节指针，调用方保证至少有 sizeof(T) 字节。
- 参数 `value`：待写入的标量。
- 参数 `endian`：已归一化的字节序。
- 说明：与 LoadScalar 对称，走同一套 Store* 门面；端序在构造时归一，写端与 读端共享同一判断，避免"小端写、大端读"这类不对称错误。
#### `PrimitiveReader`（类型）

```cpp
class PrimitiveReader final {
```

带游标的只读二进制反序列化器。

- 说明：把定长整数 / 浮点、varint / ZigZag、字节块与 Span 串成一条单调前进的 字节流。每条 Try* 都遵守"全有或全无"：容量不足时返回 false，既不读越界， 也不推进游标——失败对调用方零副作用。 字节序参数类型是 ASL::Endian 枚举；注意 ASL::Buffers::Binary::Endian 是 同名的 load/store 工具类，二者不可混用。
#### `PrimitiveReader::PrimitiveReader`（方法）

```cpp
explicit PrimitiveReader(Collections::Span<const Byte> source, ASL::Endian endian = ASL::Endian::Little) noexcept : sourceView(source) , position(0) , endianOrder(Implementation::NormalizeEndian(endian))
```

用一段只读字节视图构造读取器，游标从 0 开始。

- 参数 `source`：源字节视图，可为空 / 空指针。
- 参数 `endian`：定长字段的字节序，默认小端。
#### `PrimitiveReader::Position`（方法）

```cpp
SizeType Position() const noexcept
```

当前游标，即已消费的字节数。

- 返回：游标位置。
#### `PrimitiveReader::Remaining`（方法）

```cpp
SizeType Remaining() const noexcept
```

剩余可读字节数。

- 返回：剩余字节数。
#### `PrimitiveReader::IsComplete`（方法）

```cpp
bool IsComplete() const noexcept
```

游标是否已到达末尾（所有字节均已消费）。

- 返回：到达末尾返回 true。
#### `PrimitiveReader::Reset`（方法）

```cpp
void Reset() noexcept
```

把游标复位到 0，字节视图与字节序保持不变。

#### `PrimitiveReader::TryReadUInt8`（方法）

```cpp
bool TryReadUInt8(UInt8& value) noexcept
```

读取 1 字节无符号整数；单字节不受字节序影响。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
#### `PrimitiveReader::TryReadInt8`（方法）

```cpp
bool TryReadInt8(Int8& value) noexcept
```

读取 1 字节有符号整数（补码按位重新解释）。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
#### `PrimitiveReader::TryReadUInt16`（方法）

```cpp
bool TryReadUInt16(UInt16& value) noexcept
```

按构造时的字节序读取 16 位无符号整数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
#### `PrimitiveReader::TryReadInt16`（方法）

```cpp
bool TryReadInt16(Int16& value) noexcept
```

按构造时的字节序读取 16 位有符号整数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
- 说明：先读回无符号位型再 static_cast：C++20 起无符号到有符号转换为模 2^N 映射，不依赖实现。
#### `PrimitiveReader::TryReadUInt32`（方法）

```cpp
bool TryReadUInt32(UInt32& value) noexcept
```

按构造时的字节序读取 32 位无符号整数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
#### `PrimitiveReader::TryReadInt32`（方法）

```cpp
bool TryReadInt32(Int32& value) noexcept
```

按构造时的字节序读取 32 位有符号整数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
#### `PrimitiveReader::TryReadUInt64`（方法）

```cpp
bool TryReadUInt64(UInt64& value) noexcept
```

按构造时的字节序读取 64 位无符号整数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
#### `PrimitiveReader::TryReadInt64`（方法）

```cpp
bool TryReadInt64(Int64& value) noexcept
```

按构造时的字节序读取 64 位有符号整数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
#### `PrimitiveReader::TryReadFloat32`（方法）

```cpp
bool TryReadFloat32(Float32& value) noexcept
```

按构造时的字节序读取 32 位浮点数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
- 说明：浮点按 IEEE-754 位型 memcpy + 字节序反转还原，不引入 BitCast 依赖。
#### `PrimitiveReader::TryReadFloat64`（方法）

```cpp
bool TryReadFloat64(Float64& value) noexcept
```

按构造时的字节序读取 64 位浮点数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true。
#### `PrimitiveReader::TryReadVarUInt`（方法）

```cpp
bool TryReadVarUInt(UInt64& value) noexcept
```

读取 LEB128 编码的无符号变长整数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true；截断、溢出或空输入返回 false。
- 说明：varint 按定义与字节序无关，直接委托 VariableLength。其 TryDecodeUnsigned 保证失败时不修改 value；这里额外保证失败时游标不前进，避免半截 varint 让后续字段错位。成功时用返回的 consumed 推进游标（consumed 由编解码器 精确给出，不能想当然地按 sizeof 推进）。
#### `PrimitiveReader::TryReadVarInt`（方法）

```cpp
bool TryReadVarInt(Int64& value) noexcept
```

读取 ZigZag + LEB128 编码的有符号变长整数。

- 参数 `value`：读取结果，失败时保持不变。
- 返回：成功返回 true；截断、溢出或空输入返回 false。
- 说明：与 TryReadVarUInt 同样的"失败零副作用"约定；解码与溢出判定由 VariableLength::TryDecodeSigned 负责。
#### `PrimitiveReader::TryReadBytes`（方法）

```cpp
bool TryReadBytes(SizeType count, Collections::Span<const Byte>& value) noexcept
```

从当前游标切出 count 字节的只读子视图。

- 参数 `count`：要切出的字节数。
- 参数 `value`：成功时写入子视图。
- 返回：成功返回 true。
- 说明：返回的是视图而非拷贝，零分配。count == 0 时视为成功并返回空视图， 不要求底层 Span 有有效指针；count > 0 时先校验容量，失败不推进游标。
#### `PrimitiveReader::Skip`（方法）

```cpp
bool Skip(SizeType count) noexcept
```

跳过 count 字节（只推进游标，不读内容）。

- 参数 `count`：要跳过的字节数。
- 返回：成功返回 true。
- 说明：同样先检查后推进：跳过越界字节会破坏流的完整性，因此失败时游标不动。
#### `PrimitiveWriter`（类型）

```cpp
class PrimitiveWriter final {
```

带游标的只写二进制序列化器。

- 说明：与 PrimitiveReader 对称。每条 Try* 都"先检查后写"：容量不足时一个字节 都不写、游标不动，绝不留下半截字段让后续字节流错位。字节序在构造时固定， 用与 Reader 相同的字节序即可逐字节往返。
#### `PrimitiveWriter::PrimitiveWriter`（方法）

```cpp
explicit PrimitiveWriter(Collections::Span<Byte> destination, ASL::Endian endian = ASL::Endian::Little) noexcept : destinationView(destination) , position(0) , endianOrder(Implementation::NormalizeEndian(endian))
```

用一段可写字节视图构造写入器，游标从 0 开始。

- 参数 `destination`：目标字节视图，可为空 / 空指针。
- 参数 `endian`：定长字段的字节序，默认小端。
#### `PrimitiveWriter::Position`（方法）

```cpp
SizeType Position() const noexcept
```

当前游标，即已写入的字节数。

- 返回：游标位置。
#### `PrimitiveWriter::Remaining`（方法）

```cpp
SizeType Remaining() const noexcept
```

剩余可写字节数。

- 返回：剩余字节数。
#### `PrimitiveWriter::Reset`（方法）

```cpp
void Reset() noexcept
```

把游标复位到 0，字节视图与字节序保持不变；可复用同一缓冲重新序列化。

#### `PrimitiveWriter::TryWriteUInt8`（方法）

```cpp
bool TryWriteUInt8(UInt8 value) noexcept
```

写入 1 字节无符号整数；单字节不受字节序影响。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteInt8`（方法）

```cpp
bool TryWriteInt8(Int8 value) noexcept
```

写入 1 字节有符号整数（按补码位型）。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteUInt16`（方法）

```cpp
bool TryWriteUInt16(UInt16 value) noexcept
```

按构造时的字节序写入 16 位无符号整数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteInt16`（方法）

```cpp
bool TryWriteInt16(Int16 value) noexcept
```

按构造时的字节序写入 16 位有符号整数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteUInt32`（方法）

```cpp
bool TryWriteUInt32(UInt32 value) noexcept
```

按构造时的字节序写入 32 位无符号整数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteInt32`（方法）

```cpp
bool TryWriteInt32(Int32 value) noexcept
```

按构造时的字节序写入 32 位有符号整数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteUInt64`（方法）

```cpp
bool TryWriteUInt64(UInt64 value) noexcept
```

按构造时的字节序写入 64 位无符号整数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteInt64`（方法）

```cpp
bool TryWriteInt64(Int64 value) noexcept
```

按构造时的字节序写入 64 位有符号整数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteFloat32`（方法）

```cpp
bool TryWriteFloat32(Float32 value) noexcept
```

按构造时的字节序写入 32 位浮点数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
- 说明：浮点按 IEEE-754 位型 memcpy + 字节序反转写出，不引入 BitCast 依赖。
#### `PrimitiveWriter::TryWriteFloat64`（方法）

```cpp
bool TryWriteFloat64(Float64 value) noexcept
```

按构造时的字节序写入 64 位浮点数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
#### `PrimitiveWriter::TryWriteVarUInt`（方法）

```cpp
bool TryWriteVarUInt(UInt64 value) noexcept
```

写入 LEB128 编码的无符号变长整数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
- 说明：varint 与字节序无关，委托 VariableLength::EncodeUnsigned。它先算出 总长度再写：容量不足时返回 0 且不写任何字节，所以这里绝不会留下 半截 varint 让后续字段错位；游标只在 written > 0 时按实际写入数推进。
#### `PrimitiveWriter::TryWriteVarInt`（方法）

```cpp
bool TryWriteVarInt(Int64 value) noexcept
```

写入 ZigZag + LEB128 编码的有符号变长整数。

- 参数 `value`：待写入的值。
- 返回：成功返回 true。
- 说明：委托 VariableLength::EncodeSigned（内部先 ZigZag 再 LEB128），任一失败均不写不推进。
#### `PrimitiveWriter::TryWriteBytes`（方法）

```cpp
bool TryWriteBytes(Collections::Span<const Byte> value) noexcept
```

把一段字节原样写入当前游标位置。

- 参数 `value`：源字节视图，可为空。
- 返回：成功返回 true。
- 说明：使用 memcpy 而非逐字节循环，编译器可生成向量化拷贝；count == 0 时 视为成功且不推进游标；count > 0 时先校验目标容量与源指针，失败零写入。
## ASL/Buffers/Text/Base16.h

#### `Base16`（类型）

```cpp
class Base16 final {
```

Base16（十六进制）编解码。

#### `Base16::Base16`（方法）

```cpp
Base16()
```

构造 `Base16`：按参数初始化实例。

#### `Base16::Encode`（方法）

```cpp
static String Encode(const Byte* data, SizeType length, bool uppercase = true)
```

编码为十六进制文本。

- 参数 `data`：字节起点。
- 参数 `length`：字节数。
- 参数 `uppercase`：是否使用大写字母。
- 返回：十六进制文本。
#### `Base16::TryDecode`（方法）

```cpp
static bool TryDecode(StringView text, Collections::List<Byte>& output)
```

解码十六进制文本。

- 参数 `text`：文本（大小写不敏感）。
- 参数 `output`：输出字节（失败时清空）。
- 返回：成功时 true。
## ASL/Buffers/Text/Base32.h

#### `Base32`（类型）

```cpp
class Base32 final {
```

Base32 与 Base32Hex 编解码（RFC 4648）。

#### `Base32::Base32`（方法）

```cpp
Base32()
```

构造 `Base32`：按参数初始化实例。

#### `Base32::Encode`（方法）

```cpp
static String Encode(const Byte* data, SizeType length)
```

编码为标准 Base32（A-Z2-7）。

- 参数 `data`：字节起点。
- 参数 `length`：字节数。
- 返回：Base32 文本（含 padding）。
#### `Base32::TryDecode`（方法）

```cpp
static bool TryDecode(StringView text, Collections::List<Byte>& output)
```

解码标准 Base32。

- 参数 `text`：Base32 文本（大小写不敏感，padding 可省略）。
- 参数 `output`：输出字节（失败时清空）。
- 返回：成功时 true。
#### `Base32::EncodeHex`（方法）

```cpp
static String EncodeHex(const Byte* data, SizeType length)
```

编码为 Base32Hex（0-9A-V）。

- 参数 `data`：字节起点。
- 参数 `length`：字节数。
- 返回：Base32Hex 文本（含 padding）。
#### `Base32::TryDecodeHex`（方法）

```cpp
static bool TryDecodeHex(StringView text, Collections::List<Byte>& output)
```

解码 Base32Hex。

- 参数 `text`：Base32Hex 文本。
- 参数 `output`：输出字节（失败时清空）。
- 返回：成功时 true。
## ASL/Buffers/Text/Base58.h

#### `Base58Alphabet`（字段）

```cpp
inline constexpr char Base58Alphabet[] = "123456789ABCDEFGHJKLMNPQRSTUVWXYZabcdefghijkmnopqrstuvwxyz"
```

比特币的 Base58 字母表（不含 0 O I l）。

#### `Base58Index`（方法）

```cpp
inline Int32 Base58Index(char value) noexcept
```

把字符映射回 Base58 下标，-1 表示非法。

- 参数 `value`：字符。
- 返回：下标或 -1。
#### `Ascii85First`（字段）

```cpp
inline constexpr char Ascii85First = '!'
```

Ascii85 字母表起点字符。

#### `Z85Index`（方法）

```cpp
inline Int32 Z85Index(char value) noexcept
```

把字符映射回 Z85 下标，-1 表示非法。

- 参数 `value`：字符。
- 返回：下标或 -1。
#### `Base58`（类型）

```cpp
class Base58 final {
```

Base58 编解码（比特币字母表）。

#### `Base58::Encode`（方法）

```cpp
static String Encode(const void* data, SizeType length)
```

编码为 Base58 文本。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：编码结果；输入为空时返回空串。
#### `Base58::TryDecode`（方法）

```cpp
static bool TryDecode(const String& text, Collections::List<Byte>& output)
```

把 Base58 文本解码为字节。

- 参数 `text`：Base58 文本。
- 参数 `output`：输出列表，成功时被替换。
- 返回：含非法字符时 false，且不修改输出。
#### `Base58::EncodeCheck`（方法）

```cpp
static String EncodeCheck(const void* data, SizeType length)
```

编码为带双 SHA-256 校验的 Base58Check 文本。

- 参数 `data`：负载起点。
- 参数 `length`：负载字节数。
- 返回：Base58Check 文本。
#### `Base58::TryDecodeCheck`（方法）

```cpp
static bool TryDecodeCheck(const String& text, Collections::List<Byte>& output)
```

解码 Base58Check 文本并校验 4 字节校验和。

- 参数 `text`：Base58Check 文本。
- 参数 `output`：输出负载（不含校验字节）。
- 返回：格式非法或校验和不符时 false，且不修改输出。
#### `Ascii85`（类型）

```cpp
class Ascii85 final {
```

Ascii85（Adobe）编解码。

#### `Ascii85::Encode`（方法）

```cpp
static String Encode(const void* data, SizeType length, bool useZ = true)
```

编码为 Ascii85 文本。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 参数 `useZ`：整组全零是否缩写为单个 'z'。
- 返回：编码结果。
#### `Ascii85::TryDecode`（方法）

```cpp
static bool TryDecode(const String& text, Collections::List<Byte>& output)
```

把 Ascii85 文本解码为字节。

- 参数 `text`：Ascii85 文本（不含 <~ ~> 包装）。
- 参数 `output`：输出列表。
- 返回：含非法字符、组长度非法或数值溢出时 false，且不修改输出。
#### `Z85`（类型）

```cpp
class Z85 final {
```

Z85（ZeroMQ）编解码，要求输入长度为 4 的倍数。

#### `Z85::Encode`（方法）

```cpp
static String Encode(const void* data, SizeType length)
```

编码为 Z85 文本。

- 参数 `data`：数据起点，长度必须是 4 的倍数。
- 参数 `length`：字节数。
- 返回：编码结果；长度不是 4 的倍数时返回空串。
#### `Z85::TryDecode`（方法）

```cpp
static bool TryDecode(const String& text, Collections::List<Byte>& output)
```

把 Z85 文本解码为字节。

- 参数 `text`：Z85 文本，长度必须是 5 的倍数。
- 参数 `output`：输出列表。
- 返回：长度非法、含非法字符或数值溢出时 false，且不修改输出。
## ASL/Buffers/Text/Base64.h

#### `Base64`（类型）

```cpp
class Base64 final {
```

类型 `Base64`：职责与用法见下列公开成员。

#### `Base64::GetMaxEncodedToUtf8Length`（方法）

```cpp
static Int32 GetMaxEncodedToUtf8Length(SizeType sourceLength) noexcept
```

获取 `GetMaxEncodedToUtf8Length` 对应的值；只读，不改变对象状态。

- 参数 `sourceLength`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Base64::GetMaxDecodedFromUtf8Length`（方法）

```cpp
static Int32 GetMaxDecodedFromUtf8Length(SizeType sourceLength) noexcept
```

获取 `GetMaxDecodedFromUtf8Length` 对应的值；只读，不改变对象状态。

- 参数 `sourceLength`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Base64::EncodeToUtf8`（方法）

```cpp
static OperationStatus EncodeToUtf8(Collections::Span<const Byte> source, Collections::Span<Byte> destination, SizeType& bytesConsumed, SizeType& bytesWritten, bool isFinalBlock = true) noexcept
```

编码；成功时 bytesConsumed == source.Count()、Done

#### `Base64::DecodeFromUtf8`（方法）

```cpp
static OperationStatus DecodeFromUtf8(Collections::Span<const Byte> source, Collections::Span<Byte> destination, SizeType& bytesConsumed, SizeType& bytesWritten, bool isFinalBlock = true) noexcept
```

解码；末尾不完整的量子在 isFinalBlock = false 时留给下一块

#### `Base64::Encode`（方法）

```cpp
static void Encode(Collections::Span<const Byte> source, Collections::List<Byte>& destination)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Base64::TryDecode`（方法）

```cpp
static bool TryDecode(Collections::Span<const Byte> source, Collections::List<Byte>& destination)
```

函数 `TryDecode`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `destination`：输入参数 `destination`。
- 返回：操作结果。
## ASL/Buffers/Text/Base64Url.h

#### `Base64Url`（类型）

```cpp
class Base64Url {
```

类型 `Base64Url`：职责与用法见下列公开成员。

#### `Base64Url::Base64Url`（方法）

```cpp
Base64Url()
```

提供 `Base64Url` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Base64Url::Encode`（方法）

```cpp
static String Encode(const void* data, SizeType length)
```

编码为 URL 安全字符串（无填充）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Base64Url::Encode`（方法）

```cpp
static String Encode(const Collections::List<Byte>& data)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Base64Url::Encode`（方法）

```cpp
static String Encode(const String& text)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Base64Url::TryDecode`（方法）

```cpp
static bool TryDecode(const String& text, Collections::List<Byte>& output)
```

解码；遇到非法字符返回 false

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Base64Url::Decode`（方法）

```cpp
static Collections::List<Byte> Decode(const String& text)
```

解码失败时抛 FormatException 的便捷重载

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Buffers/Text/QuotedPrintable.h

#### `QuotedPrintableOptions`（类型）

```cpp
struct QuotedPrintableOptions final {
```

Quoted-Printable 编码选项。

#### `QuotedPrintableOptions::MaxLineLength`（字段）

```cpp
SizeType MaxLineLength = 76
```

最大行宽（含软换行的 '='），最小 4。

#### `QuotedPrintableOptions::UseCrLf`（字段）

```cpp
bool UseCrLf = true
```

软换行用 CRLF（false 时用 LF）。

#### `QuotedPrintableOptions::EncodeLineEndings`（字段）

```cpp
bool EncodeLineEndings = false
```

把输入中的 CR/LF 也编码成 =0D/=0A。

#### `QuotedPrintableOptions::EncodeWhitespace`（字段）

```cpp
bool EncodeWhitespace = true
```

总是把空格/制表符编码为 =20/=09。

#### `QuotedPrintable`（类型）

```cpp
class QuotedPrintable final {
```

Quoted-Printable 编解码。

#### `QuotedPrintable::Options`（别名）

```cpp
using Options = QuotedPrintableOptions
```

编码选项。

#### `QuotedPrintable::Encode`（方法）

```cpp
static String Encode(const Byte* data, SizeType length, const Options& options = Options())
```

把字节序列编码为 Quoted-Printable 文本。

#### `QuotedPrintable::Encode`（方法）

```cpp
static String Encode(StringView text, const Options& options = Options())
```

把字符串（按 UTF-8 字节）编码为 Quoted-Printable 文本。

#### `QuotedPrintable::TryDecode`（方法）

```cpp
static bool TryDecode(StringView text, Collections::List<Byte>& output, String& error)
```

解码为字节序列；失败时清空 output 并写 error。

#### `QuotedPrintable::TryDecodeToString`（方法）

```cpp
static bool TryDecodeToString(StringView text, String& output, String& error)
```

解码为字符串（可含嵌入 NUL）；失败时清空 output。

## ASL/Buffers/Text/Utf8Formatter.h

#### `Utf8Formatter`（类型）

```cpp
class Utf8Formatter {
```

类型 `Utf8Formatter`：职责与用法见下列公开成员。

#### `Utf8Formatter::TryFormat`（方法）

```cpp
static bool TryFormat(Int32 value, Collections::Span<Byte> destination, SizeType& bytesWritten, char format = 'D', Int32 minimumDigits = -1) noexcept
```

函数 `TryFormat`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `bytesWritten`：输入参数 `bytesWritten`。
- 参数 `format`：输入参数 `format`。
- 参数 `minimumDigits`：输入参数 `minimumDigits`。
- 返回：操作结果。
#### `Utf8Formatter::TryFormat`（方法）

```cpp
static bool TryFormat(Int64 value, Collections::Span<Byte> destination, SizeType& bytesWritten, char format = 'D', Int32 minimumDigits = -1) noexcept
```

函数 `TryFormat`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `bytesWritten`：输入参数 `bytesWritten`。
- 参数 `format`：输入参数 `format`。
- 参数 `minimumDigits`：输入参数 `minimumDigits`。
- 返回：操作结果。
#### `Utf8Formatter::TryFormat`（方法）

```cpp
static bool TryFormat(UInt32 value, Collections::Span<Byte> destination, SizeType& bytesWritten, char format = 'D', Int32 minimumDigits = -1) noexcept
```

函数 `TryFormat`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `bytesWritten`：输入参数 `bytesWritten`。
- 参数 `format`：输入参数 `format`。
- 参数 `minimumDigits`：输入参数 `minimumDigits`。
- 返回：操作结果。
#### `Utf8Formatter::TryFormat`（方法）

```cpp
static bool TryFormat(UInt64 value, Collections::Span<Byte> destination, SizeType& bytesWritten, char format = 'D', Int32 minimumDigits = -1) noexcept
```

函数 `TryFormat`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `bytesWritten`：输入参数 `bytesWritten`。
- 参数 `format`：输入参数 `format`。
- 参数 `minimumDigits`：输入参数 `minimumDigits`。
- 返回：操作结果。
#### `Utf8Formatter::TryFormat`（方法）

```cpp
static bool TryFormat(double value, Collections::Span<Byte> destination, SizeType& bytesWritten, char format = 'G', Int32 precision = -1) noexcept
```

函数 `TryFormat`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `bytesWritten`：输入参数 `bytesWritten`。
- 参数 `format`：输入参数 `format`。
- 参数 `precision`：输入参数 `precision`。
- 返回：操作结果。
#### `Utf8Formatter::TryFormat`（方法）

```cpp
static bool TryFormat(float value, Collections::Span<Byte> destination, SizeType& bytesWritten, char format = 'G', Int32 precision = -1) noexcept
```

函数 `TryFormat`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `bytesWritten`：输入参数 `bytesWritten`。
- 参数 `format`：输入参数 `format`。
- 参数 `precision`：输入参数 `precision`。
- 返回：操作结果。
#### `Utf8Formatter::TryFormat`（方法）

```cpp
static bool TryFormat(bool value, Collections::Span<Byte> destination, SizeType& bytesWritten) noexcept
```

函数 `TryFormat`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `destination`：输入参数 `destination`。
- 参数 `bytesWritten`：输入参数 `bytesWritten`。
- 返回：操作结果。
#### `Utf8Formatter::TryFormat`（方法）

```cpp
static bool TryFormat(Collections::Span<const Byte> value, Collections::Span<Byte> destination, SizeType& bytesWritten) noexcept
```

任意字节串（等价于 .NET 的 TryFormat(ReadOnlySpan<char>) 的字节版）

## ASL/Buffers/Text/Utf8Parser.h

#### `Utf8Parser`（类型）

```cpp
class Utf8Parser {
```

类型 `Utf8Parser`：职责与用法见下列公开成员。

#### `Utf8Parser::TryParse`（方法）

```cpp
static bool TryParse(Collections::Span<const Byte> source, Int32& value, SizeType& bytesConsumed, char format = 'D') noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `Utf8Parser::TryParse`（方法）

```cpp
static bool TryParse(Collections::Span<const Byte> source, Int64& value, SizeType& bytesConsumed, char format = 'D') noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `Utf8Parser::TryParse`（方法）

```cpp
static bool TryParse(Collections::Span<const Byte> source, UInt32& value, SizeType& bytesConsumed, char format = 'D') noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `Utf8Parser::TryParse`（方法）

```cpp
static bool TryParse(Collections::Span<const Byte> source, UInt64& value, SizeType& bytesConsumed, char format = 'D') noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `Utf8Parser::TryParse`（方法）

```cpp
static bool TryParse(Collections::Span<const Byte> source, double& value, SizeType& bytesConsumed) noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 返回：操作结果。
#### `Utf8Parser::TryParse`（方法）

```cpp
static bool TryParse(Collections::Span<const Byte> source, float& value, SizeType& bytesConsumed) noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 返回：操作结果。
#### `Utf8Parser::TryParse`（方法）

```cpp
static bool TryParse(Collections::Span<const Byte> source, bool& value, SizeType& bytesConsumed) noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 返回：操作结果。
#### `Utf8Parser::TryParseStatus`（方法）

```cpp
static OperationStatus TryParseStatus(Collections::Span<const Byte> source, Int32& value, SizeType& bytesConsumed, char format = 'D') noexcept
```

函数 `TryParseStatus`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `Utf8Parser::TryParseStatus`（方法）

```cpp
static OperationStatus TryParseStatus(Collections::Span<const Byte> source, Int64& value, SizeType& bytesConsumed, char format = 'D') noexcept
```

函数 `TryParseStatus`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `Utf8Parser::TryParseStatus`（方法）

```cpp
static OperationStatus TryParseStatus(Collections::Span<const Byte> source, UInt64& value, SizeType& bytesConsumed, char format = 'D') noexcept
```

函数 `TryParseStatus`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 参数 `format`：输入参数 `format`。
- 返回：操作结果。
#### `Utf8Parser::TryParseStatus`（方法）

```cpp
static OperationStatus TryParseStatus(Collections::Span<const Byte> source, double& value, SizeType& bytesConsumed) noexcept
```

函数 `TryParseStatus`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `bytesConsumed`：输入参数 `bytesConsumed`。
- 返回：操作结果。