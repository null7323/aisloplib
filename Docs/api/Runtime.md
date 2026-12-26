# ASL API 参考 · Runtime

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 58 |
| 类型 / 别名 | 131 |
| 方法 / 函数 | 822 |
| 字段 | 18 |
| 枚举值 | 52 |
| 符号总数 | 1023 |
| 已文档化 | 1023 |

## 头文件

- `ASL/Runtime/AtomicSnowflakeId.h`
- `ASL/Runtime/Backoff.h`
- `ASL/Runtime/BackoffDelay.h`
- `ASL/Runtime/BitfieldKernels.h`
- `ASL/Runtime/BitsetPackKernels.h`
- `ASL/Runtime/ByteOrderDetect.h`
- `ASL/Runtime/ByteOrderText.h`
- `ASL/Runtime/ByteSwapLite.h`
- `ASL/Runtime/ClockMathKernels.h`
- `ASL/Runtime/ClockStamp.h`
- `ASL/Runtime/ClockTickConvert.h`
- `ASL/Runtime/CompilerServices.h`
- `ASL/Runtime/Console.h`
- `ASL/Runtime/Convert.h`
- `ASL/Runtime/CpuTimeFormat.h`
- `ASL/Runtime/DurationFormatLite.h`
- `ASL/Runtime/DurationParseLite.h`
- `ASL/Runtime/DurationSplit.h`
- `ASL/Runtime/Environment.h`
- `ASL/Runtime/Exceptions.h`
- `ASL/Runtime/FormatMillis.h`
- `ASL/Runtime/GarbageCollector.h`
- `ASL/Runtime/Guid.h`
- `ASL/Runtime/HexTimestamp.h`
- `ASL/Runtime/InteropServices.h`
- `ASL/Runtime/Lazy.h`
- `ASL/Runtime/LeapYearCheck.h`
- `ASL/Runtime/Math.h`
- `ASL/Runtime/MillisFormat.h`
- `ASL/Runtime/ModuleHost.h`
- `ASL/Runtime/Nullable.h`
- `ASL/Runtime/Object.h`
- `ASL/Runtime/OperatingSystem.h`
- `ASL/Runtime/ParsedArgsLite.h`
- `ASL/Runtime/Random.h`
- `ASL/Runtime/RangeListParse.h`
- `ASL/Runtime/RetryPolicyLite.h`
- `ASL/Runtime/Runtime.h`
- `ASL/Runtime/RuntimeBitsPerfKernels.h`
- `ASL/Runtime/RuntimeInformation.h`
- `ASL/Runtime/SecondsFormat.h`
- `ASL/Runtime/SequenceId.h`
- `ASL/Runtime/Simd.h`
- `ASL/Runtime/SnowflakeId.h`
- `ASL/Runtime/SpinBackoffKernels.h`
- `ASL/Runtime/StringHashCombine.h`
- `ASL/Runtime/TickConverter.h`
- `ASL/Runtime/TimeFormatKernels.h`
- `ASL/Runtime/TimeSpanText.h`
- `ASL/Runtime/TimeZoneInfo.h`
- `ASL/Runtime/TimeZoneOffsetParse.h`
- `ASL/Runtime/TokenBucket.h`
- `ASL/Runtime/VersionCompareLite.h`
- `ASL/Runtime/VersionKernels.h`
- `ASL/Runtime/VersionRange.h`
- `ASL/Runtime/WeakReference.h`
- `ASL/Runtime/Loader/AssemblyLoadContext.h`
- `ASL/Runtime/Serialization/Serialization.h`

## ASL/Runtime/AtomicSnowflakeId.h

#### `AtomicSnowflakeId`（类型）

```cpp
class AtomicSnowflakeId final {
```

为一个共享 SnowflakeId 实例提供互斥同步的 64 位 ID 生成器。

- 说明：每次 `Next` 或 `NextAt` 调用都在同一把锁内完整执行，因此它们仍遵循 SnowflakeId 单实例的序列化状态机。Next 在等待系统时钟期间也持锁；不同实例 不共享锁，分布式部署仍需为各实例分配不冲突的机器号。
#### `AtomicSnowflakeId::Options`（别名）

```cpp
using Options = SnowflakeId::Options
```

底层生成器的配置类型。

#### `AtomicSnowflakeId::AtomicSnowflakeId`（方法）

```cpp
AtomicSnowflakeId() : generator_()
```

用缺省参数构造线程安全生成器。

#### `AtomicSnowflakeId::AtomicSnowflakeId`（方法）

```cpp
explicit AtomicSnowflakeId(const Options& options) : generator_(options)
```

用给定参数构造线程安全生成器。

- 参数 `options`：时间戳起点与机器号，语义与 SnowflakeId 相同。
#### `AtomicSnowflakeId::AtomicSnowflakeId`（方法）

```cpp
AtomicSnowflakeId(const AtomicSnowflakeId&)
```

禁止复制，以免把同一机器号的生成状态复制成两个独立序列。

#### `AtomicSnowflakeId::operator`（方法）

```cpp
AtomicSnowflakeId& operator=(const AtomicSnowflakeId&)
```

禁止复制赋值，以免替换正在共享的生成状态。

#### `AtomicSnowflakeId::AtomicSnowflakeId`（方法）

```cpp
AtomicSnowflakeId(AtomicSnowflakeId&&)
```

禁止移动，避免在并发共享期间转移生成器的同步身份。

#### `AtomicSnowflakeId::operator`（方法）

```cpp
AtomicSnowflakeId& operator=(AtomicSnowflakeId&&)
```

禁止移动赋值，避免在并发共享期间转移生成器的同步身份。

#### `AtomicSnowflakeId::Next`（方法）

```cpp
UInt64 Next()
```

读取系统时钟并在锁内生成下一个 ID。

- 返回：新的 64 位 ID；时钟回拨超出容忍范围时仍返回 0。
- 说明：时钟等待也在锁内完成，以免其他调用插入底层状态转换。
#### `AtomicSnowflakeId::NextAt`（方法）

```cpp
UInt64 NextAt(Int64 nowMs)
```

用显式时间戳在锁内生成下一个 ID。

- 参数 `nowMs`：UNIX 毫秒时间戳。
- 返回：新的 64 位 ID；回拨超过底层容忍范围时仍返回 0。
#### `AtomicSnowflakeId::WorkerId`（方法）

```cpp
UInt64 WorkerId() const noexcept
```

读取构造时确定的机器号。

- 返回：实际使用的机器号（0..1023）。
- 说明：机器号构造后不再变化，因此该只读访问无需与生成调用竞争锁。
#### `AtomicSnowflakeId::TimestampOf`（方法）

```cpp
static Int64 TimestampOf(UInt64 id, UInt64 epochMs) noexcept
```

从 ID 中解出绝对时间戳。

- 参数 `id`：雪花 ID。
- 参数 `epochMs`：生成时使用的 epoch。
- 返回：UNIX 毫秒时间戳。
#### `AtomicSnowflakeId::WorkerOf`（方法）

```cpp
static UInt32 WorkerOf(UInt64 id) noexcept
```

从 ID 中解出机器号。

- 参数 `id`：雪花 ID。
- 返回：机器号（0..1023）。
#### `AtomicSnowflakeId::SequenceOf`（方法）

```cpp
static UInt32 SequenceOf(UInt64 id) noexcept
```

从 ID 中解出序列号。

- 参数 `id`：雪花 ID。
- 返回：序列号（0..4095）。
#### `AtomicSnowflakeId::ToText`（方法）

```cpp
static String ToText(UInt64 id)
```

把 ID 转成十进制文本。

- 参数 `id`：雪花 ID。
- 返回：可还原为 64 位无符号整数的十进制字符串。
## ASL/Runtime/Backoff.h

#### `Backoff`（类型）

```cpp
class Backoff final {
```

指数退避计算工具。

#### `Backoff::Backoff`（方法）

```cpp
Backoff()
```

静态类，禁止实例化。

#### `Backoff::Delay`（方法）

```cpp
static UInt64 Delay(SizeType attempt, UInt64 baseMs, UInt64 maxMs) noexcept
```

计算第 attempt 次重试的延迟毫秒数。

- 参数 `attempt`：从 0 开始的重试序号。
- 参数 `baseMs`：首次基础延迟。
- 参数 `maxMs`：延迟上限。
- 返回：延迟毫秒数。
## ASL/Runtime/BackoffDelay.h

#### `BackoffDelay`（类型）

```cpp
class BackoffDelay final {
```

指数退避延时工具。

#### `BackoffDelay::BackoffDelay`（方法）

```cpp
BackoffDelay()
```

静态类，禁止实例化。

#### `BackoffDelay::Compute`（方法）

```cpp
static UInt32 Compute(UInt32 attempt, UInt32 baseMillis, UInt32 maxMillis)
```

按重试次数计算有上限的指数退避毫秒数。

- 参数 `attempt`：重试次数（从 0 开始）。
- 参数 `baseMillis`：基础延时毫秒数。
- 参数 `maxMillis`：最大延时毫秒数。
- 返回：退避延时毫秒数；baseMillis 为 0 时返回 0。
## ASL/Runtime/BitfieldKernels.h

#### `BitfieldKernels`（类型）

```cpp
class BitfieldKernels final {
```

位域提取与插入内核工具。

#### `BitfieldKernels::BitfieldKernels`（方法）

```cpp
BitfieldKernels()
```

静态类，禁止实例化。

#### `BitfieldKernels::Mask`（方法）

```cpp
static UInt64 Mask(UInt8 width) noexcept
```

生成低 width 位全为 1 的掩码。

- 参数 `width`：位数（0-64）。
- 返回：掩码。
#### `BitfieldKernels::Extract`（方法）

```cpp
static UInt64 Extract(UInt64 value, UInt8 offset, UInt8 width) noexcept
```

从 64 位值中提取位域。

- 参数 `value`：源值。
- 参数 `offset`：起始位偏移。
- 参数 `width`：位宽。
- 返回：提取结果（右对齐）。
#### `BitfieldKernels::Insert`（方法）

```cpp
static UInt64 Insert(UInt64 base, UInt64 field, UInt8 offset, UInt8 width) noexcept
```

把位域插入 64 位值（覆盖对应位）。

- 参数 `base`：基础值。
- 参数 `field`：待插入值。
- 参数 `offset`：起始位偏移。
- 参数 `width`：位宽。
- 返回：插入后的值。
#### `BitfieldKernels::SignExtend`（方法）

```cpp
static Int64 SignExtend(UInt64 value, UInt8 bits) noexcept
```

把位域按符号扩展为 64 位有符号整数。

- 参数 `value`：位域值。
- 参数 `bits`：位宽。
- 返回：符号扩展结果。
#### `BitfieldKernels::Merge`（方法）

```cpp
static UInt64 Merge(UInt64 a, UInt64 b, UInt64 mask) noexcept
```

按掩码合并两个值：掩码位取 b，其余取 a。

- 参数 `a`：基础值。
- 参数 `b`：覆盖值。
- 参数 `mask`：选择掩码。
- 返回：合并结果。
#### `BitfieldKernels::PrefixSum`（方法）

```cpp
static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀和扫描：output[i] 为 data[0..i] 之和。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值；length 为 0 时不动作。
#### `BitfieldKernels::DiffArray`（方法）

```cpp
static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
```

一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `BitfieldKernels::RunningMax`（方法）

```cpp
static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最大值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `BitfieldKernels::RunningMin`（方法）

```cpp
static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最小值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `BitfieldKernels::RangeSumPrefix`（方法）

```cpp
static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
```

由前缀和数组求闭区间 [from, to] 的元素和。

- 参数 `prefix`：前缀和数组。
- 参数 `length`：数组长度。
- 参数 `from`：起始下标。
- 参数 `to`：结束下标（含）。
- 返回：区间和；参数越界返回 0。
## ASL/Runtime/BitsetPackKernels.h

#### `BitsetPackKernels`（类型）

```cpp
class BitsetPackKernels final {
```

布尔数组位图打包内核内核。

#### `BitsetPackKernels::BitsetPackKernels`（方法）

```cpp
BitsetPackKernels()
```

静态类，禁止实例化。

#### `BitsetPackKernels::Pack`（方法）

```cpp
static void Pack(const bool* flags, SizeType count, UInt8* output) noexcept
```

把布尔数组按低位优先打包为字节。

- 参数 `flags`：布尔数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出字节数组，长度至少 (count+7)/8。
- 返回：无返回值。
#### `BitsetPackKernels::Unpack`（方法）

```cpp
static void Unpack(const UInt8* packed, SizeType count, bool* flags) noexcept
```

把位图还原为布尔数组。

- 参数 `packed`：输入字节数组。
- 参数 `count`：元素个数。
- 参数 `flags`：输出布尔数组。
- 返回：无返回值。
#### `BitsetPackKernels::CountTrue`（方法）

```cpp
static SizeType CountTrue(const UInt8* packed, SizeType count) noexcept
```

统计打包位图中真值数量。

- 参数 `packed`：输入字节数组。
- 参数 `count`：有效位数。
- 返回：真值数量。
#### `BitsetPackKernels::FixedFromDouble`（方法）

```cpp
static Int32 FixedFromDouble(double value) noexcept
```

把浮点数转为 Q16.16 定点数（截断，损失小数精度）。

- 参数 `value`：浮点值。
- 返回：定点表示。
#### `BitsetPackKernels::FixedToDouble`（方法）

```cpp
static double FixedToDouble(Int32 value) noexcept
```

把 Q16.16 定点数转为浮点数。

- 参数 `value`：定点表示。
- 返回：浮点值。
#### `BitsetPackKernels::FixedMul`（方法）

```cpp
static Int32 FixedMul(Int32 left, Int32 right) noexcept
```

Q16.16 定点乘法（64 位中间量，末端四舍五入）。

- 参数 `left`：左侧定点数。
- 参数 `right`：右侧定点数。
- 返回：乘积定点数。
#### `BitsetPackKernels::FixedDiv`（方法）

```cpp
static Int32 FixedDiv(Int32 left, Int32 right) noexcept
```

Q16.16 定点除法；除数为 0 返回 0。

- 参数 `left`：被除数。
- 参数 `right`：除数。
- 返回：商的定点数。
#### `BitsetPackKernels::FixedSqrt`（方法）

```cpp
static Int32 FixedSqrt(Int32 value) noexcept
```

Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。

- 参数 `value`：非负定点数。
- 返回：平方根定点数；负数返回 0。
## ASL/Runtime/ByteOrderDetect.h

#### `ByteOrderDetect`（类型）

```cpp
class ByteOrderDetect final {
```

运行期字节序探测与主机序转换。

- 说明：探测用 16 位常量在内存中的首字节判断，不依赖编译期宏； 转换函数在探测为小端时执行位翻转，否则原样返回。
#### `ByteOrderDetect::ByteOrderDetect`（方法）

```cpp
ByteOrderDetect()
```

静态类，禁止实例化。

#### `ByteOrderDetect::IsLittleEndian`（方法）

```cpp
static bool IsLittleEndian() noexcept
```

是否小端主机。

- 返回：小端返回 true。
#### `ByteOrderDetect::Swap16`（方法）

```cpp
static UInt16 Swap16(UInt16 value) noexcept
```

16 位字节翻转。

- 参数 `value`：输入。
- 返回：翻转后的值。
#### `ByteOrderDetect::Swap32`（方法）

```cpp
static UInt32 Swap32(UInt32 value) noexcept
```

32 位字节翻转。

- 参数 `value`：输入。
- 返回：翻转后的值。
#### `ByteOrderDetect::Swap64`（方法）

```cpp
static UInt64 Swap64(UInt64 value) noexcept
```

64 位字节翻转。

- 参数 `value`：输入。
- 返回：翻转后的值。
#### `ByteOrderDetect::ToLittleEndian`（方法）

```cpp
static UInt32 ToLittleEndian(UInt32 value) noexcept
```

主机序转小端。

- 参数 `value`：主机序值。
- 返回：小端表示。
#### `ByteOrderDetect::FromLittleEndian`（方法）

```cpp
static UInt32 FromLittleEndian(UInt32 value) noexcept
```

小端转主机序。

- 参数 `value`：小端值。
- 返回：主机序值。
#### `ByteOrderDetect::ToBigEndian`（方法）

```cpp
static UInt32 ToBigEndian(UInt32 value) noexcept
```

主机序转大端。

- 参数 `value`：主机序值。
- 返回：大端表示。
#### `ByteOrderDetect::FromBigEndian`（方法）

```cpp
static UInt32 FromBigEndian(UInt32 value) noexcept
```

大端转主机序。

- 参数 `value`：大端值。
- 返回：主机序值。
#### `ByteOrderDetect::Classify`（方法）

```cpp
static int Classify(const Byte* bytes, SizeType count) noexcept
```

从字节序列推测字节序（以 0x0102 为例）。

- 参数 `bytes`：至少 2 字节。
- 参数 `count`：字节数。
- 返回：0 未知，1 小端，2 大端。
#### `ByteOrderDetect::AsciiWhitespaceCount`（方法）

```cpp
static SizeType AsciiWhitespaceCount(const char* data, SizeType length) noexcept
```

统计 ASCII 空白字符个数（空格与 0x09 到 0x0D）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：空白个数。
#### `ByteOrderDetect::AsciiDigitCount`（方法）

```cpp
static SizeType AsciiDigitCount(const char* data, SizeType length) noexcept
```

统计 ASCII 十进制数字个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：数字个数。
#### `ByteOrderDetect::AsciiLowerCount`（方法）

```cpp
static SizeType AsciiLowerCount(const char* data, SizeType length) noexcept
```

统计 ASCII 小写字母个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：小写字母个数。
#### `ByteOrderDetect::IsAllAscii`（方法）

```cpp
static bool IsAllAscii(const char* data, SizeType length) noexcept
```

判定字节序列是否全部为 ASCII（非 0x80 以上字节）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：全部为 ASCII 返回 true。
#### `ByteOrderDetect::AsciiWordCount`（方法）

```cpp
static SizeType AsciiWordCount(const char* data, SizeType length) noexcept
```

按 ASCII 字母数字分段统计词数（连续非字母数字视为分隔）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：词数。
## ASL/Runtime/ByteOrderText.h

#### `ByteOrderText`（类型）

```cpp
class ByteOrderText final {
```

字节序文本工具。

#### `ByteOrderText::ByteOrderText`（方法）

```cpp
ByteOrderText()
```

静态类，禁止实例化。

#### `ByteOrderText::Parse`（方法）

```cpp
static bool Parse(StringView text, bool& littleEndian) noexcept
```

解析字节序名称。

- 参数 `text`：名称文本（大小写不敏感）。
- 参数 `littleEndian`：输出是否小端。
- 返回：识别成功返回 true。
#### `ByteOrderText::Format`（方法）

```cpp
static const char* Format(bool littleEndian) noexcept
```

格式化字节序名称。

- 参数 `littleEndian`：是否小端。
- 返回：静态名称。
## ASL/Runtime/ByteSwapLite.h

#### `ByteSwapLite`（类型）

```cpp
class ByteSwapLite final {
```

字节序翻转工具工具。

#### `ByteSwapLite::ByteSwapLite`（方法）

```cpp
ByteSwapLite()
```

静态类，禁止实例化。

#### `ByteSwapLite::Swap16`（方法）

```cpp
static UInt16 Swap16(UInt16 value) noexcept
```

翻转 16 位整数字节序。

- 参数 `value`：输入值。
- 返回：字节交换后的值。
#### `ByteSwapLite::Swap32`（方法）

```cpp
static UInt32 Swap32(UInt32 value) noexcept
```

翻转 32 位整数字节序。

- 参数 `value`：输入值。
- 返回：字节交换后的值。
#### `ByteSwapLite::Swap64`（方法）

```cpp
static UInt64 Swap64(UInt64 value) noexcept
```

翻转 64 位整数字节序。

- 参数 `value`：输入值。
- 返回：字节交换后的值。
#### `ByteSwapLite::VarintSize`（方法）

```cpp
static SizeType VarintSize(UInt64 value) noexcept
```

LEB128 变长编码所需字节数。

- 参数 `value`：待编码无符号整数。
- 返回：字节数（1 到 10）。
#### `ByteSwapLite::VarintEncode`（方法）

```cpp
static SizeType VarintEncode(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

把无符号整数写入 LEB128 变长字节流。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `ByteSwapLite::VarintDecode`（方法）

```cpp
static SizeType VarintDecode(const UInt8* data, SizeType length, UInt64& value) noexcept
```

解码 LEB128 变长无符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
#### `ByteSwapLite::SignedVarintEncode`（方法）

```cpp
static SizeType SignedVarintEncode(Int64 value, UInt8* output, SizeType capacity) noexcept
```

ZigZag + LEB128 编码有符号整数。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `ByteSwapLite::SignedVarintDecode`（方法）

```cpp
static SizeType SignedVarintDecode(const UInt8* data, SizeType length, Int64& value) noexcept
```

解码 ZigZag + LEB128 有符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
## ASL/Runtime/ClockMathKernels.h

#### `ClockMathKernels`（类型）

```cpp
class ClockMathKernels final {
```

时钟差值与耗时格式化内核内核。

#### `ClockMathKernels::ClockMathKernels`（方法）

```cpp
ClockMathKernels()
```

静态类，禁止实例化。

#### `ClockMathKernels::DiffMillis`（方法）

```cpp
static Int64 DiffMillis(UInt64 later, UInt64 earlier) noexcept
```

计算两个毫秒时间戳的有符号差值。

- 参数 `later`：较晚时间戳。
- 参数 `earlier`：较早时间戳。
- 返回：有符号差值（毫秒）。
#### `ClockMathKernels::FormatElapsed`（方法）

```cpp
static SizeType FormatElapsed(UInt64 millis, String& output)
```

把毫秒耗时格式化为 h:m:s.ms 形式。

- 参数 `millis`：耗时毫秒数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `ClockMathKernels::NumberPart`（方法）

```cpp
static void NumberPart(UInt64 value, String& output)
```

追加不带前导零的数值部分。

- 参数 `value`：数值。
- 参数 `output`：输出字符串。
- 返回：无返回值。
#### `ClockMathKernels::IsWithinDeadline`（方法）

```cpp
static bool IsWithinDeadline(UInt64 now, UInt64 deadline) noexcept
```

判断当前时间是否早于或等于截止时间。

- 参数 `now`：当前时间戳。
- 参数 `deadline`：截止时间戳。
- 返回：未超时返回 true。
#### `ClockMathKernels::Xorshift64`（方法）

```cpp
static UInt64 Xorshift64(UInt64& state) noexcept
```

xorshift64* 伪随机步进（统计近似，非密码学安全）。

- 参数 `state`：原地更新的状态。
- 返回：64 位伪随机数。
#### `ClockMathKernels::Pcg32`（方法）

```cpp
static UInt32 Pcg32(UInt64& state) noexcept
```

PCG 风格 32 位伪随机步进（线性同余 + 位移输出）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `ClockMathKernels::Lcg32`（方法）

```cpp
static UInt32 Lcg32(UInt32& state) noexcept
```

快速 32 位线性同余伪随机步进（低位均匀性较弱）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `ClockMathKernels::ApproxUniform01`（方法）

```cpp
static double ApproxUniform01(UInt64& state) noexcept
```

把 xorshift64* 输出映射到 [0, 1) 区间（精度损失约 2 的 -53 次方）。

- 参数 `state`：原地更新的状态。
- 返回：近似均匀随机浮点数。
#### `ClockMathKernels::ApproxRandBelow`（方法）

```cpp
static UInt32 ApproxRandBelow(UInt64& state, UInt32 bound) noexcept
```

取模缩放到 [0, bound)（存在取模偏置，适合非严格均匀场景）。

- 参数 `state`：原地更新的状态。
- 参数 `bound`：上界，须大于 0。
- 返回：近似均匀的下标。
## ASL/Runtime/ClockStamp.h

#### `ClockStamp`（类型）

```cpp
class ClockStamp final {
```

时钟时间戳格式。

#### `ClockStamp::ClockStamp`（方法）

```cpp
ClockStamp()
```

静态类，禁止实例化。

#### `ClockStamp::Format`（方法）

```cpp
static String Format(UInt64 value) noexcept
```

把数值格式化为以 ts 结尾的时长文本。

- 参数 `value`：数值。
- 返回：时长文本。
#### `ClockStamp::Parse`（方法）

```cpp
static UInt64 Parse(StringView text) noexcept
```

解析以 ts 结尾的时长文本；非法返回 0。

- 参数 `text`：输入文本。
- 返回：解析数值。
#### `ClockStamp::ToMillis`（方法）

```cpp
static UInt64 ToMillis(UInt64 value) noexcept
```

把本单位的数值换算为毫秒。

- 参数 `value`：本单位的数值。
- 返回：毫秒数。
#### `ClockStamp::TryUnit`（方法）

```cpp
static bool TryUnit(StringView text) noexcept
```

判定文本是否以本单位后缀结尾。

- 参数 `text`：输入文本。
- 返回：后缀匹配返回 true。
## ASL/Runtime/ClockTickConvert.h

#### `ClockTickConvert`（类型）

```cpp
class ClockTickConvert final {
```

时钟节拍与毫秒/微秒之间的整数换算。

- 说明：换算全程用整数"先除后乘 + 余数补乘"的 muldiv，避免 先乘后除导致的 64 位溢出，也避免浮点引入的精度抖动。
#### `ClockTickConvert::ClockTickConvert`（方法）

```cpp
ClockTickConvert()
```

静态类，禁止实例化。

#### `ClockTickConvert::ToMillis`（方法）

```cpp
static UInt64 ToMillis(UInt64 ticks, UInt64 frequency) noexcept
```

节拍转毫秒。

- 参数 `ticks`：节拍数。
- 参数 `frequency`：每秒节拍数（如 10000000 表示 100ns 精度）。
- 返回：毫秒数。
#### `ClockTickConvert::ToMicros`（方法）

```cpp
static UInt64 ToMicros(UInt64 ticks, UInt64 frequency) noexcept
```

节拍转微秒。

- 参数 `ticks`：节拍数。
- 参数 `frequency`：每秒节拍数。
- 返回：微秒数。
#### `ClockTickConvert::FromMillis`（方法）

```cpp
static UInt64 FromMillis(UInt64 millis, UInt64 frequency) noexcept
```

毫秒转节拍。

- 参数 `millis`：毫秒数。
- 参数 `frequency`：每秒节拍数。
- 返回：节拍数。
#### `ClockTickConvert::MulDiv`（方法）

```cpp
static UInt64 MulDiv(UInt64 value, UInt64 numerator, UInt64 denominator) noexcept
```

通用 muldiv：value * numerator / denominator。

- 参数 `value`：被乘数。
- 参数 `numerator`：乘数。
- 参数 `denominator`：除数（为 0 返回 0）。
- 返回：结果（溢出时饱和到 64 位最大值）。
#### `ClockTickConvert::ElapsedMillis`（方法）

```cpp
static UInt64 ElapsedMillis(UInt64 startTicks, UInt64 endTicks, UInt64 frequency) noexcept
```

计算两个节拍差对应的毫秒。

- 参数 `startTicks`：起始节拍。
- 参数 `endTicks`：结束节拍。
- 参数 `frequency`：每秒节拍数。
- 返回：毫秒差；end 小于 start 返回 0。
## ASL/Runtime/CompilerServices.h

#### `Unsafe`（类型）

```cpp
class Unsafe final {
```

类型 `Unsafe`：职责与用法见下列公开成员。

#### `Unsafe::As`（方法）

```cpp
static TTo& As(TFrom& source) noexcept
```

引用重解释（不做任何检查；调用方负责保证布局兼容）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::As`（方法）

```cpp
static TTo As(const TFrom& source) noexcept
```

提供 `As` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::AsPointer`（方法）

```cpp
static T* AsPointer(T& source) noexcept
```

取地址（等价于 &source）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::AsVoidPointer`（方法）

```cpp
static void* AsVoidPointer(const T& source) noexcept
```

提供 `AsVoidPointer` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::AsRef`（方法）

```cpp
static T& AsRef(void* source) noexcept
```

取引用（.NET 的 Unsafe.AsRef）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::SizeOf`（方法）

```cpp
constexpr static Int32 SizeOf() noexcept
```

返回 `SizeOf` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Unsafe::Add`（方法）

```cpp
static T* Add(void* source, Int32 elementOffset) noexcept
```

以 T 为单位前后移动指针

- 参数 `source`：源对象或源数据。
- 参数 `elementOffset`：其类型与用途由方法签名决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Unsafe::Add`（方法）

```cpp
static T* Add(T* source, Int32 elementOffset) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `source`：源对象或源数据。
- 参数 `elementOffset`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::Subtract`（方法）

```cpp
static T* Subtract(void* source, Int32 elementOffset) noexcept
```

提供 `Subtract` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `elementOffset`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::Subtract`（方法）

```cpp
static T* Subtract(T* source, Int32 elementOffset) noexcept
```

提供 `Subtract` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `elementOffset`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::AddByteOffset`（方法）

```cpp
static T* AddByteOffset(T* source, IntPtr byteOffset) noexcept
```

以字节为单位偏移

- 参数 `source`：源对象或源数据。
- 参数 `byteOffset`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::ByteOffset`（方法）

```cpp
static IntPtr ByteOffset(T* origin, T* target) noexcept
```

提供 `ByteOffset` 相关的功能；具体语义见实现。

- 参数 `origin`：其类型与用途由方法签名决定。
- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::AreSame`（方法）

```cpp
static bool AreSame(T& left, T& right) noexcept
```

两个引用是否指向同一地址

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unsafe::IsNullRef`（方法）

```cpp
static bool IsNullRef(T& source) noexcept
```

判断 `IsNullRef` 描述的条件是否成立。

- 参数 `source`：源对象或源数据。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Unsafe::NullRef`（方法）

```cpp
static T& NullRef() noexcept
```

空引用（只有地址比较有意义，解引用是未定义行为）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Unsafe::SkipInit`（方法）

```cpp
static void SkipInit(T& source) noexcept
```

跳过初始化：返回一块未初始化的存储（用于后续 placement new）

- 参数 `source`：源对象或源数据。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RuntimeHelpers`（类型）

```cpp
class RuntimeHelpers final {
```

类型 `RuntimeHelpers`：职责与用法见下列公开成员。

#### `RuntimeHelpers::IsReferenceOrContainsReferences`（方法）

```cpp
static constexpr bool IsReferenceOrContainsReferences() noexcept
```

类型是否含引用成员（决定能否按位搬运）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RuntimeHelpers::OffsetToStringData`（方法）

```cpp
static constexpr Int32 OffsetToStringData() noexcept
```

字符串对象到字符数据的偏移：本库的 String 是独立分配的缓冲区， 不存在 .NET 那种"对象头 + 长度 + 内联字符"的布局，因此恒为 0。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RuntimeHelpers::TryEnsureSufficientExecutionStack`（方法）

```cpp
static bool TryEnsureSufficientExecutionStack() noexcept
```

剩余栈空间是否足够执行一次普通调用

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RuntimeHelpers::EnsureSufficientExecutionStack`（方法）

```cpp
static void EnsureSufficientExecutionStack()
```

提供 `EnsureSufficientExecutionStack` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RuntimeHelpers::GetHashCode`（方法）

```cpp
static Int32 GetHashCode(const T& object) noexcept
```

对象标识哈希（本库用地址，与 .NET 的 RuntimeHelpers.GetHashCode 语义接近）

- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StrongBox`（类型）

```cpp
class StrongBox {
```

类型 `StrongBox`：职责与用法见下列公开成员。

#### `StrongBox::Value`（字段）

```cpp
T Value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `StrongBox::StrongBox`（方法）

```cpp
StrongBox()
```

提供 `StrongBox` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StrongBox::StrongBox`（方法）

```cpp
explicit StrongBox(const T& value) : Value(value)
```

提供 `StrongBox` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StrongBox::StrongBox`（方法）

```cpp
explicit StrongBox(T&& value) : Value(std::move(value))
```

提供 `StrongBox` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsExternalInit`（类型）

```cpp
class IsExternalInit {
```

类型 `IsExternalInit`：职责与用法见下列公开成员。

#### `IsExternalInit::IsExternalInit`（方法）

```cpp
IsExternalInit()
```

判断 `IsExternalInit` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Runtime/Console.h

#### `ConsoleColor`（类型）

```cpp
enum class ConsoleColor : UInt8 {
```

控制台颜色（与 System.ConsoleColor 同名同序）

#### `Black`（枚举值）

```cpp
Black = 0
```

枚举值 `Black`。

#### `DarkBlue`（枚举值）

```cpp
DarkBlue = 1
```

枚举值 `DarkBlue`。

#### `DarkGreen`（枚举值）

```cpp
DarkGreen = 2
```

枚举值 `DarkGreen`。

#### `DarkCyan`（枚举值）

```cpp
DarkCyan = 3
```

枚举值 `DarkCyan`。

#### `DarkRed`（枚举值）

```cpp
DarkRed = 4
```

枚举值 `DarkRed`。

#### `DarkMagenta`（枚举值）

```cpp
DarkMagenta = 5
```

枚举值 `DarkMagenta`。

#### `DarkYellow`（枚举值）

```cpp
DarkYellow = 6
```

枚举值 `DarkYellow`。

#### `Gray`（枚举值）

```cpp
Gray = 7
```

枚举值 `Gray`。

#### `DarkGray`（枚举值）

```cpp
DarkGray = 8
```

枚举值 `DarkGray`。

#### `Blue`（枚举值）

```cpp
Blue = 9
```

枚举值 `Blue`。

#### `Green`（枚举值）

```cpp
Green = 10
```

枚举值 `Green`。

#### `Cyan`（枚举值）

```cpp
Cyan = 11
```

枚举值 `Cyan`。

#### `Red`（枚举值）

```cpp
Red = 12
```

枚举值 `Red`。

#### `Magenta`（枚举值）

```cpp
Magenta = 13
```

枚举值 `Magenta`。

#### `Yellow`（枚举值）

```cpp
Yellow = 14
```

枚举值 `Yellow`。

#### `White`（枚举值）

```cpp
White = 15
```

枚举值 `White`。

#### `Console`（类型）

```cpp
class Console final {
```

类型 `Console`：职责与用法见下列公开成员。

#### `Console::Console`（方法）

```cpp
Console()
```

提供 `Console` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::Write`（方法）

```cpp
static void Write(const String& value)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::Write`（方法）

```cpp
static void Write(const char* value)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::WriteLine`（方法）

```cpp
static void WriteLine()
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::WriteLine`（方法）

```cpp
static void WriteLine(const String& value)
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::WriteLine`（方法）

```cpp
static void WriteLine(const char* value)
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::WriteLine`（方法）

```cpp
static void WriteLine(bool value)
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::WriteLine`（方法）

```cpp
static void WriteLine(Int64 value)
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::WriteLine`（方法）

```cpp
static void WriteLine(double value)
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::WriteErrorLine`（方法）

```cpp
static void WriteErrorLine(const String& value)
```

执行 `WriteErrorLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::TryReadLine`（方法）

```cpp
static bool TryReadLine(String& line)
```

读取一行（不含换行符）；遇到文件结束返回 false

- 参数 `line`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::SetForegroundColor`（方法）

```cpp
static void SetForegroundColor(ConsoleColor color)
```

设置 `SetForegroundColor` 对应的值；校验与副作用见实现。

- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::ResetColor`（方法）

```cpp
static void ResetColor()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::Clear`（方法）

```cpp
static void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Console::IsOutputRedirected`（方法）

```cpp
static bool IsOutputRedirected() noexcept
```

输出是否被重定向到文件 / 管道（重定向时颜色无意义）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/Convert.h

#### `BitConverter`（类型）

```cpp
class BitConverter {
```

类型 `BitConverter`：职责与用法见下列公开成员。

#### `BitConverter::BitConverter`（方法）

```cpp
BitConverter()
```

提供 `BitConverter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitConverter::IsLittleEndian`（方法）

```cpp
static constexpr bool IsLittleEndian() noexcept
```

当前平台是否小端

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitConverter::GetBytes`（方法）

```cpp
static Collections::List<Byte> GetBytes(const T& value)
```

任意平凡可拷贝类型 -> 字节数组

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitConverter::ToValue`（方法）

```cpp
static T ToValue(const Byte* bytes, SizeType length, SizeType startIndex = 0)
```

字节数组 + 偏移 -> 数值（越界抛 ArgumentOutOfRangeException）

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `startIndex`：起始位置（从 0 开始）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitConverter::ToInt16`（方法）

```cpp
static Int16 ToInt16(const Byte* bytes, SizeType length, SizeType startIndex = 0)
```

提供 `ToInt16` 相关的功能；具体语义见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `startIndex`：起始位置（从 0 开始）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `BitConverter::ToInt32`（方法）

```cpp
static Int32 ToInt32(const Byte* bytes, SizeType length, SizeType startIndex = 0)
```

提供 `ToInt32` 相关的功能；具体语义见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `startIndex`：起始位置（从 0 开始）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `BitConverter::ToInt64`（方法）

```cpp
static Int64 ToInt64(const Byte* bytes, SizeType length, SizeType startIndex = 0)
```

提供 `ToInt64` 相关的功能；具体语义见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `startIndex`：起始位置（从 0 开始）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `BitConverter::ToUInt32`（方法）

```cpp
static UInt32 ToUInt32(const Byte* bytes, SizeType length, SizeType startIndex = 0)
```

提供 `ToUInt32` 相关的功能；具体语义见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `startIndex`：起始位置（从 0 开始）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `BitConverter::ToUInt64`（方法）

```cpp
static UInt64 ToUInt64(const Byte* bytes, SizeType length, SizeType startIndex = 0)
```

提供 `ToUInt64` 相关的功能；具体语义见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `startIndex`：起始位置（从 0 开始）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `BitConverter::ToDouble`（方法）

```cpp
static double ToDouble(const Byte* bytes, SizeType length, SizeType startIndex = 0)
```

提供 `ToDouble` 相关的功能；具体语义见实现。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `startIndex`：起始位置（从 0 开始）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `BitConverter::DoubleToInt64Bits`（方法）

```cpp
static Int64 DoubleToInt64Bits(double value) noexcept
```

double 的位模式（不经过整数转换，保留 NaN / -0.0 的位）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `BitConverter::Int64BitsToDouble`（方法）

```cpp
static double Int64BitsToDouble(Int64 bits) noexcept
```

提供 `Int64BitsToDouble` 相关的功能；具体语义见实现。

- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitConverter::ToString`（方法）

```cpp
static String ToString(const Byte* bytes, SizeType length, SizeType startIndex = 0)
```

字节序列 -> 十六进制文本（连续无分隔，与 .NET 一致）

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `startIndex`：起始位置（从 0 开始）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Buffer`（类型）

```cpp
class Buffer {
```

类型 `Buffer`：职责与用法见下列公开成员。

#### `Buffer::Buffer`（方法）

```cpp
Buffer()
```

提供 `Buffer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Buffer::BlockCopy`（方法）

```cpp
static void BlockCopy(const void* source, SizeType sourceOffset, void* destination, SizeType destinationOffset, SizeType count)
```

按字节搬运；区间重叠时行为与 memmove 一致

#### `Buffer::ByteLength`（方法）

```cpp
static constexpr SizeType ByteLength(SizeType elementCount) noexcept
```

数组能容纳的元素个数

- 参数 `elementCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Base64FormattingOptions`（类型）

```cpp
enum class Base64FormattingOptions {
```

Convert.ToBase64String 的换行选项。

#### `None`（枚举值）

```cpp
None = 0
```

不插入换行（默认）。

#### `InsertLineBreaks`（枚举值）

```cpp
InsertLineBreaks = 1
```

每 76 个字符插入一次 CRLF（MIME 口径）。

#### `Convert`（类型）

```cpp
class Convert final {
```

类型 `Convert`：职责与用法见下列公开成员。

#### `Convert::Convert`（方法）

```cpp
Convert()
```

提供 `Convert` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Convert::ToString`（方法）

```cpp
static String ToString(bool value)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Convert::ToString`（方法）

```cpp
static String ToString(Int64 value)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Convert::ToString`（方法）

```cpp
static String ToString(UInt64 value)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Convert::ToString`（方法）

```cpp
static String ToString(TInteger value)
```

任意宽度 / 任意符号的整型 → 十进制文本。

- 参数 `value`：要写入、比较或匹配的值。
- 类型参数 `TInteger`：整型实参（bool 除外）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
- 说明：这是为了修掉一个真实缺陷：`Convert::ToString(42)` 与 `ToString(0u)` 在改动前**根本无法编译** —— int / unsigned int 到 Int64 与 UInt64 都是等价的整型转换，重载决议二义。库里只有 ToString(Int32, base) 这种双参版本补过 Int32 重载，单参版本漏了。 用精确匹配的受约束模板一次收干净（模板对 T=unsigned int 是 identity， 强于任何转换序列），bool 仍走 ToString(bool) 的 "True"/"False" 口径。
#### `Convert::ToString`（方法）

```cpp
static String ToString(double value)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Convert::ToString`（方法）

```cpp
static String ToString(double value, int digits)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `digits`：小数位数。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Convert::ToString`（方法）

```cpp
static String ToString(Int32 value, int base)
```

指定进制的整数文本（2 / 8 / 10 / 16） 先给出 Int32 重载：否则字面量调用 ToString(255, 16) 会在 ToString(double, int) 与 ToString(Int64, int) 之间产生二义性。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `base`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Convert::ToString`（方法）

```cpp
static String ToString(Int64 value, int base)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `base`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Convert::ToInt64`（方法）

```cpp
static Int64 ToInt64(const String& text)
```

解析为 `Int64`；忽略首尾空白。

- 参数 `text`：十进制文本。
- 返回：解析结果。
- 异常 `ASL::Runtime::FormatException`：文本格式非法。
- 异常 `ASL::Runtime::OverflowException`：超出 Int64 范围。
#### `Convert::ToInt64`（方法）

```cpp
static Int64 ToInt64(const char* text)
```

解析 C 字符串为 `Int64`，不构造 `String`。

- 参数 `text`：以 '\0' 结尾的十进制文本；允许为 nullptr（按空串处理）。
- 返回：解析结果。
#### `Convert::ToInt64`（方法）

```cpp
static Int64 ToInt64(StringView text)
```

解析视图为 `Int64`（零拷贝，适合子串视图）。

- 参数 `text`：数值视图。
- 返回：解析结果。
#### `Convert::ToInt32`（方法）

```cpp
static Int32 ToInt32(const String& text)
```

解析为 `Int32`。

- 参数 `text`：十进制文本。
- 返回：解析结果。
#### `Convert::ToInt32`（方法）

```cpp
static Int32 ToInt32(const char* text)
```

解析 C 字符串为 `Int32`，不构造 `String`。

- 参数 `text`：以 '\0' 结尾的十进制文本。
- 返回：解析结果。
#### `Convert::ToInt32`（方法）

```cpp
static Int32 ToInt32(StringView text)
```

解析视图为 `Int32`（零拷贝）。

- 参数 `text`：数值视图。
- 返回：解析结果。
#### `Convert::ToDouble`（方法）

```cpp
static double ToDouble(const String& text)
```

解析为 `double`；接受科学计数法与 inf/nan。

- 参数 `text`：数值文本。
- 返回：解析结果。
#### `Convert::ToDouble`（方法）

```cpp
static double ToDouble(const char* text)
```

解析 C 字符串为 `double`，不构造 `String`。

- 参数 `text`：以 '\0' 结尾的数值文本。
- 返回：解析结果。
#### `Convert::ToDouble`（方法）

```cpp
static double ToDouble(StringView text)
```

解析视图为 `double`（零拷贝）。

- 参数 `text`：数值视图。
- 返回：解析结果。
#### `Convert::ToBoolean`（方法）

```cpp
static bool ToBoolean(const String& text)
```

解析为布尔值；接受 true/True/false/False/1/0。

- 参数 `text`：布尔文本。
- 返回：解析结果。
#### `Convert::ToBoolean`（方法）

```cpp
static bool ToBoolean(const char* text)
```

解析 C 字符串为布尔值，不构造 `String`。

- 参数 `text`：以 '\0' 结尾的布尔文本。
- 返回：解析结果。
#### `Convert::ToBoolean`（方法）

```cpp
static bool ToBoolean(StringView text)
```

解析视图为布尔值（零拷贝）。

- 参数 `text`：布尔视图。
- 返回：解析结果。
#### `Convert::ToIntegral`（方法）

```cpp
static T ToIntegral(const String& text)
```

文本 -> 任意整型，带范围检查。

- 参数 `text`：十进制文本。
- 类型参数 `T`：目标整型。
- 返回：解析结果。
#### `Convert::ToIntegral`（方法）

```cpp
static T ToIntegral(const char* text)
```

文本 -> 任意整型（C 字符串版，不构造 `String`）。

- 参数 `text`：以 '\0' 结尾的十进制文本。
- 类型参数 `T`：目标整型。
- 返回：解析结果。
#### `Convert::ToIntegral`（方法）

```cpp
static T ToIntegral(StringView text)
```

解析视图为任意整型（零拷贝）。

- 参数 `text`：数值视图。
- 类型参数 `T`：目标整型。
- 返回：解析结果。
#### `Convert::TryToInt16`（方法）

```cpp
static bool TryToInt16(const String& text, Int16& result) noexcept
```

TryToInt16：失败返回 false，不抛异常（对应 `short.TryParse`）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToInt16`（方法）

```cpp
static bool TryToInt16(const char* text, Int16& result) noexcept
```

同上，C 字符串版（不构造 String）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToInt16`（方法）

```cpp
static bool TryToInt16(StringView text, Int16& result) noexcept
```

同上，零拷贝视图版。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToInt32`（方法）

```cpp
static bool TryToInt32(const String& text, Int32& result) noexcept
```

TryToInt32：失败返回 false，不抛异常（对应 `int.TryParse`）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToInt32`（方法）

```cpp
static bool TryToInt32(const char* text, Int32& result) noexcept
```

同上，C 字符串版（不构造 String）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToInt32`（方法）

```cpp
static bool TryToInt32(StringView text, Int32& result) noexcept
```

同上，零拷贝视图版。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToInt64`（方法）

```cpp
static bool TryToInt64(const String& text, Int64& result) noexcept
```

TryToInt64：失败返回 false，不抛异常（对应 `long.TryParse`）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToInt64`（方法）

```cpp
static bool TryToInt64(const char* text, Int64& result) noexcept
```

同上，C 字符串版（不构造 String）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToInt64`（方法）

```cpp
static bool TryToInt64(StringView text, Int64& result) noexcept
```

同上，零拷贝视图版。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToUInt32`（方法）

```cpp
static bool TryToUInt32(const String& text, UInt32& result) noexcept
```

TryToUInt32：失败返回 false，不抛异常（对应 `uint.TryParse`）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToUInt32`（方法）

```cpp
static bool TryToUInt32(const char* text, UInt32& result) noexcept
```

同上，C 字符串版（不构造 String）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToUInt32`（方法）

```cpp
static bool TryToUInt32(StringView text, UInt32& result) noexcept
```

同上，零拷贝视图版。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToUInt64`（方法）

```cpp
static bool TryToUInt64(const String& text, UInt64& result) noexcept
```

TryToUInt64：失败返回 false，不抛异常（对应 `ulong.TryParse`）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToUInt64`（方法）

```cpp
static bool TryToUInt64(const char* text, UInt64& result) noexcept
```

同上，C 字符串版（不构造 String）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToUInt64`（方法）

```cpp
static bool TryToUInt64(StringView text, UInt64& result) noexcept
```

同上，零拷贝视图版。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToIntegral`（方法）

```cpp
static bool TryToIntegral(const String& text, T& result) noexcept
```

TryToIntegral：任意整型（失败返回 false）。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 类型参数 `T`：目标整型。
- 返回：成功时为 true。
#### `Convert::TryToIntegral`（方法）

```cpp
static bool TryToIntegral(const char* text, T& result) noexcept
```

同上，C 字符串版。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 类型参数 `T`：目标整型。
- 返回：成功时为 true。
#### `Convert::TryToIntegral`（方法）

```cpp
static bool TryToIntegral(StringView text, T& result) noexcept
```

同上，零拷贝视图版。

- 参数 `text`：十进制文本。
- 参数 `result`：解析结果（失败时不修改）。
- 类型参数 `T`：目标整型。
- 返回：成功时为 true。
#### `Convert::TryToDouble`（方法）

```cpp
static bool TryToDouble(const String& text, double& result)
```

TryToDouble：失败返回 false，不抛异常（对应 `double.TryParse`）。

- 参数 `text`：数值文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToDouble`（方法）

```cpp
static bool TryToDouble(const char* text, double& result)
```

同上，C 字符串版。

- 参数 `text`：数值文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToDouble`（方法）

```cpp
static bool TryToDouble(StringView text, double& result)
```

同上，零拷贝视图版。

- 参数 `text`：数值文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToBoolean`（方法）

```cpp
static bool TryToBoolean(const String& text, bool& result) noexcept
```

TryToBoolean：失败返回 false（对应 `bool.TryParse`）。

- 参数 `text`：布尔文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToBoolean`（方法）

```cpp
static bool TryToBoolean(const char* text, bool& result) noexcept
```

同上，C 字符串版。

- 参数 `text`：布尔文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::TryToBoolean`（方法）

```cpp
static bool TryToBoolean(StringView text, bool& result) noexcept
```

同上，零拷贝视图版。

- 参数 `text`：布尔文本。
- 参数 `result`：解析结果（失败时不修改）。
- 返回：成功时为 true。
#### `Convert::ToBase64String`（方法）

```cpp
static String ToBase64String(const Byte* data, SizeType length)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Convert::ToBase64String`（方法）

```cpp
static String ToBase64String(const Byte* data, SizeType length, Base64FormattingOptions options)
```

Base64 编码；InsertLineBreaks 时每 76 字符插入一次 CRLF。

- 参数 `data`：字节起始位置。
- 参数 `length`：字节数。
- 参数 `options`：换行选项。
- 返回：编码结果。
#### `Convert::ToBase64String`（方法）

```cpp
static String ToBase64String(const Byte* data, SizeType offset, SizeType length)
```

对数组的 [offset, offset+length) 区间做 Base64 编码。

- 参数 `data`：数组起始位置。
- 参数 `offset`：起始偏移。
- 参数 `length`：参与编码的字节数。
- 返回：编码结果。
#### `Convert::ToBase64String`（方法）

```cpp
static String ToBase64String(const Byte* data, SizeType offset, SizeType length, Base64FormattingOptions options)
```

对数组的 [offset, offset+length) 区间做 Base64 编码（可换行）。

- 参数 `data`：数组起始位置。
- 参数 `offset`：起始偏移。
- 参数 `length`：参与编码的字节数。
- 参数 `options`：换行选项。
- 返回：编码结果。
#### `Convert::ToBase64String`（方法）

```cpp
static String ToBase64String(Collections::Span<const Byte> bytes, Base64FormattingOptions options = Base64FormattingOptions::None)
```

Span 版 Base64 编码（零拷贝入参）。

- 参数 `bytes`：字节视图。
- 参数 `options`：换行选项。
- 返回：编码结果。
#### `Convert::ToBase64CharArray`（方法）

```cpp
static SizeType ToBase64CharArray(const Byte* data, SizeType offset, SizeType length, char* destination, SizeType destinationOffset, Base64FormattingOptions options = Base64FormattingOptions::None)
```

ToBase64CharArray：把编码结果写入调用方的字符数组并返回写入长度。

- 参数 `data`：数组起始位置。
- 参数 `offset`：起始偏移。
- 参数 `length`：参与编码的字节数。
- 参数 `destination`：目标字符数组。
- 参数 `destinationOffset`：目标写入偏移。
- 参数 `options`：换行选项。
- 返回：写入的字符数。
#### `Convert::FromBase64String`（方法）

```cpp
static Collections::List<Byte> FromBase64String(const String& text)
```

从输入构造或解析出 `FromBase64String` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Convert::FromBase64String`（方法）

```cpp
static Collections::List<Byte> FromBase64String(StringView text)
```

解码 Base64 视图（零拷贝入参）。

- 参数 `text`：Base64 视图。
- 返回：解码后的字节列表。
#### `Convert::FromBase64String`（方法）

```cpp
static Collections::List<Byte> FromBase64String(const char* text)
```

解码 Base64 C 字符串。

- 参数 `text`：Base64 文本。
- 返回：解码后的字节列表。
#### `Convert::FromBase64String`（方法）

```cpp
static Collections::List<Byte> FromBase64String(const char* data, SizeType length)
```

解码 Base64（指针 + 长度），失败抛 FormatException。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 返回：解码后的字节列表。
#### `Convert::FromBase64CharArray`（方法）

```cpp
static Collections::List<Byte> FromBase64CharArray(const char* data, SizeType offset, SizeType length)
```

FromBase64CharArray：解码字符数组的指定区间。

- 参数 `data`：字符数组起始位置。
- 参数 `offset`：起始偏移。
- 参数 `length`：字符数。
- 返回：解码后的字节列表。
#### `Convert::TryFromBase64String`（方法）

```cpp
static bool TryFromBase64String(StringView text, Collections::List<Byte>& output) noexcept
```

严格 Base64 解码的 Try 版本（失败时 output 清空）。

- 参数 `text`：Base64 视图。
- 参数 `output`：解码结果。
- 返回：合法时为 true。
#### `Convert::ToHexString`（方法）

```cpp
static String ToHexString(const Byte* data, SizeType length, bool upperCase = true)
```

ToHexString：默认大写（对应 .NET 的 Convert.ToHexString）。

- 参数 `data`：字节起始位置。
- 参数 `length`：字节数。
- 参数 `upperCase`：true 输出大写，false 输出小写。
- 返回：十六进制文本。
#### `Convert::ToHexStringLower`（方法）

```cpp
static String ToHexStringLower(const Byte* data, SizeType length)
```

ToHexStringLower：.NET 9+ 的小写十六进制版本。

- 参数 `data`：字节起始位置。
- 参数 `length`：字节数。
- 返回：小写十六进制文本。
#### `Convert::ToHexString`（方法）

```cpp
static String ToHexString(Collections::Span<const Byte> bytes, bool upperCase = true)
```

Span 版 ToHexString。

- 参数 `bytes`：字节视图。
- 参数 `upperCase`：true 输出大写。
- 返回：十六进制文本。
#### `Convert::ToHexString`（方法）

```cpp
static String ToHexString(const Collections::List<Byte>& bytes, bool upperCase = true)
```

List 版 ToHexString。

- 参数 `bytes`：字节列表。
- 参数 `upperCase`：true 输出大写。
- 返回：十六进制文本。
#### `Convert::FromHexString`（方法）

```cpp
static Collections::List<Byte> FromHexString(StringView text)
```

FromHexString：长度必须为偶数且只允许十六进制字符。

- 参数 `text`：十六进制视图。
- 返回：解码后的字节列表。
#### `Convert::FromHexString`（方法）

```cpp
static Collections::List<Byte> FromHexString(const String& text)
```

从输入构造或解析出 `FromHexString` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Convert::FromHexString`（方法）

```cpp
static Collections::List<Byte> FromHexString(const char* text)
```

解码十六进制 C 字符串。

- 参数 `text`：十六进制文本。
- 返回：解码后的字节列表。
#### `Convert::FromHexString`（方法）

```cpp
static Collections::List<Byte> FromHexString(const char* data, SizeType length)
```

解码十六进制（指针 + 长度），失败抛 FormatException。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 返回：解码后的字节列表。
#### `Convert::TryFromHexString`（方法）

```cpp
static bool TryFromHexString(StringView text, Collections::List<Byte>& output) noexcept
```

严格 Hex 解码的 Try 版本（失败时 output 清空）。

- 参数 `text`：十六进制视图。
- 参数 `output`：解码结果。
- 返回：合法时为 true。
## ASL/Runtime/CpuTimeFormat.h

#### `CpuTimeFormat`（类型）

```cpp
class CpuTimeFormat final {
```

CPU 时间片格式化工具内核。

#### `CpuTimeFormat::CpuTimeFormat`（方法）

```cpp
CpuTimeFormat()
```

静态类，禁止实例化。

#### `CpuTimeFormat::FormatTicks`（方法）

```cpp
static SizeType FormatTicks(UInt64 ticks, UInt64 frequency, String& output)
```

把 CPU tick 换算为秒与小数部分文本。

- 参数 `ticks`：tick 数。
- 参数 `frequency`：每秒 tick 数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数，频率为 0 返回 0。
#### `CpuTimeFormat::ToMilliseconds`（方法）

```cpp
static UInt64 ToMilliseconds(UInt64 ticks, UInt64 frequency) noexcept
```

把 CPU tick 转换为毫秒（向下取整）。

- 参数 `ticks`：tick 数。
- 参数 `frequency`：每秒 tick 数。
- 返回：毫秒数。
## ASL/Runtime/DurationFormatLite.h

#### `DurationFormatLite`（类型）

```cpp
class DurationFormatLite final {
```

紧凑时长解析与格式化工具。

#### `DurationFormatLite::DurationFormatLite`（方法）

```cpp
DurationFormatLite()
```

静态类，禁止实例化。

#### `DurationFormatLite::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt64& seconds)
```

解析 1h2m3s 形式时长。

- 参数 `text`：输入文本。
- 参数 `seconds`：输出秒数。
- 返回：合法返回 true。
#### `DurationFormatLite::Format`（方法）

```cpp
static SizeType Format(UInt64 seconds, String& output)
```

格式化为 h/m/s 紧凑文本。

- 参数 `seconds`：秒数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `DurationFormatLite::RoundToMinutes`（方法）

```cpp
static UInt64 RoundToMinutes(UInt64 seconds) noexcept
```

四舍五入到分钟。

- 参数 `seconds`：秒数。
- 返回：分钟数。
## ASL/Runtime/DurationParseLite.h

#### `DurationParseLite`（类型）

```cpp
class DurationParseLite final {
```

时长文本解析为毫秒工具。

#### `DurationParseLite::DurationParseLite`（方法）

```cpp
DurationParseLite()
```

静态类，禁止实例化。

#### `DurationParseLite::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt64& millis)
```

解析由数字与 h/m/s/ms 单位组成的紧凑时长文本。

- 参数 `text`：时长文本，例如 1h2m3s 或 1500ms。
- 参数 `millis`：输出毫秒数。
- 返回：格式合法且无溢出返回 true。
## ASL/Runtime/DurationSplit.h

#### `DurationSplit`（类型）

```cpp
class DurationSplit final {
```

时长分段。

#### `DurationSplit::DurationSplit`（方法）

```cpp
DurationSplit()
```

静态类，禁止实例化。

#### `DurationSplit::Split`（方法）

```cpp
static void Split(UInt64 millis, UInt32& hours, UInt32& minutes, UInt32& seconds, UInt32& ms) noexcept
```

把毫秒时长拆分为时分秒毫秒。

- 参数 `millis`：输入毫秒。
- 参数 `hours`：输出小时。
- 参数 `minutes`：输出分钟。
- 参数 `seconds`：输出秒。
- 参数 `ms`：输出毫秒。
- 返回：无返回值。
#### `DurationSplit::FromParts`（方法）

```cpp
static UInt64 FromParts(UInt32 hours, UInt32 minutes, UInt32 seconds, UInt32 ms) noexcept
```

由时分秒毫秒组合出总毫秒数。

- 参数 `hours`：小时。
- 参数 `minutes`：分钟。
- 参数 `seconds`：秒。
- 参数 `ms`：毫秒。
- 返回：总毫秒数。
#### `DurationSplit::TotalSeconds`（方法）

```cpp
static UInt32 TotalSeconds(UInt64 millis) noexcept
```

总秒数（向下取整）。

- 参数 `millis`：输入毫秒。
- 返回：总秒数。
#### `DurationSplit::IsZero`（方法）

```cpp
static bool IsZero(UInt64 millis) noexcept
```

判定时长是否为零。

- 参数 `millis`：输入毫秒。
- 返回：为零返回 true。
## ASL/Runtime/Environment.h

#### `FromWide`（方法）

```cpp
inline String FromWide(const wchar_t* text, int length = -1)
```

UTF-16 -> UTF-8

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment`（类型）

```cpp
class Environment final {
```

类型 `Environment`：职责与用法见下列公开成员。

#### `Environment::Environment`（方法）

```cpp
Environment()
```

提供 `Environment` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::NewLine`（方法）

```cpp
static const char* NewLine() noexcept
```

平台换行符：Windows 为 "\r\n"，其余为 "\n"

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::ProcessorCount`（方法）

```cpp
static SizeType ProcessorCount() noexcept
```

逻辑处理器数量（含超线程）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::SystemPageSize`（方法）

```cpp
static SizeType SystemPageSize() noexcept
```

内存页大小（字节）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::MachineName`（方法）

```cpp
static String MachineName()
```

提供 `MachineName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::UserName`（方法）

```cpp
static String UserName()
```

当前登录用户名 直接读环境变量而不是 GetUserNameW：后者在 advapi32 里， 会让纯头文件的库多出一个链接依赖；而 USERNAME 由系统在登录时 写入，语义与 GetUserNameW 一致。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::OSVersion`（方法）

```cpp
static String OSVersion()
```

操作系统版本描述，例如 "Windows 10.0.22631" 或 "Linux 6.8.0"

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::Is64BitProcess`（方法）

```cpp
static bool Is64BitProcess() noexcept
```

提供 `Is64BitProcess` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Environment::Is64BitOperatingSystem`（方法）

```cpp
static bool Is64BitOperatingSystem() noexcept
```

提供 `Is64BitOperatingSystem` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Environment::CurrentDirectory`（方法）

```cpp
static String CurrentDirectory()
```

提供 `CurrentDirectory` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::SetCurrentDirectory`（方法）

```cpp
static bool SetCurrentDirectory(const String& path)
```

设置 `SetCurrentDirectory` 对应的值；校验与副作用见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::CommandLine`（方法）

```cpp
static String CommandLine()
```

当前进程的命令行（Windows 上原样返回 GetCommandLineW）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::TickCount`（方法）

```cpp
static Int64 TickCount() noexcept
```

系统启动以来的毫秒数（对应 Environment.TickCount64）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::ProcessId`（方法）

```cpp
static UInt32 ProcessId() noexcept
```

提供 `ProcessId` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::Exit`（方法）

```cpp
static void Exit(int exitCode) noexcept
```

提供 `Exit` 相关的功能；具体语义见实现。

- 参数 `exitCode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::GetEnvironmentVariable`（方法）

```cpp
static String GetEnvironmentVariable(const char* name)
```

读取环境变量；不存在时返回空串

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::SetEnvironmentVariable`（方法）

```cpp
static bool SetEnvironmentVariable(const char* name, const char* value)
```

设置 `SetEnvironmentVariable` 对应的值；校验与副作用见实现。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Environment::ExpandEnvironmentVariables`（方法）

```cpp
static String ExpandEnvironmentVariables(const String& text)
```

展开 "%VAR%"（Windows）或 "$VAR" / "${VAR}"（POSIX）

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/Exceptions.h

#### `Exception`（类型）

```cpp
class Exception : public std::exception {
```

类型 `Exception`：职责与用法见下列公开成员。

#### `Exception::Exception`（方法）

```cpp
Exception() noexcept : message(String("ASL exception")) , hresult(static_cast<int>(0x80131500u))
```

提供 `Exception` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Exception::Exception`（方法）

```cpp
explicit Exception(String text) noexcept : message(std::move(text)) , hresult(static_cast<int>(0x80131500u))
```

提供 `Exception` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Exception::Exception`（方法）

```cpp
Exception(String text, int result) noexcept : message(std::move(text)) , hresult(result)
```

提供 `Exception` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Exception::Exception`（方法）

```cpp
Exception(const Exception&)
```

构造 `Exception`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Exception&`。
#### `Exception::Exception`（方法）

```cpp
Exception(Exception&&) noexcept
```

构造 `Exception`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Exception&&`。
#### `Exception::operator`（方法）

```cpp
Exception& operator=(const Exception&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Exception::operator`（方法）

```cpp
Exception& operator=(Exception&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Exception::~Exception`（方法）

```cpp
~Exception() override
```

提供 `~Exception` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Exception::Message`（方法）

```cpp
const String& Message() const noexcept
```

提供 `Message` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Exception::HResult`（方法）

```cpp
int HResult() const noexcept
```

与 COM / .NET 对齐的 32 位错误码（默认 COR_E_EXCEPTION）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Exception::what`（方法）

```cpp
const char* what() const noexcept override
```

提供 `what` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemException`（类型）

```cpp
class SystemException : public Exception {
```

类型 `SystemException`：职责与用法见下列公开成员。

#### `SystemException::SystemException`（方法）

```cpp
SystemException() noexcept : Exception(String("System error"))
```

提供 `SystemException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SystemException::SystemException`（方法）

```cpp
explicit SystemException(String text) noexcept : Exception(std::move(text))
```

提供 `SystemException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OutOfMemoryException`（类型）

```cpp
class OutOfMemoryException : public SystemException {
```

内存不足（对应 System.OutOfMemoryException）

#### `OutOfMemoryException::OutOfMemoryException`（方法）

```cpp
OutOfMemoryException() noexcept : SystemException(String("Insufficient memory"))
```

提供 `OutOfMemoryException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OutOfMemoryException::OutOfMemoryException`（方法）

```cpp
explicit OutOfMemoryException(String text) noexcept : SystemException(std::move(text))
```

提供 `OutOfMemoryException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArgumentException`（类型）

```cpp
class ArgumentException : public SystemException {
```

类型 `ArgumentException`：职责与用法见下列公开成员。

#### `ArgumentException::ArgumentException`（方法）

```cpp
ArgumentException() noexcept : SystemException(String("Invalid argument"))
```

提供 `ArgumentException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArgumentException::ArgumentException`（方法）

```cpp
explicit ArgumentException(String text) noexcept : SystemException(std::move(text))
```

提供 `ArgumentException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArgumentException::ArgumentException`（方法）

```cpp
ArgumentException(String text, String parameterName) noexcept : SystemException(std::move(text)) , parameter(std::move(parameterName))
```

提供 `ArgumentException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `parameterName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArgumentException::ParameterName`（方法）

```cpp
const String& ParameterName() const noexcept
```

出错的参数名（可能为空）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArgumentNullException`（类型）

```cpp
class ArgumentNullException : public ArgumentException {
```

类型 `ArgumentNullException`：职责与用法见下列公开成员。

#### `ArgumentNullException::ArgumentNullException`（方法）

```cpp
ArgumentNullException() noexcept : ArgumentException(String("Value cannot be null"))
```

提供 `ArgumentNullException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArgumentNullException::ArgumentNullException`（方法）

```cpp
explicit ArgumentNullException(String parameterName) noexcept : ArgumentException(String("Value cannot be null: ") + parameterName, parameterName)
```

提供 `ArgumentNullException` 相关的功能；具体语义见实现。

- 参数 `parameterName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArgumentOutOfRangeException`（类型）

```cpp
class ArgumentOutOfRangeException : public ArgumentException {
```

类型 `ArgumentOutOfRangeException`：职责与用法见下列公开成员。

#### `ArgumentOutOfRangeException::ArgumentOutOfRangeException`（方法）

```cpp
ArgumentOutOfRangeException() noexcept : ArgumentException(String("Argument out of range"))
```

提供 `ArgumentOutOfRangeException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArgumentOutOfRangeException::ArgumentOutOfRangeException`（方法）

```cpp
explicit ArgumentOutOfRangeException(String parameterName) noexcept : ArgumentException(String("Argument out of range: ") + parameterName, parameterName)
```

提供 `ArgumentOutOfRangeException` 相关的功能；具体语义见实现。

- 参数 `parameterName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InvalidOperationException`（类型）

```cpp
class InvalidOperationException : public SystemException {
```

类型 `InvalidOperationException`：职责与用法见下列公开成员。

#### `InvalidOperationException::InvalidOperationException`（方法）

```cpp
InvalidOperationException() noexcept : SystemException(String("Operation is not valid for the current state"))
```

提供 `InvalidOperationException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InvalidOperationException::InvalidOperationException`（方法）

```cpp
explicit InvalidOperationException(String text) noexcept : SystemException(std::move(text))
```

提供 `InvalidOperationException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NotSupportedException`（类型）

```cpp
class NotSupportedException : public SystemException {
```

类型 `NotSupportedException`：职责与用法见下列公开成员。

#### `NotSupportedException::NotSupportedException`（方法）

```cpp
NotSupportedException() noexcept : SystemException(String("Operation is not supported"))
```

提供 `NotSupportedException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NotSupportedException::NotSupportedException`（方法）

```cpp
explicit NotSupportedException(String text) noexcept : SystemException(std::move(text))
```

提供 `NotSupportedException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FormatException`（类型）

```cpp
class FormatException : public SystemException {
```

类型 `FormatException`：职责与用法见下列公开成员。

#### `FormatException::FormatException`（方法）

```cpp
FormatException() noexcept : SystemException(String("Input string was not in a correct format"))
```

提供 `FormatException` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FormatException::FormatException`（方法）

```cpp
explicit FormatException(String text) noexcept : SystemException(std::move(text))
```

提供 `FormatException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `OverflowException`（类型）

```cpp
class OverflowException : public SystemException {
```

类型 `OverflowException`：职责与用法见下列公开成员。

#### `OverflowException::OverflowException`（方法）

```cpp
OverflowException() noexcept : SystemException(String("Arithmetic operation resulted in an overflow"))
```

提供 `OverflowException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OverflowException::OverflowException`（方法）

```cpp
explicit OverflowException(String text) noexcept : SystemException(std::move(text))
```

提供 `OverflowException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArithmeticException`（类型）

```cpp
class ArithmeticException : public SystemException {
```

System.ArithmeticException：算术、类型转换或转换操作出错的基类。 MathF.Sign(NaN) / Math.Sign(NaN) 抛这个类型。

#### `ArithmeticException::ArithmeticException`（方法）

```cpp
ArithmeticException() noexcept : SystemException(String("Arithmetic operation resulted in an error"))
```

提供 `ArithmeticException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ArithmeticException::ArithmeticException`（方法）

```cpp
explicit ArithmeticException(String text) noexcept : SystemException(std::move(text))
```

提供 `ArithmeticException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DivideByZeroException`（类型）

```cpp
class DivideByZeroException : public SystemException {
```

类型 `DivideByZeroException`：职责与用法见下列公开成员。

#### `DivideByZeroException::DivideByZeroException`（方法）

```cpp
DivideByZeroException() noexcept : SystemException(String("Attempted to divide by zero"))
```

提供 `DivideByZeroException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DivideByZeroException::DivideByZeroException`（方法）

```cpp
explicit DivideByZeroException(String text) noexcept : SystemException(std::move(text))
```

提供 `DivideByZeroException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IndexOutOfRangeException`（类型）

```cpp
class IndexOutOfRangeException : public SystemException {
```

类型 `IndexOutOfRangeException`：职责与用法见下列公开成员。

#### `IndexOutOfRangeException::IndexOutOfRangeException`（方法）

```cpp
IndexOutOfRangeException() noexcept : SystemException(String("Index was outside the bounds of the array"))
```

提供 `IndexOutOfRangeException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IndexOutOfRangeException::IndexOutOfRangeException`（方法）

```cpp
explicit IndexOutOfRangeException(String text) noexcept : SystemException(std::move(text))
```

提供 `IndexOutOfRangeException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeyNotFoundException`（类型）

```cpp
class KeyNotFoundException : public SystemException {
```

类型 `KeyNotFoundException`：职责与用法见下列公开成员。

#### `KeyNotFoundException::KeyNotFoundException`（方法）

```cpp
KeyNotFoundException() noexcept : SystemException(String("The given key was not present in the dictionary"))
```

提供 `KeyNotFoundException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeyNotFoundException::KeyNotFoundException`（方法）

```cpp
explicit KeyNotFoundException(String text) noexcept : SystemException(std::move(text))
```

提供 `KeyNotFoundException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NullReferenceException`（类型）

```cpp
class NullReferenceException : public SystemException {
```

类型 `NullReferenceException`：职责与用法见下列公开成员。

#### `NullReferenceException::NullReferenceException`（方法）

```cpp
NullReferenceException() noexcept : SystemException(String("Object reference not set to an instance of an object"))
```

提供 `NullReferenceException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObjectDisposedException`（类型）

```cpp
class ObjectDisposedException : public InvalidOperationException {
```

类型 `ObjectDisposedException`：职责与用法见下列公开成员。

#### `ObjectDisposedException::ObjectDisposedException`（方法）

```cpp
explicit ObjectDisposedException(String objectName) noexcept : InvalidOperationException(String("Cannot access a disposed object: ") + objectName)
```

提供 `ObjectDisposedException` 相关的功能；具体语义见实现。

- 参数 `objectName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeoutException`（类型）

```cpp
class TimeoutException : public SystemException {
```

类型 `TimeoutException`：职责与用法见下列公开成员。

#### `TimeoutException::TimeoutException`（方法）

```cpp
TimeoutException() noexcept : SystemException(String("The operation has timed out"))
```

提供 `TimeoutException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeoutException::TimeoutException`（方法）

```cpp
explicit TimeoutException(String text) noexcept : SystemException(std::move(text))
```

提供 `TimeoutException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IOException`（类型）

```cpp
class IOException : public SystemException {
```

类型 `IOException`：职责与用法见下列公开成员。

#### `IOException::IOException`（方法）

```cpp
IOException() noexcept : SystemException(String("An I/O error occurred"))
```

提供 `IOException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IOException::IOException`（方法）

```cpp
explicit IOException(String text) noexcept : SystemException(std::move(text))
```

提供 `IOException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OperationCanceledException`（类型）

```cpp
class OperationCanceledException : public SystemException {
```

类型 `OperationCanceledException`：职责与用法见下列公开成员。

#### `OperationCanceledException::OperationCanceledException`（方法）

```cpp
OperationCanceledException() noexcept : SystemException(String("The operation was canceled"))
```

提供 `OperationCanceledException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OperationCanceledException::OperationCanceledException`（方法）

```cpp
explicit OperationCanceledException(String text) noexcept : SystemException(std::move(text))
```

提供 `OperationCanceledException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriFormatException`（类型）

```cpp
class UriFormatException : public FormatException {
```

类型 `UriFormatException`：职责与用法见下列公开成员。

#### `UriFormatException::UriFormatException`（方法）

```cpp
UriFormatException() noexcept : FormatException(String("Invalid URI: the format of the URI could not be determined"))
```

提供 `UriFormatException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UriFormatException::UriFormatException`（方法）

```cpp
explicit UriFormatException(String text) noexcept : FormatException(std::move(text))
```

提供 `UriFormatException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NotImplementedException`（类型）

```cpp
class NotImplementedException : public SystemException {
```

类型 `NotImplementedException`：职责与用法见下列公开成员。

#### `NotImplementedException::NotImplementedException`（方法）

```cpp
NotImplementedException() noexcept : SystemException(String("The method or operation is not implemented"))
```

提供 `NotImplementedException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NotImplementedException::NotImplementedException`（方法）

```cpp
explicit NotImplementedException(String text) noexcept : SystemException(std::move(text))
```

提供 `NotImplementedException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InvalidCastException`（类型）

```cpp
class InvalidCastException : public SystemException {
```

类型 `InvalidCastException`：职责与用法见下列公开成员。

#### `InvalidCastException::InvalidCastException`（方法）

```cpp
InvalidCastException() noexcept : SystemException(String("Specified cast is not valid"))
```

提供 `InvalidCastException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InvalidCastException::InvalidCastException`（方法）

```cpp
explicit InvalidCastException(String text) noexcept : SystemException(std::move(text))
```

提供 `InvalidCastException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InvalidDataException`（类型）

```cpp
class InvalidDataException : public SystemException {
```

与 System.IO.InvalidDataException 对齐：数据损坏 / 校验失败

#### `InvalidDataException::InvalidDataException`（方法）

```cpp
InvalidDataException() noexcept : SystemException(String("The data is invalid"))
```

提供 `InvalidDataException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `InvalidDataException::InvalidDataException`（方法）

```cpp
explicit InvalidDataException(String text) noexcept : SystemException(std::move(text))
```

提供 `InvalidDataException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EndOfStreamException`（类型）

```cpp
class EndOfStreamException : public IOException {
```

类型 `EndOfStreamException`：职责与用法见下列公开成员。

#### `EndOfStreamException::EndOfStreamException`（方法）

```cpp
EndOfStreamException() noexcept : IOException(String("Attempted to read past the end of the stream"))
```

提供 `EndOfStreamException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EndOfStreamException::EndOfStreamException`（方法）

```cpp
explicit EndOfStreamException(String text) noexcept : IOException(std::move(text))
```

提供 `EndOfStreamException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnauthorizedAccessException`（类型）

```cpp
class UnauthorizedAccessException : public SystemException {
```

类型 `UnauthorizedAccessException`：职责与用法见下列公开成员。

#### `UnauthorizedAccessException::UnauthorizedAccessException`（方法）

```cpp
UnauthorizedAccessException() noexcept : SystemException(String("Access to the path is denied"))
```

提供 `UnauthorizedAccessException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnauthorizedAccessException::UnauthorizedAccessException`（方法）

```cpp
explicit UnauthorizedAccessException(String text) noexcept : SystemException(std::move(text))
```

提供 `UnauthorizedAccessException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileNotFoundException`（类型）

```cpp
class FileNotFoundException : public IOException {
```

类型 `FileNotFoundException`：职责与用法见下列公开成员。

#### `FileNotFoundException::FileNotFoundException`（方法）

```cpp
FileNotFoundException() noexcept : IOException(String("Could not find file"))
```

提供 `FileNotFoundException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileNotFoundException::FileNotFoundException`（方法）

```cpp
explicit FileNotFoundException(String text) noexcept : IOException(std::move(text))
```

提供 `FileNotFoundException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectoryNotFoundException`（类型）

```cpp
class DirectoryNotFoundException : public IOException {
```

类型 `DirectoryNotFoundException`：职责与用法见下列公开成员。

#### `DirectoryNotFoundException::DirectoryNotFoundException`（方法）

```cpp
DirectoryNotFoundException() noexcept : IOException(String("Could not find a part of the path"))
```

提供 `DirectoryNotFoundException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectoryNotFoundException::DirectoryNotFoundException`（方法）

```cpp
explicit DirectoryNotFoundException(String text) noexcept : IOException(std::move(text))
```

提供 `DirectoryNotFoundException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveNotFoundException`（类型）

```cpp
class DriveNotFoundException : public IOException {
```

类型 `DriveNotFoundException`：职责与用法见下列公开成员。

#### `DriveNotFoundException::DriveNotFoundException`（方法）

```cpp
DriveNotFoundException() noexcept : IOException(String("Could not find the drive"))
```

提供 `DriveNotFoundException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveNotFoundException::DriveNotFoundException`（方法）

```cpp
explicit DriveNotFoundException(String text) noexcept : IOException(std::move(text))
```

提供 `DriveNotFoundException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathTooLongException`（类型）

```cpp
class PathTooLongException : public IOException {
```

类型 `PathTooLongException`：职责与用法见下列公开成员。

#### `PathTooLongException::PathTooLongException`（方法）

```cpp
PathTooLongException() noexcept : IOException(String("The specified path is too long"))
```

提供 `PathTooLongException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathTooLongException::PathTooLongException`（方法）

```cpp
explicit PathTooLongException(String text) noexcept : IOException(std::move(text))
```

提供 `PathTooLongException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ThrowHelper`（类型）

```cpp
class ThrowHelper {
```

类型 `ThrowHelper`：职责与用法见下列公开成员。

#### `ThrowHelper::Throw`（方法）

```cpp
ASL_NOINLINE static void Throw(TArguments&&... arguments)
```

通用的不内联抛出：ThrowHelper::Throw<ArgumentException>(String("..."));

#### `ThrowHelper::ThrowException`（方法）

```cpp
ASL_NOINLINE static void ThrowException(const char* text)
```

函数 `ThrowException`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `ThrowHelper::ThrowIndexOutOfRange`（方法）

```cpp
ASL_NOINLINE static void ThrowIndexOutOfRange()
```

函数 `ThrowIndexOutOfRange`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowArgumentNull`（方法）

```cpp
ASL_NOINLINE static void ThrowArgumentNull(const char* parameterName)
```

函数 `ThrowArgumentNull`：按参数完成对应操作。

- 参数 `parameterName`：输入参数 `parameterName`。
- 返回：操作结果。
#### `ThrowHelper::ThrowArgumentOutOfRange`（方法）

```cpp
ASL_NOINLINE static void ThrowArgumentOutOfRange(const char* parameterName)
```

函数 `ThrowArgumentOutOfRange`：按参数完成对应操作。

- 参数 `parameterName`：输入参数 `parameterName`。
- 返回：操作结果。
#### `ThrowHelper::ThrowArgument`（方法）

```cpp
ASL_NOINLINE static void ThrowArgument(const char* text, const char* parameterName)
```

函数 `ThrowArgument`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `parameterName`：输入参数 `parameterName`。
- 返回：操作结果。
#### `ThrowHelper::ThrowInvalidOperation`（方法）

```cpp
ASL_NOINLINE static void ThrowInvalidOperation(const char* text)
```

函数 `ThrowInvalidOperation`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `ThrowHelper::ThrowNotSupported`（方法）

```cpp
ASL_NOINLINE static void ThrowNotSupported(const char* text)
```

函数 `ThrowNotSupported`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `ThrowHelper::ThrowOutOfMemory`（方法）

```cpp
ASL_NOINLINE static void ThrowOutOfMemory()
```

函数 `ThrowOutOfMemory`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowObjectDisposed`（方法）

```cpp
ASL_NOINLINE static void ThrowObjectDisposed(const char* objectName)
```

函数 `ThrowObjectDisposed`：按参数完成对应操作。

- 参数 `objectName`：输入参数 `objectName`。
- 返回：操作结果。
#### `ThrowHelper::ThrowKeyNotFound`（方法）

```cpp
ASL_NOINLINE static void ThrowKeyNotFound()
```

函数 `ThrowKeyNotFound`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowFormat`（方法）

```cpp
ASL_NOINLINE static void ThrowFormat()
```

函数 `ThrowFormat`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowOverflow`（方法）

```cpp
ASL_NOINLINE static void ThrowOverflow()
```

函数 `ThrowOverflow`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowDivideByZero`（方法）

```cpp
ASL_NOINLINE static void ThrowDivideByZero()
```

函数 `ThrowDivideByZero`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowNullReference`（方法）

```cpp
ASL_NOINLINE static void ThrowNullReference()
```

函数 `ThrowNullReference`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowTimeout`（方法）

```cpp
ASL_NOINLINE static void ThrowTimeout()
```

函数 `ThrowTimeout`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowEndOfStream`（方法）

```cpp
ASL_NOINLINE static void ThrowEndOfStream()
```

函数 `ThrowEndOfStream`：按参数完成对应操作。

- 返回：操作结果。
#### `ThrowHelper::ThrowFileNotFound`（方法）

```cpp
ASL_NOINLINE static void ThrowFileNotFound(const String& path)
```

函数 `ThrowFileNotFound`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
#### `ThrowHelper::ThrowDriveNotFound`（方法）

```cpp
ASL_NOINLINE static void ThrowDriveNotFound(const String& path)
```

函数 `ThrowDriveNotFound`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
#### `ThrowHelper::ThrowIOException`（方法）

```cpp
ASL_NOINLINE static void ThrowIOException(const char* text)
```

函数 `ThrowIOException`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `ThrowHelper::ThrowInvalidData`（方法）

```cpp
ASL_NOINLINE static void ThrowInvalidData(const char* text)
```

函数 `ThrowInvalidData`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `ThrowHelper::ThrowIo`（方法）

```cpp
ASL_NOINLINE static void ThrowIo(const char* text)
```

函数 `ThrowIo`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `ThrowHelper::ThrowNotImplemented`（方法）

```cpp
ASL_NOINLINE static void ThrowNotImplemented()
```

函数 `ThrowNotImplemented`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Runtime/FormatMillis.h

#### `FormatMillis`（类型）

```cpp
class FormatMillis final {
```

毫秒时长文本格式化工具。

#### `FormatMillis::FormatMillis`（方法）

```cpp
FormatMillis()
```

静态类，禁止实例化。

#### `FormatMillis::Format`（方法）

```cpp
static SizeType Format(UInt64 millis, String& output)
```

把毫秒数格式化为 XhYmZs 风格的紧凑文本。

- 参数 `millis`：毫秒数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Runtime/GarbageCollector.h

#### `GC`（类型）

```cpp
class GC final {
```

类型 `GC`：职责与用法见下列公开成员。

#### `GC::GC`（方法）

```cpp
GC()
```

提供 `GC` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GC::Collect`（方法）

```cpp
static void Collect() noexcept
```

请求一次回收。C++ 下没有托管堆，此调用不做任何事。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GC::WaitForPendingFinalizers`（方法）

```cpp
static void WaitForPendingFinalizers() noexcept
```

等待终结器队列清空。C++ 析构是同步的，此调用不做任何事。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GC::SuppressFinalize`（方法）

```cpp
static void SuppressFinalize(const void* /*object*/) noexcept
```

阻止对某对象调用终结器。C++ 没有终结器，此调用不做任何事。

#### `GC::GetGeneration`（方法）

```cpp
static int GetGeneration(const void* /*object*/) noexcept
```

对象的"代数"，恒为 0（没有分代堆）

#### `GC::KeepAlive`（方法）

```cpp
static void KeepAlive(const void* object) noexcept
```

保证对象在调用点之前一直存活（防止优化器提前回收局部对象）

- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GC::GetTotalMemory`（方法）

```cpp
static Int64 GetTotalMemory(bool /*forceFullCollection*/ = true) noexcept
```

当前进程占用（工作集，字节）

#### `GC::GetPeakMemory`（方法）

```cpp
static Int64 GetPeakMemory() noexcept
```

进程峰值工作集（字节）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/Guid.h

#### `Guid`（类型）

```cpp
class Guid final {
```

类型 `Guid`：职责与用法见下列公开成员。

#### `Guid::Guid`（方法）

```cpp
constexpr Guid() noexcept : bytes
```

全零 Guid（对应 Guid.Empty）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::Guid`（方法）

```cpp
explicit Guid(const Byte source[16]) noexcept
```

构造 `Guid`：按参数初始化实例。

- 参数 `source`：输入参数 `source`。
#### `Guid::Guid`（方法）

```cpp
Guid(UInt32 first, UInt16 second, UInt16 third, Byte fourth, Byte fifth, Byte sixth, Byte seventh, Byte eighth, Byte ninth, Byte tenth, Byte eleventh) noexcept
```

构造 `Guid`：按参数初始化实例。

- 参数 `first`：输入参数 `first`。
- 参数 `second`：输入参数 `second`。
- 参数 `third`：输入参数 `third`。
- 参数 `fourth`：输入参数 `fourth`。
- 参数 `fifth`：输入参数 `fifth`。
- 参数 `sixth`：输入参数 `sixth`。
- 参数 `seventh`：输入参数 `seventh`。
- 参数 `eighth`：输入参数 `eighth`。
- 参数 `ninth`：输入参数 `ninth`。
- 参数 `tenth`：输入参数 `tenth`。
- 参数 `eleventh`：输入参数 `eleventh`。
#### `Guid::Guid`（方法）

```cpp
explicit Guid(Collections::Span<const Byte> source, bool bigEndian = false)
```

从 16 字节构造；bigEndian 表示输入是文本顺序（对应 Guid(ReadOnlySpan<byte>, bool)）。

- 参数 `source`：恰好 16 字节的视图。
- 参数 `bigEndian`：true 表示输入为文本顺序，false 为 .NET 混合端序。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::Guid`（方法）

```cpp
explicit Guid(const Byte* source, SizeType length, bool bigEndian = false)
```

从「指针 + 长度」构造，避免为了 16 字节再包一层 Span。

- 参数 `source`：字节起始位置。
- 参数 `length`：字节数，必须为 16。
- 参数 `bigEndian`：true 表示输入为文本顺序。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::NewGuid`（方法）

```cpp
static Guid NewGuid()
```

生成 v4（随机）Guid

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::Empty`（方法）

```cpp
static const Guid& Empty() noexcept
```

提供 `Empty` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::Data`（方法）

```cpp
const Byte* Data() const noexcept
```

提供 `Data` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::GetHashCode`（方法）

```cpp
Int32 GetHashCode() const noexcept
```

对应 Guid.GetHashCode：把混合端序布局的 16 字节按 4 个 32 位字异或。

- 返回：32 位哈希码。
- 说明：与 .NET 一致，此值由 Guid 的全部位决定且不带随机盐；ASL::Hash<Guid> 仍保留更适合哈希表桶分布的 64 位混合算法。
#### `Guid::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Guid::Version`（方法）

```cpp
int Version() const noexcept
```

版本号（v4 返回 4；非 RFC 4122 变体返回 0）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Guid::AssignBytes`（方法）

```cpp
void AssignBytes(const Byte* source, bool bigEndian) noexcept
```

按指定端序写入内部字节。

- 参数 `source`：源对象或源数据。
- 参数 `bigEndian`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Guid::CopyBytes`（方法）

```cpp
void CopyBytes(Byte* destination, bool bigEndian) const noexcept
```

按指定端序导出内部字节。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `bigEndian`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Guid::ToByteArray`（方法）

```cpp
Collections::List<Byte> ToByteArray(bool bigEndian = false) const
```

ToByteArray：bigEndian=false 返回混合端序（对应 .NET 默认）。

- 参数 `bigEndian`：true 返回文本顺序字节。
- 返回：16 字节的列表。
#### `Guid::TryWriteBytes`（方法）

```cpp
bool TryWriteBytes(Collections::Span<Byte> destination) const noexcept
```

TryWriteBytes：缓冲区不足时返回 false 且不写入。

- 参数 `destination`：目标缓冲区。
- 返回：写入成功时为 true。
#### `Guid::TryWriteBytes`（方法）

```cpp
bool TryWriteBytes(Collections::Span<Byte> destination, bool bigEndian, SizeType& bytesWritten) const noexcept
```

TryWriteBytes：支持指定端序并回报写入长度。

- 参数 `destination`：目标缓冲区。
- 参数 `bigEndian`：true 写文本顺序字节。
- 参数 `bytesWritten`：成功时写入的字节数。
- 返回：写入成功时为 true。
#### `Guid::TryWriteBytes`（方法）

```cpp
bool TryWriteBytes(Collections::Span<Byte> destination, bool bigEndian) const noexcept
```

TryWriteBytes：支持指定端序（不回报长度）。

- 参数 `destination`：目标缓冲区。
- 参数 `bigEndian`：true 写文本顺序字节。
- 返回：写入成功时为 true。
#### `Guid::ToString`（方法）

```cpp
String ToString(char format = 'D') const
```

format 取 'D' / 'N' / 'B' / 'P' / 'X'（大小写均可），非法格式抛 FormatException。

- 参数 `format`：目标格式。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Guid::ToString`（方法）

```cpp
String ToString(StringView format) const
```

ToString 的字符串格式重载（对应 Guid.ToString(string)）。

- 参数 `format`：单字符格式串：D/N/B/P/X。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Guid::TryFormat`（方法）

```cpp
bool TryFormat(Collections::Span<char> destination, SizeType& charactersWritten, char format = 'D') const
```

TryFormat：把格式化结果写进调用方给的缓冲区。

- 参数 `destination`：目标字符缓冲区。
- 参数 `charactersWritten`：成功时写入的字符数。
- 参数 `format`：格式符 D/N/B/P/X。
- 返回：缓冲区足够时为 true。
#### `Guid::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Guid& result, bool* roundTrip = nullptr)
```

解析任意一种标准格式；失败返回 false

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 参数 `roundTrip`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Guid::TryParse`（方法）

```cpp
static bool TryParse(const String& text, Guid& result, bool* roundTrip = nullptr)
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 参数 `roundTrip`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Guid::TryParse`（方法）

```cpp
static bool TryParse(const char* text, Guid& result)
```

TryParse 的 C 字符串重载（不构造 String）。

- 参数 `text`：待解析文本。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Guid::TrimView`（方法）

```cpp
static StringView TrimView(StringView text) noexcept
```

去掉视图首尾的 ASCII 空白。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Guid::EqualsIgnoreCase`（方法）

```cpp
static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
```

忽略 ASCII 大小写的序数相等比较。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Guid::Parse`（方法）

```cpp
static Guid Parse(StringView text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::Parse`（方法）

```cpp
static Guid Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::Parse`（方法）

```cpp
static Guid Parse(const char* text)
```

Parse 的 C 字符串重载（不构造 String）。

- 参数 `text`：待解析文本。
- 返回：解析结果。
#### `Guid::ParseExact`（方法）

```cpp
static Guid ParseExact(StringView text, StringView format)
```

按指定格式严格解析（对应 Guid.ParseExact）。

- 参数 `text`：待解析文本。
- 参数 `format`：单字符格式串 D/N/B/P/X。
- 返回：解析结果。
#### `Guid::ParseExact`（方法）

```cpp
static Guid ParseExact(const String& text, const char* format)
```

从输入构造或解析出 `ParseExact` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `format`：目标格式。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::TryParseExact`（方法）

```cpp
static bool TryParseExact(StringView text, StringView format, Guid& result) noexcept
```

按指定格式严格解析；失败时 result 不变。

- 参数 `text`：待解析文本。
- 参数 `format`：单字符格式串 D/N/B/P/X。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Guid::TryParseExact`（方法）

```cpp
static bool TryParseExact(const String& text, const char* format, Guid& result) noexcept
```

尝试完成 `TryParseExact` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `format`：目标格式。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Guid::TryParseExact`（方法）

```cpp
static bool TryParseExact(const char* text, const char* format, Guid& result) noexcept
```

TryParseExact 的 C 字符串重载。

- 参数 `text`：待解析文本。
- 参数 `format`：单字符格式串。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Guid::CompareTo`（方法）

```cpp
int CompareTo(const Guid& other) const noexcept
```

提供 `CompareTo` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::operator`（方法）

```cpp
bool operator==(const Guid& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Guid::operator`（方法）

```cpp
bool operator!=(const Guid& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Guid::operator`（方法）

```cpp
bool operator<(const Guid& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Guid::operator`（方法）

```cpp
bool operator>(const Guid& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::operator`（方法）

```cpp
bool operator<=(const Guid& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Guid::operator`（方法）

```cpp
bool operator>=(const Guid& other) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hash`（类型）

```cpp
struct Hash<Runtime::Guid> {
```

类型 `Hash`：职责与用法见下列公开成员。

#### `Hash::operator`（方法）

```cpp
SizeType operator()(const Runtime::Guid& value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/HexTimestamp.h

#### `HexTimestamp`（类型）

```cpp
class HexTimestamp final {
```

十六进制时间戳格式化工具。

#### `HexTimestamp::HexTimestamp`（方法）

```cpp
HexTimestamp()
```

静态类，禁止实例化。

#### `HexTimestamp::Format`（方法）

```cpp
static SizeType Format(UInt64 epochSeconds, String& output)
```

将 64 位纪元秒数格式化为 16 位定宽小写十六进制。

- 参数 `epochSeconds`：纪元秒数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数，固定为 16。
## ASL/Runtime/InteropServices.h

#### `NativeMemory`（类型）

```cpp
class NativeMemory final {
```

类型 `NativeMemory`：职责与用法见下列公开成员。

#### `NativeMemory::Alloc`（方法）

```cpp
static void* Alloc(SizeType byteCount) noexcept
```

分配（未初始化）；失败返回 nullptr

- 参数 `byteCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::AllocZeroed`（方法）

```cpp
static void* AllocZeroed(SizeType byteCount) noexcept
```

分配并清零

- 参数 `byteCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::AlignedAlloc`（方法）

```cpp
static void* AlignedAlloc(SizeType byteCount, SizeType alignment) noexcept
```

按 alignment 对齐分配（alignment 必须是 2 的幂）

- 参数 `byteCount`：其类型与用途由方法签名决定。
- 参数 `alignment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::AlignedAllocZeroed`（方法）

```cpp
static void* AlignedAllocZeroed(SizeType byteCount, SizeType alignment) noexcept
```

提供 `AlignedAllocZeroed` 相关的功能；具体语义见实现。

- 参数 `byteCount`：其类型与用途由方法签名决定。
- 参数 `alignment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::Free`（方法）

```cpp
static void Free(void* pointer) noexcept
```

提供 `Free` 相关的功能；具体语义见实现。

- 参数 `pointer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::AlignedFree`（方法）

```cpp
static void AlignedFree(void* pointer) noexcept
```

提供 `AlignedFree` 相关的功能；具体语义见实现。

- 参数 `pointer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::Realloc`（方法）

```cpp
static void* Realloc(void* pointer, SizeType byteCount) noexcept
```

重分配；失败时原指针仍然有效（与 realloc 语义一致）

- 参数 `pointer`：其类型与用途由方法签名决定。
- 参数 `byteCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::Clear`（方法）

```cpp
static void Clear(void* destination, SizeType byteCount) noexcept
```

清零（不会被编译器优化掉）

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `byteCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::Fill`（方法）

```cpp
static void Fill(void* destination, SizeType byteCount, Byte value) noexcept
```

填充（按字节）

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `byteCount`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativeMemory::Copy`（方法）

```cpp
static void Copy(void* destination, const void* source, SizeType byteCount) noexcept
```

提供 `Copy` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `byteCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMarshal`（类型）

```cpp
class MemoryMarshal final {
```

类型 `MemoryMarshal`：职责与用法见下列公开成员。

#### `MemoryMarshal::AsBytes`（方法）

```cpp
static Collections::Span<const Byte> AsBytes(Collections::Span<T> source) noexcept
```

函数 `requires`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `!std::is_const_v<T>`。
- 参数 `source`：源对象或源数据。
- 返回：操作结果。
#### `MemoryMarshal::AsBytes`（方法）

```cpp
static Collections::Span<const Byte> AsBytes( const Collections::List<T>& source) noexcept
```

函数 `AsBytes`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 返回：操作结果。
#### `MemoryMarshal::AsWritableBytes`（方法）

```cpp
static Collections::Span<Byte> AsWritableBytes(Collections::Span<T> source) noexcept
```

可写字节视图

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMarshal::Cast`（方法）

```cpp
static Collections::Span<TTo> Cast(Collections::Span<TFrom> source) noexcept
```

重新解释为另一种元素类型（要求字节数能被整除）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMarshal::Read`（方法）

```cpp
static T Read(Collections::Span<const Byte> source) noexcept
```

从字节视图读出一个 T（按值返回，避免对齐问题）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMarshal::TryRead`（方法）

```cpp
static bool TryRead(Collections::Span<const Byte> source, T& value) noexcept
```

尝试完成 `TryRead` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `source`：源对象或源数据。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `MemoryMarshal::Write`（方法）

```cpp
static bool Write(Collections::Span<Byte> destination, const T& value) noexcept
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMarshal::GetReference`（方法）

```cpp
static T& GetReference(Collections::Span<T> source) noexcept
```

取第一个元素的引用（.NET 里这是创建托管引用的唯一途径）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMarshal::GetReference`（方法）

```cpp
static const T& GetReference(Collections::Span<const T> source) noexcept
```

获取 `GetReference` 对应的值；只读，不改变对象状态。

- 参数 `source`：源对象或源数据。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `MemoryMarshal::GetReference`（方法）

```cpp
static const T& GetReference(const Collections::List<T>& source) noexcept
```

取只读引用

- 参数 `source`：源对象或源数据。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `MemoryMarshal::IsReferenceOrContainsReferences`（方法）

```cpp
static constexpr bool IsReferenceOrContainsReferences() noexcept
```

是否为"只含引用"的类型（用于判断能否直接按字节拷贝）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Marshal`（类型）

```cpp
class Marshal final {
```

类型 `Marshal`：职责与用法见下列公开成员。

#### `Marshal::SizeOf`（方法）

```cpp
static Int32 SizeOf() noexcept
```

返回 `SizeOf` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Marshal::SizeOf`（方法）

```cpp
static Int32 SizeOf(const void* /*structure*/) noexcept
```

函数 `SizeOf`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const void* structure`。
- 返回：操作结果。
#### `Marshal::AllocHGlobal`（方法）

```cpp
static void* AllocHGlobal(SizeType byteCount)
```

分配非托管内存（失败抛 OutOfMemory）

- 参数 `byteCount`：其类型与用途由方法签名决定。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Marshal::FreeHGlobal`（方法）

```cpp
static void FreeHGlobal(void* pointer) noexcept
```

提供 `FreeHGlobal` 相关的功能；具体语义见实现。

- 参数 `pointer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::Copy`（方法）

```cpp
static void Copy(const void* source, Int64 destination, Int64 length) noexcept
```

提供 `Copy` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::PtrToStringAnsi`（方法）

```cpp
static String PtrToStringAnsi(const char* source)
```

ANSI（本库统一按 UTF-8 处理，Windows 上不额外转码）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::PtrToStringUTF8`（方法）

```cpp
static String PtrToStringUTF8(const char* source)
```

提供 `PtrToStringUTF8` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::PtrToStringUni`（方法）

```cpp
static String PtrToStringUni(const char16_t* source, Int32 length = -1)
```

从 UTF-16（宽字符）指针生成 String

- 参数 `source`：源对象或源数据。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::StringToHGlobalAnsi`（方法）

```cpp
static void* StringToHGlobalAnsi(const String& value)
```

分配一块非托管内存并写入 UTF-8 字节（含结尾 NUL）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::StringToHGlobalUTF8`（方法）

```cpp
static void* StringToHGlobalUTF8(const String& value)
```

提供 `StringToHGlobalUTF8` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::ReadByte`（方法）

```cpp
static Byte ReadByte(IntPtr address, Int32 offset = 0) noexcept
```

执行 `ReadByte` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::WriteByte`（方法）

```cpp
static void WriteByte(IntPtr address, Byte value, Int32 offset = 0) noexcept
```

执行 `WriteByte` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::ReadInt16`（方法）

```cpp
static Int16 ReadInt16(IntPtr address, Int32 offset = 0) noexcept
```

执行 `ReadInt16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::WriteInt16`（方法）

```cpp
static void WriteInt16(IntPtr address, Int16 value, Int32 offset = 0) noexcept
```

执行 `WriteInt16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::ReadInt32`（方法）

```cpp
static Int32 ReadInt32(IntPtr address, Int32 offset = 0) noexcept
```

执行 `ReadInt32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::WriteInt32`（方法）

```cpp
static void WriteInt32(IntPtr address, Int32 value, Int32 offset = 0) noexcept
```

执行 `WriteInt32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::ReadInt64`（方法）

```cpp
static Int64 ReadInt64(IntPtr address, Int32 offset = 0) noexcept
```

执行 `ReadInt64` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::WriteInt64`（方法）

```cpp
static void WriteInt64(IntPtr address, Int64 value, Int32 offset = 0) noexcept
```

执行 `WriteInt64` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::ReadIntPtr`（方法）

```cpp
static IntPtr ReadIntPtr(IntPtr address, Int32 offset = 0) noexcept
```

执行 `ReadIntPtr` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Marshal::GetLastSystemError`（方法）

```cpp
static Int32 GetLastSystemError() noexcept
```

获取 `GetLastSystemError` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Marshal::SetLastSystemError`（方法）

```cpp
static void SetLastSystemError(Int32 error) noexcept
```

设置 `SetLastSystemError` 对应的值；校验与副作用见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/Lazy.h

#### `LazyThreadSafetyMode`（类型）

```cpp
enum class LazyThreadSafetyMode : UInt8 {
```

与 System.Threading.LazyThreadSafetyMode 对应

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `PublicationOnly`（枚举值）

```cpp
PublicationOnly = 1
```

枚举值 `PublicationOnly`。

#### `ExecutionAndPublication`（枚举值）

```cpp
ExecutionAndPublication = 2
```

枚举值 `ExecutionAndPublication`。

#### `Lazy`（类型）

```cpp
class Lazy {
```

类型 `Lazy`：职责与用法见下列公开成员。

#### `Lazy::Lazy`（方法）

```cpp
Lazy() : factory([]() { return T(); }) , mode(LazyThreadSafetyMode::ExecutionAndPublication) , created(false) , faulted(false) , value(nullptr) , failure(nullptr)
```

用 T 的默认构造函数（对应 Lazy()）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lazy::Lazy`（方法）

```cpp
explicit Lazy(LazyThreadSafetyMode safetyMode) : factory([]() { return T(); }) , mode(safetyMode) , created(false) , faulted(false) , value(nullptr) , failure(nullptr)
```

提供 `Lazy` 相关的功能；具体语义见实现。

- 参数 `safetyMode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lazy::Lazy`（方法）

```cpp
explicit Lazy(Delegate<T()> valueFactory, LazyThreadSafetyMode safetyMode = LazyThreadSafetyMode::ExecutionAndPublication) : factory(std::move(valueFactory)) , mode(safetyMode) , created(false) , faulted(false) , value(nullptr) , failure(nullptr)
```

构造 `Lazy`：按参数初始化实例。

- 参数 `valueFactory`：输入参数 `valueFactory`。
- 参数 `safetyMode`：输入参数 `safetyMode`。
#### `Lazy::~Lazy`（方法）

```cpp
~Lazy()
```

提供 `~Lazy` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lazy::Lazy`（方法）

```cpp
Lazy(const Lazy&)
```

构造 `Lazy`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Lazy&`。
#### `Lazy::operator`（方法）

```cpp
Lazy& operator=(const Lazy&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Lazy::Lazy`（方法）

```cpp
Lazy(Lazy&& other) noexcept : factory(std::move(other.factory)) , mode(other.mode) , created(other.created) , faulted(other.faulted) , value(other.value) , failure(other.failure)
```

提供 `Lazy` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lazy::operator`（方法）

```cpp
Lazy& operator=(Lazy&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Lazy::Value`（方法）

```cpp
T& Value() const
```

对应 Lazy<T>.Value：首次访问时求值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lazy::IsValueCreated`（方法）

```cpp
bool IsValueCreated() const noexcept
```

对应 Lazy<T>.IsValueCreated

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lazy::T`（方法）

```cpp
const Delegate<T()>& ValueFactory() const noexcept
```

对应 Lazy<T>.ValueFactory（只读观察，返回空 function 表示用的是默认构造）

#### `Lazy::Mode`（方法）

```cpp
LazyThreadSafetyMode Mode() const noexcept
```

提供 `Mode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Lazy::operator`（方法）

```cpp
T& operator*() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Lazy::operator`（方法）

```cpp
T* operator->() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Lazy::bool`（方法）

```cpp
explicit operator bool() const
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/LeapYearCheck.h

#### `LeapYearCheck`（类型）

```cpp
class LeapYearCheck final {
```

闰年与月份天数工具。

#### `LeapYearCheck::LeapYearCheck`（方法）

```cpp
LeapYearCheck()
```

静态类，禁止实例化。

#### `LeapYearCheck::IsLeap`（方法）

```cpp
static bool IsLeap(UInt32 year)
```

判断给定年份是否为公历闰年。

- 参数 `year`：年份。
- 返回：闰年返回 true。
#### `LeapYearCheck::DaysInMonth`（方法）

```cpp
static UInt32 DaysInMonth(UInt32 year, UInt32 month)
```

返回给定年月的天数。

- 参数 `year`：年份。
- 参数 `month`：月份（1-12）。
- 返回：天数；月份非法返回 0。
## ASL/Runtime/MillisFormat.h

#### `MillisFormat`（类型）

```cpp
class MillisFormat final {
```

毫秒时长格式。

#### `MillisFormat::MillisFormat`（方法）

```cpp
MillisFormat()
```

静态类，禁止实例化。

#### `MillisFormat::Format`（方法）

```cpp
static String Format(UInt64 value) noexcept
```

把数值格式化为以 ms 结尾的时长文本。

- 参数 `value`：数值。
- 返回：时长文本。
#### `MillisFormat::Parse`（方法）

```cpp
static UInt64 Parse(StringView text) noexcept
```

解析以 ms 结尾的时长文本；非法返回 0。

- 参数 `text`：输入文本。
- 返回：解析数值。
#### `MillisFormat::ToMillis`（方法）

```cpp
static UInt64 ToMillis(UInt64 value) noexcept
```

把本单位的数值换算为毫秒。

- 参数 `value`：本单位的数值。
- 返回：毫秒数。
#### `MillisFormat::TryUnit`（方法）

```cpp
static bool TryUnit(StringView text) noexcept
```

判定文本是否以本单位后缀结尾。

- 参数 `text`：输入文本。
- 返回：后缀匹配返回 true。
## ASL/Runtime/ModuleHost.h

#### `ModuleHost`（类型）

```cpp
class ModuleHost final {
```

模块生命周期宿主。

#### `ModuleHost::Hook`（别名）

```cpp
using Hook = std::function<bool()>
```

生命周期钩子；返回 false 表示初始化失败。

#### `ModuleHost::ModuleState`（类型）

```cpp
enum class ModuleState : Int32 {
```

模块状态。

#### `ModuleHost::Registered`（枚举值）

```cpp
Registered = 0
```

已注册未初始化。

#### `ModuleHost::Initialized`（枚举值）

```cpp
Initialized = 1
```

已初始化。

#### `ModuleHost::Started`（枚举值）

```cpp
Started = 2
```

已启动。

#### `ModuleHost::Stopped`（枚举值）

```cpp
Stopped = 3
```

已停止。

#### `ModuleHost::Failed`（枚举值）

```cpp
Failed = 4
```

初始化失败。

#### `ModuleHost::Missing`（枚举值）

```cpp
Missing = 5
```

模块不存在。

#### `ModuleHost::LogEntry`（类型）

```cpp
struct LogEntry {
```

一条生命周期日志。

#### `ModuleHost::LogEntry::Kind`（字段）

```cpp
Int32 Kind
```

1=初始化 2=启动 3=停止 4=失败。

#### `ModuleHost::LogEntry::Module`（字段）

```cpp
Int32 Module = -1
```

模块注册序号。

#### `ModuleHost::ModuleHost`（方法）

```cpp
ModuleHost()
```

构造 `ModuleHost`：按参数初始化实例。

#### `ModuleHost::ModuleHost`（方法）

```cpp
ModuleHost(const ModuleHost&)
```

构造 `ModuleHost`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ModuleHost&`。
#### `ModuleHost::operator`（方法）

```cpp
ModuleHost& operator=(const ModuleHost&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ModuleHost&`。
- 返回：操作结果。
#### `ModuleHost::ModuleHost`（方法）

```cpp
ModuleHost(ModuleHost&&)
```

构造 `ModuleHost`：按参数初始化实例。

- 参数 `arg1`：输入参数 `ModuleHost&&`。
#### `ModuleHost::operator`（方法）

```cpp
ModuleHost& operator=(ModuleHost&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `ModuleHost&&`。
- 返回：操作结果。
#### `ModuleHost::RegisterModule`（方法）

```cpp
bool RegisterModule(StringView name, Int32 dependency1, Int32 dependency2, Hook initialize, Hook start, Hook stop)
```

注册模块；名字重复或依赖下标无效返回 false。

#### `ModuleHost::Initialize`（方法）

```cpp
bool Initialize(Int32 failIndex = -1)
```

按依赖顺序初始化；failIndex 仅用于测试注入失败。

#### `ModuleHost::Start`（方法）

```cpp
bool Start()
```

按依赖顺序启动；未成功初始化返回 false。

#### `ModuleHost::Stop`（方法）

```cpp
bool Stop()
```

按拓扑序逆序停止。

#### `ModuleHost::Clear`（方法）

```cpp
void Clear() noexcept
```

清空模块、日志与拓扑序。

#### `ModuleHost::ModuleCount`（方法）

```cpp
SizeType ModuleCount() const noexcept
```

模块数。

#### `ModuleHost::LogCount`（方法）

```cpp
SizeType LogCount() const noexcept
```

日志条数。

#### `ModuleHost::LogAt`（方法）

```cpp
LogEntry LogAt(SizeType index) const noexcept
```

读取一条日志（越界返回 Kind=0, Module=-1）。

#### `ModuleHost::StateOf`（方法）

```cpp
ModuleState StateOf(StringView name) const
```

查询模块状态。

## ASL/Runtime/Nullable.h

#### `Nullable`（别名）

```cpp
using Nullable = Optional<T>
```

.NET 风格别名：与 Optional 完全等价

#### `NullableString`（类型）

```cpp
class NullableString {
```

空引用语义的封装：比 Optional<String> 多一层"空串也算缺省"的判断

#### `NullableString::NullableString`（方法）

```cpp
NullableString() noexcept : present(false)
```

提供 `NullableString` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NullableString::NullableString`（方法）

```cpp
NullableString(const String& text) : value(text) , present(true)
```

提供 `NullableString` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NullableString::NullableString`（方法）

```cpp
explicit NullableString(const char* text) : value(text != nullptr ? String(text) : String()) , present(text != nullptr)
```

提供 `NullableString` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NullableString::HasValue`（方法）

```cpp
bool HasValue() const noexcept
```

判断当前对象是否具有 `HasValue` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NullableString::Value`（方法）

```cpp
const String& Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NullableString::ValueOr`（方法）

```cpp
String ValueOr(const String& fallback) const
```

提供 `ValueOr` 相关的功能；具体语义见实现。

- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NullableString::HasContent`（方法）

```cpp
bool HasContent() const noexcept
```

有值且非空串

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NullableString::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NullableString::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/Object.h

#### `Object`（类型）

```cpp
class Object {
```

类型 `Object`：职责与用法见下列公开成员。

#### `Object::Object`（方法）

```cpp
Object()
```

提供 `Object` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Object::Object`（方法）

```cpp
Object(const Object&)
```

构造 `Object`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Object&`。
#### `Object::Object`（方法）

```cpp
Object(Object&&) noexcept
```

构造 `Object`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Object&&`。
#### `Object::operator`（方法）

```cpp
Object& operator=(const Object&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Object::operator`（方法）

```cpp
Object& operator=(Object&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Object::~Object`（方法）

```cpp
virtual ~Object()
```

虚析构：通过 Object* 删除派生对象时行为正确

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Object::ToString`（方法）

```cpp
virtual String ToString() const
```

调试用文本；默认返回类型名

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Object::GetTypeName`（方法）

```cpp
virtual const char* GetTypeName() const noexcept
```

运行时类型名（依赖 RTTI；关闭 RTTI 的构建请自行覆盖）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Object::Equals`（方法）

```cpp
virtual bool Equals(const Object& other) const noexcept
```

默认按地址比较（与 .NET 的引用相等一致）

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Object::GetHashCode`（方法）

```cpp
virtual SizeType GetHashCode() const noexcept
```

默认哈希取地址

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/OperatingSystem.h

#### `OSPlatform`（类型）

```cpp
class OSPlatform {
```

类型 `OSPlatform`：职责与用法见下列公开成员。

#### `OSPlatform::OSPlatform`（方法）

```cpp
constexpr OSPlatform() noexcept : name("")
```

提供 `OSPlatform` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OSPlatform::Create`（方法）

```cpp
static constexpr OSPlatform Create(const char* platformName) noexcept
```

对应 OSPlatform.Create(string)

- 参数 `platformName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OSPlatform::Windows`（方法）

```cpp
static constexpr OSPlatform Windows() noexcept
```

提供 `Windows` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OSPlatform::Linux`（方法）

```cpp
static constexpr OSPlatform Linux() noexcept
```

提供 `Linux` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OSPlatform::OSX`（方法）

```cpp
static constexpr OSPlatform OSX() noexcept
```

提供 `OSX` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OSPlatform::FreeBSD`（方法）

```cpp
static constexpr OSPlatform FreeBSD() noexcept
```

提供 `FreeBSD` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OSPlatform::Name`（方法）

```cpp
const char* Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OSPlatform::Equals`（方法）

```cpp
bool Equals(const OSPlatform& other) const noexcept
```

平台名按忽略大小写比较（.NET 的 OSPlatform 也是这个口径）

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `OSPlatform::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `OSPlatform::operator`（方法）

```cpp
bool operator==(const OSPlatform& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `OSPlatform::operator`（方法）

```cpp
bool operator!=(const OSPlatform& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `OperatingSystem`（类型）

```cpp
class OperatingSystem {
```

类型 `OperatingSystem`：职责与用法见下列公开成员。

#### `OperatingSystem::IsWindows`（方法）

```cpp
static constexpr bool IsWindows() noexcept
```

判断 `IsWindows` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsWindows7`（方法）

```cpp
static constexpr bool IsWindows7() noexcept
```

判断 `IsWindows7` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsWindows10`（方法）

```cpp
static constexpr bool IsWindows10() noexcept
```

判断 `IsWindows10` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsLinux`（方法）

```cpp
static constexpr bool IsLinux() noexcept
```

判断 `IsLinux` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsMacOS`（方法）

```cpp
static constexpr bool IsMacOS() noexcept
```

判断 `IsMacOS` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsFreeBSD`（方法）

```cpp
static constexpr bool IsFreeBSD() noexcept
```

判断 `IsFreeBSD` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsAndroid`（方法）

```cpp
static constexpr bool IsAndroid() noexcept
```

判断 `IsAndroid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsIOS`（方法）

```cpp
static constexpr bool IsIOS() noexcept
```

判断 `IsIOS` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsBrowser`（方法）

```cpp
static constexpr bool IsBrowser() noexcept
```

是否运行在浏览器（WASM）里 —— 桌面端恒为 false，与 .NET 一致

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsOSPlatform`（方法）

```cpp
static bool IsOSPlatform(const OSPlatform& platform) noexcept
```

对应 OperatingSystem.IsOSPlatform(OSPlatform)

- 参数 `platform`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `OperatingSystem::IsOSPlatform`（方法）

```cpp
static bool IsOSPlatform(const char* platform) noexcept
```

对应 OperatingSystem.IsOSPlatform(string)

- 参数 `platform`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Runtime/ParsedArgsLite.h

#### `ParsedArgsLite`（类型）

```cpp
class ParsedArgsLite final {
```

轻量命令行参数解析工具内核。

#### `ParsedArgsLite::ParsedArgsLite`（方法）

```cpp
ParsedArgsLite()
```

静态类，禁止实例化。

#### `ParsedArgsLite::StartsWithOption`（方法）

```cpp
static bool StartsWithOption(StringView arg, StringView option) noexcept
```

判断参数是否匹配 --name 或 --name= 形式。

- 参数 `arg`：命令行参数。
- 参数 `option`：选项名（不含前导 --）。
- 返回：匹配返回 true。
#### `ParsedArgsLite::OptionValue`（方法）

```cpp
static bool OptionValue(StringView arg, StringView option, StringView& value) noexcept
```

提取 --name=value 中的值。

- 参数 `arg`：命令行参数。
- 参数 `option`：选项名。
- 参数 `value`：输出值视图。
- 返回：存在等号形式返回 true。
#### `ParsedArgsLite::SplitArgs`（方法）

```cpp
static SizeType SplitArgs(StringView line, String* output, SizeType capacity)
```

按空白拆分命令行文本并支持双引号。

- 参数 `line`：输入文本。
- 参数 `output`：输出参数数组。
- 参数 `capacity`：容量。
- 返回：参数数量，容量不足或引号未闭合返回 0。
## ASL/Runtime/Random.h

#### `Random`（类型）

```cpp
class Random {
```

类型 `Random`：职责与用法见下列公开成员。

#### `Random::Random`（方法）

```cpp
Random() noexcept : generator(MixSeed())
```

用时间与栈地址混合出种子：不同线程/进程不会拿到同一序列

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Random`（方法）

```cpp
explicit Random(Int64 seed) noexcept : generator(static_cast<UInt64>(seed))
```

提供 `Random` 相关的功能；具体语义见实现。

- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Random`（方法）

```cpp
Random(const Random&)
```

构造 `Random`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Random&`。
#### `Random::operator`（方法）

```cpp
Random& operator=(const Random&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Random::Shared`（方法）

```cpp
static Random& Shared() noexcept
```

对应 Random.Shared（.NET 6+）：线程局部的共享实例

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::GetItems`（方法）

```cpp
Collections::List<T> GetItems(const Collections::List<T>& source, SizeType count)
```

对应 Random.GetItems：有放回地均匀抽取 count 项（.NET 口径）

- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::GetItems`（方法）

```cpp
Collections::List<T> GetItems(Collections::Span<const T> choices, SizeType count)
```

对应 Random.GetItems(ReadOnlySpan<T>, int)：有放回抽样。

- 参数 `choices`：候选集合视图。
- 参数 `count`：抽取次数。
- 返回：抽样结果。
#### `Random::GetItems`（方法）

```cpp
void GetItems(Collections::Span<const T> choices, Collections::Span<T> destination)
```

对应 Random.GetItems(ReadOnlySpan<T>, Span<T>)：写入调用方缓冲区。

- 参数 `choices`：候选集合视图。
- 参数 `destination`：目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Shuffle`（方法）

```cpp
void Shuffle(Collections::List<T>& items)
```

对应 Random.Shuffle：原地洗牌

- 参数 `items`：元素序列。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Shuffle`（方法）

```cpp
void Shuffle(Collections::Span<T> items)
```

对应 Random.Shuffle(Span<T>)：原地洗牌，零分配。

- 参数 `items`：待洗牌的视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::MixSeed`（方法）

```cpp
static UInt64 MixSeed() noexcept
```

提供 `MixSeed` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Next`（方法）

```cpp
Int32 Next()
```

[0, Int32.MaxValue)

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Next`（方法）

```cpp
Int32 Next(Int32 maxValue)
```

[0, maxValue)；maxValue <= 0 抛 ArgumentOutOfRangeException

- 参数 `maxValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Next`（方法）

```cpp
Int32 Next(Int32 minValue, Int32 maxValue)
```

[minValue, maxValue)；区间非法抛 ArgumentOutOfRangeException

- 参数 `minValue`：其类型与用途由方法签名决定。
- 参数 `maxValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextInt64`（方法）

```cpp
Int64 NextInt64()
```

提供 `NextInt64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextInt64`（方法）

```cpp
Int64 NextInt64(Int64 maxValue)
```

提供 `NextInt64` 相关的功能；具体语义见实现。

- 参数 `maxValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextInt64`（方法）

```cpp
Int64 NextInt64(Int64 minValue, Int64 maxValue)
```

提供 `NextInt64` 相关的功能；具体语义见实现。

- 参数 `minValue`：其类型与用途由方法签名决定。
- 参数 `maxValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextDouble`（方法）

```cpp
double NextDouble()
```

[0.0, 1.0)

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextSingle`（方法）

```cpp
float NextSingle()
```

[0.0, 1.0)

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::Sample`（方法）

```cpp
double Sample() noexcept
```

[0.0, 1.0)

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextGaussian`（方法）

```cpp
double NextGaussian(double mean = 0.0, double standardDeviation = 1.0)
```

正态分布（Box–Muller），常用来造测试数据

- 参数 `mean`：其类型与用途由方法签名决定。
- 参数 `standardDeviation`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextBytes`（方法）

```cpp
void NextBytes(void* destination, SizeType length) noexcept
```

提供 `NextBytes` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextBytes`（方法）

```cpp
void NextBytes(Collections::Span<Byte> destination) noexcept
```

对应 Random.NextBytes(Span<byte>)：零分配填充字节视图。

- 参数 `destination`：目标字节视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Random::NextBytes`（方法）

```cpp
void NextBytes(Collections::List<Byte>& buffer)
```

提供 `NextBytes` 相关的功能；具体语义见实现。

- 参数 `buffer`：目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/RangeListParse.h

#### `RangeListParse`（类型）

```cpp
class RangeListParse final {
```

整数区间列表解析工具。

#### `RangeListParse::RangeListParse`（方法）

```cpp
RangeListParse()
```

静态类，禁止实例化。

#### `RangeListParse::Range`（类型）

```cpp
struct Range {
```

闭区间片段。

#### `RangeListParse::Range::Start`（字段）

```cpp
Int32 Start
```

区间起点。

#### `RangeListParse::Range::End`（字段）

```cpp
Int32 End
```

区间终点。

#### `RangeListParse::Parse`（方法）

```cpp
static bool Parse(StringView text, Range* ranges, SizeType capacity, SizeType& count) noexcept
```

解析逗号分隔的整数或区间列表。

- 参数 `text`：输入文本，如 1-5,8,10-12。
- 参数 `ranges`：输出数组。
- 参数 `capacity`：数组容量。
- 参数 `count`：输出元素个数。
- 返回：全部合法且未溢出返回 true。
#### `RangeListParse::Format`（方法）

```cpp
static SizeType Format(const Range* ranges, SizeType count, String& output)
```

把区间列表格式化为文本。

- 参数 `ranges`：区间数组。
- 参数 `count`：区间数量。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `RangeListParse::Contains`（方法）

```cpp
static bool Contains(const Range* ranges, SizeType count, Int32 value) noexcept
```

判断值是否落在任一区间内。

- 参数 `ranges`：区间数组。
- 参数 `count`：区间数量。
- 参数 `value`：目标值。
- 返回：命中返回 true。
#### `RangeListParse::TotalCount`（方法）

```cpp
static UInt64 TotalCount(const Range* ranges, SizeType count) noexcept
```

统计区间覆盖的整数总数。

- 参数 `ranges`：区间数组。
- 参数 `count`：区间数量。
- 返回：元素总数。
## ASL/Runtime/RetryPolicyLite.h

#### `RetryPolicyLite`（类型）

```cpp
class RetryPolicyLite final {
```

有限次重试策略轻量工具内核。

#### `RetryPolicyLite::RetryPolicyLite`（方法）

```cpp
RetryPolicyLite()
```

静态类，禁止实例化。

#### `RetryPolicyLite::ShouldRetry`（方法）

```cpp
static bool ShouldRetry(UInt32 attempt, UInt32 maxAttempts) noexcept
```

判断是否允许下一次重试。

- 参数 `attempt`：已尝试次数（从 0 开始）。
- 参数 `maxAttempts`：最大尝试次数。
- 返回：可重试返回 true。
#### `RetryPolicyLite::BackoffMillis`（方法）

```cpp
static UInt32 BackoffMillis(UInt32 attempt, UInt32 base, UInt32 cap) noexcept
```

按指数退避计算本次等待毫秒数。

- 参数 `attempt`：已失败次数。
- 参数 `base`：基准毫秒。
- 参数 `cap`：上限毫秒。
- 返回：等待毫秒数。
#### `RetryPolicyLite::JitteredBackoff`（方法）

```cpp
static UInt32 JitteredBackoff(UInt32 attempt, UInt32 base, UInt32 cap, UInt32 salt) noexcept
```

在指数退避上叠加确定性抖动（不超出上限）。

- 参数 `attempt`：已失败次数。
- 参数 `base`：基准毫秒。
- 参数 `cap`：上限毫秒。
- 参数 `salt`：扰动盐。
- 返回：等待毫秒数。
## ASL/Runtime/Runtime.h

#### `DottedVersion`（类型）

```cpp
class DottedVersion final {
```

点分数字版本（如 1.2.10）的解析与比较。

#### `DottedVersion::DottedVersion`（方法）

```cpp
DottedVersion()
```

静态类，禁止实例化。

#### `DottedVersion::Parse`（方法）

```cpp
static bool Parse(StringView text, Collections::List<UInt32>& parts)
```

解析为无符号整数段列表。

- 参数 `text`：版本文本，每段为非空十进制数字。
- 参数 `parts`：输出段列表（先清空）。
- 返回：格式合法且每段不超过 UInt32 最大值返回 true。
#### `DottedVersion::TryCompare`（方法）

```cpp
static bool TryCompare(StringView left, StringView right, int& result)
```

解析并比较两个版本号。

- 参数 `left`：左版本文本。
- 参数 `right`：右版本文本。
- 参数 `result`：输出：-1/0/1 表示小于/等于/大于。
- 返回：两侧均合法返回 true；否则 result 置 0 并返回 false。
#### `DottedVersion::Compare`（方法）

```cpp
static int Compare(StringView left, StringView right)
```

比较两个版本号（任一非法时返回 0）。

- 参数 `left`：左版本文本。
- 参数 `right`：右版本文本。
- 返回：-1/0/1；非法输入返回 0。
#### `GuidText`（类型）

```cpp
class GuidText final {
```

16 字节 GUID 与文本互转工具。

#### `GuidText::GuidText`（方法）

```cpp
GuidText()
```

静态类，禁止实例化。

#### `GuidText::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt8* output) noexcept
```

解析 GUID 文本为 16 字节。

- 参数 `text`：32 位十六进制文本，可带标准连字符与首尾花括号。
- 参数 `output`：长度至少 16 的字节数组，失败不修改。
- 返回：合法返回 true；长度、连字符或十六进制非法返回 false。
#### `GuidText::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判断文本是否为合法 GUID。

- 参数 `text`：GUID 文本。
- 返回：合法返回 true。
#### `GuidText::Format`（方法）

```cpp
static SizeType Format(const UInt8* bytes, bool uppercase, bool withHyphens, String& output)
```

把 16 字节格式化为 GUID 文本。

- 参数 `bytes`：16 字节 GUID。
- 参数 `uppercase`：是否输出大写十六进制。
- 参数 `withHyphens`：是否按 8-4-4-4-12 插入连字符。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数（36 或 32）；空指针返回 0。
#### `IdDecode`（类型）

```cpp
class IdDecode final {
```

Snowflake 风格 63 位 ID 的打包与拆解工具。

#### `IdDecode::IdDecode`（方法）

```cpp
IdDecode()
```

静态类，禁止实例化。

#### `IdDecode::Pack`（方法）

```cpp
static bool Pack(UInt64 timestamp, UInt32 worker, UInt32 sequence, UInt64& id) noexcept
```

按 41/10/12 位布局打包 ID。

- 参数 `timestamp`：毫秒时间戳（41 位）。
- 参数 `worker`：工作节点号（10 位）。
- 参数 `sequence`：同毫秒序号（12 位）。
- 参数 `id`：成功时写入 63 位 ID。
- 返回：字段均不越界返回 true；否则返回 false 且不改输出。
#### `IdDecode::Decode`（方法）

```cpp
static void Decode(UInt64 id, UInt64& timestamp, UInt32& worker, UInt32& sequence) noexcept
```

拆解 ID 的时间戳、工作节点与序号。

- 参数 `id`：63 位 ID。
- 参数 `timestamp`：成功时写入时间戳。
- 参数 `worker`：成功时写入工作节点号。
- 参数 `sequence`：成功时写入序号。
#### `IdDecode::Timestamp`（方法）

```cpp
static UInt64 Timestamp(UInt64 id) noexcept
```

提取 ID 中的毫秒时间戳。

- 参数 `id`：63 位 ID。
- 返回：41 位时间戳。
#### `IdDecode::WithSequence`（方法）

```cpp
static bool WithSequence(UInt64 id, UInt32 sequence, UInt64& result) noexcept
```

替换 ID 中的序号字段（保留时间戳与节点）。

- 参数 `id`：原始 ID。
- 参数 `sequence`：新序号（12 位）。
- 参数 `result`：成功时写入新 ID。
- 返回：序号合法返回 true。
#### `IdDecode::IsValid`（方法）

```cpp
static bool IsValid(UInt64 id) noexcept
```

判断 ID 是否携带非零时间戳且不含符号位。

- 参数 `id`：待检查 ID。
- 返回：时间戳非零且最高位为 0 返回 true。
#### `LockFreeRing`（类型）

```cpp
class LockFreeRing final {
```

单生产者单消费者 UInt64 无锁环形队列。

#### `LockFreeRing::LockFreeRing`（方法）

```cpp
LockFreeRing() noexcept
```

构造未绑定的空队列。

#### `LockFreeRing::Bind`（方法）

```cpp
bool Bind(UInt64* storage, SizeType capacity) noexcept
```

绑定外部数组并重置游标（须在无并发访问时调用）。

- 参数 `storage`：UInt64 数组。
- 参数 `capacity`：容量，必须大于 0。
- 返回：参数合法返回 true。
#### `LockFreeRing::Size`（方法）

```cpp
SizeType Size() const noexcept
```

当前已入队但未出队的数量（并发下为近似值）。

- 返回：约为 tail-head 的元素数。
#### `LockFreeRing::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

队列容量。

- 返回：绑定容量；未绑定为 0。
#### `LockFreeRing::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

只读快照判断是否为空（并发下为近似值）。

- 返回：快照为空返回 true。
#### `LockFreeRing::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

只读快照判断是否已满（并发下为近似值）。

- 返回：快照已满或未绑定返回 true。
#### `LockFreeRing::TryPush`（方法）

```cpp
bool TryPush(UInt64 value) noexcept
```

生产者尝试入队一个值。

- 参数 `value`：待入队值。
- 返回：未满返回 true；已满或未绑定返回 false。
#### `LockFreeRing::TryPop`（方法）

```cpp
bool TryPop(UInt64& value) noexcept
```

消费者尝试出队一个值。

- 参数 `value`：成功时写入出队值。
- 返回：非空返回 true；空队列或未绑定返回 false。
#### `LockFreeRing::Reset`（方法）

```cpp
void Reset() noexcept
```

无并发访问时重置游标。

#### `IdHash`（类型）

```cpp
class IdHash final {
```

顺序 ID 的打散与桶分配。

- 说明：自增 ID 的低位规律性强，直接取模会严重偏斜； 先做一次乘法混合再取模，可让连续 ID 均匀落到各个桶。
#### `IdHash::IdHash`（方法）

```cpp
IdHash()
```

静态类，禁止实例化。

#### `IdHash::Hash`（方法）

```cpp
static UInt64 Hash(UInt64 id) noexcept
```

混合单个 ID。

- 参数 `id`：输入 ID。
- 返回：混合后的值。
#### `IdHash::Bucket`（方法）

```cpp
static SizeType Bucket(UInt64 id, SizeType bucketCount) noexcept
```

映射到桶下标。

- 参数 `id`：输入 ID。
- 参数 `bucketCount`：桶数。
- 返回：桶下标；桶数为 0 返回 0。
#### `IdHash::Sequence`（方法）

```cpp
static SizeType Sequence(UInt64 seed, SizeType count, UInt64* output) noexcept
```

生成连续的伪随机序列（同一种子可复现）。

- 参数 `seed`：种子。
- 参数 `count`：个数。
- 参数 `output`：输出数组。
- 返回：写入个数。
#### `IdHash::Fold`（方法）

```cpp
static UInt32 Fold(UInt64 id) noexcept
```

把 64 位 ID 折成 32 位（保持低位分布）。

- 参数 `id`：输入 ID。
- 返回：32 位值。
## ASL/Runtime/RuntimeBitsPerfKernels.h

#### `RuntimeBitsPerfKernels`（类型）

```cpp
class RuntimeBitsPerfKernels final {
```

运行时位段与哈希内核。

#### `RuntimeBitsPerfKernels::RuntimeBitsPerfKernels`（方法）

```cpp
RuntimeBitsPerfKernels()
```

静态类，禁止实例化。

#### `RuntimeBitsPerfKernels::RuntimeBitsPerfKernelsTrailingZeros64`（方法）

```cpp
static int RuntimeBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `RuntimeBitsPerfKernels::RuntimeBitsPerfKernelsPopCountWords`（方法）

```cpp
static SizeType RuntimeBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `RuntimeBitsPerfKernels::RuntimeBitsPerfKernelsHash64`（方法）

```cpp
static UInt64 RuntimeBitsPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Runtime/RuntimeInformation.h

#### `Architecture`（类型）

```cpp
enum class Architecture : UInt8 {
```

对应 System.Runtime.InteropServices.Architecture

#### `X86`（枚举值）

```cpp
X86         = 0
```

枚举值 `X86`。

#### `X64`（枚举值）

```cpp
X64         = 1
```

枚举值 `X64`。

#### `Arm`（枚举值）

```cpp
Arm         = 2
```

枚举值 `Arm`。

#### `Arm64`（枚举值）

```cpp
Arm64       = 3
```

枚举值 `Arm64`。

#### `Wasm`（枚举值）

```cpp
Wasm        = 4
```

枚举值 `Wasm`。

#### `S390x`（枚举值）

```cpp
S390x       = 5
```

枚举值 `S390x`。

#### `LoongArch64`（枚举值）

```cpp
LoongArch64 = 6
```

枚举值 `LoongArch64`。

#### `Armv6`（枚举值）

```cpp
Armv6       = 7
```

枚举值 `Armv6`。

#### `Ppc64le`（枚举值）

```cpp
Ppc64le     = 8
```

枚举值 `Ppc64le`。

#### `RiscV64`（枚举值）

```cpp
RiscV64     = 9
```

枚举值 `RiscV64`。

#### `RuntimeInformation`（类型）

```cpp
class RuntimeInformation final {
```

类型 `RuntimeInformation`：职责与用法见下列公开成员。

#### `RuntimeInformation::FrameworkDescription`（方法）

```cpp
static String FrameworkDescription()
```

框架描述（.NET 返回 ".NET 10.0.x"；ASL 返回库自身标识）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RuntimeInformation::OSDescription`（方法）

```cpp
static String OSDescription()
```

操作系统描述，例如 "Windows 10.0.22631" / "Linux 6.8.0"

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RuntimeInformation::OSArchitecture`（方法）

```cpp
static constexpr Architecture OSArchitecture() noexcept
```

提供 `OSArchitecture` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RuntimeInformation::ProcessArchitecture`（方法）

```cpp
static constexpr Architecture ProcessArchitecture() noexcept
```

提供 `ProcessArchitecture` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RuntimeInformation::RuntimeIdentifier`（方法）

```cpp
static String RuntimeIdentifier()
```

.NET RID，例如 "win-x64"

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RuntimeInformation::IsOSPlatform`（方法）

```cpp
static bool IsOSPlatform(const OSPlatform& platform) noexcept
```

判断 `IsOSPlatform` 描述的条件是否成立。

- 参数 `platform`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RuntimeInformation::ArchitectureName`（方法）

```cpp
static constexpr const char* ArchitectureName(Architecture value) noexcept
```

提供 `ArchitectureName` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Runtime::Architecture`（别名）

```cpp
using Runtime::Architecture
```

别名 `Runtime::Architecture`：等价于声明中的目标类型。

#### `Runtime::RuntimeInformation`（别名）

```cpp
using Runtime::RuntimeInformation
```

别名 `Runtime::RuntimeInformation`：等价于声明中的目标类型。

## ASL/Runtime/SecondsFormat.h

#### `SecondsFormat`（类型）

```cpp
class SecondsFormat final {
```

秒时长格式。

#### `SecondsFormat::SecondsFormat`（方法）

```cpp
SecondsFormat()
```

静态类，禁止实例化。

#### `SecondsFormat::Format`（方法）

```cpp
static String Format(UInt64 value) noexcept
```

把数值格式化为以 s 结尾的时长文本。

- 参数 `value`：数值。
- 返回：时长文本。
#### `SecondsFormat::Parse`（方法）

```cpp
static UInt64 Parse(StringView text) noexcept
```

解析以 s 结尾的时长文本；非法返回 0。

- 参数 `text`：输入文本。
- 返回：解析数值。
#### `SecondsFormat::ToMillis`（方法）

```cpp
static UInt64 ToMillis(UInt64 value) noexcept
```

把本单位的数值换算为毫秒。

- 参数 `value`：本单位的数值。
- 返回：毫秒数。
#### `SecondsFormat::TryUnit`（方法）

```cpp
static bool TryUnit(StringView text) noexcept
```

判定文本是否以本单位后缀结尾。

- 参数 `text`：输入文本。
- 返回：后缀匹配返回 true。
## ASL/Runtime/SequenceId.h

#### `SequenceId`（类型）

```cpp
class SequenceId final {
```

单调序列 ID工具。

#### `SequenceId::SequenceId`（方法）

```cpp
SequenceId()
```

静态类，禁止实例化。

#### `SequenceId::Next`（方法）

```cpp
static UInt64 Next(UInt64& state, UInt64 step = 1)
```

从状态字分配下一个单调递增序号。

- 参数 `state`：当前序号引用，更新为分配后的值。
- 参数 `step`：步长，为 0 时按 1 处理。
- 返回：新分配的序号。
## ASL/Runtime/Simd.h

#### `SimdLevel`（类型）

```cpp
enum class SimdLevel : UInt8 {
```

类型 `SimdLevel`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Sse2`（枚举值）

```cpp
Sse2 = 1
```

枚举值 `Sse2`。

#### `Sse41`（枚举值）

```cpp
Sse41 = 2
```

枚举值 `Sse41`。

#### `Avx`（枚举值）

```cpp
Avx = 3
```

枚举值 `Avx`。

#### `Avx2`（枚举值）

```cpp
Avx2 = 4
```

枚举值 `Avx2`。

#### `Avx512`（枚举值）

```cpp
Avx512 = 5
```

枚举值 `Avx512`。

#### `SimdLevelExtensions`（类型）

```cpp
class SimdLevelExtensions {
```

类型 `SimdLevelExtensions`：职责与用法见下列公开成员。

#### `SimdLevelExtensions::Name`（方法）

```cpp
static inline const char* Name(SimdLevel level) noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 参数 `level`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SimdCapabilities`（类型）

```cpp
struct SimdCapabilities {
```

类型 `SimdCapabilities`：职责与用法见下列公开成员。

#### `SimdCapabilities::Sse2`（字段）

```cpp
bool Sse2
```

保存 `Sse2` 的状态；类型与取值范围见声明。

#### `SimdCapabilities::Sse41`（字段）

```cpp
bool Sse41
```

保存 `Sse41` 的状态；类型与取值范围见声明。

#### `SimdCapabilities::Sse42`（字段）

```cpp
bool Sse42
```

保存 `Sse42` 的状态；类型与取值范围见声明。

#### `SimdCapabilities::Avx`（字段）

```cpp
bool Avx
```

保存 `Avx` 的状态；类型与取值范围见声明。

#### `SimdCapabilities::Avx2`（字段）

```cpp
bool Avx2
```

保存 `Avx2` 的状态；类型与取值范围见声明。

#### `SimdCapabilities::Fma`（字段）

```cpp
bool Fma
```

保存 `Fma` 的状态；类型与取值范围见声明。

#### `SimdCapabilities::Avx512F`（字段）

```cpp
bool Avx512F
```

保存 `Avx512F` 的状态；类型与取值范围见声明。

#### `SimdCapabilities::VectorWidthBits`（方法）

```cpp
UInt32 VectorWidthBits() const noexcept
```

单条指令能处理的位数（128 / 256 / 512），标量回退为 0

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SimdCapabilities::Level`（方法）

```cpp
SimdLevel Level() const noexcept
```

提供 `Level` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase`（类型）

```cpp
class VectorBase {
```

类型 `VectorBase`：职责与用法见下列公开成员。

#### `VectorBase::ElementType`（别名）

```cpp
using ElementType = T
```

别名 `ElementType`：等价于声明中的目标类型。

#### `VectorBase::Lanes`（字段）

```cpp
static constexpr SizeType Lanes = LaneCount
```

保存 `Lanes` 的状态；类型与取值范围见声明。

#### `VectorBase::sizeof`（方法）

```cpp
static constexpr SizeType ByteWidth = sizeof(T) * LaneCount
```

保存 `ByteWidth` 的状态；类型与取值范围见声明。

#### `VectorBase::alignas`（方法）

```cpp
alignas(ByteWidth) T lanes[LaneCount]
```

按 .NET 语义：默认构造是全零向量

- 参数 `ByteWidth`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::VectorBase`（方法）

```cpp
constexpr VectorBase() noexcept
```

提供 `VectorBase` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::Zero`（方法）

```cpp
static VectorBase Zero() noexcept
```

提供 `Zero` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::SetAll`（方法）

```cpp
static VectorBase SetAll(T value) noexcept
```

设置 `SetAll` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::Load`（方法）

```cpp
static VectorBase Load(const T* source) noexcept
```

执行 `Load` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::LoadAligned`（方法）

```cpp
static VectorBase LoadAligned(const T* source) noexcept
```

执行 `LoadAligned` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::LoadScalar`（方法）

```cpp
static VectorBase LoadScalar(const T* source) noexcept
```

只把第一个元素载入 0 号通道，其余清零（对应 LoadScalarVector128）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::Create`（方法）

```cpp
static VectorBase Create(std::initializer_list<T> values) noexcept
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::Store`（方法）

```cpp
void Store(T* destination) const noexcept
```

提供 `Store` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::StoreAligned`（方法）

```cpp
void StoreAligned(T* destination) const noexcept
```

提供 `StoreAligned` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::GetElement`（方法）

```cpp
T GetElement(SizeType index) const noexcept
```

获取 `GetElement` 对应的值；只读，不改变对象状态。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `VectorBase::SetElement`（方法）

```cpp
void SetElement(SizeType index, T value) noexcept
```

设置 `SetElement` 对应的值；校验与副作用见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::WithElement`（方法）

```cpp
VectorBase WithElement(SizeType index, T value) const noexcept
```

返回替换了指定通道的新向量（对应 Vector128.WithElement）

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::operator`（方法）

```cpp
T& operator[](SizeType index) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
const T& operator[](SizeType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase operator+(const VectorBase& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase operator-(const VectorBase& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase operator*(const VectorBase& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase operator/(const VectorBase& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase operator-() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase operator&(const VectorBase& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase operator|(const VectorBase& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase operator^(const VectorBase& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::~`（方法）

```cpp
VectorBase operator~() const noexcept
```

函数 `~`：按参数完成对应操作。

- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase& operator+=(const VectorBase& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase& operator-=(const VectorBase& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::operator`（方法）

```cpp
VectorBase& operator*=(const VectorBase& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `VectorBase::Min`（方法）

```cpp
VectorBase Min(const VectorBase& other) const noexcept
```

提供 `Min` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::Max`（方法）

```cpp
VectorBase Max(const VectorBase& other) const noexcept
```

提供 `Max` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::Abs`（方法）

```cpp
VectorBase Abs() const noexcept
```

提供 `Abs` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::Sqrt`（方法）

```cpp
VectorBase Sqrt() const noexcept
```

提供 `Sqrt` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::CompareEqual`（方法）

```cpp
VectorBase CompareEqual(const VectorBase& other) const noexcept
```

提供 `CompareEqual` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::CompareLessThan`（方法）

```cpp
VectorBase CompareLessThan(const VectorBase& other) const noexcept
```

提供 `CompareLessThan` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::CompareGreaterThan`（方法）

```cpp
VectorBase CompareGreaterThan(const VectorBase& other) const noexcept
```

提供 `CompareGreaterThan` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::EqualsAll`（方法）

```cpp
bool EqualsAll(const VectorBase& other) const noexcept
```

所有通道都相等

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::EqualsAny`（方法）

```cpp
bool EqualsAny(const VectorBase& other) const noexcept
```

提供 `EqualsAny` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `VectorBase::Select`（方法）

```cpp
static VectorBase Select(const VectorBase& mask, const VectorBase& a, const VectorBase& b) noexcept
```

按位选择：mask 通道为全 1 时取 a，否则取 b

#### `VectorBase::HorizontalSum`（方法）

```cpp
T HorizontalSum() const noexcept
```

提供 `HorizontalSum` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::HorizontalMin`（方法）

```cpp
T HorizontalMin() const noexcept
```

提供 `HorizontalMin` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::HorizontalMax`（方法）

```cpp
T HorizontalMax() const noexcept
```

提供 `HorizontalMax` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::Dot`（方法）

```cpp
T Dot(const VectorBase& other) const noexcept
```

提供 `Dot` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::ToNativeFloat`（方法）

```cpp
__m128 ToNativeFloat() const noexcept
```

函数 `ToNativeFloat`：按参数完成对应操作。

- 返回：操作结果。
#### `VectorBase::ToNativeDouble`（方法）

```cpp
__m128d ToNativeDouble() const noexcept
```

提供 `ToNativeDouble` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `VectorBase::ToNativeInt`（方法）

```cpp
__m128i ToNativeInt() const noexcept
```

提供 `ToNativeInt` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `VectorBase::FromNative`（方法）

```cpp
static VectorBase FromNative(__m128 value) noexcept
```

从输入构造或解析出 `FromNative` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::FromNative`（方法）

```cpp
static VectorBase FromNative(__m128d value) noexcept
```

从输入构造或解析出 `FromNative` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VectorBase::FromNativeInt`（方法）

```cpp
static VectorBase FromNativeInt(__m128i value) noexcept
```

从输入构造或解析出 `FromNativeInt` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Vector128`（别名）

```cpp
using Vector128 = VectorBase<T, 16 / sizeof(T)>
```

别名 `Vector128`：等价于声明中的目标类型。

#### `Vector256`（别名）

```cpp
using Vector256 = VectorBase<T, 32 / sizeof(T)>
```

别名 `Vector256`：等价于声明中的目标类型。

#### `SimdPlatform`（类型）

```cpp
class SimdPlatform {
```

类型 `SimdPlatform`：职责与用法见下列公开成员。

#### `SimdPlatform::Capabilities`（方法）

```cpp
static const SimdCapabilities& Capabilities() noexcept
```

首次调用时探测并缓存（同 CpuFeatures 的策略：进程内只算一次）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SimdPlatform::ActiveLevel`（方法）

```cpp
static SimdLevel ActiveLevel() noexcept
```

提供 `ActiveLevel` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd`（类型）

```cpp
class Simd {
```

类型 `Simd`：职责与用法见下列公开成员。

#### `Simd::HasSse2`（方法）

```cpp
static bool HasSse2() noexcept
```

判断当前对象是否具有 `HasSse2` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Simd::HasAvx2`（方法）

```cpp
static bool HasAvx2() noexcept
```

判断当前对象是否具有 `HasAvx2` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Simd::HasAvx512`（方法）

```cpp
static bool HasAvx512() noexcept
```

判断当前对象是否具有 `HasAvx512` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Simd::ActiveLevelName`（方法）

```cpp
static const char* ActiveLevelName() noexcept
```

提供 `ActiveLevelName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Sum`（方法）

```cpp
static float Sum(const float* data, SizeType count) noexcept
```

提供 `Sum` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Sum`（方法）

```cpp
static double Sum(const double* data, SizeType count) noexcept
```

提供 `Sum` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Sum`（方法）

```cpp
static Int32 Sum(const Int32* data, SizeType count) noexcept
```

提供 `Sum` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Sum`（方法）

```cpp
static Int64 Sum(const Int64* data, SizeType count) noexcept
```

提供 `Sum` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Dot`（方法）

```cpp
static float Dot(const float* left, const float* right, SizeType count) noexcept
```

提供 `Dot` 相关的功能；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Add`（方法）

```cpp
static void Add(float* destination, const float* source, SizeType count) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Multiply`（方法）

```cpp
static void Multiply(float* destination, const float* source, SizeType count) noexcept
```

提供 `Multiply` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `source`：源对象或源数据。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Saxpy`（方法）

```cpp
static void Saxpy(float scale, const float* source, float* destination, SizeType count) noexcept
```

AXPY：destination += scale * source（最常见的线性代数内核）

- 参数 `scale`：其类型与用途由方法签名决定。
- 参数 `source`：源对象或源数据。
- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Fill`（方法）

```cpp
static void Fill(float* destination, SizeType count, float value) noexcept
```

提供 `Fill` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `count`：元素个数。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Min`（方法）

```cpp
static float Min(const float* data, SizeType count) noexcept
```

提供 `Min` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Max`（方法）

```cpp
static float Max(const float* data, SizeType count) noexcept
```

提供 `Max` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Simd::Sum`（方法）

```cpp
static T Sum(const Vector128<T>* vectors, SizeType count) noexcept
```

提供 `Sum` 相关的功能；具体语义见实现。

- 参数 `vectors`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/SnowflakeId.h

#### `SnowflakeId`（类型）

```cpp
class SnowflakeId final {
```

基于 Twitter Snowflake 位布局的 64 位 ID 生成器（header-only，非线程安全）。

- 说明：ID 是纯数值，不含校验位；需要跨语言传输时用 `ToText` 转十进制文本， 不要依赖 JSON 的 double 表示（53 位有效位会截断）。
#### `SnowflakeId::Options`（类型）

```cpp
struct Options final {
```

构造参数。

#### `SnowflakeId::Options::EpochMs`（字段）

```cpp
UInt64 EpochMs = 1288834974657ULL
```

时间戳起点（UNIX 毫秒）。默认是 Twitter 的 2010-11-04T01:42:54.657Z。

- 说明：41 位时间戳可覆盖 `2^41` 毫秒（约 69.7 年），因此 epoch 应尽量 靠近上线时间，否则可用年限会被历史时间白白吃掉。测试/回放时可直接 传 0，让 `NextAt(1000)` 这类小数值的时间戳位可见。
#### `SnowflakeId::Options::WorkerId`（字段）

```cpp
UInt32 WorkerId
```

机器号，有效范围 0..1023；超出范围一律钳制到 1023。

- 说明：这里选择「钳制到 1023」而不是「取低 10 位」：取低 10 位会让 WorkerId=1024 静默变成 0，与真实存在的 0 号机器撞号，故障极难定位； 钳制则把所有非法配置汇聚到同一个显式哨兵值上，配置错误一眼可辨。
#### `SnowflakeId::SnowflakeId`（方法）

```cpp
SnowflakeId() : SnowflakeId(Options{})
```

用缺省参数构造生成器（Twitter epoch + 0 号机器）。

- 说明：本应与下面那个构造函数合并成 `SnowflakeId(const Options& = {})`，但 clang 会拒绝在类体内使用嵌套类型的默认成员初始化器（"default member initializer needed within definition of enclosing class"）。拆成两个构造函数后， `SnowflakeId id;` / `SnowflakeId id(opts);` 两种写法都不受影响。
#### `SnowflakeId::SnowflakeId`（方法）

```cpp
explicit SnowflakeId(const Options& options) : epochMs_(options.EpochMs) , workerId_(options.WorkerId > static_cast<UInt32>(MaxWorkerId) ? static_cast<UInt32>(MaxWorkerId) : options.WorkerId) , lastMs_(-1) , sequence_(0)
```

用给定参数构造生成器（只做参数校验，不读时钟、不分配内存）。

- 参数 `options`：时间戳起点与机器号。
- 说明：这是本类唯一可能抛出异常的位置（参数对象自身的拷贝），生成路径全程 noexcept。
#### `SnowflakeId::Next`（方法）

```cpp
UInt64 Next()
```

读取系统时钟并生成下一个 ID。

- 返回：新的 64 位 ID；时钟回拨超过 2000ms 时返回 0（不写出任何状态）。
- 说明：回拨在容忍范围内时用 `std::this_thread::sleep_for` 睡到 `lastMs_`， 因为对真实时钟来说「等到时间追上」才是唯一能继续保证单调的手段。 同毫秒内序列号用尽时自旋等到真实时钟走进下一毫秒。
#### `SnowflakeId::NextAt`（方法）

```cpp
UInt64 NextAt(Int64 nowMs)
```

用显式时间戳生成下一个 ID（测试与回放专用）。

- 参数 `nowMs`：UNIX 毫秒时间戳。
- 返回：新的 64 位 ID；回拨超过 2000ms 时返回 0（不写出任何状态）。
- 说明：与 `Next` 的两点差异，都是为了让回放可重复： ① 回拨在容忍范围内时把 `lastMs_` 当作 nowMs 使用，不阻塞、不睡， 这样一次回放里连打几百个时间戳也不会真的等上几秒； ② 序列号用尽时把内部时间戳「逻辑推进」到 nowMs 的有效值 + 1 并返回， 而不是忙等——显式时间戳不会自己增长，忙等就是死循环。
#### `SnowflakeId::WorkerId`（方法）

```cpp
UInt64 WorkerId() const noexcept
```

本实例实际使用的机器号（已钳制到 0..1023）。

- 返回：机器号。
#### `SnowflakeId::TimestampOf`（方法）

```cpp
static Int64 TimestampOf(UInt64 id, UInt64 epochMs) noexcept
```

从 ID 中解出绝对时间戳。

- 参数 `id`：雪花 ID。
- 参数 `epochMs`：生成时使用的 epoch，必须与生成端一致。
- 返回：UNIX 毫秒时间戳。
#### `SnowflakeId::WorkerOf`（方法）

```cpp
static UInt32 WorkerOf(UInt64 id) noexcept
```

从 ID 中解出机器号。

- 参数 `id`：雪花 ID。
- 返回：机器号（0..1023）。
#### `SnowflakeId::SequenceOf`（方法）

```cpp
static UInt32 SequenceOf(UInt64 id) noexcept
```

从 ID 中解出序列号。

- 参数 `id`：雪花 ID。
- 返回：序列号（0..4095）。
#### `SnowflakeId::ToText`（方法）

```cpp
static String ToText(UInt64 id)
```

把 ID 转成十进制文本（日志与断言用）。

- 参数 `id`：雪花 ID。
- 返回：十进制字符串，可直接被 `std::stoull` 还原。
- 说明：复用 `StringBuilder::Append(UInt64)` 的两位查表转换， 不在本文件里另造一套整数格式化。
## ASL/Runtime/SpinBackoffKernels.h

#### `SpinBackoffKernels`（类型）

```cpp
class SpinBackoffKernels final {
```

指数退避与抖动调度内核内核。

#### `SpinBackoffKernels::SpinBackoffKernels`（方法）

```cpp
SpinBackoffKernels()
```

静态类，禁止实例化。

#### `SpinBackoffKernels::DelayForAttempt`（方法）

```cpp
static UInt32 DelayForAttempt(UInt32 attempt, UInt32 base, UInt32 maximum) noexcept
```

计算指数退避延迟（2^attempt 增长并封顶）。

- 参数 `attempt`：从 0 开始的尝试次数。
- 参数 `base`：基准延迟。
- 参数 `maximum`：最大延迟。
- 返回：退避毫秒数。
#### `SpinBackoffKernels::Jitter`（方法）

```cpp
static UInt32 Jitter(UInt32 value, UInt32 salt) noexcept
```

基于盐值对延迟添加确定性抖动（±12.5%）。

- 参数 `value`：基础延迟。
- 参数 `salt`：扰动盐值。
- 返回：抖动后延迟。
#### `SpinBackoffKernels::StepsToCap`（方法）

```cpp
static UInt32 StepsToCap(UInt32 base, UInt32 maximum) noexcept
```

计算达到封顶所需翻倍次数。

- 参数 `base`：基准延迟。
- 参数 `maximum`：最大延迟。
- 返回：翻倍次数。
## ASL/Runtime/StringHashCombine.h

#### `StringHashCombine`（类型）

```cpp
class StringHashCombine final {
```

哈希组合工具。

#### `StringHashCombine::StringHashCombine`（方法）

```cpp
StringHashCombine()
```

静态类，禁止实例化。

#### `StringHashCombine::Combine`（方法）

```cpp
static UInt64 Combine(UInt64 seed, UInt64 value) noexcept
```

把哈希值混入种子。

- 参数 `seed`：当前种子。
- 参数 `value`：附加哈希。
- 返回：新种子。
#### `StringHashCombine::CombineBytes`（方法）

```cpp
static UInt64 CombineBytes(UInt64 seed, const void* data, SizeType length) noexcept
```

把字节序列混入种子（FNV 变体）。

- 参数 `seed`：当前种子。
- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 返回：新种子。
## ASL/Runtime/TickConverter.h

#### `TickConverter`（类型）

```cpp
class TickConverter final {
```

计时 tick 单位换算工具。

#### `TickConverter::TickConverter`（方法）

```cpp
TickConverter()
```

静态类，禁止实例化。

#### `TickConverter::Convert`（方法）

```cpp
static bool Convert(UInt64 ticks, UInt64 fromFrequency, UInt64 toFrequency, UInt64& result) noexcept
```

在两种频率之间换算 tick 数（向下取整）。

- 参数 `ticks`：源 tick 数。
- 参数 `fromFrequency`：源频率，需大于 0。
- 参数 `toFrequency`：目标频率。
- 参数 `result`：输出目标 tick 数。
- 返回：源频率非零且中间乘积不溢出返回 true。
#### `TickConverter::ToNanos`（方法）

```cpp
static bool ToNanos(UInt64 ticks, UInt64 frequency, UInt64& nanos) noexcept
```

把 tick 换算为纳秒。

- 参数 `ticks`：tick 数。
- 参数 `frequency`：每秒 tick 数。
- 参数 `nanos`：输出纳秒数。
- 返回：成功返回 true。
#### `TickConverter::ToMicros`（方法）

```cpp
static bool ToMicros(UInt64 ticks, UInt64 frequency, UInt64& micros) noexcept
```

把 tick 换算为微秒。

- 参数 `ticks`：tick 数。
- 参数 `frequency`：每秒 tick 数。
- 参数 `micros`：输出微秒数。
- 返回：成功返回 true。
#### `TickConverter::FromMillis`（方法）

```cpp
static bool FromMillis(UInt64 millis, UInt64 frequency, UInt64& ticks) noexcept
```

把毫秒换算为 tick。

- 参数 `millis`：毫秒数。
- 参数 `frequency`：每秒 tick 数。
- 参数 `ticks`：输出 tick 数。
- 返回：成功返回 true。
## ASL/Runtime/TimeFormatKernels.h

#### `TimeFormatKernels`（类型）

```cpp
class TimeFormatKernels final {
```

时长与日期计算内核工具。

#### `TimeFormatKernels::TimeFormatKernels`（方法）

```cpp
TimeFormatKernels()
```

静态类，禁止实例化。

#### `TimeFormatKernels::FormatDuration`（方法）

```cpp
static SizeType FormatDuration(UInt64 seconds, String& output)
```

把秒数格式化为紧凑时长（如 1d1h1m1s）。

- 参数 `seconds`：秒数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `TimeFormatKernels::ParseDuration`（方法）

```cpp
static bool ParseDuration(StringView text, UInt64& seconds) noexcept
```

解析由 d/h/m/s 组成的紧凑时长。

- 参数 `text`：时长文本。
- 参数 `seconds`：输出秒数。
- 返回：合法且无溢出返回 true。
#### `TimeFormatKernels::IsLeapYear`（方法）

```cpp
static bool IsLeapYear(UInt32 year) noexcept
```

判断公历闰年。

- 参数 `year`：年份。
- 返回：闰年返回 true。
#### `TimeFormatKernels::DaysInMonth`（方法）

```cpp
static UInt32 DaysInMonth(UInt32 year, UInt32 month) noexcept
```

返回给定年月的天数。

- 参数 `year`：年份。
- 参数 `month`：月份（1-12）。
- 返回：天数；月份非法返回 0。
#### `TimeFormatKernels::DayOfWeek`（方法）

```cpp
static SizeType DayOfWeek(UInt32 year, UInt32 month, UInt32 day) noexcept
```

计算公历日期的星期（0 为星期日）。

- 参数 `year`：年份。
- 参数 `month`：月份。
- 参数 `day`：日。
- 返回：星期下标；日期非法返回 InvalidIndex。
## ASL/Runtime/TimeSpanText.h

#### `TimeSpanText`（类型）

```cpp
class TimeSpanText final {
```

时长文本格式化工具。

#### `TimeSpanText::TimeSpanText`（方法）

```cpp
TimeSpanText()
```

静态类，禁止实例化。

#### `TimeSpanText::Format`（方法）

```cpp
static SizeType Format(UInt64 nanoseconds, String& output)
```

格式化纳秒时长为简短文本。

- 参数 `nanoseconds`：纳秒数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Runtime/TimeZoneInfo.h

#### `TimeZoneInfo`（类型）

```cpp
class TimeZoneInfo {
```

类型 `TimeZoneInfo`：职责与用法见下列公开成员。

#### `TimeZoneInfo::TimeZoneInfo`（方法）

```cpp
TimeZoneInfo()
```

提供 `TimeZoneInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::Utc`（方法）

```cpp
static const TimeZoneInfo& Utc()
```

提供 `Utc` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::Local`（方法）

```cpp
static const TimeZoneInfo& Local()
```

提供 `Local` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::CreateCustomTimeZone`（方法）

```cpp
static TimeZoneInfo CreateCustomTimeZone(const String& zoneId, const TimeSpan& baseUtcOffset, const String& display, const String& standard)
```

固定偏移的具名时区（对应 TimeZoneInfo.CreateCustomTimeZone）

#### `TimeZoneInfo::FindSystemTimeZoneById`（方法）

```cpp
static TimeZoneInfo FindSystemTimeZoneById(const String& zoneId)
```

只识别 "UTC" 与 "UTC+HH:MM" / "UTC-HH:MM"

- 参数 `zoneId`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::GetSystemTimeZones`（方法）

```cpp
static Collections::List<TimeZoneInfo> GetSystemTimeZones()
```

系统时区列表：本实现只提供 UTC 与带固定偏移的 UTC±HH:MM 全集

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::Id`（方法）

```cpp
const String& Id() const noexcept
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::DisplayName`（方法）

```cpp
const String& DisplayName() const noexcept
```

提供 `DisplayName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::StandardName`（方法）

```cpp
const String& StandardName() const noexcept
```

提供 `StandardName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::BaseUtcOffset`（方法）

```cpp
TimeSpan BaseUtcOffset() const noexcept
```

提供 `BaseUtcOffset` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::SupportsDaylightSavingTime`（方法）

```cpp
bool SupportsDaylightSavingTime() const noexcept
```

系统本地时区可能带夏令时；固定偏移时区没有

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::GetUtcOffset`（方法）

```cpp
TimeSpan GetUtcOffset(const DateTime& value) const noexcept
```

对应 TimeZoneInfo.GetUtcOffset(DateTime)

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::IsDaylightSavingTime`（方法）

```cpp
bool IsDaylightSavingTime(const DateTime& value) const noexcept
```

对应 TimeZoneInfo.IsDaylightSavingTime(DateTime)

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::IsInvalidTime`（方法）

```cpp
bool IsInvalidTime(const DateTime& value) const noexcept
```

对应 TimeZoneInfo.IsInvalidTime(DateTime)：夏令时跳变被跳过的那段时间

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::ConvertTimeFromUtc`（方法）

```cpp
static DateTime ConvertTimeFromUtc(const DateTime& value, const TimeZoneInfo& destination)
```

对应 TimeZoneInfo.ConvertTimeFromUtc

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::ConvertTimeToUtc`（方法）

```cpp
static DateTime ConvertTimeToUtc(const DateTime& value, const TimeZoneInfo& source)
```

对应 TimeZoneInfo.ConvertTimeToUtc(DateTime, TimeZoneInfo)

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::ConvertTime`（方法）

```cpp
static DateTime ConvertTime(const DateTime& value, const TimeZoneInfo& destination)
```

对应 TimeZoneInfo.ConvertTime(DateTime, TimeZoneInfo)

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeZoneInfo::ConvertTime`（方法）

```cpp
static DateTime ConvertTime(const DateTime& value, const TimeZoneInfo& source, const TimeZoneInfo& destination)
```

对应 TimeZoneInfo.ConvertTime(DateTime, TimeZoneInfo, TimeZoneInfo)

#### `TimeZoneInfo::Equals`（方法）

```cpp
bool Equals(const TimeZoneInfo& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TimeZoneInfo::operator`（方法）

```cpp
bool operator==(const TimeZoneInfo& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeZoneInfo::operator`（方法）

```cpp
bool operator!=(const TimeZoneInfo& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeZoneInfo::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Runtime/TimeZoneOffsetParse.h

#### `TimeZoneOffsetParse`（类型）

```cpp
class TimeZoneOffsetParse final {
```

时区偏移解析与格式化工具。

#### `TimeZoneOffsetParse::TimeZoneOffsetParse`（方法）

```cpp
TimeZoneOffsetParse()
```

静态类，禁止实例化。

#### `TimeZoneOffsetParse::Parse`（方法）

```cpp
static bool Parse(StringView text, Int32& offsetMinutes) noexcept
```

解析时区偏移（Z、±HH:MM、±HHMM）。

- 参数 `text`：偏移文本。
- 参数 `offsetMinutes`：输出相对 UTC 的分钟数。
- 返回：合法返回 true。
#### `TimeZoneOffsetParse::Format`（方法）

```cpp
static SizeType Format(Int32 offsetMinutes, String& output)
```

格式化时区偏移为 Z 或 ±HH:MM。

- 参数 `offsetMinutes`：偏移分钟数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数；越界返回 0。
#### `TimeZoneOffsetParse::IsValidOffset`（方法）

```cpp
static bool IsValidOffset(Int32 offsetMinutes) noexcept
```

判断偏移分钟数是否在合法范围（±14 小时）。

- 参数 `offsetMinutes`：偏移分钟数。
- 返回：合法返回 true。
#### `TimeZoneOffsetParse::AdjustEpoch`（方法）

```cpp
static Int64 AdjustEpoch(Int64 epochSeconds, Int32 fromOffsetMinutes, Int32 toOffsetMinutes) noexcept
```

把按旧时区记录的 Unix 秒调整到新时区。

- 参数 `epochSeconds`：原 Unix 秒。
- 参数 `fromOffsetMinutes`：原偏移分钟。
- 参数 `toOffsetMinutes`：新偏移分钟。
- 返回：调整后 Unix 秒。
## ASL/Runtime/TokenBucket.h

#### `TokenBucket`（类型）

```cpp
class TokenBucket final {
```

令牌桶限流工具。

#### `TokenBucket::TokenBucket`（方法）

```cpp
TokenBucket()
```

静态类，禁止实例化。

#### `TokenBucket::Consume`（方法）

```cpp
static bool Consume(UInt32& tokens, UInt32 capacity, UInt32 refillPerTick, UInt32& lastTick, UInt32 now, UInt32 request)
```

按时间步补充令牌并尝试扣减请求数量。

- 参数 `tokens`：当前令牌数引用。
- 参数 `capacity`：桶容量。
- 参数 `refillPerTick`：每个时间步补充量。
- 参数 `lastTick`：上次刷新时刻引用。
- 参数 `now`：当前时刻。
- 参数 `request`：本次请求令牌数。
- 返回：令牌足够并成功扣减返回 true。
## ASL/Runtime/VersionCompareLite.h

#### `VersionCompareLite`（类型）

```cpp
class VersionCompareLite final {
```

点分版本号比较工具。

#### `VersionCompareLite::VersionCompareLite`（方法）

```cpp
VersionCompareLite()
```

静态类，禁止实例化。

#### `VersionCompareLite::Compare`（方法）

```cpp
static int Compare(StringView a, StringView b)
```

比较两个点分十进制版本串，缺失段按 0 处理。

- 参数 `a`：版本串 a。
- 参数 `b`：版本串 b。
- 返回：a 小于 b 返回 -1，相等返回 0，大于返回 1。
## ASL/Runtime/VersionKernels.h

#### `VersionKernels`（类型）

```cpp
class VersionKernels final {
```

版本号解析与比较内核工具。

#### `VersionKernels::VersionKernels`（方法）

```cpp
VersionKernels()
```

静态类，禁止实例化。

#### `VersionKernels::Parse`（方法）

```cpp
static bool Parse(StringView version, UInt32 parts[3]) noexcept
```

解析 1-3 段点分十进制版本号（缺省段补 0）。

- 参数 `version`：版本文本。
- 参数 `parts`：输出三段数值。
- 返回：格式合法返回 true。
#### `VersionKernels::Compare`（方法）

```cpp
static int Compare(StringView left, StringView right) noexcept
```

比较两个版本串。

- 参数 `left`：左版本。
- 参数 `right`：右版本。
- 返回：左小于右返回 -1，相等返回 0，大于返回 1。
#### `VersionKernels::IsCompatible`（方法）

```cpp
static bool IsCompatible(StringView required, StringView actual) noexcept
```

判断实际版本是否兼容需求版本（主版本相同且不低于需求版本）。

- 参数 `required`：需求版本。
- 参数 `actual`：实际版本。
- 返回：兼容返回 true。
#### `VersionKernels::ToString`（方法）

```cpp
static SizeType ToString(const UInt32 parts[3], String& output)
```

把三段版本号格式化为文本。

- 参数 `parts`：三段数值。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `VersionKernels::IsStable`（方法）

```cpp
static bool IsStable(StringView version) noexcept
```

判断版本号是否仅由数字与点组成且合法。

- 参数 `version`：版本文本。
- 返回：稳定格式返回 true。
## ASL/Runtime/VersionRange.h

#### `VersionRange`（类型）

```cpp
class VersionRange final {
```

语义化版本范围匹配工具。

#### `VersionRange::VersionRange`（方法）

```cpp
VersionRange()
```

静态类，禁止实例化。

#### `VersionRange::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt32& major, UInt32& minor, UInt32& patch)
```

解析点分三段数字（major.minor.patch）。

- 参数 `text`：输入文本。
- 参数 `major`：输出主版本。
- 参数 `minor`：输出次版本。
- 参数 `patch`：输出修订号。
- 返回：合法返回 true。
#### `VersionRange::MatchesCaret`（方法）

```cpp
static bool MatchesCaret(StringView version, StringView range) noexcept
```

判断 version 是否满足 ^range（同主版本且不低于）。

- 参数 `version`：版本。
- 参数 `range`：范围起点。
- 返回：满足返回 true。
## ASL/Runtime/WeakReference.h

#### `WeakReference`（类型）

```cpp
class WeakReference {
```

类型 `WeakReference`：职责与用法见下列公开成员。

#### `WeakReference::WeakReference`（方法）

```cpp
WeakReference() noexcept
```

提供 `WeakReference` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakReference::WeakReference`（方法）

```cpp
explicit WeakReference(const Memory::SharedPointer<T>& target) noexcept : handle(target)
```

提供 `WeakReference` 相关的功能；具体语义见实现。

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakReference::WeakReference`（方法）

```cpp
WeakReference(const WeakReference&) noexcept
```

构造 `WeakReference`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const WeakReference&`。
#### `WeakReference::operator`（方法）

```cpp
WeakReference& operator=(const WeakReference&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `WeakReference::WeakReference`（方法）

```cpp
WeakReference(WeakReference&&) noexcept
```

构造 `WeakReference`：按参数初始化实例。

- 参数 `arg1`：输入参数 `WeakReference&&`。
#### `WeakReference::operator`（方法）

```cpp
WeakReference& operator=(WeakReference&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `WeakReference::SetTarget`（方法）

```cpp
void SetTarget(const Memory::SharedPointer<T>& target) noexcept
```

对应 WeakReference<T>.SetTarget

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakReference::TryGetTarget`（方法）

```cpp
bool TryGetTarget(Memory::SharedPointer<T>& target) const noexcept
```

对应 WeakReference<T>.TryGetTarget(out T target)

- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakReference::Target`（方法）

```cpp
Memory::SharedPointer<T> Target() const noexcept
```

对应 .NET 7 的 TryGetTarget(out T target, bool trackResurrection) 简化版

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakReference::IsAlive`（方法）

```cpp
bool IsAlive() const noexcept
```

目标是否仍然存活

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakReference::TrackResurrection`（方法）

```cpp
static constexpr bool TrackResurrection() noexcept
```

与 .NET 的 TrackResurrection 对应：本实现不支持复活， 因此该属性恒为 false，保留只为接口对齐。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WeakReference::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Runtime/Loader/AssemblyLoadContext.h

#### `AssemblyName`（类型）

```cpp
class AssemblyName {
```

类型 `AssemblyName`：职责与用法见下列公开成员。

#### `AssemblyName::AssemblyName`（方法）

```cpp
AssemblyName()
```

提供 `AssemblyName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::AssemblyName`（方法）

```cpp
explicit AssemblyName(const String& name) : assemblyName(name)
```

提供 `AssemblyName` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::SetName`（方法）

```cpp
void SetName(const String& value)
```

设置 `SetName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::Major`（方法）

```cpp
Int32 Major() const noexcept
```

提供 `Major` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::Minor`（方法）

```cpp
Int32 Minor() const noexcept
```

提供 `Minor` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::Build`（方法）

```cpp
Int32 Build() const noexcept
```

构造并返回 `Build` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::Revision`（方法）

```cpp
Int32 Revision() const noexcept
```

提供 `Revision` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::SetVersion`（方法）

```cpp
void SetVersion(Int32 major, Int32 minor, Int32 build, Int32 revision) noexcept
```

设置 `SetVersion` 对应的值；校验与副作用见实现。

- 参数 `major`：其类型与用途由方法签名决定。
- 参数 `minor`：其类型与用途由方法签名决定。
- 参数 `build`：其类型与用途由方法签名决定。
- 参数 `revision`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::CultureName`（方法）

```cpp
const String& CultureName() const noexcept
```

提供 `CultureName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::SetCultureName`（方法）

```cpp
void SetCultureName(const String& value)
```

设置 `SetCultureName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::PublicKeyToken`（方法）

```cpp
const String& PublicKeyToken() const noexcept
```

提供 `PublicKeyToken` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::SetPublicKeyToken`（方法）

```cpp
void SetPublicKeyToken(const String& value)
```

设置 `SetPublicKeyToken` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::ToString`（方法）

```cpp
String ToString() const
```

"Name, Version=1.2.3.4, Culture=neutral, PublicKeyToken=..."

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyName::Parse`（方法）

```cpp
static AssemblyName Parse(const String& text)
```

解析 "Name, Version=x.y.z.w, Culture=..., PublicKeyToken=..."

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage`（类型）

```cpp
class PeImage {
```

类型 `PeImage`：职责与用法见下列公开成员。

#### `PeImage::MetadataStream`（类型）

```cpp
struct MetadataStream {
```

类型 `MetadataStream`：职责与用法见下列公开成员。

#### `PeImage::MetadataStream::name`（字段）

```cpp
String name
```

保存 `name` 的状态；类型与取值范围见声明。

#### `PeImage::MetadataStream::offset`（字段）

```cpp
UInt32 offset = 0; // 相对元数据根
```

字段 `offset`：保存所属类型的状态。

#### `PeImage::MetadataStream::size`（字段）

```cpp
UInt32 size
```

保存 `size` 的状态；类型与取值范围见声明。

#### `PeImage::IsManaged`（方法）

```cpp
bool IsManaged() const noexcept
```

判断 `IsManaged` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PeImage::MetadataVersion`（方法）

```cpp
const String& MetadataVersion() const noexcept
```

提供 `MetadataVersion` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::MetadataOffset`（方法）

```cpp
UInt32 MetadataOffset() const noexcept
```

提供 `MetadataOffset` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::MetadataSize`（方法）

```cpp
UInt32 MetadataSize() const noexcept
```

提供 `MetadataSize` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::Streams`（方法）

```cpp
const Collections::List<MetadataStream>& Streams() const noexcept
```

提供 `Streams` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::IsPe32Plus`（方法）

```cpp
bool IsPe32Plus() const noexcept
```

判断 `IsPe32Plus` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PeImage::Machine`（方法）

```cpp
UInt16 Machine() const noexcept
```

提供 `Machine` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::Bytes`（方法）

```cpp
const Collections::List<Byte>& Bytes() const noexcept
```

提供 `Bytes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::StreamAbsoluteOffset`（方法）

```cpp
UInt32 StreamAbsoluteOffset(const String& name) const
```

某个流在缓冲区里的绝对偏移

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::Load`（方法）

```cpp
bool Load(const Byte* bytes, SizeType length)
```

执行 `Load` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::EntryPointToken`（方法）

```cpp
UInt32 EntryPointToken() const noexcept
```

提供 `EntryPointToken` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PeImage::Flags`（方法）

```cpp
UInt32 Flags() const noexcept
```

提供 `Flags` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Assembly`（类型）

```cpp
class Assembly {
```

类型 `Assembly`：职责与用法见下列公开成员。

#### `Assembly::Assembly`（方法）

```cpp
Assembly()
```

提供 `Assembly` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Assembly::GetName`（方法）

```cpp
const AssemblyName& GetName() const noexcept
```

获取 `GetName` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Assembly::FullName`（方法）

```cpp
const String& FullName() const
```

提供 `FullName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Assembly::Location`（方法）

```cpp
const String& Location() const noexcept
```

提供 `Location` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Assembly::Image`（方法）

```cpp
const PeImage& Image() const noexcept
```

提供 `Image` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Assembly::IsDynamic`（方法）

```cpp
bool IsDynamic() const noexcept
```

判断 `IsDynamic` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Assembly::EntryPointToken`（方法）

```cpp
UInt32 EntryPointToken() const noexcept
```

提供 `EntryPointToken` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Assembly::IsLoaded`（方法）

```cpp
bool IsLoaded() const noexcept
```

判断 `IsLoaded` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `AssemblyLoadContext`（类型）

```cpp
class AssemblyLoadContext {
```

类型 `AssemblyLoadContext`：职责与用法见下列公开成员。

#### `AssemblyLoadContext::ResolvingHandler`（别名）

```cpp
using ResolvingHandler = Delegate<Assembly*(const AssemblyName&)>
```

别名 `ResolvingHandler`：等价于声明中的目标类型。

#### `AssemblyLoadContext::AssemblyLoadContext`（方法）

```cpp
explicit AssemblyLoadContext(String name = String()) : contextName(std::move(name))
```

提供 `AssemblyLoadContext` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyLoadContext::~AssemblyLoadContext`（方法）

```cpp
~AssemblyLoadContext()
```

提供 `~AssemblyLoadContext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyLoadContext::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyLoadContext::Default`（方法）

```cpp
static AssemblyLoadContext& Default()
```

提供 `Default` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyLoadContext::LoadFromAssemblyPath`（方法）

```cpp
Assembly* LoadFromAssemblyPath(const String& path)
```

从路径装载（读取 PE + 元数据根，不执行 IL）

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyLoadContext::LoadFromStream`（方法）

```cpp
Assembly* LoadFromStream(const Collections::List<Byte>& bytes, const String& nameHint = String())
```

函数 `LoadFromStream`：按参数完成对应操作。

- 参数 `bytes`：输入参数 `bytes`。
- 参数 `nameHint`：输入参数 `nameHint`。
- 返回：操作结果。
#### `AssemblyLoadContext::LoadFromAssemblyName`（方法）

```cpp
Assembly* LoadFromAssemblyName(const AssemblyName& requested)
```

按名字装载：先查已装，再走 Resolving 回调

- 参数 `requested`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyLoadContext::SetResolving`（方法）

```cpp
void SetResolving(ResolvingHandler handler)
```

设置 `SetResolving` 对应的值；校验与副作用见实现。

- 参数 `handler`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyLoadContext::Assemblies`（方法）

```cpp
const Collections::List<Assembly>& Assemblies() const noexcept
```

提供 `Assemblies` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AssemblyLoadContext::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `AssemblyLoadContext::Unload`（方法）

```cpp
void Unload()
```

卸载：这里只是丢弃引用（真正的卸载由 GC 完成）

- 返回：返回计数、长度或容量；空对象返回 0。
## ASL/Runtime/Serialization/Serialization.h

#### `SerializationException`（类型）

```cpp
class SerializationException : public Runtime::Exception {
```

类型 `SerializationException`：职责与用法见下列公开成员。

#### `SerializationException::SerializationException`（方法）

```cpp
SerializationException() : Runtime::Exception(String("Serialization failed"))
```

提供 `SerializationException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationException::SerializationException`（方法）

```cpp
explicit SerializationException(const String& message) : Runtime::Exception(message)
```

提供 `SerializationException` 相关的功能；具体语义见实现。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StreamingContextStates`（类型）

```cpp
enum class StreamingContextStates : UInt32 {
```

类型 `StreamingContextStates`：职责与用法见下列公开成员。

#### `CrossProcess`（枚举值）

```cpp
CrossProcess = 0x01
```

枚举值 `CrossProcess`。

#### `CrossMachine`（枚举值）

```cpp
CrossMachine = 0x02
```

枚举值 `CrossMachine`。

#### `File`（枚举值）

```cpp
File = 0x04
```

枚举值 `File`。

#### `Persistence`（枚举值）

```cpp
Persistence = 0x08
```

枚举值 `Persistence`。

#### `Remoting`（枚举值）

```cpp
Remoting = 0x10
```

枚举值 `Remoting`。

#### `Other`（枚举值）

```cpp
Other = 0x20
```

枚举值 `Other`。

#### `Clone`（枚举值）

```cpp
Clone = 0x40
```

枚举值 `Clone`。

#### `CrossAppDomain`（枚举值）

```cpp
CrossAppDomain = 0x80
```

枚举值 `CrossAppDomain`。

#### `All`（枚举值）

```cpp
All = 0xFF
```

枚举值 `All`。

#### `StreamingContext`（类型）

```cpp
class StreamingContext {
```

类型 `StreamingContext`：职责与用法见下列公开成员。

#### `StreamingContext::StreamingContext`（方法）

```cpp
StreamingContext() noexcept : state(StreamingContextStates::All) , context(nullptr)
```

提供 `StreamingContext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StreamingContext::StreamingContext`（方法）

```cpp
explicit StreamingContext(StreamingContextStates contextState) noexcept : state(contextState) , context(nullptr)
```

提供 `StreamingContext` 相关的功能；具体语义见实现。

- 参数 `contextState`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StreamingContext::StreamingContext`（方法）

```cpp
StreamingContext(StreamingContextStates contextState, const void* additional) noexcept : state(contextState) , context(additional)
```

提供 `StreamingContext` 相关的功能；具体语义见实现。

- 参数 `contextState`：其类型与用途由方法签名决定。
- 参数 `additional`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StreamingContext::State`（方法）

```cpp
StreamingContextStates State() const noexcept
```

提供 `State` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StreamingContext::Context`（方法）

```cpp
const void* Context() const noexcept
```

提供 `Context` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo`（类型）

```cpp
class SerializationInfo {
```

类型 `SerializationInfo`：职责与用法见下列公开成员。

#### `SerializationInfo::SerializationInfo`（方法）

```cpp
explicit SerializationInfo(const String& fullTypeName) : typeName(fullTypeName)
```

提供 `SerializationInfo` 相关的功能；具体语义见实现。

- 参数 `fullTypeName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::SerializationInfo`（方法）

```cpp
SerializationInfo(const String& fullTypeName, const String& containingAssembly) : typeName(fullTypeName) , assemblyName(containingAssembly)
```

提供 `SerializationInfo` 相关的功能；具体语义见实现。

- 参数 `fullTypeName`：其类型与用途由方法签名决定。
- 参数 `containingAssembly`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::FullTypeName`（方法）

```cpp
const String& FullTypeName() const noexcept
```

提供 `FullTypeName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::AssemblyName`（方法）

```cpp
const String& AssemblyName() const noexcept
```

提供 `AssemblyName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::MemberCount`（方法）

```cpp
SizeType MemberCount() const noexcept
```

提供 `MemberCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::Contains`（方法）

```cpp
bool Contains(const String& name) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SerializationInfo::AddValue`（方法）

```cpp
void AddValue(const String& name, std::any value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::AddValue`（方法）

```cpp
void AddValue(const String& name, bool value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::AddValue`（方法）

```cpp
void AddValue(const String& name, Int32 value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::AddValue`（方法）

```cpp
void AddValue(const String& name, Int64 value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::AddValue`（方法）

```cpp
void AddValue(const String& name, UInt64 value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::AddValue`（方法）

```cpp
void AddValue(const String& name, double value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::AddValue`（方法）

```cpp
void AddValue(const String& name, const String& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SerializationInfo::TryGetValue`（方法）

```cpp
bool TryGetValue(const String& name, T& output) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SerializationInfo::GetValue`（方法）

```cpp
T GetValue(const String& name, const T& fallback = T()) const
```

获取 `GetValue` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SerializationInfo::GetRequiredValue`（方法）

```cpp
T GetRequiredValue(const String& name) const
```

取不到就抛 SerializationException（.NET 的 GetString 等行为）

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SerializationInfo::GetBoolean`（方法）

```cpp
bool GetBoolean(const String& name) const
```

获取 `GetBoolean` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SerializationInfo::GetInt64`（方法）

```cpp
Int64 GetInt64(const String& name) const
```

获取 `GetInt64` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SerializationInfo::GetDouble`（方法）

```cpp
double GetDouble(const String& name) const
```

获取 `GetDouble` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SerializationInfo::GetString`（方法）

```cpp
String GetString(const String& name) const
```

获取 `GetString` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SerializationInfo::RemoveValue`（方法）

```cpp
void RemoveValue(const String& name)
```

移除 `RemoveValue` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ISerializable`（类型）

```cpp
class ISerializable {
```

类型 `ISerializable`：职责与用法见下列公开成员。

#### `ISerializable::~ISerializable`（方法）

```cpp
virtual ~ISerializable()
```

提供 `~ISerializable` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ISerializable::GetObjectData`（方法）

```cpp
virtual void GetObjectData(SerializationInfo& info, const StreamingContext& context) const
```

把自身状态写入 info

- 参数 `info`：其类型与用途由方法签名决定。
- 参数 `context`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObjectManager`（类型）

```cpp
class ObjectManager {
```

类型 `ObjectManager`：职责与用法见下列公开成员。

#### `ObjectManager::ObjectManager`（方法）

```cpp
ObjectManager() noexcept : nextId(1)
```

提供 `ObjectManager` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObjectManager::RegisterObject`（方法）

```cpp
Int64 RegisterObject(void* object)
```

登记一个对象并返回它的 id（用于处理共享引用 / 引用环）

- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObjectManager::TryGetObject`（方法）

```cpp
void* TryGetObject(Int64 id) const
```

尝试完成 `TryGetObject` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `id`：外部标识符，用于在堆或表中稳定定位元素。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ObjectManager::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ObjectManager::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FormatterServices`（类型）

```cpp
class FormatterServices {
```

类型 `FormatterServices`：职责与用法见下列公开成员。

#### `FormatterServices::GetUninitializedObject`（方法）

```cpp
static T GetUninitializedObject()
```

字段默认值（值类型零初始化；引用类型为空）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FormatterServices::GetFieldNames`（方法）

```cpp
static Collections::List<String> GetFieldNames()
```

取对象里所有可序列化字段的"名字 → 值"文本描述（诊断用）

- 返回：返回操作结果或计算值；失败条件见方法说明。